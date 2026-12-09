#ifndef COMMONVARS_H
#define COMMONVARS_H

#include <stdint.h>
#include "defines.h"
#include "Platform.h"

class CWorldParts;

struct HighScore
{
	uint32_t Score;
	uint8_t Level;
};

extern uint8_t prevButtons, currButtons;
extern uint8_t needRedraw;

//Game Stuff
extern uint8_t GameState;
extern uint8_t PreviousGameState;
extern uint32_t OldTime, StartTime, EndTime;
extern bool NeedGameReset;
extern const uint8_t *IMGBackground,*IMGBlocks,*IMGFloor,*IMGLevelDoneText,*IMGGameOverText,*IMGPuztrixText, *IMGLevelpackDoneText,*IMGTitlescreenKader, *IMGLevelDoneKader, *IMGWillemsSoftText;
extern uint16_t ColorBackground, ColorForeground;
extern uint16_t ScoreStatus, RetryScore, ClearScore, MoveScore, TotalScore;
extern uint8_t SelectedBlock;
extern bool KeyPressed;
extern uint8_t Movement;
extern CWorldParts* WorldParts;
extern int8_t MaxMoves,Retries,InstalledLevelPacksCount,SelectedLevelPack,InstalledSkinsCount,SelectedSkin,Grid;

extern uint32_t Score;
extern HighScore HighScores[MaxHighScores];

extern uint8_t titleSelection;
extern uint8_t optionSelection;

#endif