#include "../include/Snowmen.h"
#include "../include/controller/DummyBulb.h"
#include "../include/MessageGenerator.h"
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>
#include "RGBPicture.h"
#include "../include/GarageSign.h"
#include <json/json.h>
#include <strings.h>
#include <sys/time.h>
#include <algorithm>


#define SNOWBALL_DURATION 0.015
#define BALL_SIZE_1IN   3
#define BALL_SIZE_2IN   1.7
#define CANNON_BALL_SIZE_1IN 11.9
#define CANNON_BALL_SIZE_2IN 5.9

/*
 * Snowball flights are worked out in inches across the whole yard
 * (see SNOWMAN_SKY_RAISE) so they move at the same speed everywhere.
 */
#define YARD_RIGHT_X (SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*4 + SKY_GRID_WIDTH*2)

/* Clark's string of lights, in yard inches */
#define LIGHT_BULB_SPACING 6
#define LIGHT_SWAG_WIDTH 48     /* Hangs from a point this often across the yard */
#define LIGHT_SWAG_Y 18
#define LIGHT_SWAG_DROOP 7.5
#define LIGHT_WRAP_TOP 42       /* Around the left snowman, from below the face */
#define LIGHT_WRAP_SPACING 9    /* Down this much each time around */
#define LIGHT_WRAP_HANG 3

#define SNOWBALL_RADIUS 3.2     /* Inches */
#define CANNON_BALL_RADIUS 8.0
#define FLIGHT_STEP 2.0         /* Inches per frame */
#define FLIGHT_DELAY 0.01
#define RELEASE_Y 17            /* Where a throw leaves the hand */
#define SNOW_PILE_PACKING 0.12  /* Height of the settled pile for each inch of snow above it */
#define SNOW_MELT_FRAMES 12
#define SKY_BIG_TEXT_Y 5        /* Big sign font is 14 lights tall, so this centers it */
#define CANNON_COUNTDOWN_SECONDS 0.8
#define SCORE_SHOW_SECONDS 1.5
#define DEDICATION_SECONDS 2.0
#define RECENT_NAMES 5            /* Dedicated names kept for the scoreboard to show again */
#define RECENT_NAME_SECONDS 300   /* ...for this long */
#define RECENT_NAME_REPLAYS 2     /* ...at most this many times each */
#define RECENT_NAME_CHANCE 2      /* 1 in this many other score displays shows one */
#define OTHER_SIDE(pos) ((pos) == SNOWMAN_LEFT ? SNOWMAN_RIGHT : SNOWMAN_LEFT)


Snowmen::Snowmen(bool skipTime,  E131Network *network[], GregMQTT *mqtt)
{
    if (pthread_mutex_init(&lock, NULL) != 0)
    {
        printf("\n mutex init failed\n");
        throw "Mutext init failed for Snowmen";
    }
    this->mqtt = mqtt;
    groundSnowLevel[SNOWMAN_LEFT] = groundSnowLevel[SNOWMAN_RIGHT]= 0;
    noseBalls[SNOWMAN_LEFT] = noseBalls[SNOWMAN_RIGHT] = 0;
    hatStatus[SNOWMAN_LEFT] = true;
    hatStatus[SNOWMAN_RIGHT] = true;
    noseBallColor = RGBColor::WHITE;

    //ctor
    timeinfo = TimeInfo::getInstance();

    snowmen[0] = new SnowmenGrid(SNOWMEN_WIDTH,SNOWMEN_HEIGHT,SNOWMEN_WIDTH, SNOWMEN_HEIGHT);
    snowmen[1] = new SnowmenGrid(SNOWMEN_WIDTH,SNOWMEN_HEIGHT,SNOWMEN_WIDTH, SNOWMEN_HEIGHT);
    splash[0] = new SnowmenGrid(SPLASH_GRID_WIDTH,SPLASH_GRID_HEIGHT,SPLASH_GRID_WIDTH, SPLASH_GRID_HEIGHT);
    splash[1] = new SnowmenGrid(SPLASH_GRID_WIDTH,SPLASH_GRID_HEIGHT,SPLASH_GRID_WIDTH, SPLASH_GRID_HEIGHT);
    skyGrid = new SnowmenGrid(SKY_GRID_WIDTH,SKY_GRID_HEIGHT,SKY_GRID_WIDTH, SKY_GRID_HEIGHT);

    int x = 0;
    int y = 0;
    int y_start = 0;
    int y_delta = -1; // Will be switched at start -1 = down, 1 = up
    int y_cnt = 0;
    int port = 0; // Array is zero based.
    int channel = 0; // also zero based.
    int pixels_in_string = 0;

    //Snowman house aka Right
    for (x = SNOWMEN_WIDTH-1; x >= 0; x--)
    {
        y_delta *= -1; // Swap direction
        y_start = (y_delta == 1 ? 0 : SNOWMEN_HEIGHT - 1);
        y_cnt = 0;

        for (y = y_start; y_cnt < SNOWMEN_HEIGHT; y += y_delta, ++y_cnt )
        {
            snowmen[SNOWMAN_RIGHT]->setPixal(x,SNOWMEN_HEIGHT-1 - y, network[port]->getRGB(channel));
            channel += 3;
            pixels_in_string++;
            if (pixels_in_string >= 1000)
            {
                pixels_in_string = 0;
                channel = 0;
                ++port;
            }
            if (channel >= 510)
            {
                channel = 0;
                ++port;
            }
        }
    }
    printf("DEBUG: Snowmen Right Port: %d, channel: %d\n", port, channel);

    //Splash house aka Right
    y_delta = 1; // Will be switched at start -1 = down, 1 = up

    for (x = SPLASH_GRID_WIDTH-1; x >= 0; x--)
    {
        y_delta *= -1; // Swap direction
        y_start = (y_delta == 1 ? 0 : SPLASH_GRID_HEIGHT - 1);
        y_cnt = 0;

        for (y = y_start; y_cnt < SPLASH_GRID_HEIGHT; y += y_delta, ++y_cnt )
        {
            splash[SNOWMAN_RIGHT]->setPixal(x,SPLASH_GRID_HEIGHT-1 - y, network[port]->getRGB(channel));
            channel += 3;
            pixels_in_string++;
            if (pixels_in_string >= 1000)
            {
                pixels_in_string = 0;
                channel = 0;
                ++port;
            }
            if (channel >= 510)
            {
                channel = 0;
                ++port;
            }
        }
    }
    printf("DEBUG: SPLASH Right Port: %d, channel: %d\n", port, channel);

    //SKY house aka Right
    y_delta = -1; // Will be switched at start -1 = down, 1 = up
    for (x = SKY_GRID_WIDTH -1; x >= SKY_GRID_WIDTH/2; x--) // this is really too grids
    {
        y_delta *= -1; // Swap direction, starts high
        y_start = (y_delta == 1 ? 0 : SKY_GRID_HEIGHT - 1);
        y_cnt = 0;

        for (y = y_start; y_cnt < SKY_GRID_HEIGHT; y += y_delta, ++y_cnt )
        {
            skyGrid->setPixal(x,y, network[port]->getRGB(channel));
            channel += 3;
            pixels_in_string++;
            if (pixels_in_string >= 1000)
            {
                pixels_in_string = 0;
                channel = 0;
                ++port;
            }
            if (channel >= 510)
            {
                channel = 0;
                ++port;
            }
        }
    }
    printf("DEBUG: Sky Right: Port: %d, channel: %d\n", port, channel);

    //Snowman left aka Road
    y_delta = -1; // Will be switched at start -1 = down, 1 = up
    port = 78; // Array is zero based. Port = 178
    channel = 0; // also zero based.
    pixels_in_string = 0;
    for (x = 0; x < SNOWMEN_WIDTH; x++)
    {
        y_delta *= -1; // Swap direction
        y_start = (y_delta == 1 ? 0 : SNOWMEN_HEIGHT - 1);
        y_cnt = 0;

        for (y = y_start; y_cnt < SNOWMEN_HEIGHT; y += y_delta, ++y_cnt )
        {
            snowmen[SNOWMAN_LEFT]->setPixal(x,SNOWMEN_HEIGHT-1 - y, network[port]->getRGB(channel));
            //printf("X: %d, Y: %d, port: %d, channel: %d\n", x,y,port,channel);
            channel += 3;
            pixels_in_string++;
            if (pixels_in_string >= 1000)
            {
                pixels_in_string = 0;
                channel = 0;
                if (port > 78) // really 178
                {
                    port = 72; // really 172
                }
                else if (port > 72) // really 172
                {
                    port = 66; // really 166
                }
                else if (port > 66)
                {
                    port = 60;
                }
                else if (port > 60)
                {
                    port = 54;
                }
                else if (port < 54)
                {
                    printf("Error settng up Left snowman.\n");
                    throw "Error setting up Left Snowmen.";
                }
                else
                {
                    ++port;
                }
            }
            if (channel >= 510)
            {
                channel = 0;
                ++port;
            }
        }
    }
    printf("SNOWMAN LEFT FINAL: X: %d, Y: %d, port: %d, channel: %d\n", x,y,port,channel);


    //Splash left aka Road
    y_delta = 1; // Will be switched at start -1 = down, 1 = up

    for (x = 0; x < SPLASH_GRID_WIDTH; x++)
    {
        y_delta *= -1; // Swap direction
        y_start = (y_delta == 1 ? 0 : SPLASH_GRID_HEIGHT - 1);
        y_cnt = 0;

        for (y = y_start; y_cnt < SPLASH_GRID_HEIGHT; y += y_delta, ++y_cnt )
        {
            splash[SNOWMAN_LEFT]->setPixal(x,SPLASH_GRID_HEIGHT-1 - y, network[port]->getRGB(channel));
            //printf("Splash: X: %d, Y: %d, port: %d, channel: %d\n", x,y,port,channel);
            channel += 3;
            pixels_in_string++;
            if (pixels_in_string >= 1000)
            {
                pixels_in_string = 0;
                channel = 0;
                if (port > 60) // really 160
                {
                    port = 54; // really 154
                }
                else if (port > 54) // really 154
                {
                    port = 48; // really 138
                }
                else if (port < 48)
                {
                    printf("Error settng up Left Splash.\n");
                    throw "Error setting up Left Splash.";
                }
                else
                {
                    ++port;
                }
            }
            if (channel >= 510)
            {
                channel = 0;
                ++port;
            }
        }
    }
    printf("SPLASH LEFT FINAL: X: %d, Y: %d, port: %d, channel: %d\n", x,y,port,channel);

    /*
     * Last of SKy
     */

    y_delta = 1; // Will be switched at start -1 = down, 1 = up

    for (x = 0 ; x < SKY_GRID_WIDTH/2; x++)
    {
        y_delta *= -1; // Swap direction
        y_start = (y_delta == 1 ? 0 : SKY_GRID_HEIGHT - 1);
        y_cnt = 0;

        for (y = y_start; y_cnt < SKY_GRID_HEIGHT; y += y_delta, ++y_cnt )
        {
            //printf("DEBUG: X: %d, Y: %d, port: %d, channel: %d\n", x,y,port,channel);
            skyGrid->setPixal(x,SKY_GRID_HEIGHT-1 - y, network[port]->getRGB(channel));
            channel += 3;
            pixels_in_string++;
            if (pixels_in_string >= 1000)
            {
                pixels_in_string = 0;
                channel = 0;
                if (port > 54) // really 160
                {
                    port = 48; // really 154
                }
                else if (port > 48) // really 154
                {
                    port = 42; // really +100
                }
                else if (port < 42)
                {
                    printf("Error settng up Left Splash.\n");
                    throw "Error setting up Left Splash.";
                }
                else
                {
                    ++port;
                }
            }
            if (channel >= 510)
            {
                channel = 0;
                ++port;
            }
        }
    }
    printf("sky Road: X: %d, Y: %d, port: %d, channel: %d\n", x,y,port,channel);

    RGBPicture::getAllPictures(); // Load all Pictures
    strcpy(message2, "Starting up");
    createSnowmanPictures();
    snprintf(message_who, sizeof(message_who), "%s", who_right->name.c_str());

}

Snowmen::~Snowmen()
{
    //dtor
}

void Snowmen::createSnowmanPictures()
{
    RGBPicture::getAllPictures(); // Load all Pictures

    SnowmanPicture *regular = new SnowmanPicture();
    availSnowman.push_back(regular);
    this->who_right = regular;

    SnowmanPicture *who = new SnowmanPicture();
    who->pic_offset_x = 0;
    who->pic_offset_y = 20;
    who->splash_end_y = 24;
    who->splash_offset_y= 20;
    who->pic_offset_y = 20;
    who->mouth_offset_x = -4;
    who->mouth_offset_y = 22;
    who->name = "Mr. Trump";
    who->pic = RGBPicture::getPicture("trump_left.png");
    //availSnowman.push_back(who);

    who = new SnowmanPicture();
    who->pic_offset_x = 6;
    who->pic_offset_y = 20;
    who->splash_end_y = 24;
    who->splash_offset_y= 20;
    who->mouth_offset_x = -2;
    who->mouth_offset_y = 24;
    who->mouth_multiplier = 1.5;
    who->name = "Mr. Biden";
    who->pic = RGBPicture::getPicture("biden_left.png");
    //availSnowman.push_back(who);

    who = new SnowmanPicture();
    who->pic_offset_x = -2;
    who->pic_offset_y = 24;
    who->splash_end_y = 16;
    who->splash_offset_y= 12;
    who->mouth_offset_x = 4;
    who->mouth_offset_y = 14;
    who->name = "Hans Gruber";
    who->catchphrase = "Now I have a snowball. Ho Ho Ho.";
    who->signature = SIG_FALL;
    who->signatureText = "Yippee-ki-yay!";
    who->pic = RGBPicture::getPicture("hans_gruber.png");
    availSnowman.push_back(who);


    who = new SnowmanPicture();
    who->pic_offset_x = -4;
    who->pic_offset_y = 22;
    who->splash_end_y = 18;
    who->splash_offset_y= 12;
    who->mouth_offset_x = 5;
    who->mouth_offset_y = 16;
    who->name = "Mary";
    who->show_misses = false;
    who->pic = RGBPicture::getPicture("mary_left.png");
    availSnowman.push_back(who);
    this->who_right = who;

    who = new SnowmanPicture();
    who->pic_offset_x = -8;
    who->pic_offset_y = 20;
    who->splash_end_y = 18;
    who->splash_offset_y= 12;
    who->mouth_offset_x = 0;
    who->mouth_offset_y = 17;
    who->mouth_multiplier = 1.5;
    who->name = "Emily";
    who->show_misses = false;
    who->pic = RGBPicture::getPicture("emily_left.png");
    availSnowman.push_back(who);

    who = new SnowmanPicture();
    who->pic_offset_x = 1;
    who->pic_offset_y = 20;
    who->splash_end_y = 22;
    who->splash_offset_y= 16;
    who->mouth_offset_x = -7;
    who->mouth_offset_y = 19;
    who->mouth_multiplier = 1.2;
    who->name = "Matt";
    who->show_misses = true;
    who->pic = RGBPicture::getPicture("matt_left.png");
    availSnowman.push_back(who);
    //this->who_right = who;

    who = new SnowmanPicture();
    who->pic_offset_x = 7;
    who->pic_offset_y = 17;
    who->splash_end_y = 22;
    who->splash_offset_y= 16;
    who->mouth_offset_x = 4;
    who->mouth_offset_y = 18;
    who->mouth_multiplier = 1.2;
    who->name = "Buddy the Elf";
    who->catchphrase = "SANTA! I know him!";
    who->signature = SIG_EAT_EVERYTHING;
    who->signatureText = "Candy, candy canes, candy corn!";
    who->show_misses = true;
    who->pic = RGBPicture::getPicture("buddy_left.png");
    availSnowman.push_back(who);
    //this->who_right = who;

    who = new SnowmanPicture();
    who->name = "Red Among Us";
    who->rig = RIG_CREWMATE;
    who->armColor = new RGBColor(90, 5, 5);
    who->mouth_offset_y = 2;
    who->splash_offset_y = 2;
    who->splash_end_y = 17;
    who->nose_ball_dx = 1;
    who->show_misses = true;
    who->catchphrase = "Red looks sus...";
    who->signature = SIG_EJECT;
    who->signatureText = "Red was not The Impostor.";
    availSnowman.push_back(who);
    //this->who_right = who;

    who = new SnowmanPicture();
    who->pic_offset_x = -4;
    who->pic_offset_y = 20;
    who->splash_end_y = 16;
    who->splash_offset_y= 10;
    who->mouth_offset_x = 7;
    who->mouth_offset_y = 17;
    who->mouth_multiplier = 1.2;
    who->name = "Clark Griswold";
    who->catchphrase = "Fun old-fashioned family Christmas!";
    who->signature = SIG_TWINKLE_LIGHTS;
    who->signatureText = "Hallelujah!";
    who->show_misses = true;
    who->pic = RGBPicture::getPicture("clark_left.png");
    availSnowman.push_back(who);
    //this->who_right = who;

    who = new SnowmanPicture();
    who->pic_offset_x = -22;
    who->pic_offset_y = 20;
    who->splash_end_y = 24;
    who->splash_offset_y= 22;
    who->mouth_offset_x = 0;
    who->mouth_offset_y = 25;
    who->mouth_multiplier = 1.1;
    who->name = "Cousin Eddie";
    who->catchphrase = "Surprised to see us, Clark?";
    who->show_misses = false;
    who->pic = RGBPicture::getPicture("cousin_eddie.png");
    availSnowman.push_back(who);
    this->who_right = who;

    who = new SnowmanPicture();
    who->pic_offset_x = -6;
    who->pic_offset_y = 10;
    who->splash_end_y = 24;
    who->splash_offset_y= 22;
    who->mouth_offset_x = 0;
    who->mouth_offset_y = 20;
    who->mouth_multiplier = 1.1;
    who->name = "Tom Nook";
    who->catchphrase = "Hm? Yes, yes!";
    who->show_misses = true;
    who->pic = RGBPicture::getPicture("tom_nook.png");
    availSnowman.push_back(who);
    this->who_right = who;

    who = new SnowmanPicture();
    who->pic_offset_x = -2;
    who->pic_offset_y = 20;
    who->splash_end_y = 24;
    who->splash_offset_y= 22;
    who->mouth_offset_x = -7;
    who->mouth_offset_y = 20;
    who->mouth_multiplier = 1.5;
    who->name = "Charlie Brown";
    who->catchphrase = "Good grief!";
    who->signature = SIG_FALL;
    who->signatureText = "AAUGH!";
    who->show_misses = true;
    who->pic = RGBPicture::getPicture("charlie_brown.png");
    availSnowman.push_back(who);
    this->who_right = who;

    who = new SnowmanPicture();
    who->pic_offset_x = -2;
    who->pic_offset_y = 20;
    who->splash_end_y = 24;
    who->splash_offset_y= 22;
    who->mouth_offset_x = 0;
    who->mouth_offset_y = 25;
    who->mouth_multiplier = 1.5;
    who->name = "Sonic";
    who->catchphrase = "Gotta go fast!";
    who->signature = SIG_DASH;
    who->signatureText = "Too slow!";
    who->speed = 1.5;
    who->show_misses = true;
    who->pic = RGBPicture::getPicture("sonic_side_small.png");
    availSnowman.push_back(who);
    this->who_right = who;

    who = new SnowmanPicture();
    who->name = "Tails";
    who->rig = RIG_TAILS;
    who->armColor = new RGBColor(100, 45, 0);
    who->mouth_offset_y = 4;
    who->splash_offset_y = 4;
    who->splash_end_y = 18;
    who->nose_ball_dx = 1;
    who->show_misses = true;
    who->catchphrase = "Wait for me, Sonic!";
    who->signature = SIG_FLY;
    who->signatureText = "Look, I can fly!";
    availSnowman.push_back(who);
    this->who_right = who;

    who = new SnowmanPicture();
    who->pic_offset_x = 1;
    who->pic_offset_y = 8;
    who->splash_end_y = 16;
    who->splash_offset_y= 11;
    who->mouth_offset_x = -1;
    who->mouth_offset_y = 15;
    who->mouth_multiplier = 1.2;
    who->name = "The Grinch";
    who->catchphrase = "Stink. Stank. Stunk.";
    who->signature = SIG_STEAL_HAT;
    who->signatureText = "Your hat is MINE!";
    who->show_misses = false;
    who->pic = RGBPicture::getPicture("grinch_left.png");
    availSnowman.push_back(who);
    //this->who_right = who;

    who = new SnowmanPicture();
    who->name = "Minion";
    who->rig = RIG_MINION;
    who->armColor = new RGBColor(100, 80, 0);
    who->mouth_offset_y = 7;
    who->splash_offset_y = 7;
    who->splash_end_y = 19;
    who->nose_ball_dx = 3;
    who->show_misses = true;
    who->catchphrase = "Bello!";
    who->signature = SIG_BANANA;
    who->signatureText = "BANANA!";
    availSnowman.push_back(who);
    this->who_right = who;

    who = new SnowmanPicture();
    who->name = "Gingerbread Man";
    who->rig = RIG_GINGERBREAD;
    who->armColor = new RGBColor(65, 30, 8);
    who->mouth_offset_x = 7;
    who->mouth_offset_y = 1;
    who->splash_offset_y = 1;
    who->splash_end_y = 16;
    who->nose_ball_dx = 5;
    who->show_misses = true;
    who->catchphrase = "Run, run, as fast as you can!";
    who->signature = SIG_RUN_AWAY;
    who->signatureText = "You can't catch me, I'm the Gingerbread Man!";
    availSnowman.push_back(who);

    useTestCharacter();
    animationSpeed = who_right->speed;
}

/*
 * For testing a character: GREGSLIGHTS_SNOWMAN="The Grinch" ./GregsLights -t
 * keeps that character up and does its signature move every other move.
 */
void Snowmen::useTestCharacter()
{
    const char *name = getenv("GREGSLIGHTS_SNOWMAN");
    if (name == NULL || *name == 0)
    {
        return;
    }
    for (SnowmanPicture *p : availSnowman)
    {
        if (strcasecmp(p->name.c_str(), name) == 0)
        {
            testCharacter = p;
            who_right = p;
            printf("Snowman test mode: always %s\n", p->name.c_str());
            return;
        }
    }
    printf("GREGSLIGHTS_SNOWMAN: no character named %s\n", name);
}

void Snowmen::setGarageSign(GarageSign *g)
{
    this->garageSign = g;
}

int SnowmenGrid::getPos(int x, int y)
{
    int xmod = x%2;
    int pos = 0;

    if (xmod == 0)
    {
        pos = x * gridHeight + y;
    }
    else
    {
        pos = x*gridHeight + (gridHeight-1) - y;
    }
    return pos;
}

void SnowmenGrid::setPixal(int x, int y, RGBLight * p)
{
    pixals[getPos(x,y)] = p;
}

RGBLight *SnowmenGrid::getPixal(int x, int y)
{
    return pixals[getPos(x,y)];
}

RGBLight *SnowmenGrid::getBoard(int x, int y)
{
    int pos = y*gridWidth + x;
    return board[pos];
}


SnowmenGrid::SnowmenGrid(int width_, int height_, int dummy_with_, int dummy_height) : GenericGrid(width_,height_,dummy_with_,dummy_height)
{
// Setup Dummy Pials
    for (int i = 0 ; i < (height_ * width_); i++)
    {
        this->board[i] = new RGBLight(new DummyBulb(), new DummyBulb(), new DummyBulb());
    }
}

SnowmenGrid *  Snowmen::getSnowmen(int pos)
{
    if (pos != SNOWMAN_RIGHT && pos != SNOWMAN_LEFT)
    {
        throw "Invalid position";
    }
    return snowmen[pos];
}

SnowmenGrid *  Snowmen::getSkyGrid()
{
    return skyGrid;
}

SnowmenGrid *  Snowmen::getSplashGrid(int pos)
{
    if (pos != SNOWMAN_RIGHT && pos != SNOWMAN_LEFT)
    {
        throw "Invalid position";
    }
    return splash[pos];
}

pthread_mutex_t*  Snowmen::getLock()
{
    return &lock;
}

void Snowmen::lockSnowmen()
{
    pthread_mutex_lock(&lock);
}

void Snowmen::releaseSnowmen()
{
    pthread_mutex_unlock(&lock);
}

void Snowmen::duckSnowman(int pos)
{
    strcpy(message2, "Duck Snowman");
    int target = OTHER_SIDE(pos);
    double releaseX = (pos == SNOWMAN_LEFT ? 40 : YARD_RIGHT_X + 7);
    double endX = (target == SNOWMAN_RIGHT ? YARD_RIGHT_X + SNOWMEN_WIDTH + 6 : -6);

    // Ducks as it gets close, it sails over the top
    pos == SNOWMAN_LEFT ? throwLeft(true) : throwRight(true);
    ballFlight(pos, releaseX, RELEASE_Y, endX, 26, 2, SNOWBALL_RADIUS,
               pos == SNOWMAN_RIGHT ? throwBallColor : RGBColor::WHITE, FLIGHT_DELAY, REACT_DUCK);

    // Stand back up
    for (int d = 9; d >= 0; d--)
    {
        lockSnowmen();
        snowmen[target]->setBackground(RGBColor::BLACK);
        drawSnowmen(target, hatStatus[target], d);
        releaseSnowmen();
        write_data(SNOWBALL_DURATION * 2);
    }
}

void Snowmen::drawMouth(int pos, double mouthPos)
{

    int x = 0;
    int y = 0;
    SnowmenGrid * who = getSnowmen(pos);

    if (mouthPos < 1)
        return ;

    // Mouth
    if (pos == SNOWMAN_LEFT)
    {
        x=SNOWMEN_WIDTH/2+8;
        y=SNOWMEN_HEIGHT-60;
        who->drawCircle(x-1,y-1,mouthPos,RGBColor::BLACK);
        who->drawCircle(x,y-1,mouthPos,RGBColor::BLACK);
    }
    else
    {
        x=SNOWMEN_WIDTH/2-8;
        y=SNOWMEN_HEIGHT-60;

        // Handle offsets
        x += who_right->mouth_offset_x;
        y += who_right->mouth_offset_y;
        mouthPos *= who_right->mouth_multiplier;

        who->drawCircle(x+1,y-1,mouthPos,RGBColor::BLACK);
        who->drawCircle(x,y-1,mouthPos,RGBColor::BLACK);
    }

}

void Snowmen::eatSnowball(int pos)
{
    strcpy(message2, "Eat Snowball");
    int target = OTHER_SIDE(pos);
    double releaseX = (pos == SNOWMAN_LEFT ? 40 : YARD_RIGHT_X + 7);
    double mouthX, mouthY;
    if (target == SNOWMAN_RIGHT)
    {
        mouthX = YARD_RIGHT_X + SNOWMEN_WIDTH/2 - 8 + who_right->mouth_offset_x;
        mouthY = SNOWMEN_HEIGHT - 61 + who_right->mouth_offset_y;
    }
    else
    {
        mouthX = SNOWMEN_WIDTH/2 + 8;
        mouthY = SNOWMEN_HEIGHT - 61;
    }

    // Mouth opens as it arrives
    pos == SNOWMAN_LEFT ? throwLeft(true) : throwRight(true);
    ballFlight(pos, releaseX, RELEASE_Y, mouthX, mouthY, 6, SNOWBALL_RADIUS,
               pos == SNOWMAN_RIGHT ? throwBallColor : RGBColor::WHITE, FLIGHT_DELAY, REACT_EAT);

    // Chew and close
    for (int i = 9; i >= 0; i--)
    {
        lockSnowmen();
        snowmen[target]->setBackground(RGBColor::BLACK);
        drawSnowmen(target, hatStatus[target]);
        drawMouth(target, i * 0.3);
        releaseSnowmen();
        write_data(SNOWBALL_DURATION * 2);
    }
    getSkyGrid()->writeText(RGBColor::GREEN,16,0,"YUM!", false);
    write_data(2.0);
    getSkyGrid()->setBackground(RGBColor::BLACK);
}


void Snowmen::test_snowmen()
{
    if(0)
    {
        this->run();
    }

    if(0)
    {
        getSplashGrid(SNOWMAN_LEFT)->setBackground(RGBColor::BLUE);
        skyGrid->setBackground(RGBColor::PURPLE);
        skyGrid->getPixal(0,0)->set(RGBColor::GREEN);
        skyGrid->getPixal(SKY_GRID_WIDTH-1,SKY_GRID_HEIGHT-1)->set(RGBColor::RED);
        write_data(5.0);
    }

    if(1)
    {
        strcpy(message2, "Align Snowman");
        // Alignment lines
        getSnowmen(SNOWMAN_RIGHT)->setBackground(RGBColor::BLUE);
        getSnowmen(SNOWMAN_LEFT)->setBackground(RGBColor::BLUE);
        getSplashGrid(SNOWMAN_LEFT)->setBackground(RGBColor::BLUE);
        getSplashGrid(SNOWMAN_RIGHT)->setBackground(RGBColor::BLUE);
        skyGrid->setBackground(RGBColor::BLUE);

        for (int x = 0; x < SKY_GRID_WIDTH; x++)
        {
            skyGrid->getPixal(x,10)->set(RGBColor::WHITE); // 10 is top
            skyGrid->getPixal(x,SKY_GRID_HEIGHT-1)->set(RGBColor::WHITE); // 10 is top
        }

        for (int x =0; x < SPLASH_GRID_WIDTH; x++)
        {
            splash[SNOWMAN_LEFT]->getPixal(x,0)->set(RGBColor::WHITE);
            splash[SNOWMAN_RIGHT]->getPixal(x,0)->set(RGBColor::WHITE);
            splash[SNOWMAN_LEFT]->getPixal(x,13)->set(RGBColor::WHITE);
            splash[SNOWMAN_RIGHT]->getPixal(x,13)->set(RGBColor::WHITE);
        }

        write_data(5.0);
    }


    if(0)
    {
        strcpy(message2, "Test Vertical Lines");
        // test vertical lines
        getSnowmen(SNOWMAN_RIGHT)->setBackground(RGBColor::BLUE);
        getSnowmen(SNOWMAN_LEFT)->setBackground(RGBColor::BLUE);
        getSplashGrid(SNOWMAN_RIGHT)->setBackground(RGBColor::BLUE);
        skyGrid->setBackground(RGBColor::BLUE);

        getSplashGrid(SNOWMAN_LEFT)->setBackground(RGBColor::BLUE);

        write_data(2.0);
        for (int x = SKY_GRID_WIDTH-1; x >= 0; x--)
        {
            RGBColor *color = ((x%2) == 0 ? RGBColor::GREEN : RGBColor::RED);
            for (int y = 0; y < SNOWMEN_HEIGHT; y++)
            {
                if (x < SNOWMEN_WIDTH)
                {
                    getSnowmen(SNOWMAN_LEFT)->getPixal(x,y)->set(color);
                    getSnowmen(SNOWMAN_RIGHT)->getPixal(x,y)->set(color);
                }
                if (x < SPLASH_GRID_WIDTH && y < SPLASH_GRID_HEIGHT)
                {
                    getSplashGrid(SNOWMAN_LEFT)->getPixal(x,y)->set(color);
                    getSplashGrid(SNOWMAN_RIGHT)->getPixal(x,y)->set(color);
                }
                if (x < SKY_GRID_WIDTH && y < SKY_GRID_HEIGHT)
                {
                    skyGrid->getPixal(x,y)->set(color);
                }
                write_data(0.005);
            }
        }
        write_data(3.0);
    }
}

void Snowmen::setAllOff()
{
    // Turn things off
    getSplashGrid(SNOWMAN_LEFT)->setBackground(RGBColor::BLACK);
    getSplashGrid(SNOWMAN_RIGHT)->setBackground(RGBColor::BLACK);
    getSnowmen(SNOWMAN_LEFT)->setBackground(RGBColor::BLACK);
    getSnowmen(SNOWMAN_RIGHT)->setBackground(RGBColor::BLACK);
    getSkyGrid()->setBackground(RGBColor::BLACK);


}

void Snowmen::run()
{
    while(1)
    {
        publishMqtt();
        if (timeinfo->isDebug())
        {
            test_snowmen();
            setAllOff();
        }
        else if (timeinfo->isDisplayHours())
        {
            if (midnightShowDue())
                midnightShow();
            else
                do_it_snowmen();
        }
        else
        {
            sprintf(message2, "Sleeping during day as hour is %d", timeinfo->getHourOfDay());
            setAllOff();
            sleep(2);
        }
    }
}

void Snowmen::hitNose(int snowmen)
{
    strcpy(message2, "Hit Nose");
    ++noseBalls[snowmen];
    ++score[OTHER_SIDE(snowmen)];

    lockSnowmen();
    getSnowmen(snowmen)->setBackground(RGBColor::BLACK);
    drawSnowmen(snowmen, hatStatus[snowmen]);
    releaseSnowmen();
}


// Fade snowball
void Snowmen::fadeNoseBalls()
{
    strcpy(message2, "Fade Nose Balls");

    int i = 100;
    while (i> -1)
    {
        RGBColor *c = new  RGBColor(i,i,i);
        noseBallColor = c;
        lockSnowmen();
        drawSnowmen(SNOWMAN_LEFT, hatStatus[SNOWMAN_LEFT]);
        drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT]);
        releaseSnowmen();
        write_data(SNOWBALL_DURATION);
        i -=5;
        noseBallColor = RGBColor::WHITE;
        delete c; // Memory Management
    }

    noseBalls[SNOWMAN_LEFT] = noseBalls[SNOWMAN_RIGHT] = 0;
    lockSnowmen();
    drawSnowmen(SNOWMAN_LEFT, hatStatus[SNOWMAN_LEFT]);
    drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT]);
    releaseSnowmen();
}


void Snowmen::placeHatBack(int pos)
{
    RGBPicture *hat[4];
    if (pos == SNOWMAN_LEFT)
    {
        hat[0] = hatPicture(0, true);
        hat[1] = hatPicture(10, true);
        hat[2] = hatPicture(0, true);
        hat[3] = hatPicture(-10, true);
    }
    else
    {
        hat[0] = hatPicture(0, false);
        hat[1] = hatPicture(10, false);
        hat[2] = hatPicture(0, false);
        hat[3] = hatPicture(-10, false);
    }
    GenericGrid *snowman = getSnowmen(pos);
    strcpy(message2, "Place Hat Back");


    int hatId = 0;

    int end_x= (pos == SNOWMAN_RIGHT ? 7 : (SNOWMEN_WIDTH/2-16));

    for (int y = -28; y < -1; y++)
    {
        snowman->showPictureNow(*hat[hatId], end_x, y, true);
        write_data(SNOWBALL_DURATION*3);
        lockSnowmen();
        snowman->setBackground(RGBColor::BLACK);
        drawSnowmen(pos,false);
        releaseSnowmen();
        if (++hatId > 3)
        {
            hatId = 0;
        }
    }
    hatStatus[pos] = true;
    lockSnowmen();
    drawSnowmen(pos,true);
    releaseSnowmen();


}

void Snowmen::hitHat(int pos)
{
    strcpy(message2, "Hit Hat");
    ++score[OTHER_SIDE(pos)];

    double duration = SNOWBALL_DURATION * 2.5;
    RGBPicture *hats[10];
    int pos_x[] = {7,10,13,16,19,21,25,28,31,34};
    int pos_y[] = {-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,};
    if (pos == SNOWMAN_RIGHT && hatStolen)
    {
        // Knocking the stolen hat off the Grinch
        hats[0] = hatPicture(0, true);
        hats[1] = hatPicture(10, true);
        hats[2] = hatPicture(20, true);
        hats[3] = hatPicture(30, true);
        hats[4] = hatPicture(40, true);
        hats[5] = hatPicture(50, true);
        hats[6] = hatPicture(60, true);
        hats[7] = hatPicture(70, true);
        hats[8] = hatPicture(80, true);
        hats[9] = hatPicture(90, true);
    }
    else if (pos == SNOWMAN_RIGHT)
    {
        hats[0] = hatPicture(0, false);
        hats[1] = hatPicture(10, false);
        hats[2] = hatPicture(20, false);
        hats[3] = hatPicture(30, false);
        hats[4] = hatPicture(40, false);
        hats[5] = hatPicture(50, false);
        hats[6] = hatPicture(60, false);
        hats[7] = hatPicture(70, false);
        hats[8] = hatPicture(80, false);
        hats[9] = hatPicture(90, false);
    }
    else
    {
        hats[0] = hatPicture(0, true);
        hats[1] = hatPicture(-10, true);
        hats[2] = hatPicture(-20, true);
        hats[3] = hatPicture(-30, true);
        hats[4] = hatPicture(-40, true);
        hats[5] = hatPicture(-50, true);
        hats[6] = hatPicture(-60, true);
        hats[7] = hatPicture(-70, true);
        hats[8] = hatPicture(-80, true);
        hats[9] = hatPicture(-90, true);
    }
    GenericGrid *snowman = getSnowmen(pos);

    for (int i = 0; i < 10; i++)
    {
        int x = (pos == SNOWMAN_RIGHT ? pos_x[i] : (SNOWMEN_WIDTH/2 - pos_x[i] - 10));
        lockSnowmen();
        snowman->setBackground(RGBColor::BLACK);
        drawSnowmen(pos, false);
        RGBPicture *hat = hats[i];
        snowman->showPictureNow(*hat, x, pos_y[i], true);
        releaseSnowmen();
        write_data(duration);
    }

    // cleanup
    lockSnowmen();
    snowman->setBackground(RGBColor::BLACK);
    drawSnowmen(pos, false);
    releaseSnowmen();
    hatStatus[pos] = false;
    if (pos == SNOWMAN_RIGHT)
    {
        hatStolen = false;
    }
    write_data(duration);

}

/*
 * xShift/yShift move the right character (and its hat) by pixels.
 * Only used by the signature moves.
 */
void Snowmen::drawSnowmen(int pos, bool withHat, int offset, int xShift, int yShift)
{
    int x,y;
    int topOffset = 3*offset;
    int midOffset = 2*offset;
    GenericGrid * who = getSnowmen(pos);

    if (pos == SNOWMAN_RIGHT && who_right->pic == NULL && who_right->rig != RIG_SNOWMAN)
    {
        drawRig(who, offset, xShift, yShift);
    }
    else if ((pos == SNOWMAN_LEFT) || (who_right->pic == NULL))
    {
        xShift = yShift = 0;  // Only characters move

        //TOP
        who->drawCircle(SNOWMEN_WIDTH/2,SNOWMEN_HEIGHT-65+topOffset,10,RGBColor::WHITE);
        //Mid
        who->drawCircle(SNOWMEN_WIDTH/2,SNOWMEN_HEIGHT-45+midOffset,14,RGBColor::WHITE);
        //Bottom
        who->drawCircle(SNOWMEN_WIDTH/2,SNOWMEN_HEIGHT-20+offset,20,RGBColor::WHITE);

        //Fix the one on edge points bottom
        who->getPixal(SNOWMEN_WIDTH/2-20,SNOWMEN_HEIGHT-19+offset)->set(RGBColor::WHITE);
        who->getPixal(SNOWMEN_WIDTH/2-20,SNOWMEN_HEIGHT-21+offset)->set(RGBColor::WHITE);
        who->getPixal(SNOWMEN_WIDTH/2+20,SNOWMEN_HEIGHT-19+offset)->set(RGBColor::WHITE);
        who->getPixal(SNOWMEN_WIDTH/2+20,SNOWMEN_HEIGHT-21+offset)->set(RGBColor::WHITE);

        //Fix the one on edge points MID
        who->getPixal(SNOWMEN_WIDTH/2-14,SNOWMEN_HEIGHT-46+midOffset)->set(RGBColor::WHITE);
        who->getPixal(SNOWMEN_WIDTH/2-14,SNOWMEN_HEIGHT-44+midOffset)->set(RGBColor::WHITE);
        who->getPixal(SNOWMEN_WIDTH/2+14,SNOWMEN_HEIGHT-46+midOffset)->set(RGBColor::WHITE);
        who->getPixal(SNOWMEN_WIDTH/2+14,SNOWMEN_HEIGHT-44+midOffset)->set(RGBColor::WHITE);

        //Fix the one on edge points TOP
        who->getPixal(SNOWMEN_WIDTH/2-10,SNOWMEN_HEIGHT-64+topOffset)->set(RGBColor::WHITE);
        who->getPixal(SNOWMEN_WIDTH/2-10,SNOWMEN_HEIGHT-66+topOffset)->set(RGBColor::WHITE);
        who->getPixal(SNOWMEN_WIDTH/2+10,SNOWMEN_HEIGHT-64+topOffset)->set(RGBColor::WHITE);
        who->getPixal(SNOWMEN_WIDTH/2+10,SNOWMEN_HEIGHT-66+topOffset)->set(RGBColor::WHITE);

        who->getPixal(SNOWMEN_WIDTH/2-1,SNOWMEN_HEIGHT-75+topOffset)->set(RGBColor::WHITE);
        who->getPixal(SNOWMEN_WIDTH/2+1,SNOWMEN_HEIGHT-75+topOffset)->set(RGBColor::WHITE);
        //Nose
        int startX = SNOWMEN_WIDTH/2+8;
        int endX = SNOWMEN_WIDTH/2+16;
        y = SNOWMAN_NOSE_HEIGHT + topOffset;
        if (pos == SNOWMAN_RIGHT)
        {
            startX -=23;
            endX -=23;
        }


        for (x = startX; x < endX; x++)
        {
            who->getPixal(x,y)->set(RGBColor::ORANGE);
            who->getPixal(x,y-1)->set(RGBColor::ORANGE);
        }

        // Eye
        x = (pos==SNOWMAN_LEFT ? SNOWMEN_WIDTH/2+5 : SNOWMEN_WIDTH/2-4);
        who->drawCircle(x,SNOWMEN_HEIGHT-70 + topOffset,1,RGBColor::BLACK);

        //Buttons
        who->drawCircle(SNOWMEN_WIDTH/2,SNOWMEN_HEIGHT-26+ midOffset,1,RGBColor::BLACK);
        who->drawCircle(SNOWMEN_WIDTH/2,SNOWMEN_HEIGHT-38+ midOffset,1,RGBColor::BLACK);
        who->drawCircle(SNOWMEN_WIDTH/2,SNOWMEN_HEIGHT-50+ midOffset,1,RGBColor::BLACK);

        // Mouth
        if (pos == SNOWMAN_LEFT)
        {
            x=SNOWMEN_WIDTH/2+8;
            y=SNOWMEN_HEIGHT-60+ topOffset;
            who->getPixal(x,y)->set(RGBColor::BLACK);
            who->getPixal(x-1,y)->set(RGBColor::BLACK);
            who->getPixal(x-2,y-1)->set(RGBColor::BLACK);
            who->getPixal(x-3,y-2)->set(RGBColor::BLACK);
        }
        else
        {
            x=SNOWMEN_WIDTH/2-8;
            y=SNOWMEN_HEIGHT-60+ topOffset;
            who->getPixal(x,y)->set(RGBColor::BLACK);
            who->getPixal(x+1,y)->set(RGBColor::BLACK);
            who->getPixal(x+2,y-1)->set(RGBColor::BLACK);
            who->getPixal(x+3,y-2)->set(RGBColor::BLACK);
        }
    }
    else
    {
        RGBPicture *pic = who_right->pic;
        who->showPictureNow(*pic, who_right->pic_offset_x+xShift, who_right->pic_offset_y+topOffset+yShift,true);
    }

    if (withHat)
    {
        RGBPicture *hat = hatPicture(0, false);
        if (pos == SNOWMAN_LEFT || hatStolen)
        {
            hat = hatPicture(0, true);
        }
        who->showPictureNow(*hat, 7 + xShift, -2 + topOffset + yShift, true);
    }



    // Snowball Nose L1
    if (noseBalls[pos] > 0)
    {
        x = (pos == SNOWMAN_RIGHT ? SNOWMEN_WIDTH - (SNOWMEN_WIDTH/2+14) + who_right->nose_ball_dx + xShift : SNOWMEN_WIDTH/2+12);
        who->drawCircle(x, SNOWMAN_NOSE_HEIGHT-1 + topOffset + yShift, BALL_SIZE_1IN, noseBallColor);
    }

    if (noseBalls[pos] > 1)
    {
        x = (pos == SNOWMAN_RIGHT ? SNOWMEN_WIDTH - (SNOWMEN_WIDTH/2+18) + who_right->nose_ball_dx + xShift : SNOWMEN_WIDTH/2+16);
        who->drawCircle(x, SNOWMAN_NOSE_HEIGHT-1 + topOffset + yShift, BALL_SIZE_1IN, noseBallColor);
    }

    // If fading then draw nose again.
    if (noseBallColor->getBlue() < 100 && (pos == SNOWMAN_LEFT || who_right->isPlainSnowman()))
    {

        int startX = SNOWMEN_WIDTH/2+8;
        int endX = SNOWMEN_WIDTH/2+16;
        y = SNOWMAN_NOSE_HEIGHT + topOffset;
        if (pos == SNOWMAN_RIGHT)
        {
            startX -=23;
            endX -=23;
        }
        for (x = startX; x < endX; x++)
        {
            who->getPixal(x,y)->set(RGBColor::ORANGE);
            who->getPixal(x,y-1)->set(RGBColor::ORANGE);
        }
    }



    drawGroundSnow(pos, RGBColor::WHITE);

}

