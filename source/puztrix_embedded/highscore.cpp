#include <cstring>
#include <stdio.h>
#include "highscore.h"
#include "gamefuncs.h"
#include "commonvars.h"
#include "helperfuncs.h"
#include "sound.h"

//the title, the menu frame and the high scores over the background, see PaintScreen: only drawing, it may be
//called once for every strip of the screen
static void DrawHighScores()
{
	drawImageRLETransparent(18, 1, puztrixtextwidth, puztrixtextheight, IMGPuztrixText);
	drawImageRLETransparent(17, 29, titlekaderwidth, titlekaderheight, IMGTitlescreenKader);
	drawImageRLETransparent(1, 110, willemssofttextwidth, willemssofttextheight, IMGWillemsSoftText);

	//Inside the menu frame, which leaves x 21 to 108: 14 characters. Seven digits of score are
	//plenty, a run through all 80 levels comes to under two million, and leave the level its own
	//column after a gap; nine of them ran into it. The level is right aligned under its header
	const int ScoreX = 23, LevelX = 95, HeaderY = 32, LineY = 41, RowY = 43;
	char Text[32];

	tftPrint(ScoreX, HeaderY, "#  score", 8, ColorForeground, ColorForeground, 1);
	tftPrint(LevelX - 6, HeaderY, "lvl", 3, ColorForeground, ColorForeground, 1);

	fillRect(ScoreX, LineY, (LevelX + 12) - ScoreX, 1, ColorForeground);

	for (int i = 0; i < MaxHighScores; i++)
	{
		//a plain int on purpose: the CHGame links a cut down snprintf that drops the unsigned and the
		//long conversions, so %lu and %ld printed nothing there (see printDebugCpuRamLoad). An int is
		//32 bits on every device the game runs on, and a score is far below what one holds
		snprintf(Text, sizeof(Text), "%d. %07d", i+1, (int)HighScores[i].Score);
		tftPrint(ScoreX, RowY + (i* 10), Text, strlen(Text), ColorForeground, ColorForeground, 1);

		snprintf(Text, sizeof(Text), "%2d", HighScores[i].Level);
		tftPrint(LevelX, RowY + (i* 10), Text, strlen(Text), ColorForeground, ColorForeground, 1);
	}
}

void ShowHighScoresInit()
{

}

void ShowHighScores()
{
	if (GameState == GSHighScoresInit)
	{
		ShowHighScoresInit();
		GameState = GSHighScores;
	}
    if (GameState == GSHighScores)
    {
	    if ((currButtons & BUTTON_A || currButtons & BUTTON_B) && !(prevButtons & BUTTON_A || prevButtons & BUTTON_B))
		{
			PreviousGameState = GameState;
            playMenuBackSound();
            GameState = GSTitleScreenInit;
        }
		//painted once when it is first shown, nothing on it changes, see PaintScreenWhen
        PaintScreenWhen(DrawHighScores, 0);
    }
}
