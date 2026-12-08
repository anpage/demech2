#ifndef DEBRIEF_H
#define DEBRIEF_H

#include "tmpackdatabase.h"
#include "types.h"

// The functions and globals of debrief.cpp that other units use.
void DrawMissionDebrief(TMPackDataBase* p_database, MechS32 p_campaign, char** p_scenario);
#ifdef MW2SHELL_VIDEO_CHAINS
void StartDebriefVideos();
void StartAfterDebriefVideos();
#endif

#endif // DEBRIEF_H
