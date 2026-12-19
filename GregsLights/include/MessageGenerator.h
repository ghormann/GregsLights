#ifndef MESSAGEGENERATOR_H
#define MESSAGEGENERATOR_H

#define MESSAGE_GENERATOR_SIZE 21

#include "TimeInfo.h"
#include <string>

#define SANTA_TRACKER_GAP_SECONDS 240   /* At least this long between Santa tracker messages (sign and sky together) */

class MessageGenerator
{
public:
    MessageGenerator(TimeInfo *ti);
    virtual ~MessageGenerator();
    std::string getMessage();
    const char * getGreeting();
    static std::string getMilestoneNote(int milestone);
    static std::string getSantaTracker();
    std::string getStartDate();
    std::string getMilestoneAnnouncement(int milestone);
    std::string getMilestoneTime(int milestone);
    static std::string formatNumber(int n);

protected:
private:
    bool isChristmas;
    void clear();
    void checkClear();
    char bitmap[MESSAGE_GENERATOR_SIZE];
    TimeInfo *timeInfo;
    char message[80];
};

#endif // MESSAGEGENERATOR_H
