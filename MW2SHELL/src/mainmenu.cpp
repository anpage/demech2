#include "mainmenu.h"

#include "audiosample.h"
#include "audiosubsystem.h"
#include "buttonmenu.h"
#include "campaignmission.h"
#include "decomp.h"
#include "font.h"
#include "mainmenubutton.h"
#include "mechvariant.h"
#include "menudata.h"
#include "menuscreen.h"
#include "mousestate.h"
#include "mss.h"
#include "options.h"
#include "refreshmode.h"
#include "shellglobals.h"
#include "shellmain.h"
#include "tmpackdatabase.h"
#include "types.h"
#include "video.h"
#include "videodriver.h"

#include <stddef.h>

void* operator new(size_t);

#ifdef MW2SHELL_INTRO_VIDEOS
// GLOBAL: MW2SHELLGBL 0x10067990
ButtonMenu* g_mainMenu = NULL;

// The main menu's music, database item 0x51, fading in while the intro's videos play.
// GLOBAL: MW2SHELLGBL 0x10067994
AudioSample* g_mainMenuMusic = NULL;

// Database item 0x7e, played when the menu opens.
// GLOBAL: MW2SHELLGBL 0x10067998
AudioSample* g_mainMenuIntro = NULL;

// The music again, quieter, once the intro's last video is over.
// GLOBAL: MW2SHELLGBL 0x1006799c
AudioSample* g_mainMenuQuietMusic = NULL;

// Only cleared.
// GLOBAL: MW2SHELLGBL 0x100679a0
MechS32 g_mainMenuMusicStarted = 0;

// Set once the intro's second and last videos (aintro02, aintro04) have started, and once the
// quiet music has.
// GLOBAL: MW2SHELLGBL 0x100679a4
MechU8 g_introSecondVideoStarted = FALSE;

// GLOBAL: MW2SHELLGBL 0x100679a8
MechU8 g_introLastVideoStarted = FALSE;

// GLOBAL: MW2SHELLGBL 0x100679ac
MechU8 g_quietMusicStarted = FALSE;
#else
// GLOBAL: MW2SHELL 0x1006ae74
ButtonMenu* g_mainMenu = NULL;

// The main menu's music, started once the intro sound (g_mainMenuIntro) is over, and fading in.
// GLOBAL: MW2SHELL 0x1006ae78
AudioSample* g_mainMenuMusic = NULL;

// Database item 104, played when the menu opens.
// GLOBAL: MW2SHELL 0x1006ae7c
AudioSample* g_mainMenuIntro = NULL;

// GLOBAL: MW2SHELL 0x1006ae80
MechS32 g_mainMenuMusicStarted = 0;

// GLOBAL: MW2SHELL 0x1006ae84
MechChar g_mainMenuLogoVideo[] = "amwlogo1";
#endif

// The original 0x10049c60 is the CRT operator new, already annotated in library_msvc.h.
void* AllocateAllowNew(MechS32 p_size)
{
	return ::operator new(p_size);
}

void MainMenuCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32);

#ifdef MW2SHELL_INTRO_VIDEOS
// The intro's first and third videos (aintro01, aintro03) play over the menu, which takes its
// music and the intro's sound from the database.
// FUNCTION: MW2SHELLGBL 0x100211c0
void DrawMainMenu(TMPackDataBase* p_database, MechS32*)
{
	void* musicData = NULL;
	void* introData = NULL;
	void* unusedData = NULL;
	MechS32 musicSize;
	MechS32 introSize;
	MechS32 unusedSize;

	SelectStar(1, 0, 0, 0, 100);
	g_videoDriver->LoadBackground(p_database, 1);
	g_mainMenu = new ButtonMenu(g_videoDriver, g_defaultFont, 0, g_mainMenuButtons, 3);
	PlayVideo(1, "aintro01", 0x76, 2, 2, 0);
	PlayVideo(3, "aintro03", 0x63, 0x4e, 6, 0);

	p_database->GetDBItem(0x51, &musicData, &musicSize);
	g_mainMenuMusic = new AudioSample(g_audioSubsystem, musicData, musicSize);
	g_mainMenuMusic->EnableLoop();
	g_mainMenuMusic->Start();

	p_database->GetDBItem(0x7e, &introData, &introSize);
	g_mainMenuIntro = new AudioSample(g_audioSubsystem, introData, introSize);
	g_mainMenuIntro->SetVolume(0x32);
	g_mainMenuIntro->Start();

	p_database->GetDBItem(-1, &unusedData, &unusedSize);
	g_mainMenuMusic->SetFade(500, 1000, 0, 0x1e);
	RegisterScreenFunction(MainMenuCallback);
}

