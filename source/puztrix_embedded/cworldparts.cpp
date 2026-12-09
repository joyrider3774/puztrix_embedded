#include <string.h>
#include "cworldparts.h"
#include "cbox.h"
#include "levels.h"
//OffStrip, for drawing the board a strip at a time
#include "helperfuncs.h"


CWorldParts::CWorldParts()
{
	ItemCount = 0;
    LevelCount = LEVELS_COUNT;
    LevelNumber = 0;
    LevelMoves = 1;
	DisableSorting = false;
	TilesImage = NULL;
	GridDirty = true;
}

int CWorldParts::GetLevel()
{
    return LevelNumber;
}

bool CWorldParts::CanMoveToRight()
{
    int Teller;
    for(Teller=0;Teller<ItemCount;Teller++)
        if(Items[Teller]->GetType() != 5)
        if(Items[Teller]->CanMoveTo(Items[Teller]->GetPlayFieldX()+1,Items[Teller]->GetPlayFieldY()))
            return true;

    return false;
}

bool CWorldParts::CanMoveToUp()
{
    int Teller;
    for(Teller=0;Teller<ItemCount;Teller++)
        if(Items[Teller]->CanMoveTo(Items[Teller]->GetPlayFieldX(),Items[Teller]->GetPlayFieldY()-1))
            return true;
    return false;
}

bool CWorldParts::CanMoveToDown()
{
    int Teller;
    for(Teller=0;Teller<ItemCount;Teller++)
        if(Items[Teller]->CanMoveTo(Items[Teller]->GetPlayFieldX(),Items[Teller]->GetPlayFieldY()+1))
            return true;
    return false;
}

bool CWorldParts::CanMoveToLeft()
{
    int Teller;
    for(Teller=0;Teller<ItemCount;Teller++)
        if(Items[Teller]->CanMoveTo(Items[Teller]->GetPlayFieldX()-1,Items[Teller]->GetPlayFieldY()))
            return true;
    return false;
}

void CWorldParts::SetLevel(int aLevelNumber)
{
    if ((aLevelNumber > 0) && (aLevelNumber <= LevelCount))
    {
        LevelNumber = aLevelNumber;
        LoadLevel();
    }
    else
    {
        RemoveAll();
        LevelNumber = 0;
        LevelMoves = 0;
    }
}

bool CWorldParts::IsMoving()
{
    int Teller;
    for (Teller=0;Teller<ItemCount;Teller++)
        if(Items[Teller]->IsMoving)
            return true;
    return false;
}

void CWorldParts::IncLevel()
{
    if(LevelNumber < LevelCount)
    {
        LevelNumber++;
        LoadLevel();
    }
}

void CWorldParts::DecLevel()
{
    if(LevelNumber > 1)
    {
        LevelNumber--;
        LoadLevel();
    }
}

void CWorldParts::AssignImage(const uint8_t *Image)
{
    int Teller;
    TilesImage = Image;
    for (Teller=0;Teller<ItemCount;Teller++)
        Items[Teller]->AssignImage(Image);
}

void CWorldParts::RemoveAll()
{
	GridDirty = true;
	int Teller;
	for (Teller=0;Teller<ItemCount;Teller++)
	{
		delete Items[Teller];
		Items[Teller] = NULL;
	}
	ItemCount=0;
}
void CWorldParts::Remove(int PlayFieldXin,int PlayFieldYin)
{
	GridDirty = true;
	int Teller1,Teller2;
	for (Teller1=0;Teller1<ItemCount;Teller1++)
	{
		if ((Items[Teller1]->GetPlayFieldX() == PlayFieldXin) && (Items[Teller1]->GetPlayFieldY() == PlayFieldYin))
		{
			delete Items[Teller1];
			for (Teller2=Teller1;Teller2<ItemCount-1;Teller2++)
				Items[Teller2] = Items[Teller2+1];
			ItemCount--;
			Teller1--;
		}
	}
}

void CWorldParts::Remove(int PlayFieldXin,int PlayFieldYin,int Type)
{
	GridDirty = true;
	int Teller1,Teller2;
	for (Teller1=0;Teller1<ItemCount;Teller1++)
	{
		if ((Items[Teller1]->GetPlayFieldX() == PlayFieldXin) && (Items[Teller1]->GetPlayFieldY() == PlayFieldYin) && (Items[Teller1]->GetType() == Type))
		{
			delete Items[Teller1];
			for (Teller2=Teller1;Teller2<ItemCount-1;Teller2++)
				Items[Teller2] = Items[Teller2+1];
			ItemCount--;
			Teller1--;
		}
	}
}


void CWorldParts::Add(CWorldPart *WorldPart)
{
	GridDirty = true;
	if( ItemCount < NrOfRows*NrOfCols )
	{
		WorldPart->ParentList = this;
		Items[ItemCount] = WorldPart;
		ItemCount++;
		//SortY();
	}
}


void CWorldParts::Sort()
{
	GridDirty = true;
	int Teller1,Teller2,Index;
	CWorldPart *Part;
	if (!DisableSorting)
	{
		for (Teller1 = 1; Teller1 <ItemCount;Teller1++)
		{
			Index = Items[Teller1]->GetZ();
			Part = Items[Teller1];
			Teller2 = Teller1;
			while ((Teller2 > 0) && (Items[Teller2-1]->GetZ() > Index))
			{
				Items[Teller2] = Items[Teller2 - 1];
				Teller2--;
			}
			Items[Teller2] = Part;
		}
	}

}

