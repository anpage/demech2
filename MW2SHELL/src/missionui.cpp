#include "missionui.h"

#include "audiosample.h"
#include "buttonmenu.h"
#include "customstar.h"
#include "decomp.h"
#include "font.h"
#include "formation.h"
#include "mainmenubutton.h"
#include "mechbay.h"
#include "mechchassis.h"
#include "mechvariant.h"
#include "menudata.h"
#include "mousestate.h"
#include "projectarchive.h"
#include "refreshmode.h"
#include "shellglobals.h"
#include "shellmain.h"
#include "simhandoff.h"
#include "simhandoffstate.h"
#include "textglyph.h"
#include "tmpackdatabase.h"
#include "types.h"
#include "video.h"
#include "videodriver.h"
#include "windowstate.h"

#include <string.h>
#include <windows.h>

#ifdef MW2SHELL_RANDOM_ENEMIES
#include <stdlib.h>
#include <time.h>
#endif

#ifdef MW2SHELL_GBL_TRIALS
#include "pilotroster.h"

#include <stdio.h>
#endif

// The mission briefing screen: the mission's stars and their mechs, read from the mission's
// BWD file, and its briefing text and videos.

// SIZE 0x08
// A mech's name on the briefing screen: its glyph and the mech type it shows.
struct MechNameTag {
	TextGlyph* m_glyph; // 0x00
	MechS32 m_type;     // 0x04 — an index into g_mechChassis, negative for none
};

// SIZE 0x20
// A star in a mission's BWD file (node type 0x46). Its mechs' variant names follow, one per
// mech of the star's size.
struct BwdStar {
	MechS32 m_difficulty;         // 0x00 — the enemy star's, see g_enemyStarDifficulty
	MechS32 m_tonnage;            // 0x04
	MechS32 m_count;              // 0x08
	MechS32 m_size;               // 0x0c
	MechChar m_variants[1][0x10]; // 0x10
};

DECOMP_SIZE_ASSERT(MechNameTag, 0x08)
DECOMP_SIZE_ASSERT(Formation, 0x08)

void MissionBriefingCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32);

// The briefing videos of the missions, each with its looping continuation.
// GLOBAL: MW2SHELL 0x1006a1c0
// GLOBAL: MW2SHELLGBL 0x10067a00
MechChar* g_briefingVideos[12][2] = {
	{"aplan01", "aplan01c"},
	{"aplan02", "aplan02c"},
	{"aplan03", "aplan03c"},
	{"aplan04", "aplan04c"},
	{"aplan05", "aplan05c"},
	{"aplan06", "aplan06c"},
	{"aplan07", "aplan07c"},
	{"aplan08", "aplan08c"},
	{"aplan09", "aplan09c"},
	{"aplan10", "aplan10c"},
	{"aplan11", "aplan11c"},
	{"aplan12", "aplan12c"},
};

#ifdef MW2SHELL_GBL_TRIALS
// The missions of the Trials of Grievance, which the screen picks at random; the list ends at the
// first NULL.
// GLOBAL: MW2SHELLGBL 0x10067a60
MechChar* g_briefingScenarios[10] = {
	"jackscn1",
	"chedscn1",
	"edamscn1",
	"provscn1",
	"goudscn1",
	"colbscn1",
	"goatscn1",
	"whizscn1",
	"swisscn1",
};
#else
// The missions of the Trials of Grievance, in order; the list ends at the first NULL.
// GLOBAL: MW2SHELL 0x1006a220
MechChar* g_briefingScenarios[12] = {
	"jackscn1",
	"chedscn1",
	"edamscn1",
	"provscn1",
	"goudscn1",
	"colbscn1",
	"goatscn1",
	"whizscn1",
	"ricoscn1",
	"swisscn1",
};

// The clans' videos, by the index into g_clanNames.
// GLOBAL: MW2SHELL 0x1006a250
MechChar* g_clanVideos[6] = {"wiawolf", "wiajf", "wiaghost", "wiasmoke", "wianova", "wiasteel"};
#endif

// The names of the mechs of the player's star...
// GLOBAL: MW2SHELL 0x1006a268
// GLOBAL: MW2SHELLGBL 0x10067a88
MechNameTag g_playerMechTags[3] = {0};

// ...and of the enemy's.
// GLOBAL: MW2SHELL 0x1006a280
// GLOBAL: MW2SHELLGBL 0x10067aa0
MechNameTag g_enemyMechTags[3] = {0};

// GLOBAL: MW2SHELL 0x1006a298
// GLOBAL: MW2SHELLGBL 0x10067ab8
MechS32 g_briefingChassisCount = MW2SHELL_CHASSIS_COUNT;

// The briefing video, an index into g_briefingVideos.
// GLOBAL: MW2SHELL 0x1006a29c
// GLOBAL: MW2SHELLGBL 0x10067abc
MechS32 g_briefingVideo = 0;

// The formation names of the enemy's star...
// GLOBAL: MW2SHELL 0x1006a2a0
// GLOBAL: MW2SHELLGBL 0x10067ac0
TextGlyph* g_enemyFormationName = NULL;

// ...and of the player's.
// GLOBAL: MW2SHELL 0x1006a2a4
// GLOBAL: MW2SHELLGBL 0x10067ac4
TextGlyph* g_playerFormationName = NULL;

#ifdef MW2SHELL_RANDOM_ENEMIES
// Set once RandomBetween has seeded the C runtime's generator.
// GLOBAL: MW2SHELLGBL 0x10067ac8
MechS32 g_randomSeeded = 0;
#endif

