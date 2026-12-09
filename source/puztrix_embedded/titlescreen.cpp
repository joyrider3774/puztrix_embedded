#include <cstring>
#include "commonvars.h"
#include "titlescreen.h"
#include "gamefuncs.h"
#include "helperfuncs.h"
#include "sound.h"

//the title, the menu frame and the menu over the background, see PaintScreen: only drawing, it may be
//called once for every strip of the screen
static void DrawTitleScreen()
{
	drawImageRLETransparent(18, 1, puztrixtextwidth, puztrixtextheight, IMGPuztrixText);
	drawImageRLETransparent(17, 29, titlekaderwidth, titlekaderheight, IMGTitlescreenKader);
	drawImageRLETransparent(1, 110, willemssofttextwidth, willemssofttextheight, IMGWillemsSoftText);

	const int LeftX = 28;
	tftPrint(LeftX + 10, 33, "Play", 4, ColorForeground, ColorForeground, 1);
	tftPrint(LeftX + 10, 51, "High Scores", 11, ColorForeground, ColorForeground, 1);
	tftPrint(LeftX + 10, 69, "Options", 7, ColorForeground, ColorForeground, 1);
	tftPrint(LeftX + 10, 86, "Credits", 7, ColorForeground, ColorForeground, 1);
	tftPrint(LeftX, 33 + (titleSelection * 18), ">", 1, ColorForeground, ColorForeground, 1);
}

void TitleScreenInit()
{
    Score=0;
}

void TitleScreen()
{
	if(GameState == GSTitleScreenInit)
	{
		TitleScreenInit();
		GameState = GSTitleScreen;
	}
    
    if (GameState == GSTitleScreen)
    {
		if ((currButtons & BUTTON_UP && !(prevButtons & BUTTON_UP)))
		{
			//titleSelection is unsigned: taken below 0 it wrapped round to 255, so it stops at 0.
			//The menu sound only when the selection really moves, as in the other games
			if (titleSelection > 0)
			{
				titleSelection--;
				playMenuSound();
			}
		}

		if ((currButtons & BUTTON_DOWN && !(prevButtons & BUTTON_DOWN)))
		{
			//four entries, Play to Credits: 3 is the last of them
			if (titleSelection < 3)
			{
				titleSelection++;
				playMenuSound();
			}
		}

		if((currButtons & BUTTON_A) && !(prevButtons & BUTTON_A))
		{
			playMenuSelectSound();
			switch(titleSelection)
			{
				case 0:
					WorldParts->SetLevel(1);
					Retries = 5;
					Score = 0;
					PreviousGameState = GameState;
					GameState=GSGameInit;
					break;
				case 1:
					PreviousGameState = GameState;
					GameState = GSHighScoresInit;
					break;
				case 2:
					PreviousGameState = GameState;
					GameState = GSOptionsInit;
					break;
				case 3:
					PreviousGameState = GameState;
					GameState = GSCreditsInit;
					break;
				default:
					break;
			}
			
        }

        //painted again only when the selected row changes, see PaintScreenWhen
        PaintScreenWhen(DrawTitleScreen, titleSelection);
    }
}
