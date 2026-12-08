#include "menudata.h"

#include "campaignmission.h"
#include "decomp.h"
#include "formation.h"
#include "mainmenubutton.h"
#include "menuscreen.h"
#include "types.h"

#include <windows.h>

// Ghost Bear's Legacy's menu screens and campaign tables (the 31st Century Combat shell has its
// own, 31cc/menudata.cpp). The original links this data as an object of its own, after
// shellmain.cpp's, with no code: the tables, then the strings they point to (from 0x100797c0).
// The expansion kept the 31st Century Combat shell's tables it no longer shows (Wolf's ready
// room, the Jade Falcon screens) and added its own: three variants of the clan hall, the mission
// screen, the hall of honor and a record of videos for each mission.

// A video a screen plays: its name and where, as PlayVideo takes them.
// SIZE 0x10
struct ShellVideo {
	MechChar* m_name;  // 0x00
	MechS32 m_x;       // 0x04
	MechS32 m_y;       // 0x08
	MechS32 m_unk0x0c; // 0x0c — a sound, -1 for none
};

// SIZE 0x08
struct ShellVideoList {
	MechS32 m_count;      // 0x00
	ShellVideo* m_videos; // 0x04
};

#pragma pack(1)
// SIZE 0x39
// What the shell shows of each campaign mission, indexed like the campaign's CampaignMission
// table: the briefing and debriefing videos, and lists of videos.
struct MissionRecord {
	MechChar* m_briefing;        // 0x00 — "bassbrf1"
	MechChar* m_unk0x04;         // 0x04
	MechChar* m_debriefing;      // 0x08 — "bassdbfs"
	MechS32 m_unk0x0c;           // 0x0c — a sound, -1 for none
	MechS32 m_unk0x10;           // 0x10 — a sound, -1 for none
	undefined4 m_unk0x14;        // 0x14
	undefined m_unk0x18;         // 0x18
	undefined4 m_unk0x19;        // 0x19
	undefined4 m_unk0x1d;        // 0x1d
	ShellVideoList m_unk0x21[3]; // 0x21
};
#pragma pack()

DECOMP_SIZE_ASSERT(ShellVideo, 0x10)
DECOMP_SIZE_ASSERT(ShellVideoList, 0x08)
DECOMP_SIZE_ASSERT(MissionRecord, 0x39)

extern MechS32 g_echelonLeftPositions[6];
extern MechS32 g_echelonRightPositions[6];
extern MechS32 g_lineAbreastPositions[6];
extern MechS32 g_lineAsternPositions[6];
extern MechS32 g_vFormPositions[6];
extern MechS32 g_wedgePositions[6];

// GLOBAL: MW2SHELLGBL 0x10079840
MechChar g_clanHall0Label0[0x14] = "MISSION COMPUTER";

// GLOBAL: MW2SHELLGBL 0x10079854
MechChar g_clanHall0Label1[0x08] = "~EXIT";

// GLOBAL: MW2SHELLGBL 0x1007985c
MechChar g_clanHall0Label2[0x0c] = "REGISTER";

// GLOBAL: MW2SHELLGBL 0x10079868
MechChar g_clanHall0Label3[0x14] = "COMBAT SIMULATOR";

