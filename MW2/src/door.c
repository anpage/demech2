/* The door gamepiece (GP_MW2DOOR, player type 7): its reset, update and allocation functions. */
#define FIXEDTRIG_FLOAT_SINE /* the accelerated editions' float sine, where they have it (fixedtrig.h) */
#include "door.h"

#include "ai.h"
#include "clock.h"
#include "decomp.h"
#include "fadepal.h"
#include "fixeddiv.h"
#include "fixedmul.h"
#include "fixedsqrt.h"
#include "fixedtrig.h"
#include "inradius.h"
#include "mech.h"
#include "mechclass.h"
#include "missionobjective.h"
#include "navpoint.h"
#include "object.h"
#include "objective.h"
#include "players.h"
#include "playersteering.h"
#include "poolsizes.h"
#include "ramp.h"
#include "starmission.h"
#include "staticmem.h"
#include "targeting.h"
#include "types.h"
#include "weaponslot.h"

// Resets the player's mech of this class: clears its state, stands its object up at its current
// place and starts its position ramps there.
// FUNCTION: MW2 0x100680a0
// FUNCTION: MW2GBL 0x10015390
// FUNCTION: MW2PREMERCS 0x10050780
// FUNCTION: MW2MATROX 0x100887e0
// FUNCTION: MW23DFX 0x10021d20
// FUNCTION: MW2ATI 0x10021ff0
// FUNCTION: MW2S3 0x10013de0
// FUNCTION: MW2POWERVR 0x10021020
void FirstDoor(Player* p_player)
{
	Mech* mech;

	mech = p_player->m_mech;
	if (!mech) {
		return;
	}

	mech->m_selectedWeapon = 0;
	mech->m_heat = 0;
	mech->m_mobility = FIXED_RAW(0x10000);
	mech->m_lastSelectedWeapon = 0;
	mech->m_weaponCount = 0;
	mech->m_collisionTicks = 0;
	mech->m_flags = 0;
	mech->m_powerState = 0;
	mech->m_stateTime = 0;
	mech->m_deltaHeat = 0;
	mech->m_weaponCycleBlocked = 0;
	mech->m_autopilot = 0;
	mech->m_velocityY = 0;
	mech->m_unk0xf0 = 0;
	MoveObj(mech->m_player->m_obj, 0, mech->m_height, 0);
	UpdateObj(mech->m_player->m_obj);
	GetObjWorldAngles(
		mech->m_player->m_obj,
		&mech->m_player->m_pitch,
		&mech->m_player->m_heading,
		&mech->m_player->m_roll
	);
	GetObjPosition(
		mech->m_player->m_obj,
		&mech->m_player->m_position.m_x,
		&mech->m_player->m_position.m_y,
		&mech->m_player->m_position.m_z
	);
	StartScalarRamp(&mech->m_speed, mech->m_player->m_position.m_x, mech->m_player->m_position.m_x, 0.3);
	StartScalarRamp(&mech->m_throttle, mech->m_player->m_position.m_y, mech->m_player->m_position.m_y, 0.3);
	StartScalarRamp(&mech->m_turnRate, mech->m_player->m_position.m_z, mech->m_player->m_position.m_z, 0.3);
	mech->m_player->m_torsoPitch = mech->m_player->m_torsoTwist = mech->m_player->m_torsoRoll = 0;
	mech->m_player->m_speedLevel = 0;
	mech->m_player->m_nextMotionState = -1;
	mech->m_player->m_pendingSound = -1;
	EnableObjTreeCollision(mech->m_player->m_obj);
	mech->m_player->m_headingSin = 0;
	mech->m_player->m_headingCos = FIXED_RAW(0x10000);
	InitializeAI(mech->m_player);
}

