#ifndef PILOTRECORD_H
#define PILOTRECORD_H

#include "decomp.h"
#include "types.h"

#ifdef MW2SHELL_PILOT_STAR
#include "customstar.h"
#endif

class TextGlyph;

// SIZE 0x3c
// One pilot career record; the roster file MW2REG.CFG holds 20 of them. Ghost Bear's Legacy's is 0x204
// bytes: its own members follow the callsign, and its m_glyph is at 0x200.
struct PilotRecord {
	undefined4 m_inUse;        // 0x00 — 1 for a registered pilot, 0 for an empty slot
	undefined4 m_active;       // 0x04 — the pilot last selected on the roster
	undefined4 m_clan;         // 0x08 — index into g_clanNames: 0 Wolf, 1 Jade Falcon
	MechS32 m_mission;         // 0x0c — missions completed, the index of the next
	MechS32 m_rank;            // 0x10 — index into g_rankNames
	MechS32 m_honor;           // 0x14
	undefined4 m_kills;        // 0x18 — mechs and vehicles
	undefined4 m_hits;         // 0x1c
	undefined4 m_shotsFired;   // 0x20
	undefined4 m_unk0x24;      // 0x24 — only cleared, with the statistics before it
	MechChar m_callsign[0x10]; // 0x28
#ifdef MW2SHELL_PILOT_STAR
	MechChar m_baseCallsign[0x10]; // 0x38 — as typed: m_callsign is this and m_unk0x48, "%s %02d", once that isn't 0
	MechS32 m_unk0x48;             // 0x48
	undefined4 m_unk0x4c;          // 0x4c
	undefined4 m_unk0x50;          // 0x50
	CustomStar m_star;             // 0x54 — the player's star, kept when the roster is saved
	CustomStar m_trialStar;        // 0x128 — the player's star, kept while the trials' screen runs
	undefined4 m_unk0x1fc;         // 0x1fc
#endif
	TextGlyph* m_glyph; // 0x38 (0x200) — the callsign on the roster screen, not saved
};

#endif // PILOTRECORD_H
