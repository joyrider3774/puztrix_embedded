#ifndef GAMEFUNCS_H
#define GAMEFUNCS_H

#include "cworldparts.h"

bool AddHighScore(unsigned int Score, int Level);
void GetFilePath(char *InputFile,char *result);
bool CanPlay(CWorldParts *aWorldParts);
char chr(int ascii);
bool FileExists(char * FileName);
bool NoMovesLeft(CWorldParts *aWorldParts);
bool LevelWon(CWorldParts *aWorldParts);
int EraseBlocks(CWorldParts *aWorldParts,int X,int Y);
//around a pass of EraseBlocks over the board while nothing moves: lays the board out so it is
//looked up rather than searched, and forgets it again
void EraseBlocksBegin(CWorldParts *aWorldParts);
void EraseBlocksEnd(void);
//once a frame: which cells show the floor
void UpdateFloor(CWorldParts *aWorldParts);
//draws what UpdateFloor found, as often as the screen is painted
void DrawFloor(void);
//whether board cell X, Y shows the floor, as UpdateFloor found
bool FloorAt(int X, int Y);
//where the status lines sit: along the top and the bottom of the screen, the board between them
#define StatusTopY 0
#define StatusLineY (WINDOW_HEIGHT - StatusLineHeight)
//the moves, retries and direction along the top, the level and score along the bottom
void DrawStatusLine(void);
//changes whenever what DrawStatusLine shows does, for painting it only then
uint32_t StatusLineState(void);
bool DeathBlocks(CWorldParts *aWorldParts);
void RemoveBlocks(CWorldParts *aWorldParts);
void UnloadSounds();
void LoadSounds();
void UnloadMusic();
void SearchForLevelPacks();
void SaveSettings();
void LoadSettings();

#endif