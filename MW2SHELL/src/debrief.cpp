#include "debrief.h"

#include "archivereader.h"
#ifdef MW2SHELL_GBL_DEBRIEF
#include "audiosample.h"
#endif
#include "buttonmenu.h"
#include "campaignmission.h"
#include "collection.h"
#include "customstar.h"
#include "decomp.h"
#include "font.h"
#include "keyboardinput.h"
#include "mainmenubutton.h"
#include "mechbay.h"
#include "mechchassis.h"
#include "mechvariant.h"
#include "menudata.h"
#include "menuscreen.h"
#ifdef MW2SHELL_VIDEO_CHAINS
#include "missionrecord.h"
#endif
#ifdef MW2SHELL_GBL_DEBRIEF
#include "missionui.h"
#endif
#include "mousestate.h"
#include "options.h"
#include "page.h"
#include "pilotrecord.h"
#include "pilotroster.h"
#include "refreshmode.h"
#include "shellglobals.h"
#include "shellmain.h"
#ifdef MW2SHELL_VIDEO_CHAINS
#include "soundconfig.h"
#endif
#include "stringutil.h"
#include "textpages.h"
#include "tmpackdatabase.h"
#include "types.h"
#include "video.h"
#include "videodriver.h"
#ifdef MW2SHELL_GBL_DEBRIEF
#include "windowstate.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// SIZE 0x34
// One objective of the mission results.
struct MissionObjective {
	MechS32 m_status;             // 0x00 — 0 failed, 1 successful
	MechS32 m_type;               // 0x04 — 1 primary, 2 secondary, 4 tertiary, 8 return
	undefined4 m_unk0x08;         // 0x08 — the simulator's; the debriefing doesn't read it
	MechS32 m_time;               // 0x0c — in seconds, negative when never reached
	undefined4 m_unk0x10;         // 0x10 — the simulator's; the debriefing doesn't read it
	MechChar m_description[0x20]; // 0x14
};

// SIZE 0x9d4
// The simulator's mission results (MW2MSN.CFG).
struct MissionResults {
	undefined4 m_unk0x00;              // 0x00 — the simulator's; the debriefing doesn't read it
	MechS32 m_objectiveCount;          // 0x04
	undefined4 m_unk0x08;              // 0x08 — the simulator's; the debriefing doesn't read it
	undefined4 m_unk0x0c;              // 0x0c — the simulator's; the debriefing doesn't read it
	MechS32 m_outcome;                 // 0x10 — 2 completed, 3 failed
	MissionObjective m_objectives[48]; // 0x14
};

#pragma pack(1)
// SIZE 0x50
// The simulator's career record (MW2CAR.CFG): the last mission's statistics. The simulator
// counts a kill in the "direct" members when the player made it, and in the totals for every
// enemy destroyed; the debriefing prints them in that order.
struct CareerRecord {
	undefined m_unk0x00[0x07 - 0x00]; // 0x00 — the simulator's; the debriefing doesn't read it
	MechU16 m_directMechKills;        // 0x07
	undefined m_unk0x09[0x13 - 0x09]; // 0x09 — the simulator's; the debriefing doesn't read it
	MechU16 m_shotsFired;             // 0x13
	MechU16 m_hits;                   // 0x15
#ifdef MW2SHELL_GBL_DEBRIEF
	undefined m_unk0x17[0x1d - 0x17]; // 0x17 — the simulator's; the debriefing doesn't read it
	MechU8 m_unk0x1d;                 // 0x1d — the death video needs bit 2 set and bit 1 clear
#else
	undefined m_unk0x17[0x1e - 0x17]; // 0x17 — the simulator's; the debriefing doesn't read it
#endif
	MechU16 m_mechKills;              // 0x1e
	undefined m_unk0x20[0x34 - 0x20]; // 0x20 — the simulator's; the debriefing doesn't read it
	MechU16 m_wingmenLost;            // 0x34
	undefined m_unk0x36[0x44 - 0x36]; // 0x36 — the simulator's; the debriefing doesn't read it
	MechU16 m_directVehicleKills;     // 0x44
	undefined m_unk0x46[0x4a - 0x46]; // 0x46 — the simulator's; the debriefing doesn't read it
	MechU16 m_vehicleKills;           // 0x4a
	undefined m_unk0x4c[0x50 - 0x4c]; // 0x4c — the simulator's; the debriefing doesn't read it
};
#pragma pack()

DECOMP_SIZE_ASSERT(MissionObjective, 0x34)
DECOMP_SIZE_ASSERT(MissionResults, 0x9d4)
DECOMP_SIZE_ASSERT(CareerRecord, 0x50)

#ifdef MW2SHELL_GBL_DEBRIEF
// The videos of the ranks a trial earns, by rank: the first two share one, and from the sixth rank on
// the sixth plays, so nothing plays the seventh.
// GLOBAL: MW2SHELLGBL 0x1006deb8
MechChar* g_rankVideos[7] = {"rankia", "rankia", "rankib", "rankic", "rankid", "rankie", "rankif"};
#endif

// The debriefing screen.
// GLOBAL: MW2SHELL 0x1005b040
// GLOBAL: MW2SHELLGBL 0x1006ded4
ButtonMenu* g_debriefMenu = NULL;

// GLOBAL: MW2SHELL 0x1005b044
// GLOBAL: MW2SHELLGBL 0x1006ded8
Page* g_debriefPage = NULL;

#ifdef MW2SHELL_GBL_DEBRIEF
// The first page of the aftermath's text, taken out of its list.
// GLOBAL: MW2SHELLGBL 0x1006dedc
Page* g_aftermathPage = NULL;

// The mission's statistics, beside the debriefing's text.
// GLOBAL: MW2SHELLGBL 0x1006dee0
Page* g_debriefStatsPage = NULL;
#endif

// GLOBAL: MW2SHELL 0x1005b048
// GLOBAL: MW2SHELLGBL 0x1006dee4
Collection* g_debriefPages = NULL;

#ifdef MW2SHELL_GBL_DEBRIEF
// The same text laid out for the aftermath reader.
// GLOBAL: MW2SHELLGBL 0x1006dee8
Collection* g_aftermathPages = NULL;

// The page sound's data, then the mission's sound's.
// GLOBAL: MW2SHELLGBL 0x1006deec
void* g_debriefSoundData = NULL;

// The mission's sound (MissionRecord::m_unk0x10), which the fourth button plays with the video.
// GLOBAL: MW2SHELLGBL 0x1006def0
AudioSample* g_debriefSound = NULL;

// GLOBAL: MW2SHELLGBL 0x1006def4
void* g_debriefLoopData = NULL;

// The screen's looping sound, item 0x7a of the screen's database.
// GLOBAL: MW2SHELLGBL 0x1006def8
AudioSample* g_debriefLoop = NULL;

// Set once the mission's outcome has been scored for the pilot, until the screen is left.
// GLOBAL: MW2SHELLGBL 0x1006defc
MechU8 g_debriefScored = FALSE;
#endif

#ifdef MW2SHELL_VIDEO_CHAINS
// The video of the mission's second or third list playing, -1 before the first.
// GLOBAL: MW2SHELLGBL 0x1006df00
MechS32 g_debriefVideoIndex = -1;

// The mission the debriefing is of, an index into g_missionRecords.
// GLOBAL: MW2SHELLGBL 0x1009cd14
MechS32 g_debriefMission;
#endif

// The aftermath reader, while it is open.
// GLOBAL: MW2SHELL 0x1005b04c
// GLOBAL: MW2SHELLGBL 0x1006df04
ArchiveReader* g_aftermathReader = NULL;

#ifdef MW2SHELL_GBL_DEBRIEF
// Set while a button is under the mouse: its video shows its highlighted frame.
// GLOBAL: MW2SHELLGBL 0x1006df08
MechU8 g_debriefHighlight = FALSE;

// Set while the fourth button replays the debriefing video, which is rewound once it ends.
// GLOBAL: MW2SHELLGBL 0x1006df0c
MechU8 g_debriefVideoReplaying = FALSE;