// GLOBAL: MW2SHELL 0x1006a2a8
// GLOBAL: MW2SHELLGBL 0x10067acc
ButtonMenu* g_missionBriefingMenu = NULL;

// Played on LAUNCH.
// GLOBAL: MW2SHELL 0x1006a2b0
// GLOBAL: MW2SHELLGBL 0x10067ad4
AudioSample* g_launchSound = NULL;

// Only for a trial (WM_USER + 0xe). Ghost Bear's Legacy's is the screen's looping ambience.
// GLOBAL: MW2SHELL 0x1006a2b4
// GLOBAL: MW2SHELLGBL 0x10067ad8
AudioSample* g_trialSound = NULL;

#ifdef MW2SHELL_GBL_TRIALS
// Set while a button is highlighted: EXIT's video, or the mech's name in the highlight colours.
// GLOBAL: MW2SHELLGBL 0x10067adc
MechU8 g_buttonHighlighted = 0;

// Set while the mech's name is drawn in the highlight colours.
// GLOBAL: MW2SHELLGBL 0x10067ae0
MechU8 g_nameHighlighted = 0;

// Which of the mech lab's two loops plays: 0 videos 0x11 and 0xf, 1 video 0x12.
// GLOBAL: MW2SHELLGBL 0x10067ae4
MechS32 g_labLoop = 0;
#endif

// Set once the briefing's quick tips have been shown.
// GLOBAL: MW2SHELL 0x1006a2b8
// GLOBAL: MW2SHELLGBL 0x10067ae8
MechS32 g_briefingTipsShown = 0;

// The text colors: each color maps to itself, but 0 is transparent and 1 is drawn in 0x22.
// GLOBAL: MW2SHELL 0x10090058
// GLOBAL: MW2SHELLGBL 0x10091698
MechU8 g_briefingTextColors[0x100];

// The player's clan and the rival clan, indices into g_clanNames and g_clanVideos. They are
// never the same.
// GLOBAL: MW2SHELL 0x10090170
// GLOBAL: MW2SHELLGBL 0x100917b0
MechS32 g_briefingClan;

// The three lines of briefing text.
// GLOBAL: MW2SHELL 0x10090160
// GLOBAL: MW2SHELLGBL 0x100917a0
TextGlyph* g_briefingLines[3];

// The formations of the player's star and the enemy's, indices into g_formations.
// GLOBAL: MW2SHELL 0x1009016c
// GLOBAL: MW2SHELLGBL 0x100917ac
MechS32 g_playerFormation;

// GLOBAL: MW2SHELL 0x10090158
// GLOBAL: MW2SHELLGBL 0x10091798
MechS32 g_briefingRival;

// DrawMissionBriefing's p_wParam: WM_USER + 0xe for a trial.
// GLOBAL: MW2SHELL 0x10090174
// GLOBAL: MW2SHELLGBL 0x100917b4
WPARAM g_briefingMessage;

// GLOBAL: MW2SHELL 0x10090178
// GLOBAL: MW2SHELLGBL 0x100917b8
MechS32 g_enemyFormation;

#ifdef MW2SHELL_GBL_TRIALS
// The mech names' highlight colours: g_briefingTextColors with 1 drawn in 0x5a.
// GLOBAL: MW2SHELLGBL 0x100917c0
MechU8 g_highlightColors[0x100];

// The mission the screen last showed, which it shows again on coming back from the mech bay.
// GLOBAL: MW2SHELLGBL 0x100918c0
MechS32 g_lastMission;
#endif

// The briefing text line being built. Nothing uses Ghost Bear's Legacy's, whose room is the same,
// between the same neighbours.
// GLOBAL: MW2SHELL 0x10090180
// GLOBAL: MW2SHELLGBL 0x100918c8
MechChar g_briefingLine[0x100];

// The mission, an index into g_briefingScenarios.
// GLOBAL: MW2SHELL 0x10090280
// GLOBAL: MW2SHELLGBL 0x100919c8
MechS32 g_briefingMission;

// Sets up a star from a BWD star node, and registers its mechs' variants.
// FUNCTION: MW2SHELL 0x10037c60
// FUNCTION: MW2SHELLGBL 0x100219a0
void LoadStar(MechS32 p_star, BwdStar* p_data)
{
	MechS32 i;

	SelectStar(p_star, 0, p_data->m_size, p_data->m_count, p_data->m_tonnage);
	for (i = 0; i < p_data->m_size; i++) {
		SetStarMech(i, p_data->m_variants[i], NULL);
	}
	SelectStar(p_star, 0, p_data->m_size, p_data->m_count, p_data->m_tonnage);
}

