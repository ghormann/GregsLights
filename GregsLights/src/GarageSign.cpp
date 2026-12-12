#include "../include/GarageSign.h"
#include <sstream>
#include <iostream>
#include <iomanip>
#include <vector>

GarageSign::GarageSign(DDPOutput *net, GregMQTT *mqtt) : GenericGrid(GARAGE_SIGN_WIDTH,GARAGE_SIGN_HEIGHT,GARAGE_SIGN_WIDTH,GARAGE_SIGN_HEIGHT), PowerCallbackInterface()
{
    this->mqtt = mqtt;
    mqtt->setPowerCallback(this);
    amps = 0;
    ampsChanged = true;
    popcornReady = false;
    popcornStep = 0;
    popcornLast = 0;
    this->generator = new MessageGenerator(TimeInfo::getInstance());


    int cnt = 0;

    //TODO Change me to a real network
    for (int y =0; y < GARAGE_SIGN_HEIGHT; y++)
    {
        for (int i = 0; i < GARAGE_SIGN_WIDTH; i++)
        {
            //int x = GARAGE_SIGN_WIDTH - i - 1;
            int x = i;
            int pos = y * GARAGE_SIGN_WIDTH + x;

            //std::cout << " Garage (" << x << ", " << y << ") POS: " << pos << std::endl;


            pixals[pos] = new RGBLight(net->getBulb(cnt), net->getBulb(cnt+1), net->getBulb(cnt+2));
            //pixals[pos] = new RGBLight(new DummyBulb(), new DummyBulb(), new DummyBulb());
            board[pos] = new RGBLight(new DummyBulb(), new DummyBulb(), new DummyBulb());

            cnt += 3;
        }
    }
}

GarageSign::~GarageSign()
{
// Todo
}


RGBLight *GarageSign::getBoard(int x, int y)
{
    if (x >= GARAGE_SIGN_WIDTH)
    {
        std::cout << "Illegal value of X for GarageSign getBoard" << std::endl;
        throw "Illegal value of X for GarageSign getBoard";
    }
    if (y >= GARAGE_SIGN_HEIGHT)
    {
        std::cout << "Illegal value of Y for GarageSign getBoard" << std::endl;
        throw "Illegal value of Y for GarageSign getBoard";
    }

    return board[(x*GARAGE_SIGN_HEIGHT) + y];

}
RGBLight *GarageSign::getPixal(int x, int y)
{
    if (x >= GARAGE_SIGN_WIDTH)
    {
        std::cout << "Illegal value of X for GarageSign getPixel" << std::endl;
        throw "Illegal value of X for GarageSign getPixel";
    }
    if (y >= GARAGE_SIGN_HEIGHT)
    {
        std::cout << "Illegal value of Y for GarageSign getPixel" << std::endl;
        throw "Illegal value of Y for GarageSign getPixel";
    }

    return pixals[(y*GARAGE_SIGN_WIDTH) + x];
}

void GarageSign::setCurrentPowerCallback(double dollars, double kwh)
{
    this->kwh = kwh;
    this->dollars = dollars;
    this->ampsChanged = true;
}

void GarageSign::setPowerCallback(double amps)
{
    this->amps = amps;
    this->ampsChanged = true;
}

// Note: Assumes Grid is already locked
void GarageSign::drawRadio(int radio_left) {
    std::string FM_STATION = "106.7FM";
    std::string RADIO = "RADIO STATION";
    setBackground(RGBColor::DARKGREEN, radio_left, 0, radio_left+128, GARAGE_SIGN_HEIGHT);
    this->writeTextNew(RGBColor::WHITE,radio_left,2, FM_STATION,false, 32);
    this->writeTextNew(RGBColor::WHITE,radio_left,32, RADIO,false, 16);

}

/*
 * Draws the popcorn text once and remembers it, along with the box it
 * covers. Kernels are never drawn inside that box, so the words stay
 * as easy to read as plain text.
 */
