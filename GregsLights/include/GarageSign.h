#ifndef GARAGESIGN_H_INCLUDED
#define GARAGESIGN_H_INCLUDED

#include "controller/DummyBulb.h"
#include "controller/RGBLight.h"
#include "controller/DDPOutput.h"
#include "TimeInfo.h"
#include "GenericGrid.h"
#include "GregMQTT.h"
#include <atomic>
#include <vector>
#include <ctime>
#define GARAGE_SIGN_WIDTH ((32*11))
#define GARAGE_SIGN_HEIGHT ((16*3))
#define GARAGE_PIXELS ((GARAGE_SIGN_WIDTH) * (GARAGE_SIGN_HEIGHT))

struct PopcornKernel
{
    double x, y, vx, vy;
    int age;        // frames since it appeared
    int popAt;      // frame it pops
    int landed;     // frames sitting on the bottom
};

class GarageSign: public GenericGrid, public PowerCallbackInterface
{
public:
    GarageSign(DDPOutput *net, GregMQTT *mqtt);
    virtual ~GarageSign();
    void test();
    void run();
    virtual RGBLight * getPixal(int x, int y);  /* Overriden */
    virtual RGBLight * getBoard(int x, int y); /* Overridden */
    virtual void setPowerCallback(double power); /* Overridden */
    virtual void setCurrentPowerCallback(double dollars, double kwh);
    void requestHallelujah();


private:
    void showPower();
    void showPopcorn();
    void setupPopcorn();
    void stepPopcorn();
    void drawPopcornKernel(PopcornKernel &k);
    void popcornPut(int x, int y, RGBColor *color);
    void drawMarquee(int step, RGBColor *a, RGBColor *b);
    void showTextNumber();
    void showPowerToday();
    void showPowerTodayVideo();
    void showMilestone(int milestone);
    void showMilestoneComing(int milestone);
    void showHallelujah();
    void sleepUnlessHallelujah(double seconds);
    std::atomic<bool> hallelujahRequested{false};
    void writeCentered(RGBColor *fgColor, int y, std::string text, int fontSize, int left = 0, int width = GARAGE_SIGN_WIDTH);
    void drawRadio(int radio_left);
    GregMQTT *mqtt;
    void showStartDate();
    double amps;
    bool ampsChanged;
    double dollars;
    double kwh;
    RGBLight *pixals[GARAGE_SIGN_WIDTH * GARAGE_SIGN_HEIGHT];
    RGBLight *board[ GARAGE_SIGN_WIDTH * GARAGE_SIGN_HEIGHT];
    // Popcorn: text drawn once, then kernels pop behind it
    bool popcornReady;
    bool popcornBox[GARAGE_SIGN_WIDTH * GARAGE_SIGN_HEIGHT];
    unsigned char popcornText[GARAGE_SIGN_WIDTH * GARAGE_SIGN_HEIGHT * 3];
    std::vector<PopcornKernel> kernels;
    int popcornStep;
    time_t popcornLast;

};




#endif // GARAGESIGN_H_INCLUDED