// Reads the mission's BWD file (the scenario's first four letters + "brf2"): its briefing
// name, optionally its two stars (p_stars) and its briefing video and text (p_video).
#ifdef MW2SHELL_BRIEFING_VIDEO_ONLY
// FUNCTION: MW2SHELLGBL 0x10021a39
void ShellApplyMissionUiInfo(MechChar* p_scenario, MechS32 p_stars, MechS32 p_video)
{
	MechS32* briefing;
	MechChar name[16];
	MechS32* star;
	MechS32* file;
	MechS32* title;

	strcpy(name, p_scenario);
	name[4] = '\0';
	strcat(name, "brf2");

	file = (MechS32*) g_projectArchive->GetResourceByName(name, 0xe, "BWD");
	if (!file) {
		return;
	}

	title = g_projectArchive->FindNextBwdNode(file, 0x47, NULL);
	if (title) {
		strcpy(g_missionName, (MechChar*) (title + 2));
	}

	if (p_stars) {
		star = g_projectArchive->FindNextBwdNode(file, 0x46, NULL);
		if (star) {
			LoadStar(0, (BwdStar*) (star + 2));
		}

		star = g_projectArchive->FindNextBwdNode(file, 0x46, star);
		if (star) {
			LoadStar(1, (BwdStar*) (star + 2));
			g_enemyStarDifficulty = star[2];
		}
	}

	SelectStar(0, -1, -1, -1, -1);
	SetStarMech(0, NULL, NULL);

	if (p_video) {
		briefing = g_projectArchive->FindNextBwdNode(file, 0x45, NULL);
		if (briefing) {
			g_briefingVideo = briefing[2] - 1;
			if (g_briefingVideo < 0 || g_briefingVideo >= 12) {
				g_briefingVideo = 0;
			}

			PlayVideo(0, g_briefingVideos[g_briefingVideo][0], 0x9c, 0x34, 0x42, 0);
		}
	}

	g_projectArchive->ReleaseResourceByName(name, 0xe, "BWD");
}
#else
// FUNCTION: MW2SHELL 0x10037cf7
void ShellApplyMissionUiInfo(MechChar* p_scenario, MechS32 p_stars, MechS32 p_video)
{
	MechS32* briefing;
	MechChar name[16];
	MechS32* star;
	MechS32* file;
	MechS32 i;
	MechS32 pos;
	MechS32 j;
	MechS32* title;

	strcpy(name, p_scenario);
	name[4] = '\0';
	strcat(name, "brf2");

	file = (MechS32*) g_projectArchive->GetResourceByName(name, 0xe, "BWD");
	if (!file) {
		return;
	}

	title = g_projectArchive->FindNextBwdNode(file, 0x47, NULL);
	if (title) {
		strcpy(g_missionName, (MechChar*) (title + 2));
	}

	if (p_stars) {
		star = g_projectArchive->FindNextBwdNode(file, 0x46, NULL);
		if (star) {
			LoadStar(0, (BwdStar*) (star + 2));
		}

		star = g_projectArchive->FindNextBwdNode(file, 0x46, star);
		if (star) {
			LoadStar(1, (BwdStar*) (star + 2));
			g_enemyStarDifficulty = star[2];
		}
	}

	SelectStar(0, -1, -1, -1, -1);
	SetStarMech(0, NULL, NULL);

	if (p_video) {
		briefing = g_projectArchive->FindNextBwdNode(file, 0x45, NULL);
		if (briefing) {
			g_briefingVideo = briefing[2] - 1;
			if (g_briefingVideo < 0 || g_briefingVideo >= 12) {
				g_briefingVideo = 0;
			}

			PlayVideo(0, g_briefingVideos[g_briefingVideo][0], 0x19e, 10, 0x42, 0);

			pos = 0;
			for (i = 0; i < 3; i++, pos++) {
				for (j = 0; pos < briefing[1] - 0xc && ((MechChar*) briefing)[pos + 0xc] >= ' '; pos++, j++) {
					g_briefingLine[j] = ((MechChar*) briefing)[pos + 0xc];
				}
				g_briefingLine[j] = '\0';

				if (g_briefingLines[i]) {
					delete g_briefingLines[i];
				}
				g_briefingLines[i] = g_textFont->AddText(0xef, i * 12 + 0x45, g_briefingLine, g_briefingTextColors);
			}
		}
	}

	g_projectArchive->ReleaseResourceByName(name, 0xe, "BWD");
}
#endif

// The colours the mission screens' mech name tags are drawn in.
#ifdef MW2SHELL_MECH_NAME_COLORS
#define MECH_NAME_COLORS , (undefined*) g_briefingTextColors
#else
#define MECH_NAME_COLORS
#endif

// Shows the name of mech type p_type at (p_left, p_top), replacing the tag's previous glyph.
#ifdef MW2SHELL_MECH_NAME_COLORS
// FUNCTION: MW2SHELLGBL 0x10021bfa
void ShowMechName(MechNameTag* p_tag, MechS32 p_type, MechS32 p_left, MechS32 p_top, undefined* p_colors)
{
	p_tag->m_type = p_type;
	if (p_tag->m_glyph) {
		delete p_tag->m_glyph;
	}

	p_tag->m_glyph = g_textFont->AddText(
		p_left,
		p_top,
		p_type >= 0 ? g_mechChassis[p_tag->m_type].m_name : (MechChar*) " MECH LAB      ",
		p_colors
	);
}
#else
// FUNCTION: MW2SHELL 0x10037feb
void ShowMechName(MechNameTag* p_tag, MechS32 p_type, MechS32 p_left, MechS32 p_top)
{
	p_tag->m_type = p_type;
	if (p_tag->m_glyph) {
		delete p_tag->m_glyph;
	}

	p_tag->m_glyph = g_textFont->AddText(
		p_left,
		p_top,
		p_type >= 0 ? g_mechChassis[p_tag->m_type].m_name : (MechChar*) "[none]",
		g_briefingTextColors
	);
}
#endif

