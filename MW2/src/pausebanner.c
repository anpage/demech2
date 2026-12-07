/* The "paused" banner and the pause and resume sounds. */
#include "pausebanner.h"

#include "ai.h"
#include "audio.h"
#include "config.h"
#include "debugbreak.h"
#include "decomp.h"
#include "environment.h"
#include "eyepoint.h"
#include "faceshade.h"
#include "loadres.h"
#include "mw2prj.h"
#include "network.h"
#include "objective.h"
#include "overlay.h"
#include "palette.h"
#include "polydraw.h"
#include "render.h"
#include "rendersettings.h"
#include "screenscale.h"
#include "setres.h"
#include "simmain.h"
#include "soundfx.h"
#include "targeting.h"
#include "ticks.h"
#include "timedoverlays.h"
#include "types.h"
#include "view.h"
#ifdef MW2_PAUSE_UNTIL_KEY
#include "inputmap.h"
#include "menu.h"
#include "refreshmode.h"
#endif

#include <stdio.h>

#ifdef MW2_VFX16
#include "accel/vfx16.h"
#endif

// The debug keys' selections (HandleDebugKey): a number, and a mech section.

// GLOBAL: MW2 0x100a15d0
// GLOBAL: MW2GBL 0x1009d970
// GLOBAL: MW2PREMERCS 0x100b5698
// GLOBAL: MW2MATROX 0x100a6228
// GLOBAL: MW23DFX 0x102503a0
// GLOBAL: MW2ATI 0x101846b0
// GLOBAL: MW2S3 0x100624c0
// GLOBAL: MW2POWERVR 0x101af744
MechS32 g_debugSlot = -1;

// GLOBAL: MW2 0x100a15d4
// GLOBAL: MW2GBL 0x1009d974
// GLOBAL: MW2PREMERCS 0x100b569c
// GLOBAL: MW2MATROX 0x100a622c
// GLOBAL: MW23DFX 0x102503a4
// GLOBAL: MW2ATI 0x101846b4
// GLOBAL: MW2S3 0x100624c4
// GLOBAL: MW2POWERVR 0x101af748
MechS32 g_debugSection = -1;

// A word every edition has here, which nothing refers to.
// GLOBAL: MW2 0x100a15d8
// GLOBAL: MW2GBL 0x1009d978
// GLOBAL: MW2PREMERCS 0x100b56a0
// GLOBAL: MW2MATROX 0x100a6230
// GLOBAL: MW23DFX 0x102503a8
// GLOBAL: MW2ATI 0x101846b8
// GLOBAL: MW2S3 0x100624c8
// GLOBAL: MW2POWERVR 0x101af74c
undefined4 g_unk0x100a15d8 = 0;

// GLOBAL: MW2 0x100a15dc
// GLOBAL: MW2GBL 0x1009d97c
// GLOBAL: MW2PREMERCS 0x100b56a4
// GLOBAL: MW2MATROX 0x100a6234
// GLOBAL: MW23DFX 0x102503ac
// GLOBAL: MW2ATI 0x101846bc
// GLOBAL: MW2S3 0x100624cc
// GLOBAL: MW2POWERVR 0x101af750
undefined4 g_unk0x100a15dc = 0;

// The banner's rectangle, in 16.16 fractions of the screen until the first draw scales it.
// GLOBAL: MW2 0x100a15e0
// GLOBAL: MW2GBL 0x1009d980
// GLOBAL: MW2PREMERCS 0x100b56a8
// GLOBAL: MW2MATROX 0x100a6238
// GLOBAL: MW23DFX 0x102503b0
// GLOBAL: MW2ATI 0x101846c0
// GLOBAL: MW2S3 0x100624d0
// GLOBAL: MW2POWERVR 0x101af758
PANE g_pausedBannerRect = {NULL, 0, 0x3333, 0x10000, 0x6666};

