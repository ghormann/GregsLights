#include "../include/CountdownClock.h"
#include <math.h>
#include <stdlib.h>

CountdownClock::CountdownClock(bool skip_time_check, bool show_new_year, E131Network *net[], GregMQTT *mqtt)
{
    this->mqtt = mqtt;
    this->active = false;
    this->reset = true;
    this->sparkel = false;
    this->celebrating = false;
    this->celebrationColor = RGBColor::WHITE;
    this->overrideColor = NULL;
    this->clock_t = 0;
    this->lastTick = 0;
    this->color = RGBColor::WHITE;
    this->timeinfo = TimeInfo::getInstance();
    this->displayUnits = SECONDS;

    timeinfo->setNewYear(show_new_year);
    timeinfo->setSkipTimeCheck(skip_time_check);

    int netId = 0;
    int cnt = 0;

    for (int i = 0 ; i < (CLOCK_DIGITS * CLOCK_PIXALS_PER_DIGIT);)
    {
        this->pixals[i] = net[netId]->getRGB(cnt*3);
        ++cnt;
        ++i;

        if (cnt==170)
        {
            cnt = 0;
            ++netId;
        }

    }
    sprintf(message, "Created Clock");

}

void CountdownClock::setUnits(clockUnits u)
{
    this->displayUnits = u;
    reset = true;
}

CountdownClock::~CountdownClock()
{
}

int CountdownClock::getSecondsRemaining()
{
    return lastTick;
}

void CountdownClock::testALlOn()
{
    while(1)
    {
        sprintf(message, "Setting all On");
        lastTick = 8888888;
        for (int i = 0; i < 7; i++)   // Last 7 digits
        {
            setDigit(i,8);
        }
        usleep(200 * 1000); // 200m
    }
}

void CountdownClock::test()
{
    sprintf(message, "Test() in clock: Starting loop.");
    if(1)
    {
        sprintf(message, "Test() in clock: Starting loop A.");
        this->setAllOff();
        sprintf(message, "Test() in clock: Special on");
        this->special[SPECIAL_STROBE]->setIntensity(100);
        usleep(2 * 1000*1000); // 2sec

        this->setAllOff();
        sprintf(message, "Test() in clock: Sent Sign on");
        this->special[SPECIAL_SIGN_ON]->setIntensity(100);
        usleep(2 * 1000*1000); // 2sec

        this->setAllOff();
        sprintf(message, "Test() in clock: Looping though digits.");
        for (int cnt = 0; cnt < 10; cnt++)
        {
            for (int i = 0; i< 7; i++)
            {
                setDigit(i,cnt);
                usleep(200 * 1000); // 200ms
            }
        }
    }
}

void CountdownClock::setAllOff()
{
    for (int i = 0 ; i < (CLOCK_DIGITS * CLOCK_PIXALS_PER_DIGIT); i++)
    {
        this->pixals[i]->set(0,0,0);
    }

    for (int i = 0; i <=6; i++)
    {
        this->special[i]->setIntensity(0);
    }
}


char * CountdownClock::getMessage()
{
    return message;
}

void CountdownClock::tick()
{
    char seconds_c[11];  /* Number of Seconds in Charactor */
    int num_seconds = timeinfo->getSecondsUntil();
    int num[10];

    bool hasChange = false;

    if (lastTick != num_seconds || reset == true)
    {
        hasChange = true;
        lastTick = num_seconds;
        this->mqtt->sendClockMessage(num_seconds);
    }

    /*
     * Just hit a milestone number. Sparkle and change colors
     * every second while celebrating.
     */
    bool wasCelebrating = celebrating;
    celebrating = (num_seconds > 0 && !timeinfo->isNoShow()
                   && timeinfo->getRecentMilestone(num_seconds, MILESTONE_CELEBRATE_SECONDS) > 0);
    if (celebrating)
    {
        static RGBColor *colors[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::PURPLE, RGBColor::BLUE, RGBColor::ORANGE};
        celebrationColor = colors[num_seconds % 5];
        hasChange = true; /* Force redraw so sparkle moves */
    }
    else if (wasCelebrating)
    {
        hasChange = true; /* Back to normal color */
    }

    if (timeinfo->isDebug()) {
        sprintf(message, "Test Mode");
        test();
        return;
    }


    // Not on douring the day
    if (!timeinfo->isDisplayHours())
    {
        sprintf(message, "Sleeping During Day: %d", timeinfo->getHourOfDay());
        setAllOff();
        sleep(2);
        return;
    }


    if (hasChange)
    {
        reset = false;
        this->special[SPECIAL_SIGN_ON]->setIntensity(100);
        sprintf(message, celebrating ? "Milestone!" : "Running");
        if (num_seconds <= 0 && timeinfo->getSecondsPast() >= CLOCK_CHASE_SECONDS)
        {
            // Done celebrating: sparkling purple zeros for the rest of the night,
            // strobing for as long as the zeros are up
            this->sparkel = true;
            this->reset = true; /* Redraw every tick so the sparkle moves */
            special[SPECIAL_STROBE]->setIntensity(100);
            sprintf(message, "Showing zeros");
            overrideColor = RGBColor::PURPLE;
            for (int i = 0; i < 7; i++)
            {
                setDigit(i, 0);
            }
            return;
        }
        if (num_seconds <= 0)
        {
            // Colors chase along the zeros through the midnight song
            static RGBColor *chase[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::PURPLE, RGBColor::BLUE,
                                        RGBColor::ORANGE, RGBColor::YELLOW};
            int step = (int)(-timeinfo->getSecondsUntilExact() * 4);
            this->sparkel = true;
            this->reset = true; /* Force faster update */
            special[SPECIAL_STROBE]->setIntensity(100);
            for (int i = 0; i < 7; i++)
            {
                overrideColor = chase[(i + step) % 6];
                setDigit(i, 0);
            }
            return;
        }
        else
        {
            this->sparkel = false;
            special[SPECIAL_STROBE]->setIntensity(0);
            overrideColor = (num_seconds <= CLOCK_RED_SECONDS ? RGBColor::RED : NULL);
            double temp = num_seconds;
            // Always show the milestone number itself
            switch((celebrating || num_seconds < CLOCK_SECONDS_ONLY) ? SECONDS : displayUnits)
            {
            case MINUTES:
                temp = temp/60;
                break;
            case HOURS:
                temp = temp/(3600);
                break;
            case DAYS:
                temp = (temp / 86400)+1;
                break;
            default:
                temp = temp;
                break;
            }
            sprintf(seconds_c, "%7d", ((int)round(temp)) );
        }

        for (int i = 0; i < 7; i++)   // Last 7 digits
        {
            if (isblank(seconds_c[i]))
            {
                num[i] = -1;
            }
            else
            {
                num[i] = seconds_c[i] - 48;
            }
            setDigit(i,num[i]);

        } // for i=1->7
    }
}

