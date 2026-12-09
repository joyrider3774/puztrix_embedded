#include <stdint.h>
#include <string.h>
#include "commonvars.h"
//the art read from a card, where a card build gets its rows from
#include "cardimages.h"
#include "helperfuncs.h"
//the strips a screen is put together in where drawing goes straight to the display
#include "bandrender.h"
//the one bit pictures of the black & white skin
#include "onebitimage.h"

//While a part of the screen is painted without the strips (see PaintScreenCells), the rows it
//covers. The drawing calls keep to them, so a big picture is not drawn whole again for every row
//that changed under it
static int paintClipTop = 0, paintClipBottom = -1;
//and the columns in them that changed, for OffPaint: what lies outside them need not be drawn
static int paintClipLeft = 0, paintClipRight = WINDOW_WIDTH - 1;

//Cuts a part y..y+h-1 drawn from source row sy to the rows being painted. False when none of it is
static inline bool ClipToPaintRows(int& y, int& sy, int& h)
{
    if (paintClipBottom < paintClipTop)
        return true;
    if (y < paintClipTop)
    {
        const int d = paintClipTop - y;
        y += d;
        sy += d;
        h -= d;
    }
    if (y + h - 1 > paintClipBottom)
        h = paintClipBottom - y + 1;
    return h > 0;
}

#if SCREENBUFFER == 0
//Where every row of a whole screen background starts in its encoded form, and how many pixels of
//the control there belong to the rows above it.
//
//Without a screen buffer only the places that changed are drawn again, each with its own call, and
//every one of those would otherwise find its first row by walking the image from the start: the
//piece at the bottom of the between stage screen is over 1500 controls in, and a frame that paints
//eight or nine places walks several thousand of them for nothing. It is written down once per
//background instead. Only a whole screen one is worth it, sprites are small and start near the top
static uint16_t rleRowOffset[WINDOW_HEIGHT];
static uint8_t rleRowUsed[WINDOW_HEIGHT];
static const uint8_t* rleIndexed = NULL;

//an encoded image is at most three bytes per pixel (a run of one every time), so the offsets of a
//whole screen stay inside a uint16_t, and a control covers at most WINDOW_WIDTH pixels
static_assert(WINDOW_WIDTH * WINDOW_HEIGHT * 3 <= 65535, "the row offsets do not fit in a uint16_t");
static_assert(WINDOW_WIDTH <= 255, "the pixels of a control do not fit in a uint8_t");

static void IndexRLERows(const uint8_t* image)
{
    const uint8_t* data = image;
    uint32_t pixel = 0;
    int16_t row = 0;
    while (row < WINDOW_HEIGHT)
    {
        const uint8_t control = PLATFORM_READ_BYTE(data);
        const uint32_t count = (uint32_t)(control & 0x7F) + 1;
        //every row that starts inside this control
        while ((row < WINDOW_HEIGHT) && ((uint32_t)row * WINDOW_WIDTH < pixel + count))
        {
            rleRowOffset[row] = (uint16_t)(data - image);
            rleRowUsed[row] = (uint8_t)((uint32_t)row * WINDOW_WIDTH - pixel);
            row++;
        }
        pixel += count;
        data += (control & 0x80) ? 3 : 1 + count * 2;
    }
    rleIndexed = image;
}
#endif

//A row of an image on its way to the display. Where flash is plain memory an evenly placed
//row is handed over where it lies, otherwise it is copied into the scratch row first. A 16
//bit read needs an even address, a core like the Cortex-M0+ faults on an odd one
static inline const uint16_t* ImageRow(const void* src, uint16_t* scratch, int count)
{
#if PLATFORM_DIRECT_FLASH
    if (((uintptr_t)src & 1) == 0)
        return (const uint16_t*)src;
#endif
    PLATFORM_READ_BYTES((uint8_t*)scratch, src, count * sizeof(uint16_t));
    return scratch;
}

//A card build has no art in flash at all: the pictures come off the card while the game runs,
//every skin of them, see cardimages.h. So none of the generated headers are part of it
#if !CARDIMAGES
//only the skin FORCESKIN picks is part of the build (a 1 bpp buffer takes the black & white one
//unless the build asks for another)
#if FORCESKIN == skinDefault
#include "images/default/background_RLE565.h"
#include "images/default/blocks_RGB565_LE.h"
#include "images/default/floor_RLE565.h"
#include "images/default/gameovertext_RLE565.h"
#include "images/default/leveldonekader_RLE565.h"
#include "images/default/leveldonetext_RLE565.h"
#include "images/default/levelpackdonetext_RLE565.h"
#include "images/default/puztrixtext_RLE565.h"
#include "images/default/titlekader_RLE565.h"
#include "images/default/willemssofttext_RLE565.h"
#endif

#if FORCESKIN == skinBlackWhite
#include "images/black_white/background_RLE565.h"
#include "images/black_white/blocks_RGB565_LE.h"
#include "images/black_white/floor_RLE565.h"
#include "images/black_white/gameovertext_RLE565.h"
#include "images/black_white/leveldonekader_RLE565.h"
#include "images/black_white/leveldonetext_RLE565.h"
#include "images/black_white/levelpackdonetext_RLE565.h"
#include "images/black_white/puztrixtext_RLE565.h"
#include "images/black_white/titlekader_RLE565.h"
#include "images/black_white/willemssofttext_RLE565.h"
#endif

//the game draws the images with the sizes in defines.h, a skin has to keep to them
#if FORCESKIN == skinDefault
#define SKIN_IMAGE(name) default_##name
#else
#define SKIN_IMAGE(name) black_white_##name
#endif
static_assert((SKIN_IMAGE(background_width) == fullScreenWidth) && (SKIN_IMAGE(background_width) == fullScreenHeight),
			  "a full screen image of the skin is not 128x128");

static_assert((SKIN_IMAGE(gameovertext_width) == gameovertextwidth) && (SKIN_IMAGE(gameovertext_height) == gameovertextheight) &&
              (SKIN_IMAGE(leveldonekader_width) == leveldonekaderwidth) && (SKIN_IMAGE(leveldonekader_height) == leveldonekaderheight) &&
              (SKIN_IMAGE(leveldonetext_width) == leveldonetextwidth) && (SKIN_IMAGE(leveldonetext_height) == leveldonetextheight) &&
              (SKIN_IMAGE(levelpackdonetext_width) == levelpackdonetextwidth) && (SKIN_IMAGE(levelpackdonetext_height) == levelpackdonetextheight) &&
              (SKIN_IMAGE(puztrixtext_width) == puztrixtextwidth) && (SKIN_IMAGE(puztrixtext_height) == puztrixtextheight) &&
              (SKIN_IMAGE(titlekader_width) == titlekaderwidth) && (SKIN_IMAGE(titlekader_height) == titlekaderheight) &&
              (SKIN_IMAGE(willemssofttext_width) == willemssofttextwidth) && (SKIN_IMAGE(willemssofttext_height) == willemssofttextheight),
			  "an other image of the skin does not have the size in defines.h");
static_assert((SKIN_IMAGE(floor_width) == TileWidth) && (SKIN_IMAGE(floor_height) == TileHeight),
			  "the floor image of the skin is not 10x10");              
static_assert((SKIN_IMAGE(blocks_width) == TileWidth) && (SKIN_IMAGE(blocks_height) == TileHeight * 5),
			  "the player image of the skin is not 5 tiles of 10 x 10");
#endif


//The skin in use. A flash build has the one FORCESKIN put in it and no other; a card build has
//every skin on the card and this is whichever of them is being shown, see CardImages_UseSkin
uint8_t currentSkin(void)
{
#if CARDIMAGES
    return CardImages_Skin();
#else
    return FORCESKIN;
#endif
}

void preloadImages(void)
{
#if CARDIMAGES
    //There is no skin option in the game, so a card build shows the skin FORCESKIN names as a
    //flash build would, only read off the card. The card holds every skin, so any of them can
    //be picked here
    if (CardImages_Skin() != FORCESKIN)
        CardImages_UseSkin(FORCESKIN);
#endif
    switch(currentSkin())
    {
#if CARDIMAGES || (FORCESKIN == skinDefault)
        case skinDefault:
            ColorBackground = SCREEN.color565(253,170,0);
            ColorForeground = SCREEN.color565(200,20,0);
            break;
#endif
#if CARDIMAGES || (FORCESKIN == skinBlackWhite)
        case skinBlackWhite:
            ColorBackground = SCREEN.color565(255,255,255);
            ColorForeground = SCREEN.color565(0,0,0);
            break;
#endif
    }
#if CARDIMAGES
    //Every picture comes off the card, by the numbers tools/mkcard.py generated into cardindex.h
    IMGBackground = CardImages_Get(CARD_IMG_BACKGROUND);
    IMGBlocks = CardImages_Get(CARD_IMG_BLOCKS);
    IMGFloor = CardImages_Get(CARD_IMG_FLOOR);
    IMGGameOverText = CardImages_Get(CARD_IMG_GAMEOVERTEXT);
    IMGLevelDoneKader = CardImages_Get(CARD_IMG_LEVELDONEKADER);
    IMGLevelDoneText = CardImages_Get(CARD_IMG_LEVELDONETEXT);
    IMGLevelpackDoneText = CardImages_Get(CARD_IMG_LEVELPACKDONETEXT);
    IMGPuztrixText = CardImages_Get(CARD_IMG_PUZTRIXTEXT);
    IMGTitlescreenKader = CardImages_Get(CARD_IMG_TITLEKADER);
    IMGWillemsSoftText = CardImages_Get(CARD_IMG_WILLEMSSOFTTEXT);
#else
    IMGBackground = SKIN_IMAGE(background_rle);
    IMGBlocks = SKIN_IMAGE(blocks_data);
    IMGFloor = SKIN_IMAGE(floor_rle);
    IMGGameOverText = SKIN_IMAGE(gameovertext_rle);
    IMGLevelDoneKader = SKIN_IMAGE(leveldonekader_rle);
    IMGLevelDoneText = SKIN_IMAGE(leveldonetext_rle);
    IMGLevelpackDoneText = SKIN_IMAGE(levelpackdonetext_rle);
    IMGPuztrixText = SKIN_IMAGE(puztrixtext_rle);
    IMGTitlescreenKader = SKIN_IMAGE(titlekader_rle);
    IMGWillemsSoftText = SKIN_IMAGE(willemssofttext_rle);
#endif
}

