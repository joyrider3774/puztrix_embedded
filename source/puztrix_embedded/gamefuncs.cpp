#include <cstring>
#include <stdio.h>
#include "sound.h"
#include "cworldparts.h"
#include "cbox.h"
#include "commonvars.h"
#include "helperfuncs.h"
#include "savestate.h"
#include "gamefuncs.h"

bool CanPlay(CWorldParts *aWorldParts)
{
    int Teller,NumBlock1=0,NumBlock2=0,NumBlock3=0;
    for(Teller=0;Teller<aWorldParts->ItemCount;Teller++)
    {
        if(aWorldParts->Items[Teller]->GetType() == 1)
            NumBlock1++;
        if(aWorldParts->Items[Teller]->GetType() == 2)
            NumBlock2++;
        if(aWorldParts->Items[Teller]->GetType() == 3)
            NumBlock3++;

    }
    return ((NumBlock1 >= 2) || (NumBlock2 >= 2) || (NumBlock3 >=2));

}

char chr(int ascii)
{
	return((char)ascii);
}

int ord(char chr)
{
	return((int)chr);
}

//reads the save state: the high scores go straight into HighScores, the one sound
//setting switches both the sound and the music
void LoadSettings()
{
	initSaveState();
	uint8_t on = isSoundOnSaveState();
	setSoundOn(on);
	setMusicOn(on);
}

//writes the sound setting and the high scores to the save state
void SaveSettings()
{
	setSoundOnSaveState(isSoundOn());
	writeSaveState();
}

//puts the score in the table when it is good enough and saves it, true for a new best
bool AddHighScore(unsigned int Score, int Level)
{
	for (int i = 0; i < MaxHighScores ; i++)
	{
		if (Score > HighScores[i].Score)
		{
			for (int y = MaxHighScores -1; y > i; y--)
			{
				HighScores[y].Level = HighScores[y-1].Level;
				HighScores[y].Score = HighScores[y-1].Score;
			}

			HighScores[i].Score = Score;
			HighScores[i].Level = (uint8_t)Level;
			SaveSettings();
			return (i == 0);
		}
	}
	return false;
}


void SearchForLevelPacks()
{
	InstalledLevelPacksCount = 1;
	SelectedLevelPack = 0;
}


void RemoveBlocks(CWorldParts *aWorldParts)
{
    CBox* Box;
    int Teller;
    for (Teller=0;Teller<aWorldParts->ItemCount;Teller++)
    {
        Box = (CBox*) aWorldParts->Items[Teller];
        if(Box->Remove)
        {
            aWorldParts->Remove(Box->GetPlayFieldX(), Box->GetPlayFieldY());
            Teller--;
        }
    }
}

bool DeathBlocks(CWorldParts *aWorldParts)
{
    CBox* Box;
    int Teller;
    for (Teller=0;Teller<aWorldParts->ItemCount;Teller++)
    {
        Box = (CBox*) aWorldParts->Items[Teller];
        if(Box->Death || Box->Remove)
            return true;
    }
    return false;
}

//Which cells show the floor: those with a wall somewhere to the left, right, above and below,
//so the inside of the walls. Found once a frame by UpdateFloor, since DrawFloor is called once for
//every strip of the screen and looking along four lines from every cell each time would cost far
//more than the drawing
static bool floorCells[NrOfRows][NrOfCols];

void UpdateFloor(CWorldParts *aWorldParts)
{
    //The walls (type 5) on a map first, a single pass over the blocks. Looking along four lines
    //from every cell for one, each cell found by searching every block, was some hundred thousand
    //searches a frame: on the CHGame that alone held the game well under its frame rate
    static bool wall[NrOfRows][NrOfCols];
    memset(wall, 0, sizeof(wall));
    for (int i = 0; i < aWorldParts->ItemCount; i++)
    {
        CWorldPart* Part = aWorldParts->Items[i];
        const int X = Part->GetPlayFieldX(), Y = Part->GetPlayFieldY();
        if ((Part->GetType() == 5) && (X >= 0) && (X < NrOfCols) && (Y >= 0) && (Y < NrOfRows))
            wall[Y][X] = true;
    }
    //then a cell is floor when there is a wall at or beyond it in all four directions, which a
    //sweep each way finds: left and up on the way forward, right and down on the way back
    static uint8_t seen[NrOfRows][NrOfCols];   //a bit a direction: 1 left, 2 up, 4 right, 8 down
    for (int Y = 0; Y < NrOfRows; Y++)
        for (int X = 0; X < NrOfCols; X++)
            seen[Y][X] = (uint8_t)((wall[Y][X] || ((X > 0) && (seen[Y][X-1] & 1)) ? 1 : 0) |
                                   (wall[Y][X] || ((Y > 0) && (seen[Y-1][X] & 2)) ? 2 : 0));
    for (int Y = NrOfRows - 1; Y >= 0; Y--)
        for (int X = NrOfCols - 1; X >= 0; X--)
        {
            if (wall[Y][X] || ((X < NrOfCols - 1) && (seen[Y][X+1] & 4)))
                seen[Y][X] |= 4;
            if (wall[Y][X] || ((Y < NrOfRows - 1) && (seen[Y+1][X] & 8)))
                seen[Y][X] |= 8;
            floorCells[Y][X] = (seen[Y][X] == 15);
        }
}

//whether board cell X, Y shows the floor, as UpdateFloor found
bool FloorAt(int X, int Y)
{
    return (X >= 0) && (X < NrOfCols) && (Y >= 0) && (Y < NrOfRows) && floorCells[Y][X];
}

//the floor UpdateFloor found, only the rows in the strip being drawn when there is one
void DrawFloor(void)
{
	for(int Y=0;Y<NrOfRows;Y++)
    {
        const int y = (Y*TileHeight) + Yoffset;
        if (OffStrip(y, TileHeight))
            continue;
        for (int X=0;X<NrOfCols;X++)
            if (floorCells[Y][X] && !OffPaint((X*TileWidth) + Xoffset, y, TileWidth, TileHeight))
                drawImageRLE((X*TileWidth) + Xoffset, y, TileWidth, TileHeight, IMGFloor);
    }
}

//The blocks by where they stand, for EraseBlocks. It looks at every cell and its neighbours, and
//finding each through GetItemFromPosPlayField searches every block: tens of thousands of searches
//a frame, which on the GBA was a good part of the frame. Nothing moves while it runs (the game only
//asks when all blocks stand still), so the board is laid out once and looked up after that
static CWorldPart* eraseGrid[NrOfRows][NrOfCols];
static bool eraseGridValid = false;

void EraseBlocksBegin(CWorldParts *aWorldParts)
{
    memset(eraseGrid, 0, sizeof(eraseGrid));
    for (int i = 0; i < aWorldParts->ItemCount; i++)
    {
        CWorldPart* Part = aWorldParts->Items[i];
        const int X = Part->GetPlayFieldX(), Y = Part->GetPlayFieldY();
        //the first block at a place, as GetItemFromPosPlayField would find it
        if ((X >= 0) && (X < NrOfCols) && (Y >= 0) && (Y < NrOfRows) && !eraseGrid[Y][X])
            eraseGrid[Y][X] = Part;
    }
    eraseGridValid = true;
}

void EraseBlocksEnd(void)
{
    eraseGridValid = false;
}

//the block at X, Y, from the grid while EraseBlocksBegin has laid it out
static CWorldPart* BlockAt(CWorldParts *aWorldParts, int X, int Y)
{
    if (!eraseGridValid)
        return aWorldParts->GetItemFromPosPlayField(X, Y);
    return ((X >= 0) && (X < NrOfCols) && (Y >= 0) && (Y < NrOfRows)) ? eraseGrid[Y][X] : NULL;
}

int EraseBlocks(CWorldParts *aWorldParts,int X,int Y)
{
    CBox *Start,*Down,*Up,*Left,*Right;
    int Result = 0;

    Start = (CBox*) BlockAt(aWorldParts,X,Y) ;
    if(Start != NULL)
    {
        Result +=1;
        if((Start->GetType() !=5) && (Start->GetType() !=4) && !Start->Death)
        {
            Left = (CBox*)BlockAt(aWorldParts,X-1,Y);
            if((Left != NULL))
            if((Left->GetType() == Start->GetType()))
            {
                Result +=1;
                Left->Death = true;
                Start->Death = true;
                Result += EraseBlocks(WorldParts,X-2,Y);
            }

            Down = (CBox*)BlockAt(aWorldParts,X,Y+1);
            if((Down != NULL))
            if(Down->GetType() == Start->GetType())
            {
                Result +=1;
                Down->Death = true;
                Start->Death = true;
                Result +=  EraseBlocks(WorldParts,X,Y+2);
            }

            Up = (CBox*)BlockAt(aWorldParts,X,Y-1);
            if((Up != NULL))
            if(Up->GetType() == Start->GetType())
            {

                Result +=1;
                Up->Death = true;
                Start->Death = true;
                Result +=  EraseBlocks(WorldParts,X,Y-2);
            }


            Right =(CBox*) BlockAt(aWorldParts,X+1,Y);
            if((Right != NULL))
            if(Right->GetType() == Start->GetType())
            {
                Result +=1;
                Right->Death = true;
                Start->Death = true;
                Result +=  EraseBlocks(WorldParts,X+2,Y);
            }

        }
    }
    return Result;
}

