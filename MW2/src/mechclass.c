#define FIXEDTRIG_FLOAT_SINE /* the accelerated editions' float sine, where they have it (fixedtrig.h) */
#include "mechclass.h"

#include "ai.h"
#include "ammobin.h"
#include "approxlen.h"
#include "clock.h"
#include "collision.h"
#include "config.h"
#include "decomp.h"
#include "environment.h"
#include "eyepoint.h"
#include "fadepal.h"
#include "fixeddiv.h"
#include "fixeddiv29.h"
#include "fixedfloat.h"
#include "fixedmul.h"
#include "fixedmul29.h"
#include "fixedtrig.h"
#include "gamekeys.h"
#include "gpanim.h"
#include "inputmap.h"
#include "integrate.h"
#include "maneuvers.h"
#include "mech.h"
#include "mechcollision.h"
#include "mechdamage.h"
#include "mechreload.h"
#include "mechsection.h"
#include "muldiv.h"
#include "network.h"
#include "object.h"
#include "objective.h"
#include "pausebanner.h"
#include "players.h"
#include "playersteering.h"
#include "polydraw.h"
#include "poolsizes.h"
#include "ramp.h"
#include "random.h"
#include "ray.h"
#include "resource.h"
#include "shape.h"
#include "simmain.h"
#include "soundfx.h"
#include "speech.h"
#include "staticmem.h"
#include "targeting.h"
#include "team.h"
#include "timedoverlays.h"
#ifdef MW2_TOPPLING_MECHS
#include "transform.h"
#endif
#include "types.h"
#include "weapons.h"
#include "weaponslot.h"

#include <stdio.h>

#if defined(MW2_MECH_UNK_MEMBERS)
DECOMP_SIZE_ASSERT(Mech, 0x1a3)
#elif defined(MW2_EXTERNAL_HEAT) && defined(MW2_MECH_SECOND_FLAGS)
DECOMP_SIZE_ASSERT(Mech, 0x114)
#else
DECOMP_SIZE_ASSERT(Mech, 0x10e)
#endif

// Set from the world stream's planet record when positive: the jump jets' drag divisor, and the
// ground slope (16.16) past which a mech on it slides.

// GLOBAL: MW2 0x100a2bdc
// GLOBAL: MW2GBL 0x100b59d0
// GLOBAL: MW2PREMERCS 0x100b1fb8
// GLOBAL: MW2MATROX 0x100a4598
// GLOBAL: MW23DFX 0x1024c540
// GLOBAL: MW2ATI 0x101808c0
// GLOBAL: MW2S3 0x10076f70
// GLOBAL: MW2POWERVR 0x101ab734
MechScalar g_jumpJetDrag = 100000;

// GLOBAL: MW2 0x100a2be0
// GLOBAL: MW2GBL 0x100b59d4
// GLOBAL: MW2PREMERCS 0x100b1fbc
// GLOBAL: MW2MATROX 0x100a459c
// GLOBAL: MW23DFX 0x1024c544
// GLOBAL: MW2ATI 0x101808c4
// GLOBAL: MW2S3 0x10076f74
// GLOBAL: MW2POWERVR 0x101ab738
MechScalar g_slideSlope = FIXED_RAW(0x2000);

// The "mightymouse" cheat: infinite jump jet fuel.
// GLOBAL: MW2 0x100a2be4
// GLOBAL: MW2GBL 0x100b59d8
// GLOBAL: MW2PREMERCS 0x100b1fc0
// GLOBAL: MW2MATROX 0x100a45a0
// GLOBAL: MW23DFX 0x1024c548
// GLOBAL: MW2ATI 0x101808c8
// GLOBAL: MW2S3 0x10076f78
// GLOBAL: MW2POWERVR 0x101ab73c
MechS32 g_infiniteJumpFuel = 0;

// Set by a game key: run JettisonAmmo on the local mech next tick.
// GLOBAL: MW2 0x100a2be8
// GLOBAL: MW2GBL 0x100b59dc
// GLOBAL: MW2PREMERCS 0x100b1fc4
// GLOBAL: MW2MATROX 0x100a45a4
// GLOBAL: MW23DFX 0x1024c54c
// GLOBAL: MW2ATI 0x101808cc
// GLOBAL: MW2S3 0x10076f7c
// GLOBAL: MW2POWERVR 0x101ab740
MechS32 g_jettisonAmmoRequested = 0;

// Set by the MASC game key: toggle the local mech's MASC next tick.
// GLOBAL: MW2 0x100a2bec
// GLOBAL: MW2GBL 0x100b59e0
// GLOBAL: MW2PREMERCS 0x100b1fc8
// GLOBAL: MW2MATROX 0x100a45a8
// GLOBAL: MW23DFX 0x1024c550
// GLOBAL: MW2ATI 0x101808d0
// GLOBAL: MW2S3 0x10076f80
// GLOBAL: MW2POWERVR 0x101ab744
MechS32 g_toggleMascRequested = 0;

// GLOBAL: MW2 0x100a2bf0
// GLOBAL: MW2GBL 0x100b59e4
// GLOBAL: MW2PREMERCS 0x100b1fcc
// GLOBAL: MW2MATROX 0x100a45ac
// GLOBAL: MW23DFX 0x1024c554
// GLOBAL: MW2ATI 0x101808d4
// GLOBAL: MW2S3 0x10076f84
// GLOBAL: MW2POWERVR 0x101ab748
MechS32 g_mascEngaged = 0;

// GLOBAL: MW2 0x100a2bf4
// GLOBAL: MW2GBL 0x100b59e8
// GLOBAL: MW2PREMERCS 0x100b1fd0
// GLOBAL: MW2MATROX 0x100a45b0
// GLOBAL: MW23DFX 0x1024c558
// GLOBAL: MW2ATI 0x101808d8
// GLOBAL: MW2S3 0x10076f88
// GLOBAL: MW2POWERVR 0x101ab74c
MechS32 g_unk0x100a2bf4 = 0;

// GLOBAL: MW2 0x100a2bf8
// GLOBAL: MW2GBL 0x100b59ec
// GLOBAL: MW2PREMERCS 0x100b1fd4
// GLOBAL: MW2MATROX 0x100a45b4
// GLOBAL: MW23DFX 0x1024c55c
// GLOBAL: MW2ATI 0x101808dc
// GLOBAL: MW2S3 0x10076f8c
// GLOBAL: MW2POWERVR 0x101ab750
MechS32 g_manualWeaponCycle = 0;

// Set when the local mech lands while g_unk0x100a2c00 is on (UpdateMech).
// GLOBAL: MW2 0x100a2bfc
// GLOBAL: MW2GBL 0x100b59f0
// GLOBAL: MW2PREMERCS 0x100b1fd8
// GLOBAL: MW2MATROX 0x100a45b8
// GLOBAL: MW23DFX 0x1024c560
// GLOBAL: MW2ATI 0x101808e0
// GLOBAL: MW2S3 0x10076f90
// GLOBAL: MW2POWERVR 0x101ab754
MechS32 g_unk0x100a2bfc = 0;

// GLOBAL: MW2 0x100a2c00
// GLOBAL: MW2GBL 0x100b59f4
// GLOBAL: MW2PREMERCS 0x100b1fdc
// GLOBAL: MW2MATROX 0x100a45bc
// GLOBAL: MW23DFX 0x1024c564
// GLOBAL: MW2ATI 0x101808e4
// GLOBAL: MW2S3 0x10076f94
// GLOBAL: MW2POWERVR 0x101ab758
MechS32 g_unk0x100a2c00 = 1;

// GLOBAL: MW2 0x100a2c04
// GLOBAL: MW2GBL 0x100b59f8
// GLOBAL: MW2PREMERCS 0x100b1fe0
// GLOBAL: MW2MATROX 0x100a45c0
// GLOBAL: MW23DFX 0x1024c568
// GLOBAL: MW2ATI 0x101808e8
// GLOBAL: MW2S3 0x10076f98
// GLOBAL: MW2POWERVR 0x101ab75c
MechS32 g_localMechLost = 0;

// A power request for the local mech: 1 powers it up, -1 shuts it down.
// GLOBAL: MW2 0x100a2c08
// GLOBAL: MW2GBL 0x100b59fc
// GLOBAL: MW2PREMERCS 0x100b1fe4
// GLOBAL: MW2MATROX 0x100a45c4
// GLOBAL: MW23DFX 0x1024c56c
// GLOBAL: MW2ATI 0x101808ec
// GLOBAL: MW2S3 0x10076f9c
// GLOBAL: MW2POWERVR 0x101ab760
MechS32 g_powerRequest = 0;

// The local player's heading at the last tick, while the torso recenters (LateUpdateMech).
// GLOBAL: MW2 0x100a2c0c
// GLOBAL: MW2GBL 0x100b5a00
// GLOBAL: MW2PREMERCS 0x100b1fe8
// GLOBAL: MW2MATROX 0x100a45cc
// GLOBAL: MW23DFX 0x1024c574
// GLOBAL: MW2ATI 0x101808f4
// GLOBAL: MW2S3 0x10076fa4
// GLOBAL: MW2POWERVR 0x101ab768
MechScalar g_recenterLastHeading = 0;

// GLOBAL: MW2 0x100a2c10
// GLOBAL: MW2GBL 0x100b5a04
// GLOBAL: MW2PREMERCS 0x100b1fec
// GLOBAL: MW2MATROX 0x100a45c8
// GLOBAL: MW23DFX 0x1024c570
// GLOBAL: MW2ATI 0x101808f0
// GLOBAL: MW2S3 0x10076fa0
// GLOBAL: MW2POWERVR 0x101ab764
MechS32 g_mechPoweredUp = 0;

// The clock at the last MASC malfunction roll (LateUpdateMech).
// GLOBAL: MW2 0x100a2c14
// GLOBAL: MW2GBL 0x100b5a08
// GLOBAL: MW2PREMERCS 0x100b1ff0
// GLOBAL: MW2MATROX 0x100a45d0
// GLOBAL: MW23DFX 0x1024c578
// GLOBAL: MW2ATI 0x101808f8
// GLOBAL: MW2S3 0x10076fa8
// GLOBAL: MW2POWERVR 0x101ab76c
MechS32 g_lastMascRoll = 0;

// GLOBAL: MW2 0x100a2c18
// GLOBAL: MW2GBL 0x100b5a0c
// GLOBAL: MW2PREMERCS 0x100b1ff4
// GLOBAL: MW2MATROX 0x100a45d4
// GLOBAL: MW23DFX 0x1024c57c
// GLOBAL: MW2ATI 0x101808fc
// GLOBAL: MW2S3 0x10076fac
// GLOBAL: MW2POWERVR 0x101ab770
MechS32 g_localMechDestroyed = 0;

// GLOBAL: MW2 0x100a2c1c
// GLOBAL: MW2GBL 0x100b5a10
// GLOBAL: MW2PREMERCS 0x100b1ff8
// GLOBAL: MW2MATROX 0x100a45d8
// GLOBAL: MW23DFX 0x1024c580
// GLOBAL: MW2ATI 0x10180900
// GLOBAL: MW2S3 0x10076fb0
// GLOBAL: MW2POWERVR 0x101ab774
MechS32 g_ejectStarted = 0;

// Set once the local mech's collision sound played; cleared when it moves freely (UpdateMech).
// GLOBAL: MW2 0x100be00c
// GLOBAL: MW2GBL 0x100bb564
// GLOBAL: MW2PREMERCS 0x100caf18
// GLOBAL: MW2MATROX 0x100c1e20
// GLOBAL: MW23DFX 0x1007c338
// GLOBAL: MW2ATI 0x10071338
// GLOBAL: MW2S3 0x1007f000
// GLOBAL: MW2POWERVR 0x1006f338
static MechS32 g_collisionSoundPlayed;

