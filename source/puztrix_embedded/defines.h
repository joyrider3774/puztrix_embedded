#ifndef defines_h
#define defines_h

//the device comes first: the display library and SCREENBUFFER are device settings, see
//PlatformESPboy.h / PlatformSDL.h
#include "PlatformDevice.h"

//1 = the art is read from a card while the game runs and none of it is in flash, see
//cardimages.h. It needs a device that can read one (PLATFORM_HAS_CARD in Platform.h) and the card
//file tools/mkcard.py writes. Every skin is then on the card in full RGB565 and the game can be
//asked for any of them, which is what flash could never hold: the whole reason only one reduced
//skin is built in is the 50944 bytes a device has for everything
#ifndef CARDIMAGES
#define CARDIMAGES 0
#endif

//How much RAM a card build keeps its art in. A picture small enough to be worth it is read once
//and kept here, so drawing it again is a copy; a full screen one is read a row or a strip at a
//time and never kept. A screen whose pictures do not all fit still draws correctly, it just reads
//them again, which CardImages_Reads() counts. See the arena in cardimages.cpp
//The levels are not on the card (they are small enough for flash, see levels.h), so there is no
//CARD_LEVEL_CHUNK here
#ifndef CARDARENA
#define CARDARENA 3072
#endif


// window size, the ESPboy display
#define WINDOW_WIDTH 128
#define WINDOW_HEIGHT 128
#define MaxHighScores 5

#define GSNone 0
#define GSGameOver 1
#define GSTitleScreen 2
#define GSOptions 3 
#define GSLevelpackDone 4 
#define GSHighScores 5
#define GSCredits 6 
#define GSQuit 8 
#define GSGame 9
#define GSStageClear 10
#define GSGameOverInit 11
#define GSHighScoreSubmitInit 12 
#define GSTitleScreenInit 13 
#define GSOptionsInit 14
#define GSLevelpackDoneInit 15 
#define GSHighScoresInit 16 
#define GSCreditsInit 17 
#define GSGameInit 18 
#define GSStageClearInit 19 

#define MNone 4
#define MDown 2
#define MUp 0
#define MLeft 3
#define MRight 1

#define NrOfRows 12
#define NrOfCols 10
#define IDBox1 1
#define IDBox2 2
#define IDBox3 3
#define IDBox4 4
#define TileWidth 10
#define TileHeight 10
#define MaxLevels 80
//What the 80 levels use of the NrOfCols by NrOfRows grid, every level together: all ten columns,
//and rows 0 to 10 - the twelfth row is never used. Counted from levels.h; a level pack that
//reaches further has to change these
#define LevelFirstCol 0
#define LevelCols 10
#define LevelFirstRow 0
#define LevelRows 11
//a line of status text, the height of the 6x8 font: one along the top of the screen and one along
//the bottom, see DrawStatusLine
#define StatusLineHeight 8
//Where the grid's top left corner is drawn, so that what the levels use sits in the middle of the
//screen: across the whole width, and down between the two status lines. 100 by 110 pixels in 128
//by 112 comes to 14 pixels each side and one above and below
#define Xoffset ((WINDOW_WIDTH - LevelCols * TileWidth) / 2 - LevelFirstCol * TileWidth)
#define Yoffset (StatusLineHeight + (WINDOW_HEIGHT - 2 * StatusLineHeight - LevelRows * TileHeight) / 2 - LevelFirstRow * TileHeight)

#define gameovertextwidth 122
#define gameovertextheight 38
#define leveldonekaderwidth 115
#define leveldonekaderheight 100
#define leveldonetextwidth 125
#define leveldonetextheight 21
#define levelpackdonetextwidth 118
#define levelpackdonetextheight 23
#define puztrixtextwidth 93
#define puztrixtextheight 25
#define titlekaderwidth 95
#define titlekaderheight 76
#define willemssofttextwidth 126
#define willemssofttextheight 17
#define fullScreenWidth 128
#define fullScreenHeight 128

//the colour images use for transparent pixels, RGB565 of (255,0,255)
#define COLOR_TRANSPARENT 0xF81F

#define skinDefault 0
#define skinBlackWhite 1

//FORCESKIN: -1 = the default skin, or the black & white one with a 1 bpp buffer, n = skin n
//(0 default, 1 black & white). There is no skin option in the game, so only the skin used is
//built in. A 1 bpp buffer has only two colours to show, so the black & white skin is the one it
//takes on its own. A build can still ask it for the colour skin, whose shades then go through the
//brightness rule in SetBufferBit, and with DITHERING come out as a pattern of the two colours
//rather than as the nearer of them. Set by the device header or the build
#if !defined(FORCESKIN) || (FORCESKIN < 0)
  #undef FORCESKIN
  #if SCREENBUFFER == 1
  #define FORCESKIN skinBlackWhite
  #else
  #define FORCESKIN skinDefault
  #endif
#endif

//1 = the skin built in is stored one bit a pixel by tools/onebit.py and drawn by the one
//bit routines in onebitimage.cpp. Only the black & white skin is kept that way: it shows
//two colours, and keeping each of them in sixteen bits costs both flash and the work of
//writing a colour per pixel. Only one skin is ever built in, so the choice is known here
//A card build has no skin built in at all, so neither of the flash formats is there
#define ONEBITIMAGES (!CARDIMAGES && (FORCESKIN == skinBlackWhite))

//1 when the black & white skin is the only one in the build. Every picture is then one bit a pixel
//and the paths that read RGB565 are dead: a build that is only ever going to draw one bit pictures
//need not carry the index the run length encoded background is read through, which is a row table
//the width of the screen
#define ONEBITONLY ONEBITIMAGES

#define FRAMERATE 30
//1 = every frame waits until 1/FRAMERATE of a second has passed, 0 = a frame starts as soon
//as the last one is done, to see how fast the game can go. The music counts frames, so
//without the lock it plays faster as well. A build can set it itself
#ifndef FPSLOCK
#define FPSLOCK 1
#endif
//1 = the debug header (frame rate, free heap and stack) is always shown, Up + Down does not
//hide it. 0 = it starts hidden and Up + Down shows and hides it. A build can set it itself
#ifndef FORCEDEBUG
#define FORCEDEBUG 0
#endif
//1 = the colours of an image are spread over the ones the buffer can hold, so that a shade it
//has no colour for is a pattern of the two it does instead of the nearer of them. 0 = every
//colour becomes the nearest one there is, which shows as bands across anything that shades.
//An 8 bpp buffer is RGB332 and drops 2 bits of red, 3 of green and 3 of blue, and a 1 bpp buffer
//keeps only black and white, so both have something to spread. A 16 bpp buffer holds every colour
//of the image as it is and is left alone. A build can set this itself, see DitherSpread in
//Platform.h
#ifndef DITHERING
#define DITHERING 0
#endif

#endif
