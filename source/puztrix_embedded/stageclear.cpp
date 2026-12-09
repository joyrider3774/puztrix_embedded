#include <cstring>
#include <stdio.h>
#include  "sound.h"
#include "commonvars.h"
#include "gamefuncs.h"
#include "helperfuncs.h"

//The scoring inside the level done frame (115 by 100 at 5,24): 17 characters across inside its
//border, a line every ten pixels. The lines sit on the paint rows (see PAINT_ROW_ORIGIN) so that
//while the bonus is counted into the score only the two lines that change are painted again
#define StageTextX 11
#define StageClearY 30
#define StageRetryY 40
#define StageMovesY 50
#define StageRuleY 58
#define StageBonusY 60
#define StageScoreY 70
#define StageHintY 90

//What a line of it says, by its y. Only %d: the CHGame's cut down snprintf drops the rest
static int StageLine(int y, char* Text, int size)
{
    int len = 0;
    switch (y)
    {
        case StageClearY:
            len = snprintf(Text, size, "Clear %dx1000=%d", (WorldParts->GetLevel() / 10) + 1, (int)ClearScore);
            break;
        case StageRetryY:
            len = snprintf(Text, size, "Retry %dx1000=%d", (int)Retries, (int)RetryScore);
            break;
        case StageMovesY:
            len = snprintf(Text, size, "Moves %dx500=%d", (int)MaxMoves, (int)MoveScore);
            break;
        case StageBonusY:
            len = snprintf(Text, size, "Bonus: %d", (int)TotalScore);
            break;
        case StageScoreY:
            len = snprintf(Text, size, "Score: %d", (int)Score);
            break;
        case StageHintY:
            //what A does next: count the bonus in, skip the counting, go on
            len = snprintf(Text, size, "%s", (ScoreStatus == 0) ? "A: Add bonus" :
                                             (ScoreStatus == 1) ? "A: Skip" : "A: Next level");
            break;
        default:
            break;
    }
    return (len > 0) ? ((len < size) ? len : size - 1) : 0;
}

static const int stageLines[] = { StageClearY, StageRetryY, StageMovesY, StageBonusY, StageScoreY, StageHintY };

//the level done text and frame over the background and the scoring in the frame, see
//PaintScreenCells: only drawing, it may be called once for every strip of the screen
static void DrawStageClear()
{
	//both have the see-through colour around them, which drawn plain came out as magenta
	drawImageRLETransparent(1, 1, leveldonetextwidth, leveldonetextheight, IMGLevelDoneText);
	drawImageRLETransparent(5, 24, leveldonekaderwidth, leveldonekaderheight, IMGLevelDoneKader);
	char Text[24];
	for (unsigned i = 0; i < sizeof(stageLines) / sizeof(stageLines[0]); i++)
	{
		if (OffStrip(stageLines[i], 8))
			continue;
		const int len = StageLine(stageLines[i], Text, sizeof(Text));
		tftPrint(StageTextX, stageLines[i], Text, (uint16_t)len, ColorForeground, ColorForeground, 1);
	}
	//under the three bonuses, the line they add up below
	fillRect(StageTextX, StageRuleY, 17 * 6, 1, ColorForeground);
}

//A value for every paint cell that changes when the cell does: only the lines of text change, so
//only the rows they are on are painted again, see PaintScreenCells
static void StageClearCells(uint32_t* cells)
{
	for (int i = 0; i < PAINT_CELLS; i++)
		cells[i] = 2166136261UL;
	char Text[24];
	for (unsigned i = 0; i < sizeof(stageLines) / sizeof(stageLines[0]); i++)
	{
		const int len = StageLine(stageLines[i], Text, sizeof(Text));
		uint32_t v = 2166136261UL;
		for (int k = 0; k < len; k++)
			v = (v ^ (uint8_t)Text[k]) * 16777619UL;
		for (int r = PaintRowOf(stageLines[i]); r <= PaintRowOf(stageLines[i] + 7); r++)
			for (int c = 0; (r < PAINT_ROWS) && (c < PAINT_COLS); c++)
				cells[r * PAINT_COLS + c] ^= v;
	}
}

void StageClearInit()
{
    playWinSound();
	ScoreStatus = 0;
	RetryScore=Retries*1000;
    ClearScore=((WorldParts->GetLevel() / 10) + 1)*1000;
    MoveScore=MaxMoves*500;
    TotalScore=RetryScore+ClearScore+MoveScore;
	Movement = MNone;
}

void StageClear()
{

	if(GameState == GSStageClearInit)
	{
		StageClearInit();
		GameState = GSStageClear;
	}
	bool playBackSound = true;
    if (GameState == GSStageClear)
    {
		
		//on the press and not while held: held, a single press went through every step in as many
		//frames, the bonus never counted and the next level started at once
		if((currButtons & BUTTON_B) && !(prevButtons & BUTTON_B))
		{
			PreviousGameState = GameState;
			GameState = GSTitleScreenInit;
			//the back sound rather than the select one the screen plays on going on
			playBackSound = false;
			playMenuBackSound();
		}

		if ((currButtons & BUTTON_A) && !(prevButtons & BUTTON_A))
		{
			ScoreStatus++;
			if(ScoreStatus ==3)
			{
				if(WorldParts->GetLevel() + 1 <= WorldParts->LevelCount)
				{
					WorldParts->IncLevel();
					PreviousGameState = GameState;
					GameState=GSGameInit;
				}
				else
				{
					PreviousGameState = GameState;
					GameState = GSLevelpackDoneInit;
				}
			}
        }
        if(ScoreStatus == 1)
        {
            if(TotalScore > 0)
            {
                Score+=100;
                TotalScore -=100;
                if(TotalScore % 300 == 0)
                    playScoreSound();
            }
            else
                ScoreStatus++;
        }

        if(ScoreStatus == 2)
        {
             Score+=TotalScore;
             TotalScore = 0;
        }

        //painted whole when it is first shown, and after that only the lines that change, see
        //PaintScreenCells
        uint32_t* cells = PaintWorkCells();
        StageClearCells(cells);
        PaintScreenCells(DrawStageClear, cells, NULL);
    }
	if(playBackSound && (GameState != GSStageClear) && (GameState != GSStageClearInit))
    	playMenuSelectSound();
}