// Shows the formation names of both stars.
// FUNCTION: MW2SHELL 0x10038093
// FUNCTION: MW2SHELLGBL 0x10021ca1
void ShowFormationNames()
{
	POINT* pos;

	g_playerFormation = GetStarFormation(0);
	if (g_playerFormationName) {
		delete g_playerFormationName;
	}
	pos = &g_missionBriefingButtons[6].m_textPos;
	g_playerFormationName =
		g_textFont->AddText(pos->x, pos->y, g_formations[g_playerFormation].m_name, g_briefingTextColors);

	g_enemyFormation = GetStarFormation(1);
	if (g_enemyFormationName) {
		delete g_enemyFormationName;
	}
	pos = &g_missionBriefingButtons[17].m_textPos;
	g_enemyFormationName =
		g_textFont->AddText(pos->x, pos->y, g_formations[g_enemyFormation].m_name, g_briefingTextColors);
}

#ifdef MW2SHELL_RANDOM_ENEMIES
// A random number from p_min up to p_max, seeding the generator from the clock the first time.
// FUNCTION: MW2SHELLGBL 0x10021dd0
MechS32 RandomBetween(MechS32 p_min, MechS32 p_max)
{
	MechS32 value;

	if (!g_randomSeeded) {
		srand(clock());
		g_randomSeeded = 1;
	}

	value = (MechS32) (rand() / 32767.0 * (p_max - p_min) + p_min);
	return value;
}

// Picks a value by the pilot of the player's first mech: 31 and 30 for the sixth and seventh cheat
// callsigns, 29 for anyone else.
// FUNCTION: MW2SHELLGBL 0x10021e3d
MechS32 GetChassisCount()
{
	CustomStar* star;

	star = GetStar(0);
	if (!strcmp(star->m_mechs[0].m_pilot, g_cheatCallsigns[5])) {
		return 0x1f;
	}
	if (!strcmp(star->m_mechs[0].m_pilot, g_cheatCallsigns[6])) {
		return 0x1e;
	}

	return 0x1d;
}
#else
// Picks a value by the pilot of the player's first mech: 0x12 for Enzo, 0x11 for Hobbes, 0x10
// for Calvin and 0xf for anyone else.
// FUNCTION: MW2SHELL 0x100381c2
MechS32 GetChassisCount()
{
	CustomStar* star;

	star = GetStar(0);
	if (!strcmp(star->m_mechs[0].m_pilot, "Enzo")) {
		return 0x12;
	}
	if (!strcmp(star->m_mechs[0].m_pilot, "Hobbes")) {
		return 0x11;
	}
	if (!strcmp(star->m_mechs[0].m_pilot, "Calvin")) {
		return 0x10;
	}

	return 0xf;
}
#endif