void DrawLine(GenericGrid *grid, int startX, int endX, double mx, int b, RGBColor *color)
{
    int x,y;
    for (x = startX; x<=endX; x++)
    {
        y = mx*x + b;
        grid->getPixal(x,y)->set(color);
    }
}

/*
 * Wind up and release. ballFlight() carries it from there.
 */
void Snowmen::throwRight(bool loft)
{
    const int sholder_x = 28;
    const int sholder_y = 42;
    //const int ball_x[] = {12+30,12+30,11+30, 10+30, 9+30, 8+30, 8+30, 7+30, 7+30, 6+30, 33, 30, 27, 24, 21, 18, 15, 12, 9, 6, 3, 1};
    const int ball_x[] = {SNOWMEN_WIDTH-12,SNOWMEN_WIDTH-12,SNOWMEN_WIDTH-11, SNOWMEN_WIDTH-10, SNOWMEN_WIDTH-9, SNOWMEN_WIDTH-8, SNOWMEN_WIDTH-8, SNOWMEN_WIDTH-7, SNOWMEN_WIDTH-7, SNOWMEN_WIDTH-6, SNOWMEN_WIDTH-8, SNOWMEN_WIDTH-10, SNOWMEN_WIDTH-12, SNOWMEN_WIDTH-14, SNOWMEN_WIDTH-16, SNOWMEN_WIDTH-19, SNOWMEN_WIDTH-22, SNOWMEN_WIDTH-25, SNOWMEN_WIDTH-28, SNOWMEN_WIDTH-32, SNOWMEN_WIDTH-36, SNOWMEN_WIDTH-40};
    const int ball_y[] = {16,16,16,16, 15, 15, 15, 14, 14, 13, 13, 12, 12, 11, 12, 12, 12, 12, 13, 14, 15, 17};
    const int elbow_x[] = {SNOWMEN_WIDTH-1,SNOWMEN_WIDTH-2,SNOWMEN_WIDTH-3, SNOWMEN_WIDTH-4, SNOWMEN_WIDTH-5, SNOWMEN_WIDTH-5, SNOWMEN_WIDTH-6, SNOWMEN_WIDTH-7, SNOWMEN_WIDTH-8, SNOWMEN_WIDTH-9};
    const int elbow_y[] = {30,30,30, 30, 30, 30, 30, 30, 30, 30};



    GenericGrid *right = getSnowmen(SNOWMAN_RIGHT);
    throwing = true;  // Until armFollowThrough() puts the arm down


    // Pull back the Arm
    for (int i = 0; i< 10; i++)
    {
        lockSnowmen();
        right->setBackground(RGBColor::BLACK);
        drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT]);

        right->plotLineWidth(elbow_x[i],elbow_y[i],sholder_x,sholder_y,2.0,who_right->armColor);
        right->plotLineWidth(elbow_x[i],elbow_y[i],ball_x[i],ball_y[i],2.0,who_right->armColor);
        right->drawCircle(ball_x[i],ball_y[i],BALL_SIZE_1IN, throwBallColor);
        releaseSnowmen();
        write_data(SNOWBALL_DURATION);
    }

    // Move the Arm foward as a Straight line
    for (int i = 10; i< 22; i++)
    {
        lockSnowmen();
        right->setBackground(RGBColor::BLACK);
        drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT]);

        right->plotLineWidth(sholder_x,sholder_y,ball_x[i],ball_y[i],2.0,who_right->armColor);
        right->drawCircle(ball_x[i],ball_y[i],BALL_SIZE_1IN, throwBallColor);
        releaseSnowmen();
        write_data(SNOWBALL_DURATION);
    }
}

/*
 * Wind up and release. ballFlight() carries it from there.
 */
void Snowmen::throwLeft(bool loft)
{
    const int sholder_x = 16;
    const int sholder_y = 42;
    const int ball_x[] = {12,12,11, 10, 9, 8, 8, 7, 7, 6, 8, 10, 12, 14, 16, 19, 22, 25, 28, 32, 36, 40};
    const int ball_y[] = {16,16,16,16, 15, 15, 15, 14, 14, 13, 13, 12, 12, 11, 12, 12, 12, 12, 13, 14, 15, 17};
    const int elbow_x[] = {1,2,3, 4, 5, 5, 6, 7, 8, 9};
    const int elbow_y[] = {30,30,30, 30, 30, 30, 30, 30, 30, 30};



    GenericGrid *left = getSnowmen(SNOWMAN_LEFT);

    // Pull back the Arm
    for (int i = 0; i< 10; i++)
    {
        lockSnowmen();
        left->setBackground(RGBColor::BLACK);
        drawSnowmen(SNOWMAN_LEFT, hatStatus[SNOWMAN_LEFT]);

        left->plotLineWidth(elbow_x[i],elbow_y[i],sholder_x,sholder_y,2.0,RGBColor::WHITE);
        left->plotLineWidth(elbow_x[i],elbow_y[i],ball_x[i],ball_y[i],2.0,RGBColor::WHITE);
        left->drawCircle(ball_x[i],ball_y[i],BALL_SIZE_1IN, RGBColor::WHITE);
        releaseSnowmen();
        write_data(SNOWBALL_DURATION);
    }

    // Move the Arm foward as a Straight line
    for (int i = 10; i< 22; i++)
    {
        lockSnowmen();
        left->setBackground(RGBColor::BLACK);
        drawSnowmen(SNOWMAN_LEFT, hatStatus[SNOWMAN_LEFT]);

        left->plotLineWidth(sholder_x,sholder_y,ball_x[i],ball_y[i],2.0,RGBColor::WHITE);
        left->drawCircle(ball_x[i],ball_y[i],BALL_SIZE_1IN, RGBColor::WHITE);
        releaseSnowmen();
        write_data(SNOWBALL_DURATION);
    }
}

void Snowmen::throwLeftStickNose(bool arch)
{
    strcpy(message2, "Throw Left Nose");
    throwLeft(arch);
    ballFlight(SNOWMAN_LEFT, 40, RELEASE_Y,
               YARD_RIGHT_X + SNOWMEN_WIDTH - (SNOWMEN_WIDTH/2+14) + who_right->nose_ball_dx, SNOWMAN_NOSE_HEIGHT - 1,
               arch ? -6 : 16, SNOWBALL_RADIUS, RGBColor::WHITE, FLIGHT_DELAY);
    hitNose(SNOWMAN_RIGHT);
}

void Snowmen::throwRightStickNose(bool arch)
{
    strcpy(message2, "Throw Right Stick Nose");
    throwRight(arch);
    ballFlight(SNOWMAN_RIGHT, YARD_RIGHT_X + 7, RELEASE_Y, SNOWMEN_WIDTH/2 + 12, SNOWMAN_NOSE_HEIGHT - 1,
               arch ? -6 : 16, SNOWBALL_RADIUS, throwBallColor, FLIGHT_DELAY);
    hitNose(SNOWMAN_LEFT);
}

void Snowmen::throwHitHat(int pos)
{
    strcpy(message2, "Throw Hit Hat");
    if (pos == SNOWMAN_LEFT)
    {
        throwLeft(true);
        ballFlight(SNOWMAN_LEFT, 40, RELEASE_Y, YARD_RIGHT_X + 12, 13, -6, SNOWBALL_RADIUS, RGBColor::WHITE, FLIGHT_DELAY);
        hitHat(SNOWMAN_RIGHT);
    }
    else
    {
        throwRight(true);
        ballFlight(SNOWMAN_RIGHT, YARD_RIGHT_X + 7, RELEASE_Y, SNOWMEN_WIDTH - 12, 13, -6, SNOWBALL_RADIUS, throwBallColor, FLIGHT_DELAY);
        hitHat(SNOWMAN_LEFT);
    }
}

void Snowmen::throwGround(int pos, bool goHigh)
{
    int target = OTHER_SIDE(pos);
    // Lands on the snow pile next to the other snowman
    double groundX = (target == SNOWMAN_RIGHT ? YARD_RIGHT_X - 4 : SNOWMEN_WIDTH + 2);
    if (pos == SNOWMAN_LEFT)
    {
        throwLeft(goHigh);
        ballFlight(pos, 40, RELEASE_Y, groundX, SNOWMEN_HEIGHT - 3, goHigh ? -8 : 12, SNOWBALL_RADIUS, RGBColor::WHITE, FLIGHT_DELAY);
    }
    else
    {
        throwRight(goHigh);
        ballFlight(pos, YARD_RIGHT_X + 7, RELEASE_Y, groundX, SNOWMEN_HEIGHT - 3, goHigh ? -8 : 12, SNOWBALL_RADIUS, throwBallColor, FLIGHT_DELAY);
    }

    ++groundSnowLevel[target];
    lockSnowmen();
    drawGroundSnow(target, RGBColor::WHITE);
    releaseSnowmen();
}

void Snowmen::drawGroundSnow(int pos, RGBColor *color)
{
    double level = groundSnowLevel[pos];
    int x,y;

    if (pos == SNOWMAN_RIGHT && !(this->who_right->show_misses))
    {
        return;
    }

    if (level <= 0)
    {
        return;
    }
    if (level > 4)
    {
        level = 4;
    }
    GenericGrid *splash = getSplashGrid(pos);
    GenericGrid *snowman = getSnowmen(pos);

    y = SNOWMEN_HEIGHT -2;
    x = pos== SNOWMAN_RIGHT ? 1 : SNOWMEN_WIDTH -2;
    snowman->drawCircle(x,y,BALL_SIZE_1IN * level, color);

    y= SPLASH_GRID_HEIGHT -1;
    x = pos== SNOWMAN_LEFT ? 1 : SPLASH_GRID_WIDTH -2;
    splash->drawCircle(x,y,BALL_SIZE_2IN * level,color);

}

void Snowmen::fadeSnow()
{
    strcpy(message2, "Fade Snow");

    while(groundSnowLevel[SNOWMAN_LEFT] > 0 || groundSnowLevel[SNOWMAN_RIGHT] > 0)
    {
        lockSnowmen();
        drawGroundSnow(SNOWMAN_LEFT, RGBColor::BLACK);
        drawGroundSnow(SNOWMAN_RIGHT, RGBColor::BLACK);
        groundSnowLevel[SNOWMAN_LEFT] += -0.1;
        groundSnowLevel[SNOWMAN_RIGHT] += -0.1;
        drawGroundSnow(SNOWMAN_LEFT, RGBColor::WHITE);
        drawGroundSnow(SNOWMAN_RIGHT, RGBColor::WHITE);
        drawSnowmen(SNOWMAN_LEFT, hatStatus[SNOWMAN_LEFT]);
        drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT]);
        releaseSnowmen();
        write_data(SNOWBALL_DURATION*3);
    }

    groundSnowLevel[SNOWMAN_LEFT] = 0;
    groundSnowLevel[SNOWMAN_RIGHT] = 0;

}

/*
 * Mortar on a splash grid (2" lights), laid out for the left side and
 * mirrored on the right. A short, wide barrel that flares out to an open
 * mouth, sitting in a square wooden bed. It's kept squat with no round
 * parts at the base so it can't be mistaken for anything rude on the real
 * lights. The barrel points at the spot where the ball can cross into the
 * sky with every light lit (see ballFlight), so the ball comes straight
 * out of it. Mouth at (15,27).
 */
void Snowmen::drawCannon(int pos, int dropY, int recoil, int flash)
{
    static RGBColor *brass = new RGBColor(80, 50, 5);
    static RGBColor *brassBright = new RGBColor(100, 85, 30);
    static RGBColor *wood = new RGBColor(80, 5, 5);
    static RGBColor *woodTop = new RGBColor(100, 25, 10);
    static RGBColor *flashOuter = new RGBColor(100, 40, 0);
    GenericGrid *g = splash[pos];
    const double bx = 8, by = 41, mx = 15, my = 27;          // Base and mouth centers
    const double len = hypot(mx - bx, my - by);
    const double ax = (mx - bx) / len, ay = (my - by) / len;  // Along the barrel
    const double px = -ay, py = ax;                           // Across it

    // Fills the convex shape pts (left side layout) on the grid, clipped
    auto fill = [&](std::vector<std::pair<double, double>> pts, RGBColor *color)
    {
        int n = pts.size();
        double area = 0;    // Its sign gives the winding
        for (int i = 0; i < n; i++)
            area += pts[i].first * pts[(i + 1) % n].second - pts[(i + 1) % n].first * pts[i].second;
        double dir = (area < 0 ? -1 : 1);
        for (int gx = 0; gx < SPLASH_GRID_WIDTH; gx++)
        {
            double lx = (pos == SNOWMAN_LEFT ? gx : SPLASH_GRID_WIDTH - 1 - gx) + recoil;
            for (int gy = 0; gy < SPLASH_GRID_HEIGHT; gy++)
            {
                double ly = gy - dropY;
                bool inside = true;
                for (int i = 0; i < n && inside; i++)
                {
                    auto a = pts[i], b = pts[(i + 1) % n];
                    double cross = dir * ((b.first - a.first) * (ly - a.second) - (b.second - a.second) * (lx - a.first));
                    inside = (cross >= -0.5 * hypot(b.first - a.first, b.second - a.second));
                }
                if (inside)
                    g->getPixal(gx, gy)->set(color);
            }
        }
    };
    // A point on the barrel: t along it from the base, w across it
    auto at = [&](double t, double w) { return std::make_pair(bx + ax*t + px*w, by + ay*t + py*w); };
    // Ellipse across the barrel at t
    auto ring = [&](double t, double halfW, double halfH)
    {
        std::vector<std::pair<double, double>> pts;
        for (int k = 0; k < 16; k++)
        {
            double a = k * 2 * M_PI / 16;
            pts.push_back(at(t + halfH * sin(a), halfW * cos(a)));
        }
        return pts;
    };

    // Barrel: narrow at the base, flared at the mouth, with a band
    fill({at(0, -4.5), at(len - 1, -6), at(len - 1, 6), at(0, 4.5)}, brass);
    fill({at(4.5, -5.2), at(6, -5.4), at(6, 5.4), at(4.5, 5.2)}, brassBright);

    // Open mouth: bright lip around a dark bore
    fill(ring(len - 1, 7, 2.3), brassBright);
    fill(ring(len - 0.8, 4.4, 1.1), RGBColor::BLACK);

    // Wooden bed on the ground, covering the bottom of the barrel
    fill({{1, 38}, {19, 38}, {19, 47.5}, {1, 47.5}}, wood);
    fill({{1, 38}, {19, 38}, {19, 39.5}, {1, 39.5}}, woodTop);
    fill({{5, 40}, {6.5, 40}, {6.5, 47.5}, {5, 47.5}}, brassBright);
    fill({{13.5, 40}, {15, 40}, {15, 47.5}, {13.5, 47.5}}, brassBright);

    // Muzzle flash
    if (flash > 0)
    {
        auto f = at(len + 3, 0);
        double fx = f.first - recoil, fy = f.second + dropY;
        if (pos != SNOWMAN_LEFT)
            fx = SPLASH_GRID_WIDTH - 1 - fx;
        g->drawCircle((int)round(fx), (int)round(fy), 1.5 + flash, flashOuter);
        g->drawCircle((int)round(fx), (int)round(fy), flash, RGBColor::YELLOW);
    }
}

/*
 * What to call a side on the sky. When both are plain snowmen, their hats
 * tell them apart.
 */
std::string Snowmen::sideName(int pos)
{
    if (who_right->isPlainSnowman())
        return (pos == SNOWMAN_LEFT ? "Green Hat" : "Red Hat");
    return (pos == SNOWMAN_LEFT ? "Snowman" : who_right->name);
}

/*
 * What goes between the numbers on the scoreboard: the name after a
 * dedicated throw, sometimes "for NAME" with a recently dedicated name (so
 * kids who looked up late get another look), otherwise SCORE
 */
std::string Snowmen::scoreLabel()
{
    if (!scoreName.empty())
        return scoreName;

    time_t now = time(NULL);
    while (!recentNames.empty() &&
           (now - recentNames.front().when > RECENT_NAME_SECONDS ||
            recentNames.front().replays >= RECENT_NAME_REPLAYS))
    {
        recentNames.pop_front();
    }
    if (recentNames.empty() || rand() % RECENT_NAME_CHANCE != 0)
        return "SCORE";

    // Least replayed first, so every recent name gets its turn
    RecentName *pick = NULL;
    for (auto &recent : recentNames)
    {
        if (now - recent.when <= RECENT_NAME_SECONDS && recent.replays < RECENT_NAME_REPLAYS &&
                (pick == NULL || recent.replays < pick->replays))
            pick = &recent;
    }
    if (pick == NULL)
        return "SCORE";
    pick->replays++;
    return "for " + pick->name;
}

/*
 * The score in the sky: each side's number on its own side, in its hat
 * colour, with SCORE (or a texted name, see scoreLabel()) between them
 */
