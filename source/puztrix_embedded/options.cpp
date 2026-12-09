#include <cstring>
#include <stdio.h>
#include "credits.h"
#include "gamefuncs.h"
#include "commonvars.h"
#include "helperfuncs.h"
#include "sound.h"
#include "gamefuncs.h"

//the title, the menu frame and the options over the background, see PaintScreen: only drawing, it may be
//called once for every strip of the screen
static void DrawOptions()
{
	drawImageRLETransparent(18, 1, puztrixtextwidth, puztrixtextheight, IMGPuztrixText);
	drawImageRLETransparent(17, 29, titlekaderwidth, titlekaderheight, IMGTitlescreenKader);
	drawImageRLETransparent(1, 110, willemssofttextwidth, willemssofttextheight, IMGWillemsSoftText);
	const int LeftX = 22;

	char Text[100];
	sprintf(Text, "Sound: %s", isSoundOn() ? "On": "Off");
	tftPrint(LeftX + 10, 33, Text, strlen(Text), ColorForeground, ColorForeground, 1);

	sprintf(Text, "Reset Scores");
	tftPrint(LeftX + 10, 51, Text, strlen(Text), ColorForeground, ColorForeground, 1);

	tftPrint(LeftX, 33 + (optionSelection * 18), ">", 1, ColorForeground, ColorForeground, 1);
}

void OptionsInit()
{
	optionSelection = 0;
}

void Options()
{
	if (GameState == GSOptionsInit)
	{
		OptionsInit();
		GameState = GSOptions;
	}
    if (GameState == GSOptions)
    {
	    if ((currButtons & BUTTON_B && !(prevButtons & BUTTON_B)))
		{
			PreviousGameState = GameState;
            playMenuBackSound();
            GameState = GSTitleScreenInit;
        }

		if ((currButtons & BUTTON_UP && !(prevButtons & BUTTON_UP)))
		{
			//optionSelection is unsigned: taken below 0 it wrapped round to 255, so it stops at 0
			if (optionSelection > 0)
			{
				optionSelection--;
				//the menu sound only when the selection really moves, as in the other games
				playMenuSound();
			}
		}

		if ((currButtons & BUTTON_DOWN && !(prevButtons & BUTTON_DOWN)))
		{
			//two options, Sound and Reset High Score: 1 is the last of them
			if (optionSelection < 1)
			{
				optionSelection++;
				playMenuSound();
			}
		}

		//left and right switch the sound, on the Sound row (0)
		if((optionSelection == 0) &&
			(((currButtons & BUTTON_LEFT && !(prevButtons & BUTTON_LEFT))) ||
			((currButtons & BUTTON_RIGHT && !(prevButtons & BUTTON_RIGHT)))))
		{
			playMenuSelectSound();
			bool tmp = isSoundOn();
			tmp = !tmp;
			setSoundOn(tmp);
			setMusicOn(tmp);
			SaveSettings();
		}

		if((currButtons & BUTTON_A) && !(prevButtons & BUTTON_A))
		{
			playMenuSelectSound();
			switch(optionSelection)
			{
				case 0:
				{
					playMenuSelectSound();
					bool tmp = isSoundOn();
					tmp = !tmp;
					setSoundOn(tmp);
					setMusicOn(tmp);
					SaveSettings();
					break;
				}
				case 1:
				{
					playMenuSelectSound();
					for (int i = 0; i < MaxHighScores; i++)
					{
						HighScores[i].Score = 0;
						HighScores[i].Level = 0;
					}
					SaveSettings();
					break;
				}
				default:
					break;
			}
			
        }
		//painted again only when the selected row or the sound setting changes, see PaintScreenWhen
        PaintScreenWhen(DrawOptions, (uint32_t)optionSelection | (isSoundOn() ? 0x100u : 0u));
    }
}
