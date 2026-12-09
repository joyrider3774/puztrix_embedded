#include <cstring>
#include "commonvars.h"
#include "game.h"
#include "gamefuncs.h"
#include "sound.h"
#include "helperfuncs.h"

//the board over the background, see PaintScreen: the floor inside the walls, then the blocks
static void DrawGame()
{
    DrawFloor();
    WorldParts->Draw();
    DrawStatusLine();
}

//A value for every cell of the paint grid that changes when what is drawn in it does: every block
//that reaches into the cell, where it is, what it is and whether it is showing (a block that was
//matched blinks), the cell's floor, and on the status lines what they say. A block between cells
//counts in each of them
static void BoardCells(uint32_t* cells)
{
    for (int i = 0; i < PAINT_CELLS; i++)
        cells[i] = 2166136261UL;
    for (int i = 0; i < WorldParts->ItemCount; i++)
    {
        CWorldPart* part = WorldParts->Items[i];
        const int x = part->GetX(), y = part->GetY();
        uint32_t v = (uint32_t)x * 2654435761UL;
        v ^= ((uint32_t)y << 8) ^ ((uint32_t)part->GetType() << 20) ^ ((uint32_t)part->GetAnimPhase() << 26);
        v = (v ^ (v >> 15)) * 2246822519UL;
        const int r0 = PaintRowOf(y), r1 = PaintRowOf(y + TileHeight - 1);
        const int c0 = PaintColOf(x), c1 = PaintColOf(x + TileWidth - 1);
        for (int r = r0; (r <= r1) && (r < PAINT_ROWS); r++)
            for (int c = c0; (c <= c1) && (c < PAINT_COLS); c++)
                if ((r >= 0) && (c >= 0))
                    cells[r * PAINT_COLS + c] += v;
    }
    for (int Y = 0; Y < NrOfRows; Y++)
        for (int X = 0; X < NrOfCols; X++)
            if (FloorAt(X, Y))
            {
                const int r = PaintRowOf(Yoffset + Y * TileHeight), c = PaintColOf(Xoffset + X * TileWidth);
                if ((r < PAINT_ROWS) && (c < PAINT_COLS))
                    cells[r * PAINT_COLS + c] ^= 0x9E3779B9UL;
            }
    //the status lines along the top and the bottom change with what they say, the whole width
    const uint32_t status = StatusLineState();
    for (int r = 0; r < PAINT_ROWS; r++)
    {
        const bool top = PaintRowTop(r) < StatusTopY + StatusLineHeight;
        const bool bottom = PaintRowBottom(r) > StatusLineY;
        if (top || bottom)
            for (int c = 0; c < PAINT_COLS; c++)
                cells[r * PAINT_COLS + c] ^= status;
    }
}

//true for a paint cell that is exactly a board cell with floor in it: the floor tile is opaque and
//covers the whole cell, so it is painted without the background under it, see PaintScreenCells
static bool BoardCellCovered(int r, int c)
{
    const int x = PaintColLeft(c) - Xoffset, y = PaintRowTop(r) - Yoffset;
    if ((x < 0) || (y < 0) || (x % TileWidth) || (y % TileHeight))
        return false;
    if ((PaintColRight(c) - PaintColLeft(c) != TileWidth) || (PaintRowBottom(r) - PaintRowTop(r) != TileHeight))
        return false;
    const int X = x / TileWidth, Y = y / TileHeight;
    return (X < NrOfCols) && (Y < NrOfRows) && FloorAt(X, Y);
}

void GameInit()
{
	Movement = MNone;
    MaxMoves = WorldParts->LevelMoves;
}

