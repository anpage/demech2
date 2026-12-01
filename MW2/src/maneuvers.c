#include "maneuvers.h"

#include "ai.h"
#include "aiweapons.h"
#include "approxlen.h"
#include "clock.h"
#include "collision.h"
#include "decomp.h"
#include "fixeddiv.h"
#include "fixedfloat.h"
#include "fixedmul.h"
#include "geocache.h"
#include "hud.h"
#include "maneuvertable.h"
#include "mech.h"
#include "mw2log.h"
#include "object.h"
#include "players.h"
#include "playersteering.h"
#include "probedirection.h"
#include "random.h"
#include "ray.h"
#include "shape.h"
#include "simmain.h"
#include "targeting.h"
#include "transform.h"
#include "types.h"
#include "view.h"
#include "weapondata.h"
#include "weapons.h"
#include "weaponslot.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef MW2_ABS_CALLS
#pragma function(abs) // GBL calls abs in this unit (util/types.h)
#endif

#ifdef MW2_FLOAT_SCALARS
// The Matrox edition divides by a probe direction only when it isn't 1.
#define PROBE_DIVIDE(p_n, p_d) ((MechFloat) ((p_d) == 1 ? (p_n) : (p_n) / (p_d)))
#endif

// Sixteen directions around a mech, as (x, z) divisors of a length: BuildProbeRay's probe rays
// and GetOffsetPoint's offsets.
// GLOBAL: MW2 0x100a2900
// GLOBAL: MW2GBL 0x100a3b08
// GLOBAL: MW2PREMERCS 0x100b26d8
// GLOBAL: MW2MATROX 0x100a4b08
// GLOBAL: MW23DFX 0x1024cd70
// GLOBAL: MW2ATI 0x101810f0
// GLOBAL: MW2S3 0x10064d18
// GLOBAL: MW2POWERVR 0x101ac050
ProbeDirection g_probeDirections[16] = {
	{0, 1},
	{2, 1},
	{1, 1},
	{1, 2},
	{1, 0},
	{1, -2},
	{1, -1},
	{2, -1},
	{0, -1},
	{-2, -1},
	{-1, -1},
	{-1, -2},
	{-1, 0},
	{-1, 2},
	{-1, 1},
	{-2, 1}
};

// The maneuver tables: the maneuvers a mech chooses among and those that may follow each. The early
// Mercenaries build's have one entry more, left clear.
#ifdef MW2_PONG_MANEUVER
#define MANEUVER_ENTRY_COUNT 14
#else
#define MANEUVER_ENTRY_COUNT 13
#endif

// GLOBAL: MW2 0x100a2980
// GLOBAL: MW2GBL 0x100a3b88
// GLOBAL: MW2PREMERCS 0x100b2758
// GLOBAL: MW2MATROX 0x100a4b88
// GLOBAL: MW23DFX 0x1024cdf0
// GLOBAL: MW2ATI 0x10181170
// GLOBAL: MW2S3 0x10064d98
// GLOBAL: MW2POWERVR 0x101ac0d0
ManeuverEntry g_mechManeuvers[MANEUVER_ENTRY_COUNT] = {
	{{0, 6, 0, 1, 2, 3, 4, 4, 0}},
	{{1, 5, 0, 1, 2, 3, 4, 0, 0}},
	{{2, 3, 7, 8, 4, 0, 0, 0, 0}},
	{{3, 2, 7, 8, 0, 0, 0, 0, 0}},
	{{4, 3, 5, 5, 8, 0, 0, 0, 0}},
	{{5, 2, 7, 8, 0, 0, 0, 0, 0}},
	{{6, 1, 6, 0, 0, 0, 0, 0, 0}},
	{{7, 3, 0, 1, 8, 0, 0, 0, 0}},
	{{8, 5, 0, 1, 2, 3, 4, 0, 0}},
	{{9, 3, 0, 8, 7, 0, 0, 0, 0}},
	{{10, 3, 7, 7, 4, 0, 0, 0, 0}},
	{{11, 2, 3, 1, 0, 0, 0, 0, 0}},
	{{0, 0, 0, 0, 0, 0, 0, 0, 0}},
};

// GLOBAL: MW2 0x100a2a70
// GLOBAL: MW2GBL 0x100a3c78
// GLOBAL: MW2PREMERCS 0x100b2858
// GLOBAL: MW2MATROX 0x100a4c78
// GLOBAL: MW23DFX 0x1024cee0
// GLOBAL: MW2ATI 0x10181260
// GLOBAL: MW2S3 0x10064e88
// GLOBAL: MW2POWERVR 0x101ac1c0
ManeuverEntry g_stupidManeuvers = {{0, 1, 0, 0, 0, 0, 0, 0, 0}};

// GLOBAL: MW2 0x100a2a88
// GLOBAL: MW2GBL 0x100a3c90
// GLOBAL: MW2PREMERCS 0x100b2870
// GLOBAL: MW2MATROX 0x100a4c90
// GLOBAL: MW23DFX 0x1024cef8
// GLOBAL: MW2ATI 0x10181278
// GLOBAL: MW2S3 0x10064ea0
// GLOBAL: MW2POWERVR 0x101ac1d8
ManeuverEntry g_circleManeuvers = {{12, 1, 12, 0, 0, 0, 0, 0, 0}};

#ifndef MW2_PILOT_SKILLS
// GLOBAL: MW2 0x100a2aa0
// GLOBAL: MW2GBL 0x100a3ca8
// GLOBAL: MW2MATROX 0x100a4ca8
// GLOBAL: MW23DFX 0x1024cf10
// GLOBAL: MW2ATI 0x10181290
// GLOBAL: MW2S3 0x10064eb8
// GLOBAL: MW2POWERVR 0x101ac1f0
ManeuverEntry g_behindManeuvers = {{1, 1, 1, 0, 0, 0, 0, 0, 0}};
#endif

#ifdef MW2_PILOT_SKILLS
// The early Mercenaries build's table of player type 8, the one that banks (BankIntoTurn): the
// Aerotechs, fighters and dropships, by their names in Mercenaries' missions.
// GLOBAL: MW2PREMERCS 0x100b2888
ManeuverEntry g_aerospaceManeuvers[4] = {
	{{2, 2, 7, 13, 0, 0, 0, 0, 0}},
	{{3, 2, 7, 13, 0, 0, 0, 0, 0}},
	{{7, 3, 13, 2, 3, 0, 0, 0, 0}},
	{{13, 3, 13, 2, 3, 0, 0, 0, 0}},
};
#endif

// The table of a mech whose m_tons is 1 (ChooseManeuver).
// GLOBAL: MW2 0x100a2ab8
// GLOBAL: MW2GBL 0x100a3cc0
// GLOBAL: MW2PREMERCS 0x100b28d0
// GLOBAL: MW2MATROX 0x100a4cc0
// GLOBAL: MW23DFX 0x1024cf28
// GLOBAL: MW2ATI 0x101812a8
// GLOBAL: MW2S3 0x10064ed0
// GLOBAL: MW2POWERVR 0x101ac208
ManeuverEntry g_altMechManeuvers[MANEUVER_ENTRY_COUNT] = {
	{{0, 7, 0, 1, 2, 3, 4, 4, 4}},
	{{1, 6, 0, 1, 2, 3, 4, 4, 0}},
	{{2, 4, 7, 8, 4, 4, 0, 0, 0}},
	{{3, 4, 7, 8, 4, 4, 0, 0, 0}},
	{{4, 3, 5, 5, 8, 0, 0, 0, 0}},
	{{5, 2, 7, 8, 0, 0, 0, 0, 0}},
	{{6, 1, 6, 0, 0, 0, 0, 0, 0}},
	{{7, 5, 0, 1, 2, 8, 4, 0, 0}},
	{{8, 6, 0, 1, 2, 3, 4, 4, 0}},
	{{9, 3, 0, 8, 7, 0, 0, 0, 0}},
	{{10, 4, 7, 7, 4, 4, 0, 0, 0}},
	{{11, 1, 3, 0, 0, 0, 0, 0, 0}},
	{{0, 0, 0, 0, 0, 0, 0, 0, 0}},
};

#ifdef MW2_STATIC_MANEUVER_TABLES
// GBL's tables of the pilot table's entries (g_maneuverTables[9] to [12]). The early Mercenaries build
// has them too, but nothing refers to them there.
// GLOBAL: MW2GBL 0x100a3db0
// GLOBAL: MW2PREMERCS 0x100b29d0
ManeuverEntry g_pilotManeuvers1[MANEUVER_ENTRY_COUNT] = {
	{{0, 7, 0, 1, 2, 3, 4, 4, 4}},
	{{1, 6, 0, 1, 2, 3, 4, 4, 0}},
	{{2, 4, 7, 8, 4, 4, 0, 0, 0}},
	{{3, 4, 7, 8, 4, 4, 0, 0, 0}},
	{{4, 3, 5, 5, 8, 0, 0, 0, 0}},
	{{5, 2, 7, 8, 0, 0, 0, 0, 0}},
	{{6, 1, 6, 0, 0, 0, 0, 0, 0}},
	{{7, 5, 0, 1, 2, 8, 4, 0, 0}},
	{{8, 6, 0, 1, 2, 3, 4, 4, 0}},
	{{9, 3, 0, 8, 7, 0, 0, 0, 0}},
	{{10, 4, 7, 7, 4, 4, 0, 0, 0}},
	{{11, 1, 3, 0, 0, 0, 0, 0, 0}},
	{{0, 0, 0, 0, 0, 0, 0, 0, 0}},
};

// GLOBAL: MW2GBL 0x100a3ea0
// GLOBAL: MW2PREMERCS 0x100b2ad0
ManeuverEntry g_pilotManeuvers2[MANEUVER_ENTRY_COUNT] = {
	{{0, 7, 0, 0, 0, 0, 0, 8, 8}},
	{{1, 6, 0, 0, 0, 0, 0, 1, 0}},
	{{2, 7, 0, 0, 0, 0, 0, 7, 1}},
	{{3, 1, 0, 0, 0, 0, 0, 0, 0}},
	{{4, 4, 0, 0, 8, 5, 0, 0, 0}},
	{{5, 4, 0, 0, 7, 8, 0, 0, 0}},
	{{6, 1, 6, 0, 0, 0, 0, 0, 0}},
	{{7, 3, 0, 0, 8, 0, 0, 0, 0}},
	{{8, 5, 0, 0, 0, 8, 0, 0, 0}},
	{{9, 4, 0, 0, 8, 7, 0, 0, 0}},
	{{10, 3, 0, 0, 7, 0, 0, 0, 0}},
	{{11, 1, 0, 0, 0, 0, 0, 0, 0}},
	{{0, 0, 0, 0, 0, 0, 0, 0, 0}},
};

// GLOBAL: MW2GBL 0x100a3f90
// GLOBAL: MW2PREMERCS 0x100b2bd0
ManeuverEntry g_pilotManeuvers3[MANEUVER_ENTRY_COUNT] = {
	{{0, 6, 0, 1, 2, 3, 4, 4, 0}},
	{{1, 5, 0, 1, 2, 3, 4, 0, 0}},
	{{2, 2, 7, 4, 0, 0, 0, 0, 0}},
	{{3, 1, 7, 0, 0, 0, 0, 0, 0}},
	{{4, 3, 5, 5, 8, 0, 0, 0, 0}},
	{{5, 2, 7, 8, 0, 0, 0, 0, 0}},
	{{6, 1, 6, 0, 0, 0, 0, 0, 0}},
	{{7, 2, 0, 1, 0, 0, 0, 0, 0}},
	{{8, 5, 0, 1, 2, 3, 4, 0, 0}},
	{{9, 3, 0, 8, 7, 0, 0, 0, 0}},
	{{10, 3, 7, 7, 4, 0, 0, 0, 0}},
	{{11, 2, 3, 1, 0, 0, 0, 0, 0}},
	{{0, 0, 0, 0, 0, 0, 0, 0, 0}},
};