RGBLight * CountdownClock::getPixel(int digit, int val)
{

    if (digit < 0 || digit >= CLOCK_DIGITS)
    {
        throw "invalid id for Digit";
    }
    if (val < 0 || val >= CLOCK_PIXALS_PER_DIGIT)
    {
        throw "invalid id for val";
    }

    return pixals[(digit * CLOCK_PIXALS_PER_DIGIT) + val];
}


void CountdownClock::setDigit(int digit, int val)
{
    digit = 6-digit;
    int data[CLOCK_PIXALS_PER_DIGIT];
    if (val < 0 || val > 9)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = 0;
        }
    }
    else if (val ==0)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = (i < 23 && i >17) ? 0: 1;
        }
    }
    else if (val == 1)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = 0;
            if (i >= 23 && i <= 30)
            {
                data[i] = 1;
            }
            if (i <= 5)
            {
                data[i] = 1;
            }
        }
    }
    else if (val == 2)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = 1;
            if ((i >23 && i<30) || (i>11 && i < 17))
            {
                data[i] = 0;
            }
        }
    }
    else if (val == 3)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = 1;
            if ((i >11 && i<18) || (i>36))
            {
                data[i] = 0;
            }
        }
    }
    else if (val == 4)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = 1;
            if (i > 5 && i < 11)
            {
                data[i] = 0;
            }
            if (i>30)
            {
                data[i] = 0;
            }
        }
    }
    else if (val == 5)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = 1;
            if (i <5 || i > 36)
            {
                data[i] = 0;
            }
        }
    }
    else if (val == 6)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = 1;
            if (i < 5)
            {
                data[i] = 0;
            }
        }
    }
    else if (val == 7)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = 0;
            if ((i<12) || (i>22 && i<31))
            {
                data[i] = 1;
            }
        }
    }
    else if (val == 8)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = 1;
        }
    }
    else if (val == 9)
    {
        for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
        {
            data[i] = 1;
            if ((i>30) )
            {
                data[i] = 0;
            }
        }
    }

    // Set the data to the pixel
    for (int i = 0; i < CLOCK_PIXALS_PER_DIGIT; i++)
    {
        RGBColor *digitColor = RGBColor::BLACK;
        if (data[i] > 0)
        {
            digitColor = celebrating ? celebrationColor : (overrideColor != NULL ? overrideColor : color); /* Current color */
            if (this->sparkel || celebrating)
            {
                int random_number = rand() % 55;
                if (random_number == 0)
                {
                    digitColor = RGBColor::WHITE;
                }
            }
        }
        pixals[(digit * CLOCK_PIXALS_PER_DIGIT) + i]->set(digitColor);
    }
}

bool CountdownClock::isSparkel()
{
    return this->sparkel || this->celebrating;
}

void CountdownClock::setDigitColor(RGBColor *c)
{
    this->color = c;
}

void * update_clock(void *args)
{
    CountdownClock *ptr = (CountdownClock *)args;
    while (1)
    {
        ptr->tick();
        /*
        Normally sleep 200ms, but if sparkel then sleep
        25 ms. Always wake up right when the second changes.
        */
        gjhSleep(TimeInfo::getInstance()->untilSecondChange(ptr->isSparkel() ? 0.025 : 0.2));
    }

    return NULL;
}


void CountdownClock::setSpecial(int id, Bulb *bulb)
{
    if (id < 0 || id >6)
    {
        throw "setSpecial: ID ust be between 0 and 6";
    }
    this->special[id] = bulb;
    bulb->setIntensity(0);
}


void CountdownClock::setActive(bool makeActive)
{

    if (makeActive)
    {
        if (! this->clock_t)
        {
            setAllOff();
            pthread_create(&(this->clock_t), NULL, update_clock, this);
        }
    }
    this->active = makeActive;
}

