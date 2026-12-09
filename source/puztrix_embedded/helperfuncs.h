#ifndef helperfuncs_h
#define helperfuncs_h

#include <stdint.h>
//for PLATFORM_FAST_CODE, which marks the calls that run once for every pixel
#include "Platform.h"
//WINDOW_HEIGHT and TileHeight, for PAINT_ROWS
#include "defines.h"

void preloadImages(void);
uint8_t currentSkin(void);
void fillScreen(uint16_t color);
PLATFORM_FAST_CODE void fillRect(int x, int y, int w, int h, uint16_t color);
void drawRect(int x, int y, int w, int h, uint16_t color);
//the background and then everything draw puts over it, a strip at a time where drawing goes
//straight to the display; draw has to do nothing but draw, see PaintScreen in helperfuncs.cpp
void PaintScreen(void (*draw)(void));
//The rows PaintScreenCells paints the screen in. They line up with the board's rows, so that a block
//standing still lies in a single one of them and is painted in one piece: a block split over two
//rows goes out a half at a time, with a card read between the halves, and the display shows it
//torn in the meantime (a block blinking before it goes, the board after a retry). Row 0 is what is
//above the board's grid, PAINT_ROW_ORIGIN pixels, and every row after it is a tile high; the last
//one is cut off by the bottom of the screen
#define PAINT_ROW_HEIGHT TileHeight
#define PAINT_ROW_ORIGIN (Yoffset % PAINT_ROW_HEIGHT)
#define PAINT_ROWS (1 + (WINDOW_HEIGHT - PAINT_ROW_ORIGIN + PAINT_ROW_HEIGHT - 1) / PAINT_ROW_HEIGHT)
//the first screen row of paint row r, and the one after its last
static inline int PaintRowTop(int r)
{
    return (r == 0) ? 0 : PAINT_ROW_ORIGIN + (r - 1) * PAINT_ROW_HEIGHT;
}
static inline int PaintRowBottom(int r)
{
    const int b = PAINT_ROW_ORIGIN + r * PAINT_ROW_HEIGHT;
    return (b < WINDOW_HEIGHT) ? b : WINDOW_HEIGHT;
}
//the paint row screen row y is in
static inline int PaintRowOf(int y)
{
    return (y < PAINT_ROW_ORIGIN) ? 0 : 1 + (y - PAINT_ROW_ORIGIN) / PAINT_ROW_HEIGHT;
}
//The columns, the same way across: column 0 is what is left of the board's grid, and every column
//after it is a tile wide, so that a paint cell is a cell of the board
#define PAINT_COL_WIDTH TileWidth
#define PAINT_COL_ORIGIN (Xoffset % PAINT_COL_WIDTH)
#define PAINT_COLS (1 + (WINDOW_WIDTH - PAINT_COL_ORIGIN + PAINT_COL_WIDTH - 1) / PAINT_COL_WIDTH)
#define PAINT_CELLS (PAINT_ROWS * PAINT_COLS)
static inline int PaintColLeft(int c)
{
    return (c == 0) ? 0 : PAINT_COL_ORIGIN + (c - 1) * PAINT_COL_WIDTH;
}
static inline int PaintColRight(int c)
{
    const int b = PAINT_COL_ORIGIN + c * PAINT_COL_WIDTH;
    return (b < WINDOW_WIDTH) ? b : WINDOW_WIDTH;
}
static inline int PaintColOf(int x)
{
    return (x < PAINT_COL_ORIGIN) ? 0 : 1 + (x - PAINT_COL_ORIGIN) / PAINT_COL_WIDTH;
}
//PaintScreen only when draw is not what was painted last or state, anything that says what draw
//would show (the selected row of a menu, say), has changed. Where the display keeps what it was
//sent, a frame that would come out the same is then not painted at all
void PaintScreenWhen(void (*draw)(void), uint32_t state);
//The same a cell at a time: cells holds a value for every cell of the paint grid, row by row, that
//changes when what is in that cell does, and only the cells whose value changed are painted again.
//covered, when given, says which cells draw covers completely, which are then painted without
//the background under them (see BandRender_BeginBare)
void PaintScreenCells(void (*draw)(void), const uint32_t* cells, bool (*covered)(int r, int c));
//an array of PAINT_CELLS values to put a screen's cells together in, shared by the screens
uint32_t* PaintWorkCells(void);
//the next paint is a whole one, for when something else has drawn on the display (the debug header)
void PaintInvalidate(void);
//true while a strip is open that rows y to y + h - 1 are not in, see BandRender_Misses
bool OffStrip(int y, int h);
//true while a part of the screen is painted that the rectangle x, y, w, h lies wholly outside of
bool OffPaint(int x, int y, int w, int h);
void printText(int16_t x, int16_t y, const char* str, uint16_t color, uint16_t bg, uint8_t size);
PLATFORM_FAST_CODE void drawImagePart(int x, int y, int sx, int sy, int w, int h, const uint8_t* data, int dataWidth);
//The same, leaving out the COLOR_TRANSPARENT pixels when transparent is set (a one bit picture
//leaves out what its mask clears). A picture on the card ends up here too, nothing on the card is
//run length encoded; see cardimages.h
PLATFORM_FAST_CODE void drawImagePart(int x, int y, int sx, int sy, int w, int h, const uint8_t* data, int dataWidth, bool transparent);
void drawImage(int x, int y, int w, int h, const uint8_t* data);
void drawImageTransparent(int x, int y, int w, int h, const uint8_t* data);
PLATFORM_FAST_CODE void drawImageRLEPart(int x, int y, int sx, int sy, int w, int h, const uint8_t* data, int dataWidth, int dataHeight, bool transparent);
void drawImageRLE(int x, int y, int w, int h, const uint8_t* data);
void drawImageRLETransparent(int x, int y, int w, int h, const uint8_t* data);
void drawBackgroundPart(int x, int y, int w, int h);
void tftPrint(int16_t x, int16_t y, const char* str, uint16_t len, uint16_t color, uint16_t bg, uint8_t size);
#endif