// Moves a mech in state 2 along its position ramps and places its object there, facing its
// player's heading.
// MW2MATROX (0x10088a5a) takes the heading's sine and cosine as floats, from the Matrox edition's
// FixedSin of a float angle (the cosine is FixedSin(heading + 90)), without the >> 13.
// FUNCTION: MW2 0x1006831a
// FUNCTION: MW2GBL 0x1001560a
// FUNCTION: MW2PREMERCS 0x100509fa
// FUNCTION: MW2MATROX 0x10088a5a
// FUNCTION: MW23DFX 0x10021e60
// FUNCTION: MW2ATI 0x10022130
// FUNCTION: MW2S3 0x10013f20
// FUNCTION: MW2POWERVR 0x10021160
void UpdateDoor(Mech* p_mech)
{
	MechScalar heading;
	Mech* mech;

	if (!p_mech) {
		return;
	}

	mech = p_mech;
	if (mech->m_powerState == 2) {
		UpdateScalarRamp(&mech->m_speed);
		UpdateScalarRamp(&mech->m_throttle);
		UpdateScalarRamp(&mech->m_turnRate);
		mech->m_player->m_position.m_x = mech->m_speed.m_value;
		mech->m_player->m_position.m_y = mech->m_throttle.m_value;
		mech->m_player->m_position.m_z = mech->m_turnRate.m_value;
		SetObjPosition(
			mech->m_player->m_obj,
			mech->m_player->m_position.m_x,
			mech->m_player->m_position.m_y,
			mech->m_player->m_position.m_z
		);
		SetObjRotation(
			mech->m_player->m_obj,
			mech->m_player->m_pitch,
			mech->m_player->m_heading,
			mech->m_player->m_roll,
			0
		);
		UpdateObj(mech->m_player->m_obj);
		heading = mech->m_player->m_heading;
#ifdef MW2_FLOAT_SCALARS
		mech->m_player->m_headingSin = FixedSin(heading);
		mech->m_player->m_headingCos = FixedCos(heading);
#else
		mech->m_player->m_headingSin = FixedSin(heading) >> 13;
		mech->m_player->m_headingCos = FixedCos(heading) >> 13;
#endif
	}
}

// Updates a mech of this class: in state 2 it heads for the nav point of its team's current
// objective, when that is a nav objective; states 0, 1 and 3 go to 2, and in state 4 it is
// destroyed after a delay.
// The original tests the target's kind by loading its high byte and shifting it back
// ((MechU16) (kind << 8) == 0x100), where a mask would compile to a byte compare.
// FUNCTION: MW2 0x1006844e
// FUNCTION: MW2GBL 0x1001573e
// FUNCTION: MW2PREMERCS 0x10050b2e
// FUNCTION: MW2MATROX 0x10088b99
// FUNCTION: MW23DFX 0x10021f20
// FUNCTION: MW2ATI 0x100221f0
// FUNCTION: MW2S3 0x10013fe0
// FUNCTION: MW2POWERVR 0x10021220
void LateUpdateDoor(Mech* p_mech)
{
	Mech* mech;
	MechS32 team;
	MissionObjective* objective;
	MechScalar dz;
	MechS32 nav;
	MechScalar x;
	MechScalar navX;
	MechScalar y;
	MechScalar navY;
	MechScalar z;
	MechScalar navZ;
	MechScalar dx;
	MechScalar step;
	MechScalar dy;

	mech = p_mech;
	UpdateAI(mech->m_player);
	if (mech->m_powerState == 2) {
		team = mech->m_player->m_team;
		objective = &g_objectiveTable[team].m_objectives[g_currentObjective[team]];
		mech->m_player->m_targetInfo.m_target = 0;
		mech->m_player->m_steering->m_autopilot = 0;
		if (objective->m_type == 0x100 && objective->m_targetCount > 0 &&
			OBJECTIVE_TARGET_KIND(objective->m_targets[0]) == 0x100) {
			nav = OBJECTIVE_TARGET_INDEX(objective->m_targets[0]);
			GetObjPosition(mech->m_player->m_obj, &x, &y, &z);
			navX = g_navTable[nav].m_position[0];
			navY = g_navTable[nav].m_position[1];
			navZ = g_navTable[nav].m_position[2];
			dx = navX - x;
			dy = navY - y;
			dz = navZ - z;
#ifdef MW2_FLOAT_SCALARS
			step = mech->m_topSpeed * g_deltaTime / FIXED_RAW(0x697e98);
#else
			step = FixedDiv16(mech->m_topSpeed * g_deltaTime, 0x697e98);
#endif
			if (IsWithinRadius(dx, dy, dz, step)) {
				NormalizeVectorGuarded(&dx, &dy, &dz);
#ifdef MW2_FLOAT_SCALARS
				dx *= step;
				dy *= step;
				dz *= step;
#else
				dx = FixedMul16(dx, step);
				dy = FixedMul16(dy, step);
				dz = FixedMul16(dz, step);
#endif
			}
			else {
				dx = navX;
				dy = navY;
				dz = navZ;
			}

			mech->m_speed.m_target = dx;
			mech->m_throttle.m_target = dy;
			mech->m_turnRate.m_target = dz;
		}
	}
	else {
		mech->m_player->m_speedLevel = 0;
		mech->m_player->m_nextMotionState = -1;
	}

	switch (mech->m_powerState) {
	case 0:
		mech->m_powerState = 2;
		mech->m_stateTime = 0;
		break;
	case 1:
		mech->m_powerState = 2;
		break;
	case 2:
		break;
	case 3:
		mech->m_powerState = 2;
		break;
	case 4:
		if (!mech->m_stateTime) {
			mech->m_stateTime = g_currentClock + 0x712;
			FUN_1001cdd1();
		}

		if (mech->m_stateTime > g_currentClock) {
			EmitWreckSmoke(mech);
		}
		break;
	}
}