void GarageSign::setupPopcorn()
{
    std::string FREE = "FREE POPCORN TONIGHT";
    int top = GARAGE_SIGN_HEIGHT, bottom = 0, left = GARAGE_SIGN_WIDTH, right = 0;

    this->lockGrid();
    setBackground(RGBColor::BLACK);
    writeCentered(RGBColor::YELLOW, 15, FREE, 26);
    for (int y = 0; y < GARAGE_SIGN_HEIGHT; y++)
    {
        for (int x = 0; x < GARAGE_SIGN_WIDTH; x++)
        {
            RGBLight *light = getPixal(x, y);
            int pos = y * GARAGE_SIGN_WIDTH + x;
            popcornText[pos*3] = light->getRed();
            popcornText[pos*3+1] = light->getGreen();
            popcornText[pos*3+2] = light->getBlue();
            popcornBox[pos] = false;
            if (light->getRed() || light->getGreen() || light->getBlue())
            {
                top = (y < top ? y : top);
                bottom = (y > bottom ? y : bottom);
                left = (x < left ? x : left);
                right = (x > right ? x : right);
            }
        }
    }
    this->releaseGrid();

    // Two lights of space around the words
    for (int y = top - 2; y <= bottom + 2; y++)
    {
        for (int x = left - 2; x <= right + 2; x++)
        {
            if (x >= 0 && x < GARAGE_SIGN_WIDTH && y >= 0 && y < GARAGE_SIGN_HEIGHT)
            {
                popcornBox[y * GARAGE_SIGN_WIDTH + x] = true;
            }
        }
    }
    popcornReady = true;
}

// Note: Assumes Grid is already locked
void GarageSign::popcornPut(int x, int y, RGBColor *color)
{
    if (x < 0 || y < 0 || x >= GARAGE_SIGN_WIDTH || y >= GARAGE_SIGN_HEIGHT || popcornBox[y * GARAGE_SIGN_WIDTH + x])
    {
        return;
    }
    getPixal(x, y)->set(color);
}

/*
 * Moves every kernel one frame: seeds sit, pop, fly up and land on the bottom
 */
void GarageSign::stepPopcorn()
{
    int floor = GARAGE_SIGN_HEIGHT - 5;   // Just above the marquee

    if (rand() % 100 < 45)
    {
        PopcornKernel k;
        k.x = 6 + rand() % (GARAGE_SIGN_WIDTH - 12);
        k.y = floor;
        k.vx = ((rand() % 100) - 50) / 60.0;
        k.vy = -(3.0 + (rand() % 100) / 80.0);
        k.age = 0;
        k.popAt = 3 + rand() % 4;
        k.landed = 0;
        kernels.push_back(k);
    }

    for (unsigned int i = 0; i < kernels.size(); i++)
    {
        PopcornKernel &k = kernels[i];
        k.age++;
        if (k.age < k.popAt)
        {
            continue;   // Still a seed
        }
        if (k.landed)
        {
            k.landed++;
            continue;
        }
        k.x += k.vx;
        k.y += k.vy;
        k.vy += 0.18;   // Gravity
        if (k.y >= floor && k.vy > 0)
        {
            k.y = floor;
            k.landed = 1;
        }
    }

    // Landed kernels sit for a second, then go
    for (unsigned int i = 0; i < kernels.size(); )
    {
        if (kernels[i].landed > 20 || kernels[i].x < -5 || kernels[i].x > GARAGE_SIGN_WIDTH + 5)
        {
            kernels.erase(kernels.begin() + i);
        }
        else
        {
            i++;
        }
    }
}

// Note: Assumes Grid is already locked
void GarageSign::drawPopcornKernel(PopcornKernel &k)
{
    static const int puff[][2] = {{0,-1},{1,-1},{-1,0},{0,0},{1,0},{2,0},{-1,1},{0,1},{1,1},{0,2}};
    int x = (int) k.x;
    int y = (int) k.y;

    if (k.age < k.popAt)
    {
        // An orange seed
        popcornPut(x, y, RGBColor::ORANGE);
        popcornPut(x + 1, y, RGBColor::ORANGE);
    }
    else if (k.age < k.popAt + 2)
    {
        // POP!
        for (int i = -3; i <= 3; i++)
        {
            popcornPut(x + i, y, RGBColor::WHITE);
            popcornPut(x, y + i, RGBColor::WHITE);
        }
        popcornPut(x - 2, y - 2, RGBColor::YELLOW);
        popcornPut(x + 2, y - 2, RGBColor::YELLOW);
        popcornPut(x - 2, y + 2, RGBColor::YELLOW);
        popcornPut(x + 2, y + 2, RGBColor::YELLOW);
    }
    else
    {
        // A puffy white kernel with a buttery middle
        for (unsigned int i = 0; i < sizeof(puff) / sizeof(puff[0]); i++)
        {
            popcornPut(x + puff[i][0], y + puff[i][1], RGBColor::WHITE);
        }
        popcornPut(x, y, RGBColor::YELLOW);
    }
}

