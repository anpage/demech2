#ifndef MISSIONRECORD_H
#define MISSIONRECORD_H

#include "decomp.h"
#include "menuscreen.h"
#include "shellvideolist.h"
#include "types.h"

#pragma pack(1)
// SIZE 0x39
// What Ghost Bear's Legacy's shell shows of each campaign mission, indexed like the campaign's
// CampaignMission table: the briefing and debriefing videos, and lists of videos. The first list
// plays full screen before the mission screen (StartMissionVideos).
struct MissionRecord {
	MechChar* m_briefing;       // 0x00 — "bassbrf1"
	MechChar* m_unk0x04;        // 0x04
	MechChar* m_debriefing;     // 0x08 — "bassdbfs"
	MechS32 m_unk0x0c;          // 0x0c — a sound, -1 for none
	MechS32 m_unk0x10;          // 0x10 — a sound, -1 for none
	undefined4 m_unk0x14;       // 0x14
	undefined m_unk0x18;        // 0x18
	undefined4 m_unk0x19;       // 0x19
	undefined4 m_unk0x1d;       // 0x1d
	ShellVideoList m_videos[3]; // 0x21
};
#pragma pack()

// The records of gbl/menudata.cpp, by mission.
extern MissionRecord g_missionRecords[23];
// By mission, the scenarios a failure leads to, by the pilot's count of failures, or NULL; all NULL
// until filled in at run time.
extern MechChar** g_unk0x10078d40[24];

// The mission screen's own tables in gbl/menudata.cpp: its buttons and picture, and the two lists
// of videos it loops through.
extern MenuScreen g_missionScreens[2];
extern ShellVideoList g_unk0x10078dc0;
extern ShellVideoList g_unk0x10078dc8;

#endif // MISSIONRECORD_H