// GLOBAL: MW2SHELLGBL 0x1009cd10
MechS32 g_debriefSoundSize;

// GLOBAL: MW2SHELLGBL 0x1009e3a0
MechS32 g_debriefLoopSize;

// The colors of the statistics page: an identity map but for 0, which maps to 0xff.
// GLOBAL: MW2SHELLGBL 0x1009acb0
undefined g_debriefStatsColors[0x100];

// The text ahead of the debriefing's: the rank the mission earned.
// GLOBAL: MW2SHELLGBL 0x1009adb0
MechChar g_debriefRankText[0x1000];

// GLOBAL: MW2SHELLGBL 0x100995f0
MechChar g_debriefRankLine[0x1000];

// Cleared with the others, never written.
// GLOBAL: MW2SHELLGBL 0x1009cf98
MechChar g_unk0x1009cf98[0x1000];
#endif

// The debriefing's text buffers.
// GLOBAL: MW2SHELL 0x10076860
// GLOBAL: MW2SHELLGBL 0x10099570
MechChar g_objectiveStatus[0x80];

// GLOBAL: MW2SHELL 0x100768e0
// GLOBAL: MW2SHELLGBL 0x1009e3a8
MechChar g_debriefText[0x1000];

// The mission's objectives, in the order CompareObjectives sorts them.
// GLOBAL: MW2SHELL 0x100778e0
// GLOBAL: MW2SHELLGBL 0x1009a5f0
MissionObjective* g_sortedObjectives[48];

// GLOBAL: MW2SHELL 0x100779a0
// GLOBAL: MW2SHELLGBL 0x1009a6b0
MechChar g_objectiveLine[0x400];

// GLOBAL: MW2SHELL 0x10077da0
// GLOBAL: MW2SHELLGBL 0x1009aab0
MechChar g_careerHonor[0x200];

// The pilot as the mission found them, restored by a replay.
// GLOBAL: MW2SHELL 0x10077fa0
// GLOBAL: MW2SHELLGBL 0x1009bdb0
PilotRecord g_pilotBeforeMission;

// An identity color map (0 maps to 0xff) that BuildDebriefText builds and nothing reads.
// GLOBAL: MW2SHELL 0x10077fe0
// GLOBAL: MW2SHELLGBL 0x1009bfb8
undefined g_unk0x10077fe0[0x100];

// GLOBAL: MW2SHELL 0x100780e0
// GLOBAL: MW2SHELLGBL 0x1009c0b8
MissionResults g_missionResults;

// GLOBAL: MW2SHELL 0x10078ab8
// GLOBAL: MW2SHELLGBL 0x1009ca90
MechChar g_objectiveDescription[0x80];

// GLOBAL: MW2SHELL 0x10078b38
// GLOBAL: MW2SHELLGBL 0x1009cb10
MechChar g_honorPoints[0x200];

// GLOBAL: MW2SHELL 0x10078d38
// GLOBAL: MW2SHELLGBL 0x1009cd18
MechChar g_objectiveType[0x80];

// GLOBAL: MW2SHELL 0x10078db8
// GLOBAL: MW2SHELLGBL 0x1009cd98
MechChar g_skillName[0x200];

// GLOBAL: MW2SHELL 0x10078fb8
// GLOBAL: MW2SHELLGBL 0x1009df98
MechChar g_careerHonorLine[0x200];

// GLOBAL: MW2SHELL 0x100791b8
// GLOBAL: MW2SHELLGBL 0x1009e1a0
MechChar g_honorLine[0x200];

// GLOBAL: MW2SHELL 0x100793b8
// GLOBAL: MW2SHELLGBL 0x1009f3b0
MechChar g_objectiveTime[0x80];

void MissionDebriefCallback(TMPackDataBase*, MechS32* p_campaign, MechU8*, MechChar** p_scenario, MechS32 p_msg);

// Returns TRUE when one of the options that makes a trial easier is set.
// FUNCTION: MW2SHELL 0x10001000
// FUNCTION: MW2SHELLGBL 0x10030ff0
MechU8 HasEasyOptions()
{
	if (g_difficultyConfig.m_unlimitedAmmo == 1) {
		return TRUE;
	}
	if (g_difficultyConfig.m_invulnerability == 1) {
		return TRUE;
	}
	if (!g_difficultyConfig.m_collisionDamage) {
		return TRUE;
	}

	return FALSE;
}

// The qsort order of the debriefing's objectives: by the time they were reached, the ones never
// reached last.
// FUNCTION: MW2SHELL 0x10001056
// FUNCTION: MW2SHELLGBL 0x10031046
int CompareObjectives(const void* p_a, const void* p_b)
{
	MissionObjective** a = (MissionObjective**) p_a;
	MissionObjective** b = (MissionObjective**) p_b;
	MissionObjective* first = *a;
	MissionObjective* second = *b;

	if (first->m_time < 0) {
		return 1;
	}
	if (second->m_time < 0) {
		return -1;
	}
	if (second->m_time < first->m_time) {
		return 1;
	}
	if (second->m_time > first->m_time) {
		return -1;
	}

	return 0;
}

// A debriefing text: 31st Century Combat's or Ghost Bear's Legacy's.
#ifdef MW2SHELL_DEBRIEF_COLUMNS
#define DEBRIEF_TEXT(p_31cc, p_gbl) p_gbl
#else
#define DEBRIEF_TEXT(p_31cc, p_gbl) p_31cc
#endif

// Appends the honor breakdown of the mission to p_text and returns the honor it earns.
// FUNCTION: MW2SHELL 0x100010ed
// FUNCTION: MW2SHELLGBL 0x100310dd
MechS32 AppendHonorBreakdown(
	DifficultyConfig* p_difficulty,
	CareerRecord* p_career,
	MissionResults* p_results,
	MechChar* p_text
)
{
	MechS32 honor = 0;
	MissionObjective* objective = NULL;
	MechS32 points = 5000;
	MechS32 i;
	MechS32 width;
	MechS32 secondary;
	MechS32 tertiary;
	CustomStar* star;
	MechS32 tons;
	MechDouble hit;
	MechS32 hitBonus;
	MechDouble multiplier;
	MechS32 bonus;

	for (i = 0; i < p_results->m_objectiveCount; i++) {
		objective = &p_results->m_objectives[i];
		if (objective->m_type == 1 && objective->m_status == 0) {
			points = 0;
		}
	}

	sprintf(g_honorPoints, "%d", points);
	width = g_bodyFont->GetTextWidth(g_honorPoints);
	sprintf(
		g_honorLine,
		DEBRIEF_TEXT("\\nMission Completion:\\g%03d\\b%03d%s\\n", "Mission Completion:\\g%03d\\b%03d%s\\n"),
		350,
		width,
		g_honorPoints
	);
	strcat(p_text, g_honorLine);
	honor += points;

	secondary = 0;
	tertiary = 0;
	for (i = 0; i < p_results->m_objectiveCount; i++) {
		objective = &p_results->m_objectives[i];
		switch (objective->m_type) {
		case 2:
			if (objective->m_status == 1) {
				secondary++;
			}
			break;
		case 4:
			if (objective->m_status == 1) {
				tertiary++;
			}
			break;
		default:
			break;
		}
	}

	if (secondary > 0) {
		points = secondary * 1500;
		honor += points;
		sprintf(g_honorPoints, "%d", points);
		width = g_bodyFont->GetTextWidth(g_honorPoints);
		sprintf(
			g_honorLine,
			"Secondary Objective Completed:\\t\\t%d\\t(x%d)\\g%03d\\b%03d%s\\n",
			1500,
			secondary,
			350,
			width,
			g_honorPoints
		);
		strcat(p_text, g_honorLine);
	}

	if (tertiary > 0) {
		points = tertiary * 500;
		honor += points;
		sprintf(g_honorPoints, "%d", points);
		width = g_bodyFont->GetTextWidth(g_honorPoints);
		sprintf(
			g_honorLine,
			"Tertiary Objective Completed:\\t\\t%d\\t(x%d)\\g%03d\\b%03d%s\\n",
			500,
			tertiary,
			350,
			width,
			g_honorPoints
		);
		strcat(p_text, g_honorLine);
	}

	if (p_career->m_wingmenLost > 0 && p_results->m_outcome == 2) {
		points = p_career->m_wingmenLost * -4000;
		honor += points;
		sprintf(g_honorPoints, "%d", points);
		width = g_bodyFont->GetTextWidth(g_honorPoints);
		sprintf(
			g_honorLine,
			DEBRIEF_TEXT(
				"Wingman Deaths:\\t\\t\\t\\t%d\\t(x%d)\\g%03d\\b%03d%s\\n",
				"Friendly Unit Deaths:\\t\\t\\t\\t%d\\t(x%d)\\g%03d\\b%03d%s\\n"
			),
			-4000,
			p_career->m_wingmenLost,
			350,
			width,
			g_honorPoints
		);
		strcat(p_text, g_honorLine);
	}

	sprintf(g_honorLine, "\\t\\t\\t\\t\\t\\tdirect\\ttotal\\n");
	strcat(p_text, g_honorLine);

	points = p_career->m_mechKills * 250;
	g_currentPilot->m_kills += p_career->m_mechKills;
	sprintf(g_honorPoints, "%d", points);
	width = g_bodyFont->GetTextWidth(g_honorPoints);
	honor += points;
	sprintf(
		g_honorLine,
		"Enemy Mechs Destroyed:\\t\\t\\t%d\\t%d\\g%03d\\b%03d%s\\n",
		p_career->m_directMechKills,
		p_career->m_mechKills,
		350,
		width,
		g_honorPoints
	);
	strcat(p_text, g_honorLine);

	points = p_career->m_vehicleKills * 125;
	g_currentPilot->m_kills += p_career->m_directVehicleKills;
	sprintf(g_honorPoints, "%d", points);
	width = g_bodyFont->GetTextWidth(g_honorPoints);
	honor += points;
	sprintf(
		g_honorLine,
		DEBRIEF_TEXT(
			"Enemy Vehicles Destoyed:\\t\\t\\t%d\\t%d\\g%03d\\b%03d%s\\n",
			"Enemy Vehicles Destroyed:\\t\\t\\t%d\\t%d\\g%03d\\b%03d%s\\n"
		),
		p_career->m_directVehicleKills,
		p_career->m_vehicleKills,
		350,
		width,
		g_honorPoints
	);
	strcat(p_text, g_honorLine);

	star = GetStar(0);
	tons = star->m_size * star->m_tonnage;
	for (i = 0; i < star->m_count; i++) {
		tons -= g_mechChassis[star->m_mechs[i].m_chassis].m_tonnage;
	}

	if (tons > 0) {
		points = tons * 25;
		sprintf(g_honorPoints, "%d", points);
		width = g_bodyFont->GetTextWidth(g_honorPoints);
		honor += points;
		sprintf(
			g_honorLine,
			"Star Underweight Bonus:\\t\\t\\t%d\\t(x%d tons)\\g%03d\\b%03d%s\\n",
			25,
			tons,
			350,
			width,
			g_honorPoints
		);
		strcat(p_text, g_honorLine);
	}

	if (p_career->m_shotsFired == 0) {
		hit = 0.0;
	}
	else {
		hit = (MechDouble) (MechU32) p_career->m_hits / (MechDouble) (MechU32) p_career->m_shotsFired;
	}

	if (hit >= 0.7) {
		hitBonus = 750;
	}
	else {
		hitBonus = 0;
	}

	if (hit <= 1.0) {
		sprintf(g_honorPoints, "%d", hitBonus);
		width = g_bodyFont->GetTextWidth(g_honorPoints);
		sprintf(
			g_honorLine,
			"Hit Percentage:\\t\\t\\t\\t%3.1f\\g%03d\\b%03d%s\\n",
			hit * 100.0,
			350,
			width,
			g_honorPoints
		);
		strcat(p_text, g_honorLine);
		honor += hitBonus;
	}

	g_currentPilot->m_hits += p_career->m_hits;
	g_currentPilot->m_shotsFired += p_career->m_shotsFired;

	switch (p_difficulty->m_enemySkill) {
	case 0:
		multiplier = 0.8;
		strcpy(g_skillName, "EASY");
		break;
	case 1:
		multiplier = 1.0;
		strcpy(g_skillName, "MEDIUM");
		break;
	case 2:
		multiplier = 1.3;
		strcpy(g_skillName, "HARD");
		break;
	}

	if (!p_difficulty->m_heatTracking) {
		strcpy(
			g_honorLine,
			DEBRIEF_TEXT(
				"\\n\\cThe Keshik deems it Dishonorable to Alter Heat Tracking\\n",
				"\\cThe Keshik deems it Dishonorable to Alter Heat Tracking\\n"
			)
		);
		strcat(p_text, g_honorLine);
		honor = 0;
	}
	else if (p_results->m_outcome == 2) {
		sprintf(g_honorPoints, "%d", honor);
		width = g_bodyFont->GetTextWidth(g_honorPoints);
		sprintf(
			g_honorLine,
			DEBRIEF_TEXT("\\nMission Honor:\\g%03d\\b%03d%s\\n", "Mission Honor:\\g%03d\\b%03d%s\\n"),
			350,
			width,
			g_honorPoints
		);
		strcat(p_text, g_honorLine);

		bonus = (MechS32) (honor * multiplier) - honor;
		honor += bonus;
		sprintf(g_honorPoints, "%d", honor);
		width = g_bodyFont->GetTextWidth(g_honorPoints);
		sprintf(
			g_honorLine,
			"Difficulty Multiplier:\\t(%s = %1.1f)\\g%03d\\b%03d%s\\n",
			g_skillName,
			multiplier,
			350,
			width,
			g_honorPoints
		);
		strcat(p_text, g_honorLine);
	}

	if (HasEasyOptions() == 1) {
		strcpy(
			g_honorLine,
			DEBRIEF_TEXT(
				"\\n\\cNo Career Advancement with Altered Reality Enabled\\n",
				"\\cNo Career Advancement with Altered Reality Enabled\\n"
			)
		);
		strcat(p_text, g_honorLine);
		honor = 0;
	}

	if (p_results->m_outcome == 3) {
		strcpy(g_honorLine, "\\n\\cMission Failed:  NO HONOR ACQUIRED\\n");
		strcat(p_text, g_honorLine);
		honor = 0;
	}

	return honor;
}

// Copies p_src to p_dst with every run of spaces and control characters turned into one space.
// FUNCTION: MW2SHELL 0x10001c28
// FUNCTION: MW2SHELLGBL 0x100319af
void CollapseWhitespace(MechChar* p_dst, MechChar* p_src)
{
	MechS32 space = FALSE;

	while (*p_src) {
		if (*p_src <= ' ') {
			if (!space) {
				*p_dst++ = ' ';
				space = TRUE;
			}
		}
		else {
			space = FALSE;
			*p_dst++ = *p_src;
		}
		p_src++;
	}
	*p_dst = '\0';
}

