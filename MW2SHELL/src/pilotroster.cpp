#include "pilotroster.h"

#include "debugprint.h"
#include "decomp.h"
#include "pilotrecord.h"
#include "shellglobals.h"
#include "types.h"

#ifdef MW2SHELL_PILOT_STAR
#include "mechbay.h"
#include "mechvariant.h"
#include "simhandoff.h"
#endif

#include <stdio.h>
#include <string.h>

#ifdef MW2SHELL_PILOT_STAR
// FUNCTION: MW2SHELLGBL 0x1000ea40
void FUN_1000ea40()
{
}

// FUNCTION: MW2SHELLGBL 0x1000ea50
void LoadPilotRoster()
{
	PilotRecord* pilot;
	FILE* file;
	MechS32 i;

	file = fopen("MW2REG.CFG", "rb");
	if (file == NULL) {
		for (i = 0; i < 20; i++) {
			pilot = &g_pilotRoster[i];
			pilot->m_inUse = 0;
			pilot->m_active = 0;
			if (i >= 10) {
				pilot->m_clan = 1;
			}
			else {
				pilot->m_clan = 0;
			}
			pilot->m_mission = 0;
			pilot->m_rank = 0;
			pilot->m_honor = 0;
			pilot->m_kills = 0;
			pilot->m_hits = 0;
			pilot->m_shotsFired = 0;
			pilot->m_unk0x24 = 0;
			pilot->m_unk0x48 = 0;
			pilot->m_unk0x50 = 0;
			pilot->m_unk0x4c = 0;
			pilot->m_unk0x1fc = 0;
			strcpy(pilot->m_callsign, "");
			strcpy(pilot->m_baseCallsign, "");
		}
	}
	else {
		fread(g_pilotRoster, sizeof(PilotRecord), 20, file);
		fclose(file);
	}

	for (i = 0; i < 20; i++) {
		pilot = &g_pilotRoster[i];
		pilot->m_glyph = NULL;
		if (pilot->m_inUse == 1) {
			if (pilot->m_unk0x48) {
				sprintf(pilot->m_callsign, "%s %02d", pilot->m_baseCallsign, pilot->m_unk0x48);
			}
			else {
				strcpy(pilot->m_callsign, pilot->m_baseCallsign);
			}

			if (i < 10) {
				if (!strcmp(pilot->m_baseCallsign, g_cheatCallsigns[0])) {
					SwitchCheat(0x80, 1);
				}
				if (!strcmp(pilot->m_baseCallsign, g_cheatCallsigns[1])) {
					SwitchCheat(0x81, 1);
				}
				if (!strcmp(pilot->m_baseCallsign, g_cheatCallsigns[2])) {
					FUN_10022f40();
				}
			}
		}
	}
}
#else
// FUNCTION: MW2SHELL 0x1002da80
void LoadPilotRoster()
{
	PilotRecord* pilot;
	FILE* file;
	MechS32 i;

	file = fopen("MW2REG.CFG", "rb");
	if (file == NULL) {
		for (i = 0; i < 20; i++) {
			pilot = &g_pilotRoster[i];
			pilot->m_inUse = 0;
			pilot->m_active = 0;
			if (i >= 10) {
				pilot->m_clan = 1;
			}
			else {
				pilot->m_clan = 0;
			}
			pilot->m_mission = 0;
			pilot->m_rank = 0;
			pilot->m_honor = 0;
			pilot->m_kills = 0;
			pilot->m_hits = 0;
			pilot->m_shotsFired = 0;
			pilot->m_unk0x24 = 0;
			strcpy(pilot->m_callsign, "");
		}
	}
	else {
		fread(g_pilotRoster, sizeof(PilotRecord), 20, file);
		fclose(file);
	}

	for (i = 0; i < 20; i++) {
		pilot = &g_pilotRoster[i];
		pilot->m_glyph = NULL;
	}
}

#endif

// FUNCTION: MW2SHELL 0x1002dbec
// FUNCTION: MW2SHELLGBL 0x1000ecc5
void SavePilotRoster()
{
	FILE* file;
#ifdef MW2SHELL_PILOT_STAR
	CustomStar* star;
#endif

	file = fopen("MW2REG.CFG", "wb");
	if (file == NULL) {
		ShowMessage("Error Writing Career File\n");
		return;
	}

#ifdef MW2SHELL_PILOT_STAR
	star = GetStar(0);
	if (g_currentPilot) {
		g_currentPilot->m_star = *star;
	}
#endif
	fwrite(g_pilotRoster, sizeof(PilotRecord), 20, file);
	fclose(file);
}
