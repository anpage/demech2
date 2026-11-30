#define FIXEDTRIG_FLOAT_SINE /* the accelerated editions' float sine, where they have it (fixedtrig.h) */
#include "targeting.h"

#include "cockpit.h"
#include "cockpitreadout.h"
#include "compat.h"
#include "decomp.h"
#include "fixeddiv29.h"
#include "fixedfloat.h"
#include "fixedtrig.h"
#include "gamething.h"
#include "geocache.h"
#include "mech.h"
#include "object.h"
#include "players.h"
#include "playersteering.h"
#include "recttransition.h"
#ifdef MW2_LAYOUT_GAUGE_FUNCTIONS
#include "screenscale.h"
#endif
#include "shape.h"
#include "simmain.h"
#include "soundfx.h"
#include "team.h"
#include "types.h"
#include "weapons.h"

#include <stdlib.h>
#ifdef MW2_STRUCT_COPY_MEMCPY
#include <string.h>
#endif

// Targeting: the nav points and the AI target ids (0x100 | nav, 0x200 | game piece, 0x400 |
// game thing; 0x1000 marks the target lost), cycling the target through them, and the cockpit's
// map and satellite views. The flags of CycleTarget pick what it may select: 1 nav points only
// (0x100 too: only the player's own), 2 game pieces only, 4 game things only, 8 game pieces and
// things, with 0x10000 those flagged 0x40, 0x20000 friends and 0x40000 enemies (GetPlayerSide).

DECOMP_SIZE_ASSERT(WINDOW, 0x14)
DECOMP_SIZE_ASSERT(PANE, 0x14)
DECOMP_SIZE_ASSERT(NavPoint, 0x54)

// GLOBAL: MW2 0x100aaba4
// GLOBAL: MW2GBL 0x100b5a50
// GLOBAL: MW2PREMERCS 0x100b20ec
// GLOBAL: MW2MATROX 0x100a243c
// GLOBAL: MW23DFX 0x1024c8a8
// GLOBAL: MW2ATI 0x10180c28
// GLOBAL: MW2S3 0x10073ea0
// GLOBAL: MW2POWERVR 0x101abb2c
MechS32 g_navCount = 0;

// What inspecting the local player's target did (UpdateTarget): 1 inspected it, 2 too far, 3
// already inspected by the team, 0 nothing. The target panel reports it.
// GLOBAL: MW2 0x100aaba8
// GLOBAL: MW2GBL 0x100b5a54
// GLOBAL: MW2PREMERCS 0x100b20f0
// GLOBAL: MW2MATROX 0x100a2440
// GLOBAL: MW23DFX 0x1024c8ac
// GLOBAL: MW2ATI 0x10180c2c
// GLOBAL: MW2S3 0x10073ea4
// GLOBAL: MW2POWERVR 0x101abb30
MechS32 g_inspectResult = 0;

// Set once the local player has targeted at the reticle (TargetAtReticle), cleared when they
// cycle targets: while it is clear, the local player's cycling skips game pieces flagged 0x10
// and anything without flag 0x400 or 0x1000.
// GLOBAL: MW2 0x100aabac
// GLOBAL: MW2GBL 0x100b5a58
// GLOBAL: MW2PREMERCS 0x100b20f4
// GLOBAL: MW2MATROX 0x100a2444
// GLOBAL: MW23DFX 0x1024c8b0
// GLOBAL: MW2ATI 0x10180c30
// GLOBAL: MW2S3 0x10073ea8
// GLOBAL: MW2POWERVR 0x101abb34
MechS32 g_reticleTargeting = 0;

#ifdef MW2_MFD_PANELS
// Whether the weapon panels are drawn (ToggleWeaponPanels); saved with the MFDs' modes (SaveMfdModes).
// GLOBAL: MW2PREMERCS 0x100b20f8
undefined4 g_showWeapons = 1;
#endif

// GLOBAL: MW2 0x10177160
// GLOBAL: MW2GBL 0x101350f0
// GLOBAL: MW2PREMERCS 0x101b2a80
// GLOBAL: MW2MATROX 0x10212dd0
// GLOBAL: MW23DFX 0x101e4230
// GLOBAL: MW2ATI 0x10117ef0
// GLOBAL: MW2S3 0x1015e7e0
// GLOBAL: MW2POWERVR 0x10142bb0
NavPoint g_navTable[128];

// Places a nav point for player p_owner at (p_x, p_y, p_z), named "!". Returns its index, or
// -1 if the table is full.
// FUNCTION: MW2 0x1005ec80
// FUNCTION: MW2GBL 0x10070550
// FUNCTION: MW2PREMERCS 0x100485f0
// FUNCTION: MW2MATROX 0x100064f0
// FUNCTION: MW23DFX 0x1001cab0
// FUNCTION: MW2ATI 0x1001cde0
// FUNCTION: MW2S3 0x10037a10
// FUNCTION: MW2POWERVR 0x1001bbd0
MechS32 AddNavPoint(MechU32 p_owner, MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
	MechS32 index;
	NavPoint* nav;

	index = -1;
	if (g_navCount < 0x80 && g_navCount != -1) {
		nav = &g_navTable[g_navCount];
		nav->m_position[0] = p_x;
		nav->m_position[1] = p_y;
		nav->m_position[2] = p_z;
		nav->m_used = 1;
		nav->m_flags = 0x401;
		nav->m_owner = p_owner | 0x200;
		nav->m_team = g_players[p_owner]->m_team;
		nav->m_radius = 3000;
		nav->m_obj = NULL;
		nav->m_name[0] = '!';
		nav->m_name[1] = '\0';
		index = g_navCount;
		g_navCount++;
	}

	return index;
}

