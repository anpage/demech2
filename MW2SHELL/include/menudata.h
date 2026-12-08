#ifndef MENUDATA_H
#define MENUDATA_H

#include "campaignmission.h"
#include "formation.h"
#include "mainmenubutton.h"
#include "menuscreen.h"
#ifdef MW2SHELL_GBL
#include "shellvideolist.h"
#endif
#include "types.h"

// The globals of menudata.cpp (31cc/ or gbl/) that other units use.
extern MechS32 g_textTabStops[19];
extern char* g_databaseName;
#ifdef MW2SHELL_SOUND_DATABASE
extern char* g_soundDatabaseName;
#endif
extern MechChar* g_archiveNames[2];
extern Formation g_formations[6];
extern MainMenuButton g_mainMenuButtons[4];
#ifdef MW2SHELL_GBL
// Ghost Bear's Legacy's tables (gbl/menudata.cpp) have fewer entries.
extern MainMenuButton g_missionBriefingButtons[5];
#else
extern MainMenuButton g_missionBriefingButtons[0x19];
#endif
extern CampaignMission* g_campaignMissions[2];
extern MechChar** g_trainingScenarios[2];
#ifdef MW2SHELL_GBL
extern MenuScreen g_clanHallScreens[4];
extern MenuScreen g_rosterScreens[2];
extern MenuScreen g_archiveScreens[2];
extern MenuScreen g_starConfigScreens[2];
extern MenuScreen g_readyRoomScreens[1];
extern MenuScreen g_debriefScreens[2];
extern MenuScreen g_aftermathScreens[2];
extern MenuScreen g_briefingScreens[2];
extern MenuScreen g_situationScreens[2];
extern MenuScreen g_cadetTrainingScreens[1];
extern MenuScreen g_mechBayScreens[3];
extern MenuScreen g_hallOfHonorScreens[2];
extern ShellVideoList g_clanHallVideoLists[3];
#else
extern MenuScreen g_clanHallScreens[3];
extern MenuScreen g_rosterScreens[3];
extern MenuScreen g_archiveScreens[3];
extern MenuScreen g_starConfigScreens[3];
extern MenuScreen g_readyRoomScreens[3];
extern MenuScreen g_debriefScreens[3];
extern MenuScreen g_aftermathScreens[3];
extern MenuScreen g_briefingScreens[3];
extern MenuScreen g_situationScreens[3];
extern MenuScreen g_cadetTrainingScreens[3];
extern MenuScreen g_mechBayScreens[3];
#endif

#endif // MENUDATA_H
