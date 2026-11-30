#ifndef MECH_H
#define MECH_H

#include "decomp.h"
#include "fixedfloat.h"
#include "mechsection.h"
#include "ramp.h"
#include "types.h"
#include "weaponslot.h"

// A player's mech: the state of every player type that moves (doors, vehicles and artillery use
// it too). Only the members matched code reaches are laid out.
struct SceneObject;
struct Player;

#pragma pack(push, 1)

// GBL's has m_externalHeat at 0x98, so its members from m_heat on are 4 bytes further than the
// offsets below say, and m_unk0x112 at the end: 0x114 bytes.
// SIZE 0x10e
typedef struct Mech {
	struct Player* m_player;          // 0x00
	ScalarRamp m_torsoTwist;          // 0x04 — 16.16 degrees, towards the steering's torso pan
	ScalarRamp m_torsoPitch;          // 0x14 — 16.16 degrees, towards the steering's torso tilt
	ScalarRamp m_speed;               // 0x24 — forward, towards m_topSpeed times the throttle (a door's x)
	ScalarRamp m_turnRate;            // 0x34 — added to the heading per second (a door's z)
	ScalarRamp m_throttle;            // 0x44 — 0x400 plus the steering's throttle times m_mobility (a door's y)
	WeaponSlot* m_weapons;            // 0x54 — WEAPON_SLOT_COUNT
	MechSection* m_sections;          // 0x58 — the eight sections
	void* m_ammoBins;                 // 0x5c — the rest of the allocation, after the sections: AmmoBin records
	struct SceneObject* m_torsoObj;   // 0x60 — turns with the player's torso pitch, twist and roll
	struct SceneObject* m_pitchObj;   // 0x64 — pitches towards the point the weapons converge at
	struct SceneObject* m_objects[8]; // 0x68 — parts: the weapons fire from them, 6 and 7 are the jump jets
	MechScalar m_topSpeed;            // 0x88 — the .MEK's speed, per throttle unit
	MechS32 m_stateTime;              // 0x8c — the clock when the power or heat state changed (self-destruct's end)
	MechS32 m_unk0x90;                // 0x90 — only ever cleared
	MechScalar m_deltaHeat;           // 0x94 — heat added this tick
#ifdef MW2_EXTERNAL_HEAT
	MechScalar m_externalHeat; // 0x98 — heat from outside (the radius damage), which CalculateHeat adds
#endif
	MechScalar m_heat;            // 0x98 — 16.16: past 80 the mech overheats (m_flags 0x4)
	MechScalar m_cooling;         // 0x9c — per tick: the .MEK's heat sinks times the climate's rate
	MechS32 m_powerState;         // 0xa0 — of, su, nm, sd, dd, ej, co, ds (0 to 7; g_powerStateNames)
	MechS32 m_collisionTicks;     // 0xa4 — how many ticks it has been colliding
	MechS32 m_weaponCount;        // 0xa8
	MechS32 m_selectedWeapon;     // 0xac — an index into m_weapons, or -1
	MechScalar m_mobility;        // 0xb0 — 16.16, scales the throttle: each leg hit takes 0.1
	MechS32 m_unk0xb4;            // 0xb4 — blocks the weapon cycle when set, but nothing sets it
	MechS32 m_lastSelectedWeapon; // 0xb8 — m_selectedWeapon before this tick's weapon input
	MechS32 m_autopilot;          // 0xbc — 1 and 2 are on
	MechS32 m_jumpFuel;           // 0xc0 — the jump jets fire while it is positive; -2 without jets
	MechS32 m_jumpJets;           // 0xc4 — the .MEK's jump jets: each critical hit takes one
	MechS32 m_ammoBinCount;       // 0xc8
	MechScalar m_height;          // 0xcc — of its object's origin above its feet (the MGD's)
	MechScalar m_cockpitHeight;   // 0xd0 — added to the eyepoint (g_eyeHeightOffset)
	MechS32 m_unk0xd4;            // 0xd4 — the MGD's third to fifth values: nothing reads them
	MechS32 m_unk0xd8;            // 0xd8
	MechS32 m_unk0xdc;            // 0xdc
	MechScalar m_maxTorsoTwist;   // 0xe0 — 16.16 degrees either way
	MechS32 m_tons;               // 0xe4 — ApplyCollisionDamage scales collision damage by it
	MechScalar m_radius;          // 0xe8 — splash damage reaches it this much further
	MechScalar m_jumpThrust;      // 0xec — the jump jets' upward acceleration
	MechS32 m_unk0xf0;            // 0xf0 — only ever cleared
	MechScalar m_velocityX;       // 0xf4
	MechScalar m_velocityY;       // 0xf8
	MechScalar m_velocityZ;       // 0xfc
	MechScalar m_newVelocityX;    // 0x100 — the velocity integrated this tick, before collisions
	MechScalar m_newVelocityY;    // 0x104
	MechScalar m_newVelocityZ;    // 0x108
	// 0x10c: 0x1 a trigger is held, 0x4 overheating (the heat passed 80), 0x40 locking on, 0x80
	// locked on, 0x2000 the player's torso pitch follows m_torsoPitch, 0x4000 moving a weapon
	// between groups, 0x8000 the target is in the lock cone.
	MechU16 m_flags; // 0x10c
#ifdef MW2_MECH_SECOND_FLAGS
	MechU16 m_unk0x112; // 0x112 — bit 0: hit by a NARC shot (UpdateShot); bit 1: loaded from a .MEK file
						// (LoadMechConfig); bit 2: lost a leg and falls over (DestroySectionEx)
#endif
#ifdef MW2_MECH_UNK_MEMBERS
	MechS32 m_fallPitch;                   // 0x114 — how far a mech that lost a leg has fallen over (UpdateMech)
	MechS32 m_unk0x118;                    // 0x118 — only ever cleared, as are the other m_unk0x... up to 0x134
	MechS32 m_unk0x11c;                    // 0x11c
	MechS32 m_fallRate;                    // 0x120 — its rate, random when the leg goes (DestroySectionEx)
	MechS32 m_unk0x124;                    // 0x124
	MechS32 m_unk0x128;                    // 0x128
	MechS32 m_unk0x12c;                    // 0x12c
	MechS32 m_unk0x130;                    // 0x130
	MechS32 m_unk0x134;                    // 0x134
	MechScalar m_standingHeight;           // 0x138 — m_height upright, as the MGD file gave it (BwdExecuteStream)
	MechS32 m_headHits;                    // 0x13c — head hits that shut the mech down instead (DestroySection)
	MechChar m_configName[0x159 - 0x140];  // 0x140 — the .MEK file it was loaded from, empty for a resource
	MechChar m_variantName[0x177 - 0x159]; // 0x159 — the name in the .MEK file's variant record
	MechS32 m_variantValues[5];            // 0x177 — the variant record's five values
	MechS32 m_mekTons;                     // 0x18b — the .MEK header's six words (LoadMechConfig)
	MechS32 m_mekSpeed;                    // 0x18f
	MechS32 m_mekJump;                     // 0x193
	MechS32 m_mekHeatSinks;                // 0x197
	MechS32 m_mekWeaponCount;              // 0x19b
	MechS32 m_mekAmmoCount;                // 0x19f
#endif
} Mech;

#pragma pack(pop)

#endif // MECH_H
