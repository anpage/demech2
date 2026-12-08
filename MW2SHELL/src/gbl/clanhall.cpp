#include "clanhall.h"

#include "audiosample.h"
#include "audiosubsystem.h"
#include "buttonmenu.h"
#include "decomp.h"
#include "font.h"
#include "mainmenubutton.h"
#include "mechvariant.h"
#include "menudata.h"
#include "menuscreen.h"
#include "mousestate.h"
#include "options.h"
#include "pilotrecord.h"
#include "refreshmode.h"
#include "shellglobals.h"
#include "shellmain.h"
#include "shellvideolist.h"
#include "tmpackdatabase.h"
#include "types.h"
#include "video.h"
#include "videodriver.h"

#include <windows.h>

// Ghost Bear's Legacy's hall. ShellWindowProc opens it on c_msgClanHall with the arguments 31st
// Century Combat's clan hall takes (31cc/clanhall.cpp), but the screen is the expansion's own: one
// of three halls, chosen by the pilot record's m_unk0x50, each with its picture, buttons, videos and
// ambience. Its door (the first button) opens on the mission screen.

// GBL's messages that 31st Century Combat doesn't have.
enum {
	c_msgMissionScreen = 0x40b, // GBL's use of 31st Century Combat's c_msgArchive
	c_msgDeveloperRoom = 0x417
};

// GLOBAL: MW2SHELLGBL 0x1007bc58
ButtonMenu* g_clanHallMenu = NULL;

// The hall's ambience, by hall: database item 0x51, 0x7b or 0x7c.
// GLOBAL: MW2SHELLGBL 0x1007bc5c
AudioSample* g_clanHallAmbience = NULL;

// The door's sound, database item 0x79, played as the door opens. Nothing deletes it.
// GLOBAL: MW2SHELLGBL 0x1007bc60
AudioSample* g_doorSound = NULL;

// 31st Century Combat's hall's globals, which nothing uses here.
// GLOBAL: MW2SHELLGBL 0x1007bc64
MechS32 g_welcomePending = 0;

// GLOBAL: MW2SHELLGBL 0x1007bc68
MechS32 g_clanHallExitVideo = -1;

// GLOBAL: MW2SHELLGBL 0x1007bc6c
MechS32 g_clanHallExitMessage = c_msgScreenFrame;

// The door: 0 closed, 1 opening (the pointer is on it), 2 open.
// GLOBAL: MW2SHELLGBL 0x1007bc70
MechS32 g_doorState = 0;

void ClanHallCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32 p_msg);

// Opens the hall, or the pilot roster when no pilot is chosen. Coming back from registering a pilot
// (c_msgPilotRoster) sets up the new pilot's star first.
// FUNCTION: MW2SHELLGBL 0x1004b8f0
void DrawClanHall(TMPackDataBase* p_database, MechS32, MechU8 p_pilotChosen, WPARAM p_wParam)
{
	MechS32 unused = -1;
	void* data = NULL;
	MechS32 hall;
	MechS32 i;
	MechS32 size;

	if (!p_pilotChosen) {
		PostMessage(g_gameWindow, c_msgPilotRoster, c_msgClanHall, 0);
		return;
	}

	hall = g_currentPilot->m_unk0x50;
	g_videoDriver->LoadBackground(p_database, g_clanHallScreens[hall].m_picture);
	CloseAllVideos();
	if (p_wParam == c_msgPilotRoster) {
		SelectStar(0, 0, 3, 1, 100);
		SetStarMech(0, NULL, g_currentPilot->m_callsign);
	}

	g_clanHallMenu = new ButtonMenu(g_videoDriver, g_defaultFont, FALSE, g_clanHallScreens[hall].m_buttons, 5);

	switch (hall) {
	default:
		p_database->GetDBItem(0x51, &data, &size);
		g_clanHallAmbience = new AudioSample(g_audioSubsystem, data, size);
		if (g_clanHallAmbience) {
			g_clanHallAmbience->SetVolume(10);
		}
		break;
	case 1:
		p_database->GetDBItem(0x7b, &data, &size);
		g_clanHallAmbience = new AudioSample(g_audioSubsystem, data, size);
		if (g_clanHallAmbience) {
			g_clanHallAmbience->SetVolume(0x28);
		}
		break;
	case 2:
		p_database->GetDBItem(0x7c, &data, &size);
		g_clanHallAmbience = new AudioSample(g_audioSubsystem, data, size);
		if (g_clanHallAmbience) {
			g_clanHallAmbience->SetVolume(0x28);
		}
		break;
	}

	if (g_clanHallAmbience) {
		g_clanHallAmbience->EnableLoop();
	}
	if (g_clanHallAmbience) {
		g_clanHallAmbience->Start();
	}

	p_database->GetDBItem(0x79, &data, &size);
	g_doorSound = new AudioSample(g_audioSubsystem, data, size);
	if (g_doorSound) {
		g_doorSound->SetVolume(100);
	}

	for (i = 0; i < g_clanHallVideoLists[hall].m_count; i++) {
		PlayVideo(
			i + 1,
			g_clanHallVideoLists[hall].m_videos[i].m_name,
			g_clanHallVideoLists[hall].m_videos[i].m_x,
			g_clanHallVideoLists[hall].m_videos[i].m_y,
			g_clanHallVideoLists[hall].m_videos[i].m_unk0x0c,
			0
		);
	}

	switch (hall) {
	case 0:
		ShowVideo(1);
		SetVideoFlags(1, 1, 0);
		ShowVideo(2);
		SetVideoFlags(2, 1, 0);
		SetVideoFlags(3, 1, 1);
		SetVideoFlags(4, 1, 1);
		SetVideoFlags(5, 1, 1);
		ShowVideo(6);
		SetVideoFlags(6, 1, 0);
		break;
	case 1:
		break;
	case 2:
		ShowVideo(1);
		SetVideoFlags(1, 1, 0);
		SetVideoFlags(2, 1, 1);
		SetVideoFlags(3, 1, 1);
		SetVideoFlags(4, 1, 1);
		break;
	}

	RegisterScreenFunction(ClanHallCallback);
	g_videoDriver->LoadBackground(p_database, g_clanHallScreens[g_currentPilot->m_unk0x50].m_picture);
	UpdateVideos();
	g_videoDriver->DrawShell();
	if (g_clanHallAmbience) {
		g_clanHallAmbience->Start();
	}
}

