#include "../include/Sign.h"
#include "../include/RGBPicture.h"
#include "../include/controller/DummyBulb.h"
#include "RGBPicture.h"
#include "../include/GregsConfig.h"
#include <string>
#include <algorithm>


Sign::Sign(CountdownClock *clock, E131Network *net[], GregMQTT *mqtt) : GenericGrid(SIGN_WIDTH,SIGN_HEIGHT,SIGN_DUMMY_WIDTH,SIGN_DUMMY_HEIGHT)
{
    this->clock = clock;
    this->mqtt = mqtt;
    this->clear();
    sprintf(message, "Booting up Sign.");
    this->sendStatus();
    this->generator = new MessageGenerator(this->timeInfo);
    int netId = 0;
    int cnt = 0;
    for (int i = 0; i < TOTAL_SIGN_PIXALS; )
    {
        //printf("i: %d, cnt: %d, netId: %d\n" , i, cnt, netId);
        this->pixals[i] = net[netId]->getRGB(cnt*3);
        ++cnt;
        ++i;

        if (i == 640)   // End of first section (Port 4)
        {
            ++netId;
            cnt = 0;
        }

        if (i== 640*2)   // End of Second Section (Port 1)
        {
            ++netId;
            cnt = 0;
        }

        if (i==640*3)   // End of Second Section (Port 2)
        {
            ++netId;
            cnt = 0;
        }

        if (cnt==170)
        {
            cnt = 0;
            ++netId;
        }
    }

    /**
    for (int i = 0; i < 170; i++)
    {
        this->pixals[cnt++] = net[0]->getRGB(i*3); // port 1
    }
    for (int i = 0; i < 170; i++)
    {
        this->pixals[cnt++] = net[1]->getRGB(i*3); // port 1
    }
    for (int i = 0; i < 170; i++)
    {
        this->pixals[cnt++] = net[2]->getRGB(i*3); //port 1
    }
    for (int i = 0; i < 140; i++)
    {
        this->pixals[cnt++] = net[3]->getRGB(i*3); // port 1
    }
    for (int i = 0; i < 170; i++)
    {
        this->pixals[cnt++] = net[4]->getRGB(i*3); //port 2
    }

    for (int i = 0; i < 140; i++)
    {
        this->pixals[cnt++] = net[5]->getRGB(i*3); //port 2
    }

    for (int j = 0; j < 170; j++)
    {
        this->pixals[cnt++] = net[6]->getRGB(j*3); // port 3
    }

    for (int j = 0; j < 170; j++)
    {
        this->pixals[cnt++] = net[7]->getRGB(j*3); // port 3
    }
    for (int j = 0; j < 170; j++)
    {
        this->pixals[cnt++] = net[8]->getRGB(j*3); // port 3
    }
    for (int j = 0; j < 170; j++)
    {
        this->pixals[cnt++] = net[9]->getRGB(j*3); // port 4
    }
    for (int j = 0; j < 170; j++)
    {
        this->pixals[cnt++] = net[10]->getRGB(j*3); // port 4
    }
    for (int j = 0; j < 170; j++)
    {
        this->pixals[cnt++] = net[11]->getRGB(j*3); // port 4
    }
    */


    // Setup Dummy Pials
    for (int i = 0 ; i < (SIGN_DUMMY_HEIGHT * SIGN_DUMMY_WIDTH); i++)
    {
        this->board[i] = new RGBLight(new DummyBulb(), new DummyBulb(), new DummyBulb());
    }
}

Sign::~Sign()
{
    //dtor
}

void Sign::sendStatus()
{
    std::string m = std::string(message);
    this->mqtt->sendSignMessage(m);
}

RGBLight * Sign::getPixal(int i)
{
    if (i < 0 || i >= TOTAL_SIGN_PIXALS)
    {
        throw "Sign::getPixal must be between 0 and TOTAL_SIGN_PIXALS";
    }
    return this->pixals[i];
}

RGBLight *Sign::getPixal(int x, int y)
{
    int xmod = x%2;
    int pos = 0;

    if (x < 0 || x >= SIGN_WIDTH)
    {
        throw "Illegal Value of X in getPixal";
    }

    if (y < 0 || y >= SIGN_HEIGHT)
    {
        throw "Illegal Value of Y in getPixal";
    }

    if (xmod == 0)
    {
        pos = x * SIGN_HEIGHT + y;
    }
    else
    {
        pos = x*SIGN_HEIGHT + (SIGN_HEIGHT-1) - y;
    }

    /*
    || FIx the mistakes that occured during wiring
    */

    if (x == 26 && y > 13) // was 2
    {
        pos +=1;
    }

    else if (x == 27) // was 3
    {
        if (y == 13)
        {
            pos -= 12;
        }
        else if (y > 13)
        {
            pos += 1;
        }

    }

    return getPixal(pos);
}