#ifdef MW2SHELL_GBL_TRIALS
// Sets up the trials' screen. Coming from the clan hall keeps the pilot's star in the pilot record
// and picks a mission at random, as a mission does on its return; from the mech bay it shows the
// mission it showed before.
// FUNCTION: MW2SHELLGBL 0x10021eb0
void DrawMissionBriefing(TMPackDataBase* p_database, MechChar** p_scenario, WPARAM p_wParam)
{
	POINT* pos;
	void* audioData = NULL;
	MechChar video[16];
	MechS32 i;
	MechS32 audioSize;

	g_briefingMessage = p_wParam;
	g_briefingChassisCount = GetChassisCount();
	if (p_wParam == c_msgClanHall) {
		g_currentPilot->m_trialStar = *GetStar(0);
		SavePilotRoster();
	}

	for (i = 1; i < 0x100; i++) {
		g_briefingTextColors[i] = i;
		g_highlightColors[i] = i;
	}
	g_briefingTextColors[0] = 0xff;
	g_briefingTextColors[1] = 1;
	g_highlightColors[0] = 0xff;
	g_highlightColors[1] = 0x5a;

	*p_scenario = "pinkscn1";
	p_database->GetDBItem(0x50, &audioData, &audioSize);
	g_launchSound = new AudioSample(g_audioSubsystem, audioData, audioSize);
	p_database->GetDBItem(0x7a, &audioData, &audioSize);
	g_trialSound = new AudioSample(g_audioSubsystem, audioData, audioSize);
	g_videoDriver->LoadBackground(p_database, 9);

	g_missionBriefingMenu = new ButtonMenu(g_videoDriver, g_defaultFont, 0, g_missionBriefingButtons, 5);
	for (i = 0; i < 3; i++) {
		g_briefingLines[i] = NULL;
	}

	if (p_wParam == c_msgClanHall || p_wParam == c_msgLaunchSim) {
		g_simHandoff.m_briefingMission = RandomBetween(0, 0x59) / 10;
	}
	else if (p_wParam == c_msgMechBay) {
		g_simHandoff.m_briefingMission = g_lastMission;
	}
	g_lastMission = g_simHandoff.m_briefingMission;
	g_briefingMission = g_simHandoff.m_briefingMission;
	g_briefingVideo = 0;
	*p_scenario = g_briefingScenarios[g_briefingMission];
	ShellApplyMissionUiInfo(g_briefingScenarios[g_briefingMission], p_wParam == c_msgClanHall, 1);

	g_briefingClan = 2;
	g_briefingRival = 1;
	g_playerMechTags[0].m_glyph = NULL;
	pos = &g_missionBriefingButtons[3].m_textPos;
	SelectStar(0, -1, -1, -1, -1);
	if (p_wParam == c_msgClanHall) {
		ShowMechName(&g_playerMechTags[0], GetStarMechChassis(0), pos->x, pos->y, g_briefingTextColors);
	}
	else {
		ShowMechName(
			&g_playerMechTags[0],
			g_currentPilot->m_star.m_mechs[0].m_chassis,
			pos->x,
			pos->y,
			g_briefingTextColors
		);
	}
	SelectStar(0, -1, 1, 1, -1);

	g_enemyFormationName = NULL;
	g_playerFormationName = NULL;

	sprintf(video, "agbcs%s", g_mechChassis[GetStarMechChassis(0)].m_code);
	PlayVideo(0x19, video, 0x67, 0xee, 0x48, 0x14);
	ShowVideo(0x19);
	SetVideoFlags(0x19, 1, 0);

	PlayVideo(0x11, "wgbcs001", 0x158, 0x81, 0x261, 0);
	PlayVideo(0xf, "wgbcs010", 0x172, 0x11c, 0x261, 0);
	PlayVideo(0x12, "wgbcs002", 0x151, 0x7f, 0x261, 0);
	ShowVideo(0x11);
	SetVideoFlags(0x11, 1, 0);
	ShowVideo(0xf);
	SetVideoFlags(0xf, 1, 0);

	PlayVideo(0x14, "wgbcs005", 0x3b, 0xed, 0x48, 0);
	PlayVideo(0x15, "wgbcs006", 0x21c, 0x85, 0x48, 0);
	PlayVideo(0x16, "wgbcs007", 0x8b, 0x24, 0x48, 0);
	PlayVideo(0x17, "wgbcs008", 0x145, 0x23, 0x48, 0);
	PlayVideo(0x10, "wgbcs004", 0x1d9, 9, 0x41, 0);
	PlayVideo(0x18, "wgbcs009", 0x198, 0x192, 0x41, 0);
	PlayVideo(0x13, "wgbcs003", 0x9a, 0x196, 0x44, 0);
	SetVideoFrame(0x10, 0);
	ShowVideo(0x10);
	SetVideoFrame(0x18, 0);
	ShowVideo(0x18);

	if (g_trialSound) {
		g_trialSound->SetVolume(0x46);
	}
	if (g_trialSound) {
		g_trialSound->EnableLoop();
	}
	if (g_trialSound) {
		g_trialSound->Start();
	}
	if (g_launchSound) {
		g_launchSound->SetVolume(0x32);
	}

	RegisterScreenFunction(MissionBriefingCallback);
	UpdateVideos();
	g_videoDriver->DrawShell();
}
#else
// Sets up the mission briefing screen. p_wParam is WM_USER + 0xe for a trial.
// FUNCTION: MW2SHELL 0x100382e6
void DrawMissionBriefing(TMPackDataBase* p_database, MechChar** p_scenario, WPARAM p_wParam)
{
	POINT* pos;
	void* audioData = NULL;
	MechS32 i;
	MechS32 audioSize;

	g_briefingMessage = p_wParam;
	g_briefingChassisCount = GetChassisCount();

	for (i = 1; i < 0x100; i++) {
		g_briefingTextColors[i] = i;
	}
	g_briefingTextColors[0] = 0xff;
	g_briefingTextColors[1] = 0x22;

	*p_scenario = "pinkscn1";
	p_database->GetDBItem(78, &audioData, &audioSize);
	g_launchSound = new AudioSample(g_audioSubsystem, audioData, audioSize);
	if (p_wParam == c_msgMainMenu) {
		p_database->GetDBItem(82, &audioData, &audioSize);
		g_trialSound = new AudioSample(g_audioSubsystem, audioData, audioSize);
	}

	g_missionBriefingMenu = new ButtonMenu(g_videoDriver, g_defaultFont, 0, g_missionBriefingButtons, 0x19);
	for (i = 0; i < 3; i++) {
		g_briefingLines[i] = NULL;
	}

	if (p_wParam == c_msgMainMenu) {
		g_simHandoff.m_briefingMission = 0;
	}
	g_briefingMission = g_simHandoff.m_briefingMission;
	g_briefingVideo = 0;
	*p_scenario = g_briefingScenarios[g_briefingMission];
	ShellApplyMissionUiInfo(g_briefingScenarios[g_briefingMission], p_wParam == c_msgMainMenu, 1);

	g_briefingClan = 0;
	PlayVideo(1, g_clanVideos[g_briefingClan], 0xd, 0xcd, 6, 0);
	g_briefingRival = 1;
	PlayVideo(2, g_clanVideos[g_briefingRival], 0x1e3, 0x149, 6, 0);

	for (i = 0; i < 3; i++) {
		g_playerMechTags[i].m_glyph = NULL;
		pos = &g_missionBriefingButtons[i + 3].m_textPos;
		SelectStar(0, -1, -1, -1, -1);
		ShowMechName(&g_playerMechTags[i], GetStarMechChassis(i), pos->x, pos->y MECH_NAME_COLORS);

		g_enemyMechTags[i].m_glyph = NULL;
		pos = &g_missionBriefingButtons[i + 0xe].m_textPos;
		SelectStar(1, -1, -1, -1, -1);
		ShowMechName(&g_enemyMechTags[i], GetStarMechChassis(i), pos->x, pos->y MECH_NAME_COLORS);
	}
	SelectStar(0, -1, -1, -1, -1);

	g_enemyFormationName = NULL;
	g_playerFormationName = NULL;
	ShowFormationNames();

	if (g_trialSound) {
		g_trialSound->SetVolume(0x1e);
		g_trialSound->Start();
	}

	PlayVideo(0x10, "wialanch", 0xd1, 0x173, 0x24, 0);
	RegisterScreenFunction(MissionBriefingCallback);
	g_videoDriver->LoadBackground(p_database, 9);
	UpdateVideos();
	g_videoDriver->DrawShell();
}
#endif