void fillScreen(uint16_t color)
{
    GFX.fillRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, color);
}

void fillRect(int x, int y, int w, int h, uint16_t color)
{
    int sy = 0;
    if (!ClipToPaintRows(y, sy, h))
        return;
#if SCREENBUFFER == 0
    //into the strip being put together, when there is one. See bandrender.h
    if (BandRender_Drawing())
    {
        BandRender_Fill(x, y, w, h, color);
        return;
    }
#endif
    GFX.fillRect(x, y, w, h, color);
}

//Paints the whole screen: the background, then whatever draw puts over it. Where drawing goes
//straight to the display (SCREENBUFFER 0) that would show the background alone for a moment
//under everything drawn on it, which is the flicker the CHGame had. There the screen is put
//together a strip at a time in memory instead and every strip sent whole, so draw is called once
//for every strip and has to do nothing but draw. See bandrender.h
void PaintScreen(void (*draw)(void))
{
    if (BandRender_Begin(IMGBackground, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT))
    {
        while (BandRender_Next())
            draw();
        return;
    }
    drawImageRLE(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, IMGBackground);
    draw();
}

//What was painted last: by which draw, and with what in it. Only kept where the display holds
//what was sent to it until it is sent something else: drawing straight to it with no page of its
//own (SCREENBUFFER 0 and not PLATFORM_OFFSCREEN_DRAW, the CHGame and the Gamebuino META), or a
//page that starts as a copy of the display (PLATFORM_KEEPS_FRAME, the GBA). There a frame that
//would come out the same need not be painted at all, and painting the whole screen is most of a
//frame: in a card build every strip of background is a read off the card, which held the CHGame
//at 9 frames a second with nothing moving, and the GBA at 5 decoding it out of the cartridge.
//Everywhere else the screen is painted every frame as it always was
#define PAINT_SKIPS (((SCREENBUFFER == 0) && !PLATFORM_OFFSCREEN_DRAW) || PLATFORM_KEEPS_FRAME)

static void (*paintedDraw)(void) = NULL;
static uint32_t paintedState = 0;
static uint32_t paintedCells[PAINT_CELLS];

void PaintInvalidate(void)
{
    paintedDraw = NULL;
    BandRender_Invalidate();
}

void PaintScreenWhen(void (*draw)(void), uint32_t state)
{
#if PAINT_SKIPS
    if ((draw == paintedDraw) && (state == paintedState))
        return;
    paintedDraw = draw;
    paintedState = state;
#else
    (void)state;
#endif
    PaintScreen(draw);
}

//The cell values a screen puts together for PaintScreenCells, one array for every screen that does:
//only one screen is shown at a time, and the CHGame has no RAM to spare for one each
uint32_t* PaintWorkCells(void)
{
    static uint32_t work[PAINT_CELLS];
    return work;
}