RGBLight *Sign::getBoard(int x, int y)
{
    int pos = y*SIGN_DUMMY_WIDTH + x;

    if (x <0 || x >= SIGN_DUMMY_WIDTH)
    {
        throw "Illegal Value for X in getBoard";
    }

    if (y <0 || y >= SIGN_DUMMY_HEIGHT)
    {
        throw "Illegal Value for Y in getBoard";
    }

    if (pos > (SIGN_DUMMY_HEIGHT * SIGN_DUMMY_WIDTH))
    {
        throw "Sign:getBoard: Invalid x and y positions";
    }

    return board[pos];
}




void Sign::staticSecondsToGo(RGBColor *fgColor, RGBColor *bgColor)
{
    for (int i = 0; i < SIGN_WIDTH; i++)

    {
        for (int j = 0; j < SIGN_HEIGHT; j++)
        {
            getBoard(i,j)->set(bgColor);
        }
    }
    int x=7;
    int y=6;
    x +=drawLetterSmall('S', fgColor, x,y) +1;
    x +=drawLetterSmall('E', fgColor, x,y) +1;
    x +=drawLetterSmall('C', fgColor, x,y) +1;
    x +=drawLetterSmall('O', fgColor, x,y) +1;
    x +=drawLetterSmall('N', fgColor, x,y) +1;
    x +=drawLetterSmall('D', fgColor, x,y) +1;
    x +=drawLetterSmall('S', fgColor, x,y) +1;

    x+= 4;
    x +=drawLetterSmall('T', fgColor, x,y) +1;
    x +=drawLetterSmall('O', fgColor, x,y) +1;
    x+=4;
    x +=drawLetterSmall('G', fgColor, x,y) +1;
    x +=drawLetterSmall('O', fgColor, x,y) +1;

    setDisplayPosition(0,0);

}



void Sign::flashSecondsToGo(int times, double delay)
{
    sprintf(message, "Flash Seconds To Go");
    this->sendStatus();

    RGBColor *bgColor = new RGBColor(0,0,5);
    for (int i =0; i < times; i++)
    {
        staticSecondsToGo(RGBColor::GREEN, bgColor);
        gjhSleep(delay);
        staticSecondsToGo(RGBColor::RED, bgColor);
        gjhSleep(delay);
        staticSecondsToGo(RGBColor::PURPLE, bgColor);
        gjhSleep(delay);
    }
    delete bgColor;

}

void Sign::radio()
{
    sprintf(message, "Radio Station");
    this->sendStatus();
    RGBColor *bgColor = new RGBColor(0,8,0);
    RGBColor *fgColor = new RGBColor(255,0,0);
    for (int i = 0; i < SIGN_WIDTH; i++)

    {
        for (int j = 0; j < SIGN_HEIGHT; j++)
        {
            getBoard(i,j)->set(bgColor);
        }
    }
    writeText(fgColor,5,0,"106.7 FM");
    setDisplayPosition(0,0);
    gjhSleep(4.0);

    delete bgColor;
    delete fgColor;
}


void Sign::rotateSecondsToGo()
{
    sprintf(message, "Flashing Seconds To Go");
    this->sendStatus();
    RGBColor *bgColor = new RGBColor(5,0,5);
    staticSecondsToGo(RGBColor::GREEN, bgColor);
    delete bgColor;

    sleep(3);

    bgColor = new RGBColor(0,5,0);
    staticSecondsToGo(RGBColor::RED, bgColor);
    delete bgColor;
    sleep(3);
    flashSecondsToGo(1,1.0);
    flashSecondsToGo(1,0.7);
    flashSecondsToGo(2,0.5);
    flashSecondsToGo(2,0.4);
    flashSecondsToGo(2,0.3);
    flashSecondsToGo(4,0.2);
    flashSecondsToGo(6,0.1);
    sleep(5);

    wipeToRight(RGBColor::BLACK, 0.05);
}

void Sign::toGo(clockUnits units)
{
    if (units == DAYS && clock->getSecondsRemaining() < 86400)
    {
        units = HOURS;
    }
    if (units == HOURS && clock->getSecondsRemaining() < 3600)
    {
        units = MINUTES;
    }
    if (clock->getSecondsRemaining() < CLOCK_SECONDS_ONLY)
    {
        return; // The clock stays in seconds for the last hour
    }

    clock->setUnits(units);

    setDummyBackground(RGBColor::BLACK,0,0,SIGN_WIDTH,SIGN_HEIGHT);
    switch(units)
    {
    case MINUTES:
        clock->setDigitColor(RGBColor::RED);
        writeTextSmall(RGBColor::RED,7,6,"MINUTES TO GO");
        sprintf(message, "Minutes to Go");
        break;
    case HOURS:
        clock->setDigitColor(RGBColor::GREEN);
        writeTextSmall(RGBColor::GREEN,12,6,"HOURS TO GO");
        sprintf(message, "Hours to Go");
        break;
    case DAYS:
        clock->setDigitColor(RGBColor::PURPLE);
        writeTextSmall(RGBColor::PURPLE,14,6,"DAYS TO GO");
        sprintf(message, "Days to Go");
        break;
    default:
        clock->setDigitColor(RGBColor::WHITE);
        scrollText(RGBColor::WHITE, RGBColor::BLACK, "SECONDS UNTIL CHRISTMAS", 0.02);
        sprintf(message, "Seconds to Go");
        break;
    }
    this->sendStatus();

    setDisplayPosition(0,0);
    gridSleep(5);

    // Reset things
    clock->setDigitColor(RGBColor::WHITE);
    clock->setUnits(SECONDS);
    sprintf(message, "Seconds to Go");
    this->sendStatus();
    scrollText(RGBColor::getRandom(), RGBColor::BLACK, "SECONDS TO GO", 0.02);
}