// Puts p_player's mech back in its starting state: fresh parts for a new mech (and, for the local
// player, its cockpit), the ramps, weapon and motion state, its object back on the ground and the
// player's pose from it. With g_startOnAutopilot the local player starts on the autopilot.
// FUNCTION: MW2 0x10016ad0
// FUNCTION: MW2GBL 0x1006d510
// FUNCTION: MW2PREMERCS 0x10042610
// FUNCTION: MW2MATROX 0x1000ce80
// FUNCTION: MW23DFX 0x100190d0
// FUNCTION: MW2ATI 0x10019460
// FUNCTION: MW2S3 0x10042270
// FUNCTION: MW2POWERVR 0x100183a0
void FirstMech(struct Player* p_player)
{
	Mech* mech;
#ifdef MW2_SKILL_DAMAGE_LEVELS
	MechS32 divisor;
	MechS32 rear;
	MechS32 front;
	MechS32 i;
	MechSection* section;
#endif

	mech = p_player->m_mech;
	if (!mech) {
		return;
	}

	if (p_player->m_index != g_reloadingPlayer) {
		mech->m_torsoObj = NextThingRecordObject();
		mech->m_pitchObj = NextThingRecordObject();
		RememberMechSegments(mech);
		if (mech->m_player->m_index == g_localPlayerId) {
			InitCockpitPanels();
		}
	}

	if (mech->m_player->m_index == g_localPlayerId || g_isNetworkGame) {
		StartScalarRamp(&mech->m_torsoTwist, 0, 0, 0.2);
	}
	else {
		StartScalarRamp(&mech->m_torsoTwist, 0, 0, 0.6);
	}

	StartScalarRamp(&mech->m_speed, 0, 0, 0.2);
	StartScalarRamp(&mech->m_turnRate, 0, 0, 0.3);
	StartScalarRamp(&mech->m_torsoPitch, 0, 0, 0.2);
	StartScalarRamp(&mech->m_throttle, FIXED_RAW(0x400), FIXED_RAW(0x400), 0.2);
	mech->m_selectedWeapon = 0;
	mech->m_heat = 0;
	mech->m_lastSelectedWeapon = 0;
	mech->m_collisionTicks = 0;
	mech->m_flags |= 0x2000;
#ifdef MW2_MECH_UNK_MEMBERS
	mech->m_headHits = 0;
#endif
	mech->m_powerState = 0;
	mech->m_stateTime = 0;
	mech->m_unk0x90 = 0;
	mech->m_deltaHeat = 0;
	mech->m_weaponCycleBlocked = 0;
	mech->m_autopilot = 0;
	mech->m_velocityX = 0;
	mech->m_velocityY = 0;
	mech->m_velocityZ = 0;
	mech->m_newVelocityX = 0;
	mech->m_newVelocityY = 0;
	mech->m_newVelocityZ = 0;
	mech->m_unk0xf0 = 0;
	mech->m_mobility = FIXED_RAW(0x10000);
#ifdef MW2_MECH_UNK_MEMBERS
	mech->m_fallPitch = 0;
	mech->m_unk0x118 = 0;
	mech->m_unk0x11c = 0;
	mech->m_fallRate = 0;
	mech->m_unk0x124 = 0;
	mech->m_unk0x128 = 0;
	mech->m_unk0x12c = 0;
	mech->m_unk0x130 = 0;
	mech->m_unk0x134 = 0;
#endif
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
	mech->m_player->m_torsoPitch = mech->m_player->m_torsoTwist = mech->m_player->m_torsoRoll = 0;
	mech->m_player->m_steering->m_advanceTarget = 0;
	mech->m_player->m_steering->m_previousTarget = 0;
	mech->m_player->m_steering->m_resetTarget = 0;
	mech->m_player->m_steering->m_nearestEnemy = 0;
	mech->m_player->m_steering->m_nextObjective = 0;
	StartMotion(mech->m_player);
	EnableObjTreeCollision(mech->m_player->m_obj);
	if (g_startOnAutopilot && mech->m_player->m_index == g_localPlayerId) {
		mech->m_player->m_steering->m_throttle = FIXED_LITERAL(0x333, 0.0125f);
		mech->m_player->m_steering->m_autopilot = 1;
		mech->m_player->m_steering->m_advanceNav = 1;
		g_autopilotStart = 1;
	}
	else {
		mech->m_player->m_steering->m_autopilot = 0;
		mech->m_player->m_steering->m_throttle = 0;
		mech->m_player->m_steering->m_advanceNav = 0;
	}

	InitializeAI(mech->m_player);
#ifdef MW2_FLOAT_SCALARS
	mech->m_topSpeed = mech->m_topSpeed / g_gravityScale;
#else
	mech->m_topSpeed = FixedDiv16(mech->m_topSpeed, g_gravityScale);
#endif
#ifdef MW2_SKILL_DAMAGE_LEVELS
	// The parts start damaged by their armor, which counts less the easier the enemy skill (and the
	// friendlier the player) makes it.
	switch (g_difficulty->m_enemySkill) {
	case 0:
		if (mech->m_player->m_index == g_localPlayerId) {
			divisor = 4;
		}
		else if (!GetPlayerSide(mech->m_player->m_index)) {
			divisor = 3;
		}
		else {
			divisor = 1;
		}
		break;
	case 1:
		if (mech->m_player->m_index == g_localPlayerId) {
			divisor = 4;
		}
		else if (!GetPlayerSide(mech->m_player->m_index)) {
			divisor = 3;
		}
		else {
			divisor = 3;
		}
		break;
	case 2:
		if (mech->m_player->m_index == g_localPlayerId) {
			divisor = 4;
		}
		else if (!GetPlayerSide(mech->m_player->m_index)) {
			divisor = 4;
		}
		else {
			divisor = 4;
		}
		break;
	}

	section = mech->m_sections;
	for (i = 0; i < 8; i++) {
		if (section->m_flags & 0x800) {
			if (section->m_flags & 0xf) {
				front =
					15 - (section->m_internal + section->m_armor[0] / divisor) * 3 / ((section->m_flags & 0xf) << 16);
			}
			else {
				front = 0;
			}

			if (section->m_flags & 0xf0) {
				rear =
					15 - (section->m_internal + section->m_armor[1] / divisor) * 3 / ((section->m_flags & 0xf0) << 8);
			}
			else {
				rear = 0;
			}

			if (front < rear) {
				front = rear;
			}

			RaisePartDamageLevel(mech->m_player->m_obj, front, i + 1);
			if (!section->m_internal) {
				DestroySectionEx(-1, mech, i + 1, 1);
			}
		}

		section++;
	}
#endif
}

