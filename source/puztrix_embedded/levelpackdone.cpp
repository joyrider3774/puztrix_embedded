#include <cstring>
#include "commonvars.h"
#include "levelpackdone.h"
#include "gamefuncs.h"
#include "helperfuncs.h"
#include "sound.h"

//the level pack done text over the background, see PaintScreen: only drawing, it may be
//called once for every strip of the screen
static void DrawLevelpackDone()
{
	drawImageRLETransparent(5, 52, levelpackdonetextwidth, levelpackdonetextheight, IMGLevelpackDoneText);
}

void LevelpackDoneInit()
{
	AddHighScore(Score, WorldParts->GetLevel());
}

void LevelpackDone()
{
    if (GameState == GSLevelpackDoneInit)
	{
		LevelpackDoneInit();
		GameState = GSLevelpackDone;
	}
   
    if (GameState == GSLevelpackDone)
    {
		if (currButtons & BUTTON_A || currButtons & BUTTON_B)
		{
			playMenuBackSound();
        	PreviousGameState = GameState;
			GameState=GSTitleScreenInit;
        }
	    //painted once when it is first shown, nothing on it changes, see PaintScreenWhen
        PaintScreenWhen(DrawLevelpackDone, 0);
    }
}