// GLOBAL: MW2 0x100a15f4
// GLOBAL: MW2GBL 0x1009d994
// GLOBAL: MW2PREMERCS 0x100b56bc
// GLOBAL: MW2MATROX 0x100a624c
// GLOBAL: MW23DFX 0x102503c4
// GLOBAL: MW2ATI 0x101846d4
// GLOBAL: MW2S3 0x100624e4
// GLOBAL: MW2POWERVR 0x101af76c
MechS32 g_pausedBannerUnscaled = 1;

// FUNCTION: MW2 0x10009e50
// FUNCTION: MW2GBL 0x10012900
// FUNCTION: MW2PREMERCS 0x1006b9a0
// FUNCTION: MW2MATROX 0x1002ecc0
// FUNCTION: MW23DFX 0x10036370
// FUNCTION: MW2ATI 0x10034f70
// FUNCTION: MW2S3 0x100111c0
// FUNCTION: MW2POWERVR 0x1002f9f0
void DrawPausedBanner(void)
{
	void* shape;

#ifdef MW2_HUD_SHAPE_IDS
	shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + 0x61, g_resTagShp, 0);
#else
	shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + 0x5e, g_resTagShp, 0);
#endif
	if (shape) {
		if (g_pausedBannerUnscaled) {
			g_pausedBannerRect.m_window = &g_mainPixelBuffer;
			ScaleRectToScreen(&g_mainPixelBuffer, &g_pausedBannerRect, &g_pausedBannerRect);
			FitRectToShape(&g_pausedBannerRect, &g_pausedBannerRect, shape, 0);
			g_pausedBannerUnscaled = 0;
		}

		VFX_shape_draw(&g_pausedBannerRect, shape, 0, 0, 0);
#ifdef MW2_KEY_COLOR
		FUN_10088280(&g_pausedBannerRect);
#endif
	}
}

// FUNCTION: MW2 0x10009ef1
// FUNCTION: MW2GBL 0x100129a1
// FUNCTION: MW2PREMERCS 0x1006ba41
// FUNCTION: MW2MATROX 0x1002ed6e
// FUNCTION: MW23DFX 0x100363f0
// FUNCTION: MW2ATI 0x10034ff0
// FUNCTION: MW2S3 0x10011240
// FUNCTION: MW2POWERVR 0x1002fa70
void PlayPauseSound(void)
{
#ifdef MW2_PAUSE_SOUND
	PlaySoundOnce(MW2_PAUSE_SOUND, 100, 0x40, RandomSampleRate());
#else
	PlaySoundOnce(0xc6, 100, 0x40, RandomSampleRate());
#endif
}

#ifdef MW2_PAUSE_UNTIL_KEY
// Outside menus and network games, pauses with the pause sound and banner until a key is pressed.
// FUNCTION: MW2PREMERCS 0x1006ba63
void PauseUntilKey(void)
{
	void* shape;

	if (!GetMenuSlotState(4) && !g_netRole) {
		PauseGame();
		PlaySoundOnce(0xc6, 100, 0x40, RandomSampleRate());
		shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + 0x5e, g_resTagShp, 0);
		if (shape) {
			if (g_pausedBannerUnscaled) {
				g_pausedBannerRect.m_window = &g_mainPixelBuffer;
				ScaleRectToScreen(&g_mainPixelBuffer, &g_pausedBannerRect, &g_pausedBannerRect);
				FitRectToShape(&g_pausedBannerRect, &g_pausedBannerRect, shape, 0);
				g_pausedBannerUnscaled = 0;
			}

			VFX_shape_draw(&g_pausedBannerRect, shape, 0, 0, 0);
			if (g_windowActive) {
				g_currentRefreshMode->m_flip();
			}
		}

		g_localSteering.m_keyCode = 0;
		while (!g_localSteering.m_keyCode) {
			UpdateInputs();
			DoAudio();
		}

		g_localSteering.m_keyCode = 0;
		PlaySoundOnce(0xf1, 0x32, 0x40, RandomSampleRate());
		ResumeGame();
	}
}
#endif

