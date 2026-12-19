#ifndef SNOWMEN_H
#define SNOWMEN_H

#include "pthread.h"
#include "controller/Bulb.h"
#include "controller/E131Network.h"
#include "TimeInfo.h"
#include "GenericGrid.h"
#include "GregMQTT.h"
#include "RGBPicture.h"
#include <deque>
#include <string>
#include <time.h>

#define SNOWMEN_HEIGHT 95
#define SNOWMEN_WIDTH 47

#define SPLASH_GRID_HEIGHT 48
#define SPLASH_GRID_WIDTH 24

#define SKY_GRID_HEIGHT 24
#define SKY_GRID_WIDTH 96

#define SNOWMAN_RIGHT 1
#define SNOWMAN_LEFT  0

/* Throws before the right snowman is replaced. Shorter when someone is waiting on a vote */
#define SNOWMAN_STEPS 40
#define SNOWMAN_STEPS_VOTE_WAITING 10
#define SNOWMAN_MIN_MOVES 4  /* Before a random cannon shot can replace it */
#define SNOWMAN_SIGNATURE_BY_MOVE 2  /* Force the signature move if it hasn't happened by now */
#define SNOWMAN_SIGNATURE_CHANCE 6   /* Otherwise 1 in N moves is the signature move */
#define SNOWMAN_SIGNATURE_COOLDOWN 2 /* Other moves needed before the signature move can happen again */

/*
 * Midnight (see MidnightPhase in TimeInfo.h). Only quick moves from
 * SNOWMEN_WIND_DOWN_SECONDS, and none from SNOWMEN_LAST_MOVE_SECONDS, so
 * the truce starts on time at MIDNIGHT_TRUCE_SECONDS.
 */
#define SNOWMEN_WIND_DOWN_SECONDS (MIDNIGHT_TRUCE_SECONDS + 45)
#define SNOWMEN_LAST_MOVE_SECONDS (MIDNIGHT_TRUCE_SECONDS + 12)
/* A plain snowman always does midnight: anyone else is cannoned away from here (a shot takes about 22 seconds) */
#define SNOWMEN_FORCE_SNOWMAN_SECONDS (MIDNIGHT_TRUCE_SECONDS + 35)
/* Santa hats from 8 hours before Christmas until the morning (not for New Year's) */
#define SANTA_HATS_BEFORE_SECONDS (8*3600)
#define SANTA_HATS_AFTER_SECONDS (9*3600)
#define SNOWMEN_LAST_THROW_SECONDS 2.0   /* Both throw, and the snowballs meet over the sky at zero */

/*
 * Each character's special move. Set in createSnowmanPictures().
 */
enum SignatureMove
{
    SIG_NONE,
    SIG_STEAL_HAT,      /* Grinch: steals the left snowman's hat and keeps it */
    SIG_FALL,           /* Slow motion fall off the bottom */
    SIG_FLY,            /* Flies up out of sight and floats back down */
    SIG_DASH,           /* Zooms off and runs around the yard */
    SIG_EJECT,          /* Floats away into space */
    SIG_BANANA,         /* Throws a yellow snowball at the left snowman */
    SIG_EAT_EVERYTHING, /* Eats every snowball thrown at him */
    SIG_TWINKLE_LIGHTS, /* Plugs in 25,000 twinkle lights on the left snowman, garage too */
    SIG_RUN_AWAY        /* Runs off and back: "You can't catch me!" */
};

/*
 * Characters drawn in code instead of from a picture. They follow the
 * snowman's layout (head at y 20-40 facing left, shoulder at 28,42) so
 * they can do every move, including throwing back.
 */
enum CharacterRig
{
    RIG_SNOWMAN,
    RIG_MINION,
    RIG_CREWMATE,
    RIG_TAILS,
    RIG_GINGERBREAD
};

/* What the target does while a snowball flies at it */
enum FlightReaction
{
    REACT_NONE,
    REACT_DUCK,
    REACT_EAT
};

struct YardArea
{
    GenericGrid *grid;
    int x0;         /* Top left corner in inches */
    int y0;
    int density;    /* Inches between lights */
    int pos;        /* SNOWMAN_LEFT/RIGHT side, for redrawing */
    bool isSnowman;
};

class GarageSign;

/*
 * Physical layout in inches, left to right: left snowman, left splash,
 * sky, right splash, right snowman. Snowman grids have 1" spacing,
 * splash and sky have 2". The sky hangs this much higher than the rest.
 */
#define SNOWMAN_SKY_RAISE 16
#define SKY_TEXT_PAGE_SECONDS 2   // Pause between pages of sky text too long for two lines