/*
 * Midnight, for as long as the song: MERRY CHRISTMAS, then thank-you
 * credits for everyone who texted a name tonight, then candy-cane stripes
 * and the greeting flashing for the big finish
 */
void Sign::celebrate()
{
    RGBColor *colors[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::YELLOW, RGBColor::BLUE, RGBColor::PURPLE, RGBColor::ORANGE};
    double textSpeed = 0.02;
    auto since = [this]() { return -timeInfo->getSecondsUntilExact(); };
    auto celebrating = [this]() { return timeInfo->getMidnightPhase() == MIDNIGHT_CELEBRATE; };

    // Take the last number down right at zero; setting up the scroll is slow
    setDummyBackground(RGBColor::BLACK, 0, 0, SIGN_WIDTH, SIGN_HEIGHT);
    setDisplayPosition(0, 0);
    sprintf(message, "Midnight!");
    this->sendStatus();
    while (celebrating() && since() < MIDNIGHT_ACT2_SECONDS - 3)
    {
        scrollMerry();
    }

    // Names texted tonight (most stay up past midnight for this)
    std::vector<std::string> names;
    for (auto &n : nameVisits)
    {
        std::string name = n.first;
        transform(name.begin(), name.end(), name.begin(), ::toupper);
        if (std::find(names.begin(), names.end(), name) == names.end())
            names.push_back(name);
    }
    std::string greeting = (timeInfo->isNewYears() ? "HAPPY NEW YEAR!" : "MERRY CHRISTMAS!");
    int i = 0;
    while (celebrating() && since() < MIDNIGHT_ACT3_SECONDS - 3)
    {
        std::string text;
        if (i == 0)
            text = "THANK YOU FOR COUNTING WITH US!";
        else if (names.empty())
            text = (i % 2 ? greeting : "THANK YOU FOR COUNTING WITH US!");
        else
            text = "THANK YOU " + names[(i - 1) % names.size()] + "!";
        snprintf(message, sizeof(message), "Midnight: %s", text.c_str());
        this->sendStatus();
        scrollText(colors[i % 6], RGBColor::BLACK, (char *)text.c_str(), textSpeed);
        i++;
    }

    // Candy-cane stripes, with a goodnight in the middle
    std::string goodnight = (timeInfo->isNewYears() ? "HAPPY NEW YEAR TO ALL, AND TO ALL A GOOD NIGHT!"
                             : "MERRY CHRISTMAS TO ALL, AND TO ALL A GOOD NIGHT!");
    bool saidGoodnight = false;
    sprintf(message, "Midnight: Candy Cane");
    this->sendStatus();
    while (celebrating() && since() < MIDNIGHT_FINALE_SECONDS)
    {
        if (!saidGoodnight && since() >= MIDNIGHT_ACT3_SECONDS + 12 && since() < MIDNIGHT_FINALE_SECONDS - 20)
        {
            saidGoodnight = true;
            scrollText(RGBColor::GREEN, RGBColor::BLACK, (char *)goodnight.c_str(), textSpeed);
            continue;
        }
        candyStripes(since());
        gridSleep(0.04);
    }
    sprintf(message, "Midnight: Finale");
    this->sendStatus();
    while (celebrating())
    {
        flashGreeting(since());
        gridSleep(0.05);
    }
    setDummyBackground(RGBColor::BLACK);
    setDisplayPosition(0, 0);
}

/*
 * Red and white stripes sliding across, with a few sparkles
 */
void Sign::candyStripes(double since)
{
    int offset = (int)(since * 12);
    lockGrid();
    for (int x = 0; x < SIGN_WIDTH; x++)
    {
        for (int y = 0; y < SIGN_HEIGHT; y++)
        {
            bool red = ((x + y + offset) / 5) % 2 == 0;
            putPixel(x, y, red ? RGBColor::RED : RGBColor::WHITE);
        }
    }
    for (int k = 0; k < 4; k++)
        putPixel(rand() % SIGN_WIDTH, rand() % SIGN_HEIGHT, RGBColor::YELLOW);
    releaseGrid();
}

/*
 * The big finish: a white flash, then MERRY / CHRISTMAS (or HAPPY / NEW
 * YEAR) on two lines, swapping colors
 */