// FUNCTION: MW2 0x10009f13
// FUNCTION: MW2GBL 0x100129c3
// FUNCTION: MW2PREMERCS 0x1006bba0
// FUNCTION: MW2MATROX 0x1002ed90
// FUNCTION: MW23DFX 0x10036410
// FUNCTION: MW2ATI 0x10035010
// FUNCTION: MW2S3 0x10011260
// FUNCTION: MW2POWERVR 0x1002fa90
void PlayResumeSound(void)
{
	PlaySoundOnce(0xf1, 0x32, 0x40, RandomSampleRate());
}

// Pauses the clock and the audio, outside a network game.
// FUNCTION: MW2 0x10009f35
// FUNCTION: MW2GBL 0x100129e5
// FUNCTION: MW2PREMERCS 0x1006bbc2
// FUNCTION: MW2MATROX 0x1002edb2
// FUNCTION: MW23DFX 0x10036430
void PauseGame(void)
{
	if (!g_netRole) {
		PauseTimer(0x80, 1);
		PauseAudio();
	}
}

// Resumes the clock and the audio, outside a network game.
// FUNCTION: MW2 0x10009f61
// FUNCTION: MW2GBL 0x10012a11
// FUNCTION: MW2PREMERCS 0x1006bbee
// FUNCTION: MW2MATROX 0x1002edde
// FUNCTION: MW23DFX 0x10036450
void ResumeGame(void)
{
	if (!g_netRole) {
		PauseTimer(0x80, 0);
		ResumeAudio();
	}
}