void Game()
{
	if (GameState == GSGameInit)
	{
		GameInit();
		GameState = GSGame;
	}

    if (GameState == GSGame)
    {

        //Moet in deze volgorde !!!!

        //1) als we niet moven en er zijn geen deathblocks blijf moven in de richting die we gingen
        if(!WorldParts->IsMoving())
        {
            EraseBlocksBegin(WorldParts);
            for (int X=0;X<NrOfCols;X++)
                for (int Y=0;Y<NrOfRows;Y++)
                    if(EraseBlocks(WorldParts,X,Y) > 1)
                        playEraseSound();
            EraseBlocksEnd();

            if(!DeathBlocks(WorldParts))
            switch (Movement)
            {
                case MLeft:
                    WorldParts->MoveLeft();
                    break;
                case MRight:
                    WorldParts->MoveRight();
                    break;
                case MUp:
                    WorldParts->MoveUp();
                    break;
                case MDown:
                    WorldParts->MoveDown();
                    break;
                default:
                    break;
            }
        }

        //2) Zet de richting die we willen moven en start moving zo dat ismoving true teruggeeft
        KeyPressed = false;
		if(currButtons & BUTTON_B)
		{
			playMenuBackSound();
			PreviousGameState = GameState;
			GameState = GSTitleScreenInit;
		}

		if(currButtons & BUTTON_A)
		{
			if((Movement != MNone))
			{
				playNoMovesSound();
				Movement = MNone;
				Retries--;
				if(Retries == -1)
				{
					GameState = GSGameOverInit;
					Retries = 0;
				}
				else
				{
					WorldParts->SetLevel(WorldParts->GetLevel());
					MaxMoves = WorldParts->LevelMoves;
				}
			}
		}

		if(!KeyPressed && (currButtons & BUTTON_LEFT))
		{
			if(MaxMoves > 0)
				if(!DeathBlocks(WorldParts))
					if(!WorldParts->IsMoving())
						if(WorldParts->CanMoveToLeft())
						{
							WorldParts->MoveLeft();
							Movement = MLeft;
							MaxMoves--;
							KeyPressed = true;
							playSoundDirectionMove();
						}
		}

		if(!KeyPressed && (currButtons & BUTTON_RIGHT))
		{
			if(MaxMoves > 0)
				if(!DeathBlocks(WorldParts))
					if(!WorldParts->IsMoving())
						if(WorldParts->CanMoveToRight())
						{
							WorldParts->MoveRight();
							Movement = MRight;
							MaxMoves--;
							KeyPressed = true;
							playSoundDirectionMove();
						}
		}

        if(!KeyPressed && (currButtons & BUTTON_UP))
		{
            if(MaxMoves > 0)
                if(!DeathBlocks(WorldParts))
                    if(!WorldParts->IsMoving())
                        if(WorldParts->CanMoveToUp())
                        {
                            WorldParts->MoveUp();
                            Movement = MUp;
                            MaxMoves--;
                            KeyPressed = true;
                            playSoundDirectionMove();
                        }
		}

		if(!KeyPressed && (currButtons & BUTTON_DOWN))
		{
            if(MaxMoves > 0)
                if(!DeathBlocks(WorldParts))
                    if(!WorldParts->IsMoving())
                        if(WorldParts->CanMoveToDown())
                        {
                            WorldParts->MoveDown();
                            Movement = MDown;
                            MaxMoves--;
                            KeyPressed = true;
                            playSoundDirectionMove();
                        }
        }
        
        if(LevelWon(WorldParts))
        {
            PreviousGameState = GameState;
            GameState = GSStageClearInit;
        }

        //3) anders wordt dit true als we bij 2 ni starten met moven en stopt het direct wanneer er geen moves meer over zijn
        if((MaxMoves == 0) && !WorldParts->IsMoving() && !DeathBlocks(WorldParts) && (GameState != GSStageClearInit))
        {
            playNoMovesSound();
            Movement = MNone;
            Retries--;
            if(Retries == -1)
            {
                GameState = GSGameOverInit;
                Retries = 0;
            }
            else
            {
                WorldParts->SetLevel(WorldParts->GetLevel());
                MaxMoves = WorldParts->LevelMoves;
            }
        }

        if(NoMovesLeft(WorldParts))
        {
            playNoMovesSound();
            Movement = MNone;
            Retries--;
            if(Retries == -1)
            {
                GameState = GSGameOverInit;
                Retries = 0;
            }
            else
            {
                WorldParts->SetLevel(WorldParts->GetLevel());
                MaxMoves = WorldParts->LevelMoves;
            }
        }

        WorldParts->Move();



        //what changes from frame to frame first, once: the blocks' death animation sets the remove
        //flag, and the floor follows the walls. Painting may then draw the board once a strip
        WorldParts->Animate();
        UpdateFloor(WorldParts);
        // char *Text;
		// pd->system->formatString(&Text,"Score: %d\nLevel Number: %d\nMoves Left: %d\nRetry: %d\n",Score,WorldParts->GetLevel(),MaxMoves,Retries);
        // drawTextColor(false, NULL, font, Text, strlen(Text), kASCIIEncoding, 21, 50, kColorBlack, false);
        // pd->system->realloc(Text, 0);
        //only the cells where something changed are painted again, see PaintScreenCells
        uint32_t* cells = PaintWorkCells();
        BoardCells(cells);
        PaintScreenCells(DrawGame, cells, BoardCellCovered);
        RemoveBlocks(WorldParts); // Dus wis deze blokken als er zouden zijn
    }
}