#define SNOWMAN_NOSE_HEIGHT (SNOWMEN_HEIGHT-65)

/* animationSpeed > 1 speeds up everything while a fast character (Sonic) is up */
#define write_data(pause)  usleep((pause) * 1000000 / animationSpeed)

class SnowmanPicture
{
    public:
    RGBPicture *pic = NULL;
    int pic_offset_x = 0;
    int pic_offset_y = 0;
    std::string name = "Snowman";
    int mouth_offset_x = 0;
    int mouth_offset_y = 0;
    int splash_end_y = 0;
    int splash_offset_y = 0;
    double mouth_multiplier = 1;
    bool show_misses = true;
    std::string catchphrase = "";       /* On the sky when it arrives */
    SignatureMove signature = SIG_NONE;
    std::string signatureText = "";     /* On the sky during the signature move */
    double speed = 1.0;                 /* > 1 speeds up all animation while it is up */
    CharacterRig rig = RIG_SNOWMAN;     /* How to draw it when there is no picture */
    RGBColor *armColor = RGBColor::WHITE;
    int nose_ball_dx = 0;               /* Moves stuck snowballs onto its face */
    bool isPlainSnowman() { return pic == NULL && rig == RIG_SNOWMAN; }
};

class SnowmenGrid: public GenericGrid
{
public:
    SnowmenGrid(int width_, int height_, int dummy_with_, int dummy_height);
    virtual RGBLight * getPixal(int x, int y);  /* Overriden */
    void setPixal(int x, int y, RGBLight * p);
protected:
    virtual RGBLight * getBoard(int x, int y);
private:
    int getPos(int x, int y);
    RGBLight *pixals[SNOWMEN_HEIGHT * SNOWMEN_WIDTH];
    RGBLight *board[SNOWMEN_HEIGHT * SNOWMEN_WIDTH];

};


