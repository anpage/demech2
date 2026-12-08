#include "clanhall.h"

#include "decomp.h"
#include "tmpackdatabase.h"
#include "types.h"

#include <windows.h>

// Ghost Bear's Legacy's hall. ShellWindowProc opens it on c_msgClanHall with the arguments 31st
// Century Combat's clan hall takes (31cc/clanhall.cpp), but the screen is the expansion's own: one
// clan, and no door or welcome to play. Its callback follows it at 0x1004be9f.

// STUB: MW2SHELLGBL 0x1004b8f0
void DrawClanHall(TMPackDataBase*, MechS32, MechU8, WPARAM)
{
	STUB(0x1004b8f0);
}