/*
 * Theater marquee: 2x2 bulbs around the edge, chasing clockwise.
 * Note: Assumes Grid is already locked
 */
void GarageSign::drawMarquee(int step, RGBColor *a, RGBColor *b)
{
    int spacing = 6;
    int across = GARAGE_SIGN_WIDTH / spacing;
    int down = GARAGE_SIGN_HEIGHT / spacing;
    int total = 2 * (across + down);

    for (int n = 0; n < total; n++)
    {
        RGBColor *c = ((n + step) % 3 == 0) ? RGBColor::BLACK : (((n + step) / 3) % 2 ? a : b);
        int x, y;
        if (n < across)                          // Top, left to right
        {
            x = n * spacing + 2;
            y = 0;
        }
        else if (n < across + down)              // Right side, down
        {
            x = GARAGE_SIGN_WIDTH - 2;
            y = (n - across) * spacing + 2;
        }
        else if (n < 2 * across + down)          // Bottom, right to left
        {
            x = (2 * across + down - 1 - n) * spacing + 2;
            y = GARAGE_SIGN_HEIGHT - 2;
        }
        else                                     // Left side, up
        {
            x = 0;
            y = (total - 1 - n) * spacing + 2;
        }
        setBackground(c, x, y, x + 2, y + 2);
    }
}

/*
 * FREE POPCORN TONIGHT in steady letters, with a chasing marquee around
 * the edge and kernels popping above and below the words. One call is
 * 1.5 seconds; the kernels carry over between calls so the popcorn
 * window looks like one animation.
 */
void GarageSign::showPopcorn()
{
    std::string FREE = "FREE POPCORN TONIGHT";
    sprintf(message, "Popping: %s", FREE.c_str());

    if (!popcornReady)
    {
        setupPopcorn();
    }
    // Starting fresh (not straight after the last call)
    if (time(NULL) - popcornLast > 2)
    {
        kernels.clear();
    }

    for (int frame = 0; frame < 30; frame++)
    {
        stepPopcorn();

        this->lockGrid();
        for (int pos = 0; pos < GARAGE_PIXELS; pos++)
        {
            pixals[pos]->set(popcornText[pos*3], popcornText[pos*3+1], popcornText[pos*3+2]);
        }
        for (unsigned int i = 0; i < kernels.size(); i++)
        {
            drawPopcornKernel(kernels[i]);
        }
        drawMarquee(popcornStep / 2, RGBColor::RED, RGBColor::WHITE);
        this->releaseGrid();

        popcornStep++;
        popcornLast = time(NULL);
        gridSleep(0.05);
    }
}

