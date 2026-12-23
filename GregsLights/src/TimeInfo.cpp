#include "TimeInfo.h"
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <string>
#include <stdlib.h>
#include <sys/time.h>

TimeInfo* TimeInfo::m_pInstance = NULL;
double (*TimeInfo::clock)() = NULL;

/*
 * Seconds since the epoch, with fractions. Everything here asks this
 * instead of time() so the preview can run a fake clock.
 */
double TimeInfo::now()
{
    if (clock != NULL)
        return clock();
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

void TimeInfo::setClock(double (*c)())
{
    clock = c;
}

TimeInfo* TimeInfo::getInstance()
{
    if (!m_pInstance)   // Only allow one instance of class to be generated.
        m_pInstance = new TimeInfo(false,false);

    return m_pInstance;
}


TimeInfo::TimeInfo(bool skip_time_check, bool show_new_year )
{
    //ctor
    this->skipTimeCheck = skip_time_check;
    this->newYears = show_new_year;
    this->noShow = false;
    this->debug = false;
    this->targetOverride = 0;

    t_now = (time_t) now();
    tm_now = localtime(&t_now);
    updateTmChristmas();

    // GREGSLIGHTS_TARGET_IN=120 puts midnight two minutes from now, for testing
    const char *targetIn = getenv("GREGSLIGHTS_TARGET_IN");
    if (targetIn != NULL && *targetIn != '\0')
    {
        setTargetIn(atoi(targetIn));
    }

}

TimeInfo::~TimeInfo()
{
    //dtor
}

void TimeInfo::updateTmChristmas()
{
    if (targetOverride != 0)
    {
        localtime_r(&targetOverride, &tm_christmas);
        t_christmas = targetOverride;
        return;
    }

    tm_christmas.tm_sec    = 0;     //0
    tm_christmas.tm_min    = 0;     //0
    tm_christmas.tm_hour   = 0;     //0
    tm_christmas.tm_mday   = 25;    //25
    tm_christmas.tm_mon    = 11;    //11
    tm_christmas.tm_year   = tm_now->tm_year;
    tm_christmas.tm_isdst  = tm_now->tm_isdst;
    tm_christmas.tm_zone   = tm_now->tm_zone;
    tm_christmas.tm_gmtoff = tm_now->tm_gmtoff;

    if (this->isNewYears())
    {
        tm_christmas.tm_sec    = 59;
        tm_christmas.tm_min    = 59;
        tm_christmas.tm_hour   = 23;
        tm_christmas.tm_mday   = 31;
        tm_christmas.tm_mon    = 11;
    }

    t_christmas = mktime(&tm_christmas);
}

/*
 * Moves "midnight" to this many seconds from now, for rehearsing the
 * midnight show. Everything counts down to it, the clock included.
 */
void TimeInfo::setTargetIn(int seconds)
{
    targetOverride = (time_t) now() + seconds;
    updateTmChristmas();
    printf("Midnight moved to %d seconds from now\n", seconds);
}

/*
 * Back to the real Christmas (or New Year's)
 */
void TimeInfo::clearTarget()
{
    targetOverride = 0;
    updateTmChristmas();
    printf("Midnight is back to the real time\n");
}

/*
 * Seconds until the moved midnight, or -1 when it isn't moved
 */
int TimeInfo::getTargetOverride()
{
    if (targetOverride == 0)
        return -1;
    return getSecondsUntil();
}

int TimeInfo::getNextYear()
{
    return tm_christmas.tm_year+1901;
}

void TimeInfo::setNewYear(bool b)
{
    this->newYears = b;
    this->updateTmChristmas();
}

bool TimeInfo::isNewYears()
{
    return newYears;
}

bool TimeInfo::isNoShow()
{
    return noShow;
}

void TimeInfo::setNoShow(bool b)
{
    this->noShow = b;
}

bool TimeInfo::isDebug()
{
    return debug;
}

void TimeInfo::setDebug(bool b)
{
    this->debug = b;
}

void TimeInfo::tick()
{
    t_now = (time_t) now();
    tm_now = localtime(&t_now);
}

int TimeInfo::getHourOfDay()
{
    tick();     // Refresh tm_now, or this is as old as the last tick()
    return tm_now->tm_hour;
}

int TimeInfo::getSecondsOfDay()
{
    tick();     // Refresh tm_now, or this is as old as the last tick()
    return tm_now->tm_sec;
}

int TimeInfo::getMinuteOfDay()
{
    tick();     // Refresh tm_now, or this is as old as the last tick()
    return tm_now->tm_min;
}


int TimeInfo::getSecondsUntil()
{
    // Worked out here and not kept in tick(): every display's thread asks
    // right when the second changes, and must not get another one's answer
    int seconds = (int) difftime(t_christmas, (time_t) now());
    return (seconds < 0 ? 0 : seconds); // Don't go below zero
}

int TimeInfo::getHoursUntil()
{
    double d = getSecondsUntil();
    d = d/3600;
    return (int) round(d);
}

bool TimeInfo::isDayLight()
{
    if (skipTimeCheck)
        return false;

    int hour = getHourOfDay();
    return (hour >=9 && hour < 17) ? true: false;
}

void TimeInfo::setSkipTimeCheck(bool skipIt)
{
    this->skipTimeCheck = skipIt;
}

bool TimeInfo::isSkipTimeCheck()
{
    return this->skipTimeCheck;
}

bool TimeInfo::isDisplayHours()
{
    if (skipTimeCheck)
        return true;
    if (isDayLight())
        return false;
    int until = getSecondsUntil();
    if (until > 0 && until < 60*60*4)
        return true; // all night long christmas, but not during the day.
    int hour = getHourOfDay();
    if (until <= 0)
    {
        // The night it hits zero runs all night. After that it's on
        // until 1am, until we switch to New Year's.
        if (getSecondsPast() < AFTER_ZERO_ALL_NIGHT_SECONDS)
            return true;
        return (hour >= 6 || hour < 1);
    }
    if (hour <6 || hour == 23)
        return false;

    return true;

}

/*
 * Number of nights to sleep before Christmas morning
 */
int TimeInfo::getSleepsUntil()
{
    struct tm tm_today;
    time_t t = (time_t) now();
    localtime_r(&t, &tm_today);
    int sleeps = tm_christmas.tm_yday - tm_today.tm_yday;
    return (sleeps < 0 ? 0 : sleeps);
}

/*
 * Clock values worth watching: round numbers (1,200,000), repeated
 * digits (222222) and digit runs (1234567 or 654321). Fewer under 10,000.
 */
bool TimeInfo::isMilestone(int seconds)
{
    // Under 10,000 every pattern would be minutes apart, so pick some:
    // repeated digits, landmark times and the clock dropping to 3 digits.
    // At least a couple of minutes apart, and done before the midnight show.
    static const int late[] = {8888, 7777, 6666, 5555, 4444, 3600, 3333, 2222, 1800,
                               1234, 1111, 999, 600, 300};
    if (seconds < 10000)
    {
        for (int m : late)
        {
            if (seconds == m)
                return true;
        }
        return false;
    }
    if (seconds % 100000 == 0)
        return true;
    if (seconds < 100000 && seconds % 10000 == 0)
        return true;

    std::string digits = std::to_string(seconds);
    bool same = true;
    bool up = true;
    bool down = true;
    for (size_t i = 1; i < digits.size(); i++)
    {
        same = same && (digits[i] == digits[i-1]);
        up = up && (digits[i] == digits[i-1] + 1);
        down = down && (digits[i] == digits[i-1] - 1);
    }
    return same || up || down;
}

/*
 * Returns the next milestone the clock will hit in the next
 * withinSeconds, or -1 if none.
 */
int TimeInfo::getNextMilestone(int withinSeconds)
{
    int now = getSecondsUntil();
    for (int i = 1; i <= withinSeconds; i++)
    {
        if (isMilestone(now - i))
            return now - i;
    }
    return -1;
}

/*
 * Returns the milestone the clock hit in the last withinSeconds
 * (including right now), or -1 if none.
 */
int TimeInfo::getRecentMilestone(int secondsUntil, int withinSeconds)
{
    for (int i = 0; i < withinSeconds; i++)
    {
        if (isMilestone(secondsUntil + i))
            return secondsUntil + i;
    }
    return -1;
}

/*
 * Wall clock time when the countdown will show the given seconds
 */
time_t TimeInfo::getTimeAtSecondsUntil(int seconds)
{
    return t_christmas - seconds;
}

/*
 * Seconds until zero with fractions, for moving things smoothly and
 * changing numbers right when the clock does. Negative after zero.
 */
double TimeInfo::getSecondsUntilExact()
{
    return t_christmas - now();
}

/*
 * How long to sleep between frames of a countdown: this many seconds, or
 * less if the number changes before that. Keeps every display changing
 * at the same moment, instead of whenever its last sleep happens to end.
 */
double TimeInfo::untilSecondChange(double seconds)
{
    double t = now();
    double left = floor(t) + 1 - t + 0.001;  // Just after it changes, never just before
    return (left < seconds ? left : seconds);
}

/*
 * Whole seconds since the clock hit zero (0 before then)
 */
int TimeInfo::getSecondsPast()
{
    int past = (int) floor(now()) - t_christmas;
    return (past < 0 ? 0 : past);
}

/*
 * Where we are in the midnight show
 */
MidnightPhase TimeInfo::getMidnightPhase()
{
    double until = getSecondsUntilExact();
    if (until > MIDNIGHT_READY_SECONDS)
        return MIDNIGHT_NONE;
    if (until > MIDNIGHT_COUNT_SECONDS)
        return MIDNIGHT_READY;
    if (until > 0)
        return MIDNIGHT_COUNT;
    if (until > -MIDNIGHT_CELEBRATE_SECONDS)
        return MIDNIGHT_CELEBRATE;
    return MIDNIGHT_NONE;
}