void Snowmen::showScore()
{
    GenericGrid *sky = getSkyGrid();
    snprintf(message2, sizeof(message2), "Score %d - %d", score[SNOWMAN_LEFT], score[SNOWMAN_RIGHT]);
    char left[8], right[8];
    snprintf(left, sizeof(left), "%d", score[SNOWMAN_LEFT]);
    snprintf(right, sizeof(right), "%d", score[SNOWMAN_RIGHT]);

    sky->setBackground(RGBColor::BLACK);
    // Measure by drawing it in black, which leaves the cleared sky unchanged
    int rightWidth = sky->writeText(RGBColor::BLACK, 0, SKY_BIG_TEXT_Y, right, false) - 2;
    int leftEnd = sky->writeText(RGBColor::GREEN, 3, SKY_BIG_TEXT_Y, left, false);
    sky->writeText(RGBColor::RED, SKY_GRID_WIDTH - 3 - rightWidth, SKY_BIG_TEXT_Y, right, false);

    // A name must fit between the numbers: try the first word, else SCORE
    std::string label = scoreLabel();
    int room = SKY_GRID_WIDTH - 2 * std::max(leftEnd, 3 + rightWidth + 2);
    if (GenericGrid::getTextWidthThin(label) > room)
        label = label.substr(0, label.find(' ', label.compare(0, 4, "for ") == 0 ? 4 : 0));
    if (GenericGrid::getTextWidthThin(label) > room)
        label = "SCORE";
    RGBColor *labelColor = (label == "SCORE" ? RGBColor::WHITE : RGBColor::YELLOW);
    if (label != "SCORE")
        snprintf(message2, sizeof(message2), "Score %d - %d %s", score[SNOWMAN_LEFT], score[SNOWMAN_RIGHT], label.c_str());
    skyLine(label, 8, labelColor);
    gjhSleep(SCORE_SHOW_SECONDS);
    sky->setBackground(RGBColor::BLACK);

    scoreShown[SNOWMAN_LEFT] = score[SNOWMAN_LEFT];
    scoreShown[SNOWMAN_RIGHT] = score[SNOWMAN_RIGHT];
}

/*
 * Someone texted a name: the left snowman dedicates a throw to them and
 * hits the other character on the nose
 */
static bool skyTextLines(const std::string &text, std::string &line1, std::string &line2);

void Snowmen::dedicateThrow(const std::string &name)
{
    strcpy(message2, "Dedicated Throw");
    if (noseBalls[SNOWMAN_RIGHT] >= 2)
    {
        fadeNoseBalls();
    }
    // On Christmas Eve, add that Santa's coming if it still fits in two lines
    std::string text = "This one's for " + name + "!";
    std::string line1, line2;
    int until = timeinfo->getSecondsUntil();
    if (!timeinfo->isNewYears() && until > 0 && until <= 24*3600
            && skyTextLines(text + " Santa's almost here!", line1, line2))
    {
        text += " Santa's almost here!";
    }
    skyText(text, RGBColor::YELLOW);
    scoreName = name;  // Shown again on the scoreboard after the hit
    recentNames.push_back({name, time(NULL), 0});
    if (recentNames.size() > RECENT_NAMES)
        recentNames.pop_front();
    gjhSleep(DEDICATION_SECONDS);
    getSkyGrid()->setBackground(RGBColor::BLACK);  // The ball flies through the sky
    throwLeftStickNose(true);
}

/*
 * After the cannon ball explodes, everything lit on that side (the
 * explosion and anything poking out of it) turns to snow. It falls,
 * packs down into a pile on the ground and melts, leaving the snowman
 * and splash grids clear. Done in yard inches, one column at a time, so
 * it looks the same across both grids.
 */
void Snowmen::snowSettle(int pos)
{
    const int width = SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2;  // Inches across both grids
    const double floorY = SPLASH_GRID_HEIGHT * 2;           // Bottom of the lowest lights
    const int left = (pos == SNOWMAN_LEFT ? 0 : SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2 + SKY_GRID_WIDTH*2);
    double top[width], bottom[width], pile[width], weight[width];

    YardArea areas[5], side[2];
    getYardAreas(areas);
    int count = 0;
    for (auto &area : areas)
    {
        if (area.grid == snowmen[pos] || area.grid == splash[pos])
            side[count++] = area;
    }

    // Columns of snow: from the highest to the lowest lit light, and how much is lit
    // Some parts fall a little faster than others (smoothly across the
    // columns), so it slumps unevenly instead of sliding down as one piece
    double phase1 = (rand() % 628) / 100.0;
    double phase2 = (rand() % 628) / 100.0;
    lockSnowmen();
    for (int c = 0; c < width; c++)
    {
        top[c] = floorY;
        bottom[c] = 0;
        pile[c] = 0;
        weight[c] = 1 + 0.12 * sin(c * 0.15 + phase1) + 0.06 * sin(c * 0.4 + phase2);
    }
    for (int a = 0; a < count; a++)
    {
        YardArea &area = side[a];
        for (int gx = 0; gx < area.grid->getGridWidth(); gx++)
        {
            for (int gy = 0; gy < area.grid->getGridHeight(); gy++)
            {
                RGBLight *light = area.grid->getPixal(gx, gy);
                if (light->getRed() == 0 && light->getGreen() == 0 && light->getBlue() == 0)
                    continue;
                for (int i = 0; i < area.density; i++)
                {
                    int c = area.x0 + gx * area.density + i - left;
                    double y = area.y0 + gy * area.density;
                    if (c < 0 || c >= width)
                        continue;
                    top[c] = fmin(top[c], y);
                    bottom[c] = fmax(bottom[c], fmin(floorY, y + area.density));
                    pile[c] += area.density * SNOW_PILE_PACKING;
                }
            }
        }
    }
    releaseSnowmen();

    // Fall faster and faster, packing down once it reaches the ground
    double speed = 1;
    for (bool moving = true; moving; speed += 0.35)
    {
        moving = false;
        for (int c = 0; c < width; c++)
        {
            if (pile[c] <= 0)
                continue;
            double newTop = fmin(top[c] + speed * weight[c], floorY - pile[c]);
            double newBottom = fmin(bottom[c] + speed * weight[c], floorY);
            if (newTop != top[c] || newBottom != bottom[c])
                moving = true;
            top[c] = newTop;
            bottom[c] = newBottom;
        }
        drawSnowColumns(side, count, left, top, bottom);
        write_data(SNOWBALL_DURATION * 3);
    }
    write_data(0.3);

    // Melt the pile away
    for (int step = 1; step <= SNOW_MELT_FRAMES; step++)
    {
        for (int c = 0; c < width; c++)
            top[c] = floorY - pile[c] * (SNOW_MELT_FRAMES - step) / SNOW_MELT_FRAMES;
        drawSnowColumns(side, count, left, top, bottom);
        write_data(SNOWBALL_DURATION * 3);
    }

    lockSnowmen();
    for (int a = 0; a < count; a++)
        side[a].grid->setBackground(RGBColor::BLACK);
    releaseSnowmen();
}

/*
 * Redraws whole grids from columns of snow (yard inches from left).
 * Every light is set, so nothing else is left behind.
 */
void Snowmen::drawSnowColumns(YardArea *side, int count, int left, double *top, double *bottom)
{
    lockSnowmen();
    for (int a = 0; a < count; a++)
    {
        YardArea &area = side[a];
        for (int gx = 0; gx < area.grid->getGridWidth(); gx++)
        {
            int c = (int)floor(area.x0 + (gx + 0.5) * area.density) - left;
            for (int gy = 0; gy < area.grid->getGridHeight(); gy++)
            {
                double y = area.y0 + (gy + 0.5) * area.density;
                bool snow = (y >= top[c] && y < bottom[c]);
                area.grid->getPixal(gx, gy)->set(snow ? RGBColor::WHITE : RGBColor::BLACK);
            }
        }
    }
    releaseSnowmen();
}

void Snowmen::cannonShot(int snowmen_pos)
{
    GenericGrid *cannon_grid = getSplashGrid(snowmen_pos);
    int y;
    double size_1in = CANNON_BALL_SIZE_1IN;
    // Muzzle and impact in yard inches
    double muzzleX, muzzleY, impactX, impactY = 35;

    strcpy(message2, "Cannon Shot");

    // Mouth (see drawCannon) in yard inches
    muzzleY = 27 * 2;
    if (snowmen_pos == SNOWMAN_LEFT)
    {
        muzzleX = SNOWMEN_WIDTH + 15*2;
        impactX = YARD_RIGHT_X + 12;
    }
    else
    {
        muzzleX = YARD_RIGHT_X - SPLASH_GRID_WIDTH*2 + (SPLASH_GRID_WIDTH - 1 - 15)*2;
        impactX = SNOWMEN_WIDTH - 12;
    }

    /*
     * Drop the cannon in, with a little bounce when it lands
     */
    int drop[] = {-48, -42, -36, -30, -25, -20, -15, -11, -7, -4, -1, 0, -2, -1, 0};
    for (y = 0; y < (int)(sizeof(drop)/sizeof(drop[0])); y++)
    {
        lockSnowmen();
        cannon_grid->setBackground(RGBColor::BLACK);
        drawGroundSnow(snowmen_pos, RGBColor::WHITE);
        drawCannon(snowmen_pos, drop[y], 0);
        releaseSnowmen();
        write_data(SNOWBALL_DURATION * 3);
    }
    cannonUp[snowmen_pos] = true;
    write_data(0.4);

    /*
     * Count down so everyone can shout along. The sky is cleared before
     * the shot because the ball flies through it.
     */
    const char *countdown[] = {"3", "2", "1"};
    RGBColor *countdownColor[] = {RGBColor::RED, RGBColor::YELLOW, RGBColor::GREEN};
    for (int i = 0; i < 3; i++)
    {
        skyBigText(countdown[i], countdownColor[i]);
        gjhSleep(CANNON_COUNTDOWN_SECONDS);
    }
    skyBigText("FIRE!", RGBColor::ORANGE);
    gjhSleep(CANNON_COUNTDOWN_SECONDS * 0.6);
    getSkyGrid()->setBackground(RGBColor::BLACK);

    /*
     * Fire: flash and recoil, then one arc up through the sky
     */
    int recoil[] = {0, 1, 2, 2, 1, 1, 0};
    int flash[] = {2, 4, 3, 2, 1, 0, 0};
    for (int i = 0; i < 7; i++)
    {
        lockSnowmen();
        cannon_grid->setBackground(RGBColor::BLACK);
        drawGroundSnow(snowmen_pos, RGBColor::WHITE);
        drawCannon(snowmen_pos, 0, recoil[i], flash[i]);
        releaseSnowmen();
        write_data(0.04);
    }
    ballFlight(-1, muzzleX, muzzleY, impactX, impactY, -4, CANNON_BALL_RADIUS, RGBColor::WHITE, SNOWBALL_DURATION);

    /*
     * Explosion
     */
    for (int i = 0; i < 22; i++)
    {
        lockSnowmen();
        drawBallInYard(impactX, impactY + i, CANNON_BALL_RADIUS + i * 2.0, RGBColor::WHITE);
        releaseSnowmen();
        write_data(SNOWBALL_DURATION);
    }
    // Everything on the other side falls as snow, settles and melts away
    snowSettle(OTHER_SIDE(snowmen_pos));

    cannonUp[snowmen_pos] = false;
    // Reset -- Destroyed on is the reverse!
    resetSnowmen(snowmen_pos == SNOWMAN_LEFT ? SNOWMAN_RIGHT: SNOWMAN_LEFT);

    skyBigText("GONE!", RGBColor::GREEN);
    size_1in = 1;
    write_data(2.0);
    for (int i =0; i< 50; i++)
    {
        lockSnowmen();
        cannon_grid->drawCircle(SPLASH_GRID_WIDTH/2,SPLASH_GRID_HEIGHT/2,size_1in,RGBColor::BLACK);
        drawGroundSnow(snowmen_pos, RGBColor::WHITE);
        releaseSnowmen();
        RGBColor fade(0, 100 * (49 - i) / 49, 0);  // GONE! fades out
        skyBigText("GONE!", &fade);
        write_data(SNOWBALL_DURATION);
        size_1in += 1;
    }
    skyGrid->setBackground(RGBColor::BLACK);

    // A cannon shot is a knockout: the side that fired wins the round
    skyText(sideName(snowmen_pos) + " wins!", snowmen_pos == SNOWMAN_LEFT ? RGBColor::GREEN : RGBColor::RED);
    gjhSleep(2);
    skyGrid->setBackground(RGBColor::BLACK);
    score[SNOWMAN_LEFT] = score[SNOWMAN_RIGHT] = 0;
    scoreShown[SNOWMAN_LEFT] = scoreShown[SNOWMAN_RIGHT] = 0;

    // If SNowman right is being redrawn (throw from left)
    // Use mqtt to find next snowman type
    if (snowmen_pos == SNOWMAN_LEFT)
    {
        // need to choose next right snowmen
        updateSnowmanFromMQTT();
        publishMqtt(!forceSnowman); // Reset snowmen vote, unless we didn't use it
        snowmanStepCount = 0;
        signatureCount = 0;
        animationSpeed = who_right->speed;
        if (!who_right->isPlainSnowman())
        {
            skyLine("Next Up", 2, RGBColor::WHITE);
            gjhSleep(1);
            skyLine(who_right->name, 13, RGBColor::WHITE);
        }

        publishMqtt();
        snprintf(message_who, sizeof(message_who), "%s", who_right->name.c_str());
    }



    // reset
    lockSnowmen();
    drawSnowmen(snowmen_pos == SNOWMAN_LEFT ? SNOWMAN_RIGHT: SNOWMAN_LEFT, false);
    releaseSnowmen();
    placeHatBack(snowmen_pos == SNOWMAN_LEFT ? SNOWMAN_RIGHT: SNOWMAN_LEFT);

    if (!who_right->isPlainSnowman())
    {
        gjhSleep(2);
        getSkyGrid()->setBackground(RGBColor::BLACK);
    }

    if (snowmen_pos == SNOWMAN_LEFT)
    {
        if (!who_right->catchphrase.empty())
        {
            skyText(who_right->catchphrase, RGBColor::GREEN);
            gjhSleep(2.5);
            getSkyGrid()->setBackground(RGBColor::BLACK);
        }

        // The Grinch may have left with our hat
        if (!hatStatus[SNOWMAN_LEFT])
        {
            placeHatBack(SNOWMAN_LEFT);
        }
    }
}

void Snowmen::resetSnowmen(int pos) {
    groundSnowLevel[pos] = 0;
    noseBalls[pos] = 0;
    hatStatus[pos] = false;
    if (pos == SNOWMAN_RIGHT)
    {
        hatStolen = false;
    }
}

void Snowmen::updateSnowmanFromMQTT()
{
    if (forceSnowman)
    {
        // Midnight: votes wait until it's over
        who_right = availSnowman.at(0);
        return;
    }
    if (testCharacter != NULL || mqtt == NULL)
    {
        if (testCharacter != NULL)
            who_right = testCharacter;  // With no MQTT and no test character, keep whoever is up
        return;
    }

    int who = mqtt->getSnowmanVote();
    mqtt->clearSnowmanVote();
    if (who >= (int)availSnowman.size())
    {
        who = 0;
    }
    if (who == 0)
    {
        if (++nonSpecialSnowmanCount > 5)
        {
            // If the Snowman has been standard for a long time then
            // force change.
            who = rand()% ((int)availSnowman.size());
            nonSpecialSnowmanCount = 0;
        }
    } else {
        nonSpecialSnowmanCount = 0;
    }
    who_right = availSnowman.at(who);
}


void Snowmen::do_it_snowmen()
{
    lockSnowmen();
    drawSnowmen(SNOWMAN_LEFT, hatStatus[SNOWMAN_LEFT]);
    drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT]);
    releaseSnowmen();

    // Debug area
    while(0)
    {
        strcpy(message2, "DEBUG MODE");
        throwGround(SNOWMAN_RIGHT, true);
        throwGround(SNOWMAN_RIGHT, false);
        throwGround(SNOWMAN_RIGHT, true);
        write_data(1.0);
        throwRightStickNose(true);
        write_data(1.0);
        throwRightStickNose(false);
        throwHitHat(SNOWMAN_RIGHT);
        write_data(2.0);
        this->cannonShot(SNOWMAN_LEFT);
        write_data(2.0);
        fadeSnow();
        fadeNoseBalls();
    }

    // Getting close to midnight: nothing long that could run into the truce
    double untilMidnight = timeinfo->getSecondsUntilExact();
    bool windDown = (untilMidnight > 0 && untilMidnight <= SNOWMEN_WIND_DOWN_SECONDS);

    // Christmas Eve: where Santa is (shared with the sign, a few minutes apart)
    if (!windDown)
    {
        std::string santa = MessageGenerator::getSantaTracker();
        if (!santa.empty())
        {
            strcpy(message2, "Santa Tracker");
            skyText(santa, timeinfo->isNewYears() ? RGBColor::PURPLE : RGBColor::RED);
            write_data(4.0);
            getSkyGrid()->setBackground(RGBColor::BLACK);
        }
    }
    if (untilMidnight > 0 && untilMidnight <= SNOWMEN_FORCE_SNOWMAN_SECONDS && !who_right->isPlainSnowman())
    {
        snowmanForMidnight();
        return;
    }
    if (santaHatTime() != santaHats)
    {
        changeHats(!santaHats);
        return;
    }
    if (untilMidnight > 0 && untilMidnight <= SNOWMEN_LAST_MOVE_SECONDS)
    {
        midnightWait();
        return;
    }

    bool didSomething = true;
    bool characterMove = true;  /* False when just cleaning up the scene */
    int id = -1;

    /*
     * Make sure the signature move happens early, then sometimes after that,
     * but never back to back: the long ones get old fast
     */
    if (who_right->signature != SIG_NONE && movesSinceSignature >= SNOWMAN_SIGNATURE_COOLDOWN && !windDown)
    {
        int chance = (testCharacter != NULL ? 2 : SNOWMAN_SIGNATURE_CHANCE);
        if ((signatureCount == 0 && snowmanStepCount >= SNOWMAN_SIGNATURE_BY_MOVE)
                || rand() % chance == 0)
        {
            id = 15;
        }
    }

    // A texted name gets the next throw dedicated to it
    if (mqtt != NULL && mqtt->hasSnowmanName() && !windDown)
    {
        id = 16;
    }

    /*
     * Find the next option
     * Some options are not valid if not using snowman
     */

    while (id < 0 )
    {
        id = rand()%15;
        if (who_right->pic != NULL)
        {
            if (id < 4 || id == 6 || id ==7 ||id == 8 || id ==13 )
            {
                id = -1;
            }
        }
        // The cannons are long
        if (windDown && (id == 10 || id == 11))
        {
            id = -1;
        }
    }

    // Buddy eats everything thrown at him
    if (who_right->signature == SIG_EAT_EVERYTHING && (id == 4 || id == 5 || id == 12))
    {
        id = 14;
    }

    int stepLimit = (mqtt != NULL && mqtt->hasSnowmanVote()) ? SNOWMAN_STEPS_VOTE_WAITING : SNOWMAN_STEPS;
    if (snowmanStepCount >= stepLimit && !windDown)
    {
        cannonShot(SNOWMAN_LEFT);
        // Need to return, other wise something invalid can occur
        return;
    }
    snprintf(message_who, sizeof(message_who), "%s (%d/%d)", who_right->name.c_str(), snowmanStepCount, stepLimit);

    //id = 14;

    int chance = 0;
    switch(id)
    {
    case 0:
        if (noseBalls[SNOWMAN_LEFT]>=2 || noseBalls[SNOWMAN_RIGHT] >=2)
        {
            fadeNoseBalls();
            characterMove = false;
        }
        else
        {
            throwLeftStickNose(false);
        }
        break;
    case 1:
        if (noseBalls[SNOWMAN_LEFT]>=2 || noseBalls[SNOWMAN_RIGHT] >=2)
        {
            fadeNoseBalls();
            characterMove = false;
        }
        else
        {
            throwLeftStickNose(true);
        }
        break;
    case 2:
        if (noseBalls[SNOWMAN_LEFT]>=2 || noseBalls[SNOWMAN_RIGHT] >=2)
        {
            fadeNoseBalls();
            characterMove = false;
        }
        else
        {
            throwRightStickNose(false);
        }
        break;
    case 3:
        if (noseBalls[SNOWMAN_LEFT]>=2 || noseBalls[SNOWMAN_RIGHT] >=2)
        {
            fadeNoseBalls();
            characterMove = false;
        }
        else
        {
            throwRightStickNose(true);
        }
        break;
    case 4:
        if (groundSnowLevel[SNOWMAN_RIGHT] >= 3)
        {
            fadeSnow();
            characterMove = false;
        }
        else
        {
            throwGround(SNOWMAN_LEFT, true);
        }
        break;
    case 5:
        if (groundSnowLevel[SNOWMAN_RIGHT] >= 3)
        {
            fadeSnow();
            characterMove = false;
        }
        else
        {
            throwGround(SNOWMAN_LEFT, false);
        }
        break;
    case 6:
        if (groundSnowLevel[SNOWMAN_LEFT] >= 3)
        {
            fadeSnow();
            characterMove = false;
        }
        else
        {

            throwGround(SNOWMAN_RIGHT, true);
        }
        break;
    case 7:
        if (groundSnowLevel[SNOWMAN_LEFT] >= 3)
        {
            fadeSnow();
            characterMove = false;
        }
        else
        {
            throwGround(SNOWMAN_RIGHT, false);
        }
        break;
    case 8:
        if (hatStatus[SNOWMAN_LEFT] == true)
        {
            throwHitHat(SNOWMAN_RIGHT);
        }
        else
        {
            placeHatBack(SNOWMAN_LEFT);
        }
        break;
    case 9:
        if (hatStatus[SNOWMAN_RIGHT] == true)
        {
            throwHitHat(SNOWMAN_LEFT);
        }
        else
        {
            placeHatBack(SNOWMAN_RIGHT);
        }
        break;
    case 10:
        // Replaces the right snowman, so give it a chance to do something first
        chance = rand()%4;
        if (chance == 0 && snowmanStepCount >= SNOWMAN_MIN_MOVES)
            cannonShot(SNOWMAN_LEFT);
        else
            didSomething = false;
        break;
    case 11:
        chance = rand()%4;
        if (chance == 0)
            cannonShot(SNOWMAN_RIGHT);
        else
            didSomething = false;
        break;
    case 12:
        chance = rand()%3;
        if (chance == 0)
            duckSnowman(SNOWMAN_LEFT);
        else
            didSomething = false;
        break;
    case 13:
        chance = rand()%3;
        if (chance == 0)
            duckSnowman(SNOWMAN_RIGHT);
        else
            didSomething = false;
        break;

    case 14:
        chance = rand()%2;
        if (who_right->pic != NULL)
        {
            chance = 0;
        }
        eatSnowball(chance == 0 ? SNOWMAN_LEFT : SNOWMAN_RIGHT);
        break;

    case 15:
        signatureMove();
        break;

    case 16:
        dedicateThrow(mqtt->getNextSnowmanName());
        break;

    default:
        break;
    }

    // Only count things the snowmen actually did. cannonShot(SNOWMAN_LEFT)
    // already reset the count for the new snowman.
    if (didSomething && characterMove && id != 10)
    {
        ++snowmanStepCount;
    }
    if (didSomething && characterMove)
    {
        movesSinceSignature = (id == 15 ? 0 : movesSinceSignature + 1);
    }

    if (score[SNOWMAN_LEFT] != scoreShown[SNOWMAN_LEFT] || score[SNOWMAN_RIGHT] != scoreShown[SNOWMAN_RIGHT])
    {
        showScore();
    }
    scoreName.clear();  // Only for the score right after a dedicated throw

    // wait between
    if (didSomething)
    {
        id = rand()%11;
        switch(id)
        {
        case 0:
        case 1:
        case 2:
            write_data(0.2);
            break;
        case 3:
        case 4:
        case 5:
            write_data(0.8);
            break;
        case 6:
            // Do nothing
            break;
        case 7:
        case 8:
            write_data(1.0);
            break;
        case 9:
            write_data(1.5);
            break;
        case 10:
            write_data(2.5);
            break;
        default:
            break;
        }
    }


    //throwHitHat(SNOWMAN_LEFT);
    //placeHatBack(SNOWMAN_RIGHT);
    //write_data(1.0);
    //throwHitHat(SNOWMAN_RIGHT);
    //placeHatBack(SNOWMAN_LEFT);

    //hitHat(SNOWMAN_LEFT);
    //throwLeftStickNose(true);
    //hitHat(SNOWMAN_RIGHT);

    //throwLeftStickNose(false);
    //throwRightStickNose(true);
    //throwRightStickNose(false);

}

