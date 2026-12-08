#include "developerroom.h"

#include "archivereader.h"
#include "audiosample.h"
#include "buttonmenu.h"
#include "collection.h"
#include "decomp.h"
#include "keyboardinput.h"
#include "mainmenubutton.h"
#include "menudata.h"
#include "menuscreen.h"
#include "mousestate.h"
#include "pilotrecord.h"
#include "refreshmode.h"
#include "shellglobals.h"
#include "shellmain.h"
#include "textpages.h"
#include "tmpackdatabase.h"
#include "types.h"
#include "video.h"
#include "videodriver.h"

#include <windows.h>

// Ghost Bear's Legacy's hidden room of the developers: a picture of the team with a button on each
// of its eight members, which opens a reader on their page (the project files FERREGG1 to CANDEGG1).
// The picture and its buttons are one of three, chosen by the pilot record's m_unk0x50.

// The room's message.
enum {
	c_msgDeveloperRoom = 0x417
};

// SIZE 0x08
// A developer's page: the project file that holds its text.
struct DeveloperPage {
	MechChar* m_file;     // 0x00
	undefined4 m_unk0x04; // 0x04
};

DECOMP_SIZE_ASSERT(DeveloperPage, 0x08)

// GLOBAL: MW2SHELLGBL 0x1007b628
DeveloperPage g_developerPages[9] = {
	{"FERREGG1", 0},
	{"MAMAEGG1", 0},
	{"BURTEGG1", 0},
	{"FRANEGG1", 0},
	{"MATSEGG1", 0},
	{"FINDEGG1", 0},
	{"KINNEGG1", 0},
	{"CANDEGG1", 0},
	{NULL, 0},
};

// The buttons of the three pictures: EXIT, then the developers in g_developerPages' order.
// GLOBAL: MW2SHELLGBL 0x1007b670
MainMenuButton g_developerButtons0[10] = {
	{0, 0x1a4, 0x27f, 0x1df, {0x140, 0x1c7}, "<~EXIT"},
	{0xe4, 0x109, 0x17b, 0x18e, {0x133, 0x178}, "~Bill Ferrer"},
	{0x4d, 0x85, 0xa3, 0xf3, {0x7a, 0xd4}, "~Jack Mamais"},
	{0x1e6, 0x98, 0x238, 0x10e, {0x218, 0xd0}, "~Jack Burton"},
	{0x2b, 0xf3, 0x8c, 0x17f, {0x57, 0x138}, "~JJ Franzen"},
	{0, 0x85, 0x4d, 0xec, {0x37, 0xc0}, "~Danny Matson"},
	{0x23a, 0x98, 0x266, 0x111, {0x24e, 0xee}, "~Chad Findley"},
	{0xff, 0x4a, 0x17b, 0x108, {0x143, 0x9f}, "~Sean Kinnear"},
	{0x1ed, 0x112, 0x266, 0x182, {0x222, 0x15b}, "~Matt Candler"},
	{-1, 0, 0, 0, {0, 0}, NULL},
};

// GLOBAL: MW2SHELLGBL 0x1007b788
MainMenuButton g_developerButtons2[10] = {
	{0, 0x1a4, 0x27f, 0x1df, {0x140, 0x1c7}, "<~EXIT"},
	{0xe2, 0x106, 0x15d, 0x1a3, {0x124, 0x156}, "~Bill Ferrer"},
	{0x6b, 0x9f, 0xbe, 0x105, {0x97, 0xd6}, "~Jack Mamais"},
	{0x15e, 0x91, 0x1c6, 0x105, {0x183, 0xd6}, "~Jack Burton"},
	{0x6c, 0x106, 0xe1, 0x198, {0xb0, 0x14f}, "~JJ Franzen"},
	{0xbf, 0x90, 0xe1, 0x105, {0xdc, 0xc6}, "~Danny Matson"},
	{0x1c7, 0xa4, 0x209, 0x178, {0x1eb, 0xe6}, "~Chad Findley"},
	{0xe2, 0x93, 0x15d, 0x105, {0x12e, 0xd0}, "~Sean Kinnear"},
	{0x15e, 0x106, 0x1c6, 0x18e, {0x191, 0x14e}, "~Matt Candler"},
	{-1, 0, 0, 0, {0, 0}, NULL},
};

// GLOBAL: MW2SHELLGBL 0x1007b8a0
MainMenuButton g_developerButtons1[10] = {
	{0, 0x1a4, 0x27f, 0x1df, {0x140, 0x1c7}, "<~EXIT"},
	{0x102, 0xf8, 0x17f, 0x1a3, {0x12f, 0x174}, "~Bill Ferrer"},
	{0x1e, 0x63, 0x94, 0xf7, {0x64, 0xa6}, "~Jack Mamais"},
	{0x181, 0x46, 0x236, 0xf7, {0x1bc, 0xa4}, "~Jack Burton"},
	{0x33, 0xf8, 0xcd, 0x1a3, {0x84, 0x15b}, "~JJ Franzen"},
	{0x96, 0x3a, 0x101, 0xf7, {0xc6, 0xa0}, "~Danny Matson"},
	{0x237, 0x5a, 0x27f, 0x1a3, {0x239, 0xc3}, "~Chad Findley"},
	{0x102, 0x45, 0x17f, 0xf7, {0x141, 0xa9}, "~Sean Kinnear"},
	{0x181, 0xf8, 0x236, 0x1a3, {0x1d2, 0x169}, "~Matt Candler"},
	{-1, 0, 0, 0, {0, 0}, NULL},
};

