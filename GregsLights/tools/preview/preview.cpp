/*
 * Snowmen preview: runs a snowman move with no network and records every
 * frame at the real yard layout (1" snowman lights as 1 pixel, 2" splash
 * and sky lights as 2x2, sky raised SNOWMAN_SKY_RAISE).
 *
 * Snowmen.cpp is compiled for this with usleep renamed to previewFrame, so
 * every write_data()/gjhSleep() becomes one frame, held for the time it
 * would have waited. Nothing is sent: the outputs point at 127.0.0.1 and no
 * NetworkCollection thread is started.
 *
 * Writes <out>.raw (frames, RGB, PREVIEW_W x PREVIEW_H) and <out>.txt (one
 * line per frame: microseconds and the status message). render.py turns
 * them into a GIF. Use preview.sh rather than running this directly.
 */
#define private public
#define protected public
#include "Snowmen.h"
#undef private
#undef protected
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#define YARD_W (SNOWMEN_WIDTH*2 + SPLASH_GRID_WIDTH*4 + SKY_GRID_WIDTH*2)
// Splash grids are 48 2" lights (96") tall, an inch taller than the snowmen
#define YARD_H (SPLASH_GRID_HEIGHT*2 + SNOWMAN_SKY_RAISE)

static Snowmen *snowmen = NULL;
static FILE *frames = NULL;
static FILE *labels = NULL;
static unsigned char image[YARD_W * YARD_H * 3];
static double fakeNow = 0;   // The "midnight" move runs on this clock, moved on by every frame

static double previewClock()
{
    return fakeNow;
}

static void copyGrid(GenericGrid *g, int x0, int y0, int density)
{
    for (int y = 0; y < g->getGridHeight(); y++)
    {
        for (int x = 0; x < g->getGridWidth(); x++)
        {
            RGBLight *light = g->getPixal(x, y);
            int rgb[3] = {light->getRed(), light->getGreen(), light->getBlue()};
            for (int dy = 0; dy < density; dy++)
            {
                for (int dx = 0; dx < density; dx++)
                {
                    unsigned char *p = image + 3 * ((y0 + y*density + dy) * YARD_W + x0 + x*density + dx);
                    for (int c = 0; c < 3; c++)
                        p[c] = (rgb[c] > 100 ? 255 : rgb[c] * 255 / 100);   // Bulbs are 0-100
                }
            }
        }
    }
}

extern "C" int previewFrame(unsigned int microseconds)
{
    fakeNow += microseconds / 1000000.0;
    if (snowmen == NULL || frames == NULL)
        return 0;
    // Places with no lights
    for (int i = 0; i < YARD_W * YARD_H; i++)
    {
        image[3*i] = 30;
        image[3*i + 1] = 0;
        image[3*i + 2] = 30;
    }
    int raise = SNOWMAN_SKY_RAISE;
    copyGrid(snowmen->snowmen[SNOWMAN_LEFT], 0, raise, 1);
    copyGrid(snowmen->splash[SNOWMAN_LEFT], SNOWMEN_WIDTH, raise, 2);
    copyGrid(snowmen->skyGrid, SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2, 0, 2);
    copyGrid(snowmen->splash[SNOWMAN_RIGHT], SNOWMEN_WIDTH + SPLASH_GRID_WIDTH*2 + SKY_GRID_WIDTH*2, raise, 2);
    copyGrid(snowmen->snowmen[SNOWMAN_RIGHT], YARD_W - SNOWMEN_WIDTH, raise, 1);
    fwrite(image, 1, sizeof(image), frames);
    fprintf(labels, "%u %s\n", microseconds, snowmen->message2);
    return 0;
}