// Builds the debriefing's text in p_text: the objectives, sorted by time, and the honor
// breakdown, whose honor a completed mission adds to the pilot's.
// FUNCTION: MW2SHELL 0x10001ca0
// FUNCTION: MW2SHELLGBL 0x10031a27
void BuildDebriefText(
	CareerRecord* p_career,
	MissionResults* p_results,
	MechChar* p_text,
	DifficultyConfig* p_difficulty
)
{
	MechS32 i;
	MechS32 time;
	MechS32 seconds;
	MechS32 minutes;
	MechS32 honor;
	MechS32 width;

	strcpy(p_text, "");

	g_unk0x10077fe0[0] = 0xff;
	for (i = 1; i < 0x100; i++) {
		g_unk0x10077fe0[i] = i;
	}

	for (i = 0; i < p_results->m_objectiveCount; i++) {
		g_sortedObjectives[i] = &p_results->m_objectives[i];
	}
	qsort(g_sortedObjectives, p_results->m_objectiveCount, sizeof(MissionObjective*), CompareObjectives);

	strcat(
		p_text,
		DEBRIEF_TEXT("Time\\g050Type\\g170Objective\\g370Status\\n\\n", "Time\\g040Type\\g110Objective\\g400Status\\n")
	);
	for (i = 0; i < p_results->m_objectiveCount; i++) {
		switch (g_sortedObjectives[i]->m_type) {
		case 0:
			strcpy(g_objectiveType, DEBRIEF_TEXT("Default Objective", "Default"));
			break;
		case 1:
			strcpy(g_objectiveType, DEBRIEF_TEXT("Primary Objective", "Primary"));
			break;
		case 2:
			strcpy(g_objectiveType, DEBRIEF_TEXT("Secondary Objective", "Secondary"));
			break;
		case 4:
			strcpy(g_objectiveType, DEBRIEF_TEXT("Tertiary Objective", "Tertiary"));
			break;
		case 8:
			strcpy(g_objectiveType, DEBRIEF_TEXT("Return Objective", "Return"));
			break;
		default:
			strcpy(g_objectiveType, "Unknown");
			break;
		}

		switch (g_sortedObjectives[i]->m_status) {
		case 1:
			strcpy(g_objectiveStatus, "Successful");
			break;
		case 0:
			strcpy(g_objectiveStatus, "Failed");
			break;
		default:
			strcpy(g_objectiveStatus, "Unknown");
			break;
		}

		CollapseWhitespace(g_objectiveDescription, g_sortedObjectives[i]->m_description);

		if (g_sortedObjectives[i]->m_time < 0) {
			strcpy(g_objectiveTime, "DNF");
		}
		else {
			time = g_sortedObjectives[i]->m_time;
			seconds = time % 60;
			time /= 60;
			minutes = time % 60;
			time /= 60;
			time %= 24;
			sprintf(g_objectiveTime, "%02d:%02d", minutes, seconds);
		}

		sprintf(
			g_objectiveLine,
			DEBRIEF_TEXT("%s\\g050%s\\g170%s\\g370%s\\n", "%s\\g040%s\\g110%s\\g400%s\\n"),
			g_objectiveTime,
			g_objectiveType,
			g_objectiveDescription,
			g_objectiveStatus
		);
		strcat(p_text, g_objectiveLine);
	}

	honor = AppendHonorBreakdown(p_difficulty, p_career, p_results, p_text);
	if (p_results->m_outcome == 2) {
		g_currentPilot->m_honor += honor;
	}

	sprintf(g_careerHonor, "%d", g_currentPilot->m_honor);
	width = g_bodyFont->GetTextWidth(g_careerHonor);
	sprintf(
		g_careerHonorLine,
		DEBRIEF_TEXT("\\nCareer Honor:\\g%03d\\b%03d%s\\n", "Career Honor:\\g%03d\\b%03d%s\\n"),
		350,
		width,
		g_careerHonor
	);
	strcat(p_text, g_careerHonorLine);
}

// Reads the simulator's mission results.
// FUNCTION: MW2SHELL 0x100021a6
// FUNCTION: MW2SHELLGBL 0x10031de2
void ReadMissionResults(void* p_results)
{
	FILE* file = NULL;

	file = fopen("MW2MSN.CFG", "rb");
	if (file == NULL) {
		return;
	}

	fread(p_results, 0x9d4, 1, file);
	fclose(file);
}

// Lays out the debriefing's text on pages, under the scenario's debriefing project (its first four
// letters and DBFS after a completed mission, DBFF otherwise; a pilot of the highest rank gets
// the clan's own).
// FUNCTION: MW2SHELL 0x10002207
// FUNCTION: MW2SHELLGBL 0x10031e43
void LayoutDebriefPages(
	MissionResults* p_results,
	MechChar* p_name,
	ButtonMenu*,
	MechS32 p_left,
	MechS32 p_top,
	MechS32 p_width,
	MechS32 p_height,
	Collection* p_pages,
	MechChar* p_scenario,
	MechChar* p_text,
#ifdef MW2SHELL_DEBRIEF_NO_CLAN_TEXT
	MechS32
#else
	MechS32 p_campaign
#endif
)
{
	MechS32 i;

	for (i = 0; i < 4 && p_scenario[i] && p_scenario[i] != '.'; i++) {
		p_name[i] = p_scenario[i];
	}
	while (i < 4) {
		p_name[i] = '_';
		i++;
	}
	p_name[i] = '\0';

	switch (p_results->m_outcome) {
	case 2:
#ifndef MW2SHELL_DEBRIEF_NO_CLAN_TEXT
		if (g_currentPilot->m_rank >= 8) {
			switch (p_campaign) {
			case 0:
				strcpy(p_name, "KTWO");
				break;
			case 1:
				strcpy(p_name, "KTJF");
				break;
			}
		}
#endif
		strcat(p_name, "DBFS");
		break;
	default:
		strcat(p_name, "DBFF");
		break;
	}

	UppercaseString(p_name);
	LoadTextPages(p_pages, p_left, p_top, p_width, p_height, p_name, g_bodyFont, p_text);
}

// Returns the rank a trial earns: its successful primary objectives, when a clan pilot has
// completed a trial without the options that make it easier (p_difficulty, g_difficultyConfig).
// FUNCTION: MW2SHELL 0x100023bf
// FUNCTION: MW2SHELLGBL 0x10031f55
MechS32 GetTrialRank(MissionResults* p_results, DifficultyConfig* p_difficulty)
{
	MechS32 count;
	MechS32 i;

	if (g_currentPilot->m_clan != 2 &&
		g_campaignMissions[g_currentPilot->m_clan][g_currentPilot->m_mission].m_trial == 1 && !HasEasyOptions() &&
		p_results->m_outcome == 2 && p_difficulty->m_heatTracking == 1) {
		count = 0;
		for (i = 0; i < p_results->m_objectiveCount; i++) {
#ifdef MW2SHELL_DEBRIEF_NO_CLAN_TEXT
			if (p_results->m_objectives[i].m_status == 1) {
				count++;
			}
#else
			if (p_results->m_objectives[i].m_type == 1 && p_results->m_objectives[i].m_status == 1) {
				count++;
			}
#endif
		}

		return count;
	}

	return 0;
}

#ifdef MW2SHELL_VIDEO_CHAINS
// GBL's messages that 31st Century Combat doesn't have.
enum {
	c_msgDebriefVideos = 0x419,
	c_msgAfterDebriefVideos = 0x41a
};
#endif

#ifdef MW2SHELL_GBL_DEBRIEF
// The keys that win or lose the mission over, for the fourth cheat callsign.
enum {
	c_keyAltL = 0x46c,
	c_keyAltW = 0x477
};