// Removes nav p_nav (an AI target id, 0x100 | index) if player p_owner placed it: the later navs
// move down, and so do the players' targets, goals and navs pointing past it (not the local
// player's own target). Returns the new nav count, or -1.
// FUNCTION: MW2 0x1005ed4f
// FUNCTION: MW2GBL 0x1007061f
// FUNCTION: MW2PREMERCS 0x100486bf
// FUNCTION: MW2MATROX 0x100065bf
// FUNCTION: MW23DFX 0x1001cb40
// FUNCTION: MW2ATI 0x1001ce70
// FUNCTION: MW2S3 0x10037aa0
// FUNCTION: MW2POWERVR 0x1001bc60
MechS32 RemoveNavPoint(MechU32 p_owner, MechU32 p_nav)
{
	MechS32 index;
	MechS32 i;
	Player* player;

	if (!(p_nav & 0x100)) {
		return -1;
	}

	index = p_nav & 0xff;
	if (index >= g_navCount) {
		return -1;
	}

	if (!(g_navTable[index].m_flags & 1) || g_navTable[index].m_owner != (p_owner | 0x200)) {
		return -1;
	}

	for (i = index; i < g_navCount - 1; i++) {
#ifdef MW2_STRUCT_COPY_MEMCPY
		memcpy(&g_navTable[i], &g_navTable[i + 1], sizeof(NavPoint));
#else
		g_navTable[i] = g_navTable[i + 1];
#endif
	}

	for (i = 0; i < g_playerCount; i++) {
		player = g_players[i];
		if (!player) {
			continue;
		}

		if (player->m_ai.m_target & 0x100 && (player->m_ai.m_target & 0xff) > index) {
			player->m_ai.m_target--;
		}

		if (player->m_ai.m_goal & 0x100 && (player->m_ai.m_goal & 0xff) > index) {
			player->m_ai.m_goal--;
		}

		if (player->m_targetInfo.m_target & 0x100 && (player->m_targetInfo.m_target & 0xff) > index &&
			player->m_index != g_localPlayerId) {
			player->m_targetInfo.m_target--;
		}

		if (player->m_nav & 0x100 && (player->m_nav & 0xff) > index) {
			player->m_nav--;
		}
	}

	g_navCount--;
	return g_navCount;
}

