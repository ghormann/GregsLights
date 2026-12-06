# Snowmen preview (see preview.cpp). Links the release objects, so build
# those first: make -f GregsLights.cbp.mak release (preview.sh does this).
# Snowmen.cpp is compiled again here with usleep renamed to previewFrame.
TOP = ../..
CXX = g++
CFLAGS = -Wall -std=c++0x -pthread -Wno-write-strings -I$(TOP)/include -I$(TOP)/include/controller \
         -I/usr/include/jsoncpp -isystem /usr/include/GraphicsMagick
OBJS = $(filter-out %/Snowmen.o,$(wildcard $(TOP)/obj/Release/src/*.o $(TOP)/obj/Release/src/controller/*.o))
LIBS = -lrt -lpng -lmosquittopp -ljsoncpp -lGraphicsMagick++ -lncurses

preview: preview.o Snowmen_preview.o $(OBJS)
	$(CXX) -pthread -o $@ preview.o Snowmen_preview.o $(OBJS) $(LIBS)

Snowmen_preview.o: $(TOP)/src/Snowmen.cpp $(wildcard $(TOP)/include/*.h)
	$(CXX) $(CFLAGS) -Dusleep=previewFrame -c $< -o $@

preview.o: preview.cpp $(wildcard $(TOP)/include/*.h)
	$(CXX) $(CFLAGS) -c $< -o $@

clean:
	rm -f preview *.o

.PHONY: clean