/*
 * The current character's special move
 */
void Snowmen::signatureMove()
{
    snprintf(message2, sizeof(message2), "Signature: %s", who_right->name.c_str());
    ++signatureCount;

    switch (who_right->signature)
    {
    case SIG_STEAL_HAT:
        stealHat();
        break;
    case SIG_FALL:
        characterFall();
        break;
    case SIG_FLY:
        characterFly();
        break;
    case SIG_DASH:
        characterDash();
        break;
    case SIG_EJECT:
        characterEject();
        break;
    case SIG_BANANA:
        bananaThrow();
        break;
    case SIG_EAT_EVERYTHING:
        eatSnowball(SNOWMAN_LEFT);
        skyText(who_right->signatureText, RGBColor::GREEN);
        write_data(2.0);
        getSkyGrid()->setBackground(RGBColor::BLACK);
        break;
    case SIG_TWINKLE_LIGHTS:
        twinkleLights();
        break;
    case SIG_RUN_AWAY:
        characterRunAway();
        break;
    default:
        break;
    }
}

/*
 * Splits sky text into one or two lines that fit the sky in the thin font.
 * Prefers a break near the middle, especially one after punctuation.
 * Returns false if it can't fit.
 */
static bool skyTextLines(const std::string &text, std::string &line1, std::string &line2)
{
    line1 = text;
    line2 = "";
    if (GenericGrid::getTextWidthThin(text) <= SKY_GRID_WIDTH)
        return true;

    int middle = text.size() / 2;
    int best = -1;
    int bestScore = 0;
    for (int i = 1; i < (int)text.size(); i++)
    {
        if (text[i] != ' '
                || GenericGrid::getTextWidthThin(text.substr(0, i)) > SKY_GRID_WIDTH
                || GenericGrid::getTextWidthThin(text.substr(i + 1)) > SKY_GRID_WIDTH)
            continue;
        int score = abs(i - middle);
        if (strchr(".,!?", text[i-1]) != NULL)
            score -= text.size() / 4;
        if (best < 0 || score < bestScore)
        {
            best = i;
            bestScore = score;
        }
    }
    if (best < 0)
        return false;
    line1 = text.substr(0, best);
    line2 = text.substr(best + 1);
    return true;
}

/*
 * One centered line of thin text on the sky with its top at y
 */
void Snowmen::skyLine(const std::string &text, int y, RGBColor *color)
{
    int x = (SKY_GRID_WIDTH - GenericGrid::getTextWidthThin(text)) / 2;
    getSkyGrid()->writeTextThin(color, (x < 0 ? 0 : x), y, text);
}

/*
 * Centered text on the sky. Long text is split into two lines. Text too long
 * for two lines is shown in pages, broken after punctuation when possible,
 * SKY_TEXT_PAGE_SECONDS apart. The last page is left up.
 */
void Snowmen::skyText(const std::string &text, RGBColor *color)
{
    std::string page = text;
    std::string rest = "";
    std::string line1, line2;

    if (!skyTextLines(text, line1, line2))
    {
        // Longest first page that fits, ending in punctuation if possible
        int best = -1;
        bool bestPunct = false;
        for (int i = 1; i < (int)text.size(); i++)
        {
            if (text[i] != ' ' || !skyTextLines(text.substr(0, i), line1, line2))
                continue;
            bool punct = strchr(".,!?", text[i-1]) != NULL;
            if (punct || !bestPunct)
            {
                best = i;
                bestPunct = punct;
            }
        }
        if (best > 0)
        {
            page = text.substr(0, best);
            rest = text.substr(best + 1);
        }
        skyTextLines(page, line1, line2);  // Draws clipped if it still doesn't fit
    }

    getSkyGrid()->setBackground(RGBColor::BLACK);
    if (line2.empty())
    {
        skyLine(line1, 8, color);
    }
    else
    {
        skyLine(line1, 2, color);
        skyLine(line2, 13, color);
    }

    if (!rest.empty())
    {
        gjhSleep(SKY_TEXT_PAGE_SECONDS);
        skyText(rest, color);
    }
}

/*
 * Short text centered on the sky in the big sign font (about 9 characters fit)
 */
void Snowmen::skyBigText(const std::string &text, RGBColor *color)
{
    GenericGrid *sky = getSkyGrid();
    sky->setBackground(RGBColor::BLACK);
    // Measure by drawing it in black, which leaves the cleared sky unchanged
    int width = sky->writeText(RGBColor::BLACK, 0, SKY_BIG_TEXT_Y, text, false) - 2;
    int x = (SKY_GRID_WIDTH - width) / 2;
    sky->writeText(color, (x < 0 ? 0 : x), SKY_BIG_TEXT_Y, text, false);
}

/*
 * Move the right character from one pixel offset to another.
 * trail draws speed lines behind it.
 */
void Snowmen::slideCharacter(int fromX, int fromY, int toX, int toY, int frames, double delay, RGBColor *trail)
{
    GenericGrid *right = getSnowmen(SNOWMAN_RIGHT);
    for (int i = 0; i <= frames; i++)
    {
        int x = fromX + (toX - fromX) * i / frames;
        int y = fromY + (toY - fromY) * i / frames;
        lockSnowmen();
        right->setBackground(RGBColor::BLACK);
        if (trail != NULL)
        {
            // Characters face left, so behind is to the right when moving left
            int start = (toX < fromX ? x + 40 : x - 30);
            for (int line = 0; line < 4; line++)
            {
                int lineY = 35 + line * 14 + y;
                right->plotLineWidth(start, lineY, start + 25, lineY, 2.0, trail);
            }
        }
        drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT], 0, x, y);
        releaseSnowmen();
        write_data(delay);
    }
}

/*
 * Moves a picture (or a streak if pic is NULL) across one grid.
 * pos is which side the grid is on, so it can be redrawn behind it.
 */
void Snowmen::flyAcross(GenericGrid *grid, int pos, RGBPicture *pic, RGBColor *streak, int fromX, int toX, int y, int step)
{
    for (int x = fromX; (step > 0 ? x <= toX : x >= toX); x += step)
    {
        lockSnowmen();
        grid->setBackground(RGBColor::BLACK);
        if (grid == snowmen[pos])
        {
            drawSnowmen(pos, hatStatus[pos]);
        }
        else if (grid == splash[pos])
        {
            drawGroundSnow(pos, RGBColor::WHITE);
        }

        if (pic != NULL)
        {
            grid->showPictureNow(*pic, x, y, true);
        }
        else
        {
            // Blur with a ball at the front
            grid->plotLineWidth(x, y, x + 20, y, 4.0, streak);
            grid->drawCircle(step < 0 ? x : x + 20, y, 3, streak);
        }
        releaseSnowmen();
        write_data(0.02);
    }

    // Leave it clean
    lockSnowmen();
    grid->setBackground(RGBColor::BLACK);
    if (grid == snowmen[pos])
    {
        drawSnowmen(pos, hatStatus[pos]);
    }
    else if (grid == splash[pos])
    {
        drawGroundSnow(pos, RGBColor::WHITE);
    }
    releaseSnowmen();
}

/*
 * Where each grid sits in the yard, in inches
 */
void Snowmen::getYardAreas(YardArea areas[5])
{
    areas[0] = {snowmen[SNOWMAN_LEFT], 0, 0, 1, SNOWMAN_LEFT, true};
    areas[1] = {splash[SNOWMAN_LEFT], SNOWMEN_WIDTH, 0, 2, SNOWMAN_LEFT, false};
    areas[2] = {skyGrid, SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2, -SNOWMAN_SKY_RAISE, 2, SNOWMAN_LEFT, false};
    areas[3] = {splash[SNOWMAN_RIGHT], SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2 + SKY_GRID_WIDTH*2, 0, 2, SNOWMAN_RIGHT, false};
    areas[4] = {snowmen[SNOWMAN_RIGHT], YARD_RIGHT_X, 0, 1, SNOWMAN_RIGHT, true};
}

/*
 * Lights every light of one grid whose centre is inside a ball at (x,y)
 * in yard inches. Every grid samples the same physical ball, so the parts
 * on each side of a grid edge always line up. behind only lights dark
 * lights, so the ball passes behind what is drawn. The extra quarter light
 * keeps the edge round instead of leaving single lights sticking out.
 */
static void yardDisc(const YardArea &area, double x, double y, double radius, RGBColor *color, bool behind = false)
{
    double d = area.density;
    double reach = radius + d / 4;
    int gx0 = (int)floor((x - reach - area.x0) / d);
    int gx1 = (int)ceil((x + reach - area.x0) / d);
    int gy0 = (int)floor((y - reach - area.y0) / d);
    int gy1 = (int)ceil((y + reach - area.y0) / d);
    for (int gx = (gx0 < 0 ? 0 : gx0); gx <= gx1 && gx < area.grid->getGridWidth(); gx++)
    {
        for (int gy = (gy0 < 0 ? 0 : gy0); gy <= gy1 && gy < area.grid->getGridHeight(); gy++)
        {
            double px = area.x0 + (gx + 0.5) * d;
            double py = area.y0 + (gy + 0.5) * d;
            if (hypot(px - x, py - y) > reach)
                continue;
            RGBLight *light = area.grid->getPixal(gx, gy);
            // behind: only shows where nothing else is lit
            if (!behind || (light->getRed() == 0 && light->getGreen() == 0 && light->getBlue() == 0))
                light->set(color);
        }
    }
}

static bool ballTouches(const YardArea &area, double x, double y, double radius)
{
    return x + radius > area.x0 && x - radius < area.x0 + area.grid->getGridWidth() * area.density
           && y + radius > area.y0 && y - radius < area.y0 + area.grid->getGridHeight() * area.density;
}

/*
 * Moves a ball's centre onto the centre of a light, so it has the same
 * shape every frame. Uses the 2" lights when it touches a 2" grid, so the
 * part on a 1" snowman grid lines up with them.
 */
static void snapBall(YardArea areas[5], double &x, double &y, double radius)
{
    int density = 1;
    for (int i = 0; i < 5; i++)
    {
        if (ballTouches(areas[i], x, y, radius) && areas[i].density > density)
            density = areas[i].density;
    }
    // Light centres sit at (x0 + 0.5) + k*density; the 2" grids all share one lattice
    const YardArea &ref = (density == 1 ? areas[0] : areas[1]);
    double cx = ref.x0 + density / 2.0;
    double cy = ref.y0 + density / 2.0;
    x = cx + round((x - cx) / density) * density;
    y = cy + round((y - cy) / density) * density;
}

/*
 * A ball at a yard position, drawn on every grid it overlaps at the
 * right size for that grid's spacing
 */
void Snowmen::drawBallInYard(double x, double y, double radius, RGBColor *color)
{
    YardArea areas[5];
    getYardAreas(areas);
    snapBall(areas, x, y, radius);
    for (auto &area : areas)
    {
        if (!ballTouches(area, x, y, radius + area.density))
            continue;
        // Leaving the cannon, the ball comes up out of the bore behind the lip
        bool behindCannon = (area.grid == splash[area.pos] && cannonUp[area.pos]);
        if (behindCannon)
            drawCannon(area.pos, 0, 0);
        yardDisc(area, x, y, radius, color, behindCannon);
    }
}

/*
 * Puts back whatever a ball at this position was covering
 */
void Snowmen::eraseBallInYard(double x, double y, double radius)
{
    YardArea areas[5];
    getYardAreas(areas);
    snapBall(areas, x, y, radius);
    for (auto &area : areas)
    {
        if (!ballTouches(area, x, y, radius + area.density))
            continue;
        if (area.isSnowman)
        {
            area.grid->setBackground(RGBColor::BLACK);
            drawSnowmen(area.pos, hatStatus[area.pos]);
        }
        else
        {
            yardDisc(area, x, y, radius + area.density, RGBColor::BLACK);
            if (area.grid == splash[area.pos])
            {
                if (cannonUp[area.pos])
                    drawCannon(area.pos, 0, 0);
                drawGroundSnow(area.pos, RGBColor::WHITE);
            }
        }
    }
}

/*
 * The throwing arm swinging down after the ball leaves the hand
 */
void Snowmen::armFollowThrough(int pos, int frame)
{
    const int hand_x[] = {41, 42, 43, 44, 43, 42};
    const int hand_y[] = {20, 26, 32, 38, 44, 50};
    GenericGrid *grid = snowmen[pos];
    if (pos == SNOWMAN_RIGHT && frame >= 6)
        throwing = false;
    grid->setBackground(RGBColor::BLACK);
    drawSnowmen(pos, hatStatus[pos]);
    if (frame < 6)
    {
        if (pos == SNOWMAN_LEFT)
            grid->plotLineWidth(16, 42, hand_x[frame], hand_y[frame], 2.0, RGBColor::WHITE);
        else
            grid->plotLineWidth(28, 42, SNOWMEN_WIDTH - hand_x[frame], hand_y[frame], 2.0, who_right->armColor);
    }
}

/*
 * Positions a ball goes through, one per frame, on a smooth path through
 * the waypoints (yard inches)
 */
static std::vector<std::pair<double, double>> flightFrames(const std::vector<std::pair<double, double>> &way)
{
    // Catmull-Rom spline through the waypoints, sampled finely
    std::vector<std::pair<double, double>> path;
    int n = way.size();
    for (int i = 0; i < n - 1; i++)
    {
        auto p0 = way[i > 0 ? i - 1 : 0], p1 = way[i], p2 = way[i + 1], p3 = way[i + 2 < n ? i + 2 : n - 1];
        for (int k = 0; k < 60; k++)
        {
            double t = k / 60.0, t2 = t * t, t3 = t2 * t;
            double x = 0.5 * (2*p1.first + (-p0.first + p2.first)*t + (2*p0.first - 5*p1.first + 4*p2.first - p3.first)*t2
                              + (-p0.first + 3*p1.first - 3*p2.first + p3.first)*t3);
            double y = 0.5 * (2*p1.second + (-p0.second + p2.second)*t + (2*p0.second - 5*p1.second + 4*p2.second - p3.second)*t2
                              + (-p0.second + 3*p1.second - 3*p2.second + p3.second)*t3);
            path.push_back({x, y});
        }
    }
    path.push_back(way[n - 1]);

    // Walk it at a constant speed. Distance is measured along whichever
    // direction it is mostly moving, so on the 2" grids it moves exactly
    // one light every frame (straight-line distance left some frames
    // rounding to no movement, then a jump).
    std::vector<std::pair<double, double>> frames;
    frames.push_back(path[0]);
    double carried = 0;
    for (size_t i = 1; i < path.size(); i++)
    {
        double seg = fmax(fabs(path[i].first - path[i-1].first), fabs(path[i].second - path[i-1].second));
        carried += seg;
        while (carried >= FLIGHT_STEP)
        {
            carried -= FLIGHT_STEP;
            double back = (seg > 0 ? carried / seg : 0);
            frames.push_back({path[i].first - (path[i].first - path[i-1].first) * back,
                              path[i].second - (path[i].second - path[i-1].second) * back});
        }
    }
    frames.push_back(path.back());

    return frames;
}

/*
 * One flight from (x0,y0) to (x1,y1) in yard inches, peaking at apexY
 * over the middle of the sky. Lights only exist inside the grids, and
 * the sky is the only grid between the splash grids, so the ball has to
 * cross each splash/sky edge where both have lights (between r and
 * 32-r inches down) or part of it disappears. The path is a smooth
 * spline through those crossings and it moves the same distance every
 * frame whichever grid it is on. thrower (or -1) gets its follow
 * through; the other side can duck or open its mouth.
 */
void Snowmen::ballFlight(int thrower, double x0, double y0, double x1, double y1, double apexY,
                         double radius, RGBColor *color, double delay, FlightReaction react)
{
    int target = (thrower < 0 ? (x1 > x0 ? SNOWMAN_RIGHT : SNOWMAN_LEFT) : OTHER_SIDE(thrower));
    const double skyLeft = SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2;
    const double skyRight = skyLeft + SKY_GRID_WIDTH*2;
    const double skyBottom = SKY_GRID_HEIGHT*2 - SNOWMAN_SKY_RAISE;
    // Visible band at the edges, with room for the ball's rounded edge and
    // its centre snapping to the 2" lights
    double lowest = skyBottom - radius - 3;
    double highest = radius + 3;
    double topOfSky = -SNOWMAN_SKY_RAISE + radius;
    if (apexY < topOfSky)
        apexY = topOfSky;

    // Waypoints: start, both sky edges, middle of the sky, end
    std::vector<std::pair<double, double>> way;
    way.push_back({x0, y0});
    double edgeIn = (x1 > x0 ? skyLeft : skyRight);
    double edgeOut = (x1 > x0 ? skyRight : skyLeft);
    bool crossesSky = (fmin(x0, x1) < skyLeft && fmax(x0, x1) > skyRight);
    if (crossesSky)
    {
        double yIn = fmax(highest, fmin(lowest, (y0 + apexY) / 2));
        double yOut = fmax(highest, fmin(lowest, (y1 + apexY) / 2));
        way.push_back({edgeIn, yIn});
        way.push_back({(skyLeft + skyRight) / 2, apexY});
        way.push_back({edgeOut, yOut});
    }
    way.push_back({x1, y1});

    std::vector<std::pair<double, double>> frames = flightFrames(way);

    int count = frames.size();
    double prevX = 0, prevY = 0;
    for (int i = 0; i < count; i++)
    {
        double t = (double)i / (count - 1);
        double x = frames[i].first;
        double y = frames[i].second;

        lockSnowmen();
        if (i > 0)
        {
            eraseBallInYard(prevX, prevY, radius);
        }
        if (thrower >= 0 && i <= 6)
        {
            armFollowThrough(thrower, i);
        }
        if (react == REACT_DUCK)
        {
            int duck = (t < 0.5 ? 0 : (int)fmin(9, (t - 0.5) * 30));
            snowmen[target]->setBackground(RGBColor::BLACK);
            drawSnowmen(target, hatStatus[target], duck);
        }
        else if (react == REACT_EAT && t > 0.75)
        {
            snowmen[target]->setBackground(RGBColor::BLACK);
            drawSnowmen(target, hatStatus[target]);
            drawMouth(target, fmin(2.7, (t - 0.75) * 12));
        }
        // Eaten balls disappear into the mouth
        if (!(react == REACT_EAT && i == count - 1))
        {
            drawBallInYard(x, y, radius, color);
        }
        releaseSnowmen();
        write_data(delay);
        prevX = x;
        prevY = y;
    }

    lockSnowmen();
    eraseBallInYard(prevX, prevY, radius);
    if (thrower >= 0 && count <= 6)
    {
        armFollowThrough(thrower, 6);   // Short flight: put the arm down
    }
    if (react == REACT_DUCK)
    {
        snowmen[target]->setBackground(RGBColor::BLACK);
        drawSnowmen(target, hatStatus[target], 9);
    }
    else if (react == REACT_EAT)
    {
        drawMouth(target, 2.7);
    }
    releaseSnowmen();
}