void GarageSign::showPower()
{
    int watts = amps * 115;
    std::string units = "Watts";
    std::string footer = "TO POWER THE LIGHTS";

    std::ostringstream powerMsg;

    if (watts < 1000)
    {
        powerMsg << "  ";
    }
    else if (watts < 10000)
    {
        powerMsg << " ";
    }
    powerMsg << watts;

    int radio_left = 0;
    int power_left = 134;

    // Switch sides every hour
    if ((TimeInfo::getInstance()->getHourOfDay() %2) == 0)
    {
        radio_left = 220;
        power_left = 0;
    }

    std::string msg = powerMsg.str();
    sprintf(message, "%s Watts", msg.c_str());

    this->lockGrid();
    this->setBackground(RGBColor::BLACK);
    drawRadio(radio_left);

    setBackground(RGBColor::DARKRED, power_left, 0,power_left+216, GARAGE_SIGN_HEIGHT);
    this->writeTextNew(RGBColor::WHITE,power_left+14,2,msg,false,32);
    this->writeTextNew(RGBColor::WHITE,power_left+111,2,units,false, 32);
    this->writeTextNew(RGBColor::WHITE,power_left+13,32, footer,false, 16);

    this->releaseGrid();

}
void GarageSign::showPowerToday()
{
    int power_left = 134;

    std::ostringstream todayMsg;
    std::ostringstream line2;
    todayMsg << "$" << std::setprecision(2);
    todayMsg << std::fixed << this->dollars;
    todayMsg << " Spent on";
    std::string m = todayMsg.str();
    this->lockGrid();

    setBackground(RGBColor::BLACK);
    drawRadio(0);

    setBackground(RGBColor::DARKRED, power_left, 0,power_left+216, GARAGE_SIGN_HEIGHT);
    this->writeTextNew(RGBColor::WHITE,power_left+14,2,m,false,24);

    if (kwh < 100)
    {
        line2 << std::setprecision(2) << std::fixed  << kwh;
    }
    else
    {
        line2 << std::setprecision(1) << std::fixed  << kwh;
    }
    line2 << " KWh Today";
    m = line2.str();
    this->writeTextNew(RGBColor::WHITE,power_left+14,26,m,false,24);
    this->releaseGrid();
    snprintf(message, sizeof(message), "%s %s", todayMsg.str().c_str(), m.c_str());

    gridSleep(0.5);

}

void GarageSign::showPowerTodayVideo()
{
    int power_left = 134;
    double duration = 0.06;
    int cnt = 0;
    int max = 174;
    std::string startsWith = "clark_Plug";
    std::vector<RGBPicture *> pics;

    RGBPicture::findStartsWith(startsWith, pics);
    std::vector<RGBPicture *>::iterator it;

    setBackground(RGBColor::BLACK);

    it = pics.begin();

    // Ever other time we want to show the back half of the moveie
    if ((timeInfo->getMinuteOfDay() % 2)  == 0)
    {
        max = 900;
        // Run off some pictures
        for (int i = 0; i < 175; i++)
        {
            if (it != pics.end())
            {
                it++;
            }
        }
    }

    for(; it != pics.end(); it++)
    {
        // decided not to display all images
        if (++cnt > max)
        {
            break;
        }
        RGBPicture * p = (*it);
        std::ostringstream todayMsg;
        std::ostringstream line2;
        todayMsg << "$" << std::setprecision(2);
        todayMsg << std::fixed << this->dollars;
        todayMsg << " Spent on";
        std::string m = todayMsg.str();
        this->lockGrid();

        this->showPictureNow(*p,20,0,false);
        setBackground(RGBColor::DARKRED, power_left, 0,power_left+216, GARAGE_SIGN_HEIGHT);
        this->writeTextNew(RGBColor::WHITE,power_left+14,2,m,false,24);

        if (kwh < 100)
        {
            line2 << std::setprecision(2) << std::fixed  << kwh;
        }
        else
        {
            line2 << std::setprecision(1) << std::fixed  << kwh;
        }
        line2 << " KWh Today";
        m = line2.str();
        this->writeTextNew(RGBColor::WHITE,power_left+14,26,m,false,24);
        this->releaseGrid();
        snprintf(message, sizeof(message), "%s %s", todayMsg.str().c_str(), m.c_str());

        gridSleep(duration);
    }
}