// Opens the debriefing screen: reads the mission's results and statistics and, the first time, scores
// them for the pilot. A success goes on to the mission's debriefing videos; a failure counts against
// the pilot and may play the death video. Otherwise it lays the text out beside the statistics, plays
// the screen's videos and the debriefing video, and starts the looping sound.
// FUNCTION: MW2SHELLGBL 0x10032020
void DrawMissionDebrief(TMPackDataBase* p_database, MechS32 p_campaign, char** p_scenario)
{
	FILE* file = NULL;
	MechS32 i;
	MechS32 left;
	MechS32 top;
	MechS32 width;
	MechS32 height;
	CareerRecord career;
	MechChar name[0x10];

	g_debriefStatsColors[0] = 0xff;
	for (i = 1; i < 0x100; i++) {
		g_debriefStatsColors[i] = i;
	}

	g_mw2Database->GetDBItem(0x4f, &g_debriefSoundData, &g_debriefSoundSize);
	g_pageSound = new AudioSample(g_audioSubsystem, g_debriefSoundData, g_debriefSoundSize);
	g_pageSound->EnableLoop();

	switch (p_campaign) {
	case 0:
		left = 0x58;
		top = 0x1e;
		width = 0x1c6;
		height = 430 - top;
		break;
	case 1:
		left = 0x62;
		top = 0x33;
		width = 0x193;
		height = 423 - top;
		break;
	default:
		left = 0x58;
		top = 0x1e;
		width = 0x1c6;
		height = 438 - top;
		break;
	}

	if (!g_debriefScored) {
		g_debriefMission = g_currentPilot->m_mission;
	}

	LoadPilotRoster();
	file = fopen("MW2CAR.CFG", "rb");
	if (file) {
		fread(&career, 0x50, 1, file);
		fclose(file);
	}
	ReadMissionResults(&g_missionResults);

	// A trial counts as completed once the pilot has destroyed a mech, or when the mission has no
	// objective to that end.
	if (g_campaignMissions[g_currentPilot->m_clan][g_debriefMission].m_trial == 1 &&
		(career.m_directMechKills + career.m_mechKills || g_missionRecords[g_debriefMission].m_unk0x14)) {
		g_missionResults.m_outcome = 2;
		g_missionResults.m_objectives[0].m_status = 1;
	}

	p_database->GetDBItem(0x7a, &g_debriefLoopData, &g_debriefLoopSize);
	g_debriefLoop = new AudioSample(g_audioSubsystem, g_debriefLoopData, g_debriefLoopSize);
	if (g_debriefLoop) {
		g_debriefLoop->SetVolume(0x32);
		g_debriefLoop->EnableLoop();
	}

	if (g_missionResults.m_outcome == 2 && g_missionRecords[g_debriefMission].m_unk0x10 != -1) {
		g_soundDatabase
			->GetDBItem(g_missionRecords[g_debriefMission].m_unk0x10, &g_debriefSoundData, &g_debriefSoundSize);
		g_debriefSound = new AudioSample(g_audioSubsystem, g_debriefSoundData, g_debriefSoundSize);
		g_debriefSound->SetVolume(0x4b);
	}

	g_debriefText[0] = '\0';
	g_debriefRankText[0] = '\0';
	g_debriefRankLine[0] = '\0';
	g_unk0x1009cf98[0] = '\0';
	CreateCollection(&g_debriefPages, 10, NULL, 4, NULL);
	CreateCollection(&g_aftermathPages, 10, NULL, 4, NULL);
	g_keyboardInput->FlushKeys();
	g_debriefMenu = new ButtonMenu(
		g_videoDriver,
		g_defaultFont,
		FALSE,
		g_debriefScreens[p_campaign].m_buttons,
		g_debriefScreens[p_campaign].m_count
	);

	if (p_campaign != 2) {
		g_pilotBeforeMission = *g_currentPilot;
	}
	BuildDebriefText(&career, &g_missionResults, g_debriefText, &g_difficultyConfig);

	if (p_campaign != 2) {
		g_currentPilot->m_rank += GetTrialRank(&g_missionResults, &g_difficultyConfig);
		if (g_currentPilot->m_rank >= 8) {
			g_currentPilot->m_rank = 8;
		}
		else if (
			g_campaignMissions[g_currentPilot->m_clan][g_debriefMission].m_trial == 1 &&
			(career.m_directMechKills + career.m_mechKills || g_missionRecords[g_debriefMission].m_unk0x14)
		) {
			sprintf(g_debriefRankLine, "\\nYou have earned the rank of %s.\\n\\n", g_rankNames[g_currentPilot->m_rank]);
			strcat(g_debriefRankLine, g_debriefRankText);
			strcpy(g_debriefRankText, g_debriefRankLine);
		}

		if (!g_debriefScored) {
			g_debriefScored = TRUE;
			if (g_missionResults.m_outcome == 2 && !HasEasyOptions()) {
				g_currentPilot->m_unk0x4c = 0;
				g_currentPilot->m_mission++;
				g_currentPilot->m_unk0x50 = g_missionRecords[g_debriefMission].m_unk0x1d;
				if (g_currentPilot->m_unk0x48 && g_currentPilot->m_mission >= 0x11) {
					g_currentPilot->m_mission = 0x16;
				}

				if (g_debriefLoop) {
					delete g_debriefLoop;
					g_debriefLoop = NULL;
				}
				if (g_debriefSound) {
					delete g_debriefSound;
					g_debriefSound = NULL;
				}
				// The original frees this list only when it has none.
				if (!g_debriefPages) {
					if (g_debriefPages->m_items) {
						HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_debriefPages->m_items);
					}
					HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_debriefPages);
					g_debriefPages = NULL;
				}
				if (g_aftermathPages) {
					if (g_aftermathPages->m_items) {
						HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_aftermathPages->m_items);
					}
					HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_aftermathPages);
					g_aftermathPages = NULL;
				}
				if (g_pageSound) {
					delete g_pageSound;
					g_pageSound = NULL;
				}

				SavePilotRoster();
				PostMessage(g_gameWindow, c_msgDebriefVideos, c_msgDebrief, 0);
				return;
			}
			else if (g_missionResults.m_outcome == 3) {
				g_currentPilot->m_unk0x4c++;
				if (g_missionRecords[g_debriefMission].m_unk0x19 < g_currentPilot->m_unk0x4c &&
					!g_campaignMissions[g_currentPilot->m_clan][g_debriefMission].m_trial && g_debriefMission < 0x11 &&
					g_debriefMission != 3 && !(career.m_unk0x1d & 2) && career.m_unk0x1d & 4) {
					if (g_debriefLoop) {
						delete g_debriefLoop;
						g_debriefLoop = NULL;
					}
					if (g_debriefSound) {
						delete g_debriefSound;
						g_debriefSound = NULL;
					}
					if (!g_debriefPages) {
						if (g_debriefPages->m_items) {
							HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_debriefPages->m_items);
						}
						HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_debriefPages);
						g_debriefPages = NULL;
					}
					if (g_aftermathPages) {
						if (g_aftermathPages->m_items) {
							HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_aftermathPages->m_items);
						}
						HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_aftermathPages);
						g_aftermathPages = NULL;
					}
					if (g_pageSound) {
						delete g_pageSound;
						g_pageSound = NULL;
					}

					SavePilotRoster();
					PlayFullscreenVideo("deathmov", c_msgDebrief, c_msgDebrief);
					return;
				}
			}
		}

		if (g_missionResults.m_outcome == 3) {
			g_currentPilot->m_unk0x48++;
			sprintf(g_currentPilot->m_callsign, "%s %02d", g_currentPilot->m_baseCallsign, g_currentPilot->m_unk0x48);
		}
		SavePilotRoster();
		LayoutDebriefPages(
			&g_missionResults,
			name,
			g_debriefMenu,
			0x16f,
			0x1d,
			0xe6,
			0xbb,
			g_debriefPages,
			*p_scenario,
			g_debriefRankText,
			p_campaign
		);
		LayoutDebriefPages(
			&g_missionResults,
			name,
			g_debriefMenu,
			left,
			top,
			width,
			height,
			g_aftermathPages,
			*p_scenario,
			g_debriefRankText,
			p_campaign
		);
	}

	g_videoDriver->LoadBackground(p_database, g_debriefScreens[p_campaign].m_picture);
	g_debriefMenu = new ButtonMenu(
		g_videoDriver,
		g_defaultFont,
		FALSE,
		g_debriefScreens[p_campaign].m_buttons,
		g_debriefScreens[p_campaign].m_count
	);
	if (g_missionResults.m_outcome == 3) {
		g_debriefMenu->EnableButton(2);
	}
	else if (g_missionResults.m_outcome == 2) {
		g_debriefMenu->DisableButton(2);
	}

	g_debriefPage = (Page*) CollectionGet(g_debriefPages, 0);
	g_aftermathPage = (Page*) CollectionGet(g_aftermathPages, 0);
	if (!g_debriefPage) {
		g_debriefPage = new Page(g_bodyFont, g_videoDriver, NULL, 0, 0, 100, 100);
	}
	else {
		CollectionRemove(g_debriefPages, g_debriefPage, FALSE);
		CollectionRemove(g_aftermathPages, g_aftermathPage, FALSE);
	}
	g_debriefStatsPage = new Page(g_bodyFont, g_videoDriver, g_debriefStatsColors, 0x55, 0x10c, 0x1d5, 0xc4);
	g_debriefStatsPage->Layout(g_debriefText);

	if (!g_debriefPages->m_count || g_missionResults.m_outcome != 2) {
		g_debriefMenu->DisableButton(1);
	}
	if (g_missionResults.m_outcome != 2) {
		g_debriefMenu->DisableButton(3);
	}

	CloseAllVideos();
	if (g_missionResults.m_outcome == 2) {
		PlayVideo(2, "wgbmc004", 0xe, 0x56, 0x44, 0);
		PlayVideo(3, "wgbmcg04", 0xe, 0x56, 0x44, 0);
		PlayVideo(0, "wgbdb001", 0x228, 0xf8, 0x41, 0);
		if (g_campaignMissions[g_currentPilot->m_clan][g_debriefMission].m_trial == 1) {
			PlayVideo(4, g_rankVideos[g_currentPilot->m_rank >= 6 ? 5 : g_currentPilot->m_rank], 0x29, 0x1c, 0x240, 0);
		}
		else {
			PlayVideo(4, g_missionRecords[g_debriefMission].m_debriefing, 0x29, 0x1c, 0x240, 0);
		}
	}
	else {
		PlayVideo(0, "wgbdb004", 0x228, 0xf8, 0x41, 0);
	}
	PlayVideo(1, "wgbdb002", 2, 0xf8, 0x41, 0);
	SetVideoFrame(0, 0);
	SetVideoFrame(1, 0);
	SetVideoFrame(2, 0);
	ShowVideo(0);
	ShowVideo(1);
	ShowVideo(2);
	SetVideoFlags(3, 0x20, 0x20);
	SetVideoFrame(4, 0);
	ShowVideo(4);
	SetVideoFlags(4, 1, 0);
	UpdateVideos();
	SetVideoFlags(4, 1, 1);

	if (g_debriefLoop) {
		g_debriefLoop->Start();
	}
	g_debriefPage->Restart();
	g_debriefStatsPage->Restart();
	RegisterScreenFunction(MissionDebriefCallback);
}

