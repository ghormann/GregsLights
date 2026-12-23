#include "../include/GarageSign.h"
#include <sstream>
#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>

GarageSign::GarageSign(DDPOutput *net, GregMQTT *mqtt) : GenericGrid(GARAGE_SIGN_WIDTH,GARAGE_SIGN_HEIGHT,GARAGE_SIGN_WIDTH,GARAGE_SIGN_HEIGHT), PowerCallbackInterface()
{
    this->mqtt = mqtt;
    mqtt->setPowerCallback(this);
    amps = 0;
    ampsChanged = true;
    popcornReady = false;
    popcornStep = 0;
    popcornLast = 0;
    radioState = RADIO_ANIMATIONS - 1;  // First draw moves on to the equalizer
    radioStart = 0;
    radioLast = 0;
    radioEqFrame = -1;
    radioReady = false;
    for (int b = 0; b < RADIO_EQ_BARS; b++)
    {
        radioLevel[b] = 0;
        radioPeak[b] = 0;
    }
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

static double radioNow()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

// The radio and power panels swap sides every hour
int GarageSign::getRadioLeft()
{
    return ((TimeInfo::getInstance()->getHourOfDay() % 2) == 0) ? 220 : 0;
}

/*
 * Radio animation state machine: EQUALIZER -> NOTES -> TOWER -> EQUALIZER.
 * Moves on when the panel comes back after another screen, or when one
 * animation has run RADIO_ANIMATION_SECONDS.
 */
void GarageSign::nextRadioAnimation(double now)
{
    radioState = (radioState + 1) % RADIO_ANIMATIONS;
    radioStart = now;
    radioEqFrame = -1;
    for (int b = 0; b < RADIO_EQ_BARS; b++)
    {
        radioLevel[b] = 0;
        radioPeak[b] = 0;
    }
}

// Note: Assumes Grid is already locked
void GarageSign::radioPut(int radio_left, int x, int y, RGBColor *color)
{
    if (x < 0 || x >= RADIO_WIDTH || y < RADIO_ANIM_TOP || y > RADIO_ANIM_BOTTOM)
    {
        return;
    }
    getPixal(radio_left + x, y)->set(color);
}

/*
 * Bouncing bars, taller for the bass on the left, with red peaks that fall.
 * Note: Assumes Grid is already locked
 */
void GarageSign::drawRadioEqualizer(int radio_left, int frame)
{
    int tallest = RADIO_ANIM_BOTTOM - RADIO_ANIM_TOP;

    // Bars move once per frame, however often the panel is redrawn
    if (frame != radioEqFrame)
    {
        radioEqFrame = frame;
        for (int b = 0; b < RADIO_EQ_BARS; b++)
        {
            double target = (rand() % 100) / 100.0 * (tallest - b * 0.6);
            radioLevel[b] = radioLevel[b] * 0.35 + target * 0.65;
            radioPeak[b] = (radioLevel[b] > radioPeak[b] ? radioLevel[b] : radioPeak[b] - 0.7);
        }
    }

    for (int b = 0; b < RADIO_EQ_BARS; b++)
    {
        int h = (int) lround(radioLevel[b]);
        int peak = (int) lround(radioPeak[b]);
        int x0 = b * 8 + 1;
        for (int i = 0; i < h; i++)
        {
            RGBColor *c = (i < 10 ? RGBColor::WHITE : (i < 16 ? RGBColor::YELLOW : RGBColor::RED));
            for (int x = 0; x < 6; x++)
            {
                radioPut(radio_left, x0 + x, RADIO_ANIM_BOTTOM - i, c);
            }
        }
        for (int x = 0; x < 6; x++)
        {
            radioPut(radio_left, x0 + x, RADIO_ANIM_BOTTOM - peak, RGBColor::RED);
        }
    }
}

/*
 * Music notes drifting to the right and bobbing. Each X is 2x2 lights.
 * Note: Assumes Grid is already locked
 */
void GarageSign::drawRadioNotes(int radio_left, int frame)
{
    static const char *beamed[] = {"  XXXXXX", "  X    X", "  X    X", "  X    X", "  X    X", "XXX  XXX", "XXX  XXX", NULL};
    static const char *eighth[] = {"  X  ", "  XX ", "  X X", "  X  ", "  X  ", "XXX  ", "XXX  ", NULL};
    RGBColor *colors[] = {RGBColor::WHITE, RGBColor::YELLOW, RGBColor::RED, RGBColor::WHITE};

    for (int n = 0; n < 4; n++)
    {
        const char **note = (n % 2 ? eighth : beamed);
        int x0 = ((frame * 2 + n * 40) % 168) - 20;
        int y0 = 29 + (int) lround(2.0 * sin((frame + n * 7) * 0.35));
        for (int r = 0; note[r] != NULL; r++)
        {
            for (int k = 0; note[r][k] != 0; k++)
            {
                if (note[r][k] != 'X')
                {
                    continue;
                }
                for (int d = 0; d < 4; d++)
                {
                    radioPut(radio_left, x0 + k * 2 + d % 2, y0 + r * 2 + d / 2, colors[n]);
                }
            }
        }
    }
}

/*
 * Radio tower with a blinking light and signal arcs going out each side.
 * Note: Assumes Grid is already locked
 */
void GarageSign::drawRadioTower(int radio_left, int frame)
{
    int cx = RADIO_WIDTH / 2;
    int tip = 29;

    for (int y = tip + 2; y <= RADIO_ANIM_BOTTOM; y++)
    {
        int half = (y - tip) / 3;
        radioPut(radio_left, cx - half, y, RGBColor::WHITE);
        radioPut(radio_left, cx + half, y, RGBColor::WHITE);
        if ((y - tip) % 4 == 0)
        {
            for (int x = cx - half; x <= cx + half; x++)
            {
                radioPut(radio_left, x, y, RGBColor::WHITE);
            }
        }
    }

    RGBColor *lamp = ((frame / 5) % 2 ? RGBColor::RED : RGBColor::BLACK);
    radioPut(radio_left, cx, tip, lamp);
    radioPut(radio_left, cx + 1, tip, lamp);
    radioPut(radio_left, cx, tip + 1, lamp);
    radioPut(radio_left, cx + 1, tip + 1, lamp);

    for (int ring = 0; ring < 4; ring++)
    {
        int r = 6 + ((frame * 2 + ring * 14) % 56);
        RGBColor *c = (r < 25 ? RGBColor::YELLOW : (r < 45 ? RGBColor::WHITE : RGBColor::RED));
        for (int dy = -r; dy <= r; dy++)
        {
            int dx = (int) lround(sqrt((double) (r * r - dy * dy)));
            if (dx < abs(dy) * 1.3)
            {
                continue;   // Only the side arcs: ((( )))
            }
            radioPut(radio_left, cx - dx, tip + dy, c);
            radioPut(radio_left, cx + 1 + dx, tip + dy, c);
        }
    }
}

/*
 * 106.7FM with the current radio animation under it. Call it every 0.1
 * seconds or so to keep the animation moving.
 * Note: Assumes Grid is already locked
 */
void GarageSign::drawRadio(int radio_left) {
    double now = radioNow();

    if (!radioReady)
    {
        // Draw the words once and keep them
        std::string FM_STATION = "106.7FM";
        setBackground(RGBColor::DARKGREEN, radio_left, 0, radio_left+RADIO_WIDTH, GARAGE_SIGN_HEIGHT);
        this->writeTextNew(RGBColor::WHITE,radio_left,2, FM_STATION,false, 32);
        for (int y = 0; y < GARAGE_SIGN_HEIGHT; y++)
        {
            for (int x = 0; x < RADIO_WIDTH; x++)
            {
                RGBLight *light = getPixal(radio_left + x, y);
                int pos = (y * RADIO_WIDTH + x) * 3;
                radioText[pos] = light->getRed();
                radioText[pos+1] = light->getGreen();
                radioText[pos+2] = light->getBlue();
            }
        }
        radioReady = true;
    }

    if (now - radioLast > RADIO_NEW_SCREEN_SECONDS || now - radioStart >= RADIO_ANIMATION_SECONDS)
    {
        nextRadioAnimation(now);
    }
    radioLast = now;

    for (int y = 0; y < GARAGE_SIGN_HEIGHT; y++)
    {
        for (int x = 0; x < RADIO_WIDTH; x++)
        {
            int pos = (y * RADIO_WIDTH + x) * 3;
            getPixal(radio_left + x, y)->set(radioText[pos], radioText[pos+1], radioText[pos+2]);
        }
    }

    // Frames come from the clock, so extra redraws don't speed it up
    int frame = (int) ((now - radioStart) * 10);
    switch (radioState)
    {
    case RADIO_EQUALIZER:
        drawRadioEqualizer(radio_left, frame);
        break;
    case RADIO_NOTES:
        drawRadioNotes(radio_left, frame);
        break;
    case RADIO_TOWER:
        drawRadioTower(radio_left, frame);
        break;
    }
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

    // Switch sides every hour
    int radio_left = getRadioLeft();
    int power_left = (radio_left == 0 ? 134 : 0);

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
    int radio_left = getRadioLeft();
    int power_left = (radio_left == 0 ? 134 : 0);

    std::ostringstream todayMsg;
    std::ostringstream line2;
    todayMsg << "$" << std::setprecision(2);
    todayMsg << std::fixed << this->dollars;
    todayMsg << " Spent on";
    std::string m = todayMsg.str();
    this->lockGrid();

    setBackground(RGBColor::BLACK);
    drawRadio(radio_left);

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

    // Keep the radio animation moving
    for (int i = 0; i < 5; i++)
    {
        gridSleep(0.1);
        this->lockGrid();
        drawRadio(radio_left);
        this->releaseGrid();
    }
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
        MidnightPhase phase = timeInfo->getMidnightPhase();
        if (phase == MIDNIGHT_READY)
        {
            showMidnightReady();
            return;
        }
        if (phase == MIDNIGHT_COUNT)
        {
            showMidnightCount();
            return;
        }
        if (phase == MIDNIGHT_CELEBRATE)
        {
            showFireworks();
            return;
        }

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
        // Last hour: a countdown instead of the power
        else if (timeInfo->getSecondsUntil() > 0 && timeInfo->getSecondsUntil() < CLOCK_SECONDS_ONLY)
        {
            showLastHour();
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
                else
                {
                    // Keep the radio animation moving
                    this->lockGrid();
                    drawRadio(getRadioLeft());
                    this->releaseGrid();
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
            std::string note = MessageGenerator::getMilestoneNote(milestone);
            if (!note.empty())
                line2 << note;
            else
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
        gridSleep(timeInfo->untilSecondChange(remaining > 0 ? 0.25 : 0.4));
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
 * The last hour: MM:SS to go next to the radio panel, in place of the
 * power. The line under it takes turns with the next milestone if one
 * is coming. Draws for about a second; call it again.
 */
void GarageSign::showLastHour()
{
    int radio_left = getRadioLeft();
    int left = (radio_left == 0 ? 134 : 0);
    const int width = 216;
    int shown = -1;

    for (int i = 0; i < 10 && !hallelujahRequested; i++)
    {
        int until = timeInfo->getSecondsUntil();
        this->lockGrid();
        if (until != shown)
        {
            shown = until;
            char count[20];
            snprintf(count, sizeof(count), "%d:%02d", until / 60, until % 60);

            std::string footer;
            int coming = timeInfo->getNextMilestone(15*60);
            if (coming > 0 && (until / 5) % 2 == 0)
            {
                footer = "NEXT MILESTONE " + generator->getMilestoneTime(coming);
            }
            else if (timeInfo->isNewYears())
            {
                footer = "TO GO UNTIL " + std::to_string(timeInfo->getNextYear());
            }
            else
            {
                footer = "TO GO UNTIL CHRISTMAS";
            }
            int size = 16;
            while (size > 10 && getTextWidthNew(footer, size) > width - 8)
                size--;

            this->setBackground(RGBColor::BLACK);
            setBackground(RGBColor::DARKRED, left, 0, left + width, GARAGE_SIGN_HEIGHT);
            writeCentered(RGBColor::WHITE, 2, count, 32, left, width);
            writeCentered(RGBColor::WHITE, 32, footer, size, left, width);
            snprintf(message, sizeof(message), "%s to go", count);
        }
        drawRadio(radio_left);
        this->releaseGrid();
        gjhSleep(timeInfo->untilSecondChange(0.1));
    }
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

/*
 * Draws text once with TrueType (too slow to do every frame) and keeps how
 * lit each light is, so frames can put it on top in any color
 */
void GarageSign::setMidnightText(const std::string &text, int fontSize, int y, const std::string &text2, int fontSize2, int y2)
{
    char key[300];
    snprintf(key, sizeof(key), "%s/%d/%d/%s/%d/%d", text.c_str(), fontSize, y, text2.c_str(), fontSize2, y2);
    if (midnightTextKey == key)
        return;
    midnightTextKey = key;

    this->lockGrid();
    setBackground(RGBColor::BLACK);
    if (!text.empty())
        writeCentered(RGBColor::WHITE, y, text, fontSize);
    if (!text2.empty())
        writeCentered(RGBColor::WHITE, y2, text2, fontSize2);
    for (int pos = 0; pos < GARAGE_PIXELS; pos++)
    {
        midnightText[pos] = pixals[pos]->getRed();   // Bulbs stop at 100
    }
    this->releaseGrid();
}

/*
 * The text from setMidnightText() on top of whatever is drawn
 * Note: Assumes Grid is already locked
 */
void GarageSign::drawMidnightText(RGBColor *color)
{
    for (int pos = 0; pos < GARAGE_PIXELS; pos++)
    {
        int lit = midnightText[pos];
        if (lit > 0)
        {
            pixals[pos]->set(color->getRed() * lit / 100, color->getGreen() * lit / 100, color->getBlue() * lit / 100);
        }
    }
}

/*
 * The fuse burns along the bottom towards a firecracker while we get
 * everyone ready to count
 */
void GarageSign::showMidnightReady()
{
    const int crackerWidth = 32, crackerHeight = 24, fuseY = 37;
    int crackerX = GARAGE_SIGN_WIDTH - crackerWidth - 2;
    char line[80];

    while (timeInfo->getMidnightPhase() == MIDNIGHT_READY)
    {
        double until = timeInfo->getSecondsUntilExact();
        if (until > MIDNIGHT_COUNT_SECONDS + 35)
            snprintf(line, sizeof(line), "Get ready to count down from %d!", MIDNIGHT_COUNT_SECONDS);
        else
            snprintf(line, sizeof(line), "Count with us... nice and LOUD!");
        setMidnightText(line, 22, 0);
        snprintf(message, sizeof(message), "Midnight: Get Ready (%d)", timeInfo->getSecondsUntil());

        this->lockGrid();
        setBackground(RGBColor::BLACK);
        drawMidnightText(RGBColor::WHITE);
        drawFuse(4, crackerX - 1, fuseY, 4, fuseBurnt(until));
        drawFirecracker(crackerX, fuseY, crackerWidth, crackerHeight);
        this->releaseGrid();
        gjhSleep(timeInfo->untilSecondChange(0.04));
    }
}

/*
 * A huge number for each second. Like the sign and the large grid, it
 * flashes in when the clock changes, then a ring of its color grows out.
 */
void GarageSign::showMidnightCount()
{
    while (timeInfo->getMidnightPhase() == MIDNIGHT_COUNT)
    {
        double until = timeInfo->getSecondsUntilExact();
        int n = (int) ceil(until);
        if (n < 1)
            n = 1;
        double frac = n - until;   // 0 right when the number changes
        RGBColor *color = countdownColor(n);
        setMidnightText(std::to_string(n), 60, 3);
        snprintf(message, sizeof(message), "Midnight: %d", n);

        this->lockGrid();
        if (frac < 0.12)
        {
            setBackground(color);
            drawMidnightText(RGBColor::BLACK);
        }
        else
        {
            setBackground(RGBColor::BLACK);
            // Starts just outside the number
            double radius = getTextWidthNew(std::to_string(n), 60) / 2 + 4 + (frac - 0.12) * GARAGE_SIGN_WIDTH / 2;
            drawCircle(GARAGE_SIGN_WIDTH / 2, GARAGE_SIGN_HEIGHT / 2, radius, color);
            drawCircle(GARAGE_SIGN_WIDTH / 2, GARAGE_SIGN_HEIGHT / 2, radius - 3, RGBColor::BLACK);
            drawMidnightText(color);
        }
        this->releaseGrid();
        gjhSleep(timeInfo->untilSecondChange(0.03));
    }
}

/*
 * Zero! For as long as the midnight song:
 *   - fireworks across the whole sign, with the greeting on top
 *   - from MIDNIGHT_ACT2_SECONDS, the greeting in other languages over
 *     gentler fireworks
 *   - from MIDNIGHT_ACT3_SECONDS, rockets faster and faster until
 *     MIDNIGHT_FINALE_SECONDS, when the last bursts leave the greeting
 *     written in sparks
 */
void GarageSign::showFireworks()
{
    static const char *christmas[][2] = {{"Feliz Navidad!", "Spanish"}, {"Joyeux Noël!", "French"},
        {"Frohe Weihnachten!", "German"}, {"Buon Natale!", "Italian"}, {"Feliz Natal!", "Portuguese"},
        {"Vrolijk Kerstfeest!", "Dutch"}, {"God Jul!", "Swedish"}, {"Mele Kalikimaka!", "Hawaiian"},
        {"Nollaig Shona!", "Irish"}, {"Merry Christmas!", "...and from all of us"}};
    static const char *newYears[][2] = {{"¡Feliz Año Nuevo!", "Spanish"}, {"Bonne Année!", "French"},
        {"Frohes neues Jahr!", "German"}, {"Felice Anno Nuovo!", "Italian"}, {"Feliz Ano Novo!", "Portuguese"},
        {"Gelukkig Nieuwjaar!", "Dutch"}, {"Gott Nytt År!", "Swedish"}, {"Hauoli Makahiki Hou!", "Hawaiian"},
        {"Athbhliain Faoi Mhaise!", "Irish"}, {"Happy New Year!", "...and from all of us"}};
    RGBColor *languageColors[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::YELLOW, RGBColor::BLUE, RGBColor::PURPLE, RGBColor::ORANGE};
    RGBColor *greetingColors[] = {RGBColor::RED, RGBColor::GREEN};
    bool newYear = timeInfo->isNewYears();
    std::string greeting = (newYear ? "HAPPY NEW YEAR!" : "MERRY CHRISTMAS!");
    std::string second = (newYear ? "Welcome to " + std::to_string(timeInfo->getNextYear()) + "!"
                          : "Thanks for counting with us!");
    int frame = 0;
    bool finale = false;

    // Start with a sky full
    fireworks.clear();
    burstFirework(60, 16, 60);
    burstFirework(176, 12, 80);
    burstFirework(292, 18, 60);

    while (timeInfo->getMidnightPhase() == MIDNIGHT_CELEBRATE)
    {
        double since = -timeInfo->getSecondsUntilExact();
        RGBColor *textColor = RGBColor::WHITE;

        if (since < MIDNIGHT_ACT2_SECONDS)
        {
            snprintf(message, sizeof(message), "Midnight: Fireworks");
            // A new rocket every half second or so
            if (frame % 12 == 0 || rand() % 25 == 0)
                launchRocket();

            // The greeting after the first bursts, then swap every 6 seconds
            bool first = ((int)(since / 6) % 2 == 0);
            if (since < 1.2)
                setMidnightText("", 30, 0);
            else if (first)
                setMidnightText(greeting, 28, 12);   // Leaves room around it for the fireworks
            else
                setMidnightText(second, 26, 9);
            if (first)
                textColor = greetingColors[(int) since % 2];
        }
        else if (since < MIDNIGHT_ACT3_SECONDS)
        {
            // Around the world, 6 seconds each, with a few fireworks
            int i = (int)((since - MIDNIGHT_ACT2_SECONDS) / 6) % 10;
            std::string phrase = (newYear ? newYears[i][0] : christmas[i][0]);
            std::string language = (newYear ? newYears[i][1] : christmas[i][1]);
            int size = 28;
            while (size > 16 && getTextWidthNew(phrase, size) > GARAGE_SIGN_WIDTH - 10)
                size--;
            setMidnightText(phrase, size, 3, language, 13, 33);
            textColor = languageColors[i % 6];
            snprintf(message, sizeof(message), "Midnight: %s", phrase.c_str());
            if (frame % 40 == 0)
                launchRocket();
        }
        else if (since < MIDNIGHT_FINALE_SECONDS)
        {
            // The grand finale: faster and faster
            snprintf(message, sizeof(message), "Midnight: Grand Finale");
            setMidnightText("", 30, 0);
            int every = (int) fmax(2, 12 - (since - MIDNIGHT_ACT3_SECONDS) / 4);
            if (frame % every == 0)
                launchRocket();
        }
        else if (!finale)
        {
            // The last bursts leave the greeting behind in sparks
            finale = true;
            snprintf(message, sizeof(message), "Midnight: Finale");
            setMidnightText("", 30, 0);
            for (int k = 0; k < 5; k++)
                burstFirework(35 + k * 70, 10 + rand() % 20, 90);
            if (newYear)
                sparkleWords(std::to_string(timeInfo->getNextYear()), 44, 1);
            else
                sparkleWords("MERRY CHRISTMAS!", 30, 8);
        }
        stepFireworks();

        this->lockGrid();
        setBackground(RGBColor::BLACK);
        drawFireworks();
        drawMidnightText(textColor);
        this->releaseGrid();

        frame++;
        gjhSleep(0.04);
    }
    fireworks.clear();
}

/*
 * Words made of sparks that stay put, twinkle, then fade out
 */
void GarageSign::sparkleWords(const std::string &text, int fontSize, int y)
{
    RGBColor *christmas[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::WHITE, RGBColor::YELLOW};
    RGBColor *rainbow[] = {RGBColor::RED, RGBColor::YELLOW, RGBColor::BLUE, RGBColor::PURPLE};
    bool newYear = timeInfo->isNewYears();
    setMidnightText(text, fontSize, y);
    for (int x = 0; x < GARAGE_SIGN_WIDTH; x++)
    {
        for (int yy = 0; yy < GARAGE_SIGN_HEIGHT; yy++)
        {
            if (midnightText[yy * GARAGE_SIGN_WIDTH + x] < 50)
                continue;
            Firework f;
            f.x = x;
            f.y = yy;
            f.vx = f.vy = 0;
            f.age = -(rand() % 8);   // Appear over a few frames
            f.life = (int)((MIDNIGHT_CELEBRATE_SECONDS - MIDNIGHT_FINALE_SECONDS - 0.5) / 0.04);
            f.color = (newYear ? rainbow : christmas)[rand() % 4];
            f.rocket = false;
            f.hold = true;
            fireworks.push_back(f);
        }
    }
    setMidnightText("", 30, 0);
}

/*
 * A rocket from the bottom that bursts near the top
 */
void GarageSign::launchRocket()
{
    Firework f;
    f.x = 10 + rand() % (GARAGE_SIGN_WIDTH - 20);
    f.y = GARAGE_SIGN_HEIGHT - 1;
    f.vx = (rand() % 61 - 30) / 100.0;
    f.vy = -(1.1 + (rand() % 50) / 100.0);
    f.age = 0;
    f.life = 80;
    f.color = RGBColor::ORANGE;
    f.rocket = true;
    f.hold = false;
    fireworks.push_back(f);
}

void GarageSign::burstFirework(double x, double y, int count)
{
    RGBColor *colors[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::BLUE, RGBColor::YELLOW,
                          RGBColor::PURPLE, RGBColor::ORANGE, RGBColor::WHITE};
    RGBColor *a = colors[rand() % 7];
    RGBColor *b = (rand() % 3 == 0 ? colors[rand() % 7] : a);   // Some are two colors
    for (int i = 0; i < count; i++)
    {
        double angle = (rand() % 628) / 100.0;
        double speed = 0.35 + (rand() % 90) / 100.0;
        Firework f;
        f.x = x;
        f.y = y;
        f.vx = speed * cos(angle);
        f.vy = speed * sin(angle);
        f.age = 0;
        f.life = 25 + rand() % 16;
        f.color = (i % 2 ? a : b);
        f.rocket = false;
        f.hold = false;
        fireworks.push_back(f);
    }
}

void GarageSign::stepFireworks()
{
    std::vector<Firework> next;
    std::vector<std::pair<double, double>> bursts;
    for (auto &f : fireworks)
    {
        f.age++;
        if (f.hold)
        {
            if (f.age < f.life)
                next.push_back(f);
            continue;
        }
        f.x += f.vx;
        f.y += f.vy;
        if (f.rocket)
        {
            f.vy += 0.03;
            if (f.vy > -0.15)
            {
                bursts.push_back({f.x, f.y});   // Top of its climb
                continue;
            }
        }
        else
        {
            f.vx *= 0.95;
            f.vy = f.vy * 0.95 + 0.015;
        }
        if (f.age < f.life)
            next.push_back(f);
    }
    fireworks.swap(next);
    for (auto &b : bursts)
        burstFirework(b.first, b.second, 40 + rand() % 30);
}

/*
 * Note: Assumes Grid is already locked
 */
void GarageSign::drawFireworks()
{
    for (auto &f : fireworks)
    {
        int x = (int) round(f.x), y = (int) round(f.y);
        if (f.age < 0)
            continue;
        if (f.hold)
        {
            // Twinkle, and fade over the last 40%
            double fade = (f.age < f.life * 0.6 ? 1.0 : 1.0 - (f.age - f.life * 0.6) / (f.life * 0.4));
            if (rand() % 12 == 0 || (fade < 0.5 && rand() % 3 == 0))
                putPixel(x, y, rand() % 2 ? RGBColor::WHITE : RGBColor::BLACK);
            else
            {
                fade = (fade < 0.3 ? 0.3 : fade);
                RGBColor c((int)(f.color->getRed() * fade), (int)(f.color->getGreen() * fade), (int)(f.color->getBlue() * fade));
                putPixel(x, y, &c);
            }
            continue;
        }
        if (f.rocket)
        {
            // Bright head with a short tail
            putPixel(x, y, RGBColor::WHITE);
            putPixel((int) round(f.x - f.vx * 2), (int) round(f.y - f.vy * 2), RGBColor::ORANGE);
            putPixel((int) round(f.x - f.vx * 4), (int) round(f.y - f.vy * 4), RGBColor::ORANGE);
            continue;
        }

        // Bright, then fades and twinkles out at the end
        double fade = (f.age < f.life * 0.6 ? 1.0 : 1.0 - (f.age - f.life * 0.6) / (f.life * 0.4));
        if (fade < 0.3 && rand() % 2 == 0)
            continue;
        if (f.age > f.life * 0.6 && rand() % 5 == 0)
        {
            putPixel(x, y, RGBColor::WHITE);
            continue;
        }
        fade = (fade < 0.4 ? 0.4 : fade);
        RGBColor c((int)(f.color->getRed() * fade), (int)(f.color->getGreen() * fade), (int)(f.color->getBlue() * fade));
        putPixel(x, y, &c);
    }
}