// The main menu's frame: the intro's second and last videos once the first and third are over,
// then the quieter music; the trials of grievance, the two clan halls and EXIT.
// FUNCTION: MW2SHELLGBL 0x10021412
void MainMenuCallback(TMPackDataBase* p_database, MechS32* p_campaign, MechU8*, MechChar**, MechS32 p_msg)
{
	void* data = NULL;
	MechS32 button;
	MechS32 size;

	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	if (g_audioSubsystem->m_digitalDriver && g_mainMenuMusic) {
		g_mainMenuMusic->DoFade();
	}

	if (g_introLastVideoStarted == TRUE && !IsVideoPlaying(4) && !g_quietMusicStarted) {
		CloseVideo(4);
		p_database->GetDBItem(0x51, &data, &size);
		g_mainMenuQuietMusic = new AudioSample(g_audioSubsystem, data, size);
		g_mainMenuQuietMusic->EnableLoop();
		g_mainMenuQuietMusic->SetVolume(10);
		g_mainMenuQuietMusic->Start();
		if (!g_mainMenuQuietMusic->IsPlaying()) {
			delete g_mainMenuQuietMusic;
			g_mainMenuQuietMusic = NULL;
		}
		g_quietMusicStarted = TRUE;
	}

	button = g_mainMenu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
	if (!IsVideoPlaying(1) && !g_introSecondVideoStarted) {
		SetVideoFlags(1, 0x20, 0x20);
		SetVideoFlags(1, 1, 1);
		PlayVideo(2, "aintro02", 0x76, 2, 10, 0);
		g_introSecondVideoStarted = TRUE;
	}

	if (!IsVideoPlaying(3) && !g_introLastVideoStarted) {
		SetVideoFlags(3, 0x20, 0x20);
		SetVideoFlags(3, 1, 1);
		if (g_mainMenuMusic) {
			delete g_mainMenuMusic;
			g_mainMenuMusic = NULL;
		}
		if (g_mainMenuIntro) {
			delete g_mainMenuIntro;
			g_mainMenuIntro = NULL;
		}
		PlayVideo(4, "aintro04", 0x7a, 0x100, 6, 0);
		g_introLastVideoStarted = TRUE;
	}

	switch (button) {
	case 0:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgTrials;
		*p_campaign = 2;
		break;
	case 1:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgLandingVideo;
		*p_campaign = 0;
		break;
	case 2:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgLandingVideo;
		*p_campaign = 1;
		break;
	case 3:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		if (!ShowDialog("Embrace cowardice?#Yes|No", 1)) {
			p_msg = c_msgQuit;
		}
		break;
	default:
		break;
	}

done:
	if (p_msg != c_msgScreenFrame) {
		g_introSecondVideoStarted = FALSE;
		g_introLastVideoStarted = FALSE;
		g_quietMusicStarted = FALSE;
		CloseAllVideos();
		delete g_mainMenu;
		g_mainMenu = NULL;
		if (g_mainMenuMusic) {
			g_mainMenuMusic->~AudioSample();
			g_mainMenuMusic = NULL;
		}
		if (g_mainMenuIntro) {
			delete g_mainMenuIntro;
			g_mainMenuIntro = NULL;
		}
		if (g_mainMenuQuietMusic) {
			delete g_mainMenuQuietMusic;
			g_mainMenuQuietMusic = NULL;
		}
		g_mainMenuMusicStarted = 0;
		PostMessage(g_gameWindow, p_msg, c_msgMainMenu, 0);
		UnregisterScreenFunction(MainMenuCallback);
	}
}
#else
// FUNCTION: MW2SHELL 0x1003dc10
void DrawMainMenu(TMPackDataBase* p_database, MechS32*)
{
	void* audioData = NULL;
	MechS32 audioSize;

	SelectStar(1, 0, 0, 0, 100);
	p_database->GetDBItem(104, &audioData, &audioSize);
	g_mainMenuIntro = new AudioSample(g_audioSubsystem, audioData, audioSize);

	g_videoDriver->LoadBackground(p_database, 1);
	g_mainMenu = new ButtonMenu(g_videoDriver, g_defaultFont, 0, g_mainMenuButtons, 3);

	PlayVideoInFreeSlot(g_mainMenuLogoVideo, 0x6f, 0x21, 10, 0);
	g_mainMenuIntro->SetVolume(0x78);
	g_mainMenuIntro->Start();
	RegisterScreenFunction(MainMenuCallback);
}

// The main menu's frame: the trials of grievance, the two clan halls and EXIT.
// FUNCTION: MW2SHELL 0x1003dd89
void MainMenuCallback(TMPackDataBase* p_database, MechS32* p_campaign, MechU8*, MechChar**, MechS32 p_msg)
{
	void* data = NULL;
	MechS32 button;
	MechS32 size;

	AIL_serve();

	// The original skips the frame's work with a goto, like StarConfigCallback.
	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	if (!g_mainMenuMusicStarted && !g_mainMenuIntro->IsPlaying()) {
		p_database->GetDBItem(0x4a, &data, &size);
		g_mainMenuMusic = new AudioSample(g_audioSubsystem, data, size);
		g_mainMenuMusic->EnableLoop();
		g_mainMenuMusic->Start();
		g_mainMenuMusic->SetFade(500, 1000, 0, 0x1e);
		g_mainMenuMusicStarted = 1;
	}
	else if (g_mainMenuMusicStarted) {
		g_mainMenuMusic->DoFade();
	}

	button = g_mainMenu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
	switch (button) {
	case 0:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgTrials;
		*p_campaign = 2;
		break;
	case 1:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgLandingVideo;
		*p_campaign = 0;
		break;
	case 2:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		p_msg = c_msgLandingVideo;
		*p_campaign = 1;
		break;
	case 3:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		if (!ShowDialog("Embrace cowardice?#Yes|No", 1)) {
			p_msg = c_msgQuit;
		}
		break;
	default:
		break;
	}

done:
	if (p_msg != c_msgScreenFrame) {
		CloseAllVideos();
		delete g_mainMenu;
		g_mainMenu = NULL;
		delete g_mainMenuMusic;
		g_mainMenuMusic = NULL;
		delete g_mainMenuIntro;
		g_mainMenuIntro = NULL;
		g_mainMenuMusicStarted = 0;
		PostMessage(g_gameWindow, p_msg, c_msgMainMenu, 0);
		UnregisterScreenFunction(MainMenuCallback);
	}
}
#endif
