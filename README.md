
This is the software that runs our lighting display (http://thehormanns.net).   The code id designed to run on Linux and includes the build files for CodeBlocks 13.xx

Required LIbaries (install using apt-get or simular)

# Ubuntu 24.04
sudo apt-get install build-essential libpng++-dev libgtk2.0-dev libgstreamer-plugins-base1.0-dev freeglut3-dev libmpg123-dev libwxgtk-media3.2-dev libncurses-dev libjsoncpp25 libjsoncpp-dev libmosquittopp1 libmosquittopp-dev libgraphicsmagick++1-dev graphicsmagick-libmagick-dev-compat cbp2make codeblocks fonts-liberation

# Ubuntu 22.04
sudo apt-get install build-essential libpng++-dev libgtk2.0-dev libgstreamer-plugins-base1.0-dev freeglut3-dev libmpg123-dev libwxgtk-media3.0-gtk3-dev libncurses5-dev libjsoncpp25  libjsoncpp-dev libmosquittopp1 libmosquittopp-dev libgraphicsmagick++1-dev graphicsmagick-libmagick-dev-compat cbp2make codeblocks

# Ubuntu 18
sudo apt-get install build-essential libpng++-dev libgtk2.0-dev libgstreamer-plugins-base1.0-dev freeglut3-dev libmpg123-dev libwxgtk-media3.0-dev libncurses5-dev libjsoncpp1 libjsoncpp-dev libmosquittopp1 libmosquittopp-dev libgraphicsmagick++1-dev graphicsmagick-libmagick-dev-compat


# Other Info
JSON Parser: https://github.com/open-source-parsers/jsoncpp/wiki

Basic source for setting up SSL: http://www.steves-internet-guide.com/mosquitto-tls/


Genereate a make file using: 
  * cbp2make -in GregsLights.cbp 

Build from Make file using
  * make -f GregsLights.cbp.mak release


### Command Line Options ###

| Flag | Description |
|------|-------------|
| `-d` | Debug mode: runs `DisplayTester::testAll()` instead of `GregsDisplay::run()` |
| `-t` | Skip time check: allows the display to run outside of normal scheduled hours |
| `-y` | Show New Year mode |
| `-l` | Plain console (log) mode: prints changed display values to stdout instead of using ncurses |

### Environment Variables ###

These are for testing and rehearsing. Leave them unset for the real show.

| Variable | Description |
|----------|-------------|
| `GREGSLIGHTS_TARGET_IN` | Moves "midnight" to this many seconds from now, to rehearse the midnight show and anything else timed from it. For example, `GREGSLIGHTS_TARGET_IN=160 ./GregsLights -t` runs the whole midnight show in about 6 minutes. While running, the MQTT topic `/christmas/clock/setTargetIn` does the same (payload: seconds; `OFF` goes back to the real time). |
| `GREGSLIGHTS_SANTA_GAP` | Seconds between Santa tracker messages (normally 240). For example, `GREGSLIGHTS_TARGET_IN=7200 GREGSLIGHTS_SANTA_GAP=30 ./GregsLights -t` shows one about every 30 seconds. |
| `GREGSLIGHTS_SNOWMAN` | Keeps one snowman character up (by name, for example `"The Grinch"`) instead of following votes, and has it do its signature move as often as the cool-down allows (about every third move). The midnight show still swaps in the plain snowman from T−95. |

### Contributions ###

* Huge thanks to the xLights team (https://github.com/smeighan/xLights).  Much of the Serial port and E131 Level code is modeled after their design.