class Snowmen
{
public:
    Snowmen(bool skipTime, E131Network * network[], GregMQTT *mqtt);
    virtual ~Snowmen();
    void test_snowmen(void);
    void run();
    void setBulb(int i, Bulb *b);
    char * getMessage();
    char * getMessageWho();
    SnowmenGrid *getSnowmen(int pos);
    SnowmenGrid *getSplashGrid(int pos);
    SnowmenGrid *getSkyGrid();
    void lockSnowmen();
    void releaseSnowmen();
    pthread_mutex_t* getLock();
    void setGarageSign(GarageSign *g);
protected:
    void throwLeftStickNose(bool arch);
    void throwRightStickNose(bool arch);
    void throwHitHat(int pos);
    void throwGround(int pos, bool goHigh);
    void cannonShot(int snowmen_pos);
    void snowSettle(int pos);
    void drawSnowColumns(YardArea *side, int count, int left, double *top, double *bottom);
    void fadeSnow();
    void fadeNoseBalls();
    void drawGroundSnow(int pos, RGBColor* color);
    /*
        void hit_low_right(double pause);
        void hit_low_left(double pause);
        void hit_high_left(double pause);
        void hit_high_right(double pause);
        void miss_going_left(double pause);
        void miss_going_right(double pause);
        void catch_going_left(double pause, double pause2);
        void catch_going_right(double pause, double pause2);
        void set_snowmen(int side, int,int,int,int,int,int,int);
        */
    void do_it_snowmen();
    bool midnightShowDue();
    void midnightShow();
private:
    void drawSnowmen(int pos, bool withHat = true, int offset=0, int xShift=0, int yShift=0);
    void placeHatBack(int pos);
    void throwLeft(bool loft);
    void throwRight(bool loft);
    void hitNose(int snowmen);
    void dedicateThrow(const std::string &name);
    void showScore();
    std::string sideName(int pos);
    void hitHat(int pos);
    void duckSnowman(int pos);
    void eatSnowball(int pos);
    void drawMouth(int pos, double mouthPos);
    void updateSnowmanFromMQTT();
    void setAllOff();
    void resetSnowmen(int pos);
    void publishMqtt(bool reset = false);
    RGBColor *noseBallColor;
    pthread_mutex_t lock;
    double groundSnowLevel[2];
    int noseBalls[2];
    int score[2] = {0, 0};       /* Hits this round; the cannon ends the round */
    int scoreShown[2] = {0, 0};
    std::string scoreName;       /* Name for the scoreboard after a dedicated throw */
    struct RecentName
    {
        std::string name;
        time_t when;
        int replays;
    };
    std::deque<RecentName> recentNames;  /* Dedicated names the scoreboard may show again */
    std::string scoreLabel();
    bool hatStatus[2];
    SnowmenGrid *snowmen[2];
    SnowmenGrid *splash[2];
    SnowmenGrid *skyGrid;
    // Signature moves
    void signatureMove();
    void skyText(const std::string &text, RGBColor *color);
    void skyLine(const std::string &text, int y, RGBColor *color);
    void skyBigText(const std::string &text, RGBColor *color);
    void slideCharacter(int fromX, int fromY, int toX, int toY, int frames, double delay, RGBColor *trail = NULL);
    void flyAcross(GenericGrid *grid, int pos, RGBPicture *pic, RGBColor *streak, int fromX, int toX, int y, int step);
    void drawPictureInYard(RGBPicture *pic, int x, int y);
    void getYardAreas(YardArea areas[5]);
    void drawBallInYard(double x, double y, double radius, RGBColor *color);
    void eraseBallInYard(double x, double y, double radius);
    void ballFlight(int thrower, double x0, double y0, double x1, double y1, double apexY,
                    double radius, RGBColor *color, double delay, FlightReaction react = REACT_NONE);
    void armFollowThrough(int pos, int frame);
    void drawCannon(int pos, int dropY, int recoil, int flash = 0);
    bool cannonUp[2] = {false, false};  /* Redrawn when a ball passes over it */
    void redrawYard(bool withRightHat);
    void stealHat();
    void characterFall();
    void characterFly();
    void characterDash();
    void characterEject();
    void bananaThrow();
    void twinkleLights();
    void useTestCharacter();
    void characterRunAway();
    // Midnight show
    struct Spark
    {
        double x, y, vx, vy;    /* Yard inches, inches per frame */
        int age, life;          /* Frames */
        RGBColor *color;
        double gravity, drag;
        bool fades;
    };
    std::vector<Spark> sparks;
    time_t midnightShownFor = 0;  /* Midnight the show last ran for, so it runs once */
    bool canThrow(int pos);
    bool forceSnowman = false;
    bool santaHats = false;     /* Hats are Santa hats (see santaHatTime()) */
    bool santaHatTime();
    void changeHats(bool santa);
    RGBPicture *hatPicture(int angle, bool green);  /* The next cannon shot brings back the plain snowman, whatever the votes say */
    void snowmanForMidnight();
    bool midnightWait();
    void truceFrame(double until);
    void countdownFrame(double until, std::vector<std::pair<double, double>> *balls);
    void celebrateMidnight();
    void drawTruceFlag(int pos, double wave);
    void drawHeldBall(int pos);
    void drawRaisedArm(int pos, int handY, int handDx = 0);
    void drawWave(int pos, double wave);
    void drawOrnament(double x, double y, RGBColor *color);
    void drawPresent(double x, double y, RGBColor *box, RGBColor *ribbon);
    void skyTextOver(const std::string &text, RGBColor *color);
    void addBurst(double x, double y, int count, double speed);
    void addConfetti(double x, double y, int count);
    void stepSparks();
    void drawSparks();
    // Drawn characters
    void drawRig(GenericGrid *g, int offset, int dx, int dy);
    void drawMinion(GenericGrid *g, int head, int mid, int low, int dx, int dy);
    void drawCrewmate(GenericGrid *g, int head, int mid, int low, int dx, int dy);
    void drawTails(GenericGrid *g, int head, int mid, int low, int dx, int dy);
    void drawGingerbread(GenericGrid *g, int head, int mid, int low, int dx, int dy);
    void fillBox(GenericGrid *g, int x0, int y0, int x1, int y1, RGBColor *color);
    RGBColor *throwBallColor = RGBColor::WHITE;  /* Right side's snowball */
    bool flying = false;    /* Tails spins his tails */
    bool running = false;   /* Legs swing */
    bool throwing = false;  /* Right character's throwing arm is drawn by the throw, so hide its own */
    double animationSpeed = 1.0;
    bool hatStolen = false;       /* Right character is wearing the left snowman's hat */
    int signatureCount = 0;       /* Signature moves by the current character */
    int movesSinceSignature = SNOWMAN_SIGNATURE_COOLDOWN;  /* Other moves since the last signature move */
    SnowmanPicture *testCharacter = NULL;
    GarageSign *garageSign = NULL;
    char message2[100];
    int snowmanStepCount = 0;
    int nonSpecialSnowmanCount = 0;
    char message_who[30];
    TimeInfo *timeinfo;
    SnowmanPicture *who_right;
    GregMQTT *mqtt;
    void createSnowmanPictures();
    std::vector<SnowmanPicture*> availSnowman;
};

#endif // SNOWMEN_H