// The debriefing screen's frame. Its buttons: on (to the next mission, the ending or the clan hall
// after a success; after a failure, the mission the reinstatements lead to), the aftermath (the text
// in a reader), the mission screen, and the debriefing video again with the mission's sound. With
// the fourth cheat callsign, Alt+W and Alt+L restore the pilot and debrief the mission again as won
// or lost.
// FUNCTION: MW2SHELLGBL 0x10033079
void MissionDebriefCallback(
	TMPackDataBase* p_database,
	MechS32* p_campaign,
	MechU8*,
	MechChar** p_scenario,
	MechS32 p_msg
)
{
	MechS32 result;
	MechS32 button;

	// The original skips the frame's work with a goto, like StarConfigCallback.
	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	if (!g_aftermathReader) {
		switch (g_keyboardInput->m_key) {
		case c_keyAltW:
			g_keyboardInput->m_key = 0;
			if (*p_campaign != 2 && !strcmp(g_currentPilot->m_baseCallsign, g_cheatCallsigns[3])) {
				*g_currentPilot = g_pilotBeforeMission;
				g_missionResults.m_outcome = 2;
				delete g_debriefPage;
				g_debriefPage = NULL;
				delete g_debriefMenu;
				g_debriefMenu = NULL;
				delete g_aftermathPage;
				g_aftermathPage = NULL;
				delete g_debriefStatsPage;
				g_debriefStatsPage = NULL;
				if (g_debriefSound) {
					g_debriefSound->Stop();
					delete g_debriefSound;
					g_debriefSound = NULL;
				}
				if (g_debriefLoop) {
					g_debriefLoop->Stop();
					delete g_debriefLoop;
					g_debriefLoop = NULL;
				}

				g_videoDriver->ClearGlyphs(TRUE);
				DrawMissionDebrief(p_database, *p_campaign, p_scenario);
			}
			break;
		case c_keyAltL:
			g_keyboardInput->m_key = 0;
			if (*p_campaign != 2 && !strcmp(g_currentPilot->m_baseCallsign, g_cheatCallsigns[3])) {
				*g_currentPilot = g_pilotBeforeMission;
				g_missionResults.m_outcome = 3;
				delete g_debriefPage;
				g_debriefPage = NULL;
				delete g_debriefMenu;
				g_debriefMenu = NULL;
				delete g_aftermathPage;
				g_aftermathPage = NULL;
				delete g_debriefStatsPage;
				g_debriefStatsPage = NULL;
				if (g_debriefSound) {
					g_debriefSound->Stop();
					delete g_debriefSound;
					g_debriefSound = NULL;
				}
				if (g_debriefLoop) {
					g_debriefLoop->Stop();
					delete g_debriefLoop;
					g_debriefLoop = NULL;
				}

				g_videoDriver->ClearGlyphs(TRUE);
				DrawMissionDebrief(p_database, *p_campaign, p_scenario);
			}
			break;
		}

		g_debriefPage->TypeStep();
		g_debriefStatsPage->TypeStep();
		button = g_debriefMenu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
		switch (button) {
		case 0:
			if (!g_debriefHighlight) {
				SetVideoFrame(1, 2);
				ShowVideo(1);
				g_debriefHighlight = TRUE;
			}
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}

			p_msg = c_msgClanHall;
			if (g_debriefSound) {
				g_debriefSound->Stop();
			}
			// The original tests the mission's sound before it stops the loop.
			if (g_debriefSound) {
				g_debriefLoop->Stop();
			}
			SetVideoFrame(1, 1);
			ShowVideo(1);
			UpdateVideos();
			if (*p_campaign != 2) {
				if (g_missionResults.m_outcome == 2) {
					if (!g_currentPilot->m_unk0x48 && g_currentPilot->m_mission >= 0x16) {
						p_msg = c_msgEndingVideo;
					}
					else if (g_debriefMission >= 0x16) {
						p_msg = c_msgClanHall;
					}
					else {
						p_msg = c_msgAfterDebriefVideos;
						*p_scenario = g_campaignMissions[*p_campaign][g_currentPilot->m_mission].m_scenario;
					}
				}
				else if (g_currentPilot->m_unk0x4c && g_unk0x10078d40[g_debriefMission]) {
					if (g_missionRecords[g_debriefMission].m_unk0x19 >= g_currentPilot->m_unk0x4c) {
						*p_scenario = g_unk0x10078d40[g_debriefMission][g_currentPilot->m_unk0x4c - 1];
					}
					else {
						*p_scenario =
							g_unk0x10078d40[g_debriefMission][g_missionRecords[g_debriefMission].m_unk0x19 - 1];
					}
				}
			}
			break;
		case 1:
			if (!g_debriefHighlight) {
				SetVideoFrame(0, 2);
				ShowVideo(0);
				g_debriefHighlight = TRUE;
			}
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}

			SetVideoFrame(0, 1);
			ShowVideo(0);
			UpdateVideos();
			g_videoDriver->DrawShell();
			g_debriefPage->Hide();
			g_debriefStatsPage->Hide();
			delete g_debriefMenu;
			g_debriefMenu = NULL;
			SetVideoFlags(0, 0x20, 0x20);
			SetVideoFlags(1, 0x20, 0x20);
			SetVideoFlags(2, 0x20, 0x20);
			SetVideoFlags(4, 0x20, 0x20);
			SetVideoFlags(2, 1, 1);
			SetVideoFlags(4, 1, 1);
			SetVideoFlags(4, 0x40000000, 0x40000000);
			g_videoDriver->LoadBackground(p_database, 0x14);
			g_aftermathReader = new ArchiveReader(
				"",
				g_archiveFont,
				-1,
				FALSE,
				NULL,
				g_aftermathPages,
				g_aftermathScreens[*p_campaign].m_buttons,
				g_aftermathScreens[*p_campaign].m_count
			);
			break;
		case 2:
			if (!g_debriefHighlight) {
				SetVideoFrame(0, 2);
				ShowVideo(0);
				g_debriefHighlight = TRUE;
			}
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}

			SetVideoFrame(0, 1);
			ShowVideo(0);
			UpdateVideos();
			p_msg = c_msgArchive;
			*p_scenario = g_campaignMissions[0][g_debriefMission].m_scenario;
			ShellApplyMissionUiInfo(*p_scenario, 0, 0);
			break;
		case 3:
			if (IsVideoPlaying(4)) {
				break;
			}
			if (!g_debriefHighlight) {
				ShowVideo(3);
				SetVideoFlags(2, 0x20, 0x20);
				g_debriefHighlight = TRUE;
			}
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}

			if (g_debriefSound) {
				g_debriefSound->Start();
			}
			SetVideoFrame(4, 0);
			ShowVideo(4);
			SetVideoFlags(4, 1, 0);
			g_debriefVideoReplaying = TRUE;
			break;
		default:
			if (g_debriefHighlight) {
				g_debriefHighlight = FALSE;
				SetVideoFrame(1, 0);
				SetVideoFrame(0, 0);
				ShowVideo(2);
				SetVideoFlags(3, 0x20, 0x20);
			}
			break;
		}

		if (!IsVideoPlaying(4) && g_debriefVideoReplaying && !g_aftermathReader) {
			if (g_campaignMissions[g_currentPilot->m_clan][g_debriefMission].m_trial == 1) {
				PlayVideo(
					4,
					g_rankVideos[g_currentPilot->m_rank >= 6 ? 5 : g_currentPilot->m_rank],
					0x29,
					0x1c,
					0x240,
					0
				);
			}
			else {
				PlayVideo(4, g_missionRecords[g_debriefMission].m_debriefing, 0x29, 0x1c, 0x240, 0);
			}
			ShowVideo(4);
			SetVideoFrame(4, 0);
			UpdateVideos();
			SetVideoFlags(4, 1, 1);
			g_debriefVideoReplaying = FALSE;
		}
	}
	else {
		result = g_aftermathReader->Run();
		if (result == c_msgQuit) {
			p_msg = c_msgQuit;
		}
		if (result == c_msgMainMenu) {
			p_msg = c_msgMainMenu;
		}
		if (result != c_msgArchive) {
			delete g_aftermathReader;
			g_aftermathReader = NULL;
			g_debriefMenu = new ButtonMenu(
				g_videoDriver,
				g_defaultFont,
				FALSE,
				g_debriefScreens[*p_campaign].m_buttons,
				g_debriefScreens[*p_campaign].m_count
			);
			g_debriefPage->Restart();
			g_debriefStatsPage->Restart();
			g_videoDriver->LoadBackground(p_database, g_debriefScreens[*p_campaign].m_picture);
			ShowVideo(2);
			SetVideoFlags(2, 1, 0);
			SetVideoFlags(3, 0x20, 0x20);
			ShowVideo(0);
			ShowVideo(1);
			if (g_missionResults.m_outcome == 2) {
				if (g_campaignMissions[g_currentPilot->m_clan][g_debriefMission].m_trial == 1) {
					PlayVideo(
						4,
						g_rankVideos[g_currentPilot->m_rank >= 6 ? 5 : g_currentPilot->m_rank],
						0x29,
						0x1c,
						0x240,
						0
					);
				}
				else {
					PlayVideo(4, g_missionRecords[g_debriefMission].m_debriefing, 0x29, 0x1c, 0x240, 0);
				}
			}
			ShowVideo(4);
			SetVideoFlags(4, 1, 0);
			UpdateVideos();
			SetVideoFrame(4, 0);
			SetVideoFlags(4, 1, 1);
			if (g_missionResults.m_outcome == 3) {
				g_debriefMenu->EnableButton(2);
			}
			else if (g_missionResults.m_outcome == 2) {
				g_debriefMenu->DisableButton(2);
			}

			if (p_msg == c_msgReaderBack) {
				p_msg = c_msgScreenFrame;
			}
		}
	}

