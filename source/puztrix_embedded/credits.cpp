#include <cstring>
#include <stdio.h>
#include "credits.h"
#include "commonvars.h"
#include "helperfuncs.h"
#include "sound.h"

//the title, the menu frame and the credits over the background, see PaintScreen: only drawing, it may be
//called once for every strip of the screen
static void DrawCredits()
{
	drawImageRLETransparent(18, 1, puztrixtextwidth, puztrixtextheight, IMGPuztrixText);
	drawImageRLETransparent(17, 29, titlekaderwidth, titlekaderheight, IMGTitlescreenKader);
	drawImageRLETransparent(1, 110, willemssofttextwidth, willemssofttextheight, IMGWillemsSoftText);
    char Text[130];
	snprintf(Text, 130, "Created by\nWillems Davy\n\nRemake of:\ngravnic\npart of puznic\n(Nintendo NES)");
    tftPrint(22, 33, Text, strlen(Text), ColorForeground, ColorForeground, 1);
}

void CreditsInit()
{

}

void Credits()
{
	if (GameState == GSCreditsInit)
	{
		CreditsInit();
		GameState = GSCredits;
	}
    if (GameState == GSCredits)
    {
	    if ((currButtons & BUTTON_A || currButtons & BUTTON_B) && !(prevButtons & BUTTON_A || prevButtons & BUTTON_B))
		{
			PreviousGameState = GameState;
            playMenuBackSound();
            GameState = GSTitleScreenInit;
        }
		//painted once when it is first shown, nothing on it changes, see PaintScreenWhen
        PaintScreenWhen(DrawCredits, 0);
    }
}
