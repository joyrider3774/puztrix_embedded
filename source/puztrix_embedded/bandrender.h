#ifndef BANDRENDER_H
#define BANDRENDER_H

#include <stdint.h>
//for ONEBITIMAGES, which says how the skin built in stores its pictures
#include "defines.h"

//Paints part of the screen in one pass, for the devices that have no screen buffer.
//
//Without a buffer every drawing call goes straight to the display, so painting the background
//first and the sprites on top of it means the display really shows the background for a moment:
//that is the flicker around anything that moves. Here the picture is put together in memory a
//strip at a time and every strip is sent in one go. No pixel is written twice and nothing half
//drawn is ever on the display.
//
//A screen paints itself like this:
//
//    if (BandRender_Begin(background, x, y, w, h))
//        while (BandRender_Next())
//            ...the ordinary drawing calls, in the order they should be painted...
//    else
//        ...the ordinary drawing calls, straight to the display...
//
//While a strip is open the drawing calls of helperfuncs.cpp write into it instead of to the
//display, so the game's own drawing code is used unchanged. Text is the one thing that does not
//go into a strip, the font is drawn by the display library itself: print it after the strips,
//where it costs nothing to see because it only puts figures on top of what is already right.
//
//The memory comes from the heap once, at the start, since every screen of the game paints this
//way (see PaintScreen in helperfuncs.cpp). Without it Begin gives false and the screen paints the
//plain way. So does a device that draws
//off screen anyway (PLATFORM_OFFSCREEN_DRAW), where there is no flicker to keep away and the
//strips would only cost work: there none of this is built at all.

void BandRender_Init(void);
void BandRender_Deinit(void);
//false when the memory could not be had, or when this device has a screen buffer and needs none
bool BandRender_Ready(void);

bool BandRender_Begin(const uint8_t* background, int16_t x, int16_t y, int16_t w, int16_t h);
//The same for a rectangle that what is drawn into it covers completely, so the strips do not start
//as the background: they are left as they are and the drawing fills them. On the board every cell
//inside the walls is covered by its floor tile, and reading the background for it is what took the
//time - on a card build a read off the card for every strip. Anything the drawing leaves out shows
//whatever the strip held before, so only for a rectangle that is covered
bool BandRender_BeginBare(int16_t x, int16_t y, int16_t w, int16_t h);
//sends the strip that was drawn into and opens the next one, false when the rectangle is done
bool BandRender_Next(void);

//the strip that is open now, for drawing that can leave out what does not touch it
int16_t BandRender_StripX(void);
int16_t BandRender_StripY(void);
int16_t BandRender_StripW(void);
int16_t BandRender_StripH(void);

//true while a strip is open. helperfuncs.cpp asks this and sends its drawing here
bool BandRender_Drawing(void);
void BandRender_Fill(int x, int y, int w, int h, uint16_t color);
//with transparent set the COLOR_TRANSPARENT pixels keep what the strip holds: the blocks are
//drawn over the floor and the background that way
void BandRender_Image(int x, int y, int sx, int sy, int w, int h, const uint8_t* data, int dataWidth,
                      bool transparent);
#if CARDIMAGES
//a picture read from the card, which carries its own width and may leave its transparent colour
//out. See cardimages.h
void BandRender_ImageCard(int x, int y, int sx, int sy, int w, int h, const uint8_t* data,
                          bool transparent);
#endif
#if ONEBITIMAGES
//a picture of the black & white skin, which is one bit a pixel rather than RGB565
void BandRender_ImageOneBit(int x, int y, int sx, int sy, int w, int h,
                            const uint8_t* data, bool transparent);
#endif
void BandRender_ImageRLE(int x, int y, int sx, int sy, int w, int h, const uint8_t* data,
                         int dataWidth, int dataHeight, bool transparent);
//Text in the 6x8 GLCD font, the same the display draws, into the strip: a line break goes down
//9 pixels a size, and a background the same as the text colour is left out. Puztrix keeps text on
//nearly every screen, and text sent after the strips would be wiped by any strip that goes out
//again and left behind by any that does not, so it is drawn with the rest
void BandRender_Text(int x, int y, const char* str, int len, uint16_t color, uint16_t bg, int size);

//Forgets what the display holds, so every strip goes out on the next frame. For anything drawn
//straight to the display beside the strips, the debug header say, that is gone again
void BandRender_Invalidate(void);

//true when the rows y to y + h - 1 miss the strip that is open, so a caller with a lot to draw
//(a board of blocks) can pass over what is not in it without asking each drawing call
bool BandRender_Misses(int y, int h);

#endif