// Set once the developers' pages are laid out; they stay for the session.
// GLOBAL: MW2SHELLGBL 0x1007b9b8
MechS32 g_developerTextLoaded = 0;

// Only ever deleted.
// GLOBAL: MW2SHELLGBL 0x1007b9bc
AudioSample* g_developerSound = NULL;

// The reader open on a developer's page, NULL while the room shows.
// GLOBAL: MW2SHELLGBL 0x1007b9c0
ArchiveReader* g_developerReader = NULL;

// GLOBAL: MW2SHELLGBL 0x100a3098
MechS32 g_developerPicture;

// GLOBAL: MW2SHELLGBL 0x100a30a0
Collection* g_developerText[8];

// GLOBAL: MW2SHELLGBL 0x100a30c0
ButtonMenu* g_developerMenu;

// The text's colours: an identity table but for 0 (none) and 1.
// GLOBAL: MW2SHELLGBL 0x100a30c8
undefined g_developerColors[0x100];

// GLOBAL: MW2SHELLGBL 0x100a31c8
MainMenuButton* g_developerButtons;

void DeveloperRoomCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32);

// FUNCTION: MW2SHELLGBL 0x1004a350
void DrawDeveloperRoom(TMPackDataBase* p_database, WPARAM)
{
	undefined4 unused = 0;
	MechS32 room;
	MechS32 i;
	MechS32 left;
	MechS32 top;
	MechS32 width;
	MechS32 height;

	room = g_currentPilot->m_unk0x50;
	g_keyboardInput->FlushKeys();
	for (i = 0; i < 0x100; i++) {
		g_developerColors[i] = i;
	}
	g_developerColors[0] = 0xff;
	g_developerColors[1] = 1;

	left = 0x55;
	top = 0x1b;
	width = 0x1d5;
	height = 430 - top;
	if (!g_developerTextLoaded) {
		for (i = 0; i < 8; i++) {
			CreateCollection(&g_developerText[i], 10, NULL, 4, NULL);
			LoadTextPages(g_developerText[i], left, top, width, height, g_developerPages[i].m_file, g_bodyFont, "");
		}
		g_developerTextLoaded = 1;
	}

	CloseAllVideos();
	switch (room) {
	case 0:
		g_developerPicture = 0x18;
		g_developerButtons = g_developerButtons0;
		break;
	case 1:
		g_developerPicture = 0x19;
		g_developerButtons = g_developerButtons1;
		break;
	case 2:
		g_developerPicture = 0x1a;
		g_developerButtons = g_developerButtons2;
		break;
	}

	g_videoDriver->LoadBackground(p_database, g_developerPicture);
	g_developerMenu = new ButtonMenu(g_videoDriver, g_defaultFont, 0, g_developerButtons, 9);
	RegisterScreenFunction(DeveloperRoomCallback);
}

// The room's frame: a developer's button opens a reader on their page, EXIT goes back to the
// clan hall.
// FUNCTION: MW2SHELLGBL 0x1004a59b
void DeveloperRoomCallback(TMPackDataBase* p_database, MechS32*, MechU8*, MechChar**, MechS32 p_msg)
{
	MechS32 result;
	MechS32 index;
	MechS32 button;

	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	if (!g_developerReader) {
		button = g_developerMenu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
		switch (button) {
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}
			index = button - 1;
			g_videoDriver->LoadBackground(p_database, 0x16);
			delete g_developerMenu;
			g_developerReader = new ArchiveReader(
				"",
				g_archiveFont,
				-1,
				FALSE,
				NULL,
				g_developerText[index],
				g_situationScreens[0].m_buttons,
				g_situationScreens[0].m_count
			);
			break;
		case 0:
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}
			p_msg = c_msgClanHall;
			break;
		default:
			break;
		}
	}
	else {
		result = g_developerReader->Run();
		if (result == c_msgQuit) {
			p_msg = c_msgQuit;
		}
		if (result == c_msgMainMenu) {
			p_msg = c_msgMainMenu;
		}
		if (result != c_msgArchive) {
			delete g_developerReader;
			g_videoDriver->LoadBackground(p_database, g_developerPicture);
			g_developerMenu = new ButtonMenu(g_videoDriver, g_defaultFont, 0, g_developerButtons, 9);
			g_developerReader = NULL;
		}
	}

done:
	if (p_msg != c_msgScreenFrame) {
		CloseAllVideos();
		delete g_developerMenu;
		if (g_developerSound) {
			g_developerSound->Stop();
			g_developerSound->~AudioSample();
			delete g_developerSound;
		}
		g_videoDriver->ClearGlyphs(1);
		PostMessage(g_gameWindow, p_msg, c_msgDeveloperRoom, 0);
		UnregisterScreenFunction(DeveloperRoomCallback);
	}
}
