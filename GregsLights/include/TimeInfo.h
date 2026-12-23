#ifndef TIMEINFO_H
#define TIMEINFO_H

#include <time.h>

/* How long the clock, sign and garage celebrate after hitting a milestone */
#define MILESTONE_CELEBRATE_SECONDS 15

/*
 * The midnight show, in seconds until the clock hits zero, so it works the
 * same for Christmas and New Year's and can be rehearsed by moving the
 * target (GREGSLIGHTS_TARGET_IN or /christmas/clock/setTargetIn).
 */
#define MIDNIGHT_READY_SECONDS 90       /* Large grid, sign and garage: "get ready" with a burning fuse */
#define MIDNIGHT_COUNT_SECONDS 15       /* Everything counts down together from here */
#define MIDNIGHT_TRUCE_SECONDS 60       /* Snowmen stop fighting */
#define MIDNIGHT_CELEBRATE_SECONDS 180  /* Celebrating after zero, as long as the midnight song */
#define MIDNIGHT_ACT2_SECONDS 60        /* Thank you: names on the sign, other languages on the garage, a snowball rally */
#define MIDNIGHT_ACT3_SECONDS 120       /* The finale */
#define MIDNIGHT_FINALE_SECONDS 170     /* The big moment, near the end of the song */
#define CLOCK_SECONDS_ONLY 3600         /* Last hour: the clock stays in seconds and the garage counts down */
#define AFTER_ZERO_ALL_NIGHT_SECONDS (9*3600)  /* The night of zero runs till morning, then 1am each night */

enum MidnightPhase
{
    MIDNIGHT_NONE,
    MIDNIGHT_READY,         /* MIDNIGHT_READY_SECONDS down to MIDNIGHT_COUNT_SECONDS+1 */
    MIDNIGHT_COUNT,         /* MIDNIGHT_COUNT_SECONDS down to 1 */
    MIDNIGHT_CELEBRATE      /* The first MIDNIGHT_CELEBRATE_SECONDS after zero */
};


class TimeInfo
{
public:
    static TimeInfo* getInstance();
    virtual ~TimeInfo();
    int getHourOfDay();
    int getSecondsOfDay();
    int getMinuteOfDay();
    int getSecondsUntil();
    int getHoursUntil();
    int getNextYear();
    bool isDayLight();
    bool isDisplayHours();
    bool isNoShow();
    bool isDebug();
    void setSkipTimeCheck(bool skipIt);
    bool isNewYears();
    bool isSkipTimeCheck();
    void setNoShow(bool b);
    void setNewYear(bool b);
    void setDebug(bool b);
    int getSleepsUntil();
    static bool isMilestone(int seconds);
    int getNextMilestone(int withinSeconds);
    int getRecentMilestone(int secondsUntil, int withinSeconds);
    time_t getTimeAtSecondsUntil(int seconds);
    double getSecondsUntilExact();
    double untilSecondChange(double seconds);
    int getSecondsPast();
    MidnightPhase getMidnightPhase();
    void setTargetIn(int seconds);
    void clearTarget();
    int getTargetOverride();
    static double now();
    static void setClock(double (*clock)());
protected:
    void tick();
private:
    TimeInfo(bool skipTimeCheck, bool newYears);
    void updateTmChristmas();
    static TimeInfo* m_pInstance;
    struct tm tm_christmas;
    time_t t_christmas;
    time_t t_now;
    struct tm *tm_now;
    int lastTick;
    bool skipTimeCheck;
    bool newYears;
    bool noShow;
    bool debug;
    time_t targetOverride;          /* Fake midnight for testing, 0 when not set */
    static double (*clock)();       /* Where the time comes from (the preview fakes it) */
};

#endif // TIMEINFO_H
