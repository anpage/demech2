#include "premercs/aiflags.h"

#include "ai.h"
#include "decomp.h"
#include "types.h"

// The AI's flags, which the early Mercenaries build keeps in an object of their own between the AI
// log's names (ainames.c) and ai.c: its data starts 4-aligned after the names' strings, where ai.c's
// own is 8-aligned.

// GLOBAL: MW2PREMERCS 0x100b1414
MechS32 g_lairdoCheat = 0;

// Nothing refers to it in the early Mercenaries build (Player::m_spreadTargets replaced it).
// GLOBAL: MW2PREMERCS 0x100b1418
MechS32 g_aiSpreadTargets = 0;

// GLOBAL: MW2PREMERCS 0x100b141c
MechS32 g_localStarAssigned = 0;
