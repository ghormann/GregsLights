#ifndef GREGMQTT_H
#define GREGMQTT_H

#include <mosquittopp.h>
#include <string>
#include <deque>
#include <mutex>
#include <atomic>


# define GJH_SSL_VERIFY_PEER                 0x01


class PowerCallbackInterface
{
public:
    virtual void setPowerCallback(double power) = 0;
    virtual void setCurrentPowerCallback(double dollars, double kwh) = 0;
};

class GregMQTT : public mosqpp::mosquittopp
{
public:
    GregMQTT(bool enabled, const char * _id);
    virtual ~GregMQTT();
    virtual void on_connect(int rc);
    bool isPopcorn();
    void on_message(const struct mosquitto_message *message);
    void on_log(int level, const char *str);
    void sendSignMessage(const std::string& msg);
    void sendSnowmanJson(const std::string& msg);
    void sendClockMessage(int t);
    void sendTimeInfo();
    void setPowerCallback(PowerCallbackInterface *ptr);
    int getSnowmanVote();
    bool hasSnowmanVote();
    void clearSnowmanVote();
    std::string getNextName();
    std::string getNextSnowmanName();
    bool hasSnowmanName();

protected:
    void myPublish(std::string topic, std::string value);

private:
    bool isValid;
    bool isPopcornEnabled;
    int snowmanVote = 0;
    std::atomic<bool> snowmanVotePending{false};
    PowerCallbackInterface *powerCallback;
    void debug(std::string mesg);
    void setPopcorn(bool value);
    std::deque<std::string> name_queue;
    std::deque<std::string> snowman_name_queue;   /* Same names, for the snowmen to dedicate throws to */
    std::mutex name_queue_mutex;

};

#endif // GREGMQTT_H
