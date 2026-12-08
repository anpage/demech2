#include "buttonmenu.h"
#include "decomp.h"
#include "font.h"
#include "menudata.h"
#include "menuscreen.h"
#include "mousestate.h"
#include "pilotrecord.h"
#include "pilotroster.h"
#include "refreshmode.h"
#include "shellglobals.h"
#include "shellmain.h"
#include "tmpackdatabase.h"
#include "types.h"
#include "video.h"
#include "videodriver.h"

#include <string.h>
#include <windows.h>

// Ghost Bear's Legacy's honour roll: the ten best callsigns by honour, kept in the pilot roster's
// last ten records, with the current pilot's added when they aren't among them.

// The honour roll's message, GBL's use of 31st Century Combat's c_msgEndingVideo.
enum {
	c_msgHonorRoll = 0x416
};

// SIZE 0x14
// A line of the honour roll.
struct HonorEntry {
	MechChar m_callsign[0x10]; // 0x00
	MechS32 m_honor;           // 0x10
};

DECOMP_SIZE_ASSERT(HonorEntry, 0x14)

// The number of lines in g_honorEntries.
// GLOBAL: MW2SHELLGBL 0x1006e3e8
MechS32 g_honorCount = 0;

// The honour roll as saved: the roster's records from the eleventh on.
// GLOBAL: MW2SHELLGBL 0x1006e3ec
PilotRecord* g_honorRoll = NULL;

// GLOBAL: MW2SHELLGBL 0x1006e3f0
ButtonMenu* g_honorMenu = NULL;

// The saved roll's ten lines and the current pilot's.
// GLOBAL: MW2SHELLGBL 0x1009f430
HonorEntry g_honorEntries[11];

// The text's colours: an identity table.
// GLOBAL: MW2SHELLGBL 0x1009f510
undefined g_honorColors[0x100];

void HonorRollCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32);

// FUNCTION: MW2SHELLGBL 0x100345f0
void DrawHonorLine(MechS32 p_index, MechChar* p_text, undefined* p_colors)
{
	TextGlyph* glyph;

	glyph = g_textFont->AddText(0xc6, p_index * 0x17 + 0x91, p_text, p_colors);
}

// Takes the saved roll's lines, then the current pilot's unless the roll has them already.
// FUNCTION: MW2SHELLGBL 0x10034631
void CollectHonorEntries()
{
	MechU8 found;
	MechS32 i;

	found = FALSE;
	g_honorCount = 0;
	for (i = 0; g_honorRoll[i].m_inUse == 1 && i < 10; i++) {
		if (!strcmp(g_honorRoll[i].m_baseCallsign, g_currentPilot->m_baseCallsign) &&
			g_honorRoll[i].m_honor == g_currentPilot->m_honor) {
			found = TRUE;
		}

		strcpy(g_honorEntries[g_honorCount].m_callsign, g_honorRoll[i].m_baseCallsign);
		g_honorEntries[g_honorCount].m_honor = g_honorRoll[i].m_honor;
		g_honorCount++;
	}

	if (!found) {
		strcpy(g_honorEntries[g_honorCount].m_callsign, g_currentPilot->m_baseCallsign);
		g_honorEntries[g_honorCount].m_honor = g_currentPilot->m_honor;
		g_honorCount++;
	}
}

// FUNCTION: MW2SHELLGBL 0x10034788
void SwapHonorEntries(HonorEntry* p_first, HonorEntry* p_second)
{
	HonorEntry entry;

	strcpy(entry.m_callsign, p_first->m_callsign);
	entry.m_honor = p_first->m_honor;
	strcpy(p_first->m_callsign, p_second->m_callsign);
	p_first->m_honor = p_second->m_honor;
	strcpy(p_second->m_callsign, entry.m_callsign);
	p_second->m_honor = entry.m_honor;
}

// Orders the lines by honour, swapping each with the first later one that has more.
// FUNCTION: MW2SHELLGBL 0x100347e9
void SortHonorEntries()
{
	MechS32 i;
	MechS32 j;

	for (i = 0; i < g_honorCount; i++) {
		for (j = i + 1; j < g_honorCount && g_honorEntries[j].m_honor <= g_honorEntries[i].m_honor; j++) {
		}

		if (j < g_honorCount && g_honorEntries[j].m_honor > g_honorEntries[i].m_honor) {
			SwapHonorEntries(&g_honorEntries[i], &g_honorEntries[j]);
		}
	}
}

// Keeps the ten best lines in the roster and saves it.
// FUNCTION: MW2SHELLGBL 0x100348b7
void SaveHonorRoll()
{
	MechS32 i;

	for (i = 0; i < 10; i++) {
		g_honorRoll[i].m_inUse = 0;
	}

	for (i = 0; i < 10 && i < g_honorCount; i++) {
		strcpy(g_honorRoll[i].m_baseCallsign, g_honorEntries[i].m_callsign);
		g_honorRoll[i].m_honor = g_honorEntries[i].m_honor;
		g_honorRoll[i].m_inUse = 1;
	}

	SavePilotRoster();
}

// FUNCTION: MW2SHELLGBL 0x10034997
void DrawHonorEntries()
{
	MechS32 i;

	for (i = 0; i < g_honorCount; i++) {
		DrawHonorLine(i, g_honorEntries[i].m_callsign, g_honorColors);
	}
}

// FUNCTION: MW2SHELLGBL 0x100349ed
void DrawHonorRoll(TMPackDataBase* p_database, MechS32, char**, WPARAM)
{
	MechS32 i;

	for (i = 0; i < 0x100; i++) {
		g_honorColors[i] = i;
	}

	g_videoDriver->LoadBackground(p_database, g_hallOfHonorScreens[0].m_picture);
	g_honorMenu = new ButtonMenu(g_videoDriver, g_defaultFont, 0, g_hallOfHonorScreens[0].m_buttons, 11);
	g_honorRoll = &g_pilotRoster[10];

	CollectHonorEntries();
	SortHonorEntries();
	SaveHonorRoll();
	DrawHonorEntries();
	CloseAllVideos();
	RegisterScreenFunction(HonorRollCallback);
}

// The honour roll's frame: its one button goes back to the clan hall.
// FUNCTION: MW2SHELLGBL 0x10034b09
void HonorRollCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32 p_msg)
{
	MechS32 button;

	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	button = g_honorMenu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
	switch (button) {
	case 0:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgClanHall;
		break;
	default:
		break;
	}

done:
	if (p_msg != c_msgScreenFrame) {
		CloseAllVideos();
		delete g_honorMenu;
		g_videoDriver->ClearGlyphs(1);
		PostMessage(g_gameWindow, p_msg, c_msgHonorRoll, 0);
		UnregisterScreenFunction(HonorRollCallback);
	}
}