void GarageSign::run()
{
    TimeInfo *timeInfo = TimeInfo::getInstance();

    if (timeInfo->isDebug())
    {
        test();
        return;
    }

    // Not on douring the day
    if (!timeInfo->isDisplayHours())
    {
        sprintf(message, "Sleeping During the day (%02d)",
                timeInfo->getHourOfDay());
        setDummyBackground(RGBColor::BLACK);
        setDisplayPosition(0,0);
        sleep(2);
        return;
    }

    if (TimeInfo::getInstance()->isNoShow())
    {
        hallelujahRequested = false;
        showStartDate();
    }
    else
    {
        int secondsOfMinute = timeInfo->getSecondsOfDay();
        //printf("Num Seconds: %d\n", secondsOfMinute);

        // About to hit (or just hit) a milestone number on the clock
        int milestone = timeInfo->getNextMilestone(30);
        if (milestone < 0)
        {
            milestone = timeInfo->getRecentMilestone(timeInfo->getSecondsUntil(), MILESTONE_CELEBRATE_SECONDS);
        }
        int comingMilestone = timeInfo->getNextMilestone(15*60);

        if (milestone > 0)
        {
            showMilestone(milestone);
        }
        else if (hallelujahRequested)
        {
            hallelujahRequested = false;
            showHallelujah();
        }
        else if (mqtt->isPopcorn() &&  secondsOfMinute > 4 && secondsOfMinute < 20) {
            showPopcorn();
        }

        // Display Phone number between 21-33 seconds
        else if (secondsOfMinute >= 20 && secondsOfMinute < 28)
        {
            showTextNumber();
            sleepUnlessHallelujah(6.0);
        }
        // Milestone coming up soon
        else if (comingMilestone > 0 && secondsOfMinute >= 28 && secondsOfMinute < 40)
        {
            showMilestoneComing(comingMilestone);
            sleepUnlessHallelujah(6.0);
        }
        // Display Total power after 50 seconds
        else if (secondsOfMinute > 50)
        {
            showPowerToday();
        }
        else
        {
            // Display realtime power
            // Wait in a tight loop to update if
            // signalled.   Does waste a little CPU.
            for (int i = 0; i < 30; i++)
            {
                if (i ==0) {
                    // Always need to draw it once
                    showPower();
                }
                if (ampsChanged || hallelujahRequested)
                {
                    showPower();
                    ampsChanged = false;
                    break;
                }
                gjhSleep(0.1);
            }
        }

    }
}

void GarageSign::writeCentered(RGBColor *fgColor, int y, std::string text, int fontSize, int left, int width)
{
    int x = left + (width - getTextWidthNew(text, fontSize))/2;
    this->writeTextNew(fgColor, (x < left ? left : x), y, text, false, fontSize);
}

/*
 * Runs from ~30 seconds before a milestone until the celebration is over
 */
void GarageSign::showMilestone(int milestone)
{
    std::string number = MessageGenerator::formatNumber(milestone);
    RGBColor *colors[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::PURPLE, RGBColor::BLUE, RGBColor::ORANGE};
    int i = 0;
    int remaining = timeInfo->getSecondsUntil() - milestone;

    while (remaining > -MILESTONE_CELEBRATE_SECONDS)
    {
        std::ostringstream line2;
        this->lockGrid();
        if (remaining > 0)
        {
            snprintf(message, sizeof(message), "Milestone %s in %d", number.c_str(), remaining);
            setBackground(RGBColor::DARKGREEN);
            writeCentered(RGBColor::WHITE, 2, "Watch the clock hit " + number + "!", 22);
            line2 << remaining << (remaining == 1 ? " second" : " seconds");
            writeCentered(remaining <= 5 ? RGBColor::YELLOW : RGBColor::RED, 26, line2.str(), 20);
        }
        else
        {
            snprintf(message, sizeof(message), "Hit Milestone: %s", number.c_str());
            setBackground(RGBColor::BLACK);
            writeCentered(colors[i % 5], 0, "WE HIT " + number + "!", 32);
            line2 << "seconds until " << (timeInfo->isNewYears() ? "the New Year" : "Christmas");
            writeCentered(RGBColor::WHITE, 32, line2.str(), 14);

            // Twinkle
            for (int j = 0; j < 60; j++)
            {
                getPixal(rand() % GARAGE_SIGN_WIDTH, rand() % GARAGE_SIGN_HEIGHT)->set(RGBColor::WHITE);
            }
            i++;
        }
        this->releaseGrid();
        gridSleep(remaining > 0 ? 0.25 : 0.4);
        remaining = timeInfo->getSecondsUntil() - milestone;
    }
}

void GarageSign::showMilestoneComing(int milestone)
{
    std::ostringstream line2;
    line2 << "seconds until " << (timeInfo->isNewYears() ? "the New Year" : "Christmas");

    std::string line1 = "At " + generator->getMilestoneTime(milestone) + " watch the clock hit";
    std::string bottom = MessageGenerator::formatNumber(milestone) + " " + line2.str();

    this->lockGrid();
    this->setBackground(RGBColor::DARKGREEN);
    writeCentered(RGBColor::WHITE, 2, line1, 20);
    writeCentered(RGBColor::RED, 24, bottom, 20);
    this->releaseGrid();

    snprintf(message, sizeof(message), "%s", line1.c_str());
}