// FUNCTION: MW2 0x10068758
// FUNCTION: MW2GBL 0x10015a48
// FUNCTION: MW2PREMERCS 0x10050e38
// FUNCTION: MW2MATROX 0x10088eba
// FUNCTION: MW23DFX 0x10022190
// FUNCTION: MW2ATI 0x10022460
// FUNCTION: MW2S3 0x10014240
// FUNCTION: MW2POWERVR 0x10021490
void ShutdownDoor(Mech* p_mech)
{
	if (!p_mech) {
		return;
	}
}

// Allocates p_player's mech, its weapons and sections, and sets them up.
// FUNCTION: MW2 0x10068772
// FUNCTION: MW2GBL 0x10015a62
// FUNCTION: MW2PREMERCS 0x10050e52
// FUNCTION: MW2MATROX 0x10088ed4
// FUNCTION: MW23DFX 0x100221a0
// FUNCTION: MW2ATI 0x10022470
// FUNCTION: MW2S3 0x10014250
// FUNCTION: MW2POWERVR 0x100214a0
MechS32 CreateDoor(MechS32 p_index, Player* p_player)
{
	void* buffer = NULL;
	MechSection* sections = NULL;
	WeaponSlot* weapons = NULL;
	void* extra = NULL;
	Mech* mech = NULL;
	WeaponSlot* slot;
	MechS32 i;
	MechS32 size;

	p_player->m_mech = NULL;
	size = GetMechAllocSize();
	buffer = StaticPoolAlloc(size, g_staticPoolTags[1]);
	if (!buffer) {
		return FALSE;
	}

	mech = buffer;
	weapons = (WeaponSlot*) ((Mech*) buffer + 1);
	sections = (MechSection*) (weapons + WEAPON_SLOT_COUNT);
	extra = sections + 8;
	mech->m_weapons = weapons;
	mech->m_sections = sections;
	mech->m_ammoBins = extra;
	mech->m_player = p_player;
	for (i = 0; i < 8; i++) {
		mech->m_objects[i] = NULL;
	}

	p_player->m_mech = mech;
	p_player->m_mechSize = sizeof(Mech);
	slot = mech->m_weapons;
	for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
		slot->m_status = -1;
		slot->m_type = -1;
		slot->m_state = c_weaponEmpty;
		slot->m_time = 0;
		slot->m_unk0x14 = 0;
		slot->m_ammo = -1;
		slot++;
	}

	return TRUE;
}