//What the game shows with the board: along the top the moves left, the retries left and the
//direction the blocks are going (a space when they stand still), along the bottom the level and the
//score. All of it would not fit on one line: the screen is 21 characters wide and a score has up
//to seven digits. Put together by hand rather than with %c
//and %u, which the CHGame's cut down snprintf drops; only the plain %d is certain everywhere
static const char statusDirections[] = { '^', '>', 'v', '<', ' ' };   //MUp, MRight, MDown, MLeft, MNone

static int StatusBottomText(char* Text, int size)
{
    const int len = snprintf(Text, size, "LVL:%d SCR:%d", WorldParts ? WorldParts->GetLevel() : 0, (int)Score);
    return (len > 0) ? ((len < size) ? len : size - 1) : 0;
}

static int StatusTopText(char* Text, int size)
{
    //the direction last, in the space left for it after DIR:. Both lines come to 18 characters at
    //most (seven digits of score), of the 21 that fit across
    int len = snprintf(Text, size, "MVS:%d RET:%d DIR: ", (int)MaxMoves, (int)Retries);
    if ((len > 0) && (len < size))
        Text[len - 1] = (Movement <= MNone) ? statusDirections[Movement] : ' ';
    return (len > 0) ? ((len < size) ? len : size - 1) : 0;
}

void DrawStatusLine(void)
{
    char Text[32];
    //bars of the skin's background colour, so the text reads over the bricks in either skin
    //each only when the part of the screen being painted has it in it, see OffStrip
    if (!OffStrip(StatusLineY, WINDOW_HEIGHT - StatusLineY))
    {
        const int len = StatusBottomText(Text, sizeof(Text));
        fillRect(0, StatusLineY, WINDOW_WIDTH, WINDOW_HEIGHT - StatusLineY, ColorBackground);
        tftPrint(1, StatusLineY, Text, (uint16_t)len, ColorForeground, ColorBackground, 1);
    }
    if (!OffStrip(StatusTopY, StatusLineHeight))
    {
        const int len = StatusTopText(Text, sizeof(Text));
        fillRect(0, StatusTopY, WINDOW_WIDTH, StatusLineHeight, ColorBackground);
        tftPrint(1, StatusTopY, Text, (uint16_t)len, ColorForeground, ColorBackground, 1);
    }
}

uint32_t StatusLineState(void)
{
    char Text[32];
    uint32_t v = 2166136261UL;
    int len = StatusBottomText(Text, sizeof(Text));
    for (int i = 0; i < len; i++)
        v = (v ^ (uint8_t)Text[i]) * 16777619UL;
    len = StatusTopText(Text, sizeof(Text));
    for (int i = 0; i < len; i++)
        v = (v ^ (uint8_t)Text[i]) * 16777619UL;
    return v;
}

bool LevelWon(CWorldParts *aWorldParts)
{
    int Teller;
    for (Teller=0;Teller<WorldParts->ItemCount;Teller++)
    {
        if((aWorldParts->Items[Teller]->GetType() > 0) && (aWorldParts->Items[Teller]->GetType() < 4))
            return false;
    }
    return true;
}

bool NoMovesLeft(CWorldParts *aWorldParts)
{
    int Teller,NumBlock1=0,NumBlock2=0,NumBlock3=0;
    for(Teller=0;Teller<aWorldParts->ItemCount;Teller++)
    {
        if(aWorldParts->Items[Teller]->GetType() == 1)
            NumBlock1++;
        if(aWorldParts->Items[Teller]->GetType() == 2)
            NumBlock2++;
        if(aWorldParts->Items[Teller]->GetType() == 3)
            NumBlock3++;

    }
    return ((NumBlock1 == 1) || (NumBlock2 == 1) || (NumBlock3 ==1));

}

