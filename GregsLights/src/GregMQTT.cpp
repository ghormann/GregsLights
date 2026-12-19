#include "GregMQTT.h"
#include <iostream>
#include <sstream>
#include <json/json.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>
#include "TimeInfo.h"
#include "GregsConfig.h"

#define SNOWMAN_NAME_QUEUE_MAX 5   /* Names waiting for a snowman dedication; more are skipped */


GregMQTT::GregMQTT(bool enable, const char * _id) : mosquittopp(_id)
{
    isValid = enable;
    isPopcornEnabled = false;
    powerCallback = NULL;

    if (enable)
    {
        isValid = true;
        int rc = 0;
        GregsConfig& cfg = GregsConfig::getInstance();
        std::string username = cfg.getMQTTUsername();
        std::string password = cfg.getMQTTPassword();
        std::string host     = cfg.getMQTTHost();
        int port             = cfg.getMQTTPort();
        if (host.empty() || password.empty() || username.empty())
        {
            isValid = false;
            std::cerr << "Invalid MQTT options in greglights_config.json" << std::endl;
        }
        std::cout << "username: " << username << std::endl;
        std::cout << "host    : " << host << std::endl;



        mosqpp::lib_init();

        debug("Setting password");
        if (username_pw_set(username.c_str(), password.c_str()) != MOSQ_ERR_SUCCESS)
        {
            std::cout << "setting passwd failed" << std::endl;
            isValid = false;
        }
        /*
        debug("Setting CA");
        if (tls_set(ca_file.c_str()) != MOSQ_ERR_SUCCESS)
        {
            std::cout << "Failed Setting ca" << std::endl;
            isValid = false;
        }

        debug("Setting tls");
        if (tls_opts_set(GJH_SSL_VERIFY_PEER, "tlsv1.2") != MOSQ_ERR_SUCCESS)
        {
            std::cout << "Failed Setting tls version" << std::endl;
            isValid = false;
        }
        */

        debug("Connecting");
        if (isValid)
        {
            rc = connect(host.c_str(), port, 120);
            if (rc)
            {
                std::cout << "Connect Failed with " << rc << std::endl;
                isValid = false;
            }
        }
        debug("Connection Requested");
        debug("Starting MQTT Background thread");
        rc = loop_start();
        if (rc)
        {
            std::cout << "Call to loop_start failed with: " << rc << std::endl;
            isValid = false;

        }
    }
}

int GregMQTT::getSnowmanVote()
{
    return snowmanVote;
}

/*
 * True when someone has voted for a snowman that hasn't been shown yet
 */
bool GregMQTT::hasSnowmanVote()
{
    return snowmanVotePending;
}

void GregMQTT::clearSnowmanVote()
{
    snowmanVotePending = false;
}

std::string GregMQTT::getNextName()
{
    // Mutext clearned when block ends
    std::lock_guard<std::mutex> lock(name_queue_mutex);
    if (this->name_queue.size() > 0)
    {
        std::string name = this->name_queue.front();
        this->name_queue.pop_front();
        return name;
    }
    return std::string();
}

std::string GregMQTT::getNextSnowmanName()
{
    std::lock_guard<std::mutex> lock(name_queue_mutex);
    if (this->snowman_name_queue.size() > 0)
    {
        std::string name = this->snowman_name_queue.front();
        this->snowman_name_queue.pop_front();
        return name;
    }
    return std::string();
}

bool GregMQTT::hasSnowmanName()
{
    std::lock_guard<std::mutex> lock(name_queue_mutex);
    return this->snowman_name_queue.size() > 0;
}

bool GregMQTT::isPopcorn()
{
    return this->isPopcornEnabled;
}

void GregMQTT::on_message(const struct mosquitto_message *message)
{
    if (strcmp("/christmas/clock/setNoShow", message->topic) ==0)
    {
        if (message->payload != NULL)
        {
            std::string data = std::string(reinterpret_cast<char*>(message->payload));
            std::for_each(data.begin(), data.end(), [](char & c)
            {
                c = ::toupper(c);
            });
            bool newMode = false;
            if (data.compare("TRUE") == 0)
            {
                newMode = true;
            }
            TimeInfo::getInstance()->setNoShow(newMode);
            printf("Setting noShow to %s becasuse of %s\n", (newMode? "True" : "False"), data.c_str());
        }
    }
    else if (strcmp("/christmas/clock/setTargetIn", message->topic) ==0)
    {
        // Seconds until a pretend midnight, to rehearse the midnight show.
        // OFF (or anything that isn't a number) goes back to the real time.
        std::string data = std::string(reinterpret_cast<char*>(message->payload), message->payloadlen);
        char *end = NULL;
        long seconds = strtol(data.c_str(), &end, 10);
        if (!data.empty() && end != data.c_str() && seconds >= 0)
        {
            TimeInfo::getInstance()->setTargetIn((int) seconds);
        }
        else
        {
            TimeInfo::getInstance()->clearTarget();
        }
    }
    else if (strcmp("/christmas/vote/snowmenQueue", message->topic) ==0 )
    {
        std::string strJson = std::string(reinterpret_cast<char*>(message->payload));
        Json::Value root;
        Json::Reader reader;
        bool parsingSuccessful = reader.parse( strJson.c_str(), root );     //parse process
        if ( !parsingSuccessful )
        {
            std::cout  << "Failed to parse snowmenQueue"
                       << reader.getFormattedErrorMessages()
                       << std::endl;
        }
        else
        {
            if (root.isArray())
            {

                if (! root.empty())
                {
                    Json::Value first = root.get( (int)0, 0);
                    snowmanVote = first.get("id", 2).asInt();
                    snowmanVotePending = true;
                }
                else
                {
                    snowmanVotePending = false;
                    std::cout << "SnowmenQueue was empty!!!" << std::endl;
                }
            }
        }
    }
    else if (strcmp("/christmas/todayPower", message->topic) ==0 )
    {
        std::string strJson = std::string(reinterpret_cast<char*>(message->payload));
        Json::Value root;
        Json::Reader reader;
        bool parsingSuccessful = reader.parse( strJson.c_str(), root );     //parse process
        if ( !parsingSuccessful )
        {
            std::cout  << "Failed to parse todayPower"
                       << reader.getFormattedErrorMessages()
                       << std::endl;
        }
        else
        {
            double kwh = root.get("kwh", 0.0 ).asDouble();
            double dollars = root.get("dollars", 0.0).asDouble();
            if (powerCallback)
            {
                powerCallback->setCurrentPowerCallback(dollars, kwh);
            }
            else
            {
                std::cout << "Now Power Callback! Power: " << std::endl;
            }
        }
    }
    else if (strncmp("/christmas/power/", message->topic,17) ==0 )
    {
        std::string strJson = std::string(reinterpret_cast<char*>(message->payload));
        Json::Value root;
        Json::Reader reader;
        bool parsingSuccessful = reader.parse( strJson.c_str(), root );     //parse process
        if ( !parsingSuccessful )
        {
            std::cout  << "Failed to parse"
                       << reader.getFormattedErrorMessages()
                       << std::endl;
        }
        else
        {
            double power = 0;
            for (Json::Value::iterator it=root.begin(); it!=root.end(); ++it)
            {
                power += it->asDouble();
            }
            if (powerCallback)
            {
                powerCallback->setPowerCallback(power);
            }
            else
            {
                std::cout << "Now Power Callback! Power: " << power << std::endl;
            }
        }

    }
    else if (strcmp("/christmas/clock/setTimeCheck", message->topic) ==0)
    {
        if (message->payload != NULL)
        {
            std::string data = std::string(reinterpret_cast<char*>(message->payload));
            std::for_each(data.begin(), data.end(), [](char & c)
            {
                c = ::toupper(c);
            });
            bool newMode = false;
            if (data.compare("TRUE") == 0)
            {
                newMode = true;
            }
            TimeInfo::getInstance()->setSkipTimeCheck(newMode);
            printf("Setting Timecheck to %s becasuse of %s\n", (newMode? "True" : "False"), data.c_str());
        }
    }
    else if (strcmp("/christmas/clock/setDebug", message->topic) ==0)
    {
        if (message->payload != NULL)
        {
            std::string data = std::string(reinterpret_cast<char*>(message->payload));
            std::for_each(data.begin(), data.end(), [](char & c)
            {
                c = ::toupper(c);
            });
            bool newMode = false;
            if (data.compare("TRUE") == 0)
            {
                newMode = true;
            }
            TimeInfo::getInstance()->setDebug(newMode);
            printf("Setting Debug to %s becasuse of %s\n", (newMode? "True" : "False"), data.c_str());
        }
    }
    else if (strcmp("/christmas/clock/setPopcorn", message->topic) ==0)
    {
        if (message->payload != NULL)
        {
            std::string data = std::string(reinterpret_cast<char*>(message->payload));
            std::for_each(data.begin(), data.end(), [](char & c)
            {
                c = ::toupper(c);
            });
            bool newMode = false;
            if (data.compare("TRUE") == 0)
            {
                newMode = true;
            }
            setPopcorn(newMode);
            printf("Setting Popcorn to %s becasuse of %s\n", (newMode? "True" : "False"), data.c_str());
        }
    }
    else if (
        (strcmp("/christmas/personsName", message->topic) == 0)
        || (strcmp("/christmas/personsNameFront", message->topic) == 0)
        || (strcmp("/christmas/personsNameLow", message->topic) == 0)
    )
    {
        std::string strJson = std::string(reinterpret_cast<char*>(message->payload));
        Json::Value root;
        Json::Reader reader;
        bool parsingSuccessful = reader.parse( strJson.c_str(), root );     //parse process
        if ( !parsingSuccessful )
        {
            std::cout  << "Failed to parse"
                       << reader.getFormattedErrorMessages()
                       << std::endl;
        }
        else
        {

            std::string name = root.get("name", "NO NAME" ).asString();
            std::transform(name.begin(), name.end(),name.begin(), ::toupper);
            // Push name only if not in queue already
            std::lock_guard<std::mutex> lock(name_queue_mutex);
            auto it = std::find(name_queue.begin(), name_queue.end(), name);
            if (it == name_queue.end())
            {
                this->name_queue.push_back(name);
            }
            // The snowmen get their own copy, but only a few at a time
            it = std::find(snowman_name_queue.begin(), snowman_name_queue.end(), name);
            if (it == snowman_name_queue.end() && snowman_name_queue.size() < SNOWMAN_NAME_QUEUE_MAX)
            {
                this->snowman_name_queue.push_back(name);
            }
        }
    }
}

void GregMQTT::setPowerCallback(PowerCallbackInterface *ptr)
{
    this->powerCallback = ptr;
}

void GregMQTT::on_connect(int rc)
{
    debug("Calling on_connect");
    if (rc)
    {
        std::cout << "MQTT connect Failed with: " << rc << std::endl;
        isValid = false;
    }
    else
    {
        std::cout << "Subscribing" << std::endl;
        subscribe(NULL, "/christmas/personsName");
        subscribe(NULL, "/christmas/personsNameFront");
        subscribe(NULL, "/christmas/personsNameLow");
        subscribe(NULL, "/christmas/clock/setNoShow");
        subscribe(NULL, "/christmas/clock/setTargetIn");
        subscribe(NULL, "/christmas/clock/setTimeCheck");
        subscribe(NULL, "/christmas/clock/setDebug");
        subscribe(NULL, "/christmas/clock/setPopcorn");
        subscribe(NULL, "/christmas/power/#");
        subscribe(NULL, "/christmas/todayPower");
        subscribe(NULL, "/christmas/vote/snowmenQueue");
    }
}

void GregMQTT::setPopcorn(bool value)
{
    this->isPopcornEnabled = value;
    std::string s = value ? "true" : "false";
    myPublish("/christmas/clock/popcorn", s);
}

void GregMQTT::sendClockMessage(int t)
{
    std::ostringstream out;
    out << t;
    this->myPublish("/christmas/clock", out.str());
}

void GregMQTT::sendTimeInfo()
{
    TimeInfo *ti = TimeInfo::getInstance();
    Json::Value obj;
    obj["skipTime"] = ti->isSkipTimeCheck();
    obj["debug"] = ti->isDebug();
    obj["newYears"] = ti->isNewYears();
    obj["noShow"] = ti->isNoShow();
    obj["displayHours"] = ti->isDisplayHours();
    obj["targetIn"] = ti->getTargetOverride();   // -1 unless midnight was moved for testing

    Json::StreamWriterBuilder builder;
    builder["indentation"] = ""; // If you want whitespace-less output
    const std::string output = Json::writeString(builder, obj);
    this->myPublish("/christmas/timeinfo", output.c_str());
}

void GregMQTT::sendSignMessage(const std::string& msg)
{
    this->myPublish("/christmas/sign", msg);
}

void GregMQTT::sendSnowmanJson(const std::string& msg)
{
    this->myPublish("/christmas/snowman/status", msg);
}



void GregMQTT::myPublish(std::string topic, std::string value)
{
    if (!isValid)
    {
        return;
    }
    debug("Starting Publish");
    debug(topic);
    debug(value);
    int ret = publish(NULL, topic.c_str(), value.size(), value.c_str(), 1, false);
    debug("Ending Publish");
    if (ret != MOSQ_ERR_SUCCESS)
    {
        std::cout << "Sending failed with " << ret << std::endl;
    }
}


void GregMQTT::on_log(int level, const char *str)
{
    debug("On_Log:");
    debug(str);
}

void GregMQTT::debug(std::string mesg)
{
    //std::cout << "Debug: " << mesg << std::endl;
}

GregMQTT::~GregMQTT()
{
    //dtor
}