/*
 * Draws a 1" picture at a position in inches across the whole yard
 * (see SNOWMAN_SKY_RAISE). On the 2" splash and sky grids each pixel
 * covers four picture pixels, so it shows at the right physical size.
 */
void Snowmen::drawPictureInYard(RGBPicture *pic, int x, int y)
{
    YardArea areas[5];
    getYardAreas(areas);
    int picWidth, picHeight;
    pic->getSize(picWidth, picHeight);

    for (auto &area : areas)
    {
        if (area.density == 1)
        {
            area.grid->showPictureNow(*pic, x - area.x0, y - area.y0, true);
            continue;
        }

        int gw = area.grid->getGridWidth();
        int gh = area.grid->getGridHeight();
        for (int gx = 0; gx < gw; gx++)
        {
            int px = area.x0 + gx * 2 - x;   // Picture pixel under this light
            if (px < -1 || px >= picWidth)
                continue;
            for (int gy = 0; gy < gh; gy++)
            {
                int py = area.y0 + gy * 2 - y;
                if (py < -1 || py >= picHeight)
                    continue;

                // Average the lit picture pixels this light covers
                int r = 0, g = 0, b = 0, lit = 0;
                for (int dx = 0; dx < 2; dx++)
                {
                    for (int dy = 0; dy < 2; dy++)
                    {
                        int sx = px + dx, sy = py + dy;
                        if (sx < 0 || sy < 0 || sx >= picWidth || sy >= picHeight)
                            continue;
                        int pr, pg, pb;
                        pic->getRGB(sx, sy, pr, pg, pb);
                        if (pr || pg || pb)
                        {
                            r += pr; g += pg; b += pb; ++lit;
                        }
                    }
                }
                if (lit >= 2)
                {
                    area.grid->getPixal(gx, gy)->set(r/lit, g/lit, b/lit);
                }
            }
        }
    }
}

/*
 * Clears every grid back to the snowmen and ground snow
 */
void Snowmen::redrawYard(bool withRightHat)
{
    for (int pos = SNOWMAN_LEFT; pos <= SNOWMAN_RIGHT; pos++)
    {
        snowmen[pos]->setBackground(RGBColor::BLACK);
        splash[pos]->setBackground(RGBColor::BLACK);
        drawSnowmen(pos, pos == SNOWMAN_RIGHT ? withRightHat : hatStatus[pos]);
    }
    skyGrid->setBackground(RGBColor::BLACK);
}

/*
 * The Grinch lifts the left snowman's hat, it sails across the
 * yard and he wears it until he is replaced.
 */
void Snowmen::stealHat()
{
    strcpy(message2, "Steal Hat");

    if (!hatStatus[SNOWMAN_LEFT])
    {
        // Nothing left to steal
        skyText(who_right->catchphrase, RGBColor::GREEN);
        write_data(2.0);
        getSkyGrid()->setBackground(RGBColor::BLACK);
        return;
    }

    RGBPicture *hat = hatPicture(0, true);
    const int startX = 7;  // Where hats sit on a snowman grid
    const int endX = SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*4 + SKY_GRID_WIDTH*2 + 7;
    const int hatY = -2;

    // Out with the old hat
    if (hatStatus[SNOWMAN_RIGHT])
    {
        hitHat(SNOWMAN_RIGHT);
    }
    hatStatus[SNOWMAN_LEFT] = false;

    /*
     * The hat's lit part is 20x15 at (7,10) in the picture. Only the sky
     * has lights above the top of the other grids, so it moves level
     * while crossing between grids and only arcs up once it is entirely
     * over the sky. That way it never gets cut off.
     */
    const int level = -9;   // Lit part at the top row of the splash grids
    const int skyStart = SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2 - 7;
    const int skyEnd = skyStart + SKY_GRID_WIDTH*2 - 20;
    const int peak = 14;    // How far it rises over the sky

    // Lift it off
    for (int y = hatY; y >= level; y--)
    {
        lockSnowmen();
        redrawYard(false);
        drawPictureInYard(hat, startX, y);
        releaseSnowmen();
        write_data(0.04);
    }

    // Across the yard
    for (int x = startX; x <= endX; x += 3)
    {
        int y = level;
        if (x > skyStart && x < skyEnd)
        {
            y -= (int)(peak * sin(M_PI * (x - skyStart) / (skyEnd - skyStart)));
        }
        lockSnowmen();
        redrawYard(false);
        drawPictureInYard(hat, x, y);
        releaseSnowmen();
        write_data(0.025);
    }

    // Put it on
    hatStolen = true;
    for (int y = level; y <= hatY; y++)
    {
        lockSnowmen();
        redrawYard(false);
        drawPictureInYard(hat, endX, y);
        releaseSnowmen();
        write_data(0.04);
    }

    hatStatus[SNOWMAN_RIGHT] = true;
    lockSnowmen();
    redrawYard(true);
    releaseSnowmen();

    skyText(who_right->signatureText, RGBColor::GREEN);
    write_data(2.0);
    getSkyGrid()->setBackground(RGBColor::BLACK);
}

/*
 * Slow motion fall off the bottom, then climb back up
 */
void Snowmen::characterFall()
{
    strcpy(message2, "Fall");
    skyText(who_right->signatureText, RGBColor::RED);
    slideCharacter(0, 0, 0, SNOWMEN_HEIGHT, 40, 0.06);
    write_data(1.0);
    getSkyGrid()->setBackground(RGBColor::BLACK);
    slideCharacter(0, SNOWMEN_HEIGHT, 0, 0, 15, 0.03);
}

/*
 * Fly up out of sight and float back down
 */
void Snowmen::characterFly()
{
    strcpy(message2, "Fly");
    flying = true;
    skyText(who_right->signatureText, RGBColor::YELLOW);
    slideCharacter(0, 0, 0, -SNOWMEN_HEIGHT, 25, 0.03);
    write_data(1.0);
    slideCharacter(0, -SNOWMEN_HEIGHT, 0, 0, 30, 0.05);
    // Little bounce on landing
    slideCharacter(0, 0, 0, -4, 2, 0.08);
    slideCharacter(0, -4, 0, 0, 2, 0.08);
    flying = false;
    lockSnowmen();
    getSnowmen(SNOWMAN_RIGHT)->setBackground(RGBColor::BLACK);
    drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT]);
    releaseSnowmen();
    getSkyGrid()->setBackground(RGBColor::BLACK);
}

/*
 * Zoom off, run a lap around the yard as a blue blur, and come back
 */
void Snowmen::characterDash()
{
    strcpy(message2, "Dash");

    // Off to the left
    slideCharacter(0, 0, -SNOWMEN_WIDTH - 20, 0, 6, 0.03, RGBColor::BLUE);

    // Past the left snowman low, back across the top of the sky
    flyAcross(getSplashGrid(SNOWMAN_RIGHT), SNOWMAN_RIGHT, NULL, RGBColor::BLUE, SPLASH_GRID_WIDTH, -16, 30, -4);
    flyAcross(getSkyGrid(), SNOWMAN_LEFT, NULL, RGBColor::BLUE, SKY_GRID_WIDTH, -16, 18, -4);
    flyAcross(getSplashGrid(SNOWMAN_LEFT), SNOWMAN_LEFT, NULL, RGBColor::BLUE, SPLASH_GRID_WIDTH, -16, 30, -4);
    flyAcross(getSnowmen(SNOWMAN_LEFT), SNOWMAN_LEFT, NULL, RGBColor::BLUE, SNOWMEN_WIDTH, -16, 85, -4);
    flyAcross(getSnowmen(SNOWMAN_LEFT), SNOWMAN_LEFT, NULL, RGBColor::BLUE, -16, SNOWMEN_WIDTH, 5, 4);
    flyAcross(getSplashGrid(SNOWMAN_LEFT), SNOWMAN_LEFT, NULL, RGBColor::BLUE, -16, SPLASH_GRID_WIDTH, 4, 4);
    flyAcross(getSkyGrid(), SNOWMAN_LEFT, NULL, RGBColor::BLUE, -16, SKY_GRID_WIDTH, 4, 4);
    flyAcross(getSplashGrid(SNOWMAN_RIGHT), SNOWMAN_RIGHT, NULL, RGBColor::BLUE, -16, SPLASH_GRID_WIDTH, 4, 4);

    // Back in from the right
    slideCharacter(SNOWMEN_WIDTH + 20, 0, 0, 0, 6, 0.03, RGBColor::BLUE);
    lockSnowmen();
    getSnowmen(SNOWMAN_RIGHT)->setBackground(RGBColor::BLACK);
    drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT]);
    releaseSnowmen();

    skyText(who_right->signatureText, RGBColor::BLUE);
    write_data(1.5);
    getSkyGrid()->setBackground(RGBColor::BLACK);
}

/*
 * Among Us ejection: drift off into space among the stars
 */
void Snowmen::characterEject()
{
    strcpy(message2, "Eject");
    GenericGrid *right = getSnowmen(SNOWMAN_RIGHT);
    int starX[30];
    int starY[30];
    for (int i = 0; i < 30; i++)
    {
        starX[i] = rand() % SNOWMEN_WIDTH;
        starY[i] = rand() % SNOWMEN_HEIGHT;
    }
    RGBColor *star = new RGBColor(40, 40, 40);

    skyText(who_right->signatureText, RGBColor::WHITE);
    for (int i = 0; i <= 70; i++)
    {
        lockSnowmen();
        right->setBackground(RGBColor::BLACK);
        for (int j = 0; j < 30; j++)
        {
            right->getPixal(starX[j], starY[j])->set(star);
        }
        drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT], 0, i, -i/3);
        releaseSnowmen();
        write_data(0.05);
    }
    write_data(1.5);

    getSkyGrid()->setBackground(RGBColor::BLACK);
    slideCharacter(SNOWMEN_WIDTH + 10, 0, 0, 0, 20, 0.04);
    delete star;
}

/*
 * Throw a yellow snowball that splats on the left snowman's face
 */
void Snowmen::bananaThrow()
{
    strcpy(message2, "Banana Throw");
    GenericGrid *left = getSnowmen(SNOWMAN_LEFT);

    int noseX = SNOWMEN_WIDTH/2 + 12;
    int noseY = SNOWMAN_NOSE_HEIGHT - 1;
    if (who_right->pic == NULL)
    {
        // Drawn characters wind up and throw it
        throwBallColor = RGBColor::YELLOW;
        throwRight(true);
        ballFlight(SNOWMAN_RIGHT, YARD_RIGHT_X + 7, RELEASE_Y, noseX, noseY, -6, SNOWBALL_RADIUS, RGBColor::YELLOW, FLIGHT_DELAY);
        throwBallColor = RGBColor::WHITE;
    }
    else
    {
        // Pictures have no arm: it comes out of his hands
        ballFlight(-1, YARD_RIGHT_X + 12, 50, noseX, noseY, -6, SNOWBALL_RADIUS, RGBColor::YELLOW, FLIGHT_DELAY);
    }

    // Splat
    for (int r = 2; r <= 7; r++)
    {
        left->drawCircle(noseX, noseY, r, RGBColor::YELLOW);
        write_data(0.03);
    }
    skyText(who_right->signatureText, RGBColor::YELLOW);
    write_data(1.5);

    lockSnowmen();
    left->setBackground(RGBColor::BLACK);
    drawSnowmen(SNOWMAN_LEFT, hatStatus[SNOWMAN_LEFT]);
    releaseSnowmen();
    getSkyGrid()->setBackground(RGBColor::BLACK);
}

/*
 * One string of lights in yard inches, from Clark's side to the bottom of
 * the left snowman. Points are about half an inch apart. A piece that goes
 * behind the snowman is left out, so the string is made of several runs.
 */
struct StringPoint
{
    double x;
    double y;
    bool newRun;    /* Comes out from behind: no wire from the point before */
};

/* Half the width of the snowman at this height (same circles as drawSnowmen) */
static double snowmanHalfWidth(double y)
{
    static const int balls[][2] = {{SNOWMEN_HEIGHT-65, 10}, {SNOWMEN_HEIGHT-45, 14}, {SNOWMEN_HEIGHT-20, 20}};
    double half = 0;
    for (auto &ball : balls)
    {
        double dy = y - ball[0];
        if (fabs(dy) < ball[1])
            half = fmax(half, sqrt(ball[1]*ball[1] - dy*dy));
    }
    return half;
}

static std::vector<StringPoint> lightString()
{
    std::vector<StringPoint> points;

    // Swags across the splash grids and the sky
    for (double x = YARD_RIGHT_X - 1; x > SNOWMEN_WIDTH; x -= 0.5)
    {
        double along = fmod(x - SNOWMEN_WIDTH, LIGHT_SWAG_WIDTH) / LIGHT_SWAG_WIDTH;
        points.push_back({x, LIGHT_SWAG_Y + LIGHT_SWAG_DROOP * sin(M_PI * along), false});
    }

    // Down to his shoulder, outside of the nose
    double shoulderX = SNOWMEN_WIDTH/2 + snowmanHalfWidth(LIGHT_WRAP_TOP);
    for (double t = 0; t < 1; t += 0.015)
    {
        double x = (1-t)*(1-t)*SNOWMEN_WIDTH + 2*t*(1-t)*(SNOWMEN_WIDTH - 4) + t*t*shoulderX;
        double y = (1-t)*(1-t)*LIGHT_SWAG_Y + 2*t*(1-t)*LIGHT_WRAP_TOP + t*t*LIGHT_WRAP_TOP;
        points.push_back({x, y, false});
    }

    // Around and around: across the front going down, back behind him to the
    // right still going down. Hangs a bit in front, like it does on a tree.
    for (double top = LIGHT_WRAP_TOP; top < SNOWMEN_HEIGHT - 6; top += LIGHT_WRAP_SPACING)
    {
        for (double t = 0; t <= 1; t += 0.01)
        {
            double y = top + t * LIGHT_WRAP_SPACING / 2;
            double x = SNOWMEN_WIDTH/2 + snowmanHalfWidth(y) * cos(M_PI * t);
            points.push_back({x, y + LIGHT_WRAP_HANG * sin(M_PI * t), t == 0 && top > LIGHT_WRAP_TOP});
        }
    }
    return points;
}

/*
 * Clark plugs in: one long string of lights hangs across the yard and wraps
 * around and around the left snowman. The bulbs light up along the string
 * from Clark's end, then the colors move along it. The garage sign joins in.
 */
void Snowmen::twinkleLights()
{
    strcpy(message2, "Twinkle Lights");
    RGBColor *colors[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::BLUE, RGBColor::YELLOW, RGBColor::PURPLE};
    static RGBColor *wire = new RGBColor(0, 25, 0);
    YardArea areas[5];
    getYardAreas(areas);

    // Bulbs evenly spaced along the string
    std::vector<StringPoint> string = lightString();
    std::vector<StringPoint> bulbs;
    double sinceBulb = LIGHT_BULB_SPACING;
    for (size_t i = 0; i < string.size(); i++)
    {
        if (i > 0 && !string[i].newRun)
            sinceBulb += hypot(string[i].x - string[i-1].x, string[i].y - string[i-1].y);
        if (sinceBulb >= LIGHT_BULB_SPACING)
        {
            bulbs.push_back(string[i]);
            sinceBulb = 0;
        }
    }

    if (garageSign != NULL)
    {
        garageSign->requestHallelujah();
    }

    int total = bulbs.size();
    for (int frame = 0; frame < 80; frame++)
    {
        int lit = (frame < 25 ? (frame + 1) * total / 25 : total);
        lockSnowmen();
        redrawYard(hatStatus[SNOWMAN_RIGHT]);
        if (frame >= 30)
        {
            skyText(who_right->signatureText, RGBColor::YELLOW);
        }
        for (auto &area : areas)
        {
            if (area.grid == snowmen[SNOWMAN_RIGHT])
                continue;
            int width = area.grid->getGridWidth();
            int height = area.grid->getGridHeight();
            for (auto &p : string)
            {
                int gx = (int)floor((p.x - area.x0) / area.density);
                int gy = (int)floor((p.y - area.y0) / area.density);
                if (gx >= 0 && gx < width && gy >= 0 && gy < height)
                    area.grid->getPixal(gx, gy)->set(wire);
            }
            for (int i = 0; i < lit; i++)
            {
                RGBColor *c = colors[(i + frame / 4) % 5];
                int gx = (int)floor((bulbs[i].x - area.x0) / area.density);
                int gy = (int)floor((bulbs[i].y - area.y0) / area.density);
                // About the same size everywhere: 3x3 of the 1" lights, or 2 of the 2" ones
                if (area.density == 1)
                    fillBox(area.grid, gx - 1, gy - 1, gx + 2, gy + 2, c);
                else
                    fillBox(area.grid, gx, gy, gx + 1, gy + 2, c);
            }
        }
        releaseSnowmen();
        write_data(0.08);
    }

    lockSnowmen();
    redrawYard(hatStatus[SNOWMAN_RIGHT]);
    releaseSnowmen();
}

/*
 * Seconds, for animation that keeps moving between frames (tails, legs)
 */
static double animationClock()
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec % 10000 + tv.tv_usec / 1000000.0;
}

/*
 * Filled box, clipped to the grid
 */
void Snowmen::fillBox(GenericGrid *g, int x0, int y0, int x1, int y1, RGBColor *color)
{
    for (int x = (x0 < 0 ? 0 : x0); x < x1 && x < g->getGridWidth(); x++)
    {
        for (int y = (y0 < 0 ? 0 : y0); y < y1 && y < g->getGridHeight(); y++)
        {
            g->getPixal(x, y)->set(color);
        }
    }
}

/*
 * Draws the right character in code. Like the snowman, ducking squashes
 * it: the head drops 3x the offset, the middle 2x and the bottom 1x.
 */
void Snowmen::drawRig(GenericGrid *g, int offset, int dx, int dy)
{
    int head = 3 * offset + dy;
    int mid = 2 * offset + dy;
    int low = offset + dy;
    switch (who_right->rig)
    {
    case RIG_MINION:
        drawMinion(g, head, mid, low, dx, dy);
        break;
    case RIG_CREWMATE:
        drawCrewmate(g, head, mid, low, dx, dy);
        break;
    case RIG_TAILS:
        drawTails(g, head, mid, low, dx, dy);
        break;
    case RIG_GINGERBREAD:
        drawGingerbread(g, head, mid, low, dx, dy);
        break;
    default:
        break;
    }
}

void Snowmen::drawMinion(GenericGrid *g, int head, int mid, int low, int dx, int dy)
{
    static RGBColor *yellow = new RGBColor(100, 80, 0);
    static RGBColor *denim = new RGBColor(10, 30, 90);
    static RGBColor *dark = new RGBColor(8, 8, 8);
    static RGBColor *metal = new RGBColor(45, 45, 50);
    static RGBColor *iris = new RGBColor(45, 22, 5);

    // Capsule body
    g->drawCircle(24+dx, 32+head, 13, yellow);
    fillBox(g, 11+dx, 32+head, 38+dx, 66+mid, yellow);

    // Overalls: bib, straps and round bottom
    fillBox(g, 11+dx, 62+mid, 38+dx, 74+low, denim);
    g->drawCircle(24+dx, 72+low, 13, denim);
    fillBox(g, 17+dx, 53+mid, 32+dx, 63+mid, denim);
    g->plotLineWidth(17+dx, 54+mid, 12+dx, 47+head, 1.5, denim);
    g->plotLineWidth(31+dx, 54+mid, 37+dx, 47+head, 1.5, denim);

    // Legs and shoes
    fillBox(g, 16+dx, 84+low, 22+dx, 89+low, denim);
    fillBox(g, 27+dx, 84+low, 33+dx, 89+low, denim);
    fillBox(g, 12+dx, 89+low, 23+dx, 92+low, dark);
    fillBox(g, 26+dx, 89+low, 35+dx, 92+low, dark);

    // Resting arm with a black glove
    g->plotLineWidth(12+dx, 50+mid, 7+dx, 61+mid, 2.5, yellow);
    g->drawCircle(7+dx, 62+mid, 2, dark);

    // Goggle strap and one big goggle facing left
    fillBox(g, 11+dx, 27+head, 38+dx, 32+head, dark);
    g->drawCircle(17+dx, 29+head, 6, metal);
    g->drawCircle(17+dx, 29+head, 4.5, RGBColor::WHITE);
    g->drawCircle(15+dx, 29+head, 2, iris);
    g->drawCircle(14+dx, 29+head, 0.8, dark);

    // A few hairs (the hat covers them when it is on)
    g->plotLineWidth(22+dx, 19+head, 20+dx, 14+head, 1, dark);
    g->plotLineWidth(25+dx, 19+head, 26+dx, 13+head, 1, dark);
    g->plotLineWidth(28+dx, 20+head, 31+dx, 15+head, 1, dark);

    // Smile
    g->plotLineWidth(13+dx, 40+head, 18+dx, 42+head, 1, dark);
}