// Steps p_player's target p_step places through the nav points, the players and the game
// things, in that cycle; with p_step 0, or no target, it starts over from the first player. Marks
// the target missing (0x1000) when none qualifies, and a change of target outside the nav points
// turns the autopilot's steering over.
// FUNCTION: MW2 0x1005ef5e
// FUNCTION: MW2GBL 0x10070832
// FUNCTION: MW2PREMERCS 0x100488d2
// FUNCTION: MW2MATROX 0x100067cc
// FUNCTION: MW23DFX 0x1001cca0
// FUNCTION: MW2ATI 0x1001cfd0
// FUNCTION: MW2S3 0x10037c00
// FUNCTION: MW2POWERVR 0x1001bdc0
void CycleTarget(Player* p_player, MechS32 p_step, MechU32 p_flags)
{
	MechS32 target;
	MechS32 result;
	MechS32 found;
	MechS32 index;
	MechS32 limit;
	MechS32 tries;
	MechS32 kind;

	found = FALSE;
	if (p_player->m_index == g_localPlayerId) {
		g_reticleTargeting = 0;
	}

	target = p_player->m_targetInfo.m_target;
	kind = target & 0xf00;
	index = target & 0xff;
	if (p_step == 0 || (target & 0x1000)) {
		target = kind = 0x200;
		index = 0;
		p_step = 1;
	}
	else {
		index += p_step;
	}

	limit = g_playerCount + g_navCount + g_gameThingCount + 3;
	tries = 0;
	while (tries++ < limit && !found) {
		switch (kind) {
		case 0x100:
			result = TargetNavPoint(p_player->m_index, index, p_flags);
			switch (result) {
			case -1:
				index = g_gameThingCount - 1;
				kind = 0x400;
				break;
			case -2:
				index = 0;
				kind = 0x200;
				break;
			case 1:
				found = TRUE;
				break;
			default:
				index += p_step;
				break;
			}
			break;
		case 0x200:
			result = TargetGamePiece(p_player->m_index, index, p_flags);
			switch (result) {
			case -1:
				index = g_navCount - 1;
				kind = 0x100;
				break;
			case -2:
				index = 0;
				kind = 0x400;
				break;
			case 1:
				found = TRUE;
				break;
			default:
				index += p_step;
				break;
			}
			break;
		case 0x400:
			result = TargetGameThing(p_player->m_index, index, p_flags);
			switch (result) {
			case -1:
				index = g_playerCount - 1;
				kind = 0x200;
				break;
			case -2:
				index = 0;
				kind = 0x100;
				break;
			case 1:
				found = TRUE;
				break;
			default:
				index += p_step;
				break;
			}
			break;
		default:
			index = 0;
			kind = 0x200;
			break;
		}
	}

	if (found) {
		p_player->m_targetInfo.m_target = kind | index;
#ifdef MW2_NAV_TARGET_KEPT
		if (kind == 0x100) {
			p_player->m_navTargetInfo.m_target = kind | index;
		}
#endif
	}
	else {
		p_player->m_targetInfo.m_target |= 0x1000;
	}

#ifdef MW2_NAV_TARGET_KEPT
	if (!(p_player->m_navTargetInfo.m_target & 0x100) && p_player->m_mech->m_autopilot) {
#else
	if (kind != 0x100 && p_player->m_mech->m_autopilot) {
#endif
		p_player->m_steering->m_autopilot = 1;
	}
}

// Marks the local player's target (bit 0x1000).
// FUNCTION: MW2 0x1005f284
// FUNCTION: MW2GBL 0x10070b58
// FUNCTION: MW2PREMERCS 0x10048c17
// FUNCTION: MW2MATROX 0x10006af2
// FUNCTION: MW23DFX 0x1001ce80
// FUNCTION: MW2ATI 0x1001d1b0
// FUNCTION: MW2S3 0x10037de0
// FUNCTION: MW2POWERVR 0x1001bfa0
void ResetTargeting(void)
{
	Player* player;

	player = g_players[g_localPlayerId];
	player->m_targetInfo.m_target |= 0x1000;
}

// Makes nav point p_nav player p_player's target: its position, heading and distance. Returns 1,
// or a negative code: -1 and -2 for an index out of range, -9 for flags 0xe, -3 for a free nav,
// -4 when flag 0x10000 asks for a nav with flag 0x40, and -6 for a nav of another owner or team
// (flag 0x100 accepts only a nav its owner placed).
// FUNCTION: MW2 0x1005f2ae
// FUNCTION: MW2GBL 0x10070b82
// FUNCTION: MW2PREMERCS 0x10048c41
// FUNCTION: MW2MATROX 0x10006b1c
// FUNCTION: MW23DFX 0x1001cea0
// FUNCTION: MW2ATI 0x1001d1d0
// FUNCTION: MW2S3 0x10037e00
// FUNCTION: MW2POWERVR 0x1001bfc0
MechS32 TargetNavPoint(MechU32 p_player, MechS32 p_nav, MechU32 p_flags)
{
	Player* player;
	NavPoint* nav;
	MechScalar x;
	MechScalar y;
	MechScalar z;
	MechScalar dx;
	MechScalar dy;
	MechScalar dz;
	MechScalar heading;
	MechScalar range;
	BearingDistance distance;
	MechScalar pitch;

	if (p_nav < 0) {
		return -1;
	}

	if (p_nav >= g_navCount) {
		return -2;
	}

	if (p_flags & 0xe) {
		return -9;
	}

	player = g_players[p_player];
	nav = &g_navTable[p_nav];
	if (!nav->m_used) {
		return -3;
	}

	if ((p_flags & 0x10000) && !(nav->m_flags & 0x40)) {
		return -4;
	}

	if (nav->m_flags & 1) {
		if (nav->m_owner != (p_player | 0x200)) {
			return -6;
		}
	}
	else if (p_flags & 0x100) {
		return -6;
	}

	if (player->m_team != nav->m_team) {
		return -6;
	}

	if (nav->m_obj) {
		GetObjPosition(nav->m_obj, &nav->m_position[0], &nav->m_position[1], &nav->m_position[2]);
	}

	x = nav->m_position[0];
	y = nav->m_position[1];
	z = nav->m_position[2];
	dx = x - player->m_position.m_x;
	dy = y - player->m_position.m_y;
	dz = z - player->m_position.m_z;
	GetBearingAndRange(dx, dy, dz, &heading, &range, &distance, &pitch);
	player->m_targetInfo.m_position.m_x = x;
	player->m_targetInfo.m_position.m_y = y;
	player->m_targetInfo.m_position.m_z = z;
	player->m_targetInfo.m_heading = heading;
	player->m_targetInfo.m_range = range;
	player->m_targetInfo.m_distance = distance;
	player->m_targetInfo.m_pitch = pitch;
#ifdef MW2_NAV_TARGET_KEPT
	player->m_navTargetInfo.m_position.m_x = x;
	player->m_navTargetInfo.m_position.m_y = y;
	player->m_navTargetInfo.m_position.m_z = z;
	player->m_navTargetInfo.m_heading = heading;
	player->m_navTargetInfo.m_range = range;
	player->m_navTargetInfo.m_distance = distance;
	player->m_navTargetInfo.m_pitch = pitch;
#endif
	return 1;
}

// Makes player p_index player p_player's target, like TargetNavPoint for a nav point. Returns 1, or
// a negative code: -1 and -2 for an index out of range, -9 for flags 0x15 or the wrong side
// (flags 0x20000 and 0x40000), -3 for a player that can't be targeted or is p_player, -4 when
// flag 0x10000 asks for a player with flag 0x40, -5 and -7 for targets the local player may not
// pick, and -8 for a player without a shape.
// FUNCTION: MW2 0x1005f4ac
// FUNCTION: MW2GBL 0x10070d81
// FUNCTION: MW2PREMERCS 0x10048e93
// FUNCTION: MW2MATROX 0x10006d1a
// FUNCTION: MW23DFX 0x1001d050
// FUNCTION: MW2ATI 0x1001d380
// FUNCTION: MW2S3 0x10037fb0
// FUNCTION: MW2POWERVR 0x1001c170
MechS32 TargetGamePiece(MechS32 p_player, MechS32 p_index, MechU32 p_flags)
{
	MechS32 breakpoint;
	Player* player;
	Player* target;
	MechScalar x;
	MechScalar y;
	MechScalar z;
	MechScalar dx;
	MechScalar dy;
	MechScalar dz;
	MechScalar heading;
	MechScalar range;
	BearingDistance distance;
	MechScalar pitch;

	if (p_index == 1 && p_player == g_localPlayerId) {
		breakpoint = 0;
	}

	if (p_index < 0) {
		return -1;
	}

	if (p_index >= g_playerCount) {
		return -2;
	}

	if (p_flags & 0x15) {
		return -9;
	}

	player = g_players[p_player];
	target = g_players[p_index];
	if (!g_reticleTargeting && (target->m_flags & 0x10) && p_player == g_localPlayerId) {
		return -3;
	}

	if (target->m_flags & 6) {
		return -3;
	}

	if (target->m_index == p_player) {
		return -3;
	}

	if ((p_flags & 0x10000) && !(target->m_flags & 0x40)) {
		return -4;
	}

	if ((p_flags & 0x20000) && GetPlayerSide(p_index)) {
		return -9;
	}

	if ((p_flags & 0x40000) && GetPlayerSide(p_index) != 1) {
		return -9;
	}

	if (!g_reticleTargeting && !(target->m_flags & 0x1400) && p_player == g_localPlayerId) {
		return -5;
	}

	if ((target->m_flags & 0x800) && p_player == g_localPlayerId) {
		return -5;
	}

	if (!target->m_obj) {
		return -8;
	}

	if (!GetObjShape(target->m_obj)) {
		return -8;
	}

	x = target->m_position.m_x;
	y = target->m_position.m_y;
	z = target->m_position.m_z;
#ifdef MW2_AIM_AT_FEET
	if (player->m_aimAtFeet == 1 && target->m_type == c_playerTypeMech) {
		y = y - target->m_mech->m_height;
	}
#endif
	dx = x - player->m_position.m_x;
	dy = y - player->m_position.m_y;
	dz = z - player->m_position.m_z;
	GetBearingAndRange(dx, dy, dz, &heading, &range, &distance, &pitch);
	if (!(target->m_flags & 0x1000) && range > 0x2ab98 && p_player == g_localPlayerId) {
		return -7;
	}

	player->m_targetInfo.m_position.m_x = x;
	player->m_targetInfo.m_position.m_y = y;
	player->m_targetInfo.m_position.m_z = z;
	player->m_targetInfo.m_heading = heading;
	player->m_targetInfo.m_range = range;
	player->m_targetInfo.m_distance = distance;
	player->m_targetInfo.m_pitch = pitch;
	return 1;
}

// Makes game thing p_index player p_player's target, like TargetGamePiece for a player. Returns 1,
// or the same negative codes; its test of flag 0x10000 can never succeed.
// FUNCTION: MW2 0x1005f798
// FUNCTION: MW2GBL 0x10071072
// FUNCTION: MW2PREMERCS 0x100491b3
// FUNCTION: MW2MATROX 0x10007012
// FUNCTION: MW23DFX 0x1001d2d0
// FUNCTION: MW2ATI 0x1001d600
// FUNCTION: MW2S3 0x10038230
// FUNCTION: MW2POWERVR 0x1001c3f0
MechS32 TargetGameThing(MechS32 p_player, MechS32 p_index, MechU32 p_flags)
{
	Player* player;
	GameThing* thing;
	MechScalar x;
	MechScalar y;
	MechScalar z;
	MechScalar dx;
	MechScalar dy;
	MechScalar dz;
	MechScalar heading;
	MechScalar range;
	BearingDistance distance;
	MechScalar pitch;

	if (p_index < 0) {
		return -1;
	}

	if (p_index >= g_gameThingCount) {
		return -2;
	}

	if (p_flags & 0x23) {
		return -9;
	}

	player = g_players[p_player];
	thing = &g_gameThings[p_index];
	if (thing->m_flags & 4) {
		return -3;
	}

	if (p_flags & 0x10000 & !(thing->m_flags & 0x40)) {
		return -4;
	}

	if ((p_flags & 0x20000) && GetThingSide(p_index)) {
		return -9;
	}

	if ((p_flags & 0x40000) && GetThingSide(p_index) != 1) {
		return -9;
	}

	if (!g_reticleTargeting && !(thing->m_flags & 0x1400) && p_player == g_localPlayerId) {
		return -5;
	}

	if ((thing->m_flags & 0x800) && p_player == g_localPlayerId) {
		return -5;
	}

	if (!GetStaticSceneObject(thing->m_staticObject)) {
		return -8;
	}

	if (!GetStaticObjectShape(thing->m_staticObject)) {
		return -8;
	}

	GetStaticObjectPosition(thing->m_staticObject, &x, &y, &z);
	dx = x - player->m_position.m_x;
	dy = y - player->m_position.m_y;
	dz = z - player->m_position.m_z;
	GetBearingAndRange(dx, dy, dz, &heading, &range, &distance, &pitch);
	if (!(thing->m_flags & 0x1000) && range > 0x2ab98 && p_player == g_localPlayerId) {
		return -7;
	}

	player->m_targetInfo.m_position.m_x = x;
	player->m_targetInfo.m_position.m_y = y;
	player->m_targetInfo.m_position.m_z = z;
	player->m_targetInfo.m_heading = heading;
	player->m_targetInfo.m_range = range;
	player->m_targetInfo.m_distance = distance;
	player->m_targetInfo.m_pitch = pitch;
	return 1;
}

#ifdef MW2_LOCAL_INSPECTION
// GBL's: only the local player inspects its target, which counts as inspected once anyone has, and
// the request stays set.
// FUNCTION: MW2GBL 0x100712ff
MechS32 UpdateTarget(Player* p_player)
{
	MechS32 isLocal;
	MechS32 claim;
	MechS32 lost;
	MechS32 kind;
	MechS32 index;
	MechScalar radius;
	MechS32 inspect;

	lost = TRUE;
	claim = 0;
	isLocal = FALSE;
	if (p_player->m_index == g_localPlayerId) {
		isLocal = TRUE;
	}

	index = p_player->m_targetInfo.m_target & 0xff;
	kind = p_player->m_targetInfo.m_target & 0xf00;
	switch (kind) {
	case 0x200:
		if (TargetGamePiece(p_player->m_index, index, 0) >= 0) {
			lost = FALSE;
		}
		break;
	case 0x400:
		if (TargetGameThing(p_player->m_index, index, 0) >= 0) {
			lost = FALSE;
		}
		break;
	case 0x100:
		if (TargetNavPoint(p_player->m_index, index, 0) >= 0) {
			lost = FALSE;
			if (g_navTable[index].m_radius > p_player->m_targetInfo.m_distance && p_player->m_mech->m_autopilot != 1 &&
				p_player->m_index == g_localPlayerId) {
				if (!(g_navTable[index].m_flags & 0x20)) {
					g_navTable[index].m_flags |= 0x20;
					g_navTable[index].m_teamsReached |= 1 << p_player->m_team;
					PlaySoundEffect(0xe7, 100, 0x40, 5, 0x50);
				}

				CycleNavTarget(p_player, 1, 0);
			}
		}
		break;
	default:
		break;
	}

	if (lost) {
		p_player->m_targetInfo.m_target |= 0x1000;
		return 0;
	}

	if (p_player->m_index == g_localPlayerId) {
		inspect = p_player->m_steering->m_inspectTarget;
		g_inspectResult = 0;
		switch (kind) {
		case 0x200:
			if (!(g_players[index]->m_flags & 0x20)) {
				radius = g_players[index]->m_mech->m_radius;
				if (p_player->m_targetInfo.m_distance < radius + 20000) {
					if (inspect) {
						g_inspectResult = 1;
						g_players[index]->m_flags |= 0x20;
						g_players[index]->m_inspectedBy |= 1 << p_player->m_team;
					}
				}
				else if (inspect) {
					g_inspectResult = 2;
				}
			}
			else if (inspect) {
				g_inspectResult = 3;
			}
			break;
		case 0x400:
			if (!(g_gameThings[index].m_flags & 0x20)) {
				radius = g_gameThings[index].m_radius;
				if (p_player->m_targetInfo.m_distance < radius + 20000) {
					if (inspect) {
						g_inspectResult = 1;
						g_gameThings[index].m_flags |= 0x20;
						g_gameThings[index].m_teamsReached |= 1 << p_player->m_team;
					}
				}
				else if (inspect) {
					g_inspectResult = 2;
				}
			}
			else if (inspect) {
				g_inspectResult = 3;
			}
			break;
		default:
			break;
		}
	}

	return 1;
}
#else
// Revalidates p_player's target (m_targetInfo.m_target: a nav, player or game thing index) and
// updates the target info. Reaching a nav target's radius marks the nav reached by the team; with
// the inspect key (PlayerSteering::m_inspectTarget) pressed, a player or game thing within 20000
// of its radius is inspected for the team. Returns 0, flagging the target lost (0x1000), when it no longer
// qualifies.
// FUNCTION: MW2 0x1005fa22
// FUNCTION: MW2PREMERCS 0x10049440
// FUNCTION: MW2MATROX 0x100072a6
// FUNCTION: MW23DFX 0x1001d510
// FUNCTION: MW2ATI 0x1001d840
// FUNCTION: MW2S3 0x10038470
// FUNCTION: MW2POWERVR 0x1001c630
MechS32 UpdateTarget(Player* p_player)
{
	MechS32 isLocal;
	MechS32 claim;
	MechS32 lost;
	MechS32 kind;
	MechS32 index;

	lost = TRUE;
	claim = 0;
	isLocal = FALSE;
	if (p_player->m_index == g_localPlayerId) {
		isLocal = TRUE;
	}

	index = p_player->m_targetInfo.m_target & 0xff;
	kind = p_player->m_targetInfo.m_target & 0xf00;
	switch (kind) {
	case 0x200:
		if (TargetGamePiece(p_player->m_index, index, 0) >= 0) {
			lost = FALSE;
		}
		break;
	case 0x400:
		if (TargetGameThing(p_player->m_index, index, 0) >= 0) {
			lost = FALSE;
		}
		break;
	case 0x100:
		if (TargetNavPoint(p_player->m_index, index, 0) >= 0) {
			lost = FALSE;
			if (g_navTable[index].m_radius > p_player->m_targetInfo.m_distance && p_player->m_mech->m_autopilot != 1 &&
				p_player->m_index == g_localPlayerId) {
				if (!(g_navTable[index].m_flags & 0x20)) {
					g_navTable[index].m_flags |= 0x20;
					g_navTable[index].m_teamsReached |= 1 << p_player->m_team;
					PlaySoundEffect(0xe7, 100, 0x40, 5, 0x50);
				}

				CycleNavTarget(p_player, 1, 0);
			}
		}
		break;
	default:
		break;
	}

	if (lost) {
		p_player->m_targetInfo.m_target |= 0x1000;
		return 0;
	}

	if (isLocal) {
		g_inspectResult = 0;
	}

	claim = p_player->m_steering->m_inspectTarget;
	if (claim) {
		p_player->m_steering->m_inspectTarget = 0;
		switch (kind) {
		case 0x200:
			if (!(g_players[index]->m_inspectedBy & (1 << p_player->m_team))) {
				if (g_players[index]->m_mech->m_radius + 20000 > p_player->m_targetInfo.m_distance) {
					if (isLocal) {
						g_inspectResult = 1;
					}

					g_players[index]->m_flags |= 0x20;
					g_players[index]->m_inspectedBy |= 1 << p_player->m_team;
				}
				else if (isLocal) {
					g_inspectResult = 2;
				}
			}
			else if (isLocal) {
				g_inspectResult = 3;
			}
			break;
		case 0x400:
			if (!(g_gameThings[index].m_teamsReached & (1 << p_player->m_team))) {
#ifdef MW2_FLOAT_SCALARS
				if (g_gameThings[index].m_radius + 20000.0f > p_player->m_targetInfo.m_distance) {
#else
				if (g_gameThings[index].m_radius + 20000 > p_player->m_targetInfo.m_distance) {
#endif
					if (isLocal) {
						g_inspectResult = 1;
					}

					g_gameThings[index].m_flags |= 0x20;
					g_gameThings[index].m_teamsReached |= 1 << p_player->m_team;
				}
				else if (isLocal) {
					g_inspectResult = 2;
				}
			}
			else if (isLocal) {
				g_inspectResult = 3;
			}
			break;
		default:
			break;
		}
	}

	return 1;
}
#endif

// Returns the player the local player targets, or -1.
// FUNCTION: MW2 0x1005fe63
// FUNCTION: MW2GBL 0x10071728
// FUNCTION: MW2PREMERCS 0x10049881
// FUNCTION: MW2MATROX 0x100076fe
// FUNCTION: MW23DFX 0x1001d790
// FUNCTION: MW2ATI 0x1001dac0
// FUNCTION: MW2S3 0x100386f0
// FUNCTION: MW2POWERVR 0x1001c8b0
MechS32 GetLocalTargetGamePiece(void)
{
	MechS32 index;
	Player* player;
	MechS32 kind;

	player = g_players[g_localPlayerId];
	kind = player->m_targetInfo.m_target & 0xf00;
	index = player->m_targetInfo.m_target & 0xff;
	if (kind != 0x200) {
		index = -1;
	}

	return index;
}

// Returns the game thing the local player targets, or -1.
// FUNCTION: MW2 0x1005febe
// FUNCTION: MW2GBL 0x10071783
// FUNCTION: MW2PREMERCS 0x100498dc
// FUNCTION: MW2MATROX 0x10007759
// FUNCTION: MW23DFX 0x1001d7c0
MechS32 GetLocalTargetGameThing(void)
{
	MechS32 index;
	Player* player;
	MechS32 kind;

	player = g_players[g_localPlayerId];
	kind = player->m_targetInfo.m_target & 0xf00;
	index = player->m_targetInfo.m_target & 0xff;
	if (kind != 0x400) {
		index = -1;
	}

	return index;
}

// Returns the shape of the local player's target, or NULL.
// FUNCTION: MW2 0x1005ff19
// FUNCTION: MW2GBL 0x100717de
// FUNCTION: MW2PREMERCS 0x10049937
// FUNCTION: MW2MATROX 0x100077b4
// FUNCTION: MW23DFX 0x1001d7f0
Shape* GetLocalTargetShape(void)
{
	SceneObject* obj;

	obj = GetLocalTargetObject();
	if (obj) {
		return GetObjShape(obj);
	}
	else {
		return NULL;
	}
}

// Returns the scene object of the local player's target: a player's or a game thing's.
// FUNCTION: MW2 0x1005ff56
// FUNCTION: MW2GBL 0x1007181b
// FUNCTION: MW2PREMERCS 0x10049974
// FUNCTION: MW2MATROX 0x100077f1
// FUNCTION: MW23DFX 0x1001d810
// FUNCTION: MW2ATI 0x1001daf0
// FUNCTION: MW2S3 0x10038720
// FUNCTION: MW2POWERVR 0x1001c8e0
SceneObject* GetLocalTargetObject(void)
{
	MechS32 index;
	Player* player;
	SceneObject* obj;
	MechS32 kind;
	MechS32 id;

	obj = NULL;
	player = g_players[g_localPlayerId];
	kind = player->m_targetInfo.m_target & 0xf00;
	index = player->m_targetInfo.m_target & 0xff;
	switch (kind) {
	case 0x200:
		obj = g_players[index]->m_obj;
		break;
	case 0x400:
		id = g_gameThings[index].m_staticObject;
		obj = GetStaticSceneObject(id);
		break;
	default:
		break;
	}

	return obj;
}

// Targets the shape the local player points at (g_aimedShape): a player's mech (0x100) or a
// game thing (0x200), when TargetGamePiece or TargetGameThing allows it. When UpdateTarget rejects the
// new target, the old one comes back, with the autopilot.
// FUNCTION: MW2 0x10060010
// FUNCTION: MW2GBL 0x100718d5
// FUNCTION: MW2PREMERCS 0x10049a2e
// FUNCTION: MW2MATROX 0x100078ab
// FUNCTION: MW23DFX 0x1001d870
// FUNCTION: MW2ATI 0x1001db40
// FUNCTION: MW2S3 0x10038770
// FUNCTION: MW2POWERVR 0x1001c930
void TargetAtReticle(void)
{
	MechS32 autopilot;
	Player* player;
	MechS32 target;
	MechS32 previous;
	Shape* shape;

	target = -1;
	autopilot = FALSE;
	player = g_players[g_localPlayerId];
	previous = player->m_targetInfo.m_target;
	if (player->m_mech->m_autopilot == 1) {
		autopilot = TRUE;
	}

	shape = g_aimedShape;
	if (shape) {
		if (shape->m_kind & 0x100) {
			if (TargetGamePiece(g_localPlayerId, shape->m_owner, 0) >= 0) {
				target = shape->m_owner | 0x200;
			}
		}
		else if (shape->m_kind & 0x200) {
			if (TargetGameThing(g_localPlayerId, shape->m_owner, 0) >= 0) {
				target = shape->m_owner | 0x400;
			}
		}

		if (target != -1 && player->m_targetInfo.m_target != target) {
			player->m_targetInfo.m_target = target;
#ifdef MW2_NAV_TARGET_KEPT
			if (!(player->m_navTargetInfo.m_target & 0x100) && player->m_mech->m_autopilot) {
#else
			if (player->m_mech->m_autopilot) {
#endif
				player->m_steering->m_autopilot = 1;
			}

			if (!UpdateTarget(player)) {
				player->m_targetInfo.m_target = previous;
				if (autopilot) {
					player->m_steering->m_autopilot = 0;
					player->m_mech->m_autopilot = 1;
				}
			}
		}
	}

	g_reticleTargeting = 1;
}

#ifdef MW2_FLOAT_SCALARS
#define BEARING_ABS(x) fabs(x)
#define BEARING_DIV(p_a, p_b) ((p_a) / (p_b))
#elif defined(MW2_BEARING_LABS)
#define BEARING_ABS(x) labs(x)
#define BEARING_DIV(p_a, p_b) FixedDiv29(p_a, p_b)
#else
#define BEARING_ABS(x) abs(x)
#define BEARING_DIV(p_a, p_b) FixedDiv29(p_a, p_b)
#endif

// Turns the vector (p_dx, p_dy, p_dz) into its heading (*p_heading), its length along the
// ground (*p_distance), its full length (*p_length) and its pitch (*p_pitch).
// MW2MATROX: floats throughout (the divisions are plain, the zero tests FIXED_IS_NONZERO).
// FUNCTION: MW2 0x10060197
// FUNCTION: MW2GBL 0x10071a5c
// FUNCTION: MW2PREMERCS 0x10049bc5
// FUNCTION: MW2MATROX 0x10007a32
// FUNCTION: MW23DFX 0x1001d970
// FUNCTION: MW2ATI 0x1001dc40
// FUNCTION: MW2S3 0x10038870
// FUNCTION: MW2POWERVR 0x1001ca30
void GetBearingAndRange(
	MechScalar p_dx,
	MechScalar p_dy,
	MechScalar p_dz,
	MechScalar* p_heading,
	MechScalar* p_length,
	BearingDistance* p_distance,
	MechScalar* p_pitch
)
{
	MechScalar pitch;
	MechScalar cosine;
	MechScalar ground;
	MechScalar heading;
	MechScalar sine;
	MechScalar length;
	MechScalar pitchCosine;

	heading = FixedAtan2(p_dx, p_dz);
	if (BEARING_ABS(p_dx) > BEARING_ABS(p_dz)) {
		sine = FixedSin(heading);
		if (FIXED_IS_NONZERO(sine)) {
			ground = BEARING_DIV(p_dx, sine);
		}
		else {
			ground = 0;
		}
	}
	else {
		cosine = FixedCos(heading);
		if (FIXED_IS_NONZERO(cosine)) {
			ground = BEARING_DIV(p_dz, cosine);
		}
		else {
			ground = 0;
		}
	}

	pitch = FixedAtan2(p_dy, ground);
	pitchCosine = FixedCos(pitch);
	if (FIXED_IS_NONZERO(pitchCosine)) {
		length = BEARING_DIV(ground, pitchCosine);
	}
	else {
		length = 0;
	}

	*p_heading = heading;
	*p_distance = ground;
	*p_length = length;
	*p_pitch = pitch;
}

// Steps p_player's nav point by p_step; with p_ownOnly, through the navs p_player placed only.
// FUNCTION: MW2 0x100602b2
// FUNCTION: MW2GBL 0x10071b7f
// FUNCTION: MW2PREMERCS 0x10049ce8
// FUNCTION: MW2MATROX 0x10007b93
// FUNCTION: MW23DFX 0x1001dac0
// FUNCTION: MW2ATI 0x1001dd90
// FUNCTION: MW2S3 0x10038980
// FUNCTION: MW2POWERVR 0x1001cb80
void CycleNavTarget(Player* p_player, MechS32 p_step, MechS32 p_ownOnly)
{
	MechU32 flags;

	flags = 1;
	if (p_ownOnly) {
		flags |= 0x100;
	}

	CycleTarget(p_player, p_step, flags);
}

// FUNCTION: MW2 0x100602ec
// FUNCTION: MW2GBL 0x10071bb9
// FUNCTION: MW2PREMERCS 0x10049d22
// FUNCTION: MW2MATROX 0x10007bcd
// FUNCTION: MW23DFX 0x1001dae0
// FUNCTION: MW2ATI 0x1001ddb0
// FUNCTION: MW2S3 0x100389a0
// FUNCTION: MW2POWERVR 0x1001cba0
void CycleGameThingTarget(MechS32 p_step)
{
	Player* player;

	player = g_players[g_localPlayerId];
	CycleTarget(player, p_step, 4);
}

// FUNCTION: MW2 0x1006031b
// FUNCTION: MW2GBL 0x10071be8
// FUNCTION: MW2PREMERCS 0x10049d51
// FUNCTION: MW2MATROX 0x10007bfc
// FUNCTION: MW23DFX 0x1001db00
// FUNCTION: MW2ATI 0x1001ddd0
// FUNCTION: MW2S3 0x100389c0
// FUNCTION: MW2POWERVR 0x1001cbc0
void CycleGamePieceTarget(MechS32 p_step)
{
	Player* player;

	player = g_players[g_localPlayerId];
	CycleTarget(player, p_step, 2);
}

// FUNCTION: MW2 0x1006034a
// FUNCTION: MW2GBL 0x10071c17
// FUNCTION: MW2PREMERCS 0x10049d80
// FUNCTION: MW2MATROX 0x10007c2b
// FUNCTION: MW23DFX 0x1001db20
// FUNCTION: MW2ATI 0x1001ddf0
// FUNCTION: MW2S3 0x100389e0
// FUNCTION: MW2POWERVR 0x1001cbe0
void CycleFriendlyTarget(MechS32 p_step)
{
	Player* player;

	player = g_players[g_localPlayerId];
	CycleTarget(player, p_step, 0x20008);
}

// FUNCTION: MW2 0x1006037c
// FUNCTION: MW2GBL 0x10071c49
// FUNCTION: MW2PREMERCS 0x10049db2
// FUNCTION: MW2MATROX 0x10007c5d
// FUNCTION: MW23DFX 0x1001db40
// FUNCTION: MW2ATI 0x1001de10
// FUNCTION: MW2S3 0x10038a00
// FUNCTION: MW2POWERVR 0x1001cc00
void CycleEnemyTarget(MechS32 p_step)
{
	Player* player;

	player = g_players[g_localPlayerId];
	CycleTarget(player, p_step, 0x40008);
}

// Selects the local player's nearest target within 0x2ab98, cycling through them all; keeps the
// current one if there is none or UpdateTarget refuses it, and then clears the autopilot's
// steering flag (PlayerSteering::m_autopilot).
// FUNCTION: MW2 0x100603ae
// FUNCTION: MW2GBL 0x10071c7b
// FUNCTION: MW2PREMERCS 0x10049de4
// FUNCTION: MW2MATROX 0x10007c8f
// FUNCTION: MW23DFX 0x1001db60
// FUNCTION: MW2ATI 0x1001de30
// FUNCTION: MW2S3 0x10038a20
// FUNCTION: MW2POWERVR 0x1001cc20
void TargetNearestEnemy(void)
{
	MechS32 autopilot;
	MechS32 target;
	Player* player;
	MechS32 best;
	MechS32 saved;
	MechScalar distance;
	MechScalar bestDistance;

	target = 0;
	best = -1;
	bestDistance = FIXED_MAX;
	autopilot = FALSE;
	player = g_players[g_localPlayerId];
	saved = player->m_targetInfo.m_target;
	if (player->m_mech->m_autopilot == 1) {
		autopilot = TRUE;
	}

	CycleEnemyTarget(0);
	while (best != target) {
		target = player->m_targetInfo.m_target;
		if (target & 0x1000) {
			break;
		}

		distance = player->m_targetInfo.m_range;
		if (distance < bestDistance) {
			best = target;
			bestDistance = distance;
			target = 0;
		}

		CycleEnemyTarget(1);
	}

	if (best == -1 || bestDistance > 0x2ab98) {
		player->m_targetInfo.m_target = saved;
		if (autopilot) {
			player->m_steering->m_autopilot = 0;
		}
	}
	else {
		player->m_targetInfo.m_target = best;
		if (!UpdateTarget(player)) {
			player->m_targetInfo.m_target = saved;
			if (autopilot) {
				player->m_steering->m_autopilot = 0;
			}
		}
	}
}

// The ATI and 3Dfx editions end this object with the cockpit panels, which 1.1 has in config.c's.
#if defined(MW2_3DFX) || defined(MW2_ATI) || defined(MW2_POWERVR)
#include "cockpitpanels.c"
#endif