void CWorldParts::SortY()
{
	GridDirty = true;
	int Teller1,Teller2,Index;
	CWorldPart *Part;
	if (!DisableSorting)
	{
		for (Teller1 = 1; Teller1 <ItemCount;Teller1++)
		{
			Index = Items[Teller1]->GetPlayFieldY();
			Part = Items[Teller1];
			Teller2 = Teller1;
			while ((Teller2 > 0) && (Items[Teller2-1]->GetPlayFieldY() < Index))
			{
				Items[Teller2] = Items[Teller2 - 1];
				Teller2--;
			}
			Items[Teller2] = Part;
		}
	}

}

const uint8_t*  CWorldParts::GetAssignedImage()
{
    return TilesImage;
}

bool CWorldParts::LoadLevel()
{
    int x,y,type;
    if ((LevelNumber <= LevelCount) && (LevelNumber > 0))
    {
        RemoveAll();
        DisableSorting = true;
        //read straight from the flash data in levels.h, one byte at a time, so only
        //the blocks of the current level end up in memory
        const uint8_t *Level = levels_data + (LevelNumber-1)*LEVELS_LEVEL_SIZE;
        LevelMoves = PLATFORM_READ_BYTE(Level);
        for(y=0;y<NrOfRows;y++)
            for(x=0;x<NrOfCols;x++)
            {
                type = PLATFORM_READ_BYTE(Level + 1 + (y*NrOfCols) + x);
                if(type !=0)
                    Add( new CBox(x,y,TilesImage,type));
            }
        DisableSorting = false;
        return true;
    }
    return false;
}

void CWorldParts::Move()
{
	int Teller;
	for (Teller=0;Teller<ItemCount;Teller++)
		Items[Teller]->Move();
}

void CWorldParts::MoveDown()
{
	int Teller;
	for (Teller=0;Teller<ItemCount;Teller++)
		Items[Teller]->MoveDown();
}

void CWorldParts::MoveLeft()
{
	int Teller;
	for (Teller=0;Teller<ItemCount;Teller++)
		Items[Teller]->MoveLeft();
}

void CWorldParts::MoveRight()
{
	int Teller;
	for (Teller=0;Teller<ItemCount;Teller++)
		Items[Teller]->MoveRight();
}

void CWorldParts::MoveUp()
{
	int Teller;
	for (Teller=0;Teller<ItemCount;Teller++)
		Items[Teller]->MoveUp();
}

//once a frame, before the screen is painted, see CWorldPart::Animate
void CWorldParts::Animate()
{
	for (int Teller=0;Teller<ItemCount;Teller++)
		Items[Teller]->Animate();
}

void CWorldParts::Draw()
{
	int Teller;
	for (Teller=0;Teller<ItemCount;Teller++)
	{
	    //called once for every strip of the screen where it is put together in strips: a block
	    //that is not in the strip being drawn is passed over without asking the drawing calls
	    if (OffPaint(Items[Teller]->GetX(), Items[Teller]->GetY(), TileWidth, TileHeight))
	        continue;
	    if((Items[Teller]->GetPlayFieldX() >= 0) && (Items[Teller]->GetPlayFieldX() <= NrOfCols) &&
           (Items[Teller]->GetPlayFieldY() >= 0) && (Items[Teller]->GetPlayFieldY() <= NrOfRows))
           {
                Items[Teller]->Draw();
           }
	}
}

//The first block in Items on a cell. It searched every block on every call, and finding out whether a
//block can move asks it again for every block in the way, for every block, at the start of a move,
//on every step of one and on every still frame after it: on the GBA that held moves below the frame
//rate. The answer comes from Grid now, laid out again (the same first block a search would find)
//only after something moved or the order changed, which keeps it exactly what it was
CWorldPart* CWorldParts::GetItemFromPosPlayField(int PlayFieldXin,int PlayFieldYin)
{
    if ((PlayFieldXin < 0) || (PlayFieldXin >= NrOfCols) || (PlayFieldYin < 0) || (PlayFieldYin >= NrOfRows))
    {
        //no block stands off the board, but the search never assumed so
        for (int Teller=0;Teller<ItemCount;Teller++)
            if((Items[Teller]->GetPlayFieldX() == PlayFieldXin) && (Items[Teller]->GetPlayFieldY() == PlayFieldYin))
                return Items[Teller];
        return NULL;
    }
    if (GridDirty)
    {
        memset(Grid, 0, sizeof(Grid));
        for (int Teller=0;Teller<ItemCount;Teller++)
        {
            const int x = Items[Teller]->GetPlayFieldX(), y = Items[Teller]->GetPlayFieldY();
            if ((x >= 0) && (x < NrOfCols) && (y >= 0) && (y < NrOfRows) && !Grid[y][x])
                Grid[y][x] = Items[Teller];
        }
        GridDirty = false;
    }
    return Grid[PlayFieldYin][PlayFieldXin];
}


CWorldParts::~CWorldParts()
{
	int Teller;
	for (Teller=0;Teller<ItemCount;Teller++)
	{
		delete Items[Teller];
		Items[Teller] = NULL;
	}
}