void Sign::flashGreeting(double since)
{
    bool newYear = timeInfo->isNewYears();
    std::string top = (newYear ? "HAPPY" : "MERRY");
    std::string bottom = (newYear ? "NEW YEAR" : "CHRISTMAS");
    double t = since - MIDNIGHT_FINALE_SECONDS;
    bool swap = ((int)(t * 4) % 2 == 1);
    RGBColor *a = (newYear ? RGBColor::PURPLE : RGBColor::RED);
    RGBColor *b = (newYear ? RGBColor::YELLOW : RGBColor::GREEN);

    if (t < 0.4)
    {
        setDummyBackground(RGBColor::WHITE);
    }
    else
    {
        setDummyBackground(RGBColor::BLACK);
        int w = writeTextSmall(RGBColor::BLACK, 0, SIGN_HEIGHT, top) - 1;
        writeTextSmall(swap ? b : a, (SIGN_WIDTH - w) / 2, 1, top);
        w = writeTextSmall(RGBColor::BLACK, 0, SIGN_HEIGHT, bottom) - 1;
        writeTextSmall(swap ? a : b, (SIGN_WIDTH - w) / 2, 11, bottom);
    }
    setDisplayPosition(0, 0);
}

/*
 * Returns how many times this name has been shown tonight (including now).
 * The night rolls over at noon so late Christmas Eve counts as one night.
 */
int Sign::countNameVisit(const std::string &name)
{
    struct tm tm_now;
    time_t t = time(NULL) - 12*60*60;
    localtime_r(&t, &tm_now);
    if (tm_now.tm_yday != nameVisitsDay)
    {
        nameVisits.clear();
        nameVisitsDay = tm_now.tm_yday;
    }
    return ++nameVisits[name];
}

std::string Sign::wrapName(std::string name)
{
    std::string full_message = std::string("");
    bool isChristmas = !timeInfo->isNewYears();
    int visits = countNameVisit(name);

    if (visits == 2)
    {
        full_message += "WELCOME BACK, ";
        full_message += name;
        full_message += "! ";
        full_message += std::string(generator->getGreeting());
        return full_message;
    }
    if (visits > 2)
    {
        full_message += name;
        full_message += " AGAIN? WE LOVE IT! ";
        full_message += std::string(generator->getGreeting());
        return full_message;
    }

    int i = rand() % 11;
    switch(i)
    {
    case 0:
        full_message += "HI ";
        full_message += name;
        full_message += "!   ";
        full_message += std::string(generator->getGreeting());
        break;
    case 1:
        full_message += std::string(generator->getGreeting());
        full_message += name;
        full_message += "! GLAD YOU ARE HERE!";
        break;
    case 2:
        full_message += "LOOK! IT IS ";
        full_message += name;
        full_message += "! ";
        full_message += std::string(generator->getGreeting());
        full_message += "TO YOU!";
        break;
    case 3:
        full_message += "HAVE A ";
        full_message += std::string(generator->getGreeting());
        full_message += name;
        full_message += "!";
        break;
    case 4:
        full_message += std::string(generator->getGreeting());
        full_message += "TO YOU, ";
        full_message += name;
        full_message += "!";
        break;
    case 5:
        full_message += "GREETINGS ";
        full_message += name;
        full_message += "! ";
        full_message += std::string(generator->getGreeting());
        full_message += "!";
        break;
    case 6:
        full_message += name;
        if (isChristmas)
            full_message += " IS ON THE NICE LIST!";
        else
            full_message += ", HAVE A GREAT NEW YEAR!";
        break;
    case 7:
        if (isChristmas)
            full_message += "SANTA SAYS HI TO ";
        else
            full_message += "CHEERS TO ";
        full_message += name;
        full_message += "!";
        break;
    case 8:
        full_message += "THE SNOWMEN SAY HI, ";
        full_message += name;
        full_message += "!";
        break;
    case 9:
        full_message += name;
        full_message += ", THANKS FOR STOPPING BY! ";
        full_message += std::string(generator->getGreeting());
        break;
    case 10:
        full_message += "EVERYBODY WAVE AT ";
        full_message += name;
        full_message += "!";
        break;
    }

    transform(full_message.begin(), full_message.end(), full_message.begin(), ::toupper);
    return full_message;

}

void Sign::run()
{
    double textSpeed = 0.02;
    std::string msg;

    if (timeInfo->isDebug()) {
        test();
        return ;
    }

    // Not on douring the day
    if (!timeInfo->isDisplayHours())
    {
        sprintf(message, "Sleeping During the day (%02d)",
                timeInfo->getHourOfDay());
        this->sendStatus();
        setDummyBackground(RGBColor::BLACK);
        setDisplayPosition(0,0);
        sleep(2);
        return;
    }

    //
    // Do what a sign should do
    //
    int numSeconds = timeInfo->getSecondsUntil();
    MidnightPhase phase = timeInfo->getMidnightPhase();

    if (phase == MIDNIGHT_READY || phase == MIDNIGHT_COUNT)
    {
        sprintf(message, "Midnight Countdown");
        this->sendStatus();
        MidnightLayout layout = {0, 17, 1, 18, 14, 3, 1, true};
        midnightCountdown(layout);
    }
    else if (phase == MIDNIGHT_CELEBRATE && celebratedFor != timeInfo->getTimeAtSecondsUntil(0))
    {
        celebratedFor = timeInfo->getTimeAtSecondsUntil(0);
        celebrate();
    }
    else if (numSeconds > MIDNIGHT_READY_SECONDS + 16 && numSeconds <= MIDNIGHT_READY_SECONDS + 30)
    {
        // Takes about 15 seconds, so it's done before the countdown starts
        scrollText(RGBColor::WHITE, RGBColor::BLACK, "READY TO COUNT LOUD?", textSpeed);
        sprintf(message, "Ready to Count?");
        this->sendStatus();
    }
    else if (numSeconds > MIDNIGHT_READY_SECONDS && numSeconds <= MIDNIGHT_READY_SECONDS + 16)
    {
        // Too close to start anything else
        setDummyBackground(RGBColor::BLACK);
        setDisplayPosition(0,0);
        gridSleep(0.2);
    }
    else
    {
        std::string nextName = this->mqtt->getNextName();
        while (nextName.length() > 0)
        {
            std::string full_message = wrapName(nextName);
            snprintf(message, sizeof(message), "%s", full_message.c_str());
            this->sendStatus();
            scrollText(RGBColor::getRandom(), RGBColor::BLACK, (char *)full_message.c_str(), textSpeed);
            int until = timeInfo->getSecondsUntil();
            if (until > 0 && until <= MIDNIGHT_READY_SECONDS + 30)
            {
                break;  // The rest wait until after the countdown
            }
            nextName = this->mqtt->getNextName();
        }
        setDummyBackground(RGBColor::BLACK);
        setDisplayPosition(0,0);

        if (!timeInfo->isNoShow())
        {
            // About to hit a milestone. Longest pattern is ~30s, so check
            // far enough ahead that we never miss it.
            int milestone = timeInfo->getNextMilestone(75);
            if (milestone > 0)
            {
                milestoneShow(milestone);
                return;
            }

            // Let people know one is coming
            milestone = timeInfo->getNextMilestone(15*60);
            if (milestone > 0 && time(NULL) - lastMilestoneAnnounce >= 120)
            {
                lastMilestoneAnnounce = time(NULL);
                msg = generator->getMilestoneAnnouncement(milestone);
                snprintf(message, sizeof(message), "%s", msg.c_str());
                this->sendStatus();
                scrollText(RGBColor::getRandom(), RGBColor::BLACK, (char*)msg.c_str(), textSpeed);
                return;
            }
        }

        checkClear();

        int i = 13;
        while (useMap[i] == 1)
        {
            i = rand() % SIGN_OPTIONS;  // Don't show same message twice in a row.
        }
        useMap[i] = 1;

        switch(i)
        {
        case 0:
            toGo(MINUTES);
            break;
        case 1:
            toGo(HOURS);
            break;
        case 2:
            toGo(DAYS);
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            msg = MessageGenerator::getSantaTracker();
            if (msg.empty())
                msg = generator->getMessage();
            else
                transform(msg.begin(), msg.end(), msg.begin(), ::toupper);
            //sprintf(message, msg);
            snprintf(message, sizeof(message), "%s", msg.c_str());
            this->sendStatus();
            scrollText(RGBColor::getRandom(), RGBColor::BLACK, (char*)msg.c_str(), textSpeed);
            break;
        case 8:
            if (numSeconds > 0)
                rotateSecondsToGo();
            break;
        case 9:
            fewTrees();
            break;
        case 10:
            snowballFight();
            break;
        case 11:
            scrollSanta();
            break;
        case 12:
            sprintf(message, "Candy Cane");
            this->sendStatus();
            candyCane();
            break;
        case 13:
            radio();
            break;
        }
    }
}

void Sign::showCentered(RGBColor *fgColor, RGBColor *bgColor, const std::string &text)
{
    // Only clear the part that shows. The whole dummy board is 1.7 million
    // lights, slow enough to put the countdown behind the clock.
    setDummyBackground(bgColor, 0, 0, SIGN_WIDTH, SIGN_HEIGHT);
    // Draw once in the background color to measure it
    int width = writeText(bgColor, 0, 3, text);
    int x = (SIGN_WIDTH - width)/2;
    writeText(fgColor, (x < 0 ? 0 : x), 3, text);
    setDisplayPosition(0,0);
}

/*
 * Clock is about to hit a fun number (1,234,567 or 2,000,000).
 * Build up to it, count down the last few seconds, then celebrate.
 */