#ifdef MW2SHELL_GBL_TRIALS
// The trials' frame: the mech lab's loops, LAUNCH, EXIT (to the clan hall), the mech bay, another
// mission at random and the player's mech (next and previous). Pointing at EXIT or at the mech's
// buttons highlights them. Leaving for the clan hall or the game puts the pilot's star back.
// FUNCTION: MW2SHELLGBL 0x100224d2
void MissionBriefingCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar** p_scenario, MechS32 p_msg)
{
	POINT* pos;
	MechChar* variant;
	MechChar video[16];
	MechS32 i;
	MechS32 button;

	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	if (!IsVideoPlaying(0)) {
		PlayVideo(0, g_briefingVideos[g_briefingVideo][1], 0x9c, 0x34, 0x4a, 0);
	}

	if (!g_labLoop && !IsVideoPlaying(0x11) && !IsVideoPlaying(0xf)) {
		g_labLoop = 1;
		SetVideoFlags(0x11, 1, 1);
		SetVideoFlags(0x11, 0x20, 0x20);
		SetVideoFlags(0xf, 1, 1);
		SetVideoFlags(0xf, 0x20, 0x20);
		SetVideoFlags(0x12, 1, 0);
		ShowVideo(0x12);
	}
	else if (g_labLoop == 1 && !IsVideoPlaying(0x12)) {
		g_labLoop = 0;
		SetVideoFlags(0x12, 1, 1);
		SetVideoFlags(0x12, 0x20, 0x20);
		SetVideoFlags(0x11, 1, 0);
		ShowVideo(0x11);
		SetVideoFlags(0xf, 1, 0);
		ShowVideo(0xf);
	}

	button = g_missionBriefingMenu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
	switch (button) {
	case 0:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		SetVideoFrame(0x10, 1);
		ShowVideo(0x10);
		UpdateVideos();
		if (g_launchSound) {
			g_launchSound->Start();
		}
		PrjBuildPlayerStarTemplates(g_briefingClan, g_briefingRival);
		p_msg = c_msgLaunchSim;
		break;
	case 1:
		if (!g_buttonHighlighted) {
			SetVideoFrame(0x18, 1);
			ShowVideo(0x18);
			g_buttonHighlighted = 1;
		}
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgClanHall;
		break;
	case 12:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		g_briefingMission = RandomBetween(0, 9);
		if (!g_briefingScenarios[g_briefingMission]) {
			g_briefingMission = 0;
		}
		*p_scenario = g_briefingScenarios[g_briefingMission];
		ShellApplyMissionUiInfo(g_briefingScenarios[g_briefingMission], 1, 1);
		for (i = 0; i < 3; i++) {
			pos = &g_missionBriefingButtons[i + 3].m_textPos;
			SelectStar(0, -1, -1, -1, -1);
			ShowMechName(&g_playerMechTags[i], GetStarMechChassis(i), pos->x, pos->y, g_briefingTextColors);

			pos = &g_missionBriefingButtons[i + 0xe].m_textPos;
			SelectStar(1, -1, -1, -1, -1);
			ShowMechName(&g_enemyMechTags[i], GetStarMechChassis(i), pos->x, pos->y, g_briefingTextColors);
		}
		SelectStar(0, -1, -1, -1, -1);
		ShowFormationNames();
		break;
	case 3:
	case 5:
	case 7:
		if (!g_buttonHighlighted || g_nameHighlighted) {
			pos = &g_missionBriefingButtons[3].m_textPos;
			ShowMechName(&g_playerMechTags[0], GetStarMechChassis(0), pos->x, pos->y, g_highlightColors);
			g_buttonHighlighted = 1;
			g_nameHighlighted = 1;
		}
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		pos = &g_missionBriefingButtons[button].m_textPos;
		i = button - 3;
		do {
			g_playerMechTags[i].m_type++;
			if (g_playerMechTags[i].m_type >= g_briefingChassisCount) {
				g_playerMechTags[i].m_type = -1;
				variant = "";
			}
			else {
				variant = g_mechChassis[g_playerMechTags[i].m_type].m_prefix;
			}
			SelectStar(0, -1, -1, -1, -1);
		} while (!SetStarMech(i, variant, NULL));
		ShowMechName(&g_playerMechTags[i], GetStarMechChassis(i), pos->x, pos->y, g_highlightColors);
		SetVideoFlags(0x19, 0x40000000, 0x40000000);
		sprintf(video, "agbcs%s", g_mechChassis[GetStarMechChassis(0)].m_code);
		PlayVideo(0x19, video, 0x67, 0xee, 0x48, 0x14);
		ShowVideo(0x19);
		SetVideoFlags(0x19, 1, 0);
		break;
	case 4:
	case 8:
	case 9:
		if (!g_buttonHighlighted || g_nameHighlighted) {
			pos = &g_missionBriefingButtons[4].m_textPos;
			ShowMechName(&g_playerMechTags[0], GetStarMechChassis(0), pos->x, pos->y, g_highlightColors);
			g_buttonHighlighted = 1;
			g_nameHighlighted = 1;
		}
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		pos = &g_missionBriefingButtons[button - 1].m_textPos;
		i = button - 4;
		do {
			g_playerMechTags[i].m_type--;
			if (g_playerMechTags[i].m_type == -1) {
				variant = "";
			}
			else {
				if (g_playerMechTags[i].m_type == -2) {
					g_playerMechTags[i].m_type = g_briefingChassisCount - 1;
				}
				variant = g_mechChassis[g_playerMechTags[i].m_type].m_prefix;
			}
			SelectStar(0, -1, -1, -1, -1);
		} while (!SetStarMech(i, variant, NULL));
		ShowMechName(&g_playerMechTags[i], GetStarMechChassis(i), pos->x, pos->y, g_briefingTextColors);
		SetVideoFlags(0x19, 0x40000000, 0x40000000);
		sprintf(video, "agbcs%s", g_mechChassis[GetStarMechChassis(0)].m_code);
		PlayVideo(0x19, video, 0x67, 0xee, 0x48, 0x14);
		ShowVideo(0x19);
		SetVideoFlags(0x19, 1, 0);
		break;
	case 2:
		if (!g_buttonHighlighted || g_nameHighlighted) {
			pos = &g_missionBriefingButtons[4].m_textPos;
			ShowMechName(&g_playerMechTags[0], -1, pos->x, pos->y, g_highlightColors);
			g_buttonHighlighted = 1;
			g_nameHighlighted = 1;
		}
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgMechBay;
		SelectStar(0, -1, -1, -1, -1);
		break;
	default:
		if (g_buttonHighlighted) {
			SetVideoFrame(0x18, 0);
			ShowVideo(0x18);
			pos = &g_missionBriefingButtons[3].m_textPos;
			ShowMechName(&g_playerMechTags[0], GetStarMechChassis(0), pos->x, pos->y, g_briefingTextColors);
			g_buttonHighlighted = 0;
			g_nameHighlighted = 0;
		}
		break;
	}

done:
	if (p_msg != c_msgScreenFrame) {
		CloseAllVideos();
		g_labLoop = 0;
		delete g_missionBriefingMenu;
		g_missionBriefingMenu = NULL;
		delete g_launchSound;
		g_launchSound = NULL;
		if (g_trialSound) {
			delete g_trialSound;
			g_trialSound = NULL;
		}
		g_videoDriver->ClearGlyphs(TRUE);
		g_simHandoff.m_briefingMission = g_briefingMission;
		g_briefingTipsShown = 0;
		if (p_msg == c_msgClanHall || p_msg == c_msgQuit) {
			SelectStar(
				0,
				-1,
				g_currentPilot->m_trialStar.m_size,
				g_currentPilot->m_trialStar.m_count,
				g_currentPilot->m_trialStar.m_tonnage
			);
			for (i = 0; i < g_currentPilot->m_trialStar.m_count; i++) {
				SetStarMech(
					i,
					g_currentPilot->m_trialStar.m_mechs[i].m_variant,
					g_currentPilot->m_trialStar.m_mechs[i].m_pilot,
					NULL
				);
			}
		}
		SavePilotRoster();
		PostMessage(g_gameWindow, p_msg, c_msgTrials, 0);
		UnregisterScreenFunction(MissionBriefingCallback);
	}
}
#else
// The mission briefing's frame: LAUNCH, EXIT, the next mission, both clans' videos, the mechs
// and formations of both stars (next and previous), and the two stars' accept and config.
// FUNCTION: MW2SHELL 0x10038744
void MissionBriefingCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar** p_scenario, MechS32 p_msg)
{
	POINT* pos;
	MechChar* variant;
	MechS32 i;
	MechS32 button;

	// The original skips the frame's work with a goto, like StarConfigCallback.
	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	if (g_quickTips && !g_briefingTipsShown && g_briefingMessage == c_msgMainMenu) {
		DialogBoxParam(g_module, MAKEINTRESOURCE(0x6f), g_gameWindow, (DLGPROC) OkDialogProc, 0);
		g_briefingTipsShown = 1;
	}

	button = g_missionBriefingMenu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
	switch (button) {
	case 0:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		ShowVideo(0x10);
		UpdateVideos();
		g_launchSound->PlayAndWait();
		PrjBuildPlayerStarTemplates(g_briefingClan, g_briefingRival);
		p_msg = c_msgLaunchSim;
		break;
	case 1:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgMainMenu;
		break;
	case 2:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		g_briefingMission++;
		if (!g_briefingScenarios[g_briefingMission]) {
			g_briefingMission = 0;
		}
		*p_scenario = g_briefingScenarios[g_briefingMission];
		ShellApplyMissionUiInfo(g_briefingScenarios[g_briefingMission], 1, 1);
		for (i = 0; i < 3; i++) {
			pos = &g_missionBriefingButtons[i + 3].m_textPos;
			SelectStar(0, -1, -1, -1, -1);
			ShowMechName(&g_playerMechTags[i], GetStarMechChassis(i), pos->x, pos->y MECH_NAME_COLORS);

			pos = &g_missionBriefingButtons[i + 0xe].m_textPos;
			SelectStar(1, -1, -1, -1, -1);
			ShowMechName(&g_enemyMechTags[i], GetStarMechChassis(i), pos->x, pos->y MECH_NAME_COLORS);
		}
		SelectStar(0, -1, -1, -1, -1);
		ShowFormationNames();
		break;
	case 11:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		g_briefingClan++;
		if (g_briefingClan >= 6) {
			g_briefingClan = 0;
		}
		if (g_briefingRival == g_briefingClan) {
			g_briefingClan++;
		}
		if (g_briefingClan >= 6) {
			g_briefingClan = 0;
		}
		PlayVideo(1, g_clanVideos[g_briefingClan], 0xd, 0xcd, 6, 0);
		break;
	case 22:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		g_briefingRival++;
		if (g_briefingRival >= 6) {
			g_briefingRival = 0;
		}
		if (g_briefingRival == g_briefingClan) {
			g_briefingRival++;
		}
		if (g_briefingRival >= 6) {
			g_briefingRival = 0;
		}
		PlayVideo(2, g_clanVideos[g_briefingRival], 0x1e3, 0x149, 6, 0);
		break;
	case 3:
	case 4:
	case 5:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		pos = &g_missionBriefingButtons[button].m_textPos;
		i = button - 3;
		do {
			g_playerMechTags[i].m_type++;
			if (g_playerMechTags[i].m_type >= g_briefingChassisCount) {
				g_playerMechTags[i].m_type = -1;
				variant = "";
			}
			else {
				variant = g_mechChassis[g_playerMechTags[i].m_type].m_prefix;
			}
			SelectStar(0, -1, -1, -1, -1);
		} while (!SetStarMech(i, variant, NULL));
		ShowMechName(&g_playerMechTags[i], GetStarMechChassis(i), pos->x, pos->y MECH_NAME_COLORS);
		break;
	case 7:
	case 8:
	case 9:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		pos = &g_missionBriefingButtons[button - 4].m_textPos;
		i = button - 7;
		do {
			g_playerMechTags[i].m_type--;
			if (g_playerMechTags[i].m_type == -1) {
				variant = "";
			}
			else {
				if (g_playerMechTags[i].m_type == -2) {
					g_playerMechTags[i].m_type = g_briefingChassisCount - 1;
				}
				variant = g_mechChassis[g_playerMechTags[i].m_type].m_prefix;
			}
			SelectStar(0, -1, -1, -1, -1);
		} while (!SetStarMech(i, variant, NULL));
		ShowMechName(&g_playerMechTags[i], GetStarMechChassis(i), pos->x, pos->y MECH_NAME_COLORS);
		break;
	case 14:
	case 15:
	case 16:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		pos = &g_missionBriefingButtons[button].m_textPos;
		i = button - 14;
		do {
			g_enemyMechTags[i].m_type++;
			if (g_enemyMechTags[i].m_type >= g_briefingChassisCount) {
				g_enemyMechTags[i].m_type = -1;
				variant = "";
			}
			else {
				variant = g_mechChassis[g_enemyMechTags[i].m_type].m_prefix;
			}
			SelectStar(1, -1, -1, -1, -1);
		} while (!SetStarMech(i, variant, NULL));
		ShowMechName(&g_enemyMechTags[i], GetStarMechChassis(i), pos->x, pos->y MECH_NAME_COLORS);
		break;
	case 18:
	case 19:
	case 20:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		pos = &g_missionBriefingButtons[button - 4].m_textPos;
		i = button - 18;
		do {
			g_enemyMechTags[i].m_type--;
			if (g_enemyMechTags[i].m_type == -1) {
				variant = "";
			}
			else {
				if (g_enemyMechTags[i].m_type == -2) {
					g_enemyMechTags[i].m_type = g_briefingChassisCount - 1;
				}
				variant = g_mechChassis[g_enemyMechTags[i].m_type].m_prefix;
			}
			SelectStar(1, -1, -1, -1, -1);
		} while (!SetStarMech(i, variant, NULL));
		ShowMechName(&g_enemyMechTags[i], GetStarMechChassis(i), pos->x, pos->y MECH_NAME_COLORS);
		break;
	case 6:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		g_playerFormation++;
		if (g_playerFormation >= 6) {
			g_playerFormation = 0;
		}
		SelectStar(0, g_playerFormation, -1, -1, -1);
		ShowFormationNames();
		break;
	case 10:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		if (--g_playerFormation < 0) {
			g_playerFormation = 5;
		}
		SelectStar(0, g_playerFormation, -1, -1, -1);
		ShowFormationNames();
		break;
	case 17:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		g_enemyFormation++;
		if (g_enemyFormation >= 6) {
			g_enemyFormation = 0;
		}
		SelectStar(1, g_enemyFormation, -1, -1, -1);
		ShowFormationNames();
		break;
	case 21:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		if (--g_enemyFormation < 0) {
			g_enemyFormation = 5;
		}
		SelectStar(1, g_enemyFormation, -1, -1, -1);
		ShowFormationNames();
		break;
	case 13:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgStarConfig;
		SelectStar(0, -1, -1, -1, -1);
		break;
	case 24:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgStarConfig;
		SelectStar(1, -1, -1, -1, -1);
		break;
	case 12:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgMechBay;
		SelectStar(0, -1, -1, -1, -1);
		break;
	case 23:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgMechBay;
		SelectStar(1, -1, -1, -1, -1);
		break;
	default:
		break;
	}

	if (!IsVideoPlaying(0)) {
		PlayVideo(0, g_briefingVideos[g_briefingVideo][1], 0x19e, 10, 0x4a, 0);
	}

done:
	if (p_msg != c_msgScreenFrame) {
		CloseAllVideos();
		delete g_missionBriefingMenu;
		delete g_launchSound;
		if (g_trialSound) {
			delete g_trialSound;
			g_trialSound = NULL;
		}
		g_videoDriver->ClearGlyphs(TRUE);
		g_simHandoff.m_briefingMission = g_briefingMission;
		g_briefingTipsShown = 0;
		PostMessage(g_gameWindow, p_msg, c_msgTrials, 0);
		UnregisterScreenFunction(MissionBriefingCallback);
	}
}
#endif
