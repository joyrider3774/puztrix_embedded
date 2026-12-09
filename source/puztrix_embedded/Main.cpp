#include <stdio.h>
#include <inttypes.h>
#include <float.h>
#include <math.h>
#include <string.h>
#include "cworldparts.h"
#include "cbox.h"
#include "gamefuncs.h"
#include "stageclear.h"
#include "levelpackdone.h"
#include "credits.h"
#include "titlescreen.h"
#include "gameover.h"
#include "game.h"
#include "highscore.h"
#include "options.h"
#include "commonvars.h"
#include "helperfuncs.h"
//the art read off the card, for a build with CARDIMAGES on
#include "cardimages.h"
//the strips the screens are put together in where drawing goes straight to the display
#include "bandrender.h"
#include "sound.h"

//The program itself, Game_Setup and Game_Loop are called by the device's own source

const uint32_t timePerFrame =  1000000 / FRAMERATE;
//The frame rate in hundredths, which is what the debug header prints. It is not a float:
//no device here has floating point in hardware, and the software that stands in for it
//costs kilobytes of flash for a figure nothing but that header ever reads
static uint32_t frameRate = 0;
static uint32_t currentTime = 0, lastTime = 0, frameTime = 0;
static bool endFrame = true;
bool webAppStore = false;
static bool debugMode = false;

static uint32_t getFreeRam() { 
  return Platform_FreeHeap();
}

static uint32_t getFreeStack() {
	return Platform_FreeStack();
}

//lowest free heap seen since boot, sampled at the end of Game_Setup and of every frame.
//Something allocated and freed again within one frame does not show up here
static uint32_t lowestFreeRam = UINT32_MAX;

static void trackLowestFreeRam()
{
    uint32_t freeRam = getFreeRam();
    if (freeRam < lowestFreeRam)
        lowestFreeRam = freeRam;
}

static void printDebugCpuRamLoad()
{
    if(debugMode || FORCEDEBUG)
    {
        //the text is only put together a few times a second: every frame it would cost the
        //formatting and the heap and stack readings for figures nobody can read that fast.
        //It is still drawn every frame, the board may have been drawn over it
        static char debuginfo[80] = "";
        static uint32_t lastUpdate = 0;
        uint32_t now = Platform_Micros();
        if ((debuginfo[0] == '\0') || (now - lastUpdate >= 250000))
        {
            lastUpdate = now;
            int fps_int = (int)(frameRate / 100);
            int fps_frac = (int)(frameRate % 100);
            //S is the least sketch stack that has been free since boot, out of 4096 bytes
            //L: is the lowest free heap since boot, in the same column as R: on the line above
            //The figures go over as signed, which every one of these devices prints. The CHGame links a
            //cut down snprintf that writes the signed conversions and quietly drops the unsigned ones,
            //so "R:%u" came out as "R:" and nothing after it. None of the three ever comes near what an
            //int holds: the largest possible is the whole of the device's RAM
            snprintf(debuginfo, sizeof(debuginfo), "F:%3d.%2d R:%3d \nS:%4d   L:%3d ", fps_int, fps_frac, (int)getFreeRam(), (int)getFreeStack(), (int)lowestFreeRam);
            //Platform_Log("%s\n", debuginfo);
        }
        tftPrint(0, 0, debuginfo, strlen(debuginfo), SCREEN.color565(255,255,255), SCREEN.color565(0,0,0), 1);
    }
}

#if CARDIMAGES
//Says what is wrong with the card and leaves it on the screen. Drawn with the display's own font
//and fills, since every picture the game has is on the card that is not there.
//Not a state of the game: there is nothing to go on to, and a card put in later is not noticed
//until the game is started again
static void CardFailScreen(const char* problem)
{
	fillScreen(SCREEN.color565(0, 0, 0));
	printText(6, 40, "CARD PROBLEM", SCREEN.color565(255, 255, 255), SCREEN.color565(0, 0, 0), 1);
	printText(6, 56, problem ? problem : "UNKNOWN", SCREEN.color565(255, 80, 80),
	          SCREEN.color565(0, 0, 0), 1);
	printText(6, 80, "PUT " CARD_FILE_NAME, SCREEN.color565(160, 160, 160),
	          SCREEN.color565(0, 0, 0), 1);
	printText(6, 92, "ON THE CARD", SCREEN.color565(160, 160, 160),
	          SCREEN.color565(0, 0, 0), 1);
	Platform_PresentFrame();
	Platform_Log("card: %s\n", problem ? problem : "unknown");
}
#endif