// GLOBAL: MW2GBL 0x100a4080
// GLOBAL: MW2PREMERCS 0x100b2cd0
ManeuverEntry g_pilotManeuvers4[MANEUVER_ENTRY_COUNT] = {
	{{0, 7, 0, 0, 0, 0, 0, 2, 8}},
	{{1, 6, 0, 0, 0, 0, 0, 1, 0}},
	{{2, 7, 0, 0, 0, 0, 0, 7, 1}},
	{{3, 1, 0, 0, 0, 0, 0, 0, 0}},
	{{4, 4, 0, 0, 8, 5, 0, 0, 0}},
	{{5, 4, 0, 0, 7, 8, 0, 0, 0}},
	{{6, 1, 6, 0, 0, 0, 0, 0, 0}},
	{{7, 3, 0, 0, 8, 0, 0, 0, 0}},
	{{8, 5, 0, 0, 0, 8, 0, 0, 0}},
	{{9, 4, 0, 0, 8, 7, 0, 0, 0}},
	{{10, 3, 0, 0, 7, 0, 0, 0, 0}},
	{{11, 1, 0, 0, 0, 0, 0, 0, 0}},
	{{0, 0, 0, 0, 0, 0, 0, 0, 0}},
};
#endif

#ifndef MW2_STATIC_MANEUVER_TABLES
// Set once InitializeManeuvers has filled g_maneuverTables.
// GLOBAL: MW2 0x100a2ba4
// GLOBAL: MW2MATROX 0x100a4dac
// GLOBAL: MW23DFX 0x1024d014
// GLOBAL: MW2ATI 0x10181394
// GLOBAL: MW2S3 0x10064fbc
// GLOBAL: MW2POWERVR 0x101ac2f4
MechS32 g_maneuverTablesReady = 0;
#endif

