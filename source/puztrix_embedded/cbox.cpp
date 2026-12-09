#include "cbox.h"
#include "helperfuncs.h"

CBox::CBox(const int PlayFieldXin,const int PlayFieldYin,const uint8_t *IMG,int ID) : CWorldPart(PlayFieldXin,PlayFieldYin)
{
    Image = IMG;
    Type = ID;
    MoveSpeedY = 2;
    MoveSpeedX = 2;
    MoveDelay = 0;
    AnimDelay = 0;
    AnimPhase = 0;
    loops = 0;
    Death = false;
    Remove = false;
}


bool CBox::CanMoveTo(const int PlayFieldXin,const int PlayFieldYin)
{
    CWorldPart *Box;
    int DiffX,DiffY;



    if ((PlayFieldXin < 0) || (PlayFieldXin >= NrOfCols) || (PlayFieldYin < 0) || (PlayFieldYin >= NrOfRows))
        return false;

    if (Type == 5)
        return false;

    DiffX = PlayFieldX - PlayFieldXin;
    DiffY = PlayFieldY - PlayFieldYin;



    Box = ParentList->GetItemFromPosPlayField(PlayFieldXin,PlayFieldYin);
    if(Box == NULL)
        return true;
    else
        return Box->CanMoveTo(Box->GetPlayFieldX()-DiffX,Box->GetPlayFieldY()-DiffY);
}


//the death animation: a block that was matched blinks five times and is then marked for removal.
//Once a frame, see CWorldPart::Animate
void CBox::Animate()
{
    if(Death)
    {
        AnimDelay++;
        if(AnimDelay == 4)
        {
            AnimDelay = 0;
            AnimPhase++;
            if (AnimPhase == 2)
            {
                AnimPhase =0;
                loops++;
                if(loops == 5)
                {
                    AnimPhase = 1;
                    Remove = true;
                }
            }
        }
    }
}

void CBox::Draw()
{
    if (Image )
    {
        if (AnimPhase == 0)
            //the block's tile out of the sheet by its row, not by moving the pointer along: a card
            //build's picture is a handle and a one bit picture is packed, and neither can be added
            //to as if it were RGB565 pixels in memory
            drawImagePart(X, Y, 0, (Type-1) * TileHeight, TileWidth, TileHeight, Image, TileWidth, true);
    }
}


void CBox::Event_Moving(int ScreenPosX,int ScreenPosY,int ScreenXi, int ScreenYi)
{

}

void CBox::Event_BeforeDraw()
{

}

void  CBox::Event_ArrivedOnNewSpot()
{
    this->MoveTo(PlayFieldX +(PlayFieldX-PreviousPlayFieldX),PlayFieldY+ (PlayFieldY-PreviousPlayFieldY),false);
}