void Game_Setup(void)
{   
    //webAppStore is set in Platform_Init
    Platform_Init("Puztrix v1.0");
    if(!webAppStore)
    {
        Platform_Log("Free Ram at boot game: %6" PRIu32 "\n", getFreeRam());
          debugMode = false;        

        GameState = GSTitleScreenInit;
		OldTime = 0;

#if CARDIMAGES
		//The art is on the card, so it is found before anything is pointed at it. Without it the
		//game has no pictures at all and there is nothing worth starting: the screen says what is
		//wrong and the game stops there, see CardFailScreen
		if (!CardImages_Open())
		{
			CardFailScreen(CardImages_Problem());
			return;
		}
#endif
		preloadImages();
		//Every screen paints itself a strip at a time where there is no screen buffer (see
		//PaintScreen), so the strip's memory is taken once here and kept. Without it the screens
		//paint the plain way
		BandRender_Init();
		initSound();
		initMusic();
		LoadSettings();
        WorldParts = new CWorldParts();
        WorldParts->AssignImage(IMGBlocks);
        //With a 1 bpp buffer, the colours its set and clear bits are shown in. A bit is set for a
        //pixel brighter than mid grey (see SetBufferBit), so set is white and clear is black
        //whichever skin is built in. The skin's own colours are what is drawn, not what it shows
        //as: the black & white skin draws its white on black, the colour skin its black on white,
        //and either way the brightness of what was drawn is what comes out
        Platform_SetBufferColors(SCREEN.color565(255,255,255), SCREEN.color565(0,0,0));
        trackLowestFreeRam();
        currentTime = Platform_Micros();
        lastTime = 0;
    }
    else
    {
        //webappstore stuff
    }
}

void Game_Loop(void)
{
    if(!webAppStore)
    {        
        currentTime = Platform_Micros();
        frameTime  = currentTime - lastTime;
    #if FPSLOCK
        if((frameTime < timePerFrame) || !endFrame)
           return;
    #else
        //no lock, a frame starts as soon as the last one is done
        if(!endFrame)
           return;
    #endif
        endFrame = false;
        //without the lock two frames can start within the same microsecond on a fast PC
        //a second in microseconds, times a hundred so the answer is in hundredths
        frameRate = 100000000UL / (frameTime ? frameTime : 1);
        lastTime = currentTime;    
        prevButtons = currButtons;
        currButtons = Platform_GetButtons();
        musicTimer();
        //debug mode is toggled with (A) and left and down together, whichever of them is
        //pressed last. The dpad alone would trigger it while playing
        const uint8_t debugCombo = BUTTON_A | BUTTON_LEFT | BUTTON_DOWN;
        if(((currButtons & debugCombo) == debugCombo) && ((prevButtons & debugCombo) != debugCombo))
        {
            debugMode = !debugMode;
            //The header is drawn straight to the display after the strips, and a strip that has not
            //changed is not sent again: switched off, it would stay on screen. Every strip goes out
            PaintInvalidate();
        }

    	//gamestate handling   
        switch(GameState)
		{
			case GSTitleScreenInit:
			case GSTitleScreen:
				TitleScreen();
				break;
			case GSLevelpackDoneInit:
			case GSLevelpackDone:
				LevelpackDone();
				break;
			case GSGameInit:
			case GSGame:
				Game();
				break;
			case GSStageClearInit:
			case GSStageClear:
				StageClear();
				break;
			case GSGameOverInit:
			case GSGameOver:
				GameOver();
				break;
			case GSCreditsInit:
			case GSCredits:
				Credits();
				break;
			case GSHighScoresInit:
			case GSHighScores:
				ShowHighScores();
				break;
			case GSOptionsInit:
			case GSOptions:
				Options();
				break;
			default :
				break;
		}
        trackLowestFreeRam();
        printDebugCpuRamLoad();
        Platform_PresentFrame();
        endFrame = true;
    }
    else
    {
        //webappstore stuff
        static uint32_t prev = 0;
        if(Platform_Micros() - prev > 1000000)
        {
            prev = Platform_Micros();
            Platform_Log("Free Ram webappstore: %6" PRIu32 "\n", getFreeRam());
        }
    }
}
