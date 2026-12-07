#ifndef SIMHANDOFF_H
#define SIMHANDOFF_H

#include "simhandoffstate.h"
#include "types.h"

#include <windows.h>

// The functions and globals of simhandoff.cpp that other units use.
extern MechChar g_missionName[0x10];
extern SimHandoffState g_simHandoff;

#ifdef MW2SHELL_CHEAT_CALLSIGNS
void FUN_10022f40();
void FUN_10022f5a();
#endif
void ReadSimHandoff(BOOL p_fromSim, MechS32* p_campaign, MechU8* p_pilotChosen, char** p_scenario);
void WriteSimHandoff(UINT p_msg, MechS32 p_campaign, MechU8 p_pilotChosen, const char* p_scenario);

#endif // SIMHANDOFF_H