void Snowmen::drawCrewmate(GenericGrid *g, int head, int mid, int low, int dx, int dy)
{
    static RGBColor *red = new RGBColor(90, 5, 5);
    static RGBColor *shade = new RGBColor(45, 0, 0);
    static RGBColor *visor = new RGBColor(40, 75, 95);

    // Backpack behind (to the right, since it faces left)
    fillBox(g, 37+dx, 38+head, 45+dx, 66+mid, shade);

    // Bean shaped body
    g->drawCircle(24+dx, 32+head, 14, red);
    fillBox(g, 10+dx, 32+head, 39+dx, 74+mid, red);

    // Legs
    fillBox(g, 11+dx, 72+mid, 22+dx, 86+low, red);
    fillBox(g, 27+dx, 72+mid, 38+dx, 86+low, red);
    g->drawCircle(16+dx, 86+low, 5, red);
    g->drawCircle(32+dx, 86+low, 5, red);

    // Visor with a highlight
    g->drawCircle(14+dx, 31+head, 5, visor);
    g->drawCircle(22+dx, 31+head, 5, visor);
    fillBox(g, 14+dx, 26+head, 23+dx, 37+head, visor);
    fillBox(g, 11+dx, 28+head, 17+dx, 30+head, RGBColor::WHITE);
}

void Snowmen::drawTails(GenericGrid *g, int head, int mid, int low, int dx, int dy)
{
    static RGBColor *orange = new RGBColor(100, 45, 0);
    static RGBColor *eye = new RGBColor(10, 45, 100);
    static RGBColor *dark = new RGBColor(8, 8, 8);
    static RGBColor *shoe = new RGBColor(90, 5, 5);
    double t = animationClock();

    // Two tails behind him, or a spinning propeller when flying. They must
    // land in the same place on every redraw unless flying: some moves
    // redraw without clearing first.
    int pivotX = 33 + dx, pivotY = 58 + mid;
    for (int k = 0; k < 2; k++)
    {
        double a;
        if (flying)
            a = t * 25 + k * M_PI;
        else
            a = -0.6 + k * 0.9;
        int endX = pivotX + (int)(15 * cos(a));
        int endY = pivotY + (int)(15 * sin(a) * (flying ? 0.5 : 1.0));
        g->plotLineWidth(pivotX, pivotY, endX, endY, 5, orange);
        g->drawCircle(endX, endY, 3, RGBColor::WHITE);
    }

    // Legs and red shoes
    g->plotLineWidth(22+dx, 60+mid, 20+dx, 80+low, 3, orange);
    g->plotLineWidth(28+dx, 60+mid, 30+dx, 80+low, 3, orange);
    fillBox(g, 13+dx, 80+low, 24+dx, 86+low, shoe);
    fillBox(g, 26+dx, 80+low, 37+dx, 86+low, shoe);
    fillBox(g, 16+dx, 82+low, 21+dx, 84+low, RGBColor::WHITE);
    fillBox(g, 29+dx, 82+low, 34+dx, 84+low, RGBColor::WHITE);

    // Body with white chest, resting arm with a glove
    g->drawCircle(25+dx, 51+mid, 9, orange);
    g->drawCircle(22+dx, 53+mid, 6, RGBColor::WHITE);
    g->plotLineWidth(19+dx, 46+mid, 14+dx, 59+mid, 2.5, orange);
    g->drawCircle(14+dx, 60+mid, 2.5, RGBColor::WHITE);

    // Head, ears and forehead tufts
    g->plotLineWidth(20+dx, 22+head, 22+dx, 11+head, 4, orange);
    g->plotLineWidth(22+dx, 11+head, 26+dx, 21+head, 4, orange);
    g->plotLineWidth(28+dx, 21+head, 31+dx, 10+head, 4, orange);
    g->plotLineWidth(31+dx, 10+head, 34+dx, 22+head, 4, orange);
    g->drawCircle(25+dx, 30+head, 11, orange);
    g->plotLineWidth(16+dx, 23+head, 10+dx, 25+head, 2, orange);
    g->plotLineWidth(16+dx, 26+head, 10+dx, 29+head, 2, orange);

    // White muzzle, black nose, big blue eye
    g->drawCircle(16+dx, 35+head, 5, RGBColor::WHITE);
    g->drawCircle(20+dx, 37+head, 4, RGBColor::WHITE);
    g->drawCircle(11+dx, 33+head, 1.5, dark);
    g->drawCircle(20+dx, 27+head, 3.5, RGBColor::WHITE);
    g->drawCircle(18+dx, 27+head, 1.5, eye);
}

void Snowmen::drawGingerbread(GenericGrid *g, int head, int mid, int low, int dx, int dy)
{
    static RGBColor *cookie = new RGBColor(65, 30, 8);
    static RGBColor *gumRed = new RGBColor(100, 0, 0);
    static RGBColor *gumGreen = new RGBColor(0, 100, 0);
    static RGBColor *dark = new RGBColor(8, 8, 8);

    // Legs and arms swing while running
    int swing = running ? (int)(6 * sin(animationClock() * 18)) : 0;
    int lfX = 15 - swing, rfX = 33 + swing;
    g->plotLineWidth(20+dx, 66+mid, lfX+dx, 87+low, 7, cookie);
    g->plotLineWidth(28+dx, 66+mid, rfX+dx, 87+low, 7, cookie);
    g->plotLineWidth(17+dx, 48+mid, 6+dx, 60+mid + swing, 6, cookie);
    if (!throwing)  // The throw draws this arm
        g->plotLineWidth(31+dx, 48+mid, 42+dx, 60+mid - swing, 6, cookie);

    g->drawCircle(24+dx, 56+mid, 12, cookie);
    fillBox(g, 20+dx, 36+head, 29+dx, 46+mid, cookie);  // Neck
    g->drawCircle(24+dx, 30+head, 10, cookie);

    // Icing squiggles on the wrists and ankles
    int ends[][2] = {{6, 57 + swing}, {42, 57 - swing}, {lfX, 83}, {rfX, 83}};
    for (int i = 0; i < 4; i++)
    {
        if (i == 1 && throwing)
            continue;
        int x = ends[i][0] + dx;
        int y = ends[i][1] + (i < 2 ? mid : low);
        g->plotLineWidth(x-3, y, x-1, y-2, 1, RGBColor::WHITE);
        g->plotLineWidth(x-1, y-2, x+1, y, 1, RGBColor::WHITE);
        g->plotLineWidth(x+1, y, x+3, y-2, 1, RGBColor::WHITE);
    }

    // Gumdrop buttons
    g->drawCircle(24+dx, 49+mid, 1.5, gumRed);
    g->drawCircle(24+dx, 56+mid, 1.5, gumGreen);
    g->drawCircle(24+dx, 63+mid, 1.5, gumRed);

    // Face: icing eyes and smile
    g->drawCircle(20+dx, 27+head, 1.5, RGBColor::WHITE);
    g->drawCircle(27+dx, 27+head, 1.5, RGBColor::WHITE);
    g->drawCircle(20+dx, 27+head, 0.5, dark);
    g->drawCircle(27+dx, 27+head, 0.5, dark);
    g->plotLineWidth(19+dx, 34+head, 22+dx, 36+head, 1, RGBColor::WHITE);
    g->plotLineWidth(22+dx, 36+head, 26+dx, 34+head, 1, RGBColor::WHITE);
}

/*
 * Gingerbread Man runs off with his legs going, taunts, and runs back
 */
void Snowmen::characterRunAway()
{
    strcpy(message2, "Run Away");
    running = true;
    slideCharacter(0, 0, SNOWMEN_WIDTH + 10, 0, 18, 0.05);
    skyText(who_right->signatureText, RGBColor::YELLOW);
    write_data(2.5);
    getSkyGrid()->setBackground(RGBColor::BLACK);
    slideCharacter(SNOWMEN_WIDTH + 10, 0, 0, 0, 18, 0.05);
    running = false;
    lockSnowmen();
    getSnowmen(SNOWMAN_RIGHT)->setBackground(RGBColor::BLACK);
    drawSnowmen(SNOWMAN_RIGHT, hatStatus[SNOWMAN_RIGHT]);
    releaseSnowmen();
}

void Snowmen::publishMqtt(bool reset)
{
    if (mqtt == NULL)
        return;
    Json::Value root;
    Json::Value options;

    std::vector<SnowmanPicture *>::iterator ptr;
    int cnt = 0;
    for (ptr = availSnowman.begin(); ptr < availSnowman.end(); ptr++)
    {
        SnowmanPicture *pic = *(ptr);
        Json::Value obj;
        obj["id"] = cnt;
        obj["name"] = pic->name;
        options.append(obj);
        ++cnt;
    }

    root["current"] = who_right->name;
    root["available"] = options;
    root["reset"] = reset;

    Json::FastWriter fastWriter;
    std::string jsonMessage = fastWriter.write(root);
    mqtt->sendSnowmanJson(jsonMessage);
}

char * Snowmen::getMessage()
{
    return message2;
}

char * Snowmen::getMessageWho()
{
    return message_who;
}



/*
 * Midnight show (see MidnightPhase in TimeInfo.h)
 *
 * From MIDNIGHT_TRUCE_SECONDS the snowmen stop fighting and wave white
 * flags. For the last MIDNIGHT_COUNT_SECONDS they bob and shout each
 * number with the sky, then both throw one last snowball that meets the
 * other over the middle of the sky right at zero and bursts into
 * fireworks. Then both cannons fire confetti (everybody wins) and it
 * snows while they wave. Everything is worked out from the clock, so it
 * stays in step with the sign, the garage and the large grid.
 */
#define MIDNIGHT_FRAME 0.04
#define MIDNIGHT_THROW_FRAME 0.025      /* Smoother while the last snowballs fly */
#define MIDNIGHT_MEET_X (SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2 + SKY_GRID_WIDTH)  /* Middle of the sky */
#define MIDNIGHT_MEET_Y (-2)
#define MIDNIGHT_GREETING_SECONDS 6     /* Fireworks fill the sky, then it says Merry Christmas */
#define MIDNIGHT_CANNON_SECONDS 21      /* Cannons drop in */
#define MIDNIGHT_FIRE_SECONDS 23        /* ...and fire confetti */
#define MIDNIGHT_SNOW_SECONDS 33        /* Cannons gone */
#define MIDNIGHT_RALLY_SECONDS (MIDNIGHT_ACT2_SECONDS + 3)    /* Act 2: an ornament back and forth... */
#define MIDNIGHT_RALLY_CROSS 3.0        /* ...this long each way */
#define MIDNIGHT_GIFT_SECONDS (MIDNIGHT_ACT3_SECONDS + 2)     /* Act 3: presents thrown (the right one 1.5s later)... */
#define MIDNIGHT_GIFT_FLIGHT 2.5        /* ...fly this long... */
#define MIDNIGHT_GIFT_POP 1.2           /* ...and sit this long before they open */
#define MIDNIGHT_GIFT_GROUND 84         /* Where presents land (middle of the box, yard inches) */
#define MIDNIGHT_SNOW2_SECONDS (MIDNIGHT_ACT3_SECONDS + 8)    /* Snow starts */
#define MIDNIGHT_WAVE_SECONDS (MIDNIGHT_ACT3_SECONDS + 12)    /* Waving goodnight */
#define MIDNIGHT_FINAL_CANNON_SECONDS (MIDNIGHT_FINALE_SECONDS - 4)  /* Cannons drop in to fire at the finale */

/*
 * Time for the truce (once for each midnight)
 */
bool Snowmen::midnightShowDue()
{
    double until = timeinfo->getSecondsUntilExact();
    return until > 0 && until <= MIDNIGHT_TRUCE_SECONDS
           && midnightShownFor != timeinfo->getTimeAtSecondsUntil(0);
}

/*
 * Picture characters have no arms
 */
bool Snowmen::canThrow(int pos)
{
    return pos == SNOWMAN_LEFT || who_right->pic == NULL;
}

/*
 * A plain snowman does the countdown: cannon whoever else is up. Votes
 * are left waiting for after midnight.
 */
void Snowmen::snowmanForMidnight()
{
    forceSnowman = true;
    cannonShot(SNOWMAN_LEFT);
    forceSnowman = false;
}

/*
 * Santa hats for the last hour before Christmas and the rest of that night
 */
bool Snowmen::santaHatTime()
{
    if (timeinfo->isNewYears())
        return false;
    double until = timeinfo->getSecondsUntilExact();
    return until <= SANTA_HATS_BEFORE_SECONDS && until > -SANTA_HATS_AFTER_SECONDS;
}

/*
 * The hat picture at an angle (as the small_hat_* and santa_hat_* files
 * are named). green is the left snowman's (mirrored for Santa hats).
 */
RGBPicture *Snowmen::hatPicture(int angle, bool green)
{
    char name[40];
    snprintf(name, sizeof(name), "%s_hat_%d%s.png", santaHats ? "santa" : "small", angle, green ? "g" : "");
    return RGBPicture::getPicture(name);
}

/*
 * Old hats vanish, the new ones drop on
 */
void Snowmen::changeHats(bool santa)
{
    strcpy(message2, santa ? "Santa Hats On" : "Santa Hats Off");
    lockSnowmen();
    for (int pos = SNOWMAN_LEFT; pos <= SNOWMAN_RIGHT; pos++)
    {
        snowmen[pos]->setBackground(RGBColor::BLACK);
        drawSnowmen(pos, false);
    }
    santaHats = santa;
    if (santa)
        skyText("Santa hats on! Christmas is almost here!", RGBColor::RED);
    releaseSnowmen();
    placeHatBack(SNOWMAN_LEFT);
    placeHatBack(SNOWMAN_RIGHT);
    hatStolen = false;
    write_data(santa ? 1.5 : 0.1);
    getSkyGrid()->setBackground(RGBColor::BLACK);
}

/*
 * Just before the truce: clean up the yard, then wait
 */
bool Snowmen::midnightWait()
{
    strcpy(message2, "Waiting for midnight");
    if (noseBalls[SNOWMAN_LEFT] > 0 || noseBalls[SNOWMAN_RIGHT] > 0)
        fadeNoseBalls();
    else if (groundSnowLevel[SNOWMAN_LEFT] > 0 || groundSnowLevel[SNOWMAN_RIGHT] > 0)
        fadeSnow();
    else if (!hatStatus[SNOWMAN_LEFT])
        placeHatBack(SNOWMAN_LEFT);
    else if (!hatStatus[SNOWMAN_RIGHT])
        placeHatBack(SNOWMAN_RIGHT);
    else
    {
        write_data(0.1);
        return false;
    }
    return true;
}

void Snowmen::midnightShow()
{
    midnightShownFor = timeinfo->getTimeAtSecondsUntil(0);
    snprintf(message_who, sizeof(message_who), "%s", who_right->name.c_str());

    // Normally done before the truce, but we may have come in late
    if (!who_right->isPlainSnowman())
        snowmanForMidnight();
    if (santaHatTime() != santaHats)
        changeHats(!santaHats);
    while (midnightWait())
        ;
    getSkyGrid()->setBackground(RGBColor::BLACK);

    // The last snowballs: up from each hand, into the sky inside the
    // visible band (see ballFlight), meeting over the middle
    std::vector<std::pair<double, double>> balls[2];
    balls[SNOWMAN_LEFT] = flightFrames({{41, 17}, {SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2, 10},
        {MIDNIGHT_MEET_X, MIDNIGHT_MEET_Y}});
    balls[SNOWMAN_RIGHT] = flightFrames({{YARD_RIGHT_X + SNOWMEN_WIDTH - 1 - 41, 17},
        {SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2 + SKY_GRID_WIDTH*2, 10}, {MIDNIGHT_MEET_X, MIDNIGHT_MEET_Y}});

    while (true)
    {
        double until = timeinfo->getSecondsUntilExact();
        if (until <= 0)
            break;
        lockSnowmen();
        if (until > MIDNIGHT_COUNT_SECONDS)
            truceFrame(until);
        else
            countdownFrame(until, balls);
        releaseSnowmen();
        // Not write_data(): a character's speed must not stretch this past the second
        gjhSleep(timeinfo->untilSecondChange(until <= SNOWMEN_LAST_THROW_SECONDS ? MIDNIGHT_THROW_FRAME : MIDNIGHT_FRAME));
    }

    celebrateMidnight();
}

/*
 * White flags and the sky getting everyone ready
 * Note: Assumes snowmen are locked
 */
void Snowmen::truceFrame(double until)
{
    char from[40];
    snprintf(from, sizeof(from), "Count with us from %d!", MIDNIGHT_COUNT_SECONDS);
    strcpy(message2, "Midnight: Truce");
    throwing = canThrow(SNOWMAN_RIGHT);   // The flag arm replaces its own

    redrawYard(hatStatus[SNOWMAN_RIGHT]);
    drawTruceFlag(SNOWMAN_LEFT, until * 7);
    drawTruceFlag(SNOWMAN_RIGHT, until * 7 + 1);

    switch ((int)((MIDNIGHT_TRUCE_SECONDS - until) / 4) % 3)
    {
    case 0:
        skyBigText("TRUCE!", RGBColor::WHITE);
        break;
    case 1:
        skyTextOver("Time to count down together!", RGBColor::GREEN);
        break;
    default:
        skyTextOver(from, RGBColor::YELLOW);
        break;
    }
}

/*
 * The last seconds: both bob on the beat and shout the number. At 3 they
 * hold up a snowball, at SNOWMEN_LAST_THROW_SECONDS they throw it.
 * Note: Assumes snowmen are locked
 */
void Snowmen::countdownFrame(double until, std::vector<std::pair<double, double>> *balls)
{
    int n = (int) ceil(until);
    double frac = n - until;     // 0 right when the number changes
    int bob = (frac < 0.15 ? 1 : 0);
    bool shout = (frac >= 0.15 && frac < 0.45);
    bool holding = (until <= 3 && until > SNOWMEN_LAST_THROW_SECONDS);
    bool thrown = (until <= SNOWMEN_LAST_THROW_SECONDS);
    snprintf(message2, sizeof(message2), "Midnight: %d", n);

    for (int pos = SNOWMAN_LEFT; pos <= SNOWMAN_RIGHT; pos++)
    {
        splash[pos]->setBackground(RGBColor::BLACK);
        int frame = -1;
        if (thrown && canThrow(pos))
        {
            double done = (SNOWMEN_LAST_THROW_SECONDS - until) / SNOWMEN_LAST_THROW_SECONDS;
            frame = (int) round(done * (balls[pos].size() - 1));
        }
        if (frame >= 0 && frame < 6)
        {
            armFollowThrough(pos, frame);
        }
        else
        {
            if (pos == SNOWMAN_RIGHT)
                throwing = holding && canThrow(pos);
            snowmen[pos]->setBackground(RGBColor::BLACK);
            drawSnowmen(pos, hatStatus[pos], bob);
            if (holding && canThrow(pos))
                drawHeldBall(pos);
        }
        if (shout)
            drawMouth(pos, 2.2);
    }

    std::string number = std::to_string(n);
    skyBigText(number, GenericGrid::countdownColor(n));

    for (int pos = SNOWMAN_LEFT; pos <= SNOWMAN_RIGHT && thrown; pos++)
    {
        if (!canThrow(pos))
            continue;
        double done = (SNOWMEN_LAST_THROW_SECONDS - until) / SNOWMEN_LAST_THROW_SECONDS;
        auto &at = balls[pos][(int) round(done * (balls[pos].size() - 1))];
        drawBallInYard(at.first, at.second, SNOWBALL_RADIUS, pos == SNOWMAN_LEFT ? RGBColor::WHITE : throwBallColor);
    }
}

/*
 * Zero! The snowballs burst, fireworks, both cannons fire confetti
 * (everybody wins), then it snows while they wave
 */