// The debug keys, which RunGameKey passes on while the mission timer is stopped: views, the
// debug render flags and overlays, the difficulty switches, the objective state of the selected
// star (g_debugStar) and objective (g_debugObjective), and a number and mech section selection.
// FUNCTION: MW2 0x10009f8d
// FUNCTION: MW2GBL 0x10012a3d
// FUNCTION: MW2PREMERCS 0x1006bc1a
// FUNCTION: MW2MATROX 0x1002ee0a
// FUNCTION: MW23DFX 0x10036470
// FUNCTION: MW2ATI 0x10035030
// FUNCTION: MW2S3 0x10011280
// FUNCTION: MW2POWERVR 0x1002fab0
void HandleDebugKey(MechU16 p_key)
{
	MechChar text[40];

	switch (p_key) {
	case GAME_KEY_ACTION(0xa):
		SetViewMode(c_viewFreeEye);
		break;
	case GAME_KEY_ACTION(0xc):
		CycleTrackedPlayer(1, 0);
		break;
	case GAME_KEY_ACTION(0xd):
		CycleTrackedPlayer(0, 0);
		break;
	case GAME_KEY_ACTION(0xf):
		DebugBreakpoint();
		break;
	case GAME_KEY_ACTION(0x5c):
		g_debugSlot = 1;
		break;
	case GAME_KEY_ACTION(0x5d):
		g_debugSlot = 2;
		break;
	case GAME_KEY_ACTION(0x5e):
		g_debugSlot = 3;
		break;
	case GAME_KEY_ACTION(0x5f):
		g_debugSlot = 4;
		break;
	case GAME_KEY_ACTION(0x60):
		g_debugSlot = 5;
		break;
	case GAME_KEY_ACTION(0x61):
		g_debugSlot = 6;
		break;
	case GAME_KEY_ACTION(0x62):
		g_debugSlot = 7;
		break;
	case GAME_KEY_ACTION(0x63):
		g_debugSlot = 8;
		break;
	case GAME_KEY_ACTION(0x64):
		g_debugSlot = 9;
		break;
	case GAME_KEY_ACTION(0x65):
		g_debugSlot = 0;
		break;
	case GAME_KEY_ACTION(0x66):
		sprintf(text, "Head Selected");
		ShowInGameMessage(text, 1, 0x16a, 0x32);
		g_debugSection = 1;
		break;
	case GAME_KEY_ACTION(0x67):
		sprintf(text, "Right Torso Selected");
		ShowInGameMessage(text, 1, 0x16a, 0x32);
		g_debugSection = 2;
		break;
	case GAME_KEY_ACTION(0x68):
		sprintf(text, "Center Torso Selected");
		ShowInGameMessage(text, 1, 0x16a, 0x32);
		g_debugSection = 3;
		break;
	case GAME_KEY_ACTION(0x69):
		sprintf(text, "Left Torso Selected");
		ShowInGameMessage(text, 1, 0x16a, 0x32);
		g_debugSection = 4;
		break;
	case GAME_KEY_ACTION(0x6a):
		sprintf(text, "Right Arm Selected");
		ShowInGameMessage(text, 1, 0x16a, 0x32);
		g_debugSection = 5;
		break;
	case GAME_KEY_ACTION(0x6b):
		sprintf(text, "Left Arm Selected");
		ShowInGameMessage(text, 1, 0x16a, 0x32);
		g_debugSection = 6;
		break;
	case GAME_KEY_ACTION(0x6c):
		sprintf(text, "Right Leg Selected");
		ShowInGameMessage(text, 1, 0x16a, 0x32);
		g_debugSection = 7;
		break;
	case GAME_KEY_ACTION(0x6d):
		sprintf(text, "Left Leg Selected");
		ShowInGameMessage(text, 1, 0x16a, 0x32);
		g_debugSection = 8;
		break;
	case GAME_KEY_ACTION(0x6e):
	case GAME_KEY_ACTION(0x6f):
	case GAME_KEY_ACTION(0x70):
	case GAME_KEY_ACTION(0x71):
	case GAME_KEY_ACTION(0x72):
	case GAME_KEY_ACTION(0x73):
	case GAME_KEY_ACTION(0x74):
	case GAME_KEY_ACTION(0x75):
	case GAME_KEY_ACTION(0x76):
	case GAME_KEY_ACTION(0x77):
		g_debugStar = (p_key & 0xff) - GAME_KEY_ACTION(0x6e);
		if (g_debugStar >= g_objectiveCount) {
			g_debugStar = -1;
		}
		break;
	case GAME_KEY_ACTION(0x78):
#ifdef MW2_CONDITIONAL_EXPRESSIONS
		g_debugStar = g_debugStar == -1 ? -2 : -1;
#else
		if (g_debugStar == -1) {
			g_debugStar = -2;
		}
		else {
			g_debugStar = -1;
		}
#endif
		break;
	case GAME_KEY_ACTION(0x79):
		g_debugObjective--;
		break;
	case GAME_KEY_ACTION(0x7a):
		g_debugObjective++;
		break;
	case GAME_KEY_ACTION(0x7b):
		if (g_debugStar != -1 && g_objectiveTable[g_debugStar].m_objectives[g_debugObjective].m_state == 3) {
			g_objectiveTable[g_debugStar].m_objectives[g_debugObjective].m_state = 6;
		}
		break;
	case GAME_KEY_ACTION(0x7c):
		if (g_debugStar != -1 && g_objectiveTable[g_debugStar].m_objectives[g_debugObjective].m_state == 3) {
			g_objectiveTable[g_debugStar].m_objectives[g_debugObjective].m_state = 5;
		}
		break;
	case GAME_KEY_ACTION(0x7d):
		ToggleTextureMaps(0x100);
		break;
	case GAME_KEY_ACTION(0x7e):
		ToggleTextureMaps(0x200);
		break;
	case GAME_KEY_ACTION(0x7f):
		ToggleTextureMaps(0x400);
		break;
	case GAME_KEY_ACTION(0x80):
		ToggleTextureMaps(0x800);
		break;
	case GAME_KEY_ACTION(0x82):
		g_showMemInfo = !g_showMemInfo;

		g_showMemInfoMain = g_showMemInfo;
		break;
	case GAME_KEY_ACTION(0x84):
		switch (g_renderSettings.m_wireframeColors) {
		case 1:
			g_renderSettings.m_wireframeColors = 2;
			break;
		case 0:
			g_renderSettings.m_wireframeColors = 1;
			break;
		default:
			g_renderSettings.m_wireframeColors = 0;
			break;
		}
		break;
	case GAME_KEY_ACTION(0x85):
		g_showFrameRate = !g_showFrameRate;

		g_showFrameRateMain = g_showFrameRate;
		break;
	case GAME_KEY_ACTION(0x87):
		g_showSceneInfo = !g_showSceneInfo;

		g_showSceneInfoMain = g_showSceneInfo;
		break;
	case GAME_KEY_ACTION(0x88):
		g_showEyePosition = !g_showEyePosition;

		g_showEyePositionMain = g_showEyePosition;
		break;
	case GAME_KEY_ACTION(0x8b):
		if (!g_difficulty->m_splashDamage) {
			g_difficulty->m_splashDamage = 1;
			sprintf(text, "Splash Damage ON");
			ShowInGameMessage(text, 1, 0x16a, 0x32);
		}
		else {
			g_difficulty->m_splashDamage = 0;
			sprintf(text, "Splash Damage OFF");
			ShowInGameMessage(text, 1, 0x16a, 0x32);
		}
		break;
	case GAME_KEY_ACTION(0x8c):
		if (!g_difficulty->m_collisionDamage) {
			g_difficulty->m_collisionDamage = 1;
			sprintf(text, "Collision Damage ON");
			ShowInGameMessage(text, 1, 0x16a, 0x32);
		}
		else {
			g_difficulty->m_collisionDamage = 0;
			sprintf(text, "Collision Damage OFF");
			ShowInGameMessage(text, 1, 0x16a, 0x32);
		}
		break;
	case GAME_KEY_ACTION(0x8d):
		if (!g_difficulty->m_heatTracking) {
			g_difficulty->m_heatTracking = 1;
			sprintf(text, "Heat Tracking ON");
			ShowInGameMessage(text, 1, 0x16a, 0x32);
		}
		else {
			g_difficulty->m_heatTracking = 0;
			sprintf(text, "Heat Tracking OFF");
			ShowInGameMessage(text, 1, 0x16a, 0x32);
		}
		break;
	case GAME_KEY_ACTION(0x8e):
		if (g_lodQuality == 2) {
			g_lodQuality = 1;
			sprintf(text, "LOD Quality HIGH");
			ShowInGameMessage(text, 1, 0x16a, 0x32);
		}
		else {
			g_lodQuality = 2;
			sprintf(text, "LOD Quality LOW");
			ShowInGameMessage(text, 1, 0x16a, 0x32);
		}
		break;
	case GAME_KEY_ACTION(0x8f):
		DumpResourceCache();
		break;
	case GAME_KEY_ACTION(0x90):
		break;
	case GAME_KEY_ACTION(0x91):
		g_showFrameRate = !g_showFrameRate;
		break;
	case GAME_KEY_ACTION(0x86):
		g_cockpitPanels[c_panelRadar]->m_damage = !g_cockpitPanels[c_panelRadar]->m_damage;
		break;
	case GAME_KEY_ACTION(0x93):
		g_showEyePosition = !g_showEyePosition;
		break;
	case GAME_KEY_ACTION(0x94):
		g_showSceneInfo = !g_showSceneInfo;
		break;
	case GAME_KEY_ACTION(0x95):
		switch (g_renderSettings.m_wireframe) {
		case 0:
			g_renderSettings.m_wireframe = 2;
			break;
		case 1:
			g_renderSettings.m_wireframe = 0;
			break;
		default:
			g_renderSettings.m_wireframe = 1;
			break;
		}
		break;
	case GAME_KEY_ACTION(0x96):
		g_showPalette = !g_showPalette;
		break;
	default:
		break;
	}
}