#ifdef MW2_FLOAT_SCALARS
// Moves p_mech for the tick: eases its ramps, integrates its velocity (towards the speed it is
// driven at on the ground, or under gravity, drag and jump jet thrust in the air), resolves
// collisions with shapes and other mechs, lands it on the terrain (with falling damage), slides
// it down slopes, then poses its objects. Every player type's update (PlayerType::m_updateFn).
// The accelerated editions' version, in floats. The ATI, S3, PowerVR and 3Dfx editions declare the
// second collision test's results and the aim ray's locals in the blocks that use them, where VC++
// 2.2 and 4.1 let them share the frame, and the 3Dfx edition's jump jet terms are cast, which
// keeps 2.2 from regrouping the float sums (the ATI edition casts accelX plus the thrust, then
// adds the drag: MW2_JUMP_JET_THRUST_FIRST).
// FUNCTION: MW2MATROX 0x1000d29c
// FUNCTION: MW23DFX 0x10019310
// FUNCTION: MW2ATI 0x100196a0
// FUNCTION: MW2S3 0x10042490
// FUNCTION: MW2POWERVR 0x100185e0
void UpdateMech(Mech* p_mech)
{
	MechScalar velY;
	MechScalar height;
	MechScalar velZ;
	MechScalar posZ;
	MechScalar dy;
	MechS32 isLocal;
	Player* hitPlayer;
	MechScalar speed;
	MechScalar dragX;
	MechScalar accelZ;
	MechScalar dz;
	struct Shape* hitShape;
	MechScalar length;
	MechScalar dragZ;
	MechScalar targetX;
	MechScalar topSpeed;
	MechScalar drag;
	Mech* mech;
	MechScalar heading;
	MechScalar velX;
	MechScalar targetZ;
	MechScalar pitch;
	MechScalar impact;
	MechScalar posX;
	MechScalar accelX;
	MechScalar posY;
	MechScalar dx;
	MechScalar a;
	MechScalar b;
	MechScalar c;
	MechScalar topSpeed2;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	MechScalar posX2;
	MechScalar posY2;
	MechScalar posZ2;
	struct Shape* hitShape2;
#endif
	MechScalar accelY;
	MechS32 savedCollisionTicks;
	MechS32 sound;
	MechScalar volume;
	MechS32 sound2;
	MechScalar volume2;
	MechScalar damage;
	MechScalar slope;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	MechScalar objY;
#endif
	MechScalar angle;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	MechScalar objZ;
#endif
	MechScalar rayLength;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	Ray ray;
	MechScalar objX;
#endif

	height = 0;
	hitShape = NULL;
	hitPlayer = NULL;

	if (!p_mech) {
		return;
	}

	mech = p_mech;
	if ((mech->m_powerState == 4 && mech->m_player->m_onGround) || (mech->m_flags & 0x100)) {
		return;
	}

	mech->m_deltaHeat = 0;
	isLocal = mech->m_player->m_index == g_localPlayerId;

	if (!(mech->m_player->m_flags & 1)) {
		UpdateScalarRamp(&mech->m_torsoTwist);
		UpdateScalarRamp(&mech->m_torsoPitch);
		UpdateScalarRamp(&mech->m_turnRate);
		UpdateScalarRamp(&mech->m_throttle);
		UpdateScalarRamp(&mech->m_speed);

		velX = mech->m_velocityX;
		velY = mech->m_velocityY;
		velZ = mech->m_velocityZ;
		accelX = 0;
		accelY = -g_gravity;
		accelZ = 0;
		dragX = 0;
		dragZ = 0;

		if (mech->m_player->m_onGround && (!mech->m_player->m_steering->m_jumpJetEnabled || mech->m_jumpFuel <= 0)) {
			speed = mech->m_speed.m_value;
			if (speed < FIXED_RAW(0x20) && speed > -FIXED_RAW(0x20)) {
				speed = 0;
			}

			targetX = mech->m_player->m_headingSin * speed;
			targetZ = mech->m_player->m_headingCos * speed;
			if (g_deltaTime < 0x2d) {
				accelX = (targetX - mech->m_velocityX) / 0x2d;
				accelZ = (targetZ - mech->m_velocityZ) / 0x2d;
			}
			else if (g_deltaTime > 0) {
				accelX = (targetX - mech->m_velocityX) / g_deltaTime;
				accelZ = (targetZ - mech->m_velocityZ) / g_deltaTime;
			}
			else {
				accelX = 0;
				accelZ = 0;
			}
		}
		else {
			length = ApproximateVectorLength(velX, 0, velZ);
			topSpeed = mech->m_topSpeed * 0.0390625f;
			if (length > 1e-07f && topSpeed > 1e-07f && mech->m_jumpThrust > 1e-07f) {
				topSpeed2 = topSpeed * topSpeed;
				a = mech->m_jumpThrust - (mech->m_jumpThrust / topSpeed) / 3;
				c = topSpeed2 - (MechFloat) (topSpeed * 0.75f);
				a = a / c;
				b = mech->m_jumpThrust - a * topSpeed2;
				b = b / topSpeed;
#ifdef MW2_DRAG_DIVIDED_ONCE
				// The S3, PowerVR and 3Dfx editions divide by the length once.
				drag = -((b + a * length) * length);
				drag /= length;
				dragX = drag * velX;
				dragZ = drag * velZ;
#else
				drag = -((b + a * length) * length);
				dragX = drag * velX / length;
				dragZ = drag * velZ / length;
#endif
			}
			else {
				dragX = 0;
				dragZ = 0;
			}
		}

		drag = 0;
		dx = dy = dz = 0;

		if (mech->m_player->m_steering->m_jumpJetEnabled && mech->m_jumpFuel > 0 && mech->m_powerState == 2) {
			velX = mech->m_velocityX;
			velZ = mech->m_velocityZ;
			if (velY > 1e-07f) {
				drag = (g_gravity - mech->m_jumpThrust) * velY * 3620 / g_jumpJetDrag;
			}

			accelY += mech->m_jumpThrust + drag;
			if (FIXED_IS_NONZERO(mech->m_player->m_steering->m_turn)) {
				if (velY < 1e-07f) {
					accelY = 0;
				}
				else {
					accelY = -g_gravity;
				}
			}
			else if (mech->m_player->m_steering->m_jumpJetFireLeft) {
				if (velY < 1e-07f) {
					accelY = 0;
				}
				else {
					accelY = -g_gravity;
				}

#ifdef MW2_JUMP_JET_THRUST_FIRST
				accelX = (MechFloat) (accelX - mech->m_player->m_headingCos * mech->m_jumpThrust) + dragX;
#else
				accelX += (MechFloat) (-(mech->m_player->m_headingCos * mech->m_jumpThrust) + dragX);
#endif
				accelZ += (MechFloat) (dragZ + mech->m_player->m_headingSin * mech->m_jumpThrust);
			}
			else if (mech->m_player->m_steering->m_jumpJetFireRight) {
				if (velY < 1e-07f) {
					accelY = 0;
				}
				else {
					accelY = -g_gravity;
				}

#ifdef MW2_JUMP_JET_THRUST_FIRST
				accelX = (MechFloat) (accelX + mech->m_player->m_headingCos * mech->m_jumpThrust) + dragX;
#else
				accelX += (MechFloat) (dragX + mech->m_player->m_headingCos * mech->m_jumpThrust);
#endif
				accelZ += (MechFloat) (-(mech->m_player->m_headingSin * mech->m_jumpThrust) + dragZ);
			}
			else if (mech->m_player->m_steering->m_jumpJetFireForward) {
				if (velY < 1e-07f) {
					accelY = 0;
				}
				else {
					accelY = -g_gravity;
				}

#ifdef MW2_JUMP_JET_THRUST_FIRST
				accelX = (MechFloat) (accelX + mech->m_player->m_headingSin * mech->m_jumpThrust) + dragX;
#else
				accelX += (MechFloat) (dragX + mech->m_player->m_headingSin * mech->m_jumpThrust);
#endif
				accelZ += (MechFloat) (dragZ + mech->m_player->m_headingCos * mech->m_jumpThrust);
			}
			else if (mech->m_player->m_steering->m_jumpJetFireBackward) {
				if (velY < 1e-07f) {
					accelY = 0;
				}
				else {
					accelY = -g_gravity;
				}

#ifdef MW2_JUMP_JET_THRUST_FIRST
				accelX = (MechFloat) (accelX - mech->m_player->m_headingSin * mech->m_jumpThrust) + dragX;
#else
				accelX += (MechFloat) (-(mech->m_player->m_headingSin * mech->m_jumpThrust) + dragX);
#endif
				accelZ += (MechFloat) (-(mech->m_player->m_headingCos * mech->m_jumpThrust) + dragZ);
			}
		}
		else if ((MechFloat) fabs(velY) < 1e-07f && mech->m_player->m_onGround) {
			velY = 0;
			accelY = 0;
		}

		IntegrateMidpoint(&dx, &velX, accelX, g_deltaTime);
		IntegrateMidpoint(&dz, &velZ, accelZ, g_deltaTime);
		if ((MechFloat) fabs(velX) < 0.0625f) {
			velX = 0;
			dx = 0;
		}
		if ((MechFloat) fabs(velZ) < 0.0625f) {
			velZ = 0;
			dz = 0;
		}

		if (velY == 0 && accelY == 0) {
			dy = 0;
		}
		else {
			IntegrateMidpoint(&dy, &velY, accelY, g_deltaTime);
		}

		mech->m_newVelocityX = velX;
		mech->m_newVelocityY = velY;
		mech->m_newVelocityZ = velZ;
		posX = mech->m_player->m_position.m_x;
		posY = mech->m_player->m_position.m_y;
		posZ = mech->m_player->m_position.m_z;
		hitPlayer = NULL;
		mech->m_player->m_collidedWith = -1;

		if (MoveMechWithCollisions(mech, &hitShape, &hitPlayer, dx, dy, dz, &posX, &posY, &posZ)) {
#ifdef MW2_BLOCK_SCOPED_LOCALS
			MechScalar posX2;
			MechScalar posY2;
			MechScalar posZ2;
			struct Shape* hitShape2;

#endif
			dx = posX - mech->m_player->m_position.m_x;
			dy = posY - mech->m_player->m_position.m_y;
			dz = posZ - mech->m_player->m_position.m_z;
			velX = mech->m_velocityX;
			velY = mech->m_velocityY;
			velZ = mech->m_velocityZ;
			savedCollisionTicks = mech->m_collisionTicks;

			if (MoveMechWithCollisions(mech, &hitShape2, &hitPlayer, dx, dy, dz, &posX2, &posY2, &posZ2)) {
				if (hitShape2 != hitShape) {
					posX = mech->m_player->m_position.m_x;
					posY = mech->m_player->m_position.m_y;
					posZ = mech->m_player->m_position.m_z;
				}

				velX = mech->m_velocityX = velX * 2;
				velY = mech->m_velocityY = velY * 2;
				velZ = mech->m_velocityZ = velZ * 2;
			}

			mech->m_collisionTicks = savedCollisionTicks;
			if (mech->m_powerState == 4) {
				KnockMechOver(mech);
				mech->m_player->m_onGround = 1;
				return;
			}

			g_groundNormalX = g_groundNormalY = g_groundNormalZ = 0;
			mech->m_player->m_groundHeight = GetTerrainHeight(posX, posY, posZ);
			height = (MechFloat) (posY - mech->m_height) - mech->m_player->m_groundHeight;

			if (g_isNetworkGame && g_segmentNormalY > FIXED_LITERAL(0xddb4, 0.866f) && hitPlayer) {
				SendCollisionMsg(hitPlayer->m_index, g_segmentNormalX, g_segmentNormalY, g_segmentNormalZ);
				if (isLocal && g_inCockpitView && !g_collisionSoundPlayed) {
					g_collisionSoundPlayed = 1;
					impact = ApproximateVectorLength(mech->m_newVelocityX, mech->m_newVelocityY, mech->m_newVelocityZ);
					if (impact > FIXED_LITERAL(200000, 3.0693676f)) {
						sound2 = 0xf0;
						volume2 = impact;
						if (volume2 > FIXED_LITERAL(1500000, 23.020258f)) {
							volume2 = FIXED_LITERAL(1500000, 23.020258f);
						}

						volume2 = volume2 * 200 / 150 / 6.516f;
						PlaySoundEffect(sound2, volume2, 0x40, 5, 0x32);
					}
				}
			}
			else if (g_segmentNormalY > FIXED_LITERAL(0xb505, 0.7071f) && height < 1000 && height > -10000) {
				mech->m_collisionTicks = 0;
				height = -1;
			}
			else {
				if (isLocal && g_inCockpitView && !g_collisionSoundPlayed) {
					g_collisionSoundPlayed = 1;
					impact = ApproximateVectorLength(mech->m_newVelocityX, mech->m_newVelocityY, mech->m_newVelocityZ);
					if (impact > FIXED_LITERAL(200000, 3.0693676f)) {
						if (hitPlayer) {
							if (g_isNetworkGame) {
								SendCollisionMsg(
									hitPlayer->m_index,
									g_segmentNormalX,
									g_segmentNormalY,
									g_segmentNormalZ
								);
							}

							sound = 0xf0;
						}
						else if (hitShape && (hitShape->m_kind & 0x200)) {
							sound = 200;
						}
						else {
							sound = 0xe5;
						}

						volume = impact;
						if (volume > 23.020258f) {
							volume = 1;
						}
						else {
							volume = volume / 23.020258f;
						}

						volume = volume * 200;
						PlaySoundEffect(sound, volume, 0x40, 5, 0x32);
						PlayPlayerHitFeedback(g_segmentNormalX, g_segmentNormalY, g_segmentNormalZ);
					}
				}

				if (hitPlayer) {
					DamageMechsInCollision(mech, hitPlayer->m_mech);
				}
				else {
					DamageMechHittingShape(mech, hitShape);
				}
			}
		}
		else {
			if (isLocal) {
				g_collisionSoundPlayed = 0;
			}

			g_groundNormalX = g_groundNormalY = g_groundNormalZ = 0;
			mech->m_player->m_groundHeight = GetTerrainHeight(posX, posY, posZ);
			height = (MechFloat) (posY - mech->m_height) - mech->m_player->m_groundHeight;
		}

		mech->m_player->m_onGround = 0;
		if (height > mech->m_height) {
			mech->m_player->m_animFlags &= ~1;
			mech->m_player->m_animFlags |= 4;
			if (isLocal && g_unk0x100a2c00) {
				g_unk0x100a2bfc = 1;
			}
		}
		else {
			mech->m_player->m_animFlags &= ~4;
			if (height < 1e-07f) {
				mech->m_player->m_onGround = 1;
				if (FIXED_IS_NEGATIVE(height)) {
					if (velY < FIXED_LITERAL(-0x56276, -5.384613f)) {
						if (mech->m_powerState == 4) {
							KnockMechOver(mech);
							return;
						}
						else {
							PlayMechLanding(mech, velY);
						}
					}

					if (velY < FIXED_LITERAL(-0x102762, -16.15384f) && g_difficulty->m_collisionDamage) {
						damage = (velY - -16.15384f) * 50 / -32.30768f;
						ApplyDamageToMech(g_localPlayerId, mech, damage, 8);
						ApplyDamageToMech(g_localPlayerId, mech, damage, 7);
					}

					mech->m_velocityY = velY = 0;
					posY = mech->m_player->m_groundHeight + mech->m_height;
				}
			}
		}

		if ((FIXED_IS_NONZERO(g_groundNormalX) || FIXED_IS_NONZERO(g_groundNormalZ)) && mech->m_player->m_onGround &&
			((slope = mech->m_player->m_headingSin * g_groundNormalX + mech->m_player->m_headingCos * g_groundNormalZ) >
				 g_slideSlope ||
			 slope < -g_slideSlope)) {
			mech->m_speed.m_value += g_deltaTime * (slope * g_gravity) / 65536;
		}

		mech->m_player->m_position.m_x = posX;
		mech->m_player->m_position.m_y = posY;
		mech->m_player->m_position.m_z = posZ;
		mech->m_player->m_heading += (g_deltaTime / 181.0f) * mech->m_turnRate.m_value;
		mech->m_player->m_heading = fmod(mech->m_player->m_heading, 360.0);
		mech->m_velocityX = velX;
		mech->m_velocityY = velY;
		mech->m_velocityZ = velZ;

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
		if (isLocal) {
			UpdateAimDistance(mech->m_player);
		}

		pitch = FIXED_SHR(mech->m_torsoPitch.m_value, 1);
		if (mech->m_pitchObj) {
#ifdef MW2_BLOCK_SCOPED_LOCALS
			MechScalar objY;
			MechScalar objZ;
			Ray ray;
			MechScalar objX;

#endif
			BuildAimRay(mech->m_player, &ray);
			rayLength = GetAimRange(mech->m_player);
			SetRayLength(&ray, rayLength);
			GetObjPosition(mech->m_pitchObj, &objX, &objY, &objZ);
			objX = ray.m_x1 - objX;
			objY = ray.m_y1 - objY;
			objZ = ray.m_z1 - objZ;
			angle = objY / ApproximateVectorLength(objX, objY, objZ);
			angle = -FixedAsin(angle) - pitch;
			SetObjRotation(mech->m_pitchObj, angle, 0, 0, 0);
		}

		if (mech->m_torsoObj) {
			if (mech->m_flags & 0x2000) {
				mech->m_player->m_torsoPitch = pitch;
			}
			else {
				mech->m_player->m_torsoPitch = 0;
			}

			mech->m_player->m_torsoTwist = mech->m_torsoTwist.m_value;
			mech->m_player->m_torsoRoll = 0;
			SetObjRotation(
				mech->m_torsoObj,
				mech->m_player->m_torsoPitch,
				mech->m_player->m_torsoTwist,
				mech->m_player->m_torsoRoll,
				1
			);
		}

		UpdateObj(mech->m_player->m_obj);
	}

	heading = mech->m_player->m_heading;
	mech->m_player->m_headingSin = FixedSin(heading);
	mech->m_player->m_headingCos = FixedCos(heading);
}
#else
// Moves p_mech for the tick: eases its ramps, integrates its velocity (towards the speed it is
// driven at on the ground, or under gravity, drag and jump jet thrust in the air), resolves
// collisions with shapes and other mechs, lands it on the terrain (with falling damage), slides
// it down slopes, then poses its objects. Every player type's update (PlayerType::m_updateFn).
// FUNCTION: MW2 0x10016edf
// FUNCTION: MW2GBL 0x1006d91f
// FUNCTION: MW2PREMERCS 0x10042ced
void UpdateMech(Mech* p_mech)
{
	MechScalar velZ;
	MechScalar accelY;
	MechScalar height;
	MechS32 isLocal;
	MechScalar dy;
	MechScalar posZ;
	MechScalar length;
	MechScalar speed;
	Player* hitPlayer;
	MechScalar dz;
	MechScalar accelZ;
	MechScalar dragX;
	MechScalar targetX;
	MechScalar dragZ;
	struct Shape* hitShape;
	Mech* mech;
#ifdef MW2_TOPPLING_MECHS
	MechScalar shapeX;
#endif
	MechScalar drag;
	MechScalar topSpeed;
#ifdef MW2_TOPPLING_MECHS
	MechScalar pitchStep;
	MechScalar ground;
	MechS32 blocked;
#endif
	MechScalar pitch;
#ifdef MW2_TOPPLING_MECHS
	MechScalar bound;
#endif
	MechScalar targetZ;
#ifdef MW2_TOPPLING_MECHS
	MechScalar shapeZ;
	MechScalar shapeY;
#endif
	MechScalar heading;
	MechScalar posX;
	MechScalar velX;
	MechScalar impact;
	MechScalar posY;
	MechScalar velY;
	MechScalar accelX;
	MechScalar b;
	MechScalar a;
	MechScalar dx;
	MechScalar posY2;
	MechScalar posX2;
	MechScalar topSpeed2;
	MechScalar c;
	MechScalar volume2;
	MechS32 savedCollisionTicks;
	struct Shape* hitShape2;
	MechScalar posZ2;
	MechScalar damage;
	MechS32 sound;
	MechScalar volume;
	MechS32 sound2;
#ifndef MW2_TOPPLING_MECHS
	MechScalar objZ;
	MechScalar angle;
	MechScalar objY;
#endif
	MechScalar slope;
#ifndef MW2_TOPPLING_MECHS
	Ray ray;
	MechScalar rayLength;
	MechScalar objX;
#endif

	height = 0;
	hitShape = NULL;
	hitPlayer = NULL;

	if (!p_mech) {
		return;
	}

	mech = p_mech;
	if ((mech->m_powerState == 4 && mech->m_player->m_onGround) || (mech->m_flags & 0x100)) {
		return;
	}

	mech->m_deltaHeat = 0;
	isLocal = mech->m_player->m_index == g_localPlayerId;
#ifdef MW2_TOPPLING_MECHS
	blocked = FALSE;
#endif

	if (!(mech->m_player->m_flags & 1)) {
		UpdateScalarRamp(&mech->m_torsoTwist);
		UpdateScalarRamp(&mech->m_torsoPitch);
		UpdateScalarRamp(&mech->m_turnRate);
		UpdateScalarRamp(&mech->m_throttle);
		UpdateScalarRamp(&mech->m_speed);

		velX = mech->m_velocityX;
		velY = mech->m_velocityY;
		velZ = mech->m_velocityZ;
		accelX = 0;
		accelY = -g_gravity;
		accelZ = 0;
		dragX = 0;
		dragZ = 0;

		if (mech->m_player->m_onGround && (!mech->m_player->m_steering->m_jumpJetEnabled || mech->m_jumpFuel <= 0)) {
			speed = mech->m_speed.m_value;
			if (speed < FIXED_RAW(0x20) && speed > -FIXED_RAW(0x20)) {
				speed = 0;
			}

			targetX = FixedMul16(speed, mech->m_player->m_headingSin);
			targetZ = FixedMul16(speed, mech->m_player->m_headingCos);
			if (g_deltaTime < 0x2d) {
				accelX = (targetX - mech->m_velocityX) / 0x2d;
				accelZ = (targetZ - mech->m_velocityZ) / 0x2d;
			}
			else if (g_deltaTime > 0) {
				accelX = (targetX - mech->m_velocityX) / g_deltaTime;
				accelZ = (targetZ - mech->m_velocityZ) / g_deltaTime;
			}
			else {
				accelX = 0;
				accelZ = 0;
			}
		}
		else {
			length = ApproximateVectorLength(velX, 0, velZ);
			topSpeed = MulDiv64(0x1400, mech->m_topSpeed, 2);
			if (length > 0 && topSpeed > 0 && mech->m_jumpThrust > 0) {
				topSpeed2 = FixedMul16(topSpeed, topSpeed);
				a = mech->m_jumpThrust - FixedDiv16(mech->m_jumpThrust, topSpeed) / 3;
				c = topSpeed2 - topSpeed * 3 / 4;
				a = FixedDiv16(a, c);
				b = mech->m_jumpThrust - FixedMul16(a, topSpeed2);
				b = FixedDiv16(b, topSpeed);
				drag = -FixedMul16(b + FixedMul16(a, length), length);
				dragX = MulDiv64(drag, velX, length);
				dragZ = MulDiv64(drag, velZ, length);
			}
			else {
				dragX = 0;
				dragZ = 0;
			}
		}

		drag = 0;
		dx = dy = dz = 0;

		if (mech->m_player->m_steering->m_jumpJetEnabled && mech->m_jumpFuel > 0 && mech->m_powerState == 2) {
			velX = mech->m_velocityX;
			velZ = mech->m_velocityZ;
			if (velY > 0) {
				drag = FixedMul16((g_gravity - mech->m_jumpThrust) * 0xe24, velY) / g_jumpJetDrag;
			}

			accelY += mech->m_jumpThrust + drag;
			if (FIXED_IS_NONZERO(mech->m_player->m_steering->m_turn)) {
				if (velY <= 0) {
					accelY = 0;
				}
				else {
					accelY = -g_gravity;
				}
			}
			else if (mech->m_player->m_steering->m_jumpJetFireLeft) {
				if (velY <= 0) {
					accelY = 0;
				}
				else {
					accelY = -g_gravity;
				}

				accelX += -FixedMul16(mech->m_player->m_headingCos, mech->m_jumpThrust) + dragX;
				accelZ += dragZ + FixedMul16(mech->m_player->m_headingSin, mech->m_jumpThrust);
			}
			else if (mech->m_player->m_steering->m_jumpJetFireRight) {
				if (velY <= 0) {
					accelY = 0;
				}
				else {
					accelY = -g_gravity;
				}

				accelX += dragX + FixedMul16(mech->m_player->m_headingCos, mech->m_jumpThrust);
				accelZ += -FixedMul16(mech->m_player->m_headingSin, mech->m_jumpThrust) + dragZ;
			}
			else if (mech->m_player->m_steering->m_jumpJetFireForward) {
				if (velY <= 0) {
					accelY = 0;
				}
				else {
					accelY = -g_gravity;
				}

				accelX += dragX + FixedMul16(mech->m_player->m_headingSin, mech->m_jumpThrust);
				accelZ += dragZ + FixedMul16(mech->m_player->m_headingCos, mech->m_jumpThrust);
			}
			else if (mech->m_player->m_steering->m_jumpJetFireBackward) {
				if (velY <= 0) {
					accelY = 0;
				}
				else {
					accelY = -g_gravity;
				}

				accelX += -FixedMul16(mech->m_player->m_headingSin, mech->m_jumpThrust) + dragX;
				accelZ += -FixedMul16(mech->m_player->m_headingCos, mech->m_jumpThrust) + dragZ;
			}
		}
		else if (velY == 0 && mech->m_player->m_onGround) {
			accelY = 0;
		}

		IntegrateMidpoint(&dx, &velX, accelX, g_deltaTime);
		IntegrateMidpoint(&dy, &velY, accelY, g_deltaTime);
		IntegrateMidpoint(&dz, &velZ, accelZ, g_deltaTime);
		if (velX < 0x1000 && velX > -0x1000) {
			velX = 0;
		}
		if (velZ < 0x1000 && velZ > -0x1000) {
			velZ = 0;
		}

		mech->m_newVelocityX = velX;
		mech->m_newVelocityY = velY;
		mech->m_newVelocityZ = velZ;
		posX = mech->m_player->m_position.m_x;
		posY = mech->m_player->m_position.m_y;
		posZ = mech->m_player->m_position.m_z;
		hitPlayer = NULL;
		mech->m_player->m_collidedWith = -1;

		if (MoveMechWithCollisions(mech, &hitShape, &hitPlayer, dx, dy, dz, &posX, &posY, &posZ)) {
			dx = posX - mech->m_player->m_position.m_x;
			dy = posY - mech->m_player->m_position.m_y;
			dz = posZ - mech->m_player->m_position.m_z;
			velX = mech->m_velocityX;
			velY = mech->m_velocityY;
			velZ = mech->m_velocityZ;
			savedCollisionTicks = mech->m_collisionTicks;
#ifdef MW2_TOPPLING_MECHS
			if (mech->m_flags2 & 4) {
				blocked = TRUE;
			}
#endif

			if (MoveMechWithCollisions(mech, &hitShape2, &hitPlayer, dx, dy, dz, &posX2, &posY2, &posZ2)) {
				if (hitShape2 != hitShape) {
					posX = mech->m_player->m_position.m_x;
					posY = mech->m_player->m_position.m_y;
					posZ = mech->m_player->m_position.m_z;
				}

				velX = mech->m_velocityX = velX * 2;
				velY = mech->m_velocityY = velY * 2;
				velZ = mech->m_velocityZ = velZ * 2;
			}

			mech->m_collisionTicks = savedCollisionTicks;
			if (mech->m_powerState == 4) {
				KnockMechOver(mech);
				mech->m_player->m_onGround = 1;
				return;
			}

			g_groundNormalX = g_groundNormalY = g_groundNormalZ = 0;
			mech->m_player->m_groundHeight = GetTerrainHeight(posX, posY, posZ);
			height = posY - mech->m_height - mech->m_player->m_groundHeight;

			if (g_isNetworkGame && g_segmentNormalY > FIXED_LITERAL(0xddb4, 0.866f) && hitPlayer) {
				SendCollisionMsg(hitPlayer->m_index, g_segmentNormalX, g_segmentNormalY, g_segmentNormalZ);
				if (isLocal && g_inCockpitView && !g_collisionSoundPlayed) {
					g_collisionSoundPlayed = 1;
					impact = ApproximateVectorLength(mech->m_newVelocityX, mech->m_newVelocityY, mech->m_newVelocityZ);
					if (impact > FIXED_LITERAL(200000, 3.0693676f)) {
						sound2 = 0xf0;
						volume2 = impact;
						if (volume2 > FIXED_LITERAL(1500000, 23.020258f)) {
							volume2 = FIXED_LITERAL(1500000, 23.020258f);
						}

						volume2 = MulDiv64(200, volume2, 1500000);
						PlaySoundEffect(sound2, volume2, 0x40, 5, 0x32);
					}
				}
			}
			else if (g_segmentNormalY > FIXED_LITERAL(0xb505, 0.7071f) && height < 1000 && height > -10000) {
				mech->m_collisionTicks = 0;
				height = -1;
			}
			else {
				if (isLocal && g_inCockpitView && !g_collisionSoundPlayed) {
					g_collisionSoundPlayed = 1;
					impact = ApproximateVectorLength(mech->m_newVelocityX, mech->m_newVelocityY, mech->m_newVelocityZ);
					if (impact > FIXED_LITERAL(200000, 3.0693676f)) {
						if (hitPlayer) {
							if (g_isNetworkGame) {
								SendCollisionMsg(
									hitPlayer->m_index,
									g_segmentNormalX,
									g_segmentNormalY,
									g_segmentNormalZ
								);
							}

							sound = 0xf0;
						}
						else if (hitShape && (hitShape->m_kind & 0x200)) {
							sound = 200;
						}
						else {
							sound = 0xe5;
						}

						volume = impact;
						if (volume > 1500000) {
							volume = 1500000;
						}

						volume = MulDiv64(200, volume, 1500000);
						PlaySoundEffect(sound, volume, 0x40, 5, 0x32);
						PlayPlayerHitFeedback(g_segmentNormalX, g_segmentNormalY, g_segmentNormalZ);
					}
				}

				if (hitPlayer) {
					DamageMechsInCollision(mech, hitPlayer->m_mech);
				}
				else {
					DamageMechHittingShape(mech, hitShape);
				}
			}
		}
		else {
			if (isLocal) {
				g_collisionSoundPlayed = 0;
			}

			g_groundNormalX = g_groundNormalY = g_groundNormalZ = 0;
			mech->m_player->m_groundHeight = GetTerrainHeight(posX, posY, posZ);
			height = posY - mech->m_height - mech->m_player->m_groundHeight;
		}

		mech->m_player->m_onGround = 0;
		if (height > mech->m_height) {
			mech->m_player->m_animFlags &= ~1;
			mech->m_player->m_animFlags |= 4;
			if (isLocal && g_unk0x100a2c00) {
				g_unk0x100a2bfc = 1;
			}
		}
		else {
			mech->m_player->m_animFlags &= ~4;
			if (height <= 0) {
				mech->m_player->m_onGround = 1;
				if (FIXED_IS_NEGATIVE(height)) {
					if (velY < FIXED_LITERAL(-0x56276, -5.384613f)) {
						if (mech->m_powerState == 4) {
							KnockMechOver(mech);
							return;
						}
						else {
							PlayMechLanding(mech, velY);
						}
					}

					if (velY < FIXED_LITERAL(-0x102762, -16.15384f) && g_difficulty->m_collisionDamage) {
						damage = FixedDiv16(velY + 0x102762, -0x204ec4) * 50;
						ApplyDamageToMech(g_localPlayerId, mech, damage, 8);
						ApplyDamageToMech(g_localPlayerId, mech, damage, 7);
					}

					mech->m_velocityY = velY = 0;
					posY = mech->m_player->m_groundHeight + mech->m_height;
				}
			}
		}

		if ((g_groundNormalX || g_groundNormalZ) && mech->m_player->m_onGround) {
			slope = FixedMul16(mech->m_player->m_headingCos, g_groundNormalZ) +
					FixedMul16(mech->m_player->m_headingSin, g_groundNormalX);
			if (slope > g_slideSlope || slope < -g_slideSlope) {
				mech->m_speed.m_value += FixedMul16(FixedMul16(g_gravity, slope), g_deltaTime);
			}
		}

#ifdef MW2_REMOTE_MECHS_STAY
		if (!g_netRole || !(mech->m_player->m_flags & 1) || isLocal) {
			if (mech->m_player->m_type == c_playerTypeTruck) {
				posY = mech->m_height;
			}

			mech->m_player->m_position.m_x = posX;
			mech->m_player->m_position.m_y = posY;
			mech->m_player->m_position.m_z = posZ;
			mech->m_player->m_heading += mech->m_turnRate.m_value * g_deltaTime / 0xb5;
			mech->m_player->m_heading %= 0x1680000;
			mech->m_velocityX = velX;
			mech->m_velocityY = velY;
			mech->m_velocityZ = velZ;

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
		}
#else
#ifdef MW2_NETWORK_HEIGHTS_LOCAL
		if (!g_isNetworkGame) {
			if (mech->m_player->m_type == c_playerTypeTruck) {
				posY = mech->m_height;
			}
			if (mech->m_player->m_type == 8) {
				AdjustHeightByThrottle(mech->m_player, &posY);
			}
		}

#endif
		mech->m_player->m_position.m_x = posX;
		mech->m_player->m_position.m_y = posY;
		mech->m_player->m_position.m_z = posZ;
		mech->m_player->m_heading += mech->m_turnRate.m_value * g_deltaTime / 0xb5;
		mech->m_player->m_heading %= 0x1680000;
		mech->m_velocityX = velX;
		mech->m_velocityY = velY;
		mech->m_velocityZ = velZ;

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
#endif
#ifdef MW2_TOPPLING_MECHS
		// A mech that has lost a leg (m_flags2 bit 2) topples: on the ground it pitches over at
		// m_fallRate degrees a second, accelerating, until its torso or its pitch object reaches the
		// terrain, lowering its height as it goes; in the air it pitches back upright.
		if ((mech->m_flags2 & 4) && mech->m_player->m_onGround && (!g_isNetworkGame || isLocal)) {
			if (mech->m_torsoObj) {
				bound = GetShapeBounds(GetObjShape(mech->m_torsoObj), &shapeX, &shapeY, &shapeZ);
				GetObjPosition(mech->m_torsoObj, &shapeX, &shapeY, &shapeZ);
				shapeY -= FIXED_SHR(bound, 1);
				ground = GetTerrainHeight(shapeX, shapeY, shapeZ);
				if (ground >= shapeY) {
					blocked = TRUE;
				}
			}

			if (mech->m_pitchObj && !blocked) {
				bound = GetShapeBounds(GetObjShape(mech->m_pitchObj), &shapeX, &shapeY, &shapeZ);
				GetObjPosition(mech->m_pitchObj, &shapeX, &shapeY, &shapeZ);
				shapeY -= FIXED_SHR(bound, 1);
				ground = GetTerrainHeight(shapeX, shapeY, shapeZ);
				if (ground >= shapeY) {
					blocked = TRUE;
				}
			}

			if (!blocked) {
				MechScalar fromX;
				MechScalar fromY;
				MechScalar fromZ;
				MechScalar toX;
				MechScalar toY;
				MechScalar toZ;
				MechScalar fallPitch;
				MechScalar oldFallPitch;
				MechScalar fallRate;
				MechScalar moveX;
				MechScalar moveY;
				MechScalar moveZ;
				Matrix matrix;

				fromX = toX = 0;
				fromZ = toZ = 0;
				fromY = toY = mech->m_standingHeight;
				fallPitch = oldFallPitch = mech->m_fallPitch;
				fallRate = mech->m_fallRate;
				IntegrateMidpoint(&fallPitch, &fallRate, FIXED_CONST(100), g_deltaTime);
				fallPitch %= 0x1680000;
				if ((fallRate > 0 && mech->m_fallRate > 0) || (fallRate < 0 && mech->m_fallRate < 0) ||
					(mech->m_fallPitch > -FIXED_CONST(5) && mech->m_fallPitch < FIXED_CONST(5))) {
					mech->m_fallPitch = fallPitch;
					mech->m_fallRate = fallRate;
					pitchStep = mech->m_fallPitch - mech->m_player->m_pitch;
					mech->m_player->m_pitch += pitchStep;
					RotateObj(mech->m_player->m_obj, pitchStep, 0, 0, 0);

					BuildMatrix(&matrix, oldFallPitch, 0, 0, 0, 0, 0);
					RotatePoint(&matrix, &fromX, &fromY, &fromZ);
					BuildMatrix(&matrix, mech->m_fallPitch, 0, 0, 0, 0, 0);
					RotatePoint(&matrix, &toX, &toY, &toZ);
					moveX = toX - fromX;
					moveY = toY - fromY;
					moveZ = toZ - fromZ;
					MoveObj(mech->m_player->m_obj, moveX, moveY, moveZ);

					BuildMatrix(&matrix, 0, mech->m_player->m_heading, 0, 0, 0, 0);
					RotatePoint(&matrix, &moveX, &moveY, &moveZ);
					mech->m_height = toY;
					mech->m_player->m_position.m_x += moveX;
					mech->m_player->m_position.m_y += moveY;
					mech->m_player->m_position.m_z += moveZ;
				}
			}
		}
		else if (
			(mech->m_flags2 & 4) && !mech->m_player->m_onGround && mech->m_fallPitch && (!g_isNetworkGame || isLocal)
		) {
			MechScalar eyeX;
			MechScalar eyeY;
			MechScalar eyeZ;
			MechScalar landPitchStep;
			Matrix landMatrix;

			eyeX = eyeZ = 0;
			eyeY = mech->m_standingHeight;
			if (mech->m_fallRate >= 0) {
				mech->m_fallRate = -FIXED_CONST(25);
			}

			if (mech->m_fallPitch <= 0) {
				mech->m_player->m_pitch -= mech->m_fallPitch;
				mech->m_fallPitch = 0;
			}
			else {
				IntegrateMidpoint(&mech->m_fallPitch, &mech->m_fallRate, -FIXED_CONST(100), g_deltaTime);
			}

			landPitchStep = mech->m_fallPitch - mech->m_player->m_pitch;
			mech->m_player->m_pitch += landPitchStep;
			BuildMatrix(&landMatrix, mech->m_fallPitch, 0, 0, 0, 0, 0);
			RotatePoint(&landMatrix, &eyeX, &eyeY, &eyeZ);
			mech->m_height = eyeY;
			RotateObj(mech->m_player->m_obj, landPitchStep, 0, 0, 0);
		}

#endif
		if (isLocal) {
			UpdateAimDistance(mech->m_player);
		}

		pitch = FIXED_SHR(mech->m_torsoPitch.m_value, 1);
		if (mech->m_pitchObj) {
#ifdef MW2_TOPPLING_MECHS
			MechScalar objZ;
			MechScalar angle;
			MechScalar objY;
			MechScalar eyeAngleX;
			MechScalar eyeAngleY;
			MechScalar eyeAngleZ;
			Ray ray;
			MechScalar rayLength;
			MechScalar savedTorsoPitch;
			MechScalar objX;

			// A toppling mech aims from its eye's pitch, not its torso's alone.
			if (mech->m_flags2 & 4) {
				GetObjWorldAngles(mech->m_player->m_eyeObj, &eyeAngleX, &eyeAngleY, &eyeAngleZ);
				savedTorsoPitch = mech->m_torsoPitch.m_value;
				mech->m_torsoPitch.m_value -= eyeAngleX;
			}

#endif
			BuildAimRay(mech->m_player, &ray);
#ifdef MW2_TOPPLING_MECHS
			if (mech->m_flags2 & 4) {
				mech->m_torsoPitch.m_value = savedTorsoPitch;
			}

#endif
			rayLength = GetAimRange(mech->m_player);
			SetRayLength(&ray, rayLength);
			GetObjPosition(mech->m_pitchObj, &objX, &objY, &objZ);
			objX = ray.m_x1 - objX;
			objY = ray.m_y1 - objY;
			objZ = ray.m_z1 - objZ;
			angle = FixedDiv29(objY, ApproximateVectorLength(objX, objY, objZ));
			angle = -FixedAsin(angle) - pitch;
			SetObjRotation(mech->m_pitchObj, angle, 0, 0, 0);
		}

		if (mech->m_torsoObj) {
			if (mech->m_flags & 0x2000) {
				mech->m_player->m_torsoPitch = pitch;
			}
			else {
				mech->m_player->m_torsoPitch = 0;
			}

			mech->m_player->m_torsoTwist = mech->m_torsoTwist.m_value;
			mech->m_player->m_torsoRoll = 0;
			SetObjRotation(
				mech->m_torsoObj,
				mech->m_player->m_torsoPitch,
				mech->m_player->m_torsoTwist,
				mech->m_player->m_torsoRoll,
				1
			);
		}

		UpdateObj(mech->m_player->m_obj);
	}

	heading = mech->m_player->m_heading;
	mech->m_player->m_headingSin = FixedSin(heading) >> 13;
	mech->m_player->m_headingCos = FixedCos(heading) >> 13;
}
#endif