void Sign::milestoneShow(int milestone)
{
    std::string number = MessageGenerator::formatNumber(milestone);
    snprintf(message, sizeof(message), "Milestone: %s", number.c_str());
    this->sendStatus();

    std::string watch = "WATCH THE CLOCK HIT " + number + "!";
    while (timeInfo->getSecondsUntil() - milestone > 25)
    {
        scrollText(RGBColor::getRandom(), RGBColor::BLACK, (char*)watch.c_str(), 0.02);
    }

    // Count down the last few seconds
    int remaining = timeInfo->getSecondsUntil() - milestone;
    while (remaining > 0)
    {
        showCentered(remaining <= 5 ? RGBColor::RED : RGBColor::WHITE, RGBColor::BLACK, std::to_string(remaining));
        gridSleep(timeInfo->untilSecondChange(0.1));
        remaining = timeInfo->getSecondsUntil() - milestone;
    }

    // Celebrate!
    snprintf(message, sizeof(message), "Hit Milestone: %s", number.c_str());
    this->sendStatus();
    RGBColor *colors[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::PURPLE, RGBColor::WHITE};
    for (int i = 0; i < 16; i++)
    {
        showCentered(colors[i%4], RGBColor::BLACK, number);
        gridSleep(0.4);
    }
    std::string note = MessageGenerator::getMilestoneNote(milestone);
    std::string hit = "WE HIT " + number + "! " + (note.empty() ? "THANKS FOR WATCHING WITH US!" : note);
    scrollText(RGBColor::getRandom(), RGBColor::BLACK, (char*)hit.c_str(), 0.02);
}

void Sign::checkClear()
{
    for (int i = 0; i < SIGN_OPTIONS; i++)
    {
        if (useMap[i] == 0)
            return;
    }
    // If we got this far, everything is used up.  Clear it.
    this->clear();
}


void Sign::clear()
{
    for (int i = 0; i < SIGN_OPTIONS; i++)
    {
        useMap[i] = 0;
    }

    if (this->timeInfo->isNoShow())
    {
        for (int i = 9; i < SIGN_OPTIONS; i++)
        {
            useMap[i] = 1;
        }
    }

}



void Sign::fewTrees()
{
    sprintf(message, "A Few Trees");
    this->sendStatus();

    // Few Christimas Trees
    RGBColor *bgColor = new RGBColor(5,0,5);
    setDummyBackground(bgColor);
    int y=SIGN_HEIGHT+5;
    drawSpecial(0,2,GRID_TREE);
    drawSpecial(16,0, GRID_CANDY);
    drawSpecial(32,2,GRID_TREE);
    drawSpecial(0+SIGN_WIDTH/2,0, GRID_CANDY);
    drawSpecial(16+SIGN_WIDTH/2,2,GRID_TREE);
    drawSpecial(32+SIGN_WIDTH/2,0, GRID_CANDY);
    setDisplayPosition(0,y);
    while(y>=0)
    {
        setDisplayPosition(0,y--);
        gjhSleep(0.06);
    }
    delete bgColor;
    sleep(6);
    wipeDown(RGBColor::BLACK, 0.06);


}

void Sign::moveBall(int x, RGBColor *bgColor, int startY)
{
    int ballY = startY + (abs(24-x)/2)-1;
    if (ballY < startY)
        ballY = startY-1;

    getBoard(x+SNOWBALL_OFFSET,ballY)->set(RGBColor::WHITE);
    getBoard(x+1+SNOWBALL_OFFSET,ballY)->set(RGBColor::WHITE);
    getBoard(x+SNOWBALL_OFFSET,ballY+1)->set(RGBColor::WHITE);
    getBoard(x+1+SNOWBALL_OFFSET,ballY+1)->set(RGBColor::WHITE);
    redrawDisplay();
    gjhSleep(0.1);
    getBoard(x+SNOWBALL_OFFSET,ballY)->set(bgColor);
    getBoard(x+SNOWBALL_OFFSET,ballY+1)->set(bgColor);
    getBoard(x+1+SNOWBALL_OFFSET,ballY)->set(bgColor);
    getBoard(x+1+SNOWBALL_OFFSET,ballY+1)->set(bgColor);

}

void Sign::snowballFight()
{
    sprintf(message, "Snowball Fights");
    this->sendStatus();

    RGBColor *bgColor = new RGBColor(0,0,10);
    RGBColor *fgColor = RGBColor::PURPLE;
    setDummyBackground(bgColor);
    int y=0;
    int x=8+SNOWBALL_OFFSET;

    x +=drawLetterSmall('S', fgColor, x,y) +1;
    x +=drawLetterSmall('N', fgColor, x,y) +1;
    x +=drawLetterSmall('O', fgColor, x,y) +1;
    x +=drawLetterSmall('W', fgColor, x,y) +1;

    x=11+SNOWBALL_OFFSET;
    y=11;
    x +=drawLetterSmall('B', fgColor, x,y) +1;
    x +=drawLetterSmall('A', fgColor, x,y) +1;
    x +=drawLetterSmall('L', fgColor, x,y) +1;
    x +=drawLetterSmall('L', fgColor, x,y) +1;

    y=SIGN_HEIGHT+2;
    x=10+SNOWBALL_OFFSET;
    //fight
    x +=drawLetterSmall('F', fgColor, x,y) +1;
    x +=drawLetterSmall('I', fgColor, x,y) +1;
    x +=drawLetterSmall('G', fgColor, x,y) +1;
    x +=drawLetterSmall('H', fgColor, x,y) +1;
    x +=drawLetterSmall('T', fgColor, x,y) +1;
    setDisplayPosition(0,0);
    sleep(2);

    y=0;
    while (y < 13)
    {
        setDisplayPosition(0,y++);
        gjhSleep(0.1);
    }
    /*
     * No sleep. moveBall will sleep
     */
    setDisplayPosition(0,y++);


    /*
     * Now draw snowmen and scroll down!
     */
    int snowmanY = SIGN_HEIGHT+15;
    drawSpecial(0+SNOWBALL_OFFSET,snowmanY,GRID_SNOWMEN);
    drawSpecial(33+SNOWBALL_OFFSET,snowmanY,GRID_SNOWMEN_REVERSE);

    for (int x=15; x<33; x++)
    {
        moveBall(x, bgColor, snowmanY);
        setDisplayPosition(0,y++);
    }
    while (y <= snowmanY)
    {
        setDisplayPosition(0,y++);
        gjhSleep(0.1);
    }
    redrawDisplay();

    for (int i = 0; i < 2; i++)
    {
        for (int x=15; x<33; x++)
        {
            moveBall(x, bgColor,snowmanY);
        }
        redrawDisplay();
        sleep(1);

        for (int x=32; x>14; x--)
        {
            moveBall(x, bgColor, snowmanY);
        }

        redrawDisplay();
        sleep(1);
    }

    /*
     * Fade to black;
     */
    int duration = 2;
    for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
    {
        getPixal(i)->fadeTo(0,0,0,duration);
    }
    sleep(duration+1);
    delete bgColor;
}

void Sign::scrollSanta()
{
    sprintf(message, "Scroll Santa");
    this->sendStatus();

    RGBColor *bgColor = new RGBColor(0,0,15);
    setDummyBackground(bgColor);
    int xPos = SIGN_WIDTH+18;
    drawSpecial(xPos,8,GRID_SLEIGH);
    xPos += 15;
    for (int i = 0; i < 3; i++)
    {
        drawSpecial(xPos,5,GRID_DEER_2);
        xPos+= 15;
    }
    drawSpecial(xPos,5,GRID_DEER_2_RED);

    xPos += 40;
    setDisplayPosition(xPos,0);

    // Start Scrolling
    while (xPos > 0)
    {
        xPos--;
        if (xPos < SIGN_WIDTH+7)
        {
            setDummyBackground(bgColor, 0,0,SIGN_WIDTH+17, SIGN_HEIGHT);
            drawSpecial(xPos,4, GRID_PRESENT_RED);  // Present #1
        }
        if (xPos < SIGN_WIDTH-7)
        {
            drawSpecial(xPos+14,4, GRID_PRESENT_BLUE);  // Present #2
        }
        if (xPos < SIGN_WIDTH-14*2+7)
        {
            drawSpecial(xPos+14*2,4, GRID_PRESENT_GREEN);  // PResent #3
        }

        if (xPos < SIGN_WIDTH-14*3+7)
        {
            drawSpecial(xPos+14*3,4, GRID_PRESENT_PURPLE);  // PResent #3
        }

        if (xPos < SIGN_WIDTH-14*4+7)
        {
            drawSpecial(xPos+14*4,4, GRID_PRESENT_GREEN);  // PResent #3
        }

        if (xPos < SIGN_WIDTH-14*5+7)
        {
            drawSpecial(xPos+14*5,4, GRID_PRESENT_BLUE);  // PResent #3
        }

        if (xPos < SIGN_WIDTH-14*6+7)
        {
            drawSpecial(xPos+14*6,4, GRID_PRESENT_RED);  // PResent #3
        }


        setDisplayPosition(xPos, 0);
        gjhSleep(0.05);
    }
    sleep(3);
    delete bgColor;

}


void Sign::testLines()
{
    double duration = 0.1;
    for (int i =0; i < SIGN_WIDTH; i++) // Should be SIGN_WIDTH
    {
        for (int j =0; j < SIGN_HEIGHT; j++)
        {
            getPixal(i,j)->set(RGBColor::RED);
        }
        gjhSleep(duration);
        for (int j =0; j < SIGN_HEIGHT; j++)
        {
            getPixal(i,j)->set(RGBColor::BLACK);
        }
    }

    for (int i =0; i < SIGN_HEIGHT; i++)
    {
        for (int j = 0; j < SIGN_WIDTH; j++)
        {
            getPixal(j,i)->set(RGBColor::GREEN);
        }
        gjhSleep(duration);
        for (int j = 0; j < SIGN_WIDTH; j++)
        {
            getPixal(j,i)->set(RGBColor::BLACK);
        }
    }


}