done:
	if (p_msg != c_msgScreenFrame) {
		g_debriefScored = FALSE;
		CloseAllVideos();
		// The original frees the pages, the first list and the statistics only when they're gone.
		if (!g_debriefPage) {
			delete g_debriefPage;
			g_debriefPage = NULL;
		}
		if (!g_aftermathPage) {
			delete g_aftermathPage;
			g_aftermathPage = NULL;
		}
		if (!g_debriefPages) {
			if (g_debriefPages->m_items) {
				HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_debriefPages->m_items);
			}
			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_debriefPages);
			g_debriefPages = NULL;
		}
		if (g_aftermathPages) {
			if (g_aftermathPages->m_items) {
				HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_aftermathPages->m_items);
			}
			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_aftermathPages);
			g_aftermathPages = NULL;
		}
		if (!g_debriefStatsPage) {
			delete g_debriefStatsPage;
			g_debriefStatsPage = NULL;
		}
		if (g_pageSound) {
			g_pageSound->Stop();
			delete g_pageSound;
			g_pageSound = NULL;
		}
		delete g_debriefMenu;
		g_debriefMenu = NULL;
		if (g_debriefSound) {
			g_debriefSound->Stop();
			delete g_debriefSound;
			g_debriefSound = NULL;
		}
		if (g_debriefLoop) {
			g_debriefLoop->Stop();
			delete g_debriefLoop;
			g_debriefLoop = NULL;
		}

		g_videoDriver->ClearGlyphs(TRUE);
		g_debriefVideoIndex = -1;
		PostMessage(g_gameWindow, p_msg, c_msgDebrief, 0);
		UnregisterScreenFunction(MissionDebriefCallback);
	}
}
#else
// Opens the debriefing screen: reads the mission's results and statistics, scores them for the
// pilot and lays the text out on pages under the menu.
// FUNCTION: MW2SHELL 0x100024a3
void DrawMissionDebrief(TMPackDataBase* p_database, MechS32 p_campaign, char** p_scenario)
{
	FILE* file = NULL;
	MechS32 left;
	MechS32 top;
	MechS32 width;
	MechS32 height;
	CareerRecord career;
	MechChar name[0x10];

	g_videoDriver->LoadBackground(p_database, g_debriefScreens[p_campaign].m_picture);
	switch (p_campaign) {
	case 0:
		left = 0x58;
		top = 0x1e;
		width = 0x1c6;
		height = 430 - top;
		break;
	case 1:
		left = 0x62;
		top = 0x33;
		width = 0x193;
		height = 423 - top;
		break;
	default:
		left = 0x58;
		top = 0x1e;
		width = 0x1c6;
		height = 438 - top;
		break;
	}

	LoadPilotRoster();
	file = fopen("MW2CAR.CFG", "rb");
	if (file) {
		fread(&career, 0x50, 1, file);
		fclose(file);
	}
	ReadMissionResults(&g_missionResults);

	CreateCollection(&g_debriefPages, 10, NULL, 4, NULL);
	g_keyboardInput->FlushKeys();
	g_debriefMenu = new ButtonMenu(
		g_videoDriver,
		g_defaultFont,
		FALSE,
		g_debriefScreens[p_campaign].m_buttons,
		g_debriefScreens[p_campaign].m_count
	);

	if (p_campaign != 2) {
		g_pilotBeforeMission = *g_currentPilot;
	}
	BuildDebriefText(&career, &g_missionResults, g_debriefText, &g_difficultyConfig);

	if (p_campaign != 2) {
		g_currentPilot->m_rank += GetTrialRank(&g_missionResults, &g_difficultyConfig);
		if (g_currentPilot->m_rank >= 8) {
			g_currentPilot->m_rank = 8;
		}
		if (g_missionResults.m_outcome == 2 && !HasEasyOptions()) {
			g_currentPilot->m_mission++;
		}
		SavePilotRoster();
		LayoutDebriefPages(
			&g_missionResults,
			name,
			g_debriefMenu,
			left,
			top,
			width,
			height,
			g_debriefPages,
			*p_scenario,
			g_debriefText,
			p_campaign
		);
	}

	g_debriefPage = (Page*) CollectionGet(g_debriefPages, 0);
	if (!g_debriefPage) {
		g_debriefPage = new Page(g_bodyFont, g_videoDriver, NULL, 0, 0, 100, 100);
	}
	else {
		CollectionRemove(g_debriefPages, g_debriefPage, FALSE);
	}

	if (!g_debriefPages->m_count || g_missionResults.m_outcome != 2) {
		g_debriefMenu->DisableButton(1);
	}
	g_debriefPage->Restart();
	RegisterScreenFunction(MissionDebriefCallback);
}