static void usage()
{
    fprintf(stderr,
            "usage: preview <out> <move> [args] [--character NAME]\n"
            "moves:\n"
            "  throw-left | throw-right    hit the other side's nose\n"
            "  cannon-left | cannon-right  full cannon shot (explosion, snow, GONE!, winner)\n"
            "  dedicate NAME               \"This one's for NAME!\", a throw and the score with NAME\n"
            "  score-replay NAME           A later score showing \"for NAME\"\n"
            "  score LEFT RIGHT            show this score\n"
            "  sky TEXT                    sky text, as catchphrases use it\n"
            "  signature                   the character's signature move\n"
            "  moves N                     N random moves, as the show picks them\n"
            "  midnight [SECONDS]          the midnight show, starting SECONDS (default 75) before zero\n");
    exit(1);
}

int main(int argc, char **argv)
{
    if (argc < 3)
        usage();
    std::string out = argv[1];
    std::string move = argv[2];
    std::string character = "";
    for (int i = 3; i < argc - 1; i++)
    {
        if (strcmp(argv[i], "--character") == 0)
            character = argv[i + 1];
    }

    E131Network *networks[99];
    for (int i = 0; i < 99; i++)
        networks[i] = new E131Network((char *)"127.0.0.1", i + 100, 510);
    Snowmen *s = new Snowmen(true, networks, NULL);
    if (!character.empty())
    {
        bool found = false;
        for (auto *who : s->availSnowman)
        {
            if (who->name == character)
            {
                s->who_right = who;
                s->testCharacter = who;
                found = true;
            }
        }
        if (!found)
        {
            fprintf(stderr, "No character named \"%s\"\n", character.c_str());
            exit(1);
        }
    }
    s->animationSpeed = s->who_right->speed;
    for (int pos = 0; pos < 2; pos++)
    {
        s->snowmen[pos]->setBackground(RGBColor::BLACK);
        s->drawSnowmen(pos, true);
    }

    frames = fopen((out + ".raw").c_str(), "wb");
    labels = fopen((out + ".txt").c_str(), "w");
    snowmen = s;
    previewFrame(500000);   // The starting picture

    if (move == "throw-left")
        s->throwLeftStickNose(true);
    else if (move == "throw-right")
        s->throwRightStickNose(true);
    else if (move == "cannon-left")
        s->cannonShot(SNOWMAN_LEFT);
    else if (move == "cannon-right")
        s->cannonShot(SNOWMAN_RIGHT);
    else if (move == "dedicate" && argc > 3)
    {
        s->dedicateThrow(argv[3]);
        s->showScore();
    }
    else if (move == "score-replay" && argc > 3)
    {
        // A later score display showing a recently dedicated name again
        s->recentNames.push_back({argv[3], time(NULL), 0});
        s->score[SNOWMAN_LEFT] = 2;
        s->score[SNOWMAN_RIGHT] = 1;
        while (s->recentNames.front().replays == 0)
            s->showScore();  // RECENT_NAME_CHANCE: until it comes up
    }
    else if (move == "score" && argc > 4)
    {
        s->score[SNOWMAN_LEFT] = atoi(argv[3]);
        s->score[SNOWMAN_RIGHT] = atoi(argv[4]);
        s->showScore();
    }
    else if (move == "sky" && argc > 3)
    {
        s->skyText(argv[3], RGBColor::GREEN);
        previewFrame(2500000);
    }
    else if (move == "signature")
        s->signatureMove();
    else if (move == "midnight")
    {
        // Moves as the show picks them until the truce, then the show
        TimeInfo::setClock(previewClock);
        fakeNow = time(NULL);
        TimeInfo::getInstance()->setTargetIn(argc > 3 && argv[3][0] != '-' ? atoi(argv[3]) : 75);
        while (!s->midnightShowDue())
            s->do_it_snowmen();
        s->midnightShow();
    }
    else if (move == "moves" && argc > 3)
    {
        for (int i = atoi(argv[3]); i > 0; i--)
            s->do_it_snowmen();
    }
    else
        usage();

    previewFrame(1000000);  // Hold the end
    fclose(frames);
    fclose(labels);
    return 0;
}