void Sign::test()
{

    //ALternate Green and Red
    if(0)
    {
        this->setDummyBackground(RGBColor::GREEN);
        this->setDisplayPosition(0,0);
        sleep(1);
        this->setDummyBackground(RGBColor::RED);
        this->setDisplayPosition(0,0);
        sleep(1);
    }

    if (0)
    {
        this->setBackground(RGBColor::YELLOW);
        sleep(5);
        this->setBackground(RGBColor::PURPLE);
        sleep(5);
        this->setBackground(RGBColor::UNKNOWN);
        sleep(5);
        this->setBackground(RGBColor::BLACK);
        sleep(5);
    }

    // Test Lines
    if(1)
    {
        getPixal(0,0)->set(RGBColor::WHITE);
        sleep(1);
        testLines();
    }

    if(0)
    {
        int x, y, picWidth, picHeight;
        std::string testPngPath = GregsConfig::getInstance().getResourcesPath() + "/orig/test.png";
        RGBPicture * picture = new RGBPicture((char*)testPngPath.c_str());
        picture->getSize(picWidth,picHeight);
        this->setDummyBackground(RGBColor::BLACK);
        for (x = 0; x < picWidth; x++)
        {
            for (y=0; y < picHeight; y++)
            {
                int r,g,b;
                picture->getRGB(x,y,r,g,b);
                this->getBoard(x,y)->set(r,g,b);
            }
        }

        this->setDisplayPosition(0,0);

        sleep(10);

    }


    if(0)
    {
        run();
    }

    if(0)
    {
        getPixal(10,10)->fadeTo(100,0,0,10.0);
        sleep(12);

        getPixal(10,10)->set(RGBColor::GREEN);
        sleep(2);

        getPixal(10,10)->fadeTo(100,100,100,10.0);
        sleep(5);
        getPixal(10,10)->set(0,0,100);
        sleep(1);

    }

    if (0)
    {
        //timeInfo->setSkipTimeCheck(true);


        /*
                RGBColor *bgColor = new RGBColor(0,0,15);
                setDummyBackground(bgColor);
                drawSpecial(0,5,SIGN_SLEIGH);
                drawSpecial(15,0,SIGN_DEER_2);
                drawSpecial(30,0,SIGN_DEER_2_RED);
                setDisplayPosition(0,0);
                sleep(60);
                delete bgColor;
        */

        candyCane();
        //flashSecondsToGo(4,1);
        //rotateSecondsToGo();
        //this->countdown();
        //this->fewTrees();
        //snowballFight();
        //scrollText(RGBColor::getRandom(), RGBColor::BLACK, generator->getMessage(), 0.04);
        //scrollText(RGBColor::PURPLE, RGBColor::BLACK, "MADE YOUR RESOLUTIONS FOR THE NEW YEAR?", 0.04);
        //run();
    }

    int betweenPixals = 2500;
    int betweenColors = 1;
    this->pixals[0]->set(100,100,100);
    sleep(1);
    this->pixals[0]->set(RGBColor::BLACK);


    if (0)
    {
        setDummyBackground(RGBColor::BLACK);
        setDisplayPosition(0,0);



        for (int x = 0; x < SIGN_WIDTH; x++)
        {
            for (int y = 0; y < SIGN_HEIGHT; y++)
            {
                getPixal(x,y)->set(100,0,0);
                usleep(betweenPixals);
            }
        }
        sleep(betweenColors);

        for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
        {
            this->pixals[i]->set(100,0,0);
            usleep(betweenPixals);
        }
        sleep(betweenColors);
        for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
        {
            this->pixals[i]->set(0,100,0);
            usleep(betweenPixals);
        }
        sleep(betweenColors);
        for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
        {
            this->pixals[i]->set(0,0,100);
            usleep(betweenPixals);
        }
        sleep(betweenColors);

        for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
        {
            this->pixals[i]->set(100,100,0);
            usleep(betweenPixals);
        }
        sleep(betweenColors);

        for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
        {
            pixals[i]->fade(100,100,0,100,0,0,betweenColors);
        }
        sleep(betweenColors*2);

        for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
        {
            pixals[i]->fade(100,0,0,0,100,0,betweenColors);
        }
        sleep(betweenColors*2);

        for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
        {
            pixals[i]->fade(0,100,0,0,0,100,betweenColors);
        }
        sleep(betweenColors*2);

        /*
        for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
        {
            pixals[i]->fade(0,0,100,100,100,100,betweenColors);
        }
        sleep(betweenColors*3);
        for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
        {
            pixals[i]->fade(100,100,100,0,0,0,betweenColors);
        }
        */
        for (int i = 0; i < TOTAL_SIGN_PIXALS; i++)
        {
            pixals[i]->fadeTo(0,0,0,betweenColors);
        }

        sleep(betweenColors);
        sleep(1);
    }
}