// How close to the legs a recentering torso snaps to them (16.16 degrees).
#ifdef MW2_TORSO_SNAP_ONE_DEGREE
#define TORSO_SNAP_RANGE 0x10000
#else
#define TORSO_SNAP_RANGE 0x40000
#endif

// Runs p_mech's systems for the tick: the cockpit keys of a running mech (eject, view and display
// keys, the autopilot, the throttle), its jump jets and their fuel, the turn rate, the torso's
// recentering, the MASC (which can fail), the heat, and the power state machine: starting up,
// running, shut down, destroyed (exploding until the timer runs out) and ejecting.
// Every player type's late update (PlayerType::m_lateUpdateFn).
// The ATI, S3, PowerVR and 3Dfx editions declare the message text in the block that shows it, where
// VC++ 2.2 and 4.1 let it share the frame with a scalar local.
// FUNCTION: MW2 0x100180cd
// FUNCTION: MW2GBL 0x1006eb4f
// FUNCTION: MW2PREMERCS 0x10044600
// FUNCTION: MW2MATROX 0x1000e721
// FUNCTION: MW23DFX 0x1001a180
// FUNCTION: MW2ATI 0x1001a530
// FUNCTION: MW2S3 0x10043250
// FUNCTION: MW2POWERVR 0x10019450
void LateUpdateMech(Mech* p_mech)
{
	MechScalar throttle;
	MechS32 isLocal;
	MechScalar cosine;
	MechS32 jumping;
	MechScalar turn;
	MechScalar speed;
	MechScalar dx;
	Mech* mech;
	MechScalar dy;
	MechScalar dz;
	MechScalar turnRate;
	MechS32 active;
	MechScalar previousDegrees;
	MechScalar degrees;
	MechScalar heading;
	MechScalar z;
	MechScalar y;
	MechScalar x;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	MechChar text[40];
#endif
	MechScalar delta;

	jumping = 0;
	speed = 0;
	turnRate = 0;
	turn = 0;
	cosine = 0;
	throttle = 0;
	active = TRUE;
	mech = p_mech;

	if (mech->m_flags & 0x200) {
		return;
	}

	isLocal = mech->m_player->m_index == g_localPlayerId;
	if (mech->m_player->m_flags & 1) {
		active = FALSE;
	}

	if (mech->m_powerState == 2) {
		UpdateWeaponFireState(mech);
#ifdef MW2_GROUP_CYCLE_NOT_FIRING
		if (mech->m_player->m_steering->m_weaponCycleGroup && isLocal &&
			mech->m_player->m_steering->m_weaponFireGroup) {
			CycleLocalWeaponGroup();
		}
#endif
	}

	if (g_debugSlot >= 0 && g_debugSection >= 0 && mech->m_player->m_index == g_localPlayerId) {
		DestroyCriticalSlot(-1, mech, g_debugSection, g_debugSlot, 0);
		g_debugSlot = -1;
	}

	UpdateAI(mech->m_player);

	if ((!g_isNetworkGame || isLocal) && mech->m_powerState == 2) {
		if (mech->m_player->m_steering->m_selfDestruct) {
			mech->m_stateTime = g_currentClock + 0x16a;
			mech->m_powerState = 7;
			if (isLocal) {
				PlayCockpitSound(4, -1);
			}

			mech->m_player->m_steering->m_selfDestruct = 0;
		}

		if (mech->m_player->m_steering->m_advanceNav) {
			CycleNavTarget(mech->m_player, 1, 0);
			mech->m_player->m_steering->m_advanceNav = 0;
		}

		if (mech->m_player->m_steering->m_previousNav) {
			CycleNavTarget(mech->m_player, -1, 0);
			mech->m_player->m_steering->m_previousNav = 0;
		}

		if (mech->m_player->m_steering->m_resetNav) {
			CycleNavTarget(mech->m_player, 0, 0);
			mech->m_player->m_steering->m_resetNav = 0;
		}

		if (mech->m_player->m_steering->m_advanceTarget) {
			CycleTarget(mech->m_player, 1, 8);
			mech->m_player->m_steering->m_advanceTarget = 0;
		}

		if (mech->m_player->m_steering->m_previousTarget) {
			CycleTarget(mech->m_player, -1, 8);
			mech->m_player->m_steering->m_previousTarget = 0;
		}

		// Clears 0x34, not 0x35.
		if (mech->m_player->m_steering->m_resetTarget) {
			CycleTarget(mech->m_player, 0, 8);
			mech->m_player->m_steering->m_previousTarget = 0;
		}

		if (mech->m_player->m_steering->m_nearestEnemy) {
			TargetNearestEnemy();
			mech->m_player->m_steering->m_nearestEnemy = 0;
		}

		if (mech->m_player->m_steering->m_targetFriendly) {
			CycleFriendlyTarget(1);
			mech->m_player->m_steering->m_targetFriendly = 0;
		}

		if (mech->m_player->m_steering->m_targetLastShot) {
			mech->m_player->m_steering->m_targetLastShot = 0;
		}

		if (mech->m_player->m_steering->m_nextObjective) {
			CycleTarget(mech->m_player, 1, 0x10008);
			mech->m_player->m_steering->m_nextObjective = 0;
		}

		if (mech->m_player->m_steering->m_advanceGamething) {
			CycleGameThingTarget(1);
			mech->m_player->m_steering->m_advanceGamething = 0;
		}

		if (mech->m_player->m_steering->m_previousGamething) {
			CycleGameThingTarget(-1);
			mech->m_player->m_steering->m_previousGamething = 0;
		}

		// Clears 0x3d, not 0x3e.
		if (mech->m_player->m_steering->m_resetGamething) {
			CycleGameThingTarget(0);
			mech->m_player->m_steering->m_previousGamething = 0;
		}

		if (mech->m_player->m_steering->m_advanceGamepiece) {
			CycleGamePieceTarget(1);
			mech->m_player->m_steering->m_advanceGamepiece = 0;
		}

		if (mech->m_player->m_steering->m_previousGamepiece) {
			CycleGamePieceTarget(-1);
			mech->m_player->m_steering->m_previousGamepiece = 0;
		}

		// Clears 0x40, not 0x41.
		if (mech->m_player->m_steering->m_resetGamepiece) {
			CycleGamePieceTarget(0);
			mech->m_player->m_steering->m_previousGamepiece = 0;
		}

		if (mech->m_player->m_steering->m_targetReticle) {
			TargetAtReticle();
			mech->m_player->m_steering->m_targetReticle = 0;
		}

		if (!(mech->m_player->m_targetInfo.m_target & 0x1000)) {
			UpdateTarget(mech->m_player);
		}

		UpdateWeaponLock(mech);

		if ((FIXED_IS_NONZERO(mech->m_player->m_steering->m_legsPanDelta) || g_feetToTorso) && mech->m_autopilot) {
			mech->m_player->m_steering->m_autopilot = 1;
		}

		if (mech->m_player->m_steering->m_autopilot) {
			if (!mech->m_autopilot) {
				mech->m_autopilot = 1;
				if (mech->m_player->m_index == g_localPlayerId) {
					PlayCockpitSound(0x1d, 1);
				}
			}
			else {
				mech->m_autopilot = 0;
				if (mech->m_player->m_index == g_localPlayerId) {
					PlayCockpitSound(0x1d, 2);
				}
			}
		}

		mech->m_player->m_steering->m_autopilot = 0;
		if (!mech->m_player->m_aiMode && !mech->m_autopilot) {
			mech->m_player->m_steering->m_turn = mech->m_player->m_steering->m_legsPanDelta;
		}

		if (!mech->m_player->m_aiMode) {
			RunAutopilot(mech);
		}

#ifdef MW2_FLOAT_SCALARS
		if (mech->m_player->m_steering->m_throttle == 0) {
			if (mech->m_player->m_aiMode != 2 &&
				(FIXED_IS_NONZERO(mech->m_player->m_steering->m_turn) || g_feetToTorso)) {
				mech->m_throttle.m_target = FIXED_RAW(0x480);
			}
			else {
				mech->m_throttle.m_target = FIXED_RAW(0x400);
			}
		}
		else {
			mech->m_throttle.m_target = mech->m_player->m_steering->m_throttle * mech->m_mobility + FIXED_RAW(0x400);
		}
#else
		mech->m_throttle.m_target = FixedMul16(mech->m_player->m_steering->m_throttle, mech->m_mobility) + 0x400;
		if (mech->m_player->m_aiMode != 2 && mech->m_throttle.m_target == 0x400 &&
			(mech->m_player->m_steering->m_turn || g_feetToTorso)) {
			mech->m_throttle.m_target = 0x480;
		}
#endif
	}

	UpdateMotion(mech->m_player);

	if (mech->m_jumpFuel == -2 && mech->m_player->m_steering->m_grantJumpJets) {
		mech->m_jumpFuel = 0x712;
		mech->m_jumpJets = 3;
		mech->m_jumpThrust = g_gravity * 3;
	}

	if (mech->m_jumpFuel >= 0) {
		if (mech->m_player->m_steering->m_jumpJetEnabled && mech->m_powerState == 2) {
			jumping = 1;
			if (!g_infiniteJumpFuel || !isLocal) {
				mech->m_jumpFuel -= g_deltaTime;
			}

			if (mech->m_jumpFuel <= 0) {
				mech->m_jumpFuel = 0;
			}
		}
		else if (mech->m_jumpFuel < 0x712) {
			mech->m_jumpFuel += g_deltaTime / 4;
		}
		else {
			mech->m_jumpFuel = 0x712;
		}
	}

	if (jumping) {
		turn = 0;
		if (mech->m_jumpFuel > 0) {
			FireJumpJetEffects(mech);
#ifdef MW2_FLOAT_SCALARS
			mech->m_deltaHeat += (MechFloat) g_deltaTime * mech->m_jumpJets * FIXED_RAW(0x180);
#else
			mech->m_deltaHeat += mech->m_jumpJets * g_deltaTime * 0x180;
#endif
			mech->m_player->m_animFlags &= ~4;
			mech->m_player->m_animFlags &= ~1;
			turn = (mech->m_player->m_steering->m_turn / 1024) * 90;
		}

		mech->m_turnRate.m_target = turn * 2;
	}
	else if (!(mech->m_player->m_animFlags & 4) && active) {
#ifdef MW2_FLOAT_SCALARS
		speed = mech->m_speed.m_value * 6.516f;
		if (speed || (isLocal && mech->m_mobility > 1e-07f)) {
			if (speed > 80) {
				speed = 80;
			}

			turn = (mech->m_player->m_steering->m_turn / 1024) * 90;
			cosine = FixedCos(speed);
			turnRate = cosine * turn;
#else
		speed = mech->m_speed.m_value / 10000;
		if (speed || (isLocal && mech->m_mobility > 0)) {
			if (speed > 0x50) {
				speed = 0x50;
			}

			turn = mech->m_player->m_steering->m_turn / 1024 * 90;
			cosine = FixedCos(speed << 16);
			turnRate = FixedMul29(turn, cosine);
#endif
			mech->m_turnRate.m_target = turnRate;
		}
		else {
			mech->m_turnRate.m_target = 0;
		}
	}
	else if (!mech->m_autopilot) {
		mech->m_turnRate.m_target = 0;
	}

	if (isLocal && g_feetToTorso) {
#ifdef MW2_FLOAT_SCALARS
		heading = mech->m_player->m_heading;
		degrees = heading;
		if (degrees > 180) {
			heading = -(360 - heading);
			degrees = heading;
		}
		else if (degrees < -180) {
			heading += 360;
			degrees = heading;
		}

		previousDegrees = g_recenterLastHeading;
		if (previousDegrees > 180) {
			g_recenterLastHeading = -(360 - g_recenterLastHeading);
			previousDegrees = g_recenterLastHeading;
		}
		else if (previousDegrees < -180) {
			g_recenterLastHeading += 360;
			previousDegrees = g_recenterLastHeading;
		}

		if (degrees > 90 && previousDegrees < -90) {
			heading = -(360 - heading);
		}
		else if (previousDegrees > 90 && degrees < -90) {
			heading += 360;
		}

		delta = heading - g_recenterLastHeading;
		if (mech->m_torsoTwist.m_value > -1 && mech->m_torsoTwist.m_value < 1) {
			mech->m_turnRate.m_value = mech->m_turnRate.m_target = 0;
			mech->m_torsoTwist.m_value = mech->m_torsoTwist.m_target = 0;
			g_localSteering.m_torsoPanReset = 1;
			mech->m_player->m_steering->m_torsoPan = 0;
			g_feetToTorso = 0;
		}
		else if (mech->m_torsoTwist.m_value > 1e-07f) {
			mech->m_turnRate.m_target = 55;
			if (delta) {
				mech->m_torsoTwist.m_value = mech->m_torsoTwist.m_target = mech->m_torsoTwist.m_value - delta;
			}
		}
		else {
			mech->m_turnRate.m_target = -55;
			if (delta) {
				mech->m_torsoTwist.m_value = mech->m_torsoTwist.m_target = mech->m_torsoTwist.m_value - delta;
			}
		}
#else
		heading = mech->m_player->m_heading;
		degrees = heading >> 16;
		if (degrees > 180) {
			heading = -(0x1680000 - heading);
			degrees = heading >> 16;
		}
		else if (degrees < -180) {
			heading += 0x1680000;
			degrees = heading >> 16;
		}

		previousDegrees = g_recenterLastHeading >> 16;
		if (previousDegrees > 180) {
			g_recenterLastHeading = -(0x1680000 - g_recenterLastHeading);
			previousDegrees = g_recenterLastHeading >> 16;
		}
		else if (previousDegrees < -180) {
			g_recenterLastHeading += 0x1680000;
			previousDegrees = g_recenterLastHeading >> 16;
		}

		if (degrees > 90 && previousDegrees < -90) {
			heading = -(0x1680000 - heading);
		}
		else if (previousDegrees > 90 && degrees < -90) {
			heading += 0x1680000;
		}

		delta = heading - g_recenterLastHeading;
		if (mech->m_torsoTwist.m_value > -TORSO_SNAP_RANGE && mech->m_torsoTwist.m_value < TORSO_SNAP_RANGE) {
			mech->m_turnRate.m_value = mech->m_turnRate.m_target = 0;
			mech->m_torsoTwist.m_value = mech->m_torsoTwist.m_target = 0;
			g_localSteering.m_torsoPanReset = 1;
			mech->m_player->m_steering->m_torsoPan = 0;
			g_feetToTorso = 0;
		}
		else if (mech->m_torsoTwist.m_value > 0) {
			mech->m_turnRate.m_target = 0x370000;
			if (delta) {
				mech->m_torsoTwist.m_value = mech->m_torsoTwist.m_target = mech->m_torsoTwist.m_value - delta;
			}
		}
		else {
			mech->m_turnRate.m_target = -0x370000;
			if (delta) {
				mech->m_torsoTwist.m_value = mech->m_torsoTwist.m_target = mech->m_torsoTwist.m_value - delta;
			}
		}
#endif

#ifdef MW2_RECENTER_NO_RETEST
		// isLocal holds here: the ATI and 3Dfx editions and the early Mercenaries build don't test it again.
		g_recenterLastHeading = mech->m_player->m_heading;
#else
		if (isLocal) {
			g_recenterLastHeading = mech->m_player->m_heading;
		}
#endif
	}

	if (active) {
#ifdef MW2_FLOAT_SCALARS
		throttle = mech->m_throttle.m_value - FIXED_RAW(0x400);
		if (throttle < FIXED_RAW(0x20)) {
			mech->m_speed.m_target = 0;
		}
		else {
			throttle = mech->m_topSpeed * throttle;
			if (mech->m_player->m_motionState == 2) {
				throttle /= -2;
			}

			mech->m_speed.m_target = throttle;
		}
#else
		throttle = mech->m_throttle.m_value - 0x400;
		if (throttle < 0x20) {
			throttle = 0;
		}

		mech->m_speed.m_target = mech->m_topSpeed * throttle;
		if (mech->m_speed.m_target && mech->m_player->m_motionState == 2) {
			mech->m_speed.m_target >>= 1;
			mech->m_speed.m_target *= -1;
		}
#endif

		if (!jumping && (mech->m_player->m_animFlags & 2)) {
			if (g_mascEngaged && isLocal && g_currentClock - g_lastMascRoll > 0xb5) {
				g_lastMascRoll = g_currentClock;
				if (RandomIntBelow(0x3c) == 12 && !g_difficulty->m_invulnerable && mech->m_powerState == 2) {
#ifdef MW2_BLOCK_SCOPED_LOCALS
					MechChar text[40];

#endif
					sprintf(text, "MASC malfunction.");
					ShowInGameMessage(text, 1, 0x16a, 0x32);
					PlaySoundEffect(0xc9, 100, 0x40, 5, 0x50);
#ifdef MW2_FLOAT_SCALARS
					mech->m_heat += (MechFloat) (mech->m_heat / 4);
#else
					mech->m_heat += mech->m_heat >> 2;
#endif
					g_mascEngaged = 0;
				}
			}

			if (mech->m_speed.m_target > mech->m_speed.m_value) {
				mech->m_speed.m_duration = FIXED_LITERAL(0x5a, 90.5f);
			}
			else {
				mech->m_speed.m_duration = FIXED_LITERAL(0x5a, 90.5f);
			}

			if (g_mascEngaged && mech->m_player->m_index == g_localPlayerId) {
				mech->m_speed.m_target += FIXED_SHR(mech->m_speed.m_target, 1);
			}
		}

		if (!g_feetToTorso && (isLocal || !g_isNetworkGame)) {
			mech->m_torsoTwist.m_target = mech->m_player->m_steering->m_torsoPan;
		}

		if (mech->m_torsoTwist.m_target > mech->m_maxTorsoTwist) {
			mech->m_torsoTwist.m_target = mech->m_maxTorsoTwist;
			mech->m_player->m_steering->m_torsoPan = mech->m_maxTorsoTwist;
			mech->m_player->m_steering->m_torsoPanSet = 1;
		}
		else if (mech->m_torsoTwist.m_target < -mech->m_maxTorsoTwist) {
			mech->m_torsoTwist.m_target = -mech->m_maxTorsoTwist;
			mech->m_player->m_steering->m_torsoPan = -mech->m_maxTorsoTwist;
			mech->m_player->m_steering->m_torsoPanSet = 1;
		}

		if (isLocal || !g_isNetworkGame) {
			mech->m_torsoPitch.m_target = mech->m_player->m_steering->m_torsoTilt;
		}

#ifdef MW2_FLOAT_SCALARS
		mech->m_deltaHeat += (mech->m_throttle.m_value - FIXED_RAW(0x400)) * mech->m_cooling / FIXED_RAW(0x2800);
#else
		mech->m_deltaHeat += MulDiv64(mech->m_throttle.m_value - 0x400, mech->m_cooling, 0x2800);
#endif
	}

	if (mech->m_powerState != 2) {
		StopMotion(mech->m_player);
		mech->m_throttle.m_target = FIXED_RAW(0x400);
		mech->m_speed.m_target = 0;
		mech->m_torsoTwist.m_target = 0;
		mech->m_turnRate.m_target = 0;
		mech->m_torsoPitch.m_target = 0;
		mech->m_player->m_steering->m_throttle = 0;
		mech->m_player->m_steering->m_throttleSet = 1;
		mech->m_player->m_steering->m_jumpJetEnabled = 0;
		mech->m_player->m_steering->m_jumpJetFireLeft = 0;
		mech->m_player->m_steering->m_jumpJetFireRight = 0;
		mech->m_player->m_steering->m_jumpJetFireForward = 0;
		mech->m_player->m_steering->m_jumpJetFireBackward = 0;
		mech->m_player->m_steering->m_weaponFire = 0;
		mech->m_player->m_steering->m_weaponCycle = 0;
		mech->m_player->m_steering->m_legsPanMinus = 0;
		mech->m_player->m_steering->m_legsPanPlus = 0;
		mech->m_player->m_steering->m_reverse = 0;
		mech->m_player->m_steering->m_advanceNav = 0;
		mech->m_player->m_steering->m_autopilot = 0;
		if (mech->m_player->m_index == g_localPlayerId) {
			ReleaseWeaponTriggers(mech);
		}
	}

	CalculateHeat(mech);

	switch (mech->m_powerState) {
	case 7:
		if (mech->m_stateTime < g_currentClock) {
			EjectPlayer(mech, 0);
		}
		break;
	case 0:
		mech->m_stateTime = g_currentClock + RandomIntBelow(0x16a) + 0x43e;
		mech->m_powerState = 1;
		mech->m_player->m_flags &= ~0x2000;
		dx = mech->m_player->m_position.m_x - g_eyepoint->m_x;
		dy = mech->m_player->m_position.m_y - g_eyepoint->m_y;
		dz = mech->m_player->m_position.m_z - g_eyepoint->m_z;
		if (GetPlayerSide(mech->m_player->m_index) == 1) {
			if (g_players[g_localPlayerId]->m_flags & 0x2000) {
				PlaySoundAt(dx, dy, dz, 0x104, g_inCockpitView);
			}
		}
		else {
			PlaySoundAt(dx, dy, dz, 0xf7, !g_inCockpitView);
		}
		break;
	case 1:
		if (mech->m_stateTime < g_currentClock) {
			mech->m_powerState = 2;
			mech->m_player->m_flags |= 0x2000;
			if (!g_mechPoweredUp) {
				g_mechPoweredUp = 1;
			}
		}
		break;
	case 2:
		if (mech->m_player->m_flags & 0x10) {
			mech->m_player->m_flags &= ~0x10;
			mech->m_player->m_flags |= 0x2000;
			if (GetPlayerSide(mech->m_player->m_index) == 1 && (g_players[g_localPlayerId]->m_flags & 0x2000)) {
				PlayCockpitSound(0x1a, -1);
			}
		}
		break;
	case 3:
		mech->m_player->m_flags |= 0x10;
		break;
	case 4:
		mech->m_player->m_flags &= ~0x2000;
		if (mech->m_stateTime == 0) {
			EmitWreckSmoke(mech);
			mech->m_stateTime = g_currentClock + 0x712;
			FUN_1001cdd1();
		}

		if (mech->m_stateTime > g_currentClock) {
			EmitWreckSmoke(mech);
		}
		else {
			mech->m_flags |= 0x200;
		}
		break;
	}

	if (mech->m_player->m_index == g_localPlayerId &&
		(mech->m_torsoTwist.m_value + FIXED_CONST(2) < mech->m_torsoTwist.m_target ||
		 mech->m_torsoTwist.m_value - FIXED_CONST(2) > mech->m_torsoTwist.m_target) &&
		g_inCockpitView) {
		x = mech->m_player->m_position.m_x - g_eyepoint->m_x;
		y = mech->m_player->m_position.m_y - g_eyepoint->m_y;
		z = mech->m_player->m_position.m_z - g_eyepoint->m_z;
		PlaySoundAt(x, y, z, 0x13c, g_inCockpitView);
	}

	if (!isLocal) {
		mech->m_player->m_flags &= ~1;
	}
}

// Handles the local mech's requests for the tick. A running mech (state 2) acts on the MASC and
// other system keys; a destroyed one (4) ends the mission once; an ejecting one (5) runs the
// ejection camera and then ends it. Except while destroyed or ejecting, a power request shuts the
// mech down, or powers up a shut-down mech that isn't overheating.
// FUNCTION: MW2 0x10019368
// FUNCTION: MW2GBL 0x1006fdea
// FUNCTION: MW2PREMERCS 0x100458c8
// FUNCTION: MW2MATROX 0x1000fb2d
// FUNCTION: MW23DFX 0x1001adf0
// FUNCTION: MW2ATI 0x1001b1a0
// FUNCTION: MW2S3 0x10043ec0
// FUNCTION: MW2POWERVR 0x1001a0c0
void UpdateLocalMech(Mech* p_mech)
{
	MechScalar dx;
	Mech* mech;
	MechScalar dy;
	MechScalar dz;
	MechChar text[40];

	if (p_mech) {
		mech = p_mech;
	}
	else {
		return;
	}

	switch (mech->m_powerState) {
	case 5:
		if (!g_ejectStarted) {
			mech->m_stateTime = g_currentClock + 0x389;
			g_ejectStarted++;
		}
		else if (mech->m_stateTime > g_currentClock) {
			SetViewMode(c_viewDrop);
		}
		else {
			g_localMechLost = 1;
		}
		break;
	case 4:
		if (!g_localMechDestroyed) {
			g_localMechDestroyed = 1;
			FlashZappedPalette();
			g_localMechLost = 1;
			SetViewMode(c_viewTrack);
		}
		break;
	case 2:
		if (g_manualWeaponCycle) {
			if (!mech->m_weaponCycleBlocked) {
				PlaySoundEffect(0xfd, 0x32, 0x40, 5, 0x32);
				SelectNextWeapon(mech);
			}

			g_manualWeaponCycle = 0;
		}

		if (mech->m_player->m_steering->m_weaponCycle && !mech->m_weaponCycleBlocked) {
			PlaySoundEffect(0xfd, 0x32, 0x40, 5, 0x32);
			g_manualWeaponCycle = 1;
			SelectNextWeapon(mech);
			g_manualWeaponCycle = 0;
		}

#ifdef MW2_GROUP_CYCLE_NOT_FIRING
		if (mech->m_player->m_steering->m_weaponCycleGroup && !mech->m_player->m_steering->m_weaponFireGroup) {
#else
		if (mech->m_player->m_steering->m_weaponCycleGroup) {
#endif
			CycleLocalWeaponGroup();
		}

		if (g_jettisonAmmoRequested) {
			g_jettisonAmmoRequested = 0;
			JettisonAmmo(mech);
		}

		if (g_toggleMascRequested) {
			g_toggleMascRequested = 0;
			if (mech->m_flags & 0x10) {
				if (g_mascEngaged) {
					g_mascEngaged = 0;
					PlaySoundEffect(0xca, 100, 0x40, 5, 0x50);
					PlayCockpitSound(0x1f, 0);
				}
				else {
					g_mascEngaged = 1;
					PlaySoundEffect(0xcb, 100, 0x40, 5, 0x50);
					PlayCockpitSound(0x1f, 1);
				}
			}
			else {
				sprintf(text, "Not equipped with MASC.");
				ShowInGameMessage(text, 1, 0x16a, 0x32);
			}
		}
	default:
		switch (g_powerRequest) {
		case 0:
			break;
		case 1:
			if ((!(mech->m_flags & 4) || (mech->m_flags & 8)) && mech->m_powerState == 3) {
				sprintf(text, "Powering up...");
				ShowInGameMessage(text, 1, 0x16a, 0x32);
				mech->m_powerState = 0;
				mech->m_player->m_flags &= ~0x10;
				g_powerRequest = 0;
			}
			break;
		case -1:
			if (mech->m_powerState != 3) {
				PlayCockpitSound(0xd, -1);
				dx = mech->m_player->m_position.m_x - g_eyepoint->m_x;
				dy = mech->m_player->m_position.m_y - g_eyepoint->m_y;
				dz = mech->m_player->m_position.m_z - g_eyepoint->m_z;
				PlaySoundAt(dx, dy, dz, 0xf2, g_inCockpitView);
				mech->m_powerState = 3;
				g_powerRequest = 0;
			}
			break;
		}
		break;
	}
}

// FUNCTION: MW2 0x1001975a
// FUNCTION: MW2GBL 0x100701dc
// FUNCTION: MW2PREMERCS 0x10045cce
// FUNCTION: MW2MATROX 0x1000ff1c
// FUNCTION: MW23DFX 0x1001b0f0
// FUNCTION: MW2ATI 0x1001b4a0
// FUNCTION: MW2S3 0x100441c0
// FUNCTION: MW2POWERVR 0x1001a3c0
void DrawMechCockpit(Mech* p_mech)
{
	Mech* mech;

	if (p_mech) {
		mech = p_mech;
	}
	else {
		return;
	}

	UpdateCockpit(mech);
}

// Runs ShutdownCockpitPanels for the local player's mech.
// FUNCTION: MW2 0x1001978e
// FUNCTION: MW2GBL 0x10070210
// FUNCTION: MW2PREMERCS 0x10045d02
// FUNCTION: MW2MATROX 0x1000ff50
// FUNCTION: MW23DFX 0x1001b100
// FUNCTION: MW2ATI 0x1001b4b0
// FUNCTION: MW2S3 0x100441d0
// FUNCTION: MW2POWERVR 0x1001a3d0
void ShutdownMech(Mech* p_mech)
{
	Mech* mech;

	mech = p_mech;
	if (!p_mech) {
		return;
	}

	if (mech->m_player->m_index == g_localPlayerId) {
		ShutdownCockpitPanels();
	}
}

// Allocates p_player's mech and sets it up.
// FUNCTION: MW2 0x100197ca
// FUNCTION: MW2GBL 0x1007024c
// FUNCTION: MW2PREMERCS 0x10045d3e
// FUNCTION: MW2MATROX 0x1000ff8c
// FUNCTION: MW23DFX 0x1001b120
// FUNCTION: MW2ATI 0x1001b4d0
// FUNCTION: MW2S3 0x100441f0
// FUNCTION: MW2POWERVR 0x1001a3f0
MechS32 CreateMech(MechS32 p_index, Player* p_player)
{
	void* buffer = NULL;
	MechS32 i;
	MechS32 size;
	Mech* mech = NULL;

	p_player->m_mech = NULL;
	size = GetMechAllocSize();
	buffer = StaticPoolAlloc(size, g_staticPoolTags[1]);
	if (!buffer) {
		return FALSE;
	}

	mech = buffer;
	mech->m_player = p_player;
	for (i = 0; i < 8; i++) {
		mech->m_objects[i] = NULL;
	}

	p_player->m_mech = mech;
	p_player->m_mechSize = sizeof(Mech);
	InitMechArrays(mech);
	return TRUE;
}

// Lays out p_mech's allocation (its WEAPON_SLOT_COUNT weapons, eight sections and 25 ammunition bins after it)
// and empties the weapons and the bins.
// FUNCTION: MW2 0x10019881
// FUNCTION: MW2GBL 0x10070303
// FUNCTION: MW2PREMERCS 0x10045df5
// FUNCTION: MW2MATROX 0x10010043
// FUNCTION: MW23DFX 0x1001b170
// FUNCTION: MW2ATI 0x1001b520
// FUNCTION: MW2S3 0x10044240
// FUNCTION: MW2POWERVR 0x1001a440
void InitMechArrays(struct Mech* p_mech)
{
	AmmoBin* bin;
	WeaponSlot* slot;
	MechSection* sections = NULL;
	WeaponSlot* weapons = NULL;
	MechS32 i;
	AmmoBin* bins = NULL;

	weapons = (WeaponSlot*) (p_mech + 1);
	sections = (MechSection*) (weapons + WEAPON_SLOT_COUNT);
	bins = (AmmoBin*) (sections + 8);
	p_mech->m_weapons = weapons;
	p_mech->m_sections = sections;
	p_mech->m_ammoBins = bins;
	slot = p_mech->m_weapons;
	for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
		slot->m_status = -1;
		slot->m_type = -1;
		slot->m_state = c_weaponEmpty;
		slot->m_time = 0;
		slot->m_unk0x14 = 0;
		slot->m_ammo = -1;
		slot->m_group = 0;
		slot->m_target = -1;
		slot->m_targetKind = 0;
		slot->m_volley = 0;
		slot->m_hardpoint = -1;
		slot->m_slotId = 0;
		slot->m_binCount = 0;
		slot->m_index = 0;
		slot++;
	}

	bin = p_mech->m_ammoBins;
	for (i = 0; i < 25; i++) {
		bin->m_type = -1;
		bin->m_shots = 0;
		bin->m_weapon = -1;
		bin->m_id = 0;
		bin->m_unk0x08 = 0;
		bin->m_damage = 0;
		bin->m_shotHeat = 0;
		bin->m_heat = 0;
		bin++;
	}
}

// Returns the size of a mech's allocation: the mech, its WEAPON_SLOT_COUNT weapons and eight sections, and 500
// bytes more.
// FUNCTION: MW2 0x10019a0a
// FUNCTION: MW2GBL 0x1007048c
// FUNCTION: MW2PREMERCS 0x10045f7e
// FUNCTION: MW2MATROX 0x100101cd
// FUNCTION: MW23DFX 0x1001b200
// FUNCTION: MW2ATI 0x1001b5b0
// FUNCTION: MW2S3 0x100442d0
// FUNCTION: MW2POWERVR 0x1001a4d0
MechS32 GetMechAllocSize(void)
{
	MechS32 size;

	size = sizeof(Mech);
	size += WEAPON_SLOT_COUNT * sizeof(WeaponSlot);
	size += 8 * sizeof(MechSection);
	size += 25 * sizeof(AmmoBin);
	return size;
}

// Nothing calls it.
// FUNCTION: MW2 0x10019a3c
// FUNCTION: MW2GBL 0x100704be
// FUNCTION: MW2PREMERCS 0x10045fb0
// FUNCTION: MW2MATROX 0x100101ff
// FUNCTION: MW23DFX 0x1001b210
MechS32 GetLastSelectedWeapon(Player* p_player)
{
	Mech* mech;

	mech = p_player->m_mech;
	return mech->m_lastSelectedWeapon;
}

// Selects weapon p_weapon of p_player's mech.
// FUNCTION: MW2 0x10019a61
// FUNCTION: MW2GBL 0x100704e3
// FUNCTION: MW2PREMERCS 0x10045fd5
// FUNCTION: MW2MATROX 0x10010224
// FUNCTION: MW23DFX 0x1001b220
void SetSelectedWeapon(Player* p_player, MechS32 p_weapon)
{
	Mech* mech;

	mech = p_player->m_mech;
	mech->m_selectedWeapon = p_weapon;
}

// Nothing calls it.
// FUNCTION: MW2 0x10019a84
// FUNCTION: MW2GBL 0x10070506
// FUNCTION: MW2PREMERCS 0x10045ff8
MechS32 GetMechHeight(Player* p_player)
{
	Mech* mech;

	mech = p_player->m_mech;
	return mech->m_height;
}