// The maneuver table of each player type (m_type, 1 to 8), and in entry 8 the alternative to the
// first. GBL's are data, with the pilot table's in entries 9 to 12 and the stupid maneuver for every
// type but the mech.
#if defined(MW2_PILOT_SKILLS)
// GLOBAL: MW2PREMERCS 0x100b2dd0
ManeuverTable g_maneuverTables[MANEUVER_TABLE_COUNT] = {
	{14, 7, g_mechManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{4, 2, g_aerospaceManeuvers},
	{14, 7, g_altMechManeuvers},
	{14, 7, g_mechManeuvers},
	{14, 7, g_mechManeuvers},
	{14, 7, g_mechManeuvers},
	{14, 7, g_mechManeuvers},
	{14, 7, g_mechManeuvers},
	{14, 7, g_mechManeuvers},
	{14, 7, g_mechManeuvers},
	{0, 0, NULL},
};
#elif defined(MW2_STATIC_MANEUVER_TABLES)
ManeuverTable g_maneuverTables[MANEUVER_TABLE_COUNT] = {
	{13, 7, g_mechManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{1, 0, &g_stupidManeuvers},
	{13, 7, g_altMechManeuvers},
	{13, 7, g_pilotManeuvers1},
	{13, 7, g_pilotManeuvers2},
	{13, 7, g_pilotManeuvers3},
	{13, 7, g_pilotManeuvers4},
};
#else
// GLOBAL: MW2 0x101748e0
// GLOBAL: MW2GBL 0x100a4170
// GLOBAL: MW2MATROX 0x10212cf0
// GLOBAL: MW23DFX 0x101de7b0
// GLOBAL: MW2ATI 0x10112470
// GLOBAL: MW2S3 0x1014d2a0
// GLOBAL: MW2POWERVR 0x1013d130
ManeuverTable g_maneuverTables[9];
#endif

// Runs p_player's current maneuver (m_maneuver) against p_target for a tick, and ends it when it
// is done, when another is asked for (m_nextManeuver: out of ammunition, the mech jumps in or
// runs at the target, or flees) or when its time is up; with no maneuver, chooses and starts one.
// FUNCTION: MW2 0x10013430
// FUNCTION: MW2GBL 0x10029630
// FUNCTION: MW2PREMERCS 0x1004b9c0
// FUNCTION: MW2MATROX 0x10019000
// FUNCTION: MW23DFX 0x1001ea40
// FUNCTION: MW2ATI 0x1001ed10
// FUNCTION: MW2S3 0x10018b10
// FUNCTION: MW2POWERVR 0x1001db60
void RunManeuver(Player* p_player, MechU16 p_target)
{
	MechS32 done;
	Mech* mech;
	Player* leader;

	done = FALSE;
	mech = p_player->m_mech;
	if (p_player->m_maneuver != -1) {
		switch (p_player->m_maneuver) {
		case c_maneuverStupid:
			BrakeFall(p_player);
			ManeuverStupid(p_player, p_target);
			break;
		case c_maneuverBehind:
			if (p_player->m_maneuverTimer <= g_currentClock) {
				ReleaseNavPoints(p_player);
				leader = g_players[p_player->m_ai.m_goal & 0xff];
				if (p_player->m_maneuverParam) {
					leader->m_placesTaken[p_player->m_maneuverParam / 2]--;
				}

				p_player->m_maneuverTimer = g_currentClock + 543;
				if (p_player->m_maneuverFlag == -1) {
					p_player->m_maneuverParam = ChooseFlankPlace(p_player);
					p_player->m_maneuverFlag = 0;
				}

				PlaceOffsetNav(p_player, p_player->m_ai.m_goal, p_player->m_maneuverParam, 15000);
				leader->m_placesTaken[p_player->m_maneuverParam / 2]++;
			}

			BrakeFall(p_player);
			ManeuverBehind(p_player, p_target);
			break;
		case c_maneuverAchick:
			BrakeFall(p_player);
			if (ManeuverAchick(p_player, p_target)) {
				done = TRUE;
			}
			break;
		case c_maneuverAsrp:
			BrakeFall(p_player);
			if (ManeuverAchick(p_player, p_target)) {
				done = TRUE;
			}

			if (!AvoidObstacles(p_player)) {
#ifdef MW2_FLOAT_SCALARS
				p_player->m_steering->m_turn += p_player->m_maneuverParam * 450;
#else
				p_player->m_steering->m_turn += p_player->m_maneuverParam * 0x1c20000;
#endif
			}

			if (p_player->m_maneuverTimer <= g_currentClock) {
				p_player->m_maneuverParam = -p_player->m_maneuverParam;
				p_player->m_maneuverTimer = g_currentClock + 543;
			}
			break;
		case c_maneuverAjmpin:
			if (ManeuverAjmpin(p_player, p_target)) {
				done = TRUE;
			}
			break;
		case c_maneuverSprint:
			if (ManeuverSprint(p_player, p_target)) {
				done = TRUE;
			}
			break;
		case c_maneuverAdfa:
			if (ManeuverAdfa(p_player, p_target) || p_player->m_mech->m_jumpFuel <= 0) {
				done = TRUE;
			}
			break;
		case c_maneuverKama:
			if (ManeuverKama(p_player, p_target)) {
				done = TRUE;
			}
			break;
		case c_maneuverWchick:
			BrakeFall(p_player);
			if (ManeuverWchick(p_player, p_target)) {
				done = TRUE;
			}
			break;
		case c_maneuverWbackp:
			BrakeFall(p_player);
			if (ManeuverWbackp(p_player, p_target)) {
				done = TRUE;
			}
			break;
		case c_maneuverWpeek:
			if (ManeuverWpeek(p_player, p_target)) {
				done = TRUE;
			}
			break;
		case c_maneuverAvoid:
			ManeuverAvoid(p_player, p_target);
			break;
		case c_maneuverCircle:
			BrakeFall(p_player);
			if (ManeuverCircle(p_player, p_target)) {
				done = TRUE;
			}
			break;
		}

		if (mech->m_topSpeed && IsOutOfAmmo(mech) && !p_player->m_controlsJets &&
			p_player->m_maneuver != c_maneuverKama && p_player->m_ai.m_state != c_aiStateFlee) {
			if (RandomIntBelow(4) && p_player->m_lastManeuver != c_maneuverAdfa && CanJump(p_player, 40)) {
				p_player->m_nextManeuver = c_maneuverAjmpin;
				p_player->m_maneuverFlag = 1;
			}
			else {
#ifdef MW2_PLAYER_UNK_MEMBERS
				p_player->m_nextManeuver = RandomIntBelow(100) > p_player->m_kamaThreshold ? c_maneuverKama : -2;
#else
				p_player->m_nextManeuver = RandomIntBelow(2) ? c_maneuverKama : -2;
#endif

				if (!p_player->m_skillFlag5) {
					p_player->m_nextManeuver = -2;
				}
			}
		}

		if (p_player->m_type == c_playerTypeMech && IsStuck(mech)) {
			done = TRUE;
		}

		if (p_player->m_maneuverEnd && p_player->m_maneuverEnd <= g_currentClock) {
			done = TRUE;
		}

		if (p_player->m_nextManeuver) {
			done = TRUE;
		}

		if (done) {
			EndManeuver(p_player);
		}
	}
	else {
		p_player->m_maneuver = ChooseManeuver(p_player);
		if (p_player->m_maneuver != -1) {
			StartManeuver(p_player);
		}
	}
}

#ifdef MW2_STATIC_MANEUVER_TABLES
// GBL's: a mech pilot without skill flag 3 keeps its torso straight, and the player takes its
// maneuver table and range from the pilot table, or its type's table and 15000.
// FUNCTION: MW2GBL 0x10029be9
// FUNCTION: MW2PREMERCS 0x1004bf80
void InitializeManeuvers(Player* p_player)
{
	p_player->m_maneuver = -1;
	p_player->m_lastManeuver = -1;
	p_player->m_nextManeuver = 0;
	p_player->m_avoidShape = NULL;
	p_player->m_avoidSide = 0;
	p_player->m_probeScale = 1;
	p_player->m_nextAvoidCheck = 0;
	memset(p_player->m_placesTaken, 0, sizeof(p_player->m_placesTaken));
	if (p_player->m_piloting < 1 || p_player->m_piloting > 4) {
		p_player->m_piloting = 1;
	}

	if (p_player->m_piloting <= 3) {
		p_player->m_skillFlag0 = 1;
	}
	else {
		p_player->m_skillFlag0 = 0;
	}

	if (p_player->m_piloting <= 3) {
		p_player->m_skillFlag1 = 1;
	}
	else {
		p_player->m_skillFlag1 = 0;
	}

	if (p_player->m_piloting <= 2) {
		p_player->m_skillFlag2 = 1;
	}
	else {
		p_player->m_skillFlag2 = 0;
	}

	if (p_player->m_type == c_playerTypeMech && p_player->m_piloting <= 5) {
		p_player->m_skillFlag3 = 1;
	}
	else {
		p_player->m_skillFlag3 = 0;
	}

	if (p_player->m_piloting <= 4) {
		p_player->m_skillFlag4 = 1;
	}
	else {
		p_player->m_skillFlag4 = 0;
	}

	if (p_player->m_type == c_playerTypeMech && p_player->m_piloting <= 1) {
		p_player->m_skillFlag5 = 1;
	}
	else {
		p_player->m_skillFlag5 = 0;
	}

	if (p_player->m_piloting <= 5) {
		p_player->m_skillFlag6 = 1;
	}
	else {
		p_player->m_skillFlag6 = 0;
	}

	if (p_player->m_type == c_playerTypeMech && !p_player->m_skillFlag3) {
		p_player->m_mech->m_maxTorsoTwist = 0;
	}

	if (!p_player->m_maneuverTable) {
		p_player->m_maneuverTable = &g_maneuverTables[p_player->m_type - 1];
		if (p_player->m_mech->m_tons == 1) {
			p_player->m_maneuverTable = &g_maneuverTables[8];
		}
	}

	if (!p_player->m_range) {
		p_player->m_range = 15000;
	}
}
#else
// Resets p_player's maneuver state and sets the maneuvers its piloting (1 to 4) allows, and fills
// the maneuver tables the first time.
// FUNCTION: MW2 0x100139e9
// FUNCTION: MW2MATROX 0x100195d1
// FUNCTION: MW23DFX 0x1001ee30
// FUNCTION: MW2ATI 0x1001f100
// FUNCTION: MW2S3 0x10018f00
// FUNCTION: MW2POWERVR 0x1001df50
void InitializeManeuvers(Player* p_player)
{
	MechS16 i;

	p_player->m_maneuver = -1;
	p_player->m_lastManeuver = -1;
	p_player->m_nextManeuver = 0;
	p_player->m_avoidShape = NULL;
	p_player->m_avoidSide = 0;
	p_player->m_probeScale = 1;
	p_player->m_nextAvoidCheck = 0;
	memset(p_player->m_placesTaken, 0, sizeof(p_player->m_placesTaken));
	if (p_player->m_piloting < 1 || p_player->m_piloting > 4) {
		p_player->m_piloting = 1;
	}

#ifdef MW2_CONDITIONAL_EXPRESSIONS
	p_player->m_skillFlag0 = p_player->m_piloting <= 3;
#else
	if (p_player->m_piloting <= 3) {
		p_player->m_skillFlag0 = 1;
	}
	else {
		p_player->m_skillFlag0 = 0;
	}
#endif

#ifdef MW2_CONDITIONAL_EXPRESSIONS
	p_player->m_skillFlag1 = p_player->m_piloting <= 3;
#else
	if (p_player->m_piloting <= 3) {
		p_player->m_skillFlag1 = 1;
	}
	else {
		p_player->m_skillFlag1 = 0;
	}
#endif

#ifdef MW2_CONDITIONAL_EXPRESSIONS
	p_player->m_skillFlag2 = p_player->m_piloting <= 2;
#else
	if (p_player->m_piloting <= 2) {
		p_player->m_skillFlag2 = 1;
	}
	else {
		p_player->m_skillFlag2 = 0;
	}
#endif

	if (p_player->m_type == c_playerTypeMech && p_player->m_piloting <= 5) {
		p_player->m_skillFlag3 = 1;
	}
	else {
		p_player->m_skillFlag3 = 0;
	}

#ifdef MW2_CONDITIONAL_EXPRESSIONS
	p_player->m_skillFlag4 = p_player->m_piloting <= 4;
#else
	if (p_player->m_piloting <= 4) {
		p_player->m_skillFlag4 = 1;
	}
	else {
		p_player->m_skillFlag4 = 0;
	}
#endif

	if (p_player->m_type == c_playerTypeMech && p_player->m_piloting <= 1) {
		p_player->m_skillFlag5 = 1;
	}
	else {
		p_player->m_skillFlag5 = 0;
	}

#ifdef MW2_CONDITIONAL_EXPRESSIONS
	p_player->m_skillFlag6 = p_player->m_piloting <= 5;
#else
	if (p_player->m_piloting <= 5) {
		p_player->m_skillFlag6 = 1;
	}
	else {
		p_player->m_skillFlag6 = 0;
	}
#endif

	if (!g_maneuverTablesReady) {
		for (i = 0; i < 8; i++) {
			switch (i + 1) {
			case 1:
				g_maneuverTables[i].m_count = 13;
				g_maneuverTables[i].m_followOnly = 7;
				g_maneuverTables[i].m_entries = g_mechManeuvers;
				g_maneuverTables[8] = g_maneuverTables[i];
				g_maneuverTables[8].m_entries = g_altMechManeuvers;
				break;
			case 8:
				g_maneuverTables[i].m_count = 1;
				g_maneuverTables[i].m_followOnly = 0;
				g_maneuverTables[i].m_entries = &g_behindManeuvers;
				break;
			case 5:
				g_maneuverTables[i].m_count = 1;
				g_maneuverTables[i].m_followOnly = 0;
				g_maneuverTables[i].m_entries = &g_circleManeuvers;
				break;
			default:
				g_maneuverTables[i].m_count = 1;
				g_maneuverTables[i].m_followOnly = 0;
				g_maneuverTables[i].m_entries = &g_stupidManeuvers;
				break;
			}
		}

		g_maneuverTablesReady = 1;
	}
}
#endif

// Picks p_player's next maneuver: one an order asked for, an AI player's escape, attack or chase
// when it applies, or else one its maneuver table lets follow the previous one (any one at
// first), redrawn until its conditions hold.
// FUNCTION: MW2 0x10013d81
// FUNCTION: MW2GBL 0x10029ec0
// FUNCTION: MW2PREMERCS 0x1004c257
// FUNCTION: MW2MATROX 0x10019969
// FUNCTION: MW23DFX 0x1001f030
// FUNCTION: MW2ATI 0x1001f300
// FUNCTION: MW2S3 0x100190e0
// FUNCTION: MW2POWERVR 0x1001e150
MechS32 ChooseManeuver(Player* p_player)
{
	ManeuverTable* table;
	Mech* mech;
	MechS16 choice;
	MechS16 index;

	choice = -1;
#ifdef MW2_STATIC_MANEUVER_TABLES
	table = p_player->m_maneuverTable;
	mech = p_player->m_mech;
#else
	table = &g_maneuverTables[p_player->m_type - 1];
	mech = p_player->m_mech;
	if (mech->m_tons == 1) {
		table = &g_maneuverTables[8];
	}
#endif

	do {
		SetTarget(p_player, p_player->m_ai.m_target);
		if (p_player->m_nextManeuver) {
			if (p_player->m_nextManeuver == -2) {
				SetAIState(p_player, 4, p_player->m_ai.m_goal, 0);
				p_player->m_ai.m_flags = 1;
			}
			else {
				choice = p_player->m_nextManeuver;
			}

			p_player->m_nextManeuver = 0;
			break;
		}

		if (p_player->m_type == c_playerTypeMech) {
			if (IsStuck(mech)) {
				choice = c_maneuverAvoid;
				break;
			}

			if (!(p_player->m_ai.m_goal & 0x200)) {
				choice = c_maneuverStupid;
				break;
			}

			if (CanJump(p_player, 0x14) && p_player->m_skillFlag1 && IsBelowHiddenTarget(p_player) &&
				HasLineToTarget(p_player, p_player->m_targetInfo.m_position.m_y)) {
				if (!p_player->m_lastManeuver) {
					choice = c_maneuverWpeek;
				}
				else {
					choice = c_maneuverStupid;
				}

				if (!choice && RandomIntBelow(2)) {
					choice = c_maneuverWbackp;
				}
				break;
			}
		}

		if (p_player->m_lastManeuver == -1) {
			index = RandomIntBelow(table->m_count - table->m_followOnly);
			choice = table->m_entries[index].m_list[0];
		}
		else {
			index = FindManeuver(table, p_player->m_lastManeuver);
			if (index == -1) {
				index = 0;
			}

			choice = table->m_entries[index].m_list[2 + RandomIntBelow(table->m_entries[index].m_list[1])];
		}

		if (p_player->m_lastManeuver == c_maneuverAjmpin && p_player->m_maneuverFlag == 1) {
			choice = c_maneuverAdfa;
			break;
		}

		if (choice == c_maneuverAjmpin && (!CanJump(p_player, 0x14) || !p_player->m_skillFlag1)) {
			choice = -1;
		}

		if (choice == c_maneuverAjmpin && GetTargetBearing(p_player) > mech->m_maxTorsoTwist) {
			choice = c_maneuverStupid;
		}

		if (choice == c_maneuverAsrp && mech->m_maxTorsoTwist < FIXED_CONST(10)) {
			choice = c_maneuverAchick;
		}

		if (choice == c_maneuverAdfa && p_player->m_onGround) {
			choice = c_maneuverStupid;
		}
	} while (choice == -1);

	return choice;
}

// Returns the index of maneuver p_id in p_table, or -1.
// FUNCTION: MW2 0x100140e4
// FUNCTION: MW2GBL 0x1002a206
// FUNCTION: MW2PREMERCS 0x1004c59d
// FUNCTION: MW2MATROX 0x10019cd8
// FUNCTION: MW23DFX 0x1001f260
// FUNCTION: MW2ATI 0x1001f530
// FUNCTION: MW2S3 0x10019310
// FUNCTION: MW2POWERVR 0x1001e380
MechS16 FindManeuver(ManeuverTable* p_table, MechS16 p_id)
{
	MechS16 i;

	for (i = 0; i < p_table->m_count; i++) {
		if (p_table->m_entries[i].m_list[0] == p_id) {
			return i;
		}
	}

	return -1;
}

// Starts p_player's maneuver (m_maneuver): resets its state and sets it up, with the time it
// ends (m_maneuverEnd).
// FUNCTION: MW2 0x10014149
// FUNCTION: MW2GBL 0x1002a26b
// FUNCTION: MW2PREMERCS 0x1004c602
// FUNCTION: MW2MATROX 0x10019d3d
// FUNCTION: MW23DFX 0x1001f290
// FUNCTION: MW2ATI 0x1001f560
// FUNCTION: MW2S3 0x10019340
// FUNCTION: MW2POWERVR 0x1001e3b0
void StartManeuver(Player* p_player)
{
	p_player->m_ai.m_goal = p_player->m_ai.m_target;
	p_player->m_maneuverTimer = 0;
#ifdef MW2_FLOAT_SCALARS
	p_player->m_lastTargetDistance = 0;
	p_player->m_maneuverParam = p_player->m_maneuverFlag = 0;
#else
	p_player->m_lastTargetDistance = p_player->m_maneuverParam = p_player->m_maneuverFlag = 0;
#endif
	p_player->m_controlsJets = 0;
	p_player->m_maneuverEnd = g_currentClock + 0x235a;
	switch (p_player->m_maneuver) {
	case c_maneuverStupid:
		p_player->m_maneuverEnd = (RandomIntBelow(5) + 8) * 181 + g_currentClock;
		break;
	case c_maneuverBehind:
		p_player->m_maneuverEnd = g_currentClock + 0xe24;
		p_player->m_maneuverFlag = -1;
		break;
	case c_maneuverAsrp:
		p_player->m_maneuverParam = RandomIntBelow(2) ? 1 : -1;
		break;
	case c_maneuverAjmpin:
		p_player->m_steering->m_throttle = 0;
		p_player->m_steering->m_turn = 0;
		p_player->m_controlsJets = 1;
		SetJumpJets(p_player, 1);
		p_player->m_maneuverEnd = g_currentClock + 0x389;
		break;
	case c_maneuverSprint:
		p_player->m_steering->m_turn = 0;
		p_player->m_controlsJets = 1;
		if (!p_player->m_maneuverParam || p_player->m_maneuverParam == 2) {
			p_player->m_steering->m_jumpJetFireLeft = 1;
		}
		else {
			p_player->m_steering->m_jumpJetFireForward = 1;
		}

		SetJumpJets(p_player, 1);
		p_player->m_maneuverEnd = g_currentClock + 0x16a;
		break;
	case c_maneuverAdfa:
		GetClosingRate(p_player);
		p_player->m_controlsJets = 1;
		break;
	case c_maneuverWbackp:
		p_player->m_maneuverEnd = (RandomIntBelow(11) + 10) * 181 + g_currentClock;
		p_player->m_steering->m_reverse = 1;
		break;
	case c_maneuverWchick:
		if (p_player->m_targetInfo.m_distance < 4000) {
			PlaceOffsetNav(p_player, p_player->m_index | 0x200, RandomIntBelow(2) ? 4 : 12, 10000);
		}
		else {
			PlaceOffsetNav(p_player, p_player->m_index | 0x200, RandomIntBelow(2) ? 3 : 15, 10000);
		}
		break;
	case c_maneuverWpeek:
		p_player->m_maneuverParam = 0;
		p_player->m_steering->m_turn = 0;
		p_player->m_controlsJets = 1;
		break;
	case c_maneuverAvoid:
		if (!p_player->m_mech->m_collisionTicks || p_player->m_lastManeuver != c_maneuverAvoid ||
			p_player->m_collidedWith != -1) {
			p_player->m_steering->m_reverse = 1;
			p_player->m_maneuverEnd = g_currentClock + 0x5a8;
		}
		else {
			p_player->m_maneuverEnd = g_currentClock + 0x2d4;
		}
		break;
	case c_maneuverCircle:
		p_player->m_maneuverEnd = g_currentClock + 0x46b4;
		PlacePatrolNavs(p_player);
		break;
#ifdef MW2_PONG_MANEUVER
	case c_maneuverPong:
		p_player->m_maneuverEnd = g_currentClock + 0x46b4;
		break;
#endif
	default:
		break;
	}
}

// Ends p_player's maneuver (m_maneuver): undoes what it set up, records it as the previous one
// and makes the goal the target again.
// FUNCTION: MW2 0x1001450e
// FUNCTION: MW2GBL 0x1002a630
// FUNCTION: MW2PREMERCS 0x1004c9e3
// FUNCTION: MW2MATROX 0x1001a106
// FUNCTION: MW23DFX 0x1001f500
// FUNCTION: MW2ATI 0x1001f7d0
// FUNCTION: MW2S3 0x100195b0
// FUNCTION: MW2POWERVR 0x1001e620
void EndManeuver(Player* p_player)
{
	switch (p_player->m_maneuver) {
	case c_maneuverBehind:
		ReleaseNavPoints(p_player);
		if (p_player->m_ai.m_goal & 0x200) {
			g_players[p_player->m_ai.m_goal & 0xff]->m_placesTaken[p_player->m_maneuverParam / 2]--;
		}
		break;
	case c_maneuverAjmpin:
		SetJumpJets(p_player, 0);
		break;
	case c_maneuverSprint:
		p_player->m_steering->m_jumpJetFireForward = 0;
		p_player->m_steering->m_jumpJetFireBackward = 0;
		p_player->m_steering->m_jumpJetFireLeft = 0;
		p_player->m_steering->m_jumpJetFireRight = 0;
		SetJumpJets(p_player, 0);
		break;
	case c_maneuverAdfa:
		SetJumpJets(p_player, 0);
		p_player->m_steering->m_jumpJetFireForward = 0;
		p_player->m_steering->m_jumpJetFireBackward = 0;
		break;
	case c_maneuverWbackp:
	case c_maneuverAvoid:
		p_player->m_steering->m_reverse = 0;
		break;
	case c_maneuverWchick:
		ReleaseNavPoints(p_player);
		break;
	case c_maneuverWpeek:
		SetJumpJets(p_player, 0);
		break;
	case c_maneuverCircle:
		ReleaseNavPoints(p_player);
		break;
	case c_maneuverAchick:
	case c_maneuverAsrp:
	case c_maneuverKama:
		break;
	}

	SetJumpJets(p_player, 0);
	p_player->m_lastManeuver = p_player->m_maneuver;
	p_player->m_maneuver = -1;
	p_player->m_maneuverEnd = p_player->m_maneuverTimer = 0;
	p_player->m_ai.m_target = p_player->m_ai.m_goal;
	p_player->m_maneuverParam = p_player->m_maneuverFlag = 0;
	SetTarget(p_player, p_player->m_ai.m_goal);
}

// Places a nav point for p_player where GetOffsetPoint puts it, and makes it the player's target.
// FUNCTION: MW2 0x10014723
// FUNCTION: MW2GBL 0x1002a845
// FUNCTION: MW2PREMERCS 0x1004cbf8
// FUNCTION: MW2MATROX 0x1001a31b
// FUNCTION: MW23DFX 0x1001f630
// FUNCTION: MW2ATI 0x1001f900
// FUNCTION: MW2S3 0x100196e0
// FUNCTION: MW2POWERVR 0x1001e750
#ifdef MW2_FLOAT_SCALARS
void PlaceOffsetNav(Player* p_player, MechU32 p_target, MechS16 p_direction, MechFloat p_distance)
#else
void PlaceOffsetNav(Player* p_player, MechU32 p_target, MechS16 p_direction, MechS16 p_distance)
#endif
{
	MechScalar z;
	MechScalar y;
	MechScalar x;
	MechS32 nav;

	GetOffsetPoint(p_target, p_direction, &x, &z, &y, p_distance);
	nav = AddNavPoint(p_player->m_index, x, y, z);
	if (nav != -1) {
		g_navTable[nav].m_flags |= 1;
		g_navTable[nav].m_owner = p_player->m_index | 0x200;
		AdvanceNavTarget(p_player, 0x100);
	}
}

// Finds the point p_distance units out in direction p_direction (of g_probeDirections's 16) from
// target p_target, a player (0x200) or a game thing (0x400), in world coordinates; for a player
// *p_y takes its heading. A game thing without an object is offset from its position.
// The empty else arms give the original's jmp to the next statement after each offset.
// FUNCTION: MW2 0x100147d0
// FUNCTION: MW2GBL 0x1002a8f2
// FUNCTION: MW2PREMERCS 0x1004cca5
// FUNCTION: MW2MATROX 0x1001a3c8
// FUNCTION: MW23DFX 0x1001f6b0
// FUNCTION: MW2ATI 0x1001f980
// FUNCTION: MW2S3 0x10019760
// FUNCTION: MW2POWERVR 0x1001e7d0
#ifdef MW2_FLOAT_SCALARS
void GetOffsetPoint(
	MechU32 p_target,
	MechS16 p_direction,
	MechScalar* p_x,
	MechScalar* p_z,
	MechScalar* p_y,
	MechFloat p_distance
)
#else
void GetOffsetPoint(MechU32 p_target, MechS16 p_direction, MechS32* p_x, MechS32* p_z, MechS32* p_y, MechS16 p_distance)
#endif
{
	MechU32 index;
	MechS32 thing;
	Matrix* matrix;
	struct SceneObject* obj;
	MechScalar y;
#ifdef MW2_FLOAT_SCALARS
	MechScalar divisor;
#endif

	y = 0;
	index = p_target & 0xff;
	switch (p_target & 0xf00) {
	case 0x200:
		*p_y = g_players[index]->m_heading;
		obj = g_players[index]->m_obj;
		break;
	case 0x400:
		thing = g_gameThings[index].m_staticObject;
		obj = GetStaticSceneObject(thing);
		if (!obj) {
			GetStaticObjectPosition(thing, p_x, p_y, p_z);
			*p_y = 0;
#ifdef MW2_FLOAT_SCALARS
			divisor = g_probeDirections[p_direction].m_x;
			*p_x += (MechFloat) (divisor == 0 ? 0 : PROBE_DIVIDE(p_distance, divisor));
			divisor = g_probeDirections[p_direction].m_y;
			*p_z += (MechFloat) (divisor == 0 ? 0 : PROBE_DIVIDE(p_distance, divisor));
#else
			if (g_probeDirections[p_direction].m_x) {
				*p_x += p_distance / g_probeDirections[p_direction].m_x;
			}
			else {
			}

			if (g_probeDirections[p_direction].m_y) {
				*p_z += p_distance / g_probeDirections[p_direction].m_y;
			}
			else {
			}
#endif

			return;
		}
		break;
	default:
		break;
	}

#ifdef MW2_FLOAT_SCALARS
	divisor = g_probeDirections[p_direction].m_x;
	*p_x = (MechFloat) (divisor == 0 ? 0 : PROBE_DIVIDE(p_distance, divisor));
	divisor = g_probeDirections[p_direction].m_y;
	*p_z = (MechFloat) (divisor == 0 ? 0 : PROBE_DIVIDE(p_distance, divisor));
#else
	if (g_probeDirections[p_direction].m_x) {
		*p_x = p_distance / g_probeDirections[p_direction].m_x;
	}
	else {
		*p_x = 0;
	}

	if (g_probeDirections[p_direction].m_y) {
		*p_z = p_distance / g_probeDirections[p_direction].m_y;
	}
	else {
		*p_z = 0;
	}
#endif

	matrix = GetObjWorldMatrix(obj);
	TransformPoint(matrix, p_x, &y, p_z);
}

// Whether p_turn (16.16 degrees) is a sharp turn, past 5 degrees either way; a stopped player
// then creeps forward.
// FUNCTION: MW2 0x1001498c
// FUNCTION: MW2GBL 0x1002aaae
// FUNCTION: MW2PREMERCS 0x1004ce61
// FUNCTION: MW2MATROX 0x1001a6a8
// FUNCTION: MW23DFX 0x1001f910
// FUNCTION: MW2ATI 0x1001fbe0
// FUNCTION: MW2S3 0x10019960
// FUNCTION: MW2POWERVR 0x1001ea30
MechS32 IsSharpTurn(Player* p_player, MechScalar p_turn)
{
	MechS32 sharp;

	sharp = 0;
#ifdef MW2_FLOAT_SCALARS
	if ((MechFloat) fabs(p_turn) > 5.0f) {
		sharp = 1;
		if (!p_player->m_steering->m_throttle) {
			p_player->m_steering->m_throttle = 0.0015625f;
		}
	}
#else
	if (p_turn > 0x50000 || p_turn < -0x50000) {
		sharp = 1;
		if (!p_player->m_steering->m_throttle) {
			p_player->m_steering->m_throttle = 0x66;
		}
	}
#endif

	return sharp;
}

// Steers p_player at p_target and closes to 15000, asking for c_maneuverAvoid within 4500.
// FUNCTION: MW2 0x100149e7
// FUNCTION: MW2GBL 0x1002ab09
// FUNCTION: MW2PREMERCS 0x1004cebc
// FUNCTION: MW2MATROX 0x1001a709
// FUNCTION: MW23DFX 0x1001f950
// FUNCTION: MW2ATI 0x1001fc20
// FUNCTION: MW2S3 0x100199a0
// FUNCTION: MW2POWERVR 0x1001ea70
void ManeuverStupid(Player* p_player, MechS16 p_target)
{
#ifndef MW2_FLOAT_SCALARS
	MechS32 range;
#endif
	MechScalar heading;

	SetTarget(p_player, p_target);
	if (!AvoidObstacles(p_player)) {
#ifdef MW2_FLOAT_SCALARS
		p_player->m_steering->m_throttle = GetApproachThrottle(p_player, 15000);
#else
#ifdef MW2_PILOT_SKILLS
		range = p_player->m_range;
#else
		range = 15000;
#endif
		p_player->m_steering->m_throttle = GetApproachThrottle(p_player, range);
#endif
		heading = SteerToTarget(p_player);
		IsSharpTurn(p_player, heading);
	}
	else {
		heading = GetTargetBearing(p_player);
	}

#if defined(MW2_PILOT_SKILLS)
	// The early Mercenaries build's avoids within the pilot's range, 4500 at most.
	if ((p_player->m_range < 4500 ? p_player->m_range : 4500) > p_player->m_targetInfo.m_distance) {
		p_player->m_nextManeuver = c_maneuverAvoid;
	}
#elif defined(MW2_STATIC_MANEUVER_TABLES)
	if (p_player->m_range <= 15000) {
		if (p_player->m_targetInfo.m_distance < 4500) {
			p_player->m_nextManeuver = c_maneuverAvoid;
		}
	}
	else if (p_player->m_targetInfo.m_distance < p_player->m_range) {
		p_player->m_nextManeuver = c_maneuverAvoid;
	}
#else
	if (p_player->m_targetInfo.m_distance < 4500) {
		p_player->m_nextManeuver = c_maneuverAvoid;
	}
#endif

	RunAIWeapons(p_player, heading);
	JumpToTurn(p_player);
}

// Turns p_player toward its goal and closes on its target; once stopped and turned more than 5
// degrees away, turns in place (IsSharpTurn) until the target is more than 4500 away.
// FUNCTION: MW2 0x10014aa8
// FUNCTION: MW2GBL 0x1002ac07
// FUNCTION: MW2PREMERCS 0x1004cf97
// FUNCTION: MW2MATROX 0x1001a7cb
// FUNCTION: MW23DFX 0x1001f9d0
// FUNCTION: MW2ATI 0x1001fca0
// FUNCTION: MW2S3 0x10019a20
// FUNCTION: MW2POWERVR 0x1001eaf0
void ManeuverBehind(Player* p_player, MechS16 p_target)
{
	MechScalar heading;

	SetTarget(p_player, p_player->m_ai.m_goal);
	heading = GetTargetBearing(p_player);
	RunAIWeapons(p_player, heading);
	if (!p_player->m_maneuverFlag) {
		SetTarget(p_player, p_player->m_ai.m_target);
		if (!AvoidObstacles(p_player)) {
			SteerToTarget(p_player);
			p_player->m_steering->m_throttle = GetApproachThrottle(p_player, 4000);
		}

#ifdef MW2_FLOAT_SCALARS
		if ((MechFloat) fabs(p_player->m_steering->m_throttle) < 1e-7f && fabs(heading) > 5.0) {
#else
		if (!p_player->m_steering->m_throttle && abs(heading) > 0x50000) {
#endif
			p_player->m_maneuverFlag = 1;
		}

		JumpToTurn(p_player);
	}

	if (p_player->m_maneuverFlag == 1) {
		if (AvoidObstacles(p_player)) {
			heading = GetTargetBearing(p_player);
		}
		else {
			heading = SteerToTarget(p_player);
		}

		if (!IsSharpTurn(p_player, heading)) {
			p_player->m_steering->m_throttle = 0;
		}
		else {
			JumpToTurn(p_player);
		}

		SetTarget(p_player, p_player->m_ai.m_target);
		if (p_player->m_targetInfo.m_distance > 4500) {
			p_player->m_maneuverFlag = 0;
		}
	}
}

// Closes on p_target. Whether it is within 8000, or more when closing fast (GetClosingRate, per
// 500000).
// FUNCTION: MW2 0x10014c3d
// FUNCTION: MW2GBL 0x1002ada0
// FUNCTION: MW2PREMERCS 0x1004d130
// FUNCTION: MW2MATROX 0x1001a978
// FUNCTION: MW23DFX 0x1001faf0
// FUNCTION: MW2ATI 0x1001fdc0
// FUNCTION: MW2S3 0x10019b40
// FUNCTION: MW2POWERVR 0x1001ec10
MechS32 ManeuverAchick(Player* p_player, MechS16 p_target)
{
#ifdef MW2_FLOAT_SCALARS
	MechFloat scale;
#else
	MechDouble scale;
#endif
	MechScalar heading;
	MechS32 result;

	result = FALSE;
	SetTarget(p_player, p_target);
	if (!AvoidObstacles(p_player)) {
		heading = SteerToTarget(p_player);
		p_player->m_steering->m_throttle = GetApproachThrottle(p_player, 5500);
	}
	else {
		heading = GetTargetBearing(p_player);
	}

	RunAIWeapons(p_player, heading);
#ifdef MW2_FLOAT_SCALARS
	scale = GetClosingRate(p_player) / 7.7f;
	if (scale < 1) {
		scale = 1;
	}

	if (p_player->m_targetInfo.m_distance <= scale * 8000) {
		result = TRUE;
	}
#else
	scale = FixedDiv16(GetClosingRate(p_player) << 16, 500000) / 65536.0;
	if (scale < 1.0) {
		scale = 1.0;
	}

	if (p_player->m_targetInfo.m_distance <= scale * 8000.0) {
		result = TRUE;
	}
#endif

	JumpToTurn(p_player);
	return result;
}

// Runs at p_target, even when the shape AvoidObstacles steers around is the target's own, and
// self-destructs within 2000 of it. Whether it did.
// FUNCTION: MW2 0x10014d4e
// FUNCTION: MW2GBL 0x1002aeb1
// FUNCTION: MW2PREMERCS 0x1004d241
// FUNCTION: MW2MATROX 0x1001aa79
// FUNCTION: MW23DFX 0x1001fb90
// FUNCTION: MW2ATI 0x1001fe60
// FUNCTION: MW2S3 0x10019be0
// FUNCTION: MW2POWERVR 0x1001ecb0
MechS32 ManeuverKama(Player* p_player, MechS16 p_target)
{
	MechS32 result;

	result = FALSE;
	SetTarget(p_player, p_target);
	if (!AvoidObstacles(p_player) || GetTargetShape(p_target) == p_player->m_avoidShape) {
		SteerToTarget(p_player);
		p_player->m_steering->m_throttle = GetApproachThrottle(p_player, 0);
	}

	if (p_player->m_targetInfo.m_range <= 2000) {
		p_player->m_steering->m_selfDestruct = 1;
		result = TRUE;
	}

	return result;
}

// Backs p_player away from p_target at full throttle, facing it. Whether its mech collides.
// FUNCTION: MW2 0x10014df1
// FUNCTION: MW2GBL 0x1002af54
// FUNCTION: MW2PREMERCS 0x1004d2e4
// FUNCTION: MW2MATROX 0x1001ab25
// FUNCTION: MW23DFX 0x1001fc00
// FUNCTION: MW2ATI 0x1001fed0
// FUNCTION: MW2S3 0x10019c50
// FUNCTION: MW2POWERVR 0x1001ed20
MechS32 ManeuverWbackp(Player* p_player, MechS16 p_target)
{
	MechScalar heading;
	MechS32 result;

	SetTarget(p_player, p_target);
	heading = SteerToTarget(p_player);
	RunAIWeapons(p_player, heading);
	result = p_player->m_mech->m_collisionTicks;
	p_player->m_steering->m_throttle = FIXED_RAW(0x400);
	JumpToTurn(p_player);
	return result;
}

// Turns p_player toward its goal and closes on its target. Whether it is within 3000.
// FUNCTION: MW2 0x10014e5e
// FUNCTION: MW2GBL 0x1002afc1
// FUNCTION: MW2PREMERCS 0x1004d351
// FUNCTION: MW2MATROX 0x1001ab92
// FUNCTION: MW23DFX 0x1001fc40
// FUNCTION: MW2ATI 0x1001ff10
// FUNCTION: MW2S3 0x10019c90
// FUNCTION: MW2POWERVR 0x1001ed60
MechS32 ManeuverWchick(Player* p_player, MechS16 p_target)
{
	MechScalar heading;

	// The 3Dfx edition keeps edx, where the parameter arrives, untouched until it is needed: the
	// parameter is referenced.
	(void) p_target;
	SetTarget(p_player, p_player->m_ai.m_goal);
	heading = GetTargetBearing(p_player);
	RunAIWeapons(p_player, heading);
	SetTarget(p_player, p_player->m_ai.m_target);
	if (!AvoidObstacles(p_player)) {
		p_player->m_steering->m_throttle = GetApproachThrottle(p_player, 3000);
		SteerToTarget(p_player);
	}

	JumpToTurn(p_player);
	return p_player->m_targetInfo.m_distance <= 3000;
}

// Turns p_player toward p_target and runs an attack in three steps (m_maneuverParam): steer at it
// while it can fire and has a line to it, then for a second, then BrakeFall. Whether that ended.
// FUNCTION: MW2 0x10014f23
// FUNCTION: MW2GBL 0x1002b086
// FUNCTION: MW2PREMERCS 0x1004d416
// FUNCTION: MW2MATROX 0x1001ac60
// FUNCTION: MW23DFX 0x1001fcc0
// FUNCTION: MW2ATI 0x1001ff90
// FUNCTION: MW2S3 0x10019d10
// FUNCTION: MW2POWERVR 0x1001ede0
MechS32 ManeuverWpeek(Player* p_player, MechS16 p_target)
{
	MechScalar heading;
	MechS32 result;

	result = FALSE;
	SetTarget(p_player, p_target);
	heading = GetTargetBearing(p_player);
	RunAIWeapons(p_player, heading);
	switch (p_player->m_maneuverParam) {
	case 0:
		if (CanJump(p_player, 40) && IsBelowHiddenTarget(p_player)) {
			SetJumpJets(p_player, 1);
		}
		else {
			SetJumpJets(p_player, 0);
			p_player->m_maneuverParam = 1;
			if (CanJump(p_player, 20) && !RandomIntBelow(4)) {
				p_player->m_nextManeuver = c_maneuverAdfa;
			}

			p_player->m_maneuverTimer = g_currentClock + 181;
		}
		break;
	case 1:
		if (p_player->m_maneuverTimer < g_currentClock) {
			p_player->m_maneuverParam = 2;
			SetJumpJets(p_player, 0);
		}
		else {
			SetJumpJets(p_player, 1);
		}

		SteerToTarget(p_player);
		break;
	case 2:
		if (BrakeFall(p_player)) {
			result = TRUE;
		}
		break;
	}

	return result;
}

// Turns p_player toward p_target. Whether the player is at least 2000 above it.
// FUNCTION: MW2 0x100150c1
// FUNCTION: MW2GBL 0x1002b224
// FUNCTION: MW2PREMERCS 0x1004d5b4
// FUNCTION: MW2MATROX 0x1001ae00
// FUNCTION: MW23DFX 0x1001fdd0
// FUNCTION: MW2ATI 0x100200a0
// FUNCTION: MW2S3 0x10019e20
// FUNCTION: MW2POWERVR 0x1001eef0
MechS32 ManeuverAjmpin(Player* p_player, MechS16 p_target)
{
	MechScalar heading;

	SetTarget(p_player, p_target);
	heading = GetTargetBearing(p_player);
	RunAIWeapons(p_player, heading);
	if (p_player->m_position.m_y >= p_player->m_targetInfo.m_position.m_y + 2000) {
		return 1;
	}
	else {
		return 0;
	}
}

// Turns p_player toward p_target.
// FUNCTION: MW2 0x1001512e
// FUNCTION: MW2GBL 0x1002b291
// FUNCTION: MW2PREMERCS 0x1004d621
// FUNCTION: MW2MATROX 0x1001ae73
// FUNCTION: MW23DFX 0x1001fe10
// FUNCTION: MW2ATI 0x100200e0
// FUNCTION: MW2S3 0x10019e60
// FUNCTION: MW2POWERVR 0x1001ef30
MechS32 ManeuverSprint(Player* p_player, MechS16 p_target)
{
	MechScalar heading;

	SetTarget(p_player, p_target);
	heading = GetTargetBearing(p_player);
	RunAIWeapons(p_player, heading);
	return 0;
}

// Turns p_player toward p_target and jumps at it while more than 1000 away, firing the jets
// forward or backward by how fast it closes; closer in, it cuts them, counting the ticks it was
// still jumping (m_maneuverParam; it stops at 2). Whether it is done: on the ground, colliding, or unable to
// jump on.
// FUNCTION: MW2 0x10015172
// FUNCTION: MW2GBL 0x1002b2d5
// FUNCTION: MW2PREMERCS 0x1004d665
// FUNCTION: MW2MATROX 0x1001aeb7
// FUNCTION: MW23DFX 0x1001fe30
// FUNCTION: MW2ATI 0x10020100
// FUNCTION: MW2S3 0x10019e80
// FUNCTION: MW2POWERVR 0x1001ef50
MechS32 ManeuverAdfa(Player* p_player, MechS16 p_target)
{
	MechScalar rate;
	MechS32 result;
	MechScalar turn;
	MechS16 side;
	Mech* mech;
	Mech* targetMech;

	SetTarget(p_player, p_target);
	turn = GetTargetBearing(p_player);
	RunAIWeapons(p_player, turn);
	if (p_player->m_onGround || p_player->m_mech->m_collisionTicks) {
		result = TRUE;
	}
	else {
		result = FALSE;
	}

	if (p_player->m_maneuverParam == 2) {
		return result;
	}

#ifdef MW2_FLOAT_SCALARS
	turn = fabs(turn);
#else
	turn = abs(turn);
#endif
	targetMech = g_players[p_target & 0xff]->m_mech;
	mech = p_player->m_mech;
	if (turn > mech->m_maxTorsoTwist && turn < mech->m_maxTorsoTwist * 3) {
		side = 1;
	}
	else {
		side = 0;
	}

	if (p_player->m_targetInfo.m_distance > 1000) {
		rate = GetClosingRate(p_player);
#ifdef MW2_FLOAT_SCALARS
		if (rate > (p_player->m_targetInfo.m_distance <= 6000 ? 9.0f : 36.0f)) {
#else
		if (rate > (p_player->m_targetInfo.m_distance <= 6000 ? 9 : 36)) {
#endif
			SetJumpDirection(p_player, side);
		}
		else {
			SetJumpDirection(p_player, !side);
		}

		SetJumpJets(p_player, 1);
		if (!CanJump(p_player, 40)) {
			result = TRUE;
		}
	}
	else {
		if (p_player->m_steering->m_jumpJetEnabled) {
			p_player->m_maneuverParam++;
		}

		SetJumpJets(p_player, 0);
		p_player->m_steering->m_jumpJetFireForward = 0;
		p_player->m_steering->m_jumpJetFireBackward = 0;
	}

	return result;
}

// Drives p_player at full throttle (backwards while StartManeuver set m_reverse), steering
// towards p_target.
// FUNCTION: MW2 0x10015342
// FUNCTION: MW2GBL 0x1002b4a9
// FUNCTION: MW2PREMERCS 0x1004d839
// FUNCTION: MW2MATROX 0x1001b0b1
// FUNCTION: MW23DFX 0x1001ff70
// FUNCTION: MW2ATI 0x10020240
// FUNCTION: MW2S3 0x10019fc0
// FUNCTION: MW2POWERVR 0x1001f090
void ManeuverAvoid(Player* p_player, MechS16 p_target)
{
	MechScalar heading;

	SetTarget(p_player, p_target);
	if (!p_player->m_steering->m_reverse) {
		if (!AvoidObstacles(p_player)) {
			heading = SteerToTarget(p_player);
		}
		else {
			heading = GetTargetBearing(p_player);
		}
	}
	else {
		heading = SteerToTarget(p_player);
	}

	RunAIWeapons(p_player, heading);
	p_player->m_steering->m_throttle = FIXED_RAW(0x400);
	JumpToTurn(p_player);
}

// Turns p_player toward its goal and closes on its target, giving up the goal (ReleaseNavPoints,
// PlacePatrolNavs) now and then while far from the target, and handing the target to AdvanceNavTarget
// within 3000.
// FUNCTION: MW2 0x100153e6
// FUNCTION: MW2GBL 0x1002b54d
// FUNCTION: MW2PREMERCS 0x1004d8dd
// FUNCTION: MW2MATROX 0x1001b155
// FUNCTION: MW23DFX 0x1001ffd0
// FUNCTION: MW2ATI 0x100202a0
// FUNCTION: MW2S3 0x1001a020
// FUNCTION: MW2POWERVR 0x1001f0f0
MechS32 ManeuverCircle(Player* p_player, MechS16 p_target)
{
	MechScalar heading;
	MechS32 result;

	// The 3Dfx edition keeps edx, where the parameter arrives, untouched until it is needed: the
	// parameter is referenced.
	(void) p_target;
	result = 0;
	SetTarget(p_player, p_player->m_ai.m_goal);
	if (p_player->m_maneuverTimer < g_currentClock) {
		if (p_player->m_targetInfo.m_distance > 15000.0) {
			ReleaseNavPoints(p_player);
			PlacePatrolNavs(p_player);
		}

		p_player->m_maneuverTimer = g_currentClock + 0x5a8;
	}

	heading = GetTargetBearing(p_player);
	RunAIWeapons(p_player, heading);
	SetTarget(p_player, p_player->m_ai.m_target);
	if (!AvoidObstacles(p_player)) {
		p_player->m_steering->m_throttle = GetApproachThrottle(p_player, 3000);
		SteerToTarget(p_player);
	}

	JumpToTurn(p_player);
	if (p_player->m_targetInfo.m_distance <= 3000) {
		AdvanceNavTarget(p_player, p_player->m_ai.m_target);
	}

	return result;
}

#ifdef MW2_PONG_MANEUVER
// The early Mercenaries build's maneuver 13 (player type 8's table): ManeuverCircle's, without giving up
// the goal.
// FUNCTION: MW2PREMERCS 0x1004da17
MechS32 ManeuverPong(Player* p_player, MechS16 p_target)
{
	MechScalar heading;
	MechS32 result;

	result = 0;
	SetTarget(p_player, p_player->m_ai.m_goal);
	heading = GetTargetBearing(p_player);
	RunAIWeapons(p_player, heading);
	SetTarget(p_player, p_player->m_ai.m_target);
	if (!AvoidObstacles(p_player)) {
		p_player->m_steering->m_throttle = GetApproachThrottle(p_player, 3000);
		SteerToTarget(p_player);
	}

	JumpToTurn(p_player);
	if (p_player->m_targetInfo.m_distance <= 3000) {
		AdvanceNavTarget(p_player, p_player->m_ai.m_target);
	}

	return result;
}
#endif

// Whether p_player, targeting a player it has no clear line to, is more than 800 below it, with
// jump jets (its jump fuel not negative).
// FUNCTION: MW2 0x10015520
// FUNCTION: MW2GBL 0x1002b687
// FUNCTION: MW2PREMERCS 0x1004daf1
// FUNCTION: MW2MATROX 0x1001b292
// FUNCTION: MW23DFX 0x10020090
// FUNCTION: MW2ATI 0x10020360
// FUNCTION: MW2S3 0x1001a0e0
// FUNCTION: MW2POWERVR 0x1001f1b0
MechS32 IsBelowHiddenTarget(Player* p_player)
{
	MechS16 index;
	MechS32 below;

	below = 0;
	index = p_player->m_targetInfo.m_target & 0xff;
	switch (p_player->m_targetInfo.m_target & 0xf00) {
	default:
		break;
	case 0x200:
		if (!HasLineToTarget(p_player, p_player->m_position.m_y)) {
			if (p_player->m_targetInfo.m_position.m_y - 800 > p_player->m_position.m_y &&
				p_player->m_mech->m_jumpFuel >= 0) {
				below = 1;
			}
			else {
				below = 0;
			}
		}
		break;
	}

	return below;
}

// Near the ground, fires the player's jump jets while its mech falls faster than 85% of the fall
// damage speed and clears it once it is slower than 75%, and logs a fall faster than that speed.
// Returns whether the player is on the ground.
// FUNCTION: MW2 0x100155e1
// FUNCTION: MW2GBL 0x1002b748
// FUNCTION: MW2PREMERCS 0x1004dbb2
// FUNCTION: MW2MATROX 0x1001b359
// FUNCTION: MW23DFX 0x100200f0
// FUNCTION: MW2ATI 0x100203c0
// FUNCTION: MW2S3 0x1001a140
// FUNCTION: MW2POWERVR 0x1001f210
MechS32 BrakeFall(Player* p_player)
{
	MechS16 value;
	Mech* mech;

	mech = p_player->m_mech;
	if (mech->m_jumpFuel < 0 || !mech->m_jumpThrust) {
		return p_player->m_onGround;
	}

	value = p_player->m_steering->m_jumpJetEnabled;
	if (p_player->m_position.m_y < 20000) {
		if (mech->m_velocityY < FIXED_RAW(-0x102762) * 0.85) {
			value = 1;
		}
		else if (mech->m_velocityY > FIXED_RAW(-0x102762) * 0.75) {
			value = 0;
		}
	}

	SetJumpJets(p_player, value);
	if (mech->m_velocityY < FIXED_RAW(-0x102762)) {
		MechChar line[80];

		sprintf(
			line,
			"%6ld : %2d Mech %2d has exceded fall damage speed.\n",
			g_currentClock,
			p_player->m_team,
			p_player->m_index
		);
		WriteToMw2Log(line);
	}

	return p_player->m_onGround;
}

// Fires (p_value set) or cuts p_player's jump jets.
// FUNCTION: MW2 0x100156f2
// FUNCTION: MW2GBL 0x1002b859
// FUNCTION: MW2PREMERCS 0x1004dcc3
// FUNCTION: MW2MATROX 0x1001b476
// FUNCTION: MW23DFX 0x100201b0
// FUNCTION: MW2ATI 0x10020480
// FUNCTION: MW2S3 0x1001a200
// FUNCTION: MW2POWERVR 0x1001f2d0
void SetJumpJets(Player* p_player, MechS8 p_value)
{
	p_player->m_steering->m_jumpJetEnabled = p_value;
}

// Steers p_player's mech around what lies ahead: casts up to four probe rays (BuildProbeRay) on
// the avoiding side m_avoidSide, as long as the mech's speed (m_probeScale), and turns away from what
// they hit, slowing down if the first one hits. Returns whether it steered. Between checks (every
// 10 ticks for the local player, 90 or 181 for others) it returns whether it is avoiding a shape.
// FUNCTION: MW2 0x10015709
// FUNCTION: MW2GBL 0x1002b870
// FUNCTION: MW2PREMERCS 0x1004dcda
// FUNCTION: MW2MATROX 0x1001b48d
// FUNCTION: MW23DFX 0x100201c0
// FUNCTION: MW2ATI 0x10020490
// FUNCTION: MW2S3 0x1001a210
// FUNCTION: MW2POWERVR 0x1001f2e0
MechS32 AvoidObstacles(Player* p_player)
{
#ifdef MW2_FLOAT_SCALARS
	MechScalar length;
	Shape* hit;
	Ray ray;
	Mech* mech;
	MechS16 i;
	MechScalar turn;
	MechScalar throttle;

	turn = 0;
	mech = p_player->m_mech;
	if (!mech->m_topSpeed || (!p_player->m_avoidSide && !p_player->m_steering->m_throttle) ||
		p_player->m_steering->m_reverse) {
		return FALSE;
	}

	if (p_player->m_nextAvoidCheck > g_currentClock) {
		return p_player->m_avoidShape ? TRUE : FALSE;
	}

	if (!p_player->m_avoidSide) {
		length = ApproximateVectorLength(mech->m_velocityX, 0, mech->m_velocityZ);
		p_player->m_probeScale = length / 7.7f;
		if (p_player->m_type != c_playerTypeMech) {
			p_player->m_probeScale /= 2;
		}

		if (p_player->m_probeScale < 0.3f) {
			p_player->m_probeScale = 0.3f;
		}
	}

	for (i = 0; i < 4; i++) {
		BuildProbeRay(p_player, &ray, p_player->m_avoidSide, i, p_player->m_probeScale * 5000, 0);
		if (TestSegmentCollision(&ray, &hit, p_player->m_index)) {
			if (IsStandableShape(hit)) {
				break;
			}

			if (!p_player->m_avoidSide) {
				p_player->m_avoidSide = GetAvoidSide(
					p_player,
					hit,
					p_player->m_position.m_x,
					p_player->m_position.m_y,
					p_player->m_position.m_z
				);
				p_player->m_avoidShape = hit;
			}

			turn += p_player->m_avoidSide * 819.2f / 4;
		}
		else {
			if (i == 0 && (MechFloat) fabs(GetTargetBearing(p_player)) <= 1.0f) {
				p_player->m_avoidShape = NULL;
				p_player->m_avoidSide = 0;
			}

			if (i == 0 && p_player->m_avoidSide) {
				BuildProbeRay(p_player, &ray, -p_player->m_avoidSide, 1, p_player->m_probeScale * 5000, 1);
				if (TestSegmentCollision(&ray, &hit, p_player->m_index)) {
					if (IsStandableShape(hit)) {
						break;
					}

					turn += p_player->m_avoidSide * 409.6f;
				}
			}

			break;
		}
	}

	if (turn) {
		turn = ClampMagnitude(turn, 819.2f);
		p_player->m_steering->m_turn = turn;
		// The local player's throttle is a float in m_maneuverParam.
		throttle = p_player->m_index == g_localPlayerId ? *(MechScalar*) &p_player->m_maneuverParam : 0.015625f;
		p_player->m_steering->m_throttle = (MechFloat) (i == 0 ? throttle : 0.00390625f);
		if (p_player->m_type == c_playerTypeWanderer) {
			p_player->m_steering->m_throttle = 0;
			p_player->m_steering->m_turn = 0;
		}
	}

	if (p_player->m_index == g_localPlayerId) {
		p_player->m_nextAvoidCheck = g_currentClock + 10;
	}
	else {
		p_player->m_nextAvoidCheck = g_currentClock + (p_player->m_avoidShape ? 90 : 181);
	}

	return turn ? TRUE : FALSE;
#else
	MechS32 length;
	Shape* hit;
	Ray ray;
	Mech* mech;
	MechS16 i;
	MechS32 turn;
	MechS32 throttle;

	turn = 0;
	mech = p_player->m_mech;
	if (!mech->m_topSpeed || (!p_player->m_avoidSide && !p_player->m_steering->m_throttle) ||
		p_player->m_steering->m_reverse) {
		return FALSE;
	}

	if (p_player->m_nextAvoidCheck > g_currentClock) {
		return p_player->m_avoidShape ? TRUE : FALSE;
	}

	if (!p_player->m_avoidSide) {
		length = ApproximateVectorLength(mech->m_velocityX, 0, mech->m_velocityZ);
		p_player->m_probeScale = FixedDiv16(length, 0x7a120);
		if (p_player->m_type != c_playerTypeMech) {
			p_player->m_probeScale >>= 1;
		}

		if (p_player->m_probeScale < 0.3 * 0x10000) {
			p_player->m_probeScale = 0x4ccc;
		}
	}

	for (i = 0; i < 4; i++) {
		BuildProbeRay(
			p_player,
			&ray,
			p_player->m_avoidSide,
			i,
			FixedMul16(p_player->m_probeScale, 0x13880000) >> 16,
			0
		);
		if (TestSegmentCollision(&ray, &hit, p_player->m_index)) {
			if (IsStandableShape(hit)) {
				break;
			}

			if (!p_player->m_avoidSide) {
				p_player->m_avoidSide = GetAvoidSide(
					p_player,
					hit,
					p_player->m_position.m_x,
					p_player->m_position.m_y,
					p_player->m_position.m_z
				);
				p_player->m_avoidShape = hit;
			}

			turn += (MechS32) (p_player->m_avoidSide * (0.2 * 0x10000000) / 4);
		}
		else {
			if (i == 0 && abs(GetTargetBearing(p_player)) <= 0x10000) {
				p_player->m_avoidShape = NULL;
				p_player->m_avoidSide = 0;
			}

			if (i == 0 && p_player->m_avoidSide) {
				BuildProbeRay(
					p_player,
					&ray,
					-p_player->m_avoidSide,
					1,
					FixedMul16(p_player->m_probeScale, 0x13880000) >> 16,
					1
				);
				if (TestSegmentCollision(&ray, &hit, p_player->m_index)) {
					if (IsStandableShape(hit)) {
						break;
					}

					turn += (MechS32) (p_player->m_avoidSide * (0.1 * 0x10000000));
				}
			}

			break;
		}
	}

	if (turn) {
		turn = ClampMagnitude(turn, 0x3333333);
		p_player->m_steering->m_turn = turn;
		if (p_player->m_index == g_localPlayerId) {
			throttle = p_player->m_maneuverParam;
		}
		else {
			throttle = 0x400;
		}

		if (i == 0) {
			p_player->m_steering->m_throttle = throttle;
		}
		else {
			p_player->m_steering->m_throttle = 0x100;
		}

		if (p_player->m_type == c_playerTypeWanderer) {
			p_player->m_steering->m_throttle = 0;
			p_player->m_steering->m_turn = 0;
		}
	}

	if (p_player->m_index == g_localPlayerId) {
		p_player->m_nextAvoidCheck = g_currentClock + 10;
	}
	else {
		p_player->m_nextAvoidCheck = g_currentClock + (p_player->m_avoidShape ? 90 : 181);
	}

	return turn ? TRUE : FALSE;
#endif
}

// Whether p_shape is solid ground to stand on: a flat enough face or a shape of type 0x50.
// FUNCTION: MW2 0x10015b40
// FUNCTION: MW2GBL 0x1002bcab
// FUNCTION: MW2PREMERCS 0x1004e115
// FUNCTION: MW2MATROX 0x1001b91f
// FUNCTION: MW23DFX 0x100204b0
// FUNCTION: MW2ATI 0x10020780
// FUNCTION: MW2S3 0x1001a500
// FUNCTION: MW2POWERVR 0x1001f5d0
MechS32 IsStandableShape(Shape* p_shape)
{
#ifdef MW2_FLOAT_SCALARS
	// 0.766 (cos 40 degrees), where 1.1 has 0xc41b.
	if (HasHeightTest(p_shape) && g_segmentNormalY >= 0.766f) {
#else
	if (HasHeightTest(p_shape) && g_segmentNormalY >= 0xc41b) {
#endif
		return 1;
	}

	return (p_shape->m_kind & 0xf0) == 0x50;
}

// Builds a probe ray for p_player in p_ray: p_length along direction p_step (mirrored for a
// negative p_side) in the mech's frame, from its position or, with p_fromEdge, from its side.
// FUNCTION: MW2 0x10015b9f
// FUNCTION: MW2GBL 0x1002bd0a
// FUNCTION: MW2PREMERCS 0x1004e174
// FUNCTION: MW2MATROX 0x1001b985
// FUNCTION: MW23DFX 0x100204e0
// FUNCTION: MW2ATI 0x100207b0
// FUNCTION: MW2S3 0x1001a530
// FUNCTION: MW2POWERVR 0x1001f600
void BuildProbeRay(
	Player* p_player,
	Ray* p_ray,
	MechS32 p_side,
	MechS16 p_step,
	MechScalar p_length,
	MechS32 p_fromEdge
)
{
#ifdef MW2_FLOAT_SCALARS
	Matrix* matrix;
	MechScalar x;
	MechScalar y;
	MechScalar z;
	MechScalar dx;
	Mech* mech;
	MechScalar dz;
	MechS32 index;
	MechScalar dy;

	dy = 0;
	mech = p_player->m_mech;
	matrix = GetObjWorldMatrix(p_player->m_obj);
	index = p_side >= 0 ? p_step : (0x10 - p_step) % 16;
	dx = g_probeDirections[index].m_x;
	if (dx) {
		dx = PROBE_DIVIDE(p_length, dx);
	}

	dz = g_probeDirections[index].m_y;
	if (dz) {
		dz = PROBE_DIVIDE(p_length, dz);
	}

	TransformPoint(matrix, &dx, &dy, &dz);
	if (p_fromEdge) {
		if (p_side >= 0) {
			x = mech->m_radius - 1;
		}
		else {
			x = -mech->m_radius + 1;
		}

		z = 0;
		TransformPoint(matrix, &x, &dy, &z);
		y = p_player->m_position.m_y;
	}
	else {
		y = p_player->m_position.m_y;
		x = p_player->m_position.m_x;
		z = p_player->m_position.m_z;
	}

	BuildRayFromSegment(p_ray, x, y, z, dx, y, dz);
#else
	Matrix* matrix;
	MechS32 x;
	MechS32 y;
	MechS32 dx;
	MechS32 z;
	MechS32 dz;
	MechS32 dy;
	Mech* mech;

	dy = 0;
	mech = p_player->m_mech;
	matrix = GetObjWorldMatrix(p_player->m_obj);
	dx = g_probeDirections[p_side >= 0 ? p_step : (0x10 - p_step) % 16].m_x;
	dz = g_probeDirections[p_side >= 0 ? p_step : (0x10 - p_step) % 16].m_y;
	if (dx) {
		dx = p_length / dx;
	}

	if (dz) {
		dz = p_length / dz;
	}

	TransformPoint(matrix, &dx, &dy, &dz);
	if (p_fromEdge) {
		if (p_side >= 0) {
			x = mech->m_radius - 1;
		}
		else {
			x = -mech->m_radius + 1;
		}

		z = 0;
		TransformPoint(matrix, &x, &dy, &z);
		y = p_player->m_position.m_y;
	}
	else {
		y = p_player->m_position.m_y;
		x = p_player->m_position.m_x;
		z = p_player->m_position.m_z;
	}

	BuildRayFromSegment(p_ray, x, y, z, dx, y, dz);
#ifdef MW2_LONG_PROBES_FLOAT
	if (ApproximateVectorLength(dx - x, 0, dz - z) > 3000) {
		BuildRayFloat(p_ray);
	}
	else {
		BuildRayFixed(p_ray);
	}
#endif
#endif
}

// Which side of p_player the point (p_x, p_y, p_z) is, seen from p_shape: 1 or -1.
// FUNCTION: MW2 0x10015d2a
// FUNCTION: MW2GBL 0x1002be95
// FUNCTION: MW2PREMERCS 0x1004e33f
// FUNCTION: MW2MATROX 0x1001bb6c
// FUNCTION: MW23DFX 0x10020670
// FUNCTION: MW2ATI 0x10020940
// FUNCTION: MW2S3 0x1001a6a0
// FUNCTION: MW2POWERVR 0x1001f790
MechS16 GetAvoidSide(Player* p_player, Shape* p_shape, MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
#ifdef MW2_FLOAT_SCALARS
	MechScalar dz;
	MechScalar unused;
	MechScalar distance;
	MechScalar heading;
	MechScalar length;
	MechScalar dx;
	MechScalar dy;

	dx = p_shape->m_centerX - p_x;
	dy = p_shape->m_centerY - p_y;
	dz = p_shape->m_centerZ - p_z;
	GetBearingAndRange(dx, dy, dz, &heading, &length, &distance, &unused);
	heading -= p_player->m_heading;
	if (heading > FIXED_CONST(180)) {
		heading -= FIXED_CONST(360);
	}
	else if (heading < FIXED_CONST(-180)) {
		heading += FIXED_CONST(360);
	}

	// The Matrox edition tests the float's sign bit.
	return (*(MechU32*) &heading & 0x80000000) ? 1 : -1;
#else
	MechS32 dz;
	MechS32 unused;
	MechU32 distance;
	MechS32 heading;
	MechS32 length;
	MechS32 dx;
	MechS32 dy;

	dx = p_shape->m_centerX - p_x;
	dy = p_shape->m_centerY - p_y;
	dz = p_shape->m_centerZ - p_z;
	GetBearingAndRange(dx, dy, dz, &heading, &length, &distance, &unused);
	heading -= p_player->m_heading;
	if (heading > 0xb40000) {
		heading -= 0x1680000;
	}
	else if (heading < -0xb40000) {
		heading += 0x1680000;
	}

	return heading >= 0 ? -1 : 1;
#endif
}

// The heading from p_player to p_target (16.16 degrees, 0 to 360), keeping its target.
// FUNCTION: MW2 0x10015dd6
// FUNCTION: MW2GBL 0x1002bf41
// FUNCTION: MW2PREMERCS 0x1004e3eb
// FUNCTION: MW2MATROX 0x1001bc2c
// FUNCTION: MW23DFX 0x10020710
// FUNCTION: MW2ATI 0x100209e0
// FUNCTION: MW2S3 0x1001a740
// FUNCTION: MW2POWERVR 0x1001f830
MechScalar GetHeadingTo(Player* p_player, MechS16 p_target)
{
	MechS32 target;
	MechScalar heading;

	target = p_player->m_targetInfo.m_target;
	SetTarget(p_player, p_target);
#ifdef MW2_FLOAT_SCALARS
	heading = FIXED_MOD360(GetTargetBearing(p_player) + 360.0);
#else
	heading = FIXED_MOD360(GetTargetBearing(p_player) + FIXED_CONST(360));
#endif
	SetTarget(p_player, target);
	return heading;
}

// Clamps p_value to +/- p_limit.
// FUNCTION: MW2 0x10015e34
// FUNCTION: MW2GBL 0x1002bf9f
// FUNCTION: MW2PREMERCS 0x1004e449
// FUNCTION: MW2MATROX 0x1001bc8e
// FUNCTION: MW23DFX 0x10020760
// FUNCTION: MW2ATI 0x10020a30
// FUNCTION: MW2S3 0x1001a790
// FUNCTION: MW2POWERVR 0x1001f880
MechScalar ClampMagnitude(MechScalar p_value, MechScalar p_limit)
{
	if (p_value > p_limit) {
		p_value = p_limit;
	}
	else if (p_value < -p_limit) {
		p_value = -p_limit;
	}

	return p_value;
}

// Whether the segment from p_player at height p_y to its target is clear, or hits the target.
// FUNCTION: MW2 0x10015e74
// FUNCTION: MW2GBL 0x1002bfdf
// FUNCTION: MW2PREMERCS 0x1004e489
// FUNCTION: MW2MATROX 0x1001bcd8
// FUNCTION: MW23DFX 0x100207b0
// FUNCTION: MW2ATI 0x10020a80
// FUNCTION: MW2S3 0x1001a7e0
// FUNCTION: MW2POWERVR 0x1001f8d0
MechS32 HasLineToTarget(Player* p_player, MechScalar p_y)
{
	Ray ray;
	Shape* hit;
	MechU32 target;
	MechU16 flags;

	hit = NULL;
	BuildRayFromSegment(
		&ray,
		p_player->m_position.m_x,
		p_y,
		p_player->m_position.m_z,
		p_player->m_targetInfo.m_position.m_x,
		p_player->m_targetInfo.m_position.m_y,
		p_player->m_targetInfo.m_position.m_z
	);
	BuildRayFixed(&ray);
	if (TestSegmentCollision(&ray, &hit, p_player->m_index) && hit) {
		flags = hit->m_kind;
		target = p_player->m_targetInfo.m_target;
		if ((flags & 0x100) && (target & 0x200)) {
			return hit->m_owner == (target & 0xff);
		}
		else if ((flags & 0x200) && (target & 0x400)) {
			return hit->m_owner == (target & 0xff);
		}
		else {
			return 0;
		}
	}

	return 1;
}

// Whether p_mech has weapons but none left that can fire: every one is out of ammunition.
// FUNCTION: MW2 0x10015fa8
// FUNCTION: MW2GBL 0x1002c113
// FUNCTION: MW2PREMERCS 0x1004e5bd
// FUNCTION: MW2MATROX 0x1001be0c
// FUNCTION: MW23DFX 0x10020880
// FUNCTION: MW2ATI 0x10020b50
// FUNCTION: MW2S3 0x1001a8b0
// FUNCTION: MW2POWERVR 0x1001f9a0
MechS32 IsOutOfAmmo(Mech* p_mech)
{
	MechS16 i;
	WeaponSlot* slot;
	MechS32 found;

	found = FALSE;
	for (i = 0; i < p_mech->m_weaponCount && !found; i++) {
		slot = &p_mech->m_weapons[i];
		if (slot->m_state != c_weaponEmpty && slot->m_ammo) {
			found = TRUE;
			break;
		}
	}

	return !found && p_mech->m_weaponCount;
}

// Fires p_player's jump jets forward (p_value set) or backward.
// FUNCTION: MW2 0x10016057
// FUNCTION: MW2GBL 0x1002c1c2
// FUNCTION: MW2PREMERCS 0x1004e66e
// FUNCTION: MW2MATROX 0x1001bebb
// FUNCTION: MW23DFX 0x100208e0
// FUNCTION: MW2ATI 0x10020bb0
// FUNCTION: MW2S3 0x1001a910
// FUNCTION: MW2POWERVR 0x1001fa00
void SetJumpDirection(Player* p_player, MechS16 p_value)
{
	p_player->m_steering->m_jumpJetFireForward = p_value;
	p_player->m_steering->m_jumpJetFireBackward = !p_value;
}

// How fast p_player closes on its target since the last call, per tick.
// FUNCTION: MW2 0x10016093
// FUNCTION: MW2GBL 0x1002c1fe
// FUNCTION: MW2PREMERCS 0x1004e6aa
// FUNCTION: MW2MATROX 0x1001bef7
// FUNCTION: MW23DFX 0x100208f0
// FUNCTION: MW2ATI 0x10020bc0
// FUNCTION: MW2S3 0x1001a920
// FUNCTION: MW2POWERVR 0x1001fa10
MechScalar GetClosingRate(Player* p_player)
{
	MechScalar rate;

	if (!g_deltaTime) {
		return 0;
	}

	rate = (p_player->m_lastTargetDistance - p_player->m_targetInfo.m_distance) / g_deltaTime;
	p_player->m_lastTargetDistance = p_player->m_targetInfo.m_distance;
	return rate;
}

// Fires p_player's jump jets to turn faster in the air while its target is outside the torso's
// twist, and stops them once it is inside, unless the maneuver works them itself. Only with the
// piloting skill for it, and not while avoiding.
// FUNCTION: MW2 0x100160eb
// FUNCTION: MW2GBL 0x1002c256
// FUNCTION: MW2PREMERCS 0x1004e702
// FUNCTION: MW2MATROX 0x1001bf6d
// FUNCTION: MW23DFX 0x10020950
// FUNCTION: MW2ATI 0x10020c20
// FUNCTION: MW2S3 0x1001a960
// FUNCTION: MW2POWERVR 0x1001fa70
void JumpToTurn(Player* p_player)
{
	MechScalar turn;
	Mech* mech;

	mech = p_player->m_mech;
	if (!p_player->m_skillFlag0 || p_player->m_avoidSide || p_player->m_maneuver == c_maneuverAvoid) {
		return;
	}

	SetTarget(p_player, p_player->m_ai.m_target);
#ifdef MW2_FLOAT_SCALARS
	turn = fabs(GetTargetBearing(p_player));
#else
	turn = abs(GetTargetBearing(p_player));
#endif
	if (turn >= mech->m_maxTorsoTwist || (turn <= -mech->m_maxTorsoTwist && p_player->m_steering->m_throttle)) {
		if (CanJump(p_player, 20) && p_player->m_onGround && !p_player->m_steering->m_jumpJetEnabled) {
			SetJumpJets(p_player, 1);
		}
	}
	else if (!p_player->m_controlsJets && p_player->m_steering->m_jumpJetEnabled && p_player->m_onGround) {
		SetJumpJets(p_player, 0);
	}
}

// Whether p_player's mech can jump: jump fuel left (at least 6), jump jets that lift it and its
// heat (16.16) under p_limit.
// FUNCTION: MW2 0x10016222
// FUNCTION: MW2GBL 0x1002c391
// FUNCTION: MW2PREMERCS 0x1004e83d
// FUNCTION: MW2MATROX 0x1001c0b2
// FUNCTION: MW23DFX 0x10020a30
// FUNCTION: MW2ATI 0x10020d00
// FUNCTION: MW2S3 0x1001aa40
// FUNCTION: MW2POWERVR 0x1001fb50
MechS32 CanJump(Player* p_player, MechS32 p_limit)
{
	Mech* mech;

	mech = p_player->m_mech;
#ifdef MW2_FLOAT_SCALARS
	return mech->m_jumpFuel >= 6 && (MechFloat) fabs(mech->m_jumpThrust) >= 1e-7f &&
		   FIXED_TO_INT(mech->m_heat) < p_limit;
#else
	return mech->m_jumpFuel >= 6 && mech->m_jumpThrust && FIXED_TO_INT(mech->m_heat) < p_limit;
#endif
}

// The shape of the player or game thing an AI target id names, or NULL.
// FUNCTION: MW2 0x1001627f
// FUNCTION: MW2GBL 0x1002c3ee
// FUNCTION: MW2PREMERCS 0x1004e89a
// FUNCTION: MW2MATROX 0x1001c11d
// FUNCTION: MW23DFX 0x10020a70
// FUNCTION: MW2ATI 0x10020d40
// FUNCTION: MW2S3 0x1001aa80
// FUNCTION: MW2POWERVR 0x1001fb90
Shape* GetTargetShape(MechS16 p_target)
{
	MechS16 index;
	MechS32 id;
	SceneObject* obj;

	obj = NULL;
	index = p_target & 0xff;
	switch (p_target & 0xf00) {
	case 0x200:
		obj = g_players[index]->m_obj;
		break;
	case 0x400:
		id = g_gameThings[index].m_staticObject;
		obj = GetStaticSceneObject(id);
		break;
	}

	return obj ? obj->m_shape : NULL;
}

// When p_mech's player fires the weapon in p_slot at another player, the target may dodge: an
// AI player that sees the shot coming (a guided weapon or type 21, and the target inside its
// sights within 3 units and 15 degrees) sidesteps along a clear path (state 11), or else braces
// (state 4).
// FUNCTION: MW2 0x1001632c
// FUNCTION: MW2GBL 0x1002c49b
// FUNCTION: MW2PREMERCS 0x1004e947
// FUNCTION: MW2MATROX 0x1001c1ca
// FUNCTION: MW23DFX 0x10020ac0
// FUNCTION: MW2ATI 0x10020d90
// FUNCTION: MW2S3 0x1001aad0
// FUNCTION: MW2POWERVR 0x1001fbe0
void DodgeShot(WeaponSlot* p_slot, Mech* p_mech)
{
	MechScalar maxAngle;
	MechS32 index;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	MechScalar pitch;
#endif
	MechS32 kind;
	Player* target;
	MechU32 id;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	MechScalar bearing;
#endif
	MechScalar x;
	MechScalar y;
	MechScalar range;
	MechS32 sx;
	MechScalar z;
	MechS32 sy;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	Shape* hit;
#endif
	MechScalar heading;
	MechS16 step;
	MechS16 j;
	MechS16 side;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	Ray ray;
#endif

	id = 0;
	target = NULL;
	if (!p_mech->m_player->m_skillFlag2 || !RandomIntBelow(3)) {
		return;
	}

	if (!g_weaponDefs[p_slot->m_type].m_guided && p_slot->m_type != 21) {
		return;
	}

	if (p_mech->m_player->m_aiMode == 2) {
		id = p_mech->m_player->m_targetInfo.m_target;
	}
	else if (p_mech->m_player->m_ai.m_goal & 0x200) {
		id = p_mech->m_player->m_ai.m_goal;
	}
	else {
		id = p_mech->m_player->m_targetInfo.m_target;
	}

	kind = id & 0xf00;
	index = id & 0xff;
	if (!index || kind != 0x200 || g_players[index]->m_nextManeuver == c_maneuverAjmpin) {
		return;
	}

	if (p_mech->m_player->m_aiMode == 2) {
		target = g_players[index];
	}

	if (!target && ProjectAimPoint(p_mech, &sx, &sy)) {
		x = g_players[index]->m_position.m_x;
		y = g_players[index]->m_position.m_y;
		z = g_players[index]->m_position.m_z;
		if (ProjectWorldPoint(&x, &y, &z)) {
#ifdef MW2_BLOCK_SCOPED_LOCALS
			// The ATI, S3, PowerVR and 3Dfx editions declare the angles here and the probe ray in the
			// dodge's block, where their locals share their slots.
			MechScalar pitch;
			MechScalar bearing;

#endif
			range = FIXED_CONST(3);
			maxAngle = 15;
#ifdef MW2_DODGE_TORSO_PITCH
			pitch = (p_mech->m_player->m_targetInfo.m_pitch + p_mech->m_torsoPitch.m_value) % 0x1680000;
#else
			pitch = p_mech->m_player->m_targetInfo.m_pitch / 0xf00;
#endif
#ifdef MW2_FLOAT_SCALARS
			bearing = fmod(GetTargetBearing(p_mech->m_player), 360.0);
#else
			bearing = FIXED_TO_INT(GetTargetBearing(p_mech->m_player)) % 360;
#endif
			if (pitch < range && -range < pitch && bearing < maxAngle && -maxAngle < bearing) {
				target = g_players[index];
			}
		}
	}

	if (target && CanJump(target, 0x41)) {
		if (RandomIntBelow(3)) {
#ifdef MW2_DODGE_SIDE_FIRST
			Shape* hit;
			Ray ray;

#endif
			heading = GetHeadingTo(target, p_mech->m_player->m_index);
#if defined(MW2_FLOAT_SCALARS) && !defined(MW2_DODGE_SIDE_FIRST)
			step = heading / 90;
#elif !defined(MW2_FLOAT_SCALARS)
			step = FixedDiv16(heading, 0x5a0000) >> 16;
#endif
			if (RandomIntBelow(2)) {
				side = -1;
			}
			else {
				side = 1;
			}

#ifdef MW2_DODGE_SIDE_FIRST
			// The ATI, S3, PowerVR and 3Dfx editions pick the side before they divide the heading.
			step = heading / 90;
#endif

			step = ((step + 1) % 4) * 4;
			for (j = 0; j < 2; j++) {
				BuildProbeRay(target, &ray, side, step, 5000, 0);
				if (!TestSegmentCollision(&ray, &hit, target->m_index)) {
					target->m_nextManeuver = c_maneuverSprint;
					target->m_maneuverParam = step;
					break;
				}

				side = -side;
			}
		}

		if (target->m_nextManeuver == 0 && target->m_skillFlag1) {
			target->m_nextManeuver = c_maneuverAjmpin;
		}
	}
}

// Picks p_player's place around its goal player (eight places, 45 degrees apart): the one it is
// nearest, moved off the front and back, or else the first free one on its side. Returns twice
// the place.
// FUNCTION: MW2 0x100166b1
// FUNCTION: MW2GBL 0x1002c820
// FUNCTION: MW2PREMERCS 0x1004ecd2
// FUNCTION: MW2MATROX 0x1001c584
// FUNCTION: MW23DFX 0x10020d00
// FUNCTION: MW2ATI 0x10020fd0
// FUNCTION: MW2S3 0x1001ad10
// FUNCTION: MW2POWERVR 0x1001fe20
MechS16 ChooseFlankPlace(Player* p_player)
{
	MechScalar angle;
	MechS32 i;
	MechS32 place;
	MechS32 found;
	Player* leader;

	leader = g_players[p_player->m_ai.m_goal & 0xff];
#ifdef MW2_FLOAT_SCALARS
	angle = GetHeadingTo(leader, p_player->m_index | 0x200) / 45;
	place = angle + 0.5f;
#else
	angle = FixedDiv16(GetHeadingTo(leader, p_player->m_index | 0x200), 0x2d0000);
	place = (angle + 0x8000) >> 16;
#endif
	if (place >= 8) {
		place = 0;
	}

	if (place == 0 || place == 1 || place == 7) {
		if (place == 0) {
			if (RandomIntBelow(2)) {
				place = 2;
			}
			else {
				place = 6;
			}

			if (p_player->m_placesTaken[place]) {
				if (place == 2) {
					place = 6;
				}
				else {
					place = 2;
				}
			}
		}

		if (place == 1) {
			place = 3;
		}

		if (place == 7) {
			place = 5;
		}
	}
	else {
		found = FALSE;
		if (place > 4) {
			for (i = 6; i > 3 && !found; i--) {
				if (!leader->m_placesTaken[i]) {
					found = TRUE;
				}
			}

			i++;
		}
		else {
			for (i = 2; i < 5 && !found; i++) {
				if (!leader->m_placesTaken[i]) {
					found = TRUE;
				}
			}

			i--;
		}

		place = i;
	}

	return place * 2;
}

// Whether p_mech is stuck: colliding, not reversing, and not in a maneuver that jumps or avoids.
// FUNCTION: MW2 0x10016880
// FUNCTION: MW2GBL 0x1002c9ef
// FUNCTION: MW2PREMERCS 0x1004eea1
// FUNCTION: MW2MATROX 0x1001c761
// FUNCTION: MW23DFX 0x10020e00
// FUNCTION: MW2ATI 0x100210d0
// FUNCTION: MW2S3 0x1001ae10
// FUNCTION: MW2POWERVR 0x1001ff20
MechS32 IsStuck(Mech* p_mech)
{
	return p_mech->m_collisionTicks && p_mech->m_player->m_steering->m_reverse != 1 &&
		   !p_mech->m_player->m_controlsJets && p_mech->m_player->m_maneuver != c_maneuverAvoid;
}
