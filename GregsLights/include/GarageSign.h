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

// Radio panel: "106.7FM" with an animation under it
#define RADIO_WIDTH 128
#define RADIO_ANIM_TOP 26               // First row under 106.7FM
#define RADIO_ANIM_BOTTOM 46
#define RADIO_EQ_BARS 16
#define RADIO_ANIMATION_SECONDS 15      // Longest one animation runs
#define RADIO_NEW_SCREEN_SECONDS 2      // Panel gone this long means a new screen

enum RadioAnimation
{
    RADIO_EQUALIZER = 0,
    RADIO_NOTES,
    RADIO_TOWER,
    RADIO_ANIMATIONS    // Count, keep last
};

struct PopcornKernel
{
    double x, y, vx, vy;
    int age;        // frames since it appeared
    int popAt;      // frame it pops
    int landed;     // frames sitting on the bottom
};

// One spark of a firework, or the rocket carrying it up (garage pixels)
struct Firework
{
    double x, y, vx, vy;
    int age, life;
    RGBColor *color;
    bool rocket;
    bool hold;      /* Stays put (part of the finale's words) */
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
    void showLastHour();
    void showHallelujah();
    // Midnight show (see MidnightPhase)
    void showMidnightReady();
    void showMidnightCount();
    void showFireworks();
    void setMidnightText(const std::string &text, int fontSize, int y, const std::string &text2 = "", int fontSize2 = 0, int y2 = 0);
    void sparkleWords(const std::string &text, int fontSize, int y);
    void drawMidnightText(RGBColor *color);
    void launchRocket();
    void burstFirework(double x, double y, int count);
    void stepFireworks();
    void drawFireworks();
    std::vector<Firework> fireworks;
    unsigned char midnightText[GARAGE_PIXELS];  // How lit each light of the text is, 0-100
    std::string midnightTextKey;
    void sleepUnlessHallelujah(double seconds);
    std::atomic<bool> hallelujahRequested{false};
    void writeCentered(RGBColor *fgColor, int y, std::string text, int fontSize, int left = 0, int width = GARAGE_SIGN_WIDTH);
    void drawRadio(int radio_left);
    int getRadioLeft();
    void nextRadioAnimation(double now);
    void radioPut(int radio_left, int x, int y, RGBColor *color);
    void drawRadioEqualizer(int radio_left, int frame);
    void drawRadioNotes(int radio_left, int frame);
    void drawRadioTower(int radio_left, int frame);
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
    // Radio animation state machine
    int radioState;
    double radioStart;      // When the current animation started
    double radioLast;       // When the panel was last drawn
    int radioEqFrame;       // Last frame the equalizer moved on
    double radioLevel[RADIO_EQ_BARS];
    double radioPeak[RADIO_EQ_BARS];
    bool radioReady;
    unsigned char radioText[RADIO_WIDTH * GARAGE_SIGN_HEIGHT * 3];

};




#endif // GARAGESIGN_H_INCLUDED
