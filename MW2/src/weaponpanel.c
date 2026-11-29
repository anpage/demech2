#include "weaponpanel.h"

#include "clock.h"
#include "cockpitpanel.h"
#include "loadres.h"
#include "mech.h"
#include "menu.h"
#include "mw2prj.h"
#include "players.h"
#include "point.h"
#include "screenscale.h"
#include "setres.h"
#include "simmain.h"
#include "targeting.h"
#include "types.h"

#ifdef MW2_VFX16
#include "accel/vfx16.h"
#include "palette.h"
#endif

#include <stdio.h>

#ifdef MW2_MFD_PANELS
// The early Mercenaries build's: drawn while g_unk0x100b20f8 is set, with five weapon groups.
// FUNCTION: MW2PREMERCS 0x1004b630
void DrawWeaponPanel(CockpitPanel* p_panel)
{
	Mech* mech;
	MechS32 color;
	void* font;
	MechChar text[64];
	WeaponSlot* weapon;

	if (p_panel->m_weapon < 0 || !g_unk0x100b20f8) {
		return;
	}

	mech = g_players[g_localPlayerId]->m_mech;
	weapon = &mech->m_weapons[p_panel->m_weapon];
	if (weapon->m_type < 0) {
		return;
	}

	switch (weapon->m_state) {
	case 1:
		switch (weapon->m_group) {
		case 0:
			color = 0xe;
			break;
		case 1:
			color = 0xfe;
			break;
		case 2:
			color = 3;
			break;
		case 3:
			color = 5;
			break;
		case 4:
			color = 7;
			break;
		}
		break;
	case 0:
		color = 0xb;
		break;
	case -1:
		color = 8;
		break;
	case 2:
		color = 0xe;
		break;
	default:
		color = 0xb;
		break;
	}

	font = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + 1, g_resTagFont, 0);
	if (font) {
		g_textColors[0xe] = color;
		if (weapon->m_ammo < 0) {
			sprintf(text, "%s", p_panel->m_name);
			VFX_string_draw(
				p_panel->m_target,
				p_panel->m_textOrigin->m_x,
				p_panel->m_textOrigin->m_y,
				font,
				text,
				g_textColors
			);
		}
		else {
			sprintf(text, "%s %d", p_panel->m_name, weapon->m_ammo);
			VFX_string_draw(
				p_panel->m_target,
				p_panel->m_textOrigin->m_x,
				p_panel->m_textOrigin->m_y,
				font,
				text,
				g_textColors
			);
		}

		g_textColors[0xe] = 0xe;
		UnlockCachedResource(HUD_ART_RESOLUTION + 1, g_resTagFont);
	}

	if (p_panel->m_weapon == mech->m_selectedWeapon) {
		OutlinePane(p_panel->m_target, color);
	}
}
#else
// Draws a weapon panel: the name of the local mech's weapon p_panel->m_weapon with its ammo,
// in the color of its state (and the weapon group's, while it is ready), and frames the panel
// in that color if the weapon is selected.
// FUNCTION: MW2 0x10033280
// FUNCTION: MW2GBL 0x1004c020
// FUNCTION: MW2MATROX 0x10055510
// FUNCTION: MW23DFX 0x1001e820
// FUNCTION: MW2ATI 0x1001eaf0
// FUNCTION: MW2S3 0x10036390
// FUNCTION: MW2POWERVR 0x1001d940
void DrawWeaponPanel(CockpitPanel* p_panel)
{
	Mech* mech;
	MechS32 color;
	void* font;
	MechChar text[64];
	WeaponSlot* weapon;

	if (!p_panel->m_enabled || p_panel->m_weapon < 0) {
		return;
	}

	mech = g_players[g_localPlayerId]->m_mech;
	weapon = &mech->m_weapons[p_panel->m_weapon];
	if (weapon->m_type < 0) {
		return;
	}

	switch (weapon->m_state) {
	case 1:
		switch (weapon->m_group) {
		case 0:
			color = 0xe;
			break;
		case 1:
			color = 0xfe;
			break;
		case 2:
			color = 3;
			break;
		}
		break;
	case 0:
		color = 0xb;
		break;
	case -1:
		color = 8;
		break;
	case 2:
		color = 0xe;
		break;
#ifdef MW2_WEAPON_FUNCTIONS
	case 4: // the AMS turned off
		color = 0xb;
		break;
#endif
	default:
		color = 0xb;
		break;
	}

	font = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + 1, g_resTagFont, 0);
	if (font) {
#ifdef MW2_VFX16
		g_textColors[0xe] = PIXEL_COLOR(color);
#else
		g_textColors[0xe] = color;
#endif
		if (weapon->m_ammo < 0) {
			sprintf(text, "%s", p_panel->m_name);
			VFX_string_draw(
				p_panel->m_target,
				p_panel->m_textOrigin->m_x,
				p_panel->m_textOrigin->m_y,
				font,
				text,
				g_textColors
			);
		}
		else {
			sprintf(text, "%s %d", p_panel->m_name, weapon->m_ammo);
			VFX_string_draw(
				p_panel->m_target,
				p_panel->m_textOrigin->m_x,
				p_panel->m_textOrigin->m_y,
				font,
				text,
				g_textColors
			);
		}

#ifdef MW2_VFX16
		g_textColors[0xe] = PIXEL_COLOR(0xe);
#else
		g_textColors[0xe] = 0xe;
#endif
		UnlockCachedResource(HUD_ART_RESOLUTION + 1, g_resTagFont);
	}

	if (p_panel->m_weapon == mech->m_selectedWeapon) {
		OutlinePane(p_panel->m_target, color);
	}
#ifdef MW2_KEY_COLOR

	FUN_10088280(p_panel->m_target);
#endif
}
#endif

// Draws a panel's name once the clock passes p_panel->m_lightUpTime, if the local mech has the
// weapon p_panel->m_weapon.
// FUNCTION: MW2 0x100334d3
// FUNCTION: MW2GBL 0x1004c287
// FUNCTION: MW2PREMERCS 0x1004b8b5
// FUNCTION: MW2MATROX 0x10055785
// FUNCTION: MW23DFX 0x1001e9a0
// FUNCTION: MW2ATI 0x1001ec70
// FUNCTION: MW2S3 0x10036510
// FUNCTION: MW2POWERVR 0x1001dac0
void DrawWeaponPanelStartup(CockpitPanel* p_panel)
{
	Mech* mech;
	WeaponSlot* weapon;
	MechS32 clock;
	void* font;

	if (!p_panel->m_enabled || p_panel->m_weapon < 0) {
		return;
	}

	mech = g_players[g_localPlayerId]->m_mech;
	weapon = &mech->m_weapons[p_panel->m_weapon];
	if (weapon->m_type < 0) {
		return;
	}

	clock = g_currentClock;
	font = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + 1, g_resTagFont, 0);
	if (!font) {
		return;
	}

	if (p_panel->m_enabled && p_panel->m_lightUpTime < clock) {
		VFX_string_draw(p_panel->m_target, 0, 0, font, p_panel->m_name, g_textColors);
#ifdef MW2_KEY_COLOR
		FUN_10088280(p_panel->m_target);
#endif
	}

	UnlockCachedResource(HUD_ART_RESOLUTION + 1, g_resTagFont);
}
