#ifndef GENERICGRID_H
#define GENERICGRID_H

#include "pthread.h"
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "MessageGenerator.h"
#include "TimeInfo.h"
#include "controller/RGBLight.h"
#include "RGBPicture.h"

#include <cmath>

#define gjhDistance(dX0, dY0, dX1, dY1)  (sqrt((dX1 - dX0)*(dX1 - dX0) + (dY1 - dY0)*(dY1 - dY0)))
#define READY_WORD_SECONDS 1.5   /* Each "get ready" word during the midnight countdown */
#define gridSleep(pause)  if (_gridSleep(( (double)pause))) return;


enum GRID_SPECIAL
{
    GRID_TREE = 0,
    GRID_TREE_2,
    GRID_SNOWMEN,
    GRID_SNOWMEN_REVERSE,
    GRID_CANDY,
    GRID_DEER,
    GRID_DEER_2,
    GRID_DEER_2_RED,
    GRID_PRESENT_RED,
    GRID_PRESENT_GREEN,
    GRID_PRESENT_BLUE,
    GRID_PRESENT_PURPLE,
    GRID_SLEIGH
};


/*
 * Where the sign and the large grid put things during the midnight
 * countdown (see MidnightPhase)
 */
struct MidnightLayout
{
    int textY;          /* "Get ready" words, big font */
    int fuseY;          /* Middle of the fuse */
    int fuseWave;       /* How far it wiggles up and down */
    int crackerWidth;   /* Firecracker at the right end of the fuse */
    int crackerHeight;
    int numberY;        /* The 15...1 countdown */
    int numberWeight;   /* Size of the countdown numbers (big font times this) */
    bool spellNumbers;  /* FIFTEEN...ONE instead of digits (the sign) */
};

class GenericGrid
{
public:
    GenericGrid(int width_, int height_, int dummy_with_, int dummy_height);
    virtual ~GenericGrid() = 0;
    virtual RGBLight * getBoard(int x, int y) = 0;
    virtual RGBLight * getPixal(int x, int y) = 0;
    void setDummyBackground(RGBColor *bgColor);
    void setDummyBackground(RGBColor *bgColor, int xStart, int yStart, int xEnd, int yEnd);
    void setBackground(RGBColor *bgColor);
    void setBackground(RGBColor *bgColor, int xStart, int yStart, int xEnd, int yEnd);
    void wipeToRight(RGBColor *color, double delay);
    void wipeDown(RGBColor *color, double delay);
    void setDisplayPosition(int x, int y);
    void redrawDisplay();
    int drawLetter(char letter, RGBColor *color, int x, int y);
    int drawLetter(char letter, RGBColor *color, int startX, int startY, bool onDummy, int weight=1);
    int drawLetterSmall(char letter, RGBColor *color, int x, int y);
    char *getMessage();
    void testGridLayout();
    void countdown(bool scrollMerry=false);
    void midnightCountdown(const MidnightLayout &layout);
    static RGBColor *countdownColor(int n);
    static std::string readyPhrase(double secondsUntil);
    static double fuseBurnt(double secondsUntil);
    int getTextWidth(const std::string &text, int weight=1);
    void writeTextCentered(RGBColor *fgColor, int y, const std::string &text, int weight=1, int left=0, int width=-1);
    void drawFuse(int x0, int x1, int y, int wave, double burnt);
    void drawFirecracker(int x, int y, int width, int height);
    void drawSpecial(int x, int y, GRID_SPECIAL type);
    int writeText(RGBColor *fgColor, int x, int y, std::string text);
    int writeText(RGBColor *fgColor, int x, int y, std::string text, bool onDummy, int weight=1);
    void writeTextNew(RGBColor *fgColor, int x, int y, std::string &text, bool onDummy, int fontSize=12);
    int getTextWidthNew(const std::string &text, int fontSize=12);
    int writeTextThin(RGBColor *fgColor, int x, int y, const std::string &text);
    static int getTextWidthThin(const std::string &text);
    int writeTextSmall(RGBColor *fgColor, int x, int y, std::string text);
    void scrollText(RGBColor *fgColor, RGBColor *bgColor, char * text, double speed, int y=0);
    void candyCane();
    void colorAroundPicture(RGBPicture *pict, int duration);
    void scrollPictureLeft(RGBPicture &pic, double speed, bool hideBlack);
    void scrollPictureRight(RGBPicture &pic, double speed, bool hideBlack);
    void scrollPictureUp(RGBPicture &pic, double speed, bool hideBlack);
    void showPictureNow(RGBPicture &pic, int posX, int posY,bool hideBlack);
    void showPictureNowCenter(RGBPicture &pic,bool hideBlack);
    void showPictureDummy(RGBPicture &pic, int posX, int posY,bool hideBlack);
    void spiral(RGBColor *color);
    void showMovie(std::string &startsWith, int cnt, double duration, int x, int y, bool setBlackFirst = true);
    void showMovieCenter(std::string &startsWith, int cnt, double duration);
    void interruptThread();
    int getGridHeight();
    int getGridWidth();
    void drawCircle(int centerX, int centerY, double radius, RGBColor *color);
    void plotLineWidth(int x0, int y0, int x1, int y1, float wd, RGBColor *color);
    void setPixelAA(int x, int y, double pct, RGBColor *color);
    virtual void scrollMerry();
    void plotQuadBezierSegAA(int x0, int y0, int x1, int y1, int x2, int y2, RGBColor *color);
    void archBallOverTime(double radius,double r_x, double r_y, int start_x, int stop_x, double width, double timeDuration, RGBColor *color);
    void lockGrid();
    void releaseGrid();
    pthread_mutex_t* getLock();

protected:
    int gridHeight;
    int gridWidth ;
    int dummy_height;
    int dummy_width;
    int currentX;
    int currentY;
    TimeInfo *timeInfo;
    char message[80];
    MessageGenerator *generator;
    int _gridSleep(double d);
    void putPixel(int x, int y, RGBColor *color);
    void showReady(const MidnightLayout &layout);
    void showCountdownNumber(const MidnightLayout &layout);
    void showCountdownWord(int n, double frac);
    bool interrupt;
    bool interruptAble;
        pthread_mutex_t lock;


private:
};

#endif // GENERICGRID_H
