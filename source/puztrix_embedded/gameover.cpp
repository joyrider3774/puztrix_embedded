#include <cstring>
#include "commonvars.h"
#include "gameover.h"
#include "gamefuncs.h"
#include "sound.h"
#include "helperfuncs.h"

//the game over text over the background, see PaintScreen: only drawing, it may be
//called once for every strip of the screen
static void DrawGameOver()
{
	drawImageRLETransparent(3, 45, gameovertextwidth, gameovertextheight, IMGGameOverText);
	//how the game ended: the score it came to, and what was left
	DrawStatusLine();
}

void GameOverInit()
{
	playGameOverSound();
    AddHighScore(Score, WorldParts->GetLevel());
}

void GameOver()
{
    if(GameState == GSGameOverInit)
	{
		GameOverInit();
		GameState = GSGameOver;
	}
	
	if (GameState == GSGameOver )
    {
		if ((currButtons & BUTTON_A || currButtons & BUTTON_B) && !(prevButtons & BUTTON_A || prevButtons & BUTTON_B))
		{
			playMenuBackSound();
			PreviousGameState = GameState;
			GameState=GSTitleScreenInit;
        }
        //painted once when it is first shown, nothing on it changes but the status line, see
        //PaintScreenWhen
        PaintScreenWhen(DrawGameOver, StatusLineState());
    }
}