// GLOBAL: MW2SHELLGBL 0x1007987c
MechChar g_clanHall0Label4[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079880
MechChar g_clanHall0Video0[0x0c] = "agbcom01";

// GLOBAL: MW2SHELLGBL 0x1007988c
MechChar g_clanHall0Video1[0x0c] = "agball01";

// GLOBAL: MW2SHELLGBL 0x10079898
MechChar g_clanHall0Video2[0x0c] = "agbcom02";

// GLOBAL: MW2SHELLGBL 0x100798a4
MechChar g_clanHall0Video3[0x0c] = "agbcom03";

// GLOBAL: MW2SHELLGBL 0x100798b0
MechChar g_clanHall0Video4[0x0c] = "agbcom04";

// GLOBAL: MW2SHELLGBL 0x100798bc
MechChar g_clanHall0Video5[0x08] = "agbchmc";

// GLOBAL: MW2SHELLGBL 0x100798c4
MechChar g_clanHall1Label0[0x14] = "MISSION COMPUTER";

// GLOBAL: MW2SHELLGBL 0x100798d8
MechChar g_clanHall1Label1[0x08] = "~EXIT";

// GLOBAL: MW2SHELLGBL 0x100798e0
MechChar g_clanHall1Label2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100798e4
MechChar g_clanHall1Label3[0x14] = "COMBAT SIMULATOR";

// GLOBAL: MW2SHELLGBL 0x100798f8
MechChar g_clanHall1Label4[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100798fc
MechChar g_clanHall1Video0[0x0c] = "agbbr001";

// GLOBAL: MW2SHELLGBL 0x10079908
MechChar g_clanHall1Video1[0x0c] = "agbbr002";

// GLOBAL: MW2SHELLGBL 0x10079914
MechChar g_clanHall1Video2[0x0c] = "agbbr003";

// GLOBAL: MW2SHELLGBL 0x10079920
MechChar g_clanHall2Label0[0x14] = "~MISSION COMPUTER";

// GLOBAL: MW2SHELLGBL 0x10079934
MechChar g_clanHall2Label1[0x08] = "~EXIT";

// GLOBAL: MW2SHELLGBL 0x1007993c
MechChar g_clanHall2Label2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079940
MechChar g_clanHall2Label3[0x14] = "COMBAT SIMULATOR";

// GLOBAL: MW2SHELLGBL 0x10079954
MechChar g_clanHall2Label4[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079958
MechChar g_clanHall2Video0[0x0c] = "agbtb001";

// GLOBAL: MW2SHELLGBL 0x10079964
MechChar g_clanHall2Video1[0x0c] = "agbtb002";

// GLOBAL: MW2SHELLGBL 0x10079970
MechChar g_clanHall2Video2[0x0c] = "agbtb003";

// GLOBAL: MW2SHELLGBL 0x1007997c
MechChar g_clanHall2Video3[0x0c] = "agbtb004";

// GLOBAL: MW2SHELLGBL 0x10079988
MechChar g_clanHall2Video4[0x0c] = "agbtb005";

// GLOBAL: MW2SHELLGBL 0x10079994
MechChar g_missionScreenLabel0[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079998
MechChar g_missionScreenLabel1[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007999c
MechChar g_missionScreenLabel2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799a0
MechChar g_missionScreenLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799a4
MechChar g_missionScreenLabel4[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799a8
MechChar g_missionScreenLabel5[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799ac
MechChar g_missionScreenLabel6[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799b0
MechChar g_missionScreenLabel7[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799b4
MechChar g_missionScreenLabel8[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799b8
MechChar g_missionScreenLabel9[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799bc
MechChar g_missionScreenLabel10[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799c0
MechChar g_missionScreenLabel11[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799c4
MechChar g_missionScreenLabel12[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799c8
MechChar g_hallOfHonorLabel0[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799cc
MechChar g_hallOfHonorLabel1[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799d0
MechChar g_hallOfHonorLabel2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799d4
MechChar g_hallOfHonorLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799d8
MechChar g_hallOfHonorLabel4[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799dc
MechChar g_hallOfHonorLabel5[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799e0
MechChar g_hallOfHonorLabel6[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799e4
MechChar g_hallOfHonorLabel7[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799e8
MechChar g_hallOfHonorLabel8[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799ec
MechChar g_hallOfHonorLabel9[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799f0
MechChar g_hallOfHonorLabel10[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799f4
MechChar g_rosterLabel0[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799f8
MechChar g_rosterLabel1[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x100799fc
MechChar g_rosterLabel2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a00
MechChar g_rosterLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a04
MechChar g_rosterLabel4[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a08
MechChar g_rosterLabel5[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a0c
MechChar g_rosterLabel6[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a10
MechChar g_rosterLabel7[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a14
MechChar g_rosterLabel8[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a18
MechChar g_rosterLabel9[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a1c
MechChar g_rosterLabel10[0x0c] = "<~ACCEPT";

// GLOBAL: MW2SHELLGBL 0x10079a28
MechChar g_rosterLabel11[0x18] = "<~DELETE MECHWARRIOR";

// GLOBAL: MW2SHELLGBL 0x10079a40
MechChar g_rosterLabel12[0x18] = "<~LAUNCH OLD MISSION";

// GLOBAL: MW2SHELLGBL 0x10079a58
MechChar g_rosterLabel13[0x10] = "<~PILOT INFO";

// GLOBAL: MW2SHELLGBL 0x10079a68
MechChar g_archiveLabel0[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a6c
MechChar g_archiveLabel1[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a70
MechChar g_archiveLabel2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079a74
MechChar g_archiveLabel3[0x08] = "~BACK";

// GLOBAL: MW2SHELLGBL 0x10079a7c
MechChar g_readyRoomLabel0[0x0c] = "CLAN HALL";

// GLOBAL: MW2SHELLGBL 0x10079a88
MechChar g_readyRoomLabel1[0x0c] = "~MECH LAB";

// GLOBAL: MW2SHELLGBL 0x10079a94
MechChar g_readyRoomLabel2[0x10] = "~STAR CONFIG";

// GLOBAL: MW2SHELLGBL 0x10079aa4
MechChar g_readyRoomLabel3[0x14] = "~MISSION BRIEFING";

// GLOBAL: MW2SHELLGBL 0x10079ab8
MechChar g_readyRoomLabel4[0x0c] = "<~YELLOW";

// GLOBAL: MW2SHELLGBL 0x10079ac4
MechChar g_readyRoomLabel5[0x0c] = "<~ORANGE";

// GLOBAL: MW2SHELLGBL 0x10079ad0
MechChar g_readyRoomLabel6[0x08] = "<~TEAL";

// GLOBAL: MW2SHELLGBL 0x10079ad8
MechChar g_readyRoomLabel7[0x08] = "<~TAUPE";

// GLOBAL: MW2SHELLGBL 0x10079ae0
MechChar g_readyRoomLabel8[0x08] = "<~JENNY";

// GLOBAL: MW2SHELLGBL 0x10079ae8
MechChar g_readyRoomLabel9[0x08] = "<~SABLE";

// GLOBAL: MW2SHELLGBL 0x10079af0
MechChar g_readyRoomLabel10[0x08] = "<~GREY";

// GLOBAL: MW2SHELLGBL 0x10079af8
MechChar g_readyRoomLabel11[0x08] = "<~BROWN";

// GLOBAL: MW2SHELLGBL 0x10079b00
MechChar g_readyRoomLabel12[0x08] = "<~AMY";

// GLOBAL: MW2SHELLGBL 0x10079b08
MechChar g_readyRoomLabel13[0x0c] = "<~SILVER";

// GLOBAL: MW2SHELLGBL 0x10079b14
MechChar g_readyRoomLabel14[0x08] = "<~AQUA";

// GLOBAL: MW2SHELLGBL 0x10079b1c
MechChar g_readyRoomLabel15[0x08] = "<~KIM";

// GLOBAL: MW2SHELLGBL 0x10079b24
MechChar g_readyRoomLabel16[0x08] = "<~CYAN";

// GLOBAL: MW2SHELLGBL 0x10079b2c
MechChar g_readyRoomLabel17[0x0c] = "<~MAROON";

// GLOBAL: MW2SHELLGBL 0x10079b38
MechChar g_readyRoomLabel18[0x08] = "<~GOLD";

// GLOBAL: MW2SHELLGBL 0x10079b40
MechChar g_readyRoomLabel19[0x08] = "<~IRENE";

// GLOBAL: MW2SHELLGBL 0x10079b48
MechChar g_briefingLabel0[0x08] = "<~ABORT";

// GLOBAL: MW2SHELLGBL 0x10079b50
MechChar g_briefingLabel1[0x0c] = "<~SITUATION";

// GLOBAL: MW2SHELLGBL 0x10079b5c
MechChar g_briefingLabel2[0x0c] = "<~LAUNCH";

// GLOBAL: MW2SHELLGBL 0x10079b68
MechChar g_briefingLabel3[0x08] = "<~SKIP";

// GLOBAL: MW2SHELLGBL 0x10079b70
MechChar g_situationLabel0[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b74
MechChar g_situationLabel1[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b78
MechChar g_situationLabel2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b7c
MechChar g_situationLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b80
MechChar g_debriefLabel0[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b84
MechChar g_debriefLabel1[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b88
MechChar g_debriefLabel2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b8c
MechChar g_debriefLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b90
MechChar g_aftermathLabel0[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b94
MechChar g_aftermathLabel1[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b98
MechChar g_aftermathLabel2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079b9c
MechChar g_aftermathLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079ba0
MechChar g_starConfigLabel0[0x10] = "<~EXIT CONFIG";

// GLOBAL: MW2SHELLGBL 0x10079bb0
MechChar g_starConfigLabel1[0x0c] = "~MECH LAB";

// GLOBAL: MW2SHELLGBL 0x10079bbc
MechChar g_starConfigLabel2[0x10] = "NEXT FORMATION";

// GLOBAL: MW2SHELLGBL 0x10079bcc
MechChar g_starConfigLabel3[0x10] = "PREV FORMATION";

// GLOBAL: MW2SHELLGBL 0x10079bdc
MechChar g_starConfigLabel4[0x10] = "ADD STARMATE";

// GLOBAL: MW2SHELLGBL 0x10079bec
MechChar g_starConfigLabel5[0x10] = "DELETE STARMATE";

// GLOBAL: MW2SHELLGBL 0x10079bfc
MechChar g_starConfigLabel6[0x0c] = "CHANGE MECH";

// GLOBAL: MW2SHELLGBL 0x10079c08
MechChar g_starConfigLabel7[0x0c] = "CHANGE MECH";

// GLOBAL: MW2SHELLGBL 0x10079c14
MechChar g_starConfigLabel8[0x0c] = "CHANGE MECH";

// GLOBAL: MW2SHELLGBL 0x10079c20
MechChar g_mechBayLabel0[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079c24
MechChar g_mechBayLabel1[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079c28
MechChar g_mechBayLabel2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079c2c
MechChar g_mechBayLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079c30
MechChar g_mechBayLabel4[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079c34
MechChar g_mechBayLabel5[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079c38
MechChar g_mechBayLabel6[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079c3c
MechChar g_mechBayLabel7[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079c40
MechChar g_mechBayLabel8[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079c44
MechChar g_mechBayLabel9[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079c48
MechChar g_jadeFalconClanHallLabel0[0x10] = "CADET TRAINING";

// GLOBAL: MW2SHELLGBL 0x10079c58
MechChar g_jadeFalconClanHallLabel1[0x18] = "ARCHIVE HOLOPROJECTOR";

// GLOBAL: MW2SHELLGBL 0x10079c70
MechChar g_jadeFalconClanHallLabel2[0x0c] = "READY ROOM";

// GLOBAL: MW2SHELLGBL 0x10079c7c
MechChar g_jadeFalconClanHallLabel3[0x0c] = "REGISTER";

// GLOBAL: MW2SHELLGBL 0x10079c88
MechChar g_jadeFalconClanHallLabel4[0x08] = "~EXIT";

// GLOBAL: MW2SHELLGBL 0x10079c90
MechChar g_jadeFalconRosterLabel0[0x14] = "<~NEW ALLEGIANCE";

// GLOBAL: MW2SHELLGBL 0x10079ca4
MechChar g_jadeFalconRosterLabel1[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079ca8
MechChar g_jadeFalconRosterLabel2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079cac
MechChar g_jadeFalconRosterLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079cb0
MechChar g_jadeFalconRosterLabel4[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079cb4
MechChar g_jadeFalconRosterLabel5[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079cb8
MechChar g_jadeFalconRosterLabel6[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079cbc
MechChar g_jadeFalconRosterLabel7[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079cc0
MechChar g_jadeFalconRosterLabel8[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079cc4
MechChar g_jadeFalconRosterLabel9[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079cc8
MechChar g_jadeFalconRosterLabel10[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079ccc
MechChar g_jadeFalconRosterLabel11[0x0c] = "<~ACCEPT";

// GLOBAL: MW2SHELLGBL 0x10079cd8
MechChar g_jadeFalconRosterLabel12[0x18] = "<~DELETE MECHWARRIOR";

// GLOBAL: MW2SHELLGBL 0x10079cf0
MechChar g_jadeFalconRosterLabel13[0x18] = "<~LAUNCH OLD MISSION";

// GLOBAL: MW2SHELLGBL 0x10079d08
MechChar g_jadeFalconRosterLabel14[0x10] = "<~PILOT INFO";

// GLOBAL: MW2SHELLGBL 0x10079d18
MechChar g_jadeFalconArchiveLabel0[0x08] = "~EXIT";

// GLOBAL: MW2SHELLGBL 0x10079d20
MechChar g_jadeFalconArchiveLabel1[0x0c] = "~PREV PAGE";

// GLOBAL: MW2SHELLGBL 0x10079d2c
MechChar g_jadeFalconArchiveLabel2[0x0c] = "~NEXT PAGE";

// GLOBAL: MW2SHELLGBL 0x10079d38
MechChar g_jadeFalconArchiveLabel3[0x08] = "~BACK";

// GLOBAL: MW2SHELLGBL 0x10079d40
MechChar g_jadeFalconReadyRoomLabel0[0x0c] = "CLAN HALL";

// GLOBAL: MW2SHELLGBL 0x10079d4c
MechChar g_jadeFalconReadyRoomLabel1[0x0c] = "~MECH LAB";

// GLOBAL: MW2SHELLGBL 0x10079d58
MechChar g_jadeFalconReadyRoomLabel2[0x10] = "~STAR CONFIG";

// GLOBAL: MW2SHELLGBL 0x10079d68
MechChar g_jadeFalconReadyRoomLabel3[0x14] = "~MISSION BRIEFING";

// GLOBAL: MW2SHELLGBL 0x10079d7c
MechChar g_jadeFalconReadyRoomLabel4[0x08] = "<~PINK";

// GLOBAL: MW2SHELLGBL 0x10079d84
MechChar g_jadeFalconReadyRoomLabel5[0x08] = "<~GREEN";

// GLOBAL: MW2SHELLGBL 0x10079d8c
MechChar g_jadeFalconReadyRoomLabel6[0x08] = "<~RED";

// GLOBAL: MW2SHELLGBL 0x10079d94
MechChar g_jadeFalconReadyRoomLabel7[0x0c] = "<~FUCHSIA";

// GLOBAL: MW2SHELLGBL 0x10079da0
MechChar g_jadeFalconReadyRoomLabel8[0x08] = "<~CINDY";

// GLOBAL: MW2SHELLGBL 0x10079da8
MechChar g_jadeFalconReadyRoomLabel9[0x08] = "<~RUST";

// GLOBAL: MW2SHELLGBL 0x10079db0
MechChar g_jadeFalconReadyRoomLabel10[0x08] = "<~UMBER";

// GLOBAL: MW2SHELLGBL 0x10079db8
MechChar g_jadeFalconReadyRoomLabel11[0x08] = "<~TAN";

// GLOBAL: MW2SHELLGBL 0x10079dc0
MechChar g_jadeFalconReadyRoomLabel12[0x08] = "<~HEIDI";

// GLOBAL: MW2SHELLGBL 0x10079dc8
MechChar g_jadeFalconReadyRoomLabel13[0x08] = "<~PLUM";

// GLOBAL: MW2SHELLGBL 0x10079dd0
MechChar g_jadeFalconReadyRoomLabel14[0x08] = "<~WHITE";

// GLOBAL: MW2SHELLGBL 0x10079dd8
MechChar g_jadeFalconReadyRoomLabel15[0x08] = "<~JILL";

// GLOBAL: MW2SHELLGBL 0x10079de0
MechChar g_jadeFalconReadyRoomLabel16[0x08] = "<~PUCE";

// GLOBAL: MW2SHELLGBL 0x10079de8
MechChar g_jadeFalconReadyRoomLabel17[0x0c] = "<~BLONDE";

// GLOBAL: MW2SHELLGBL 0x10079df4
MechChar g_jadeFalconReadyRoomLabel18[0x0c] = "<~BRONZE";

// GLOBAL: MW2SHELLGBL 0x10079e00
MechChar g_jadeFalconReadyRoomLabel19[0x08] = "<~MARY";

// GLOBAL: MW2SHELLGBL 0x10079e08
MechChar g_jadeFalconBriefingLabel0[0x08] = "<~ABORT";

// GLOBAL: MW2SHELLGBL 0x10079e10
MechChar g_jadeFalconBriefingLabel1[0x0c] = "<~SITUATION";

// GLOBAL: MW2SHELLGBL 0x10079e1c
MechChar g_jadeFalconBriefingLabel2[0x0c] = "<~LAUNCH";

// GLOBAL: MW2SHELLGBL 0x10079e28
MechChar g_jadeFalconBriefingLabel3[0x08] = "<~SKIP";

// GLOBAL: MW2SHELLGBL 0x10079e30
MechChar g_jadeFalconSituationLabel0[0x08] = "<~EXIT";

// GLOBAL: MW2SHELLGBL 0x10079e38
MechChar g_jadeFalconSituationLabel1[0x0c] = "<~PREV PAGE";

// GLOBAL: MW2SHELLGBL 0x10079e44
MechChar g_jadeFalconSituationLabel2[0x0c] = "<~NEXT PAGE";

// GLOBAL: MW2SHELLGBL 0x10079e50
MechChar g_jadeFalconSituationLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079e54
MechChar g_jadeFalconDebriefLabel0[0x08] = "<~EXIT";

// GLOBAL: MW2SHELLGBL 0x10079e5c
MechChar g_jadeFalconDebriefLabel1[0x0c] = "<~AFTERMATH";

// GLOBAL: MW2SHELLGBL 0x10079e68
MechChar g_jadeFalconDebriefLabel2[0x0c] = "<~REPLAY";

// GLOBAL: MW2SHELLGBL 0x10079e74
MechChar g_jadeFalconAftermathLabel0[0x08] = "<~EXIT";

// GLOBAL: MW2SHELLGBL 0x10079e7c
MechChar g_jadeFalconAftermathLabel1[0x0c] = "<~PREV PAGE";

// GLOBAL: MW2SHELLGBL 0x10079e88
MechChar g_jadeFalconAftermathLabel2[0x0c] = "<~NEXT PAGE";

// GLOBAL: MW2SHELLGBL 0x10079e94
MechChar g_jadeFalconAftermathLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x10079e98
MechChar g_jadeFalconStarConfigLabel0[0x10] = "<~EXIT CONFIG";

// GLOBAL: MW2SHELLGBL 0x10079ea8
MechChar g_jadeFalconStarConfigLabel1[0x0c] = "~MECH LAB";

// GLOBAL: MW2SHELLGBL 0x10079eb4
MechChar g_jadeFalconStarConfigLabel2[0x10] = "NEXT FORMATION";

// GLOBAL: MW2SHELLGBL 0x10079ec4
MechChar g_jadeFalconStarConfigLabel3[0x10] = "PREV FORMATION";

// GLOBAL: MW2SHELLGBL 0x10079ed4
MechChar g_jadeFalconStarConfigLabel4[0x10] = "ADD STARMATE";

// GLOBAL: MW2SHELLGBL 0x10079ee4
MechChar g_jadeFalconStarConfigLabel5[0x10] = "DELETE STARMATE";

// GLOBAL: MW2SHELLGBL 0x10079ef4
MechChar g_jadeFalconStarConfigLabel6[0x0c] = "CHANGE MECH";

// GLOBAL: MW2SHELLGBL 0x10079f00
MechChar g_jadeFalconStarConfigLabel7[0x0c] = "CHANGE MECH";

// GLOBAL: MW2SHELLGBL 0x10079f0c
MechChar g_jadeFalconStarConfigLabel8[0x0c] = "CHANGE MECH";

// GLOBAL: MW2SHELLGBL 0x10079f18
MechChar g_jadeFalconMechBayLabel0[0x0c] = "<~EXIT LAB";

// GLOBAL: MW2SHELLGBL 0x10079f24
MechChar g_jadeFalconMechBayLabel1[0x10] = "~STAR CONFIG";

// GLOBAL: MW2SHELLGBL 0x10079f34
MechChar g_jadeFalconMechBayLabel2[0x10] = "NEXT CHASSIS";

// GLOBAL: MW2SHELLGBL 0x10079f44
MechChar g_jadeFalconMechBayLabel3[0x10] = "PREV CHASSIS";

// GLOBAL: MW2SHELLGBL 0x10079f54
MechChar g_jadeFalconMechBayLabel4[0x10] = "NEXT VARIANT";

// GLOBAL: MW2SHELLGBL 0x10079f64
MechChar g_jadeFalconMechBayLabel5[0x10] = "PREV VARIANT";

// GLOBAL: MW2SHELLGBL 0x10079f74
MechChar g_jadeFalconMechBayLabel6[0x0c] = "<~CUSTOMIZE";

// GLOBAL: MW2SHELLGBL 0x10079f80
MechChar g_jadeFalconMechBayLabel7[0x10] = "<~ACCEPT MECH";

// GLOBAL: MW2SHELLGBL 0x10079f90
MechChar g_jadeFalconMechBayLabel8[0x08] = "<~SAVE";

// GLOBAL: MW2SHELLGBL 0x10079f98
MechChar g_jadeFalconMechBayLabel9[0x08] = "<~ABORT";

// GLOBAL: MW2SHELLGBL 0x10079fa0
MechChar g_jadeFalconMechBayLabel10[0x0c] = "<~DELETE";

// GLOBAL: MW2SHELLGBL 0x10079fac
MechChar g_mainMenuLabel0[0x18] = "~TRIALS OF GRIEVANCE";

// GLOBAL: MW2SHELLGBL 0x10079fc4
MechChar g_mainMenuLabel1[0x10] = "~REGISTRATION";

// GLOBAL: MW2SHELLGBL 0x10079fd4
MechChar g_mainMenuLabel2[0x18] = "~JADE FALCON CLAN HALL";

// GLOBAL: MW2SHELLGBL 0x10079fec
MechChar g_mainMenuLabel3[0x08] = "~EXIT";

// GLOBAL: MW2SHELLGBL 0x10079ff4
MechChar g_hallOfHonorExitLabel[0x14] = "EXIT HALL OF HONOR";

// GLOBAL: MW2SHELLGBL 0x1007a008
MechChar g_creditsExitLabel[0x10] = "EXIT CREDITS";

// GLOBAL: MW2SHELLGBL 0x1007a018
MechChar g_missionBriefingLabel0[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a01c
MechChar g_missionBriefingLabel1[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a020
MechChar g_missionBriefingLabel2[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a024
MechChar g_missionBriefingLabel3[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a028
MechChar g_missionBriefingLabel4[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a02c
MechChar g_unk0x1007a02c[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a030
MechChar g_unk0x1007a030[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a034
MechChar g_unk0x1007a034[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a038
MechChar g_unk0x1007a038[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a03c
MechChar g_unk0x1007a03c[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a040
MechChar g_unk0x1007a040[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a044
MechChar g_unk0x1007a044[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a048
MechChar g_unk0x1007a048[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a04c
MechChar g_unk0x1007a04c[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a050
MechChar g_unk0x1007a050[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a054
MechChar g_unk0x1007a054[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a058
MechChar g_unk0x1007a058[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a05c
MechChar g_unk0x1007a05c[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a060
MechChar g_unk0x1007a060[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a064
MechChar g_unk0x1007a064[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a068
MechChar g_unk0x1007a068[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a06c
MechChar g_unk0x1007a06c[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a070
MechChar g_unk0x1007a070[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a074
MechChar g_unk0x1007a074[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a078
MechChar g_unk0x1007a078[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a07c
MechChar g_unk0x1007a07c[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a080
MechChar g_unk0x1007a080[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a084
MechChar g_unk0x1007a084[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a088
MechChar g_unk0x1007a088[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a08c
MechChar g_unk0x1007a08c[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a090
MechChar g_unk0x1007a090[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a094
MechChar g_unk0x1007a094[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a098
MechChar g_unk0x1007a098[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a09c
MechChar g_unk0x1007a09c[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a0a0
MechChar g_unk0x1007a0a0[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a0a4
MechChar g_unk0x1007a0a4[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a0a8
MechChar g_unk0x1007a0a8[0x10] = "NEW MECHWARRIOR";

// GLOBAL: MW2SHELLGBL 0x1007a0b8
MechChar g_unk0x1007a0b8[0x14] = "COMBAT VARIABLES";

// GLOBAL: MW2SHELLGBL 0x1007a0cc
MechChar g_unk0x1007a0cc[0x14] = "COCKPIT CONTROLS";

// GLOBAL: MW2SHELLGBL 0x1007a0e0
MechChar g_unk0x1007a0e0[0x10] = "HALL OF HONOR";

// GLOBAL: MW2SHELLGBL 0x1007a0f0
MechChar g_unk0x1007a0f0[0x0c] = "THE KESHIK";

// GLOBAL: MW2SHELLGBL 0x1007a0fc
MechChar g_unk0x1007a0fc[0x10] = "FLEE TO WINDOWS";

// GLOBAL: MW2SHELLGBL 0x1007a10c
MechChar g_unk0x1007a10c[0x0c] = "silvSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a118
MechChar g_unk0x1007a118[0x0c] = "jennSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a124
MechChar g_unk0x1007a124[0x0c] = "maroSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a130
MechChar g_unk0x1007a130[0x0c] = "aquaSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a13c
MechChar g_unk0x1007a13c[0x0c] = "goldSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a148
MechChar g_unk0x1007a148[0x0c] = "silvSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a154
MechChar g_unk0x1007a154[0x04] = "to";

// GLOBAL: MW2SHELLGBL 0x1007a158
MechChar g_unk0x1007a158[0x08] = "attach";

// GLOBAL: MW2SHELLGBL 0x1007a160
MechChar g_unk0x1007a160[0x08] = "warp";

// GLOBAL: MW2SHELLGBL 0x1007a168
MechChar g_unk0x1007a168[0x04] = "sep";

// GLOBAL: MW2SHELLGBL 0x1007a16c
MechChar g_unk0x1007a16c[0x08] = "warp";

// GLOBAL: MW2SHELLGBL 0x1007a174
MechChar g_unk0x1007a174[0x04] = "sep";

// GLOBAL: MW2SHELLGBL 0x1007a178
MechChar g_unk0x1007a178[0x04] = "sep";

// GLOBAL: MW2SHELLGBL 0x1007a17c
MechChar g_unk0x1007a17c[0x08] = "warp";

// GLOBAL: MW2SHELLGBL 0x1007a184
MechChar g_unk0x1007a184[0x08] = "mraid";

// GLOBAL: MW2SHELLGBL 0x1007a18c
MechChar g_unk0x1007a18c[0x08] = "attach";

// GLOBAL: MW2SHELLGBL 0x1007a194
MechChar g_unk0x1007a194[0x08] = "warp";

// GLOBAL: MW2SHELLGBL 0x1007a19c
MechChar g_unk0x1007a19c[0x04] = "sep";

// GLOBAL: MW2SHELLGBL 0x1007a1a0
MechChar g_unk0x1007a1a0[0x08] = "land";

// GLOBAL: MW2SHELLGBL 0x1007a1a8
MechChar g_unk0x1007a1a8[0x04] = "to";

// GLOBAL: MW2SHELLGBL 0x1007a1ac
MechChar g_unk0x1007a1ac[0x08] = "attach";

// GLOBAL: MW2SHELLGBL 0x1007a1b4
MechChar g_unk0x1007a1b4[0x08] = "warp";

// GLOBAL: MW2SHELLGBL 0x1007a1bc
MechChar g_unk0x1007a1bc[0x04] = "sep";

// GLOBAL: MW2SHELLGBL 0x1007a1c0
MechChar g_unk0x1007a1c0[0x04] = "to";

// GLOBAL: MW2SHELLGBL 0x1007a1c4
MechChar g_unk0x1007a1c4[0x08] = "attach";

// GLOBAL: MW2SHELLGBL 0x1007a1cc
MechChar g_unk0x1007a1cc[0x08] = "warp";

// GLOBAL: MW2SHELLGBL 0x1007a1d4
MechChar g_unk0x1007a1d4[0x04] = "to";

// GLOBAL: MW2SHELLGBL 0x1007a1d8
MechChar g_unk0x1007a1d8[0x08] = "attach";

// GLOBAL: MW2SHELLGBL 0x1007a1e0
MechChar g_unk0x1007a1e0[0x08] = "warp";

// GLOBAL: MW2SHELLGBL 0x1007a1e8
MechChar g_unk0x1007a1e8[0x04] = "sep";

// GLOBAL: MW2SHELLGBL 0x1007a1ec
MechChar g_unk0x1007a1ec[0x08] = "warp";

// GLOBAL: MW2SHELLGBL 0x1007a1f4
MechChar g_unk0x1007a1f4[0x04] = "sep";

// GLOBAL: MW2SHELLGBL 0x1007a1f8
MechChar g_unk0x1007a1f8[0x08] = "land";

// GLOBAL: MW2SHELLGBL 0x1007a200
MechChar g_unk0x1007a200[0x08] = "mend";

// GLOBAL: MW2SHELLGBL 0x1007a208
MechChar g_unk0x1007a208[0x08] = "attach";

// GLOBAL: MW2SHELLGBL 0x1007a210
MechChar g_unk0x1007a210[0x08] = "warp";

// GLOBAL: MW2SHELLGBL 0x1007a218
MechChar g_unk0x1007a218[0x04] = "sep";

// GLOBAL: MW2SHELLGBL 0x1007a21c
MechChar g_unk0x1007a21c[0x08] = "land";

// GLOBAL: MW2SHELLGBL 0x1007a224
MechChar g_unk0x1007a224[0x08] = "attach";

// GLOBAL: MW2SHELLGBL 0x1007a22c
MechChar g_mission0Briefing[0x0c] = "bassbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a238
MechChar g_mission0Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a23c
MechChar g_mission0Debriefing[0x0c] = "bassdbfs";

// GLOBAL: MW2SHELLGBL 0x1007a248
MechChar g_mission1Briefing[0x0c] = "jessbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a254
MechChar g_mission1Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a258
MechChar g_mission1Debriefing[0x0c] = "jessdbfs";

// GLOBAL: MW2SHELLGBL 0x1007a264
MechChar g_mission2Briefing[0x0c] = "claibrf1";

// GLOBAL: MW2SHELLGBL 0x1007a270
MechChar g_mission2Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a274
MechChar g_mission2Debriefing[0x0c] = "claidbfs";

// GLOBAL: MW2SHELLGBL 0x1007a280
MechChar g_mission3Briefing[0x0c] = "newcbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a28c
MechChar g_mission3Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a290
MechChar g_mission3Debriefing[0x0c] = "newcdbfs";

// GLOBAL: MW2SHELLGBL 0x1007a29c
MechChar g_mission4Briefing[0x0c] = "jeehbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a2a8
MechChar g_mission4Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a2ac
MechChar g_mission4Debriefing[0x0c] = "jeehdbfs";

// GLOBAL: MW2SHELLGBL 0x1007a2b8
MechChar g_mission5Briefing[0x0c] = "tim_brf1";

// GLOBAL: MW2SHELLGBL 0x1007a2c4
MechChar g_mission5Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a2c8
MechChar g_mission5Debriefing[0x0c] = "tim_dbfs";

// GLOBAL: MW2SHELLGBL 0x1007a2d4
MechChar g_mission6Briefing[0x0c] = "andybrf1";

// GLOBAL: MW2SHELLGBL 0x1007a2e0
MechChar g_mission6Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a2e4
MechChar g_mission6Debriefing[0x0c] = "andydbfs";

// GLOBAL: MW2SHELLGBL 0x1007a2f0
MechChar g_mission7Briefing[0x0c] = "fostbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a2fc
MechChar g_mission7Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a300
MechChar g_mission7Debriefing[0x0c] = "fostdbfs";

// GLOBAL: MW2SHELLGBL 0x1007a30c
MechChar g_mission8Briefing[0x0c] = "hoffbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a318
MechChar g_mission8Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a31c
MechChar g_mission8Debriefing[0x0c] = "hoffdbfs";

// GLOBAL: MW2SHELLGBL 0x1007a328
MechChar g_mission9Briefing[0x0c] = "zackbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a334
MechChar g_mission9Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a338
MechChar g_mission9Debriefing[0x0c] = "zackdbfs";

// GLOBAL: MW2SHELLGBL 0x1007a344
MechChar g_mission10Briefing[0x0c] = "seanbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a350
MechChar g_mission10Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a354
MechChar g_mission10Debriefing[0x0c] = "seandbfs";

// GLOBAL: MW2SHELLGBL 0x1007a360
MechChar g_mission11Briefing[0x0c] = "franbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a36c
MechChar g_mission11Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a370
MechChar g_mission11Debriefing[0x0c] = "frandbfs";

// GLOBAL: MW2SHELLGBL 0x1007a37c
MechChar g_mission12Briefing[0x0c] = "asahbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a388
MechChar g_mission12Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a38c
MechChar g_mission12Debriefing[0x0c] = "asahdbfs";

// GLOBAL: MW2SHELLGBL 0x1007a398
MechChar g_mission13Briefing[0x0c] = "petebrf1";

// GLOBAL: MW2SHELLGBL 0x1007a3a4
MechChar g_mission13Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a3a8
MechChar g_mission13Debriefing[0x0c] = "petedbfs";

// GLOBAL: MW2SHELLGBL 0x1007a3b4
MechChar g_mission14Briefing[0x0c] = "cathbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a3c0
MechChar g_mission14Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a3c4
MechChar g_mission14Debriefing[0x0c] = "cathdbfs";

// GLOBAL: MW2SHELLGBL 0x1007a3d0
MechChar g_mission15Briefing[0x0c] = "sashbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a3dc
MechChar g_mission15Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a3e0
MechChar g_mission15Debriefing[0x0c] = "sashdbfs";

// GLOBAL: MW2SHELLGBL 0x1007a3ec
MechChar g_mission16Briefing[0x0c] = "branbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a3f8
MechChar g_mission16Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a3fc
MechChar g_mission16Debriefing[0x0c] = "brandbfs";

// GLOBAL: MW2SHELLGBL 0x1007a408
MechChar g_mission17Briefing[0x0c] = "gui1brf1";

// GLOBAL: MW2SHELLGBL 0x1007a414
MechChar g_mission17Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a418
MechChar g_mission17Debriefing[0x0c] = "gui1dbfs";

// GLOBAL: MW2SHELLGBL 0x1007a424
MechChar g_mission18Briefing[0x0c] = "gui2brf1";

// GLOBAL: MW2SHELLGBL 0x1007a430
MechChar g_mission18Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a434
MechChar g_mission18Debriefing[0x0c] = "gui2dbfs";

// GLOBAL: MW2SHELLGBL 0x1007a440
MechChar g_mission19Briefing[0x0c] = "gui3brf1";

// GLOBAL: MW2SHELLGBL 0x1007a44c
MechChar g_mission19Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a450
MechChar g_mission19Debriefing[0x0c] = "gui3dbfs";

// GLOBAL: MW2SHELLGBL 0x1007a45c
MechChar g_mission20Briefing[0x0c] = "gui4brf1";

// GLOBAL: MW2SHELLGBL 0x1007a468
MechChar g_mission20Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a46c
MechChar g_mission20Debriefing[0x0c] = "gui4dbfs";

// GLOBAL: MW2SHELLGBL 0x1007a478
MechChar g_mission21Briefing[0x0c] = "guinbrf1";

// GLOBAL: MW2SHELLGBL 0x1007a484
MechChar g_mission21Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a488
MechChar g_mission21Debriefing[0x0c] = "guindbfs";

// GLOBAL: MW2SHELLGBL 0x1007a494
MechChar g_mission22Briefing[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a498
MechChar g_mission22Unk0x04[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a49c
MechChar g_mission22Debriefing[0x04] = "";

// GLOBAL: MW2SHELLGBL 0x1007a4a0
MechChar g_mission0Scenario[0x0c] = "bassSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a4ac
MechChar g_mission0Title[0x14] = "Trial on Alshain";

// GLOBAL: MW2SHELLGBL 0x1007a4c0
MechChar g_mission1Scenario[0x0c] = "jessSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a4cc
MechChar g_mission1Title[0x14] = "Defend on Mannedorf";

// GLOBAL: MW2SHELLGBL 0x1007a4e0
MechChar g_mission2Scenario[0x0c] = "claiSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a4ec
MechChar g_mission2Title[0x14] = "Patrol on Mannedorf";

// GLOBAL: MW2SHELLGBL 0x1007a500
MechChar g_mission3Scenario[0x0c] = "newcSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a50c
MechChar g_mission3Title[0x14] = "Trial on Alshain";

// GLOBAL: MW2SHELLGBL 0x1007a520
MechChar g_mission4Scenario[0x0c] = "jeehSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a52c
MechChar g_mission4Title[0x14] = "Defend on Chandler";

// GLOBAL: MW2SHELLGBL 0x1007a540
MechChar g_mission5Scenario[0x0c] = "tim_SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a54c
MechChar g_mission5Title[0x14] = "Strike on Chandler";

// GLOBAL: MW2SHELLGBL 0x1007a560
MechChar g_mission6Scenario[0x0c] = "andySCN1";

// GLOBAL: MW2SHELLGBL 0x1007a56c
MechChar g_mission6Title[0x14] = "Strike on Wolcott";

// GLOBAL: MW2SHELLGBL 0x1007a580
MechChar g_mission7Scenario[0x0c] = "fostSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a58c
MechChar g_mission7Title[0x14] = "Circle of Equals";

// GLOBAL: MW2SHELLGBL 0x1007a5a0
MechChar g_mission8Scenario[0x0c] = "hoffSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a5ac
MechChar g_mission8Title[0x14] = "Raid on Jeanette";

// GLOBAL: MW2SHELLGBL 0x1007a5c0
MechChar g_mission9Scenario[0x0c] = "zackSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a5cc
MechChar g_mission9Title[0x14] = "Defend on Jumpship";

// GLOBAL: MW2SHELLGBL 0x1007a5e0
MechChar g_mission10Scenario[0x0c] = "seanSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a5ec
MechChar g_mission10Title[0x14] = "Trial of Possession";

// GLOBAL: MW2SHELLGBL 0x1007a600
MechChar g_mission11Scenario[0x0c] = "franSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a60c
MechChar g_mission11Title[0x14] = "Defend on Alshain";

// GLOBAL: MW2SHELLGBL 0x1007a620
MechChar g_mission12Scenario[0x0c] = "asahSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a62c
MechChar g_mission12Title[0x14] = "Trial on Alshain";

// GLOBAL: MW2SHELLGBL 0x1007a640
MechChar g_mission13Scenario[0x0c] = "peteSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a64c
MechChar g_mission13Title[0x14] = "Underwater Strike";

// GLOBAL: MW2SHELLGBL 0x1007a660
MechChar g_mission14Scenario[0x0c] = "cathSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a66c
MechChar g_mission14Title[0x14] = "Strike on Moritz";

// GLOBAL: MW2SHELLGBL 0x1007a680
MechChar g_mission15Scenario[0x0c] = "sachSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a68c
MechChar g_mission15Title[0x14] = "Strike on Moritz 2";

// GLOBAL: MW2SHELLGBL 0x1007a6a0
MechChar g_mission16Scenario[0x0c] = "branSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a6ac
MechChar g_mission16Title[0x1c] = "Destroy Orbital Platform";

// GLOBAL: MW2SHELLGBL 0x1007a6c8
MechChar g_mission17Scenario[0x0c] = "gui1SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a6d4
MechChar g_mission17Title[0x14] = "Bloodright Trial 1";

// GLOBAL: MW2SHELLGBL 0x1007a6e8
MechChar g_mission18Scenario[0x0c] = "gui2SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a6f4
MechChar g_mission18Title[0x14] = "Bloodright Trial 2";

// GLOBAL: MW2SHELLGBL 0x1007a708
MechChar g_mission19Scenario[0x0c] = "gui3SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a714
MechChar g_mission19Title[0x14] = "Bloodright Trial 3";

// GLOBAL: MW2SHELLGBL 0x1007a728
MechChar g_mission20Scenario[0x0c] = "gui4SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a734
MechChar g_mission20Title[0x14] = "Bloodright Trial 4";

// GLOBAL: MW2SHELLGBL 0x1007a748
MechChar g_mission21Scenario[0x0c] = "guinSCN1";

// GLOBAL: MW2SHELLGBL 0x1007a754
MechChar g_mission21Title[0x18] = "Final Bloodright Trial";

// GLOBAL: MW2SHELLGBL 0x1007a76c
MechChar g_mission22Title[0x08] = "Retired";

// GLOBAL: MW2SHELLGBL 0x1007a774
MechChar g_wolfTrainingScenario0[0x0c] = "tnw1SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a780
MechChar g_wolfTrainingScenario1[0x0c] = "tnw2SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a78c
MechChar g_wolfTrainingScenario2[0x0c] = "tnw3SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a798
MechChar g_wolfTrainingScenario3[0x0c] = "tnw4SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a7a4
MechChar g_wolfTrainingScenario4[0x0c] = "tnw5SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a7b0
MechChar g_wolfTrainingScenario5[0x0c] = "tnw6SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a7bc
MechChar g_jadeFalconTrainingScenario0[0x0c] = "tnj1SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a7c8
MechChar g_jadeFalconTrainingScenario1[0x0c] = "tnj2SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a7d4
MechChar g_jadeFalconTrainingScenario2[0x0c] = "tnj3SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a7e0
MechChar g_jadeFalconTrainingScenario3[0x0c] = "tnj4SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a7ec
MechChar g_jadeFalconTrainingScenario4[0x0c] = "tnj5SCN1";

// GLOBAL: MW2SHELLGBL 0x1007a7f8
MechChar g_jadeFalconTrainingScenario5[0x0c] = "tnj6SCN1";

// GLOBAL: MW2SHELLGBL 0x10077108
MechS32 g_textTabStops[19] =
	{0, 36, 72, 108, 144, 180, 216, 252, 288, 324, 360, 396, 432, 468, 504, 540, 576, 612, 640};

// GLOBAL: MW2SHELLGBL 0x10077154
char* g_databaseName = "DATABASE.MW2";

// GLOBAL: MW2SHELLGBL 0x10077158
char* g_soundDatabaseName = "DBSOUND.MW2";

// GLOBAL: MW2SHELLGBL 0x10077160
MechChar* g_archiveNames[2] = {"ARCHWO.MW2", "ARCHJF.MW2"};

// GLOBAL: MW2SHELLGBL 0x10077168
Formation g_formations[6] = {
	{g_echelonLeftPositions, "Echelon Left"},
	{g_echelonRightPositions, "Echelon Right"},
	{g_lineAbreastPositions, "Line Abreast"},
	{g_lineAsternPositions, "Line Astern"},
	{g_vFormPositions, "V-Form"},
	{g_wedgePositions, "Wedge"},
};

// GLOBAL: MW2SHELLGBL 0x10077198
MechS32 g_echelonLeftPositions[6] = {285, 176, 344, 222, 450, 320};

// GLOBAL: MW2SHELLGBL 0x100771b0
MechS32 g_echelonRightPositions[6] = {520, 212, 342, 225, 143, 253};

// GLOBAL: MW2SHELLGBL 0x100771c8
MechS32 g_lineAbreastPositions[6] = {222, 199, 341, 216, 498, 242};

// GLOBAL: MW2SHELLGBL 0x100771e0
MechS32 g_lineAsternPositions[6] = {385, 184, 343, 221, 264, 290};

// GLOBAL: MW2SHELLGBL 0x100771f8
MechS32 g_vFormPositions[6] = {269, 176, 506, 205, 269, 283};

// GLOBAL: MW2SHELLGBL 0x10077210
MechS32 g_wedgePositions[6] = {376, 186, 139, 254, 452, 325};

// GLOBAL: MW2SHELLGBL 0x10077228
MainMenuButton g_clanHall0Buttons[5] = {
	{252, 244, 371, 377, 243, 350, g_clanHall0Label0},
	{67, 288, 114, 372, 84, 298, g_clanHall0Label1},
	{149, 224, 219, 286, 153, 293, g_clanHall0Label2},
	{443, 286, 481, 364, 406, 287, g_clanHall0Label3},
	{97, 239, 113, 263, 0, 0, g_clanHall0Label4},
};

// GLOBAL: MW2SHELLGBL 0x100772b8
ShellVideo g_clanHall0Videos[6] = {
	{g_clanHall0Video0, 256, 359, 106},
	{g_clanHall0Video1, 130, 200, 105},
	{g_clanHall0Video2, 252, 244, 609},
	{g_clanHall0Video3, 252, 244, 105},
	{g_clanHall0Video4, 252, 244, 99},
	{g_clanHall0Video5, 438, 295, 106},
};

// GLOBAL: MW2SHELLGBL 0x10077318
MainMenuButton g_clanHall1Buttons[5] = {
	{257, 179, 374, 248, 250, 255, g_clanHall1Label0},
	{491, 0, 639, 479, 595, 290, g_clanHall1Label1},
	{-1, -1, -1, -1, 150, 200, g_clanHall1Label2},
	{0, 0, 147, 479, 13, 290, g_clanHall1Label3},
	{439, 259, 460, 276, 0, 0, g_clanHall1Label4},
};

// GLOBAL: MW2SHELLGBL 0x100773a8
ShellVideo g_clanHall1Videos[3] = {
	{g_clanHall1Video0, 132, 214, 74},
	{g_clanHall1Video1, 252, 181, 74},
	{g_clanHall1Video2, 419, 221, 74},
};

// GLOBAL: MW2SHELLGBL 0x100773d8
MainMenuButton g_clanHall2Buttons[5] = {
	{190, 97, 450, 306, 305, 304, g_clanHall2Label0},
	{0, 420, 639, 479, 320, 455, g_clanHall2Label1},
	{-1, -1, -1, -1, 150, 200, g_clanHall2Label2},
	{23, 121, 130, 376, 1, 156, g_clanHall2Label3},
	{472, 49, 500, 162, 0, 0, g_clanHall2Label4},
};

// GLOBAL: MW2SHELLGBL 0x10077468
ShellVideo g_clanHall2Videos[5] = {
	{g_clanHall2Video0, 160, 90, 106},
	{g_clanHall2Video1, 160, 90, 98},
	{g_clanHall2Video2, 160, 90, 106},
	{g_clanHall2Video3, 160, 90, 106},
	{g_clanHall2Video4, 380, 382, 74},
};

// GLOBAL: MW2SHELLGBL 0x100774b8
ShellVideoList g_clanHallVideoLists[3] = {
	{6, g_clanHall0Videos},
	{3, g_clanHall1Videos},
	{5, g_clanHall2Videos},
};

// GLOBAL: MW2SHELLGBL 0x100774d0
MainMenuButton g_missionScreenButtons[13] = {
	{2, 8, 90, 124, 0, 0, g_missionScreenLabel0},
	{2, 119, 90, 235, 0, 0, g_missionScreenLabel1},
	{335, 306, 422, 323, 345, 313, g_missionScreenLabel2},
	{335, 345, 422, 362, 345, 352, g_missionScreenLabel3},
	{335, 382, 422, 399, 345, 389, g_missionScreenLabel4},
	{552, 8, 640, 232, 0, 0, g_missionScreenLabel5},
	{396, 324, 422, 335, 0, 0, g_missionScreenLabel6},
	{396, 363, 422, 374, 0, 0, g_missionScreenLabel7},
	{396, 400, 422, 411, 0, 0, g_missionScreenLabel8},
	{335, 324, 361, 332, 0, 0, g_missionScreenLabel9},
	{335, 363, 361, 371, 0, 0, g_missionScreenLabel10},
	{335, 400, 361, 408, 0, 0, g_missionScreenLabel11},
	{14, 326, 34, 394, 0, 0, g_missionScreenLabel12},
};

// GLOBAL: MW2SHELLGBL 0x10077640
MainMenuButton g_hallOfHonorButtons[11] = {
	{249, 406, 390, 438, 0, 0, g_hallOfHonorLabel0},
	{32, 83, 297, 116, 198, 143, g_hallOfHonorLabel1},
	{32, 117, 297, 151, 198, 166, g_hallOfHonorLabel2},
	{32, 152, 297, 186, 198, 189, g_hallOfHonorLabel3},
	{32, 187, 297, 221, 198, 212, g_hallOfHonorLabel4},
	{32, 222, 297, 256, 198, 235, g_hallOfHonorLabel5},
	{32, 257, 297, 291, 198, 258, g_hallOfHonorLabel6},
	{32, 292, 297, 326, 198, 281, g_hallOfHonorLabel7},
	{32, 327, 297, 361, 198, 304, g_hallOfHonorLabel8},
	{32, 362, 297, 397, 198, 321, g_hallOfHonorLabel9},
	{32, 398, 297, 432, 198, 350, g_hallOfHonorLabel10},
};

// GLOBAL: MW2SHELLGBL 0x10077778
MainMenuButton g_rosterButtons[14] = {
	{32, 83, 297, 116, 41, 91, g_rosterLabel0},
	{32, 117, 297, 151, 41, 125, g_rosterLabel1},
	{32, 152, 297, 186, 41, 160, g_rosterLabel2},
	{32, 187, 297, 221, 41, 195, g_rosterLabel3},
	{32, 222, 297, 256, 41, 230, g_rosterLabel4},
	{32, 257, 297, 291, 41, 265, g_rosterLabel5},
	{32, 292, 297, 326, 41, 300, g_rosterLabel6},
	{32, 327, 297, 361, 41, 335, g_rosterLabel7},
	{32, 362, 297, 397, 41, 370, g_rosterLabel8},
	{32, 398, 297, 432, 41, 406, g_rosterLabel9},
	{294, 450, 393, 474, 344, 455, g_rosterLabel10},
	{20, 450, 221, 474, 121, 455, g_rosterLabel11},
	{373, 403, 562, 427, 468, 408, g_rosterLabel12},
	{418, 403, 517, 427, 468, 408, g_rosterLabel13},
};

// GLOBAL: MW2SHELLGBL 0x10077900
MainMenuButton g_archiveButtons[4] = {
	{278, 437, 361, 465, 0, 0, g_archiveLabel0},
	{116, 437, 204, 465, 0, 0, g_archiveLabel1},
	{436, 437, 524, 465, 0, 0, g_archiveLabel2},
	{67, 358, 120, 410, 0, 0, g_archiveLabel3},
};

// GLOBAL: MW2SHELLGBL 0x10077970
MainMenuButton g_readyRoomButtons[20] = {
	{0, 0, 130, 479, 56, 223, g_readyRoomLabel0},       {300, 320, 559, 419, 450, 364, g_readyRoomLabel1},
	{510, 420, 559, 469, 542, 455, g_readyRoomLabel2},  {140, 90, 399, 313, 265, 226, g_readyRoomLabel3},
	{400, 25, 519, 49, 460, 30, g_readyRoomLabel4},     {400, 55, 519, 79, 460, 60, g_readyRoomLabel5},
	{400, 85, 519, 109, 460, 90, g_readyRoomLabel6},    {400, 115, 519, 139, 460, 120, g_readyRoomLabel7},
	{400, 145, 519, 169, 460, 150, g_readyRoomLabel8},  {400, 175, 519, 199, 460, 180, g_readyRoomLabel9},
	{400, 205, 519, 229, 460, 210, g_readyRoomLabel10}, {400, 235, 519, 259, 460, 240, g_readyRoomLabel11},
	{520, 25, 639, 49, 580, 30, g_readyRoomLabel12},    {520, 55, 639, 79, 580, 60, g_readyRoomLabel13},
	{520, 85, 639, 109, 580, 90, g_readyRoomLabel14},   {520, 115, 639, 139, 580, 120, g_readyRoomLabel15},
	{520, 145, 639, 169, 580, 150, g_readyRoomLabel16}, {520, 175, 639, 199, 580, 180, g_readyRoomLabel17},
	{520, 205, 639, 229, 580, 210, g_readyRoomLabel18}, {520, 235, 639, 259, 580, 240, g_readyRoomLabel19},
};

// GLOBAL: MW2SHELLGBL 0x10077ba0
MainMenuButton g_briefingButtons[4] = {
	{430, 450, 529, 474, 480, 455, g_briefingLabel0},
	{110, 450, 209, 474, 160, 455, g_briefingLabel1},
	{270, 450, 369, 474, 320, 455, g_briefingLabel2},
	{540, 450, 639, 474, 590, 455, g_briefingLabel3},
};

// GLOBAL: MW2SHELLGBL 0x10077c10
MainMenuButton g_situationButtons[4] = {
	{278, 437, 361, 465, 0, 0, g_situationLabel0},
	{116, 437, 204, 465, 0, 0, g_situationLabel1},
	{436, 437, 524, 465, 0, 0, g_situationLabel2},
	{510, 550, 609, 574, 560, 555, g_situationLabel3},
};

// GLOBAL: MW2SHELLGBL 0x10077c80
MainMenuButton g_debriefButtons[4] = {
	{2, 248, 90, 476, 0, 0, g_debriefLabel0},
	{552, 248, 640, 476, 0, 0, g_debriefLabel1},
	{552, 248, 640, 476, 0, 0, g_debriefLabel2},
	{14, 86, 34, 154, 0, 0, g_debriefLabel3},
};

// GLOBAL: MW2SHELLGBL 0x10077cf0
MainMenuButton g_aftermathButtons[4] = {
	{278, 437, 361, 465, 0, 0, g_aftermathLabel0},
	{116, 437, 204, 465, 0, 0, g_aftermathLabel1},
	{436, 437, 524, 465, 0, 0, g_aftermathLabel2},
	{510, 550, 609, 574, 560, 555, g_aftermathLabel3},
};

// GLOBAL: MW2SHELLGBL 0x10077d60
MainMenuButton g_starConfigButtons[9] = {
	{50, 445, 149, 469, 100, 450, g_starConfigLabel0},
	{404, 414, 474, 474, 440, 460, g_starConfigLabel1},
	{263, 425, 302, 469, 280, 465, g_starConfigLabel2},
	{237, 425, 262, 469, 260, 465, g_starConfigLabel3},
	{303, 425, 330, 469, 300, 465, g_starConfigLabel4},
	{200, 425, 236, 469, 240, 465, g_starConfigLabel5},
	{159, 195, 187, 229, 73, 234, g_starConfigLabel6},
	{391, 162, 419, 196, 305, 201, g_starConfigLabel7},
	{586, 218, 614, 252, 500, 257, g_starConfigLabel8},
};

// GLOBAL: MW2SHELLGBL 0x10077e60
MainMenuButton g_mechBayButtons[10] = {
	{24, 434, 112, 458, 0, 0, g_mechBayLabel0},
	{287, 425, 307, 457, 0, 0, g_mechBayLabel1},
	{171, 425, 189, 457, 0, 0, g_mechBayLabel2},
	{449, 425, 469, 457, 0, 0, g_mechBayLabel3},
	{333, 425, 351, 457, 0, 0, g_mechBayLabel4},
	{24, 401, 112, 425, 0, 0, g_mechBayLabel5},
	{24, 368, 112, 392, 0, 0, g_mechBayLabel6},
	{24, 418, 112, 442, 0, 0, g_mechBayLabel7},
	{24, 385, 112, 409, 0, 0, g_mechBayLabel8},
	{493, 434, 581, 458, 0, 0, g_mechBayLabel9},
};

// GLOBAL: MW2SHELLGBL 0x10077f78
MainMenuButton g_jadeFalconClanHallButtons[5] = {
	{66, 167, 152, 303, 69, 187, g_jadeFalconClanHallLabel0},
	{160, 290, 375, 322, 110, 340, g_jadeFalconClanHallLabel1},
	{523, 154, 636, 332, 450, 200, g_jadeFalconClanHallLabel2},
	{397, 385, 492, 466, 397, 443, g_jadeFalconClanHallLabel3},
	{0, 0, 639, 40, 320, 15, g_jadeFalconClanHallLabel4},
};

// GLOBAL: MW2SHELLGBL 0x10078008
MainMenuButton g_jadeFalconRosterButtons[15] = {
	{466, 450, 619, 474, 543, 455, g_jadeFalconRosterLabel0},
	{32, 83, 297, 116, 41, 91, g_jadeFalconRosterLabel1},
	{32, 117, 297, 151, 41, 125, g_jadeFalconRosterLabel2},
	{32, 152, 297, 186, 41, 160, g_jadeFalconRosterLabel3},
	{32, 187, 297, 221, 41, 195, g_jadeFalconRosterLabel4},
	{32, 222, 297, 256, 41, 230, g_jadeFalconRosterLabel5},
	{32, 257, 297, 291, 41, 265, g_jadeFalconRosterLabel6},
	{32, 292, 297, 326, 41, 300, g_jadeFalconRosterLabel7},
	{32, 327, 297, 361, 41, 335, g_jadeFalconRosterLabel8},
	{32, 362, 297, 397, 41, 370, g_jadeFalconRosterLabel9},
	{32, 398, 297, 432, 41, 406, g_jadeFalconRosterLabel10},
	{294, 450, 393, 474, 344, 455, g_jadeFalconRosterLabel11},
	{20, 450, 221, 474, 121, 455, g_jadeFalconRosterLabel12},
	{373, 403, 562, 427, 468, 408, g_jadeFalconRosterLabel13},
	{418, 403, 517, 427, 468, 408, g_jadeFalconRosterLabel14},
};

// GLOBAL: MW2SHELLGBL 0x100781b0
MainMenuButton g_jadeFalconArchiveButtons[4] = {
	{0, 440, 639, 479, 320, 455, g_jadeFalconArchiveLabel0},
	{405, 364, 479, 397, 449, 346, g_jadeFalconArchiveLabel1},
	{480, 364, 556, 397, 511, 400, g_jadeFalconArchiveLabel2},
	{67, 358, 120, 410, 92, 400, g_jadeFalconArchiveLabel3},
};

// GLOBAL: MW2SHELLGBL 0x10078220
MainMenuButton g_jadeFalconReadyRoomButtons[20] = {
	{0, 0, 130, 479, 56, 223, g_jadeFalconReadyRoomLabel0},
	{280, 340, 534, 439, 415, 370, g_jadeFalconReadyRoomLabel1},
	{432, 440, 482, 479, 464, 460, g_jadeFalconReadyRoomLabel2},
	{140, 90, 399, 313, 277, 226, g_jadeFalconReadyRoomLabel3},
	{400, 25, 519, 49, 460, 30, g_jadeFalconReadyRoomLabel4},
	{400, 55, 519, 79, 460, 60, g_jadeFalconReadyRoomLabel5},
	{400, 85, 519, 109, 460, 90, g_jadeFalconReadyRoomLabel6},
	{400, 115, 519, 139, 460, 120, g_jadeFalconReadyRoomLabel7},
	{400, 145, 519, 169, 460, 150, g_jadeFalconReadyRoomLabel8},
	{400, 175, 519, 199, 460, 180, g_jadeFalconReadyRoomLabel9},
	{400, 205, 519, 229, 460, 210, g_jadeFalconReadyRoomLabel10},
	{400, 235, 519, 259, 460, 240, g_jadeFalconReadyRoomLabel11},
	{520, 25, 639, 49, 580, 30, g_jadeFalconReadyRoomLabel12},
	{520, 55, 639, 79, 580, 60, g_jadeFalconReadyRoomLabel13},
	{520, 85, 639, 109, 580, 90, g_jadeFalconReadyRoomLabel14},
	{520, 115, 639, 139, 580, 120, g_jadeFalconReadyRoomLabel15},
	{520, 145, 639, 169, 580, 150, g_jadeFalconReadyRoomLabel16},
	{520, 175, 639, 199, 580, 180, g_jadeFalconReadyRoomLabel17},
	{520, 205, 639, 229, 580, 210, g_jadeFalconReadyRoomLabel18},
	{520, 235, 639, 259, 580, 240, g_jadeFalconReadyRoomLabel19},
};

// GLOBAL: MW2SHELLGBL 0x10078450
MainMenuButton g_jadeFalconBriefingButtons[4] = {
	{430, 450, 529, 474, 480, 455, g_jadeFalconBriefingLabel0},
	{110, 450, 209, 474, 160, 455, g_jadeFalconBriefingLabel1},
	{270, 450, 369, 474, 320, 455, g_jadeFalconBriefingLabel2},
	{540, 450, 639, 474, 590, 455, g_jadeFalconBriefingLabel3},
};

// GLOBAL: MW2SHELLGBL 0x100784c0
MainMenuButton g_jadeFalconSituationButtons[4] = {
	{110, 450, 209, 474, 160, 455, g_jadeFalconSituationLabel0},
	{270, 450, 369, 474, 320, 455, g_jadeFalconSituationLabel1},
	{430, 450, 529, 474, 480, 455, g_jadeFalconSituationLabel2},
	{510, 550, 609, 574, 560, 555, g_jadeFalconSituationLabel3},
};

// GLOBAL: MW2SHELLGBL 0x10078530
MainMenuButton g_jadeFalconDebriefButtons[3] = {
	{270, 450, 369, 474, 320, 455, g_jadeFalconDebriefLabel0},
	{110, 450, 209, 474, 160, 455, g_jadeFalconDebriefLabel1},
	{430, 450, 529, 474, 480, 455, g_jadeFalconDebriefLabel2},
};

// GLOBAL: MW2SHELLGBL 0x10078588
MainMenuButton g_jadeFalconAftermathButtons[4] = {
	{110, 450, 209, 474, 160, 455, g_jadeFalconAftermathLabel0},
	{270, 450, 369, 474, 320, 455, g_jadeFalconAftermathLabel1},
	{430, 450, 529, 474, 480, 455, g_jadeFalconAftermathLabel2},
	{510, 550, 609, 574, 560, 555, g_jadeFalconAftermathLabel3},
};

// GLOBAL: MW2SHELLGBL 0x100785f8
MainMenuButton g_jadeFalconStarConfigButtons[9] = {
	{50, 445, 149, 469, 100, 450, g_jadeFalconStarConfigLabel0},
	{404, 414, 474, 474, 440, 460, g_jadeFalconStarConfigLabel1},
	{263, 425, 302, 469, 280, 465, g_jadeFalconStarConfigLabel2},
	{237, 425, 262, 469, 260, 465, g_jadeFalconStarConfigLabel3},
	{303, 425, 330, 469, 300, 465, g_jadeFalconStarConfigLabel4},
	{200, 425, 236, 469, 240, 465, g_jadeFalconStarConfigLabel5},
	{125, 201, 153, 235, 39, 240, g_jadeFalconStarConfigLabel6},
	{358, 156, 386, 190, 272, 195, g_jadeFalconStarConfigLabel7},
	{573, 246, 601, 280, 487, 285, g_jadeFalconStarConfigLabel8},
};

// GLOBAL: MW2SHELLGBL 0x100786f8
MainMenuButton g_jadeFalconMechBayButtons[11] = {
	{50, 445, 149, 469, 100, 450, g_jadeFalconMechBayLabel0},
	{404, 414, 474, 474, 440, 460, g_jadeFalconMechBayLabel1},
	{303, 425, 330, 469, 300, 465, g_jadeFalconMechBayLabel2},
	{200, 425, 236, 469, 240, 465, g_jadeFalconMechBayLabel3},
	{263, 425, 302, 469, 280, 465, g_jadeFalconMechBayLabel4},
	{237, 425, 262, 469, 260, 465, g_jadeFalconMechBayLabel5},
	{50, 420, 149, 444, 100, 425, g_jadeFalconMechBayLabel6},
	{50, 395, 149, 419, 100, 400, g_jadeFalconMechBayLabel7},
	{50, 420, 149, 444, 100, 425, g_jadeFalconMechBayLabel8},
	{50, 445, 149, 469, 100, 450, g_jadeFalconMechBayLabel9},
	{490, 445, 589, 469, 540, 450, g_jadeFalconMechBayLabel10},
};

// GLOBAL: MW2SHELLGBL 0x10078830
MainMenuButton g_mainMenuButtons[4] = {
	{-1, -1, -1, -1, 320, 395, g_mainMenuLabel0},
	{117, 71, 530, 419, 320, 318, g_mainMenuLabel1},
	{-1, -1, -1, -1, 124, 374, g_mainMenuLabel2},
	{0, 450, 639, 479, 320, 455, g_mainMenuLabel3},
};

// GLOBAL: MW2SHELLGBL 0x100788a0
MainMenuButton g_hallOfHonorExitButtons[1] = {
	{0, 0, 40, 40, 20, 20, g_hallOfHonorExitLabel},
};

// GLOBAL: MW2SHELLGBL 0x100788c0
MainMenuButton g_creditsExitButtons[1] = {
	{0, 0, 40, 40, 20, 20, g_creditsExitLabel},
};

// GLOBAL: MW2SHELLGBL 0x100788e0
MainMenuButton g_missionBriefingButtons[5] = {
	{473, 9, 608, 80, 0, 0, g_missionBriefingLabel0},
	{408, 402, 496, 426, 0, 0, g_missionBriefingLabel1},
	{178, 406, 242, 430, 0, 0, g_missionBriefingLabel2},
	{242, 406, 263, 430, 172, 414, g_missionBriefingLabel3},
	{154, 406, 178, 430, 172, 414, g_missionBriefingLabel4},
};

// GLOBAL: MW2SHELLGBL 0x10078970
MainMenuButton g_unk0x10078970[7] = {
	{160, 65, 480, 100, 320, 0, g_unk0x1007a02c},
	{160, 115, 480, 150, 320, 40, g_unk0x1007a030},
	{160, 165, 480, 200, 320, 80, g_unk0x1007a034},
	{160, 215, 480, 250, 320, 120, g_unk0x1007a038},
	{160, 265, 480, 300, 320, 160, g_unk0x1007a03c},
	{160, 315, 480, 350, 320, 200, g_unk0x1007a040},
	{160, 365, 480, 400, 320, 240, g_unk0x1007a044},
};

// GLOBAL: MW2SHELLGBL 0x10078a38
MainMenuButton g_unk0x10078a38[24] = {
	{220, 121, 339, 145, 280, 126, g_unk0x1007a048}, {196, 121, 315, 145, 256, 126, g_unk0x1007a04c},
	{394, 119, 513, 143, 454, 124, g_unk0x1007a050}, {384, 252, 503, 276, 444, 257, g_unk0x1007a054},
	{418, 252, 537, 276, 478, 257, g_unk0x1007a058}, {383, 273, 502, 297, 443, 278, g_unk0x1007a05c},
	{417, 274, 536, 298, 477, 279, g_unk0x1007a060}, {367, 292, 486, 316, 427, 297, g_unk0x1007a064},
	{414, 293, 533, 317, 474, 298, g_unk0x1007a068}, {368, 312, 487, 336, 428, 317, g_unk0x1007a06c},
	{414, 313, 533, 337, 474, 318, g_unk0x1007a070}, {383, 333, 502, 357, 443, 338, g_unk0x1007a074},
	{416, 332, 535, 356, 476, 337, g_unk0x1007a078}, {315, 352, 434, 376, 375, 357, g_unk0x1007a07c},
	{385, 351, 504, 375, 445, 356, g_unk0x1007a080}, {457, 353, 576, 377, 517, 358, g_unk0x1007a084},
	{384, 386, 503, 410, 444, 391, g_unk0x1007a088}, {416, 387, 535, 411, 476, 392, g_unk0x1007a08c},
	{384, 406, 503, 430, 444, 411, g_unk0x1007a090}, {415, 406, 534, 430, 475, 411, g_unk0x1007a094},
	{380, 426, 499, 450, 440, 431, g_unk0x1007a098}, {417, 427, 536, 451, 477, 432, g_unk0x1007a09c},
	{380, 445, 499, 469, 440, 450, g_unk0x1007a0a0}, {417, 445, 536, 469, 477, 450, g_unk0x1007a0a4},
};

// GLOBAL: MW2SHELLGBL 0x10078cd8
POINT g_unk0x10078cd8[7] = {
	{320, 89},
	{320, 139},
	{320, 189},
	{320, 239},
	{320, 289},
	{320, 339},
	{320, 389},
};

// GLOBAL: MW2SHELLGBL 0x10078d10
MechChar* g_unk0x10078d10[6] =
	{g_unk0x1007a0a8, g_unk0x1007a0b8, g_unk0x1007a0cc, g_unk0x1007a0e0, g_unk0x1007a0f0, g_unk0x1007a0fc};

// GLOBAL: MW2SHELLGBL 0x10078d28
MechChar* g_unk0x10078d28[6] =
	{g_unk0x1007a10c, g_unk0x1007a118, g_unk0x1007a124, g_unk0x1007a130, g_unk0x1007a13c, g_unk0x1007a148};

// GLOBAL: MW2SHELLGBL 0x10078d40
MechChar** g_unk0x10078d40[24] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
								  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};

// GLOBAL: MW2SHELLGBL 0x10078da0
ShellVideo g_unk0x10078da0[1] = {
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078db0
ShellVideo g_unk0x10078db0[1] = {
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078dc0
ShellVideoList g_unk0x10078dc0 = {1, g_unk0x10078da0};

// GLOBAL: MW2SHELLGBL 0x10078dc8
ShellVideoList g_unk0x10078dc8 = {1, g_unk0x10078db0};

// GLOBAL: MW2SHELLGBL 0x10078dd0
ShellVideo g_unk0x10078dd0[6] = {
	{g_unk0x1007a154, 0, 0, 0},
	{g_unk0x1007a158, 0, 0, 0},
	{g_unk0x1007a160, 0, 0, 0},
	{g_unk0x1007a168, 0, 0, 0},
	{g_unk0x1007a16c, 0, 0, 0},
	{g_unk0x1007a174, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078e30
ShellVideo g_unk0x10078e30[1] = {
	{g_unk0x1007a178, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078e40
ShellVideo g_unk0x10078e40[1] = {
	{g_unk0x1007a17c, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078e50
ShellVideo g_unk0x10078e50[1] = {
	{g_unk0x1007a184, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078e60
ShellVideo g_unk0x10078e60[4] = {
	{g_unk0x1007a18c, 0, 0, 0},
	{g_unk0x1007a194, 0, 0, 0},
	{g_unk0x1007a19c, 0, 0, 0},
	{g_unk0x1007a1a0, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078ea0
ShellVideo g_unk0x10078ea0[4] = {
	{g_unk0x1007a1a8, 0, 0, 0},
	{g_unk0x1007a1ac, 0, 0, 0},
	{g_unk0x1007a1b4, 0, 0, 0},
	{g_unk0x1007a1bc, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078ee0
ShellVideo g_unk0x10078ee0[7] = {
	{g_unk0x1007a1c0, 0, 0, 0},
	{g_unk0x1007a1c4, 0, 0, 0},
	{g_unk0x1007a1cc, 0, 0, 0},
	{g_unk0x1007a1d4, 0, 0, 0},
	{g_unk0x1007a1d8, 0, 0, 0},
	{g_unk0x1007a1e0, 0, 0, 0},
	{g_unk0x1007a1e8, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078f50
ShellVideo g_unk0x10078f50[3] = {
	{g_unk0x1007a1ec, 0, 0, 0},
	{g_unk0x1007a1f4, 0, 0, 0},
	{g_unk0x1007a1f8, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078f80
ShellVideo g_unk0x10078f80[5] = {
	{g_unk0x1007a200, 0, 0, 0},
	{g_unk0x1007a208, 0, 0, 0},
	{g_unk0x1007a210, 0, 0, 0},
	{g_unk0x1007a218, 0, 0, 0},
	{g_unk0x1007a21c, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078fd0
ShellVideo g_unk0x10078fd0[1] = {
	{g_unk0x1007a224, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10078fe0
MissionRecord g_missionRecords[23] = {
	{g_mission0Briefing,
	 g_mission0Unk0x04,
	 g_mission0Debriefing,
	 1,
	 23,
	 0,
	 1,
	 0,
	 2,
	 {{0, NULL}, {0, NULL}, {4, g_unk0x10078dd0}}},
	{g_mission1Briefing, g_mission1Unk0x04, g_mission1Debriefing, 2, 24, 0, 1, 0, 2, {{0, NULL}, {0, NULL}, {0, NULL}}},
	{g_mission2Briefing,
	 g_mission2Unk0x04,
	 g_mission2Debriefing,
	 3,
	 25,
	 0,
	 1,
	 0,
	 0,
	 {{0, NULL}, {1, g_unk0x10078e50}, {4, g_unk0x10078e60}}},
	{g_mission3Briefing,
	 g_mission3Unk0x04,
	 g_mission3Debriefing,
	 4,
	 26,
	 0,
	 1,
	 0,
	 1,
	 {{0, NULL}, {0, NULL}, {3, g_unk0x10078ee0}}},
	{g_mission4Briefing,
	 g_mission4Unk0x04,
	 g_mission4Debriefing,
	 5,
	 -1,
	 0,
	 0,
	 0,
	 1,
	 {{1, g_unk0x10078e30}, {1, g_unk0x10078fd0}, {0, NULL}}},
	{g_mission5Briefing,
	 g_mission5Unk0x04,
	 g_mission5Debriefing,
	 6,
	 28,
	 0,
	 1,
	 0,
	 0,
	 {{1, g_unk0x10078e30}, {1, g_unk0x10078fd0}, {3, g_unk0x10078f50}}},
	{g_mission6Briefing,
	 g_mission6Unk0x04,
	 g_mission6Debriefing,
	 7,
	 29,
	 0,
	 0,
	 0,
	 1,
	 {{4, g_unk0x10078ea0}, {1, g_unk0x10078fd0}, {0, NULL}}},
	{g_mission7Briefing,
	 g_mission7Unk0x04,
	 g_mission7Debriefing,
	 8,
	 30,
	 0,
	 0,
	 0,
	 1,
	 {{1, g_unk0x10078e30}, {1, g_unk0x10078fd0}, {0, NULL}}},
	{g_mission8Briefing,
	 g_mission8Unk0x04,
	 g_mission8Debriefing,
	 9,
	 -1,
	 0,
	 0,
	 0,
	 1,
	 {{1, g_unk0x10078e30}, {1, g_unk0x10078fd0}, {0, NULL}}},
	{g_mission9Briefing,
	 g_mission9Unk0x04,
	 g_mission9Debriefing,
	 10,
	 32,
	 0,
	 0,
	 0,
	 1,
	 {{0, NULL}, {0, NULL}, {0, NULL}}},
	{g_mission10Briefing,
	 g_mission10Unk0x04,
	 g_mission10Debriefing,
	 11,
	 33,
	 0,
	 0,
	 0,
	 1,
	 {{1, g_unk0x10078e30}, {1, g_unk0x10078fd0}, {1, g_unk0x10078e40}}},
	{g_mission11Briefing,
	 g_mission11Unk0x04,
	 g_mission11Debriefing,
	 12,
	 34,
	 0,
	 1,
	 0,
	 0,
	 {{1, g_unk0x10078e30}, {0, NULL}, {0, NULL}}},
	{g_mission12Briefing,
	 g_mission12Unk0x04,
	 g_mission12Debriefing,
	 13,
	 35,
	 1,
	 1,
	 0,
	 1,
	 {{0, NULL}, {0, NULL}, {3, g_unk0x10078ee0}}},
	{g_mission13Briefing,
	 g_mission13Unk0x04,
	 g_mission13Debriefing,
	 14,
	 36,
	 0,
	 0,
	 0,
	 1,
	 {{1, g_unk0x10078e30}, {1, g_unk0x10078fd0}, {0, NULL}}},
	{g_mission14Briefing,
	 g_mission14Unk0x04,
	 g_mission14Debriefing,
	 15,
	 37,
	 0,
	 0,
	 0,
	 1,
	 {{1, g_unk0x10078e30}, {0, NULL}, {0, NULL}}},
	{g_mission15Briefing,
	 g_mission15Unk0x04,
	 g_mission15Debriefing,
	 16,
	 38,
	 0,
	 0,
	 0,
	 1,
	 {{0, NULL}, {1, g_unk0x10078fd0}, {0, NULL}}},
	{g_mission16Briefing,
	 g_mission16Unk0x04,
	 g_mission16Debriefing,
	 17,
	 39,
	 0,
	 1,
	 0,
	 0,
	 {{1, g_unk0x10078e30}, {5, g_unk0x10078f80}, {0, NULL}}},
	{g_mission17Briefing,
	 g_mission17Unk0x04,
	 g_mission17Debriefing,
	 18,
	 40,
	 0,
	 0,
	 0,
	 0,
	 {{0, NULL}, {0, NULL}, {0, NULL}}},
	{g_mission18Briefing,
	 g_mission18Unk0x04,
	 g_mission18Debriefing,
	 19,
	 41,
	 0,
	 0,
	 0,
	 0,
	 {{0, NULL}, {0, NULL}, {0, NULL}}},
	{g_mission19Briefing,
	 g_mission19Unk0x04,
	 g_mission19Debriefing,
	 20,
	 42,
	 0,
	 0,
	 0,
	 0,
	 {{0, NULL}, {0, NULL}, {0, NULL}}},
	{g_mission20Briefing,
	 g_mission20Unk0x04,
	 g_mission20Debriefing,
	 21,
	 43,
	 0,
	 0,
	 0,
	 0,
	 {{0, NULL}, {0, NULL}, {0, NULL}}},
	{g_mission21Briefing,
	 g_mission21Unk0x04,
	 g_mission21Debriefing,
	 22,
	 44,
	 0,
	 0,
	 0,
	 0,
	 {{0, NULL}, {0, NULL}, {0, NULL}}},
	{g_mission22Briefing,
	 g_mission22Unk0x04,
	 g_mission22Debriefing,
	 -1,
	 -1,
	 0,
	 0,
	 0,
	 0,
	 {{0, NULL}, {0, NULL}, {0, NULL}}},
};

// GLOBAL: MW2SHELLGBL 0x10079500
CampaignMission g_ghostBearMissions[23] = {
	{g_mission0Scenario, 1, g_mission0Title},
	{g_mission1Scenario, 0, g_mission1Title},
	{g_mission2Scenario, 0, g_mission2Title},
	{g_mission3Scenario, 0, g_mission3Title},
	{g_mission4Scenario, 0, g_mission4Title},
	{g_mission5Scenario, 0, g_mission5Title},
	{g_mission6Scenario, 0, g_mission6Title},
	{g_mission7Scenario, 0, g_mission7Title},
	{g_mission8Scenario, 0, g_mission8Title},
	{g_mission9Scenario, 0, g_mission9Title},
	{g_mission10Scenario, 0, g_mission10Title},
	{g_mission11Scenario, 0, g_mission11Title},
	{g_mission12Scenario, 1, g_mission12Title},
	{g_mission13Scenario, 0, g_mission13Title},
	{g_mission14Scenario, 0, g_mission14Title},
	{g_mission15Scenario, 0, g_mission15Title},
	{g_mission16Scenario, 0, g_mission16Title},
	{g_mission17Scenario, 0, g_mission17Title},
	{g_mission18Scenario, 0, g_mission18Title},
	{g_mission19Scenario, 0, g_mission19Title},
	{g_mission20Scenario, 0, g_mission20Title},
	{g_mission21Scenario, 0, g_mission21Title},
	{NULL, 0, g_mission22Title},
};

// GLOBAL: MW2SHELLGBL 0x100795d0
CampaignMission* g_campaignMissions[2] = {g_ghostBearMissions, NULL};

// GLOBAL: MW2SHELLGBL 0x100795d8
MechChar* g_wolfTrainingScenarios[6] = {
	g_wolfTrainingScenario0,
	g_wolfTrainingScenario1,
	g_wolfTrainingScenario2,
	g_wolfTrainingScenario3,
	g_wolfTrainingScenario4,
	g_wolfTrainingScenario5
};

// GLOBAL: MW2SHELLGBL 0x100795f0
MechChar* g_jadeFalconTrainingScenarios[6] = {
	g_jadeFalconTrainingScenario0,
	g_jadeFalconTrainingScenario1,
	g_jadeFalconTrainingScenario2,
	g_jadeFalconTrainingScenario3,
	g_jadeFalconTrainingScenario4,
	g_jadeFalconTrainingScenario5
};

// GLOBAL: MW2SHELLGBL 0x10079608
MechChar** g_trainingScenarios[2] = {g_wolfTrainingScenarios, g_jadeFalconTrainingScenarios};

// GLOBAL: MW2SHELLGBL 0x10079610
MenuScreen g_clanHallScreens[4] = {
	{g_clanHall0Buttons, 5, 11, 38},
	{g_clanHall1Buttons, 5, 12, 38},
	{g_clanHall2Buttons, 5, 13, 38},
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10079650
MenuScreen g_missionScreens[2] = {
	{g_missionScreenButtons, 13, 14, 38},
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10079670
MenuScreen g_hallOfHonorScreens[2] = {
	{g_hallOfHonorButtons, 11, 23, -1},
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10079690
MenuScreen g_starConfigScreens[2] = {
	{g_starConfigButtons, 9, 16, -1},
	{g_starConfigButtons, 9, 10, -1},
};

// GLOBAL: MW2SHELLGBL 0x100796b0
MenuScreen g_rosterScreens[2] = {
	{g_rosterButtons, 14, 18, -1},
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x100796d0
MenuScreen g_archiveScreens[2] = {
	{g_archiveButtons, 4, 14, -1},
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x100796f0
MenuScreen g_readyRoomScreens[1] = {
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10079700
MenuScreen g_debriefScreens[2] = {
	{g_debriefButtons, 4, 21, -1},
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10079720
MenuScreen g_aftermathScreens[2] = {
	{g_aftermathButtons, 4, 17, -1},
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10079740
MenuScreen g_briefingScreens[2] = {
	{g_briefingButtons, 4, 17, -1},
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10079760
MenuScreen g_situationScreens[2] = {
	{g_situationButtons, 4, 17, -1},
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10079780
MenuScreen g_cadetTrainingScreens[1] = {
	{NULL, 0, 0, 0},
};

// GLOBAL: MW2SHELLGBL 0x10079790
MenuScreen g_mechBayScreens[3] = {
	{g_mechBayButtons, 10, 16, -1},
	{g_mechBayButtons, 10, 16, -1},
	{g_mechBayButtons, 10, 10, -1},
};