// The hall's frame: the door (to the mission screen, once its video has played; the finale for a
// pilot who has won), TRIALS, the pilot roster, EXIT and the developers' room. Pointing at the door
// opens it.
// FUNCTION: MW2SHELLGBL 0x1004be9f
void ClanHallCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32 p_msg)
{
	void* data = NULL;
	MechS32 unused = -1;
	MechS32 hall;
	MechS32 button;

	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	hall = g_currentPilot->m_unk0x50;
	button = g_clanHallMenu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
	switch (button) {
	case 0:
		switch (hall) {
		case 0:
			if (!g_doorState) {
				ShowVideo(3);
				SetVideoFlags(3, 1, 0);
				if (g_doorSound) {
					g_doorSound->Start();
				}
				g_doorState = 1;
			}
			break;
		case 1:
			break;
		case 2:
			if (!g_doorState) {
				ShowVideo(2);
				SetVideoFlags(2, 1, 0);
				SetVideoFlags(1, 1, 1);
				SetVideoFlags(1, 0x20, 0x20);
				if (g_doorSound) {
					g_doorSound->Start();
				}
				g_doorState = 1;
			}
			break;
		}

		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}

		switch (hall) {
		case 0:
			SetVideoFlags(1, 1, 1);
			SetVideoFlags(1, 0x20, 0x20);
			SetVideoFlags(2, 1, 1);
			SetVideoFlags(2, 0x20, 0x20);
			SetVideoFlags(3, 1, 1);
			SetVideoFlags(3, 0x20, 0x20);
			SetVideoFlags(4, 1, 1);
			SetVideoFlags(4, 0x20, 0x20);
			SetVideoFlags(6, 1, 1);
			SetVideoFlags(6, 0x20, 0x20);
			ShowVideo(5);
			SetVideoFlags(5, 1, 0);
			WaitForVideo(5);
			break;
		case 1:
			break;
		case 2:
			SetVideoFlags(1, 1, 1);
			SetVideoFlags(1, 0x20, 0x20);
			SetVideoFlags(2, 1, 1);
			SetVideoFlags(2, 0x20, 0x20);
			SetVideoFlags(3, 1, 1);
			SetVideoFlags(3, 0x20, 0x20);
			ShowVideo(4);
			SetVideoFlags(4, 1, 0);
			WaitForVideo(4);
			break;
		}

		if (g_currentPilot->m_mission >= 22 || (g_currentPilot->m_unk0x48 && g_currentPilot->m_mission >= 17)) {
			ShowDialog("This pilot has|already won the game.#Finale", 0);
			p_msg = c_msgEndingVideo;
		}
		else {
			p_msg = c_msgMissionScreen;
		}
		break;
	case 3:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgTrials;
		break;
	case 2:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgPilotRoster;
		break;
	case 1:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgMainMenu;
		break;
	case 4:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgDeveloperRoom;
		break;
	default:
		break;
	}

	switch (hall) {
	case 0:
		if (g_doorState == 1 && !IsVideoPlaying(3)) {
			SetVideoFlags(3, 1, 1);
			SetVideoFlags(3, 0x20, 0x20);
			ShowVideo(4);
			SetVideoFlags(4, 1, 0);
			g_doorState = 2;
		}
		if (!IsVideoPlaying(2)) {
			ShowVideo(2);
			SetVideoFlags(2, 1, 0);
		}
		break;
	case 1:
		break;
	case 2:
		if (g_doorState == 1 && !IsVideoPlaying(2)) {
			SetVideoFlags(2, 1, 1);
			SetVideoFlags(2, 0x20, 0x20);
			ShowVideo(3);
			SetVideoFlags(3, 1, 0);
			g_doorState = 2;
		}
		break;
	}

done:
	if (p_msg != c_msgScreenFrame) {
		CloseAllVideos();
		g_doorState = 0;
		delete g_clanHallMenu;
		g_clanHallMenu = NULL;
		if (g_clanHallAmbience) {
			delete g_clanHallAmbience;
			g_clanHallAmbience = NULL;
		}
		UnregisterScreenFunction(ClanHallCallback);
		PostMessage(g_gameWindow, p_msg, c_msgClanHall, 0);
		g_videoDriver->ClearGlyphs(TRUE);
	}
}
