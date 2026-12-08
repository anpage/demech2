#include "windowstate.h"

#include "decomp.h"
#include "types.h"

#include <windows.h>

// The shell window's state. The original keeps these in this object's data, between joystick.c's
// and mw2prj.c's.

// The window class name.
#ifdef MW2SHELL_GBL_WINDOW_CLASS
// GLOBAL: MW2SHELLGBL 0x100681d0
char g_windowClassName[0x14] = "Ghost Bear's Legacy";
#else
// GLOBAL: MW2SHELL 0x1006a9c0
char g_windowClassName[0x10] = "MECHWARRIOR 2";
#endif

// GLOBAL: MW2SHELL 0x1006a9d0
// GLOBAL: MW2SHELLGBL 0x100681e4
MechS32 g_windowActive = 1;

// Whether the game is paused: ToggleFullScreen then leaves the timer paused, and
// AdjustWindowSize shows the cursor in a window and hides it full screen. The simulator's copy of
// the refresh mode code reads its pause flag here (g_simPaused); the shell never sets it.
// GLOBAL: MW2SHELL 0x1006a9d8
// GLOBAL: MW2SHELLGBL 0x100681ec
MechS32 g_paused = 0;

// GLOBAL: MW2SHELL 0x1006a9dc
// GLOBAL: MW2SHELLGBL 0x100681f0
MechU32 g_quickTips = 1;

// GLOBAL: MW2SHELL 0x1006a9e0
// GLOBAL: MW2SHELLGBL 0x100681f4
MechS32 g_showDialog = 1;

// GLOBAL: MW2SHELL 0x1006a9e4
// GLOBAL: MW2SHELLGBL 0x100681f8
MechS32 g_menuVisible = 0;

// GLOBAL: MW2SHELL 0x1006a9e8
// GLOBAL: MW2SHELLGBL 0x100681fc
MechS32 g_helpRegistered = 0;

// GLOBAL: MW2SHELL 0x1006a9ec
// GLOBAL: MW2SHELLGBL 0x10068200
MechS32 g_menuDialogOpen = 0;

// GLOBAL: MW2SHELL 0x1006a9f0
// GLOBAL: MW2SHELLGBL 0x10068204
MechS32 g_littleMovies = MW2SHELL_LITTLE_MOVIES;

// GLOBAL: MW2SHELL 0x1006a9f4
// GLOBAL: MW2SHELLGBL 0x10068208
HANDLE g_primaryHeap = NULL;

// GLOBAL: MW2SHELL 0x100965d8
// GLOBAL: MW2SHELLGBL 0x100a3d28
MechS32 g_windowHeight;

// GLOBAL: MW2SHELL 0x100965dc
// GLOBAL: MW2SHELLGBL 0x100a3d2c
MechS32 g_windowWidth;

// GLOBAL: MW2SHELL 0x100965e0
// GLOBAL: MW2SHELLGBL 0x100a3d30
HINSTANCE g_module;

// GLOBAL: MW2SHELL 0x100965f0
// GLOBAL: MW2SHELLGBL 0x100a3d40
HMENU g_windowMenu;

// Always 0. Where the simulator's copy of AdjustWindowSize calls this, it asks for a field of
// the entry for id 4 of its menu list. That field has no name yet, so this keeps its placeholder.
// FUNCTION: MW2SHELL 0x1003bf90
// FUNCTION: MW2SHELLGBL 0x10025b70
undefined4 FUN_1003bf90(MechS32 p_unk0x00)
{
	return 0;
}