// The debriefing screen's frame: EXIT (on to the next mission once one is completed),
// AFTERMATH (the text in a reader) and REPLAY (restores the pilot).
// FUNCTION: MW2SHELL 0x1000287f
void MissionDebriefCallback(TMPackDataBase*, MechS32* p_campaign, MechU8*, MechChar** p_scenario, MechS32 p_msg)
{
	MechS32 result;
	MechS32 button;

	// The original skips the frame's work with a goto, like StarConfigCallback.
	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	if (!g_aftermathReader) {
		g_debriefPage->TypeStep();
		button = g_debriefMenu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
		switch (button) {
		case 0:
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}
			p_msg = c_msgReadyRoom;
			if (*p_campaign != 2 && g_missionResults.m_outcome == 2) {
				if (g_currentPilot->m_mission >= 16) {
					p_msg = c_msgEndingVideo;
				}
				else {
					*p_scenario = g_campaignMissions[*p_campaign][g_currentPilot->m_mission].m_scenario;
				}
			}
			break;
		case 1:
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}
			g_debriefPage->Hide();
			delete g_debriefMenu;
			g_aftermathReader = new ArchiveReader(
				"",
				g_archiveFont,
				-1,
				FALSE,
				NULL,
				g_debriefPages,
				g_aftermathScreens[*p_campaign].m_buttons,
				g_aftermathScreens[*p_campaign].m_count
			);
			break;
		case 2:
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}
			if (g_missionResults.m_outcome == 2) {
				if (!ShowDialog("Are you Sure?#Yes|No", 1)) {
					*g_currentPilot = g_pilotBeforeMission;
					SavePilotRoster();
					p_msg = c_msgBriefing;
				}
				else {
					UpdateVideos();
				}
			}
			else {
				p_msg = c_msgBriefing;
			}
			break;
		default:
			break;
		}
	}
	else {
		result = g_aftermathReader->Run();
		if (result == c_msgQuit) {
			p_msg = c_msgQuit;
		}
		if (result == c_msgMainMenu) {
			p_msg = c_msgMainMenu;
		}
		if (result != c_msgArchive) {
			delete g_aftermathReader;
			g_aftermathReader = NULL;
			g_debriefMenu = new ButtonMenu(
				g_videoDriver,
				g_defaultFont,
				FALSE,
				g_debriefScreens[*p_campaign].m_buttons,
				g_debriefScreens[*p_campaign].m_count
			);
			g_debriefPage->Restart();
		}
	}

done:
	if (p_msg != c_msgScreenFrame) {
		delete g_debriefPage;
		delete g_debriefMenu;
		if (g_aftermathReader) {
			delete g_aftermathReader;
		}
		g_aftermathReader = NULL;
		g_videoDriver->ClearGlyphs(TRUE);
		PostMessage(g_gameWindow, p_msg, c_msgDebrief, 0);
		UnregisterScreenFunction(MissionDebriefCallback);
	}
}
#endif

#ifdef MW2SHELL_VIDEO_CHAINS
void DebriefVideosCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32);
void AfterDebriefVideosCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32);

// Plays the debriefed mission's second list of videos full screen, one after the other.
// FUNCTION: MW2SHELLGBL 0x1003425f
void StartDebriefVideos()
{
	if (g_debriefVideoIndex == -1) {
		g_unk0x1006b810 = 0;
	}
	RegisterScreenFunction(DebriefVideosCallback);
}

// Starts the list's next video once the last is over; when the list is done or the player ended a
// video, goes back to the debriefing. With the sound config's m_unk0x3c clear, only the "mraid"
// and "mend" videos play.
// FUNCTION: MW2SHELLGBL 0x10034293
void DebriefVideosCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32 p_msg)
{
	MechS32 count;

	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	count = g_missionRecords[g_debriefMission].m_videos[1].m_count;
	if (!IsVideoPlaying(0) && ++g_debriefVideoIndex < count && !g_unk0x1006b810 &&
		(g_soundConfig.m_unk0x3c ||
		 !strcmp(g_missionRecords[g_debriefMission].m_videos[1].m_videos[g_debriefVideoIndex].m_name, "mraid") ||
		 !strcmp(g_missionRecords[g_debriefMission].m_videos[1].m_videos[g_debriefVideoIndex].m_name, "mend"))) {
		g_audioSubsystem->StopMidiSequence();
		PlayFullscreenVideo(
			g_missionRecords[g_debriefMission].m_videos[1].m_videos[g_debriefVideoIndex].m_name,
			c_msgDebriefVideos,
			c_msgDebrief
		);
	}
	else {
		p_msg = c_msgDebrief;
	}

done:
	if (p_msg != c_msgScreenFrame) {
		g_unk0x1006b810 = 0;
		CloseVideo(0);
		g_audioSubsystem->StopMidiSequence();
		g_debriefVideoIndex = -1;
		UnregisterScreenFunction(DebriefVideosCallback);
		PostMessage(g_gameWindow, p_msg, c_msgDebriefVideos, 0);
	}
}

// Plays the debriefed mission's third list of videos full screen, one after the other.
// FUNCTION: MW2SHELLGBL 0x10034425
void StartAfterDebriefVideos()
{
	RegisterScreenFunction(AfterDebriefVideosCallback);
	if (g_debriefVideoIndex == -1) {
		g_unk0x1006b810 = 0;
	}
}

// As DebriefVideosCallback, then goes on to the clan hall.
// FUNCTION: MW2SHELLGBL 0x10034459
void AfterDebriefVideosCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32 p_msg)
{
	MechS32 count;

	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	count = g_missionRecords[g_debriefMission].m_videos[2].m_count;
	if (!IsVideoPlaying(0) && ++g_debriefVideoIndex < count && !g_unk0x1006b810 &&
		(g_soundConfig.m_unk0x3c ||
		 !strcmp(g_missionRecords[g_debriefMission].m_videos[2].m_videos[g_debriefVideoIndex].m_name, "mraid") ||
		 !strcmp(g_missionRecords[g_debriefMission].m_videos[2].m_videos[g_debriefVideoIndex].m_name, "mend"))) {
		g_audioSubsystem->StopMidiSequence();
		PlayFullscreenVideo(
			g_missionRecords[g_debriefMission].m_videos[2].m_videos[g_debriefVideoIndex].m_name,
			c_msgAfterDebriefVideos,
			c_msgDebrief
		);
	}
	else {
		p_msg = c_msgClanHall;
	}

done:
	if (p_msg != c_msgScreenFrame) {
		g_unk0x1006b810 = 0;
		CloseVideo(0);
		g_audioSubsystem->StopMidiSequence();
		g_debriefVideoIndex = -1;
		UnregisterScreenFunction(AfterDebriefVideosCallback);
		PostMessage(g_gameWindow, p_msg, c_msgAfterDebriefVideos, 0);
	}
}
#endif
