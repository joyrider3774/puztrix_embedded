#include <stdint.h>
#include "commonvars.h"
#include "cworldparts.h"

uint8_t prevButtons, currButtons;
uint8_t needRedraw = 1;
bool debugMode = false;

//Game Stuff
uint8_t GameState = GSTitleScreenInit;
uint8_t PreviousGameState = GSTitleScreenInit;
uint32_t OldTime = 0, StartTime=0, EndTime = 0;
bool NeedGameReset = false;
const uint8_t *IMGBackground = NULL,*IMGBlocks = NULL,*IMGFloor = NULL,*IMGLevelDoneText = NULL,*IMGPuztrixText = NULL,*IMGGameOverText = NULL,*IMGLevelpackDoneText = NULL,*IMGTitlescreenKader = NULL, *IMGLevelDoneKader = NULL, *IMGWillemsSoftText = NULL;
uint16_t ColorBackground, ColorForeground;
uint16_t ScoreStatus = 0, RetryScore=0, ClearScore=0, MoveScore=0, TotalScore=0;
uint8_t SelectedBlock=0;
bool KeyPressed = false;
uint8_t Movement = MNone;
CWorldParts* WorldParts;
int8_t MaxMoves=0,Retries=5,InstalledLevelPacksCount=0,SelectedLevelPack=0,InstalledSkinsCount=0,SelectedSkin=-1,Grid=1;

uint32_t Score=0;
HighScore HighScores[MaxHighScores];

uint8_t titleSelection = 0;
uint8_t optionSelection = 0;