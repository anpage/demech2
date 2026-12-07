/* The network game over DirectPlay: electing the master, which keeps the clock, and the
   messages the players exchange. Each message starts with a two-letter tag:
   DA  a player's state (NetStateMsg), sent every g_stateInterval ticks
   WE  the weapons a player fired since the last one
   CO  a collision push against a player
   GO  a slave is ready; the master's GO starts the game
   SN  the game things destroyed so far, a bit each
   SU  a player's objectives succeeded
   SS  a player left the game
   CH  a chat line */
#include "network.h"

#include "approxlen.h"
#include "careerrecord.h"
#include "clock.h"
#include "collision.h"
#include "debugprint.h"
#include "decomp.h"
#include "fixedfloat.h"
#include "gamekeys.h"
#include "keyboard.h"
#include "mech.h"
#include "mechcollision.h"
#include "mechdamage.h"
#include "mechreload.h"
#include "mechsection.h"
#include "muldiv.h"
#include "netio.h"
#include "netlaunchinfo.h"
#include "object.h"
#include "players.h"
#include "shots.h"
#include "simmain.h"
#include "soundfx.h"
#include "team.h"
#include "timedoverlays.h"
#include "types.h"
#include "weapons.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>

// The messages carry 16.16 fixed point: the accelerated editions (MW2_FLOAT_SCALARS) convert
// their floats, rounding.
#ifdef MW2_FLOAT_SCALARS
#define NET_FIXED(x) ((MechS32) ((x) * 65536.0f + 0.5f))
#define NET_UNFIXED(x) ((x) * (1.0f / 65536.0f))
#else
#define NET_FIXED(x) (x)
#define NET_UNFIXED(x) (x)
#endif

// The damage level (0 to 15) of a section with p_armor and p_internal left, out of p_levels.
#ifdef MW2_FLOAT_SCALARS
#define SECTION_DAMAGE_LEVEL(p_armor, p_internal, p_levels)                                                            \
	(15 - (MechS32) (((p_internal) + (p_armor) / g_localArmorPerLevel) * 3 / (MechS32) (p_levels)))
#else
#define SECTION_DAMAGE_LEVEL(p_armor, p_internal, p_levels)                                                            \
	(15 - (((p_internal) + (p_armor) / g_localArmorPerLevel) * 3) / (MechS32) ((p_levels) << 16))
#endif

#pragma pack(push, 1)

// DA: a player's state, filled from the local player every g_stateInterval ticks.
// SIZE 0x85
typedef struct NetStateMsg {
	MechChar m_tag[2];       // 0x00
	MechU8 m_player;         // 0x02
	MechS16 m_target;        // 0x03 — the player's target (PlayerTargetInfo::m_target)
	MechS16 m_killer;        // 0x05
	MechU16 m_flags;         // 0x07 — the power state in the low nibble
	MechS32 m_rearArmor3;    // 0x09 — m_sections[3].m_armor[1]
	MechS32 m_rearArmor2;    // 0x0d — m_sections[2]'s
	MechS32 m_rearArmor1;    // 0x11 — m_sections[1]'s
	MechS32 m_frontArmor[8]; // 0x15 — each section's m_armor[0]
	MechS32 m_internal[8];   // 0x35 — each section's m_unk0x08
	MechS32 m_clock;         // 0x55
	MechS32 m_x;             // 0x59
	MechS32 m_y;             // 0x5d
	MechS32 m_z;             // 0x61
	MechS32 m_pitch;         // 0x65
	MechS32 m_heading;       // 0x69
	MechS32 m_roll;          // 0x6d
	MechS32 m_speed;         // 0x71
	MechS32 m_throttle;      // 0x75
	MechS32 m_turnRate;      // 0x79
	MechS32 m_torsoTwist;    // 0x7d
	MechS32 m_torsoPitch;    // 0x81
} NetStateMsg;

// WE: the weapons a player fired since the last one, a bit each.
// SIZE 0x05
typedef struct NetWeaponsMsg {
	MechChar m_tag[2]; // 0x00
	MechU8 m_player;   // 0x02
	MechU16 m_weapons; // 0x03
} NetWeaponsMsg;

// CO: a collision push, sent to the player pushed.
// SIZE 0x1a
typedef struct NetCollisionMsg {
	MechChar m_tag[2];   // 0x00
	MechS32 m_normalX;   // 0x02
	MechS32 m_normalY;   // 0x06
	MechS32 m_normalZ;   // 0x0a
	MechS32 m_velocityX; // 0x0e — the pusher's Mech::m_newVelocityX
	MechS32 m_velocityY; // 0x12
	MechS32 m_velocityZ; // 0x16
} NetCollisionMsg;

// CH: a chat line.
// SIZE 0x52
typedef struct NetChatMsg {
	MechChar m_tag[2];     // 0x00
	MechChar m_text[0x50]; // 0x02
} NetChatMsg;

#pragma pack(pop)

void SendStateMsg(void);
void ReceiveChatMsg(NetChatMsg* p_msg, MechS32 p_slot);
void ReceiveStateMsg(NetStateMsg* p_msg, MechS32 p_slot);
void SendWeaponsMsg(void);
void ReceiveWeaponsMsg(NetWeaponsMsg* p_msg, MechS32 p_slot);
void ReceiveCollisionMsg(NetCollisionMsg* p_msg, MechS32 p_slot);
void SendGoMsg(void);
void ReceiveGoMsg(MechChar* p_msg, MechS32 p_slot);
void SendThingsMsg(void);
void ReceiveThingsMsg(MechU8* p_msg, MechS32 p_slot);
void ReceiveSuccessMsg(MechChar* p_msg, MechS32 p_slot);
BOOL PASCAL CountPlayersCallback(DPID p_id, LPSTR p_friendlyName, LPSTR p_formalName, DWORD p_flags, LPVOID p_context);
BOOL PASCAL FindSessionCallback(LPDPSESSIONDESC p_desc, LPVOID p_context, LPDWORD p_timeout, DWORD p_flags);
BOOL PASCAL FindIpxProviderCallback(LPGUID p_guid, LPSTR p_name, DWORD p_major, DWORD p_minor, LPVOID p_context);
MechS32 FindSession(LPDPSESSIONDESC p_desc);

// GLOBAL: MW2 0x100a1758
// GLOBAL: MW2GBL 0x100b29a8
// GLOBAL: MW2PREMERCS 0x100b52f0
// GLOBAL: MW2MATROX 0x100a2108
// GLOBAL: MW23DFX 0x1024ffc8
// GLOBAL: MW2ATI 0x101842d8
// GLOBAL: MW2S3 0x10075a90
// GLOBAL: MW2POWERVR 0x101af340
MechS32 g_stateInterval = 36;

// The number of players of a network game, or 0.
// GLOBAL: MW2 0x100a175c
// GLOBAL: MW2GBL 0x100b29ac
// GLOBAL: MW2PREMERCS 0x100b52f4
// GLOBAL: MW2MATROX 0x100a210c
// GLOBAL: MW23DFX 0x1024ffcc
// GLOBAL: MW2ATI 0x101842dc
// GLOBAL: MW2S3 0x10075a94
// GLOBAL: MW2POWERVR 0x101af344
MechS32 g_isNetworkGame = 0;

// GLOBAL: MW2 0x100a1760
// GLOBAL: MW2GBL 0x100b29b0
// GLOBAL: MW2PREMERCS 0x100b52f8
// GLOBAL: MW2MATROX 0x100a2110
// GLOBAL: MW23DFX 0x1024ffd0
// GLOBAL: MW2ATI 0x101842e0
// GLOBAL: MW2S3 0x10075a98
// GLOBAL: MW2POWERVR 0x101af348
MechChar* g_sessionName = NULL;

// Set when this tick's messages brought the master's clock.
// GLOBAL: MW2 0x100a1764
// GLOBAL: MW2GBL 0x100b29b4
// GLOBAL: MW2PREMERCS 0x100b52fc
// GLOBAL: MW2MATROX 0x100a2114
// GLOBAL: MW23DFX 0x1024ffd4
// GLOBAL: MW2ATI 0x101842e4
// GLOBAL: MW2S3 0x10075a9c
// GLOBAL: MW2POWERVR 0x101af34c
MechS16 g_clockSynced = 0;

// Set when the shell launched the game with its own DirectPlay session.
// GLOBAL: MW2 0x100a1768
// GLOBAL: MW2GBL 0x100b29b8
// GLOBAL: MW2PREMERCS 0x100b5300
// GLOBAL: MW2MATROX 0x100a2118
// GLOBAL: MW23DFX 0x1024ffd8
// GLOBAL: MW2ATI 0x101842e8
// GLOBAL: MW2S3 0x10075aa0
// GLOBAL: MW2POWERVR 0x101af350
MechS16 g_launchedByShell = 0;

// A word every edition has here, which nothing refers to.
// GLOBAL: MW2 0x100a176c
// GLOBAL: MW2GBL 0x100b29bc
// GLOBAL: MW2PREMERCS 0x100b5304
// GLOBAL: MW2MATROX 0x100a211c
// GLOBAL: MW23DFX 0x1024ffdc
// GLOBAL: MW2ATI 0x101842ec
// GLOBAL: MW2S3 0x10075aa4
// GLOBAL: MW2POWERVR 0x101af354
undefined4 g_unk0x100a176c = 0;

// GLOBAL: MW2 0x100a1770
// GLOBAL: MW2GBL 0x100b29c0
// GLOBAL: MW2PREMERCS 0x100b5308
// GLOBAL: MW2MATROX 0x100a2120
// GLOBAL: MW23DFX 0x1024ffe0
// GLOBAL: MW2ATI 0x101842f0
// GLOBAL: MW2S3 0x10075aa8
// GLOBAL: MW2POWERVR 0x101af358
MechS32 g_stateCount = 0;

// GLOBAL: MW2 0x100a1774
// GLOBAL: MW2GBL 0x100b29c4
// GLOBAL: MW2PREMERCS 0x100b530c
// GLOBAL: MW2MATROX 0x100a2124
// GLOBAL: MW23DFX 0x1024ffe4
// GLOBAL: MW2ATI 0x101842f4
// GLOBAL: MW2S3 0x10075aac
// GLOBAL: MW2POWERVR 0x101af35c
MechS32 g_messagesReceived = 0;

// GLOBAL: MW2 0x100a1778
// GLOBAL: MW2GBL 0x100b29c8
// GLOBAL: MW2PREMERCS 0x100b5310
// GLOBAL: MW2MATROX 0x100a2128
// GLOBAL: MW23DFX 0x1024ffe8
// GLOBAL: MW2ATI 0x101842f8
// GLOBAL: MW2S3 0x10075ab0
// GLOBAL: MW2POWERVR 0x101af360
MechS32 g_unrecognizedMessages = 0;

// GLOBAL: MW2 0x100a177c
// GLOBAL: MW2GBL 0x100b29cc
// GLOBAL: MW2PREMERCS 0x100b5314
// GLOBAL: MW2MATROX 0x100a212c
// GLOBAL: MW23DFX 0x1024ffec
// GLOBAL: MW2ATI 0x101842fc
// GLOBAL: MW2S3 0x10075ab4
// GLOBAL: MW2POWERVR 0x101af364
MechS32 g_successSent = 0;

// GLOBAL: MW2 0x100a1780
// GLOBAL: MW2GBL 0x100b29d0
// GLOBAL: MW2PREMERCS 0x100b5318
// GLOBAL: MW2MATROX 0x100a2130
// GLOBAL: MW23DFX 0x1024fff0
// GLOBAL: MW2ATI 0x10184300
// GLOBAL: MW2S3 0x10075ab8
// GLOBAL: MW2POWERVR 0x101af368
MechS16 g_gameStarted = 0;

// A word every edition has here, which nothing refers to.
// GLOBAL: MW2 0x100a1784
// GLOBAL: MW2GBL 0x100b29d4
// GLOBAL: MW2PREMERCS 0x100b531c
// GLOBAL: MW2MATROX 0x100a2134
// GLOBAL: MW23DFX 0x1024fff4
// GLOBAL: MW2ATI 0x10184304
// GLOBAL: MW2S3 0x10075abc
// GLOBAL: MW2POWERVR 0x101af36c
undefined4 g_unk0x100a1784 = 0;

// GLOBAL: MW2 0x100a1788
// GLOBAL: MW2GBL 0x100b29d8
// GLOBAL: MW2PREMERCS 0x100b5320
// GLOBAL: MW2MATROX 0x100a2138
// GLOBAL: MW23DFX 0x1024fff8
// GLOBAL: MW2ATI 0x10184308
// GLOBAL: MW2S3 0x10075ac0
// GLOBAL: MW2POWERVR 0x101af370
NetLaunchInfo* g_netLaunch = NULL;

// The send buffers. The weapons message shares the state message's.

// GLOBAL: MW2 0x100a178c
// GLOBAL: MW2GBL 0x100b29dc
// GLOBAL: MW2PREMERCS 0x100b5324
// GLOBAL: MW2MATROX 0x100a213c
// GLOBAL: MW23DFX 0x1024fffc
// GLOBAL: MW2ATI 0x1018430c
// GLOBAL: MW2S3 0x10075ac4
// GLOBAL: MW2POWERVR 0x101af374
NetStateMsg* g_stateMsg = NULL;

#ifdef MW2_PREMERCS
// The early Mercenaries build initializes it, among the send buffers.
// GLOBAL: MW2PREMERCS 0x100b5328
MechU32 g_stateMsgSize = 0;
#endif

// GLOBAL: MW2 0x100a1790
// GLOBAL: MW2GBL 0x100b29e0
// GLOBAL: MW2PREMERCS 0x100b532c
// GLOBAL: MW2MATROX 0x100a2140
// GLOBAL: MW23DFX 0x10250000
// GLOBAL: MW2ATI 0x10184310
// GLOBAL: MW2S3 0x10075ac8
// GLOBAL: MW2POWERVR 0x101af378
NetWeaponsMsg* g_weaponsMsg = NULL;

// SN: the game things destroyed so far. After the tag, the sender's g_stateCount (an older
// message is ignored) and a bit for each thing, the first in the high bit of the first byte.
// GLOBAL: MW2 0x100a1794
// GLOBAL: MW2GBL 0x100b29e4
// GLOBAL: MW2PREMERCS 0x100b5330
// GLOBAL: MW2MATROX 0x100a2144
// GLOBAL: MW23DFX 0x10250004
// GLOBAL: MW2ATI 0x10184314
// GLOBAL: MW2S3 0x10075acc
// GLOBAL: MW2POWERVR 0x101af37c
MechU8* g_thingsMsg = NULL;

// GLOBAL: MW2 0x100a1798
// GLOBAL: MW2GBL 0x100b29e8
// GLOBAL: MW2PREMERCS 0x100b5334
// GLOBAL: MW2MATROX 0x100a2148
// GLOBAL: MW23DFX 0x10250008
// GLOBAL: MW2ATI 0x10184318
// GLOBAL: MW2S3 0x10075ad0
// GLOBAL: MW2POWERVR 0x101af380
NetChatMsg* g_chatMsg = NULL;

// 1 while the network runs, 2 once it has stopped.
// GLOBAL: MW2 0x100a179c
// GLOBAL: MW2GBL 0x100b29ec
// GLOBAL: MW2PREMERCS 0x100b5338
// GLOBAL: MW2MATROX 0x100a214c
// GLOBAL: MW23DFX 0x1025000c
// GLOBAL: MW2ATI 0x1018431c
// GLOBAL: MW2S3 0x10075ad4
// GLOBAL: MW2POWERVR 0x101af384
MechS32 g_netState = 0;

// 0 alone, 1 the master (it keeps the clock), 2 a slave.
// GLOBAL: MW2 0x100a17a0
// GLOBAL: MW2GBL 0x100b29f0
// GLOBAL: MW2PREMERCS 0x100b533c
// GLOBAL: MW2MATROX 0x100a2150
// GLOBAL: MW23DFX 0x10250010
// GLOBAL: MW2ATI 0x10184320
// GLOBAL: MW2S3 0x10075ad8
// GLOBAL: MW2POWERVR 0x101af388
MechS32 g_netRole = 0;

// GLOBAL: MW2 0x100a17a8
// GLOBAL: MW2GBL 0x100b29f8
// GLOBAL: MW2PREMERCS 0x100b5340
// GLOBAL: MW2MATROX 0x100a2158
// GLOBAL: MW23DFX 0x10250018
// GLOBAL: MW2ATI 0x10184328
// GLOBAL: MW2S3 0x10075ae0
// GLOBAL: MW2POWERVR 0x101af390
GUID g_sessionGuid = {0x5a237e00, 0xea03, 0x11ce, {0x97, 0xdc, 0x00, 0x20, 0xaf, 0x24, 0xc6, 0x4a}};

// GLOBAL: MW2 0x100a17b8
// GLOBAL: MW2GBL 0x100b2a08
// GLOBAL: MW2PREMERCS 0x100b5350
// GLOBAL: MW2MATROX 0x100a2168
// GLOBAL: MW23DFX 0x10250028
// GLOBAL: MW2ATI 0x10184338
// GLOBAL: MW2S3 0x10075af0
// GLOBAL: MW2POWERVR 0x101af3a0
LPDIRECTPLAY g_directPlay = NULL;

// GLOBAL: MW2 0x100a17bc
// GLOBAL: MW2GBL 0x100b2a0c
// GLOBAL: MW2PREMERCS 0x100b5354
// GLOBAL: MW2MATROX 0x100a216c
// GLOBAL: MW23DFX 0x1025002c
// GLOBAL: MW2ATI 0x1018433c
// GLOBAL: MW2S3 0x10075af4
// GLOBAL: MW2POWERVR 0x101af3a4
DPID g_localDpid = 99;

// The lowest id among the players: the master's.
// GLOBAL: MW2 0x100a17c0
// GLOBAL: MW2GBL 0x100b2a10
// GLOBAL: MW2PREMERCS 0x100b5358
// GLOBAL: MW2MATROX 0x100a2170
// GLOBAL: MW23DFX 0x10250030
// GLOBAL: MW2ATI 0x10184340
// GLOBAL: MW2S3 0x10075af8
// GLOBAL: MW2POWERVR 0x101af3a8
DPID g_masterDpid = 0;

// GLOBAL: MW2 0x100a17c4
// GLOBAL: MW2GBL 0x100b2a14
// GLOBAL: MW2PREMERCS 0x100b535c
// GLOBAL: MW2MATROX 0x100a2174
// GLOBAL: MW23DFX 0x10250034
// GLOBAL: MW2ATI 0x10184344
// GLOBAL: MW2S3 0x10075afc
// GLOBAL: MW2POWERVR 0x101af3ac
LPGUID g_serviceProvider = NULL;

// GLOBAL: MW2 0x100a17c8
// GLOBAL: MW2GBL 0x100b2a18
// GLOBAL: MW2PREMERCS 0x100b5360
// GLOBAL: MW2MATROX 0x100a2178
// GLOBAL: MW23DFX 0x10250038
// GLOBAL: MW2ATI 0x10184348
// GLOBAL: MW2S3 0x10075b00
// GLOBAL: MW2POWERVR 0x101af3b0
MechS32 g_nextStateTime = 0;

// GLOBAL: MW2 0x101770a0
// GLOBAL: MW2GBL 0x100bf4ac
// GLOBAL: MW2PREMERCS 0x10157430
// GLOBAL: MW2MATROX 0x102184b0
// GLOBAL: MW23DFX 0x10159ff0
// GLOBAL: MW2ATI 0x1008dff0
// GLOBAL: MW2S3 0x10084820
// GLOBAL: MW2POWERVR 0x10084530
MechChar* g_netRecvBuffer;

// GLOBAL: MW2 0x101770cc
// GLOBAL: MW2GBL 0x100bf4b0
// GLOBAL: MW2PREMERCS 0x1015745c
// GLOBAL: MW2MATROX 0x10218468
// GLOBAL: MW23DFX 0x10159fa8
// GLOBAL: MW2ATI 0x1008dfa8
// GLOBAL: MW2S3 0x10084824
// GLOBAL: MW2POWERVR 0x100844e8
void* g_unk0x101770cc;

#ifndef MW2_PREMERCS
// GLOBAL: MW2 0x101770d0
// GLOBAL: MW2GBL 0x100bf4b4
// GLOBAL: MW2MATROX 0x102184b4
// GLOBAL: MW23DFX 0x10159ff4
// GLOBAL: MW2ATI 0x1008dff4
// GLOBAL: MW2S3 0x10084828
// GLOBAL: MW2POWERVR 0x10084534
MechU32 g_stateMsgSize;
#endif

// When each player was last heard from.
// GLOBAL: MW2 0x101770e0
// GLOBAL: MW2GBL 0x100bf4c0
// GLOBAL: MW2PREMERCS 0x10157460
// GLOBAL: MW2MATROX 0x10218490
// GLOBAL: MW23DFX 0x10159fd0
// GLOBAL: MW2ATI 0x1008dfd0
// GLOBAL: MW2S3 0x10084830
// GLOBAL: MW2POWERVR 0x10084510
MechS32 g_lastHeard[8];

// The clock of each player's last state message.
// GLOBAL: MW2 0x10177100
// GLOBAL: MW2GBL 0x100bf4e0
// GLOBAL: MW2PREMERCS 0x10157480
// GLOBAL: MW2MATROX 0x10218440
// GLOBAL: MW23DFX 0x10159f80
// GLOBAL: MW2ATI 0x1008df80
// GLOBAL: MW2S3 0x10084850
// GLOBAL: MW2POWERVR 0x100844c0
MechS32 g_lastStateClock[8];

// GLOBAL: MW2 0x10177120
// GLOBAL: MW2GBL 0x100bf500
// GLOBAL: MW2PREMERCS 0x101574a0
// GLOBAL: MW2MATROX 0x102184b8
// GLOBAL: MW23DFX 0x10159ff8
// GLOBAL: MW2ATI 0x1008dff8
// GLOBAL: MW2S3 0x10084870
// GLOBAL: MW2POWERVR 0x10084538
MechS8 g_playerReady[8];

// GLOBAL: MW2 0x10177128
// GLOBAL: MW2GBL 0x100bf508
// GLOBAL: MW2PREMERCS 0x101574a8
// GLOBAL: MW2MATROX 0x10218430
// GLOBAL: MW23DFX 0x10159f70
// GLOBAL: MW2ATI 0x1008df70
// GLOBAL: MW2S3 0x10084878
// GLOBAL: MW2POWERVR 0x100844b0
MechS32 g_playersFound;

// GLOBAL: MW2 0x1017712c
// GLOBAL: MW2GBL 0x100bf50c
// GLOBAL: MW2PREMERCS 0x101574ac
// GLOBAL: MW2MATROX 0x102184c0
// GLOBAL: MW23DFX 0x1015a01c
// GLOBAL: MW2ATI 0x1008e000
// GLOBAL: MW2S3 0x1008487c
// GLOBAL: MW2POWERVR 0x10084540
MechU32 g_thingsMsgSize;

// GLOBAL: MW2 0x10177130
// GLOBAL: MW2GBL 0x100bf510
// GLOBAL: MW2PREMERCS 0x101574b0
// GLOBAL: MW2MATROX 0x10218460
// GLOBAL: MW23DFX 0x10159fa0
// GLOBAL: MW2ATI 0x1008dfa0
// GLOBAL: MW2S3 0x10084880
// GLOBAL: MW2POWERVR 0x100844e0
MechS8 g_playerDestroyed[8];

// The count of each player's last things message.
// GLOBAL: MW2 0x10177140
// GLOBAL: MW2GBL 0x100bf520
// GLOBAL: MW2PREMERCS 0x101574c0
// GLOBAL: MW2MATROX 0x10218470
// GLOBAL: MW23DFX 0x10159fb0
// GLOBAL: MW2ATI 0x1008dfb0
// GLOBAL: MW2S3 0x10084890
// GLOBAL: MW2POWERVR 0x100844f0
MechS32 g_lastThingsCount[8];

// FUNCTION: MW2 0x1000e410
// FUNCTION: MW2GBL 0x100501c0
// FUNCTION: MW2PREMERCS 0x100692a0
// FUNCTION: MW2MATROX 0x10003df0
// FUNCTION: MW23DFX 0x10033840
// FUNCTION: MW2ATI 0x10032480
// FUNCTION: MW2S3 0x1003c420
// FUNCTION: MW2POWERVR 0x1002cf00
MechS32 GetPlayerSlotFromNetId(DPID p_id)
{
	MechS32 i;

	if (g_netLaunch) {
		for (i = 0; i < 8; i++) {
			if (g_netLaunch->m_playerIds[i] == p_id) {
				return i;
			}
		}

		return 0;
	}
	else {
		return p_id - 1;
	}
}

// Empty, with three parameters: the 3Dfx edition's /Gr stores the two in registers and pops the
// third (ret 4).
// FUNCTION: MW2 0x1000e47d
// FUNCTION: MW2GBL 0x1005022d
// FUNCTION: MW2PREMERCS 0x1006930e
// FUNCTION: MW2MATROX 0x10003e5d
// FUNCTION: MW23DFX 0x100338c0
void FUN_1000e47d(undefined4 p_unk0x00, undefined4 p_unk0x04, undefined4 p_unk0x08)
{
}

// Empty, with two parameters (the 3Dfx edition stores them).
// FUNCTION: MW2 0x1000e488
// FUNCTION: MW2GBL 0x10050238
// FUNCTION: MW2PREMERCS 0x10069319
// FUNCTION: MW2MATROX 0x10003e68
// FUNCTION: MW23DFX 0x100338e0
void FUN_1000e488(undefined4 p_unk0x00, undefined4 p_unk0x04)
{
}

// FUNCTION: MW2 0x1000e493
// FUNCTION: MW2GBL 0x10050243
// FUNCTION: MW2PREMERCS 0x10069324
// FUNCTION: MW2MATROX 0x10003e73
// FUNCTION: MW23DFX 0x10033900
// FUNCTION: MW2ATI 0x10032500
// FUNCTION: MW2S3 0x1003c490
// FUNCTION: MW2POWERVR 0x1002cf80
void FirstNetwork(NetLaunchInfo* p_netLaunch)
{
	MechS32 i;

	if (!g_isNetworkGame) {
		g_goLaunch |= 1;
	}
	else {
		g_netLaunch = p_netLaunch;
		for (i = 0; i < 8; i++) {
			g_lastHeard[i] = 0;
			g_playerDestroyed[i] = 0;
			g_playerReady[i] = 0;
		}

		g_careerRecord.m_playerCount = g_playerCount;
		g_stateMsgSize = sizeof(NetStateMsg);
		g_stateMsg = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, g_stateMsgSize);
		memset(g_stateMsg, 0, g_stateMsgSize);
		g_weaponsMsg = (NetWeaponsMsg*) g_stateMsg;
		g_thingsMsgSize = 0x27;
		g_thingsMsg = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, g_thingsMsgSize);
		memset(g_thingsMsg, 0, g_thingsMsgSize);
		g_chatMsg = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, sizeof(NetChatMsg));
		memset(g_chatMsg, 0, sizeof(NetChatMsg));
		g_unk0x101770cc = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, 0x100);
		g_netRecvBuffer = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, 0x100);
		for (i = 0; i < 8; i++) {
			g_lastStateClock[i] = 0;
			g_lastThingsCount[i] = 0;
		}

		if (StartExternalIO(p_netLaunch)) {
			if (g_localDpid > 0) {
				g_localPlayerId = GetPlayerSlotFromNetId(g_localDpid);
			}
		}
		else {
			g_shouldQuit = 1;
			g_quitStage += 666;
		}

		return;
	}
}

// FUNCTION: MW2 0x1000e677
// FUNCTION: MW2GBL 0x1005041c
// FUNCTION: MW2PREMERCS 0x100694fd
// FUNCTION: MW2MATROX 0x10004057
// FUNCTION: MW23DFX 0x10033ae0
// FUNCTION: MW2ATI 0x100326e0
// FUNCTION: MW2S3 0x1003c670
// FUNCTION: MW2POWERVR 0x1002d160
MechS32 FirstExternalCtrl(void)
{
	return 1;
}

// FUNCTION: MW2 0x1000e68c
// FUNCTION: MW2GBL 0x10050431
// FUNCTION: MW2PREMERCS 0x10069512
// FUNCTION: MW2MATROX 0x1000406c
// FUNCTION: MW23DFX 0x10033b00
// FUNCTION: MW2ATI 0x10032700
// FUNCTION: MW2S3 0x1003c690
// FUNCTION: MW2POWERVR 0x1002d180
MechS32 UpdateNetwork(void)
{
	MechChar text[80];
	Player* player;
	DPID from;
	MechS32 i;
	MechChar tag[3];
	MechS32 slot;

	if (g_netState != 1) {
		return 1;
	}

	if (g_shouldQuit) {
		return 1;
	}

	g_clockSynced = 0;
	g_realClock = GetRealClock();
	while ((from = NetReceive()) != -1) {
		g_messagesReceived++;
		slot = GetPlayerSlotFromNetId(from);
		if (slot == g_localPlayerId || slot < 0) {
			continue;
		}

		player = g_players[slot];
		if (!player) {
			continue;
		}

		tag[0] = g_netRecvBuffer[0];
		tag[1] = g_netRecvBuffer[1];
		tag[2] = 0;
		g_lastHeard[slot] = g_realClock;
		if (player->m_flags & 0x4000) {
			ShowObjTree(player->m_obj);
			EnableObjTreeCollision(player->m_obj);
			UpdateObj(player->m_obj);
			player->m_flags &= ~0x4800;
			ElectMaster();
		}

		if (_strcmpi(tag, "DA") == 0) {
			ReceiveStateMsg((NetStateMsg*) g_netRecvBuffer, slot);
		}
		else if (_strcmpi(tag, "WE") == 0) {
			ReceiveWeaponsMsg((NetWeaponsMsg*) g_netRecvBuffer, slot);
		}
		else if (_strcmpi(tag, "CO") == 0) {
			ReceiveCollisionMsg((NetCollisionMsg*) g_netRecvBuffer, slot);
		}
		else if (_strcmpi(tag, "GO") == 0) {
			ReceiveGoMsg(g_netRecvBuffer, slot);
		}
		else if (_strcmpi(tag, "SN") == 0) {
			ReceiveThingsMsg((MechU8*) g_netRecvBuffer, slot);
		}
		else if (_strcmpi(tag, "SU") == 0) {
			ReceiveSuccessMsg(g_netRecvBuffer, slot);
		}
		else if (_strcmpi(tag, "SS") == 0) {
			if (!g_missionResolved) {
				KillMech(-2, player->m_mech);
			}

			ElectMaster();
			sprintf(text, "'%s' exited the game.", player->m_name);
			ShowInGameMessage(text, 1, 0x712, 0x50);
			break;
		}
		else if (_strcmpi(tag, "CH") == 0) {
			ReceiveChatMsg((NetChatMsg*) g_netRecvBuffer, slot);
		}
		else {
			g_unrecognizedMessages++;
		}
	}

	if (g_nextStateTime <= g_realClock) {
		g_nextStateTime = g_stateInterval + g_realClock;
		for (i = 0; i < 8; i++) {
			if (i != g_localPlayerId && g_players[i] != NULL && !(g_players[i]->m_flags & 0x4000) &&
				g_realClock - g_lastHeard[i] > 0x38e) {
				HideObjTree(g_players[i]->m_obj);
				DisableObjTreeCollision(g_players[i]->m_obj);
				g_players[i]->m_flags |= 0x4800;
				ElectMaster();
			}
		}

		if (g_gameStarted) {
			SendStateMsg();
			SendWeaponsMsg();
			g_stateCount++;
			if (g_stateCount & 1) {
				SendThingsMsg();
			}
		}
		else if (g_netRole == 2) {
			SendGoMsg();
		}
		else {
			g_playerReady[g_localPlayerId] = 1;
		}
	}

	if (!g_clockSynced && g_netRole == 2) {
		g_currentClock += GetTicksSinceSync();
	}

	if (g_netRole == 2) {
		ResetSyncTicks();
	}

	return 1;
}

// FUNCTION: MW2 0x1000eb05
// FUNCTION: MW2GBL 0x100508aa
// FUNCTION: MW2PREMERCS 0x1006998b
// FUNCTION: MW2MATROX 0x100044e6
// FUNCTION: MW23DFX 0x10033f50
// FUNCTION: MW2ATI 0x10032b50
// FUNCTION: MW2S3 0x1003cae0
// FUNCTION: MW2POWERVR 0x1002d5d0
void ShutdownNetwork(void)
{
	StopExternalIO();
	if (g_netState) {
		if (g_stateMsg) {
			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_stateMsg);
		}

		if (g_thingsMsg) {
			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_thingsMsg);
		}

		if (g_chatMsg) {
			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_chatMsg);
		}

		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_unk0x101770cc);
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_netRecvBuffer);
	}
}

// Sends the local player's state.
// FUNCTION: MW2 0x1000ebad
// FUNCTION: MW2GBL 0x10050952
// FUNCTION: MW2PREMERCS 0x10069a33
// FUNCTION: MW2MATROX 0x1000458e
// FUNCTION: MW23DFX 0x10034000
// FUNCTION: MW2ATI 0x10032c00
// FUNCTION: MW2S3 0x1003cb90
// FUNCTION: MW2POWERVR 0x1002d680
void SendStateMsg(void)
{
	Player* player;
	MechU32 thing;
	Mech* mech;
	MechS32 i;
	MechSection* section;
	PlayerSteering* steering;

	thing = 0;
	memcpy(g_stateMsg->m_tag, "DA", 2);
	player = g_players[g_localPlayerId];
	mech = player->m_mech;
	g_stateMsg->m_flags = 0;
	g_stateMsg->m_player = player->m_index;
	g_stateMsg->m_target = player->m_targetInfo.m_target;
	if ((player->m_targetInfo.m_target & 0xf00) == 0x400) {
		thing = player->m_targetInfo.m_target & 0xff;
		if ((g_gameThings[thing].m_flags & 0x20) && (g_gameThings[thing].m_teamsReached & (1 << player->m_team))) {
			g_stateMsg->m_flags |= 0x400;
		}
	}

	g_stateMsg->m_killer = player->m_killer;
	g_stateMsg->m_x = player->m_position.m_x;
	g_stateMsg->m_y = player->m_position.m_y;
	g_stateMsg->m_z = player->m_position.m_z;
	g_stateMsg->m_pitch = NET_FIXED(player->m_pitch);
	g_stateMsg->m_heading = NET_FIXED(player->m_heading);
	g_stateMsg->m_roll = NET_FIXED(player->m_roll);
	g_stateMsg->m_speed = NET_FIXED(mech->m_speed.m_value);
	g_stateMsg->m_throttle = NET_FIXED(mech->m_throttle.m_value);
	g_stateMsg->m_turnRate = NET_FIXED(mech->m_turnRate.m_target);
	g_stateMsg->m_torsoTwist = NET_FIXED(mech->m_torsoTwist.m_target);
	g_stateMsg->m_torsoPitch = NET_FIXED(mech->m_torsoPitch.m_target);
	g_stateMsg->m_flags |= mech->m_powerState & 0xf;
	if (mech->m_flags & 0x80) {
		g_stateMsg->m_flags |= 0x800;
	}

	if (mech->m_player->m_steering->m_reverse) {
		g_stateMsg->m_flags |= 0x10;
	}

	if (mech->m_jumpFuel > 0 && mech->m_powerState == 2) {
		steering = mech->m_player->m_steering;
		if (steering->m_jumpJetEnabled) {
			g_stateMsg->m_flags |= 0x20;
		}

		if (steering->m_jumpJetFireLeft) {
			g_stateMsg->m_flags |= 0x40;
		}

		if (steering->m_jumpJetFireRight) {
			g_stateMsg->m_flags |= 0x80;
		}

		if (steering->m_jumpJetFireForward) {
			g_stateMsg->m_flags |= 0x100;
		}

		if (steering->m_jumpJetFireBackward) {
			g_stateMsg->m_flags |= 0x200;
		}
	}

	g_stateMsg->m_clock = g_currentClock;
	for (i = 0; i < 8; i++) {
		section = &mech->m_sections[i];
		switch (i + 1) {
		case 4:
			g_stateMsg->m_rearArmor3 = NET_FIXED(section->m_armor[1]);
			break;
		case 3:
			g_stateMsg->m_rearArmor2 = NET_FIXED(section->m_armor[1]);
			break;
		case 2:
			g_stateMsg->m_rearArmor1 = NET_FIXED(section->m_armor[1]);
			break;
		default:
			break;
		}

		g_stateMsg->m_frontArmor[i] = NET_FIXED(section->m_armor[0]);
		g_stateMsg->m_internal[i] = NET_FIXED(section->m_internal);
	}

	NetSend((MechU8*) g_stateMsg, g_stateMsgSize);
}

// Sends a chat line to player p_to, or to the players of side 1 (-3), those of side 0 (-2) or
// everybody (-1). Fails on a line of 80 characters or more.
// FUNCTION: MW2 0x1000efa4
// FUNCTION: MW2GBL 0x10050d4d
// FUNCTION: MW2PREMERCS 0x10069e2e
// FUNCTION: MW2MATROX 0x10004a71
// FUNCTION: MW23DFX 0x100344e0
// FUNCTION: MW2ATI 0x100330e0
// FUNCTION: MW2S3 0x1003d070
// FUNCTION: MW2POWERVR 0x1002db60
MechS32 SendChatMsg(MechS32 p_to, MechChar* p_text)
{
	MechS32 i;
	MechU32 size;

	size = strlen(p_text);
	if (size >= 80) {
		return 0;
	}

	size += 3;
	memcpy(g_chatMsg->m_tag, "CH", 2);
	strcpy(g_chatMsg->m_text, p_text);
	switch (p_to) {
	case -1:
		NetSend((MechU8*) g_chatMsg, size);
		break;
	case -2:
		for (i = 0; i < 8; i++) {
			if (g_players[i] != NULL && !GetPlayerSide(i) && i != g_localPlayerId) {
				NetSendTo(g_netLaunch->m_playerIds[i], g_chatMsg, size);
			}
		}
		break;
	case -3:
		for (i = 0; i < 8; i++) {
			if (g_players[i] != NULL && GetPlayerSide(i) == 1) {
				NetSendTo(g_netLaunch->m_playerIds[i], g_chatMsg, size);
			}
		}
		break;
	default:
		NetSendTo(g_netLaunch->m_playerIds[p_to], g_chatMsg, size);
		break;
	}

	return 1;
}

// FUNCTION: MW2 0x1000f171
// FUNCTION: MW2GBL 0x10050f04
// FUNCTION: MW2PREMERCS 0x10069fe8
// FUNCTION: MW2MATROX 0x10004c3f
// FUNCTION: MW23DFX 0x100346a0
// FUNCTION: MW2ATI 0x100332a0
// FUNCTION: MW2S3 0x1003d230
// FUNCTION: MW2POWERVR 0x1002dd20
void ReceiveChatMsg(NetChatMsg* p_msg, MechS32 p_slot)
{
	MechChar text[100];

	if (g_players[p_slot] == NULL) {
		return;
	}

	p_msg->m_text[0x50] = 0; // one past the line: the buffer is the 0x100-byte receive buffer
	sprintf(text, "%s: %s", g_players[p_slot]->m_name, p_msg->m_text);
	ShowInGameMessage(text, 1, 0x43e, 0x32);
	PlaySoundEffect(0xdc, 100, 0x40, 5, 0x32);
}

// Applies a player's state message.
// FUNCTION: MW2 0x1000f1ee
// FUNCTION: MW2GBL 0x10050f81
// FUNCTION: MW2PREMERCS 0x1006a065
// FUNCTION: MW2MATROX 0x10004cbc
// FUNCTION: MW23DFX 0x10034730
// FUNCTION: MW2ATI 0x10033330
// FUNCTION: MW2S3 0x1003d2c0
// FUNCTION: MW2POWERVR 0x1002ddb0
void ReceiveStateMsg(NetStateMsg* p_msg, MechS32 p_slot)
{
	MechChar text2[40];
	MechChar text[40];
	MechSection* section;
	MechS32 i;
	Mech* mech;
	MechU32 levels;
	MechU32 thing;
	Player* player;
	MechS32 damage2;
	MechS32 damage1;
	NetStateMsg* msg;

	damage1 = 0;
	damage2 = 0;
	thing = 0;
	msg = p_msg;
	if (msg->m_player == g_localPlayerId) {
		return;
	}

	if (g_lastStateClock[p_slot] >= msg->m_clock) {
		return;
	}

	g_lastStateClock[p_slot] = msg->m_clock;
	player = g_players[p_slot];
	mech = player->m_mech;
	player->m_targetInfo.m_target = msg->m_target;
	if ((msg->m_target & 0xf00) == 0x400 && (msg->m_flags & 0x400)) {
		thing = player->m_targetInfo.m_target & 0xff;
		g_gameThings[thing].m_flags |= 0x20;
		g_gameThings[thing].m_teamsReached |= 1 << player->m_team;
	}

	player->m_killer = msg->m_killer;
	player->m_flags |= 1;
	if (GetPlayerSlotFromNetId(g_masterDpid) == player->m_index) {
		g_clockSynced = 1;
		if (g_netRole == 2) {
			g_currentClock = msg->m_clock;
		}
	}

	player->m_position.m_x = msg->m_x;
	player->m_position.m_y = msg->m_y;
	player->m_position.m_z = msg->m_z;
	player->m_pitch = NET_UNFIXED(msg->m_pitch);
	player->m_heading = NET_UNFIXED(msg->m_heading);
	player->m_roll = NET_UNFIXED(msg->m_roll);
	SetObjPosition(player->m_obj, player->m_position.m_x, player->m_position.m_y, player->m_position.m_z);
	SetObjRotation(player->m_obj, player->m_pitch, player->m_heading, player->m_roll, 0);
	UpdateObj(player->m_obj);
	mech->m_speed.m_value = NET_UNFIXED(msg->m_speed);
	mech->m_speed.m_target = NET_UNFIXED(msg->m_speed);
	mech->m_throttle.m_value = NET_UNFIXED(msg->m_throttle);
	mech->m_throttle.m_target = NET_UNFIXED(msg->m_throttle);
	mech->m_turnRate.m_target = NET_UNFIXED(msg->m_turnRate);
	mech->m_torsoTwist.m_target = NET_UNFIXED(msg->m_torsoTwist);
	mech->m_torsoPitch.m_target = NET_UNFIXED(msg->m_torsoPitch);
	mech->m_powerState = msg->m_flags & 0xf;
	if (msg->m_flags & 0x800) {
		mech->m_flags |= 0x80;
	}
	else {
		mech->m_flags &= ~0x80;
	}

	if (msg->m_flags & 0x10) {
		mech->m_player->m_steering->m_reverse = 1;
	}
	else {
		mech->m_player->m_steering->m_reverse = 0;
	}

	if (msg->m_flags & 0x20) {
		mech->m_player->m_steering->m_jumpJetEnabled = 1;
	}
	else {
		mech->m_player->m_steering->m_jumpJetEnabled = 0;
	}

	if (msg->m_flags & 0x40) {
		mech->m_player->m_steering->m_jumpJetFireLeft = 1;
	}
	else {
		mech->m_player->m_steering->m_jumpJetFireLeft = 0;
	}

	if (msg->m_flags & 0x80) {
		mech->m_player->m_steering->m_jumpJetFireRight = 1;
	}
	else {
		mech->m_player->m_steering->m_jumpJetFireRight = 0;
	}

	if (msg->m_flags & 0x100) {
		mech->m_player->m_steering->m_jumpJetFireForward = 1;
	}
	else {
		mech->m_player->m_steering->m_jumpJetFireForward = 0;
	}

	if (msg->m_flags & 0x200) {
		mech->m_player->m_steering->m_jumpJetFireBackward = 1;
	}
	else {
		mech->m_player->m_steering->m_jumpJetFireBackward = 0;
	}

	for (i = 0; i < 8; i++) {
		damage1 = damage2 = 0;
		section = &mech->m_sections[i];
		section->m_armor[0] = NET_UNFIXED(msg->m_frontArmor[i]);
		section->m_internal = NET_UNFIXED(msg->m_internal[i]);
		switch (i + 1) {
		case 4:
			section->m_armor[1] = NET_UNFIXED(msg->m_rearArmor3);
			levels = (section->m_flags & 0xf0) >> 4;
			if (levels) {
				damage2 = SECTION_DAMAGE_LEVEL(section->m_armor[1], section->m_internal, levels);
			}
			break;
		case 3:
			section->m_armor[1] = NET_UNFIXED(msg->m_rearArmor2);
			levels = (section->m_flags & 0xf0) >> 4;
			if (levels) {
				damage2 = SECTION_DAMAGE_LEVEL(section->m_armor[1], section->m_internal, levels);
			}
			break;
		case 2:
			section->m_armor[1] = NET_UNFIXED(msg->m_rearArmor1);
			levels = (section->m_flags & 0xf0) >> 4;
			if (levels) {
				damage2 = SECTION_DAMAGE_LEVEL(section->m_armor[1], section->m_internal, levels);
			}
			break;
		default:
			break;
		}

		levels = section->m_flags & 0xf;
		if (levels) {
			damage1 = SECTION_DAMAGE_LEVEL(section->m_armor[0], section->m_internal, levels);
		}

		RaisePartDamageLevel(mech->m_player->m_obj, damage2 > damage1 ? damage2 : damage1, i + 1);
#ifdef MW2_FLOAT_SCALARS
		if (section->m_internal < 1e-07f && !(section->m_flags & 0x2000)) {
#else
		if (section->m_internal <= 0 && !(section->m_flags & 0x2000)) {
#endif
			DestroySection(player->m_killer, mech, i + 1);
		}
	}

	if (mech->m_powerState == 4 || mech->m_powerState == 5) {
		if (g_playerDestroyed[player->m_index] != 1) {
			KillMech(player->m_killer, mech);
			if (player->m_killer >= 0 && player->m_killer < 8) {
				if (player->m_killer == player->m_index) {
					sprintf(text, "'%s' destroyed.", player->m_name);
				}
				else {
					sprintf(text, "'%s' destroyed by '%s'.", player->m_name, g_players[player->m_killer]->m_name);
				}
			}
			else {
				sprintf(text, "'%s' destroyed.", player->m_name);
			}

			ShowInGameMessage(text, 1, 0x712, 0x50);
			g_playerDestroyed[player->m_index] = 1;
		}
	}
	else if (g_playerDestroyed[player->m_index] == 1) {
		ReloadPlayerMech(player->m_index, 0, 0, 0);
		sprintf(text2, "'%s' resurrected.", player->m_name);
		ShowInGameMessage(text2, 1, 0x712, 0x50);
		g_playerDestroyed[player->m_index] = 0;
	}
}

// Sends the weapons the local player fired since the last time, if any.
// FUNCTION: MW2 0x1000f989
// FUNCTION: MW2GBL 0x1005171c
// FUNCTION: MW2PREMERCS 0x1006a800
// FUNCTION: MW2MATROX 0x10005666
// FUNCTION: MW23DFX 0x100350e0
// FUNCTION: MW2ATI 0x10033ce0
// FUNCTION: MW2S3 0x1003dbc0
// FUNCTION: MW2POWERVR 0x1002e760
void SendWeaponsMsg(void)
{
	Player* player;
	Mech* mech;
	MechS32 i;

	memcpy(g_weaponsMsg->m_tag, "WE", 2);
	player = g_players[g_localPlayerId];
	mech = player->m_mech;
	g_weaponsMsg->m_player = player->m_index;
	g_weaponsMsg->m_weapons = 0;
	for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
		if (g_localWeaponsFired[i]) {
			g_weaponsMsg->m_weapons |= 1 << i;
			g_localWeaponsFired[i] = 0;
		}
	}

	if (g_weaponsMsg->m_weapons) {
		NetSend((MechU8*) g_weaponsMsg, sizeof(NetWeaponsMsg));
	}
}

// Fires the weapons of a player's weapons message.
// FUNCTION: MW2 0x1000fa58
// FUNCTION: MW2GBL 0x100517f1
// FUNCTION: MW2PREMERCS 0x1006a8d5
// FUNCTION: MW2MATROX 0x10005735
// FUNCTION: MW23DFX 0x100351b0
// FUNCTION: MW2ATI 0x10033db0
// FUNCTION: MW2S3 0x1003dc90
// FUNCTION: MW2POWERVR 0x1002e830
void ReceiveWeaponsMsg(NetWeaponsMsg* p_msg, MechS32 p_slot)
{
	Player* player;
	NetWeaponsMsg* msg;
	MechU32 bit;
	Mech* mech;
	MechS32 i;

	msg = p_msg;
	if (msg->m_player == g_localPlayerId) {
		return;
	}

	player = g_players[p_slot];
	mech = player->m_mech;
	bit = 1;
	for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
		if (msg->m_weapons & bit) {
			g_remoteWeaponsFired[i] = 1;
		}

		bit <<= 1;
	}

	FireRemoteWeapons(mech);
}

// Sends player p_slot a collision push along the normal (p_x, p_y, p_z).
// FUNCTION: MW2 0x1000faef
// FUNCTION: MW2GBL 0x10051888
// FUNCTION: MW2PREMERCS 0x1006a96c
// FUNCTION: MW2MATROX 0x100057cc
// FUNCTION: MW23DFX 0x10035250
// FUNCTION: MW2ATI 0x10033e50
// FUNCTION: MW2S3 0x1003dd30
// FUNCTION: MW2POWERVR 0x1002e8d0
void SendCollisionMsg(MechS32 p_slot, MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
	Mech* mech;
	NetCollisionMsg* msg;

	msg = (NetCollisionMsg*) g_stateMsg;
	memcpy(msg->m_tag, "CO", 2);
	msg->m_normalX = NET_FIXED(-p_x);
	msg->m_normalY = NET_FIXED(-p_y);
	msg->m_normalZ = NET_FIXED(-p_z);
	mech = g_players[g_localPlayerId]->m_mech;
	msg->m_velocityX = NET_FIXED(mech->m_newVelocityX);
	msg->m_velocityY = NET_FIXED(mech->m_newVelocityY);
	msg->m_velocityZ = NET_FIXED(mech->m_newVelocityZ);
	NetSendTo(g_netLaunch->m_playerIds[p_slot], msg, sizeof(NetCollisionMsg));
}

// Applies a collision push from player p_slot to the local mech.
// FUNCTION: MW2 0x1000fb8f
// FUNCTION: MW2GBL 0x1005192e
// FUNCTION: MW2PREMERCS 0x1006aa13
// FUNCTION: MW2MATROX 0x100058d3
// FUNCTION: MW23DFX 0x10035360
// FUNCTION: MW2ATI 0x10033f60
// FUNCTION: MW2S3 0x1003de40
// FUNCTION: MW2POWERVR 0x1002e9e0
void ReceiveCollisionMsg(NetCollisionMsg* p_msg, MechS32 p_slot)
{
	MechScalar volume;
	Mech* mech;
	NetCollisionMsg* msg;

	if (g_localPlayerId == p_slot) {
		return;
	}

	msg = p_msg;
	mech = g_players[p_slot]->m_mech;
	g_segmentNormalX = NET_UNFIXED(msg->m_normalX);
	g_segmentNormalY = NET_UNFIXED(msg->m_normalY);
	g_segmentNormalZ = NET_UNFIXED(msg->m_normalZ);
	mech->m_newVelocityX = NET_UNFIXED(msg->m_velocityX);
	mech->m_newVelocityY = NET_UNFIXED(msg->m_velocityY);
	mech->m_newVelocityZ = NET_UNFIXED(msg->m_velocityZ);
#ifdef MW2_FLOAT_SCALARS
	if ((volume = ApproximateVectorLength(mech->m_newVelocityX, mech->m_newVelocityY, mech->m_newVelocityZ)) >
		23.020258f) {
		volume = 23.020258f;
	}

	PlaySoundEffect(0xf0, volume = volume * 200 / 150 / 6.516f, 0x40, 5, 0x32);
#else
	volume = ApproximateVectorLength(mech->m_newVelocityX, mech->m_newVelocityY, mech->m_newVelocityZ);
	if (volume > 1500000) {
		volume = 1500000;
	}

	volume = MulDiv64(200, volume, 1500000);
	PlaySoundEffect(0xf0, volume, 0x40, 5, 0x32);
#endif
	DamageMechsInCollision(g_players[g_localPlayerId]->m_mech, g_players[p_slot]->m_mech);
}

// Sends GO: a slave is ready, or the master starts the game.
// FUNCTION: MW2 0x1000fca8
// FUNCTION: MW2GBL 0x10051a46
// FUNCTION: MW2PREMERCS 0x1006ab2b
// FUNCTION: MW2MATROX 0x10005a67
// FUNCTION: MW23DFX 0x10035500
// FUNCTION: MW2ATI 0x10034100
// FUNCTION: MW2S3 0x1003dfb0
// FUNCTION: MW2POWERVR 0x1002eb80
void SendGoMsg(void)
{
	MechChar msg[] = "GO";

	NetSend((MechU8*) msg, 2);
	if (g_netRole == 1) {
		g_goLaunch |= 1;
		g_gameStarted = 1;
	}
}

// FUNCTION: MW2 0x1000fcf5
// FUNCTION: MW2GBL 0x10051a93
// FUNCTION: MW2PREMERCS 0x1006ab78
// FUNCTION: MW2MATROX 0x10005ab4
// FUNCTION: MW23DFX 0x10035550
// FUNCTION: MW2ATI 0x10034150
// FUNCTION: MW2S3 0x1003e000
// FUNCTION: MW2POWERVR 0x1002ebd0
void ReceiveGoMsg(MechChar* p_msg, MechS32 p_slot)
{
	MechS32 i;

	if (p_slot == g_localPlayerId) {
		return;
	}

	if (g_netRole == 1) {
		g_playerReady[p_slot] = 1;
		for (i = 0; i < g_playersFound; i++) {
			if (g_playerReady[i] != 1) {
				break;
			}
		}

		if (i == g_playersFound) {
			SendGoMsg();
		}
	}
	else if (GetPlayerSlotFromNetId(g_masterDpid) == p_slot) {
		g_goLaunch |= 1;
		g_gameStarted = 1;
	}
}

// Sends the game things destroyed so far.
// FUNCTION: MW2 0x1000fda6
// FUNCTION: MW2GBL 0x10051b45
// FUNCTION: MW2PREMERCS 0x1006ac2b
// FUNCTION: MW2MATROX 0x10005b66
// FUNCTION: MW23DFX 0x10035610
// FUNCTION: MW2ATI 0x10034210
// FUNCTION: MW2S3 0x1003e0c0
// FUNCTION: MW2POWERVR 0x1002ec90
void SendThingsMsg(void)
{
	MechU8* out;
	MechS32 i;
	MechS32 count;
	MechU8 bits;

	count = 0;
	bits = 0;
	out = g_thingsMsg + 2;
	memcpy(g_thingsMsg, "SN", 2);
	*(MechS32*) out = g_stateCount;
	out += 4;
	for (i = 0; i < 254; i++) {
		bits <<= 1;
		if (g_gameThings[i].m_flags & 4) {
			bits |= 1;
		}

		count++;
		if (count == 8) {
			count = 0;
			*out = bits;
			out++;
			bits = 0;
		}
	}

	NetSend(g_thingsMsg, g_thingsMsgSize);
}

// Destroys the game things a player's things message has destroyed.
// FUNCTION: MW2 0x1000fe61
// FUNCTION: MW2GBL 0x10051c06
// FUNCTION: MW2PREMERCS 0x1006acec
// FUNCTION: MW2MATROX 0x10005c21
// FUNCTION: MW23DFX 0x100356d0
// FUNCTION: MW2ATI 0x100342d0
// FUNCTION: MW2S3 0x1003e180
// FUNCTION: MW2POWERVR 0x1002ed50
void ReceiveThingsMsg(MechU8* p_msg, MechS32 p_slot)
{
	MechU8* in;
	MechS32 msgCount;
	MechS32 i;
	MechS32 count;
	MechU8 bits;

	count = 0;
	in = p_msg + 2;
	msgCount = *(MechS32*) in;
	in += 4;
	if (g_lastThingsCount[p_slot] >= msgCount) {
		return;
	}

	g_lastThingsCount[p_slot] = msgCount;
	bits = *in;
	for (i = 0; i < 254; i++) {
		if ((bits & 0x80) && !(g_gameThings[i].m_flags & 4)) {
			KillGameThing(i);
		}

		bits <<= 1;
		count++;
		if (count == 8) {
			count = 0;
			in++;
			bits = *in;
		}
	}
}

// Sends SU once: the local player's objectives succeeded.
// FUNCTION: MW2 0x1000ff29
// FUNCTION: MW2GBL 0x10051cce
// FUNCTION: MW2PREMERCS 0x1006adb4
// FUNCTION: MW2MATROX 0x10005ce9
// FUNCTION: MW23DFX 0x100357a0
// FUNCTION: MW2ATI 0x100343a0
// FUNCTION: MW2S3 0x1003e250
// FUNCTION: MW2POWERVR 0x1002ee20
void SendSuccessMsg(void)
{
	MechChar msg[] = "SU";

	if (!g_successSent) {
		NetSend((MechU8*) msg, 2);
		g_successSent = 1;
	}
}

// FUNCTION: MW2 0x1000ff70
// FUNCTION: MW2GBL 0x10051d15
// FUNCTION: MW2PREMERCS 0x1006adfb
// FUNCTION: MW2MATROX 0x10005d30
// FUNCTION: MW23DFX 0x100357f0
// FUNCTION: MW2ATI 0x100343f0
// FUNCTION: MW2S3 0x1003e2a0
// FUNCTION: MW2POWERVR 0x1002ee70
void ReceiveSuccessMsg(MechChar* p_msg, MechS32 p_slot)
{
	MechChar text[80];

	if (p_slot == g_localPlayerId) {
		return;
	}

	sprintf(text, "'%s' successful.", g_players[p_slot]->m_name);
	ShowInGameMessage(text, 1, 0x712, 0x50);
	g_careerRecord.m_winner = p_slot;
	if (!g_successSent) {
		g_successSent = 1;
	}
}

// Counts the players and keeps the lowest id as the master's.
// FUNCTION: MW2 0x1000ffe6
// FUNCTION: MW2GBL 0x10051d8b
// FUNCTION: MW2PREMERCS 0x1006ae71
// FUNCTION: MW2MATROX 0x10005da6
// FUNCTION: MW23DFX 0x10035870
// FUNCTION: MW2ATI 0x10034470
// FUNCTION: MW2S3 0x1003e320
// FUNCTION: MW2POWERVR 0x1002eef0
BOOL PASCAL CountPlayersCallback(DPID p_id, LPSTR p_friendlyName, LPSTR p_formalName, DWORD p_flags, LPVOID p_context)
{
	if (p_id < g_masterDpid) {
		g_masterDpid = p_id;
	}

	g_playersFound++;
	return TRUE;
}

// Copies the session named g_sessionName into p_context.
// FUNCTION: MW2 0x1001001a
// FUNCTION: MW2GBL 0x10051dbf
// FUNCTION: MW2PREMERCS 0x1006aea5
// FUNCTION: MW2MATROX 0x10005dda
// FUNCTION: MW23DFX 0x100358b0
// FUNCTION: MW2ATI 0x100344b0
// FUNCTION: MW2S3 0x1003e360
// FUNCTION: MW2POWERVR 0x1002ef30
BOOL PASCAL FindSessionCallback(LPDPSESSIONDESC p_desc, LPVOID p_context, LPDWORD p_timeout, DWORD p_flags)
{
	if (p_flags & DPESC_TIMEDOUT) {
		return FALSE;
	}

	if (strcmp(p_desc->szSessionName, g_sessionName) == 0) {
#ifdef MW2_STRUCT_COPY_MEMCPY
		memcpy(p_context, p_desc, sizeof(DPSESSIONDESC));
#else
		*(DPSESSIONDESC*) p_context = *p_desc;
#endif
	}

	return FALSE;
}

// Picks the IPX service provider.
// FUNCTION: MW2 0x10010098
// FUNCTION: MW2GBL 0x10051e13
// FUNCTION: MW2PREMERCS 0x1006aef9
// FUNCTION: MW2MATROX 0x10005e58
// FUNCTION: MW23DFX 0x10035930
// FUNCTION: MW2ATI 0x10034530
// FUNCTION: MW2S3 0x1003e3e0
// FUNCTION: MW2POWERVR 0x1002efb0
BOOL PASCAL FindIpxProviderCallback(LPGUID p_guid, LPSTR p_name, DWORD p_major, DWORD p_minor, LPVOID p_context)
{
#ifdef MW2_NAME_STRCMP
	if (strcmp(p_name, "WinSock IPX Connection For DirectPlay") == 0) {
#else
	if (memcmp(p_name, "WinSock IPX Connection For DirectPlay", 38) == 0) {
#endif
		g_serviceProvider = p_guid;
	}

	return TRUE;
}

// Looks for the session named g_sessionName, into p_desc.
// FUNCTION: MW2 0x100100cc
// FUNCTION: MW2GBL 0x10051e4b
// FUNCTION: MW2PREMERCS 0x1006af31
// FUNCTION: MW2MATROX 0x10005e8c
// FUNCTION: MW23DFX 0x10035970
// FUNCTION: MW2ATI 0x10034570
// FUNCTION: MW2S3 0x1003e420
// FUNCTION: MW2POWERVR 0x1002eff0
MechS32 FindSession(LPDPSESSIONDESC p_desc)
{
	HRESULT result;
	DPSESSIONDESC desc;

#ifdef MW2_STRUCT_COPY_MEMCPY
	memcpy(&desc, p_desc, sizeof(DPSESSIONDESC));
#else
	desc = *p_desc;
#endif
	result = g_directPlay->lpVtbl
				 ->EnumSessions(g_directPlay, &desc, 500, FindSessionCallback, p_desc, DPENUMSESSIONS_AVAILABLE);
	if (result) {
		return 0;
	}

	if (strcmp(p_desc->szSessionName, g_sessionName) == 0) {
		return 1;
	}
#ifdef MW2_NET_RETURN_ZERO

	return 0;
#endif
}

// FUNCTION: MW2 0x10010178
// FUNCTION: MW2GBL 0x10051ecd
// FUNCTION: MW2PREMERCS 0x1006afb3
// FUNCTION: MW2MATROX 0x10005f38
// FUNCTION: MW23DFX 0x10035a40
// FUNCTION: MW2ATI 0x10034640
// FUNCTION: MW2S3 0x1003e4f0
// FUNCTION: MW2POWERVR 0x1002f0c0
MechS32 StartExternalIO(NetLaunchInfo* p_netLaunch)
{
	HRESULT result;
	DPSESSIONDESC desc;
	GUID guid;
	MechS32 unk0x04;

	guid = g_sessionGuid;
	unk0x04 = 1;
	if (p_netLaunch) {
		g_launchedByShell = 1;
		g_directPlay = p_netLaunch->m_directPlay;
		if (!g_directPlay) {
			DebugPrint("StartExternalIO(): No DirectPlay object.");
			return 0;
		}

		g_localDpid = p_netLaunch->m_localPlayerId;
		g_masterDpid = g_localDpid;
		g_netState = 1;
		ElectMaster();
		g_currentClock = GetGameClock();
		g_realClock = GetRealClock();
		return 1;
	}
	else {
		DirectPlayEnumerate(FindIpxProviderCallback, NULL);
		if (!g_serviceProvider) {
			DebugPrint("StartExternalIO() No DPlay service provider.");
			return 0;
		}

		result = DirectPlayCreate(g_serviceProvider, &g_directPlay, NULL);
		if (!g_directPlay) {
			DebugPrint("StartExternalIO() DirectPlayCreate() failed.");
			return 0;
		}

		memset(&desc, 0, sizeof(desc));
		desc.dwSize = sizeof(desc);
		desc.dwMaxPlayers = 8;
		desc.guidSession = g_sessionGuid;
		strcpy(desc.szSessionName, g_sessionName);
		if (g_netRole == 1) {
			desc.dwFlags = DPOPEN_CREATESESSION;
			result = g_directPlay->lpVtbl->Open(g_directPlay, &desc);
			if (result) {
				DebugPrint("StartExternalIO() DPlay:Open(CREATESESSION) failed.");
				return 0;
			}

			result = g_directPlay->lpVtbl
						 ->CreatePlayer(g_directPlay, &g_localDpid, g_sessionName, "Master Mech Player", NULL);
		}
		else {
			DebugPrint("StartExternalIO() Searching for session...");
			for (;;) {
				if (FindSession(&desc)) {
					break;
				}

				if (KeyboardPollKeyCode() == 0x1b) {
					return 0;
				}
			}

			desc.dwFlags = DPOPEN_OPENSESSION;
			result = g_directPlay->lpVtbl->Open(g_directPlay, &desc);
			if (result) {
				DebugPrint("StartExternalIO() DPlay:Open(OPENSESSION) failed.");
				return 0;
			}

			result = g_directPlay->lpVtbl
						 ->CreatePlayer(g_directPlay, &g_localDpid, g_sessionName, "Slave Mech2 Player", NULL);
		}

		if (result) {
			DebugPrint("StartExternalIO() DPlay:CreatePlayer() failed.");
			return 0;
		}

		while (g_playersFound < g_isNetworkGame) {
			if (g_directPlay) {
				g_masterDpid = g_localDpid;
				g_playersFound = 0;
				result =
					g_directPlay->lpVtbl->EnumPlayers(g_directPlay, 500, CountPlayersCallback, NULL, DPENUMPLAYERS_ALL);
			}

			DebugPrint("StartExternalIO() Located %d of %d players.", g_playersFound, g_isNetworkGame);
			if (KeyboardPollKeyCode() == 0x1b) {
				return 0;
			}
		}

		g_netState = 1;
		ElectMaster();
		g_currentClock = GetGameClock();
		g_realClock = GetRealClock();
		return 1;
	}

	// Unreachable: both arms return.
	if (p_netLaunch && (p_netLaunch->m_unk0x14 & 1)) {
		g_stateInterval = 0x2d;
	}

	return 1;
}

// Sends SS and leaves the session, then stops the network.
// FUNCTION: MW2 0x10010539
// FUNCTION: MW2GBL 0x1005227c
// FUNCTION: MW2PREMERCS 0x1006b362
// FUNCTION: MW2MATROX 0x100062de
// FUNCTION: MW23DFX 0x10035e00
// FUNCTION: MW2ATI 0x10034a00
// FUNCTION: MW2S3 0x1003e8d0
// FUNCTION: MW2POWERVR 0x1002f480
MechS32 StopExternalIO(void)
{
	MechChar msg[] = "SS";

	if (!g_launchedByShell) {
		if (g_directPlay && g_localDpid) {
			if (g_netRole) {
				NetSend((MechU8*) msg, 2);
			}

			g_directPlay->lpVtbl->DestroyPlayer(g_directPlay, g_localDpid);
			g_localDpid = 0;
		}

		if (g_directPlay && !g_launchedByShell) {
			g_directPlay->lpVtbl->Close(g_directPlay);
			g_directPlay = NULL;
		}
	}
	else if (g_directPlay && g_localDpid && g_netRole) {
		NetSend((MechU8*) msg, 2);
	}

	if (g_netState != 1) {
		return 1;
	}
	else {
		g_netState = 2;
	}

	g_netRole = 0;
	g_clockMode = 0;
#ifdef MW2_NET_RETURN_ZERO
	return 0;
#endif
}

// Counts the players and elects the one with the lowest id master. Alone, the network stops.
// FUNCTION: MW2 0x10010669
// FUNCTION: MW2GBL 0x100523ac
// FUNCTION: MW2PREMERCS 0x1006b492
// FUNCTION: MW2MATROX 0x1000640e
// FUNCTION: MW23DFX 0x10035f40
// FUNCTION: MW2ATI 0x10034b40
// FUNCTION: MW2S3 0x1003ea10
// FUNCTION: MW2POWERVR 0x1002f5c0
void ElectMaster(void)
{
	HRESULT result;

	if (g_directPlay) {
		g_masterDpid = g_localDpid;
		g_playersFound = 0;
		result = g_directPlay->lpVtbl->EnumPlayers(g_directPlay, 0, CountPlayersCallback, NULL, DPENUMPLAYERS_GROUP);
	}

	DebugPrint("ElectMaster() found %d players.  MasterDPID is %d\n", g_playersFound, g_masterDpid);
	if (g_playersFound == 1) {
		g_netState = 2;
		g_netRole = 0;
		g_clockMode = 0;
		g_goLaunch |= 1;
	}
	else if (g_localDpid == g_masterDpid) {
		g_netRole = 1;
		g_clockMode = 0;
	}
	else {
		g_netRole = 2;
		g_clockMode = 2;
	}
}