void PaintScreenCells(void (*draw)(void), const uint32_t* cells, bool (*covered)(int r, int c))
{
#if PAINT_SKIPS
    if (!BandRender_Ready())
    {
        //A screen that was not the last one painted is painted whole. After that every row with a
        //changed cell: the background under the runs of changed cells (not under a cell the
        //drawing covers anyway), then the drawing, once for the row and kept to it (see OffStrip).
        //What it draws in the row beyond the changed cells is drawn over what is there already,
        //which is the same thing, so that costs a little time and nothing else
        if (draw != paintedDraw)
        {
            paintedDraw = draw;
            memcpy(paintedCells, cells, sizeof(paintedCells));
            PaintScreen(draw);
            return;
        }
        for (int r = 0; r < PAINT_ROWS; r++)
        {
            const int y = PaintRowTop(r), h = PaintRowBottom(r) - y;
            bool any = false;
            int left = WINDOW_WIDTH, right = -1;
            for (int c = 0; c < PAINT_COLS; c++)
            {
                if (cells[r * PAINT_COLS + c] == paintedCells[r * PAINT_COLS + c])
                    continue;
                any = true;
                if (PaintColLeft(c) < left)
                    left = PaintColLeft(c);
                if (PaintColRight(c) - 1 > right)
                    right = PaintColRight(c) - 1;
                if (!(covered && covered(r, c)))
                {
                    //the run of changed cells that need their background, painted in one piece
                    int e = c + 1;
                    while ((e < PAINT_COLS) && (cells[r * PAINT_COLS + e] != paintedCells[r * PAINT_COLS + e]) &&
                           !(covered && covered(r, e)))
                        e++;
                    const int x = PaintColLeft(c), w = PaintColRight(e - 1) - x;
                    drawImageRLEPart(x, y, x, y, w, h, IMGBackground, WINDOW_WIDTH, WINDOW_HEIGHT, false);
                    c = e - 1;
                }
            }
            if (!any || (h <= 0))
                continue;
            paintClipTop = y;
            paintClipBottom = y + h - 1;
            paintClipLeft = left;
            paintClipRight = right;
            draw();
            paintClipBottom = -1;
            paintClipLeft = 0;
            paintClipRight = WINDOW_WIDTH - 1;
        }
        memcpy(paintedCells, cells, sizeof(paintedCells));
        return;
    }
    //a screen that was not the last one painted is painted whole, a cell run at a time as below
    if (draw != paintedDraw)
    {
        paintedDraw = draw;
        for (int i = 0; i < PAINT_CELLS; i++)
            paintedCells[i] = ~cells[i];
    }
    //Every run of changed cells along a row, and nothing else. A run the drawing covers completely
    //is begun bare, without the background (see BandRender_BeginBare): on the board that is every
    //cell inside the walls, so a block that changes there is painted from what is already in RAM,
    //and two that change together (one above the other, blinking before they go) go out together
    //rather than a background read off the card apart
    for (int r = 0; r < PAINT_ROWS; r++)
    {
        const int y = PaintRowTop(r), h = PaintRowBottom(r) - y;
        int c = 0;
        while (c < PAINT_COLS)
        {
            if (cells[r * PAINT_COLS + c] == paintedCells[r * PAINT_COLS + c])
            {
                c++;
                continue;
            }
            const bool bare = covered && covered(r, c);
            int e = c + 1;
            while ((e < PAINT_COLS) && (cells[r * PAINT_COLS + e] != paintedCells[r * PAINT_COLS + e]) &&
                   ((covered && covered(r, e)) == bare))
                e++;
            const int x = PaintColLeft(c), w = PaintColRight(e - 1) - x;
            if (bare ? BandRender_BeginBare((int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h)
                     : BandRender_Begin(IMGBackground, (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h))
                while (BandRender_Next())
                    draw();
            c = e;
        }
    }
    memcpy(paintedCells, cells, sizeof(paintedCells));
#else
    (void)cells;
    (void)covered;
    PaintScreen(draw);
#endif
}

//See BandRender_Misses: true while a strip is being put together and rows y to y + h - 1 are not in it,
//or while a row is painted without the strips (see PaintScreenCells) and they are not in that
bool OffStrip(int y, int h)
{
#if PAINT_SKIPS
    if ((paintClipBottom >= paintClipTop) && ((y + h <= paintClipTop) || (y > paintClipBottom)))
        return true;
#endif
#if SCREENBUFFER == 0
    return BandRender_Misses(y, h);
#else
    (void)y;
    (void)h;
    return false;
#endif
}

//OffStrip for a rectangle: true when x, y, w, h is wholly outside what is being painted, the rows
//and the columns of the strip that is open or of the part painted without the strips
bool OffPaint(int x, int y, int w, int h)
{
    if (OffStrip(y, h))
        return true;
#if PAINT_SKIPS
    if ((paintClipBottom >= paintClipTop) && ((x + w <= paintClipLeft) || (x > paintClipRight)))
        return true;
#endif
#if SCREENBUFFER == 0
    if (BandRender_Drawing() &&
        ((x + w <= BandRender_StripX()) || (x >= BandRender_StripX() + BandRender_StripW())))
        return true;
#endif
    return false;
}

void drawRect(int x, int y, int w, int h, uint16_t color)
{
    GFX.drawRect(x, y, w, h, color);
}

//multi line text in the 6x8 GLCD font, a cell of 6x8 per character with the background only
//painted when it differs from the text colour, 6 pixels per char and 9 per line
void printText(int16_t x, int16_t y, const char* str, uint16_t color, uint16_t bg, uint8_t size)
{
	int16_t cursorX = x;
	int16_t cursorY = y;
	if (!str)
		return;
#if SCREENBUFFER == 0
    //into the strip being put together, when there is one. See bandrender.h
    if (BandRender_Drawing())
    {
        BandRender_Text(x, y, str, (int)strlen(str), color, bg, size);
        return;
    }
#endif
#if LOVYANGFX
	//LovyanGFX's drawChar that takes the colours hands them to the font the other way
	//round, set them as the text colour instead. Its default font is the same 6x8 GLCD
	//font and a background equal to the text colour is left out here as well
	GFX.setTextColor(color, bg);
	GFX.setTextSize(size);
#endif
#if SCREENBUFFER == 0
	//Straight to the display every character would be a write transaction of its own, and
	//the chip select sits on the I/O expander: that is I2C traffic per character. One
	//transaction for the whole text instead. Into a buffer nothing is sent, so nothing to do
	SCREEN.startWrite();
#endif
	while (*str)
	{
		if (*str == '\n')
		{
			cursorY += 9 * size;
			cursorX = x;
			str++;
			continue;
		}
#if LOVYANGFX
		GFX.drawChar((uint8_t)*str, cursorX, cursorY);
#else
		GFX.drawChar(cursorX, cursorY, *str, color, bg, size);
#endif
		cursorX += 6 * size;
		str++;
	}
#if SCREENBUFFER == 0
	SCREEN.endWrite();
#endif
}

//Draws the w x h part at sx,sy of a raw RGB565 little endian image that is dataWidth pixels
//wide, at x,y on the screen and clipped to it. Every visible row comes out of flash in one
//copy: LovyanGFX reads image data through plain pointers, but PROGMEM on the ESP8266 is flash
//that only takes 32 bit reads, so the rows are read here with PLATFORM_READ_BYTES.
//With transparent set the COLOR_TRANSPARENT pixels are left out
//the plain call is the keyed one with nothing left out
void drawImagePart(int x, int y, int sx, int sy, int w, int h, const uint8_t* data, int dataWidth)
{
    drawImagePart(x, y, sx, sy, w, h, data, dataWidth, false);
}

void drawImagePart(int x, int y, int sx, int sy, int w, int h, const uint8_t* data, int dataWidth, bool transparent)
{
    if (!data || !ClipToPaintRows(y, sy, h))
        return;
#if ONEBITIMAGES
#if SCREENBUFFER == 0
    //into the strip being put together, when there is one. See bandrender.h
    if (BandRender_Drawing())
    {
        BandRender_ImageOneBit(x, y, sx, sy, w, h, data, transparent);
        return;
    }
#endif
    //the skin's pictures carry their own width, the one passed in is the RGB565 path's
    (void)dataWidth;
    drawImageOneBitPart(x, y, sx, sy, w, h, data, transparent);
}
#else
#if SCREENBUFFER == 0
    //into the strip being put together, when there is one. See bandrender.h
    if (BandRender_Drawing())
    {
        #if CARDIMAGES
        BandRender_ImageCard(x, y, sx, sy, w, h, data, transparent);
#else
        BandRender_Image(x, y, sx, sy, w, h, data, dataWidth, transparent);
#endif
        return;
    }
#endif
    //the columns and rows of the part that are on screen
    const int c0 = (x < 0) ? -x : 0;
    const int c1 = (x + w > WINDOW_WIDTH) ? WINDOW_WIDTH - x : w;
    const int r0 = (y < 0) ? -y : 0;
    const int r1 = (y + h > WINDOW_HEIGHT) ? WINDOW_HEIGHT - y : h;
    if ((c0 >= c1) || (r0 >= r1))
        return;
    const int cols = c1 - c0;
    const int dx = x + c0;
    //little endian RGB565 like every device, so the bytes can be copied straight into it
    uint16_t row[WINDOW_WIDTH];
#if SCREENBUFFER
    void* buffer = SCREENBUFFER_PIXELS();
    if (!buffer)
        return;
    for (int r = r0; r < r1; r++)
    {
        const int dy = y + r;
#if CARDIMAGES
        //no flash array to index: the row comes from the arena or off the card, see cardimages.h.
        //A read that does not come leaves the row black rather than whatever was in the scratch
        if (!CardImages_Row(data, sx + c0, sy + r, cols, row))
            memset(row, 0, (size_t)cols * sizeof(uint16_t));
#else
        PLATFORM_READ_BYTES((uint8_t*)row, data + ((sy + r) * dataWidth + sx + c0) * sizeof(uint16_t), cols * sizeof(uint16_t));
#endif
  #if SCREENBUFFER == 16
        uint16_t* d = &((uint16_t*)buffer)[dy * WINDOW_WIDTH + dx];
        //a 16 bpp sprite keeps its pixels byte swapped
        for (int c = 0; c < cols; c++)
            if (!transparent || (row[c] != COLOR_TRANSPARENT))
                d[c] = (uint16_t)((row[c] >> 8) | (row[c] << 8));
  #elif SCREENBUFFER == 8
        uint8_t* d = &((uint8_t*)buffer)[dy * WINDOW_WIDTH + dx];
        //RGB332, the same conversion SetBufferPixel does
        for (int c = 0; c < cols; c++)
            if (!transparent || (row[c] != COLOR_TRANSPARENT))
                d[c] = ToBuffer332(row[c], (int16_t)(dx + c), (int16_t)dy);
  #else
        for (int c = 0; c < cols; c++)
            if (!transparent || (row[c] != COLOR_TRANSPARENT))
                SetBufferBit((uint8_t*)buffer, dx + c, dy, row[c]);
  #endif
    }
#else
#if CARDIMAGES
    //THE BUS RULE: where the card shares the display's bus, reading it takes the bus over - the
    //panel is deselected and the SPI is set up for the card, see Platform_CardRead. So a row is
    //fetched with nothing of the display's open, and only then sent, in a transaction of its own.
    //A window around the whole part cannot survive a card read in the middle of filling it: that
    //drew one row and then put the rest wherever the panel had been left pointing
    for (int r = r0; r < r1; r++)
    {
        if (!CardImages_Row(data, sx + c0, sy + r, cols, row))
            memset(row, 0, (size_t)cols * sizeof(uint16_t));
        if (!transparent)
        {
            SCREEN.startWrite();
  #if LOVYANGFX
            SCREEN.setAddrWindow(dx, y + r, cols, 1);
            //true: the values are plain RGB565, the library puts them in display order
            SCREEN.writePixels(row, cols, true);
  #else
            GFX.pushImage(dx, y + r, cols, 1, row);
  #endif
            SCREEN.endWrite();
            continue;
        }
        //the runs of pixels between the transparent ones, each sent on its own: what is left out
        //has to keep what the display already shows
        int c = 0;
        while (c < cols)
        {
            while ((c < cols) && (row[c] == COLOR_TRANSPARENT))
                c++;
            const int start = c;
            while ((c < cols) && (row[c] != COLOR_TRANSPARENT))
                c++;
            if (c == start)
                continue;
            SCREEN.startWrite();
  #if LOVYANGFX
            SCREEN.setAddrWindow(dx + start, y + r, c - start, 1);
            SCREEN.writePixels(row + start, c - start, true);
  #else
            GFX.pushImage(dx + start, y + r, c - start, 1, row + start);
  #endif
            SCREEN.endWrite();
        }
    }
#else
    if (transparent)
    {
        //the runs of pixels between the transparent ones, each sent on its own: what is left out
        //has to keep what the display already shows
        SCREEN.startWrite();
        for (int r = r0; r < r1; r++)
        {
            const uint16_t* prow = ImageRow(data + ((sy + r) * dataWidth + sx + c0) * sizeof(uint16_t), row, cols);
            int c = 0;
            while (c < cols)
            {
                while ((c < cols) && (prow[c] == COLOR_TRANSPARENT))
                    c++;
                const int start = c;
                while ((c < cols) && (prow[c] != COLOR_TRANSPARENT))
                    c++;
                if (c == start)
                    continue;
  #if LOVYANGFX
                SCREEN.setAddrWindow(dx + start, y + r, c - start, 1);
                SCREEN.writePixels(prow + start, c - start, true);
  #else
                GFX.pushImage(dx + start, y + r, c - start, 1, prow + start);
  #endif
            }
        }
        SCREEN.endWrite();
        return;
    }
    //straight to the display. The chip select sits on the I/O expander, every write
    //transaction costs I2C traffic, so all the rows go out in one
    SCREEN.startWrite();
  #if LOVYANGFX
    //one window for the whole part, filled a row at a time
    SCREEN.setAddrWindow(dx, y + r0, cols, r1 - r0);
  #endif
    for (int r = r0; r < r1; r++)
    {
        const uint16_t* prow = ImageRow(data + ((sy + r) * dataWidth + sx + c0) * sizeof(uint16_t), row, cols);
  #if LOVYANGFX
        //true: the values are plain RGB565, the library puts them in display order
        SCREEN.writePixels(prow, cols, true);
  #else
        GFX.pushImage(dx, y + r, cols, 1, prow);
  #endif
    }
    SCREEN.endWrite();
#endif
#endif
}
#endif

void drawImage(int x, int y, int w, int h, const uint8_t* data)
{
    drawImagePart(x, y, 0, 0, w, h, data, w);
}

void drawImageTransparent(int x, int y, int w, int h, const uint8_t* data)
{
    drawImagePart(x, y, 0, 0, w, h, data, w, true);
}

//Draws the w x h part at sx,sy of a run length encoded RGB565 image made by tools/png2rle565.py
//that is dataWidth x dataHeight, at x,y on the screen and clipped to it. A control byte with the
//top bit set is a run of (c & 0x7F) + 1 times the pixel after it, otherwise c + 1 literal pixels
//follow. The image can only be read from its start, so it is decoded up to the last row of the
//part and only the pixels of the part are drawn. With transparent set its COLOR_TRANSPARENT pixels
//are skipped. The data is read with PLATFORM_READ_BYTE and PLATFORM_READ_BYTES: LovyanGFX reads
//image data through plain pointers, but PROGMEM on the ESP8266 is flash that only takes 32 bit reads
void drawImageRLEPart(int x, int y, int sx, int sy, int w, int h, const uint8_t* data, int dataWidth, int dataHeight, bool transparent)
{
    if (!data || (w <= 0) || !ClipToPaintRows(y, sy, h))
        return;
#if CARDIMAGES
    //Nothing on the card is run length encoded: a card read is by offset and the game wants a row
    //or a strip out of the middle of a picture, which only unpacked pixels allow. So the pictures
    //the flash build packs are plain ones here and this is the plain draw
    (void)dataWidth;
    (void)dataHeight;
    drawImagePart(x, y, sx, sy, w, h, data, 0, transparent);
    return;
#endif
#if ONEBITIMAGES
    //the skin's pictures carry their own size, the ones passed in are the RGB565 path's
#if SCREENBUFFER == 0
    //into the strip being put together, when there is one. See bandrender.h
    if (BandRender_Drawing())
    {
        BandRender_ImageOneBit(x, y, sx, sy, w, h, data, transparent);
        return;
    }
#endif
    (void)dataWidth;
    (void)dataHeight;
    drawImageOneBitPart(x, y, sx, sy, w, h, data, transparent);
}
#else
#if SCREENBUFFER == 0
    //into the strip being put together, when there is one. See bandrender.h
    if (BandRender_Drawing())
    {
        BandRender_ImageRLE(x, y, sx, sy, w, h, data, dataWidth, dataHeight, transparent);
        return;
    }
#endif
    //where the image's top left corner lands on the screen
    const int ox = x - sx;
    const int oy = y - sy;
    //the columns and rows of the image that are drawn: the part, cut to the image and the screen
    int c0 = sx, c1 = sx + w, r0 = sy, r1 = sy + h;
    if (c0 < 0) c0 = 0;
    if (r0 < 0) r0 = 0;
    if (c1 > dataWidth) c1 = dataWidth;
    if (r1 > dataHeight) r1 = dataHeight;
    if (c0 < -ox) c0 = -ox;
    if (r0 < -oy) r0 = -oy;
    if (c1 > WINDOW_WIDTH - ox) c1 = WINDOW_WIDTH - ox;
    if (r1 > WINDOW_HEIGHT - oy) r1 = WINDOW_HEIGHT - oy;
    if ((c0 >= c1) || (r0 >= r1))
        return;
#if SCREENBUFFER
    void* dst = SCREENBUFFER_PIXELS();
    if (!dst)
        return;
#else
    //the chip select sits on the I/O expander, so the whole part goes out in one transaction
    //and, without transparency, one window. LovyanGFX's pushBlock and pushPixels open one of
    //their own per call, there the write variants are used inside this one
    SCREEN.startWrite();
    if (!transparent)
        SCREEN.setAddrWindow(ox + c0, oy + r0, c1 - c0, r1 - r0);
#endif
    //a control covers at most 128 pixels
    uint16_t pixels[128];
    uint32_t left = (uint32_t)dataWidth * dataHeight;
    int cx = 0, cy = 0;
#if SCREENBUFFER == 0
    //a whole screen background starts at the row that is wanted instead of at its own start
    if ((dataWidth == WINDOW_WIDTH) && (dataHeight == WINDOW_HEIGHT) && (r0 > 0))
    {
        if (rleIndexed != data)
            IndexRLERows(data);
        //the control the row starts in, which the rows above it have already taken part of
        const uint32_t start = (uint32_t)r0 * WINDOW_WIDTH - rleRowUsed[r0];
        data += rleRowOffset[r0];
        left -= start;
        cx = (int)(start % (uint32_t)dataWidth);
        cy = (int)(start / (uint32_t)dataWidth);
    }
#endif
    //decoding stops after the last row of the part
    while ((left > 0) && (cy < r1))
    {
        uint8_t control = PLATFORM_READ_BYTE(data++);
        uint16_t count = (control & 0x7F) + 1;
        if (count > left)
            count = (uint16_t)left;
        const bool run = (control & 0x80) != 0;
        uint16_t color = 0;
        if (run)
        {
            color = PLATFORM_READ_BYTE(data) | (PLATFORM_READ_BYTE(data + 1) << 8);
            data += 2;
        }
        else
        {
            //pixels that all lie in rows above the part are only skipped, a control that
            //reaches into the part is read
            if ((uint32_t)(cy * dataWidth + cx + count - 1) / dataWidth >= (uint32_t)r0)
                PLATFORM_READ_BYTES((uint8_t*)pixels, data, count * sizeof(uint16_t));
            data += count * sizeof(uint16_t);
        }
        left -= count;
        //the pixels of the control a row at a time, only the part is drawn
        for (uint16_t done = 0; done < count; )
        {
            int n = dataWidth - cx;
            if (n > count - done)
                n = count - done;
            if ((cy >= r0) && (cy < r1))
            {
                const int a = (cx > c0) ? cx : c0;
                const int e = (cx + n < c1) ? cx + n : c1;
                if (a < e)
                {
                    const uint16_t* src = &pixels[done + (a - cx)];
#if SCREENBUFFER
                    const int sy2 = oy + cy;
                    for (int c = a; c < e; c++)
                    {
                        const uint16_t pixel = run ? color : src[c - a];
                        if (!transparent || (pixel != COLOR_TRANSPARENT))
                            SetBufferPixel(dst, ox + c, sy2, pixel);
                    }
#else
                    //without transparency the pixels fill the one window in order, with it every
                    //run of opaque pixels goes out in a window of its own
                    int c = a;
                    while (c < e)
                    {
                        int start = c;
                        if (transparent)
                        {
                            while ((c < e) && ((run ? color : src[c - a]) == COLOR_TRANSPARENT))
                                c++;
                            start = c;
                            while ((c < e) && ((run ? color : src[c - a]) != COLOR_TRANSPARENT))
                                c++;
                            if (start == c)
                                continue;
                            SCREEN.setAddrWindow(ox + start, oy + cy, c - start, 1);
                        }
                        else
                            c = e;
  #if LOVYANGFX
                        //a uint16_t colour is taken as plain RGB565, true: so are the pixels
                        if (run)
                            SCREEN.writeColor(color, c - start);
                        else
                            SCREEN.writePixels(&src[start - a], c - start, true);
  #else
                        if (run)
                            SCREEN.pushBlock(color, c - start);
                        else
                            SCREEN.pushPixels((uint16_t*)&src[start - a], c - start);
  #endif
                    }
#endif
                }
            }
            done += n;
            cx += n;
            if (cx == dataWidth)
            {
                cx = 0;
                cy++;
            }
        }
    }
#if !SCREENBUFFER
    SCREEN.endWrite();
#endif
}
#endif

void drawImageRLE(int x, int y, int w, int h, const uint8_t* data)
{
    drawImageRLEPart(x, y, 0, 0, w, h, data, w, h, false);
}

void drawImageRLETransparent(int x, int y, int w, int h, const uint8_t* data)
{
    drawImageRLEPart(x, y, 0, 0, w, h, data, w, h, true);
}

//multi line text straight to the screen. tft.drawChar already matches what the
//framebuffer version did per character, a 6x8 cell with the background only
//painted when it differs from the text colour, so only the line breaks are
//handled here. Advances match the old code, 6 pixels per char and 9 per line
void tftPrint(int16_t x, int16_t y, const char* str, uint16_t len, uint16_t color, uint16_t bg, uint8_t size)
{
	int16_t cursorX = x;
	int16_t cursorY = y;
	if (!str)
		return;
#if SCREENBUFFER == 0
    //into the strip being put together, when there is one. See bandrender.h
    if (BandRender_Drawing())
    {
        BandRender_Text(x, y, str, len, color, bg, size);
        return;
    }
#endif
#if LOVYANGFX
	//LovyanGFX's drawChar that takes the colours hands them to the font the other way
	//round, set them as the text colour instead. Its default font is the same 6x8 GLCD
	//font and a background equal to the text colour is left out here as well
	GFX.setTextColor(color, bg);
	GFX.setTextSize(size);
#endif
#if SCREENBUFFER == 0
	//Straight to the display every character would be a write transaction of its own, and
	//the chip select sits on the I/O expander: that is I2C traffic per character. One
	//transaction for the whole text instead. Into a buffer nothing is sent, so nothing to do
	SCREEN.startWrite();
#endif
    const char* start = str;
	while (*str && (str - start < len))
	{
		if (*str == '\n')
		{
			cursorY += 9 * size;
			cursorX = x;
			str++;
			continue;
		}
#if LOVYANGFX
		GFX.drawChar((uint8_t)*str, cursorX, cursorY);
#else
		GFX.drawChar(cursorX, cursorY, *str, color, bg, size);
#endif
		cursorX += 6 * size;
		str++;
	}
#if SCREENBUFFER == 0
	SCREEN.endWrite();
#endif
}