void Snowmen::celebrateMidnight()
{
    RGBColor *greetingColors[] = {RGBColor::RED, RGBColor::GREEN};
    RGBColor *ornamentColors[] = {RGBColor::RED, RGBColor::YELLOW, RGBColor::BLUE, RGBColor::GREEN, RGBColor::PURPLE};
    bool newYear = timeinfo->isNewYears();
    std::string top = (newYear ? "HAPPY" : "MERRY");
    std::string bottom = (newYear ? "NEW YEAR!" : "CHRISTMAS!");
    std::string everybody = (newYear ? "Happy New Year, everybody!" : "Merry Christmas, everybody!");
    const double muzzleY = 27 * 2;
    const double muzzleX[2] = {SNOWMEN_WIDTH + 15*2, YARD_RIGHT_X - SPLASH_GRID_WIDTH*2 + (SPLASH_GRID_WIDTH - 1 - 15)*2};
    const double yardWidth = YARD_RIGHT_X + SNOWMEN_WIDTH;
    const double skyLeft = SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2;
    const double skyRight = skyLeft + SKY_GRID_WIDTH*2;
    const std::pair<double, double> hand[2] = {{41, 17}, {YARD_RIGHT_X + SNOWMEN_WIDTH - 1 - 41, 17}};
    bool fired = false, finaleFired = false;
    double nextBurst = 2.0;
    // The snowballs meet: a flash, then the big one and two more beside it
    struct { double at, x, y; int count; double speed; bool done; } opening[] = {
        {0.2, MIDNIGHT_MEET_X, MIDNIGHT_MEET_Y, 160, 4.5, false},
        {0.8, MIDNIGHT_MEET_X - 60, 4, 90, 3.0, false},
        {1.3, MIDNIGHT_MEET_X + 60, -4, 90, 3.0, false},
        {MIDNIGHT_FINALE_SECONDS, MIDNIGHT_MEET_X, -6, 160, 4.5, false},
        {MIDNIGHT_FINALE_SECONDS + 0.4, MIDNIGHT_MEET_X - 60, 4, 90, 3.0, false},
        {MIDNIGHT_FINALE_SECONDS + 0.8, MIDNIGHT_MEET_X + 60, -4, 90, 3.0, false}};
    std::vector<Spark> flakes;

    // Act 2: an ornament goes back and forth over the sky, hand to hand
    std::vector<std::pair<double, double>> rally = flightFrames({hand[SNOWMAN_LEFT], {skyLeft, 10},
        {MIDNIGHT_MEET_X, MIDNIGHT_MEET_Y}, {skyRight, 10}, hand[SNOWMAN_RIGHT]});
    // Act 3: each throws a present that lands by the other one
    std::vector<std::pair<double, double>> gift[2];
    gift[SNOWMAN_LEFT] = flightFrames({hand[SNOWMAN_LEFT], {skyLeft, 10}, {MIDNIGHT_MEET_X, MIDNIGHT_MEET_Y},
        {skyRight, 10}, {YARD_RIGHT_X - SPLASH_GRID_WIDTH, MIDNIGHT_GIFT_GROUND}});
    gift[SNOWMAN_RIGHT] = flightFrames({hand[SNOWMAN_RIGHT], {skyRight, 10}, {MIDNIGHT_MEET_X, MIDNIGHT_MEET_Y},
        {skyLeft, 10}, {SNOWMEN_WIDTH + SPLASH_GRID_WIDTH, MIDNIGHT_GIFT_GROUND}});
    const double giftAt[2] = {MIDNIGHT_GIFT_SECONDS, MIDNIGHT_GIFT_SECONDS + 1.5};
    bool giftPopped[2] = {false, false};
    RGBColor *giftColor[2] = {RGBColor::GREEN, RGBColor::RED};

    // Stars twinkling in the sky during the rally
    std::pair<int, int> stars[24];
    for (auto &s : stars)
        s = {rand() % SKY_GRID_WIDTH, rand() % SKY_GRID_HEIGHT};

    strcpy(message2, "Midnight!");
    sparks.clear();
    throwing = false;
    score[SNOWMAN_LEFT] = score[SNOWMAN_RIGHT] = 0;
    scoreShown[SNOWMAN_LEFT] = scoreShown[SNOWMAN_RIGHT] = 0;

    while (true)
    {
        double since = -timeinfo->getSecondsUntilExact();
        if (since >= MIDNIGHT_CELEBRATE_SECONDS)
            break;
        bool rallying = (since >= MIDNIGHT_ACT2_SECONDS && since < MIDNIGHT_ACT3_SECONDS);
        bool holdingGift = (since >= MIDNIGHT_ACT3_SECONDS && since < giftAt[SNOWMAN_RIGHT]);
        bool waving = (since >= MIDNIGHT_WAVE_SECONDS);

        if (since < MIDNIGHT_ACT2_SECONDS)
            strcpy(message2, "Midnight!");
        else if (rallying)
            strcpy(message2, "Midnight: Rally");
        else if (since < MIDNIGHT_FINALE_SECONDS)
            strcpy(message2, "Midnight: Presents");
        else
            strcpy(message2, "Midnight: Finale");

        for (auto &o : opening)
        {
            if (!o.done && since >= o.at)
            {
                addBurst(o.x, o.y, o.count, o.speed);
                o.done = true;
            }
        }
        // More bursts in act 1 (only over the splash grids while the sky has words)
        bool burstTime = (since < MIDNIGHT_CANNON_SECONDS - 1) || (since >= MIDNIGHT_SNOW_SECONDS && since < MIDNIGHT_ACT2_SECONDS - 2)
                         || (since >= MIDNIGHT_FINALE_SECONDS + 1 && since < MIDNIGHT_CELEBRATE_SECONDS - 4);
        if (since >= nextBurst && burstTime)
        {
            int where = rand() % (since < MIDNIGHT_GREETING_SECONDS ? 3 : 2);
            if (where == 2)
                addBurst(MIDNIGHT_MEET_X - 70.0 + rand() % 140, -10 + rand() % 18, 70, 2.5);
            else
                addBurst(where == 0 ? SNOWMEN_WIDTH + SPLASH_GRID_WIDTH : YARD_RIGHT_X - SPLASH_GRID_WIDTH,
                         20 + rand() % 25, 45, 1.6);
            nextBurst = since + 0.5 + (rand() % 60) / 100.0;
        }
        // Both cannons at once
        if (!fired && since >= MIDNIGHT_FIRE_SECONDS)
        {
            fired = true;
            addConfetti(muzzleX[SNOWMAN_LEFT], muzzleY, 80);
            addConfetti(muzzleX[SNOWMAN_RIGHT], muzzleY, 80);
        }
        if (!finaleFired && since >= MIDNIGHT_FINALE_SECONDS)
        {
            finaleFired = true;
            addConfetti(muzzleX[SNOWMAN_LEFT], muzzleY, 120);
            addConfetti(muzzleX[SNOWMAN_RIGHT], muzzleY, 120);
        }
        // Presents open
        for (int pos = SNOWMAN_LEFT; pos <= SNOWMAN_RIGHT; pos++)
        {
            if (!giftPopped[pos] && since >= giftAt[pos] + MIDNIGHT_GIFT_FLIGHT + MIDNIGHT_GIFT_POP)
            {
                giftPopped[pos] = true;
                auto &at = gift[pos].back();
                addBurst(at.first, at.second - 4, 60, 2.0);
                addConfetti(at.first, at.second - 4, 40);
            }
        }
        // Snow, falling all over the yard
        if (since >= MIDNIGHT_SNOW2_SECONDS && flakes.size() < 70 && rand() % 2 == 0)
        {
            Spark f = {(double)(rand() % (int) yardWidth), -SNOWMAN_SKY_RAISE - 1.0, 0, 0.5 + (rand() % 40) / 100.0,
                       rand() % 100, 0, RGBColor::WHITE, 0, 1, false};
            flakes.push_back(f);
        }
        stepSparks();
        for (auto &f : flakes)
        {
            f.age++;
            f.y += f.vy;
            f.x += 0.4 * sin(f.age * 0.08);
            if (f.y > SNOWMEN_HEIGHT && since < MIDNIGHT_CELEBRATE_SECONDS - 6)
                f.y = -SNOWMAN_SKY_RAISE - 1.0;    // Keep it snowing until near the end
        }

        lockSnowmen();
        throwing = ((rallying || holdingGift || waving) && canThrow(SNOWMAN_RIGHT));  // Our arm replaces its own
        redrawYard(hatStatus[SNOWMAN_RIGHT]);

        if (rallying)
        {
            // Bopping along to the song, arms up to catch
            int bob = ((int)(since * 2) % 2);
            for (int pos = SNOWMAN_LEFT; pos <= SNOWMAN_RIGHT; pos++)
            {
                snowmen[pos]->setBackground(RGBColor::BLACK);
                drawSnowmen(pos, hatStatus[pos], bob);
                if (canThrow(pos))
                    drawRaisedArm(pos, 21);
            }
            for (int i = 0; i < 24; i++)
            {
                double twinkle = sin(since * 3 + i * 1.7);
                if (twinkle > 0.2)
                    skyGrid->getPixal(stars[i].first, stars[i].second)->set(i % 3 ? RGBColor::WHITE : RGBColor::YELLOW);
            }
        }
        if (holdingGift)
        {
            for (int pos = SNOWMAN_LEFT; pos <= SNOWMAN_RIGHT; pos++)
            {
                if (canThrow(pos))
                    drawRaisedArm(pos, 21);
            }
        }
        if (waving)
        {
            drawWave(SNOWMAN_LEFT, since * 8);
            drawWave(SNOWMAN_RIGHT, since * 8 + 1.5);
        }

        // Cannons: confetti for everybody in act 1, then again for the finale
        double cannonAt = -1, fireAt = 0;
        if (since >= MIDNIGHT_CANNON_SECONDS && since < MIDNIGHT_SNOW_SECONDS)
        {
            cannonAt = MIDNIGHT_CANNON_SECONDS;
            fireAt = MIDNIGHT_FIRE_SECONDS;
        }
        else if (since >= MIDNIGHT_FINAL_CANNON_SECONDS)
        {
            cannonAt = MIDNIGHT_FINAL_CANNON_SECONDS;
            fireAt = MIDNIGHT_FINALE_SECONDS;
        }
        if (cannonAt >= 0)
        {
            // Drop in, then flash and recoil when they fire
            int drop = (int) fmin(0, -48 + (since - cannonAt) * 80);
            double afterFire = since - fireAt;
            int recoil = (afterFire >= 0 && afterFire < 0.3 ? 2 : 0);
            int flash = (afterFire >= 0 && afterFire < 0.25 ? 4 - (int)(afterFire * 12) : 0);
            drawCannon(SNOWMAN_LEFT, drop, recoil, flash);
            drawCannon(SNOWMAN_RIGHT, drop, recoil, flash);
        }
        if (since < 0.2)
        {
            drawBallInYard(MIDNIGHT_MEET_X, MIDNIGHT_MEET_Y, 4 + since * 100, RGBColor::WHITE);
        }

        // The ornament: held, then thrown across, MIDNIGHT_RALLY_CROSS seconds each way
        if (rallying && since >= MIDNIGHT_RALLY_SECONDS)
        {
            double t = since - MIDNIGHT_RALLY_SECONDS;
            int crossing = (int)(t / MIDNIGHT_RALLY_CROSS);
            double done = (t - crossing * MIDNIGHT_RALLY_CROSS) / MIDNIGHT_RALLY_CROSS;
            if (MIDNIGHT_RALLY_SECONDS + (crossing + 1) * MIDNIGHT_RALLY_CROSS > MIDNIGHT_ACT3_SECONDS)
                done = 1;   // Caught the last one: hold it
            int i = (int) round(done * (rally.size() - 1));
            auto &at = rally[crossing % 2 == 0 ? i : rally.size() - 1 - i];
            drawOrnament(at.first, at.second, ornamentColors[crossing % 5]);
        }
        else if (rallying)
        {
            drawOrnament(hand[SNOWMAN_LEFT].first, hand[SNOWMAN_LEFT].second, ornamentColors[0]);
        }

        // Presents: held up, thrown, land, then open
        for (int pos = SNOWMAN_LEFT; pos <= SNOWMAN_RIGHT; pos++)
        {
            if (since < MIDNIGHT_ACT3_SECONDS || giftPopped[pos] || (!canThrow(pos) && since < giftAt[pos]))
                continue;
            double done = (since - giftAt[pos]) / MIDNIGHT_GIFT_FLIGHT;
            done = fmax(0, fmin(1, done));
            auto &at = gift[pos][(int) round(done * (gift[pos].size() - 1))];
            drawPresent(at.first, at.second, giftColor[pos], RGBColor::YELLOW);
        }

        drawSparks();
        for (auto &f : flakes)
        {
            if (f.y < SNOWMEN_HEIGHT)
                drawBallInYard(f.x, f.y, 0.5, RGBColor::WHITE);
        }

        // The sky
        if ((since >= MIDNIGHT_GREETING_SECONDS && since < MIDNIGHT_CANNON_SECONDS)
                || (since >= MIDNIGHT_SNOW_SECONDS && since < MIDNIGHT_ACT2_SECONDS))
        {
            int c = (int) since % 2;
            skyLine(top, 2, greetingColors[c]);
            skyLine(bottom, 13, greetingColors[1 - c]);
        }
        else if (since >= MIDNIGHT_CANNON_SECONDS && since < MIDNIGHT_SNOW_SECONDS)
        {
            skyLine("EVERYBODY", 2, RGBColor::YELLOW);
            skyLine("WINS!", 13, RGBColor::YELLOW);
        }
        else if (since >= MIDNIGHT_ACT2_SECONDS && since < MIDNIGHT_RALLY_SECONDS)
        {
            skyTextOver("Let's play catch!", RGBColor::WHITE);
        }
        else if (since >= MIDNIGHT_ACT3_SECONDS && since < giftAt[SNOWMAN_LEFT] + 0.5)
        {
            skyTextOver("Presents!", RGBColor::GREEN);
        }
        else if (since >= MIDNIGHT_WAVE_SECONDS && since < MIDNIGHT_WAVE_SECONDS + 14)
        {
            skyTextOver(everybody, RGBColor::WHITE);
        }
        else if (since >= MIDNIGHT_WAVE_SECONDS + 14 && since < MIDNIGHT_FINALE_SECONDS)
        {
            skyTextOver("Thanks for counting with us!", RGBColor::GREEN);
        }
        else if (since >= MIDNIGHT_FINALE_SECONDS + 1.5)
        {
            int c = (int) since % 2;
            skyLine("Goodnight!", 2, RGBColor::WHITE);
            skyLine(newYear ? "Happy New Year!" : "Merry Christmas!", 13, greetingColors[c]);
        }
        releaseSnowmen();
        write_data(MIDNIGHT_FRAME);
    }

    sparks.clear();
    throwing = false;
    lockSnowmen();
    redrawYard(hatStatus[SNOWMAN_RIGHT]);
    releaseSnowmen();
}

/*
 * A Christmas ornament: a shiny ball with a little cap on top
 * Note: Assumes snowmen are locked
 */
void Snowmen::drawOrnament(double x, double y, RGBColor *color)
{
    drawBallInYard(x, y, 3.0, color);
    drawBallInYard(x - 1, y - 1, 0.6, RGBColor::WHITE);   // Shine
    drawBallInYard(x, y - 3.5, 0.8, RGBColor::YELLOW);    // Cap
}

/*
 * A wrapped present centered on x,y (yard inches), with a ribbon and a bow
 * Note: Assumes snowmen are locked
 */
void Snowmen::drawPresent(double x, double y, RGBColor *box, RGBColor *ribbon)
{
    for (int dx = -5; dx <= 5; dx++)
    {
        for (int dy = -4; dy <= 5; dy++)
        {
            bool onRibbon = (abs(dx) <= 1 || abs(dy) <= 1);
            drawBallInYard(x + dx, y + dy, 0.5, onRibbon ? ribbon : box);
        }
    }
    drawBallInYard(x - 2, y - 6, 1.2, ribbon);
    drawBallInYard(x + 2, y - 6, 1.2, ribbon);
}

/*
 * A white flag on a pole, held up in front. The right side mirrors it.
 * Note: Assumes snowmen are locked
 */
void Snowmen::drawTruceFlag(int pos, double wave)
{
    static RGBColor *pole = new RGBColor(80, 45, 10);
    GenericGrid *g = snowmen[pos];
    bool left = (pos == SNOWMAN_LEFT);
    auto X = [left](int x) { return left ? x : SNOWMEN_WIDTH - 1 - x; };

    if (canThrow(pos))
        drawRaisedArm(pos, 30);
    g->plotLineWidth(X(41), 36, X(41), 0, 1.0, pole);
    for (int c = 0; c < 11; c++)
    {
        int shift = (int) round(1.2 * sin(wave - c * 0.7) * c / 10);
        for (int r = 0; r < 7; r++)
        {
            int x = X(40 - c), y = r + shift;
            if (y >= 0)
                g->getPixal(x, y)->set(RGBColor::WHITE);
        }
    }
}

/*
 * Arm out to the front, bent up at the elbow so it stays clear of the
 * face, hand at handY. The right side mirrors it.
 * Note: Assumes snowmen are locked
 */
void Snowmen::drawRaisedArm(int pos, int handY, int handDx)
{
    GenericGrid *g = snowmen[pos];
    bool left = (pos == SNOWMAN_LEFT);
    auto X = [left](int x) { return left ? x : SNOWMEN_WIDTH - 1 - x; };
    RGBColor *color = (left ? RGBColor::WHITE : who_right->armColor);
    g->plotLineWidth(left ? 16 : 28, 42, X(40), 40, 2.0, color);
    g->plotLineWidth(X(40), 40, X(41 + handDx), handY, 2.0, color);
}

/*
 * Snowball held up high, ready for the last throw (it leaves from here)
 * Note: Assumes snowmen are locked
 */
void Snowmen::drawHeldBall(int pos)
{
    drawRaisedArm(pos, 21);
    if (pos == SNOWMAN_LEFT)
        snowmen[pos]->drawCircle(41, 17, BALL_SIZE_1IN, RGBColor::WHITE);
    else
        snowmen[pos]->drawCircle(SNOWMEN_WIDTH - 1 - 41, 17, BALL_SIZE_1IN, throwBallColor);
}

/*
 * Waving goodnight
 * Note: Assumes snowmen are locked
 */
void Snowmen::drawWave(int pos, double wave)
{
    if (canThrow(pos))
        drawRaisedArm(pos, 22 + (int) round(2 * fabs(cos(wave))), (int) round(3 * sin(wave)));
}

/*
 * Sky text drawn over what's there (skyText() clears the sky first)
 */
void Snowmen::skyTextOver(const std::string &text, RGBColor *color)
{
    std::string line1, line2;
    skyTextLines(text, line1, line2);
    if (line2.empty())
    {
        skyLine(line1, 8, color);
    }
    else
    {
        skyLine(line1, 2, color);
        skyLine(line2, 13, color);
    }
}

/*
 * A firework bursting at x,y (yard inches). Some are two colors.
 */
void Snowmen::addBurst(double x, double y, int count, double speed)
{
    RGBColor *colors[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::BLUE, RGBColor::YELLOW,
                          RGBColor::PURPLE, RGBColor::ORANGE, RGBColor::WHITE};
    RGBColor *a = colors[rand() % 7];
    RGBColor *b = (rand() % 3 == 0 ? colors[rand() % 7] : a);
    for (int i = 0; i < count; i++)
    {
        double angle = (rand() % 628) / 100.0;
        double v = speed * (0.5 + (rand() % 50) / 100.0);
        RGBColor *color = (count >= 100 ? colors[rand() % 7] : (i % 2 ? a : b));   // The big one has every color
        Spark s = {x, y, v * cos(angle), v * sin(angle), 0, 25 + rand() % 14, color, 0.03, 0.95, true};
        sparks.push_back(s);
    }
}

/*
 * Confetti shooting up out of a cannon. It comes down over the cannon's
 * side of the yard, where there are lights.
 */
void Snowmen::addConfetti(double x, double y, int count)
{
    RGBColor *colors[] = {RGBColor::RED, RGBColor::GREEN, RGBColor::BLUE, RGBColor::YELLOW,
                          RGBColor::PURPLE, RGBColor::ORANGE};
    for (int i = 0; i < count; i++)
    {
        Spark s = {x, y, (rand() % 280 - 140) / 100.0, -(2.0 + (rand() % 120) / 100.0),
                   0, 200 + rand() % 60, colors[rand() % 6], 0.09, 0.985, false};
        sparks.push_back(s);
    }
}

void Snowmen::stepSparks()
{
    std::vector<Spark> next;
    for (auto &s : sparks)
    {
        s.x += s.vx;
        s.y += s.vy;
        s.vx *= s.drag;
        s.vy = s.vy * s.drag + s.gravity;
        if (!s.fades && s.vy > 0.4)
        {
            // Confetti flutters down
            s.vy = 0.4;
            s.x += 0.3 * sin(s.age * 0.3 + s.life);
        }
        if (++s.age < s.life && s.y < SNOWMEN_HEIGHT + 2)
            next.push_back(s);
    }
    sparks.swap(next);
}

/*
 * Note: Assumes snowmen are locked
 */
void Snowmen::drawSparks()
{
    for (auto &s : sparks)
    {
        if (!s.fades)
        {
            drawBallInYard(s.x, s.y, 1.0, s.color);
            continue;
        }
        double fade = (s.age < s.life * 0.6 ? 1.0 : 1.0 - (s.age - s.life * 0.6) / (s.life * 0.4));
        if (fade < 0.3 && rand() % 2 == 0)
            continue;   // Twinkling out
        if (s.age > s.life * 0.6 && rand() % 5 == 0)
        {
            drawBallInYard(s.x, s.y, 1.0, RGBColor::WHITE);
            continue;
        }
        fade = (fade < 0.4 ? 0.4 : fade);
        RGBColor faded((int)(s.color->getRed() * fade), (int)(s.color->getGreen() * fade), (int)(s.color->getBlue() * fade));
        drawBallInYard(s.x, s.y, 1.0, &faded);
    }
}