/*
 * Clark Griswold plugs in his lights (asked for by the snowmen)
 */
void GarageSign::requestHallelujah()
{
    hallelujahRequested = true;
}

void GarageSign::sleepUnlessHallelujah(double seconds)
{
    for (double t = 0; t < seconds && !hallelujahRequested; t += 0.1)
    {
        gjhSleep(0.1);
    }
}

/*
 * A string of twinkle lights lights up around the edge, then Hallelujah!
 */
void GarageSign::showHallelujah()
{
    RGBColor *colors[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::BLUE, RGBColor::YELLOW, RGBColor::ORANGE, RGBColor::PURPLE};
    std::string text = "HALLELUJAH!";
    int spacing = 8;
    int bulbs = GARAGE_SIGN_WIDTH / spacing;

    sprintf(message, "Hallelujah");
    for (int frame = 0; frame < 40; frame++)
    {
        int lit = (frame < 10 ? (frame + 1) * bulbs / 10 : bulbs);  // Plugging in
        this->lockGrid();
        setBackground(RGBColor::BLACK);
        if (frame >= 10)
        {
            writeCentered(colors[(frame / 3) % 6], 6, text, 30);
        }
        for (int i = 0; i < lit; i++)
        {
            RGBColor *c = colors[(i + frame / 2) % 6];  // Chase
            int x = i * spacing + spacing / 2;
            setBackground(c, x, 0, x + 2, 2);
            setBackground(c, GARAGE_SIGN_WIDTH - x - 2, GARAGE_SIGN_HEIGHT - 2, GARAGE_SIGN_WIDTH - x, GARAGE_SIGN_HEIGHT);
        }
        this->releaseGrid();
        gjhSleep(0.1);
    }
}

void GarageSign::showTextNumber()
{
    std::string top = "Text your First Name to";
    std::string num = "888-887-1423";
    std::string bottom = "to become part of the display";
    this->lockGrid();
    this->setBackground(RGBColor::DARKGREEN);
    this->writeTextNew(RGBColor::RED,2,2,top, false,20);
    this->writeTextNew(RGBColor::WHITE,222,2,num, false,20);
    this->writeTextNew(RGBColor::RED,44,24,bottom, false,20);
    this->releaseGrid();

    snprintf(message, sizeof(message), "%s %s", top.c_str(), num.c_str());

}

void GarageSign::showStartDate()
{
    std::string s = generator->getStartDate();
    this->writeTextNew(RGBColor::getRandom(),0,2, s,false,20);
    snprintf(message, sizeof(message), "%s", s.c_str());
    gjhSleep(3.0);

    int i = rand() % 3;
    switch(i)
    {
    case 0:
        wipeDown(RGBColor::BLACK, 0.1);
        break;
    case 1:
        wipeToRight(RGBColor::BLACK, 0.005);
        gjhSleep(1.0);
        break;
    case 2:
        gjhSleep(1.0);
        break;
    }
}

void GarageSign::test()
{
    setDummyBackground(RGBColor::BLACK);
    this->writeText(RGBColor::WHITE,0,0, "66",false, 2);
    /*
        getPixal(0,0)->set(RGBColor::GREEN);
        getPixal(GARAGE_SIGN_WIDTH-1,0)->set(RGBColor::PURPLE);
        getPixal(1,1)->set(RGBColor::BLUE);
        getPixal(0,1)->set(RGBColor::WHITE);
        getPixal(0,2)->set(RGBColor::WHITE);
        getPixal(0,3)->set(RGBColor::WHITE);
        getPixal(0,4)->set(RGBColor::WHITE);
        getPixal(0,5)->set(RGBColor::WHITE);
        getPixal(0,GARAGE_SIGN_HEIGHT - 1)->set(RGBColor::WHITE);
        getPixal(GARAGE_SIGN_WIDTH - 1,GARAGE_SIGN_HEIGHT - 1)->set(RGBColor::WHITE);
    */
    //showPower();
    sleep(2);

}
