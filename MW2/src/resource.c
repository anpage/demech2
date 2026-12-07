#include "resource.h"

#include "ai.h"
#include "bwd.h"
#include "bwdobjectrecord.h"
#include "bwdrecord.h"
#include "bwdstreamkey.h"
#include "classtable.h"
#include "collision.h"
#include "config.h"
#include "decomp.h"
#include "error.h"
#include "geocache.h"
#include "includerecord.h"
#include "includerecord2.h"
#include "loadres.h"
#include "missionsetup.h"
#include "missiontable.h"
#include "mw2prj.h"
#include "object.h"
#include "objectanim.h"
#include "players.h"
#include "prjfile.h"
#include "quadtree.h"
#ifdef MW2_OBJECT_FILE_BY_NAME
#include "resourcename.h"
#endif
#include "scenariotable.h"
#include "shape.h"
#include "shapegeom.h"
#include "shapelists.h"
#include "simmain.h"
#include "team.h"
#include "transform.h"
#include "types.h"
#include "weapons.h"
#include "wtbshapes.h"

#include <io.h>
#include <math.h>
#include <mbstring.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

// A bitmap record: its size and palette-sized data.
typedef struct BitmapRecord {
	BwdRecord m_header; // 0x00
	MechS32 m_width;    // 0x08
	MechS32 m_height;   // 0x0c
	MechS32 m_data[1];  // 0x10 — up to the record's end
} BitmapRecord;

#ifdef MW2_FLOAT_SCALARS
// A path record's waypoint: the Matrox edition's PathPoint holds floats, the record integers.
typedef struct PathRecordPoint {
	MechS32 m_x;        // 0x00
	MechS32 m_y;        // 0x04
	MechS32 m_z;        // 0x08
	MechS32 m_pitch;    // 0x0c
	MechS32 m_heading;  // 0x10
	MechS32 m_roll;     // 0x14
	MechS32 m_duration; // 0x18
} PathRecordPoint;
#endif

// A path record: the path's name and its waypoints.
typedef struct PathRecord {
	BwdRecord m_header;    // 0x00
	MechChar m_name[0x40]; // 0x08
#ifdef MW2_FLOAT_SCALARS
	PathRecordPoint m_points[1]; // 0x48
#else
	PathPoint m_points[1]; // 0x48 — up to the record's end
#endif
} PathRecord;

// A formation record's slot: its offset from the leader and its heading.
typedef struct FormationSlot {
	MechS32 m_x;       // 0x00
	MechS32 m_z;       // 0x04
	MechS32 m_heading; // 0x08
} FormationSlot;

// A formation record: the formation's name and its slots.
typedef struct FormationRecord {
	BwdRecord m_header;       // 0x00
	MechChar m_name[0x10];    // 0x08
	FormationSlot m_slots[1]; // 0x18 — up to the record's end
} FormationRecord;

// A star record's entry: a team's two values and its formation's name.
typedef struct StarEntry {
	MechS32 m_affiliation; // 0x00
	MechS32 m_side;        // 0x04
	MechChar m_name[0x10]; // 0x08
} StarEntry;

typedef struct StarTable {
	BwdRecord m_header;   // 0x00
	StarEntry m_stars[1]; // 0x08 — up to the record's end
} StarTable;

// A formation-name record: the sixteen teams' formations.
typedef struct FormationNames {
	BwdRecord m_header;         // 0x00
	MechChar m_names[16][0x11]; // 0x08
} FormationNames;

// GLOBAL: MW2 0x100a8608
// GLOBAL: MW2GBL 0x100b2ce0
// GLOBAL: MW2PREMERCS 0x100bfa80
// GLOBAL: MW2MATROX 0x100a85e0
// GLOBAL: MW23DFX 0x1025a5f8
// GLOBAL: MW2ATI 0x1018e8f0
// GLOBAL: MW2S3 0x10073130
// GLOBAL: MW2POWERVR 0x101b9c04
ScenarioTable* g_scenarios = NULL;

// GLOBAL: MW2 0x100a860c
// GLOBAL: MW2GBL 0x100b2ce4
// GLOBAL: MW2PREMERCS 0x100bfa84
// GLOBAL: MW2MATROX 0x100a85e4
// GLOBAL: MW23DFX 0x1025a5fc
// GLOBAL: MW2ATI 0x1018e8f4
// GLOBAL: MW2S3 0x10073134
// GLOBAL: MW2POWERVR 0x101b9c08
void* g_unk0x100a860c = NULL;

// The next name of g_scenarios ExecuteInclude substitutes.
// GLOBAL: MW2 0x100a8610
// GLOBAL: MW2GBL 0x100b2ce8
// GLOBAL: MW2PREMERCS 0x100bfa88
// GLOBAL: MW2MATROX 0x100a85e8
// GLOBAL: MW23DFX 0x1025a600
// GLOBAL: MW2ATI 0x1018e8f8
// GLOBAL: MW2S3 0x10073138
// GLOBAL: MW2POWERVR 0x101b9c0c
MechS32 g_nextScenario = 0;

// A word every edition has here, which nothing refers to.
// GLOBAL: MW2 0x100a8614
// GLOBAL: MW2GBL 0x100b2cec
// GLOBAL: MW2PREMERCS 0x100bfa8c
// GLOBAL: MW2MATROX 0x100a85ec
// GLOBAL: MW23DFX 0x1025a604
// GLOBAL: MW2ATI 0x1018e8fc
// GLOBAL: MW2S3 0x1007313c
// GLOBAL: MW2POWERVR 0x101b9c10
undefined4 g_unk0x100a8614 = 0;

// GLOBAL: MW2 0x100a8618
// GLOBAL: MW2GBL 0x100b2cf0
// GLOBAL: MW2PREMERCS 0x100bfa90
// GLOBAL: MW2MATROX 0x100a85f0
// GLOBAL: MW23DFX 0x1025a608
// GLOBAL: MW2ATI 0x1018e900
// GLOBAL: MW2S3 0x10073140
// GLOBAL: MW2POWERVR 0x101b9c14
undefined4 g_unk0x100a8618 = 0;

// GLOBAL: MW2 0x100a861c
// GLOBAL: MW2GBL 0x100b2cf4
// GLOBAL: MW2PREMERCS 0x100bfa94
// GLOBAL: MW2MATROX 0x100a85f4
// GLOBAL: MW23DFX 0x1025a60c
// GLOBAL: MW2ATI 0x1018e904
// GLOBAL: MW2S3 0x10073144
// GLOBAL: MW2POWERVR 0x101b9c18
undefined4 g_unk0x100a861c = 0;

// The number of entries in g_thingRecordIndices, and the next one NextThingRecordObject returns.
// GLOBAL: MW2 0x100a8620
// GLOBAL: MW2GBL 0x100b2cf8
// GLOBAL: MW2PREMERCS 0x100bfa98
// GLOBAL: MW2MATROX 0x100a85f8
// GLOBAL: MW23DFX 0x1025a610
// GLOBAL: MW2ATI 0x1018e908
// GLOBAL: MW2S3 0x10073148
// GLOBAL: MW2POWERVR 0x101b9c1c
MechS32 g_thingRecordCount = 0;

// GLOBAL: MW2 0x100a8624
// GLOBAL: MW2GBL 0x100b2cfc
// GLOBAL: MW2PREMERCS 0x100bfa9c
// GLOBAL: MW2MATROX 0x100a85fc
// GLOBAL: MW23DFX 0x1025a614
// GLOBAL: MW2ATI 0x1018e90c
// GLOBAL: MW2S3 0x1007314c
// GLOBAL: MW2POWERVR 0x101b9c20
MechS32 g_nextThingRecord = 0;

// GLOBAL: MW2 0x100a8628
// GLOBAL: MW2GBL 0x100b2d00
// GLOBAL: MW2PREMERCS 0x100bfaa0
// GLOBAL: MW2MATROX 0x100a8600
// GLOBAL: MW23DFX 0x1025a618
// GLOBAL: MW2ATI 0x1018e910
// GLOBAL: MW2S3 0x10073150
// GLOBAL: MW2POWERVR 0x101b9c24
MechS32 g_mangleBase = 0;

// The mangle base of the world stream's next mangle_on section (BwdExecuteStream).
// GLOBAL: MW2 0x100a862c
// GLOBAL: MW2GBL 0x100b2d04
// GLOBAL: MW2PREMERCS 0x100bfaa4
// GLOBAL: MW2MATROX 0x100a8604
// GLOBAL: MW23DFX 0x1025a61c
// GLOBAL: MW2ATI 0x1018e914
// GLOBAL: MW2S3 0x10073154
// GLOBAL: MW2POWERVR 0x101b9c28
MechS32 g_nextMangleBase = 0;

// The formation LoadStarTable gives the player's team, or NULL to use the record's.
// GLOBAL: MW2 0x100a8630
// GLOBAL: MW2GBL 0x100b2d08
// GLOBAL: MW2PREMERCS 0x100bfaa8
// GLOBAL: MW2MATROX 0x100a8608
// GLOBAL: MW23DFX 0x1025a620
// GLOBAL: MW2ATI 0x1018e918
// GLOBAL: MW2S3 0x10073158
// GLOBAL: MW2POWERVR 0x101b9c2c
MechChar* g_playerTeamFormation = NULL;

// The formation LoadStarTable gives the other teams, or NULL to use the record's.
// GLOBAL: MW2 0x100a8634
// GLOBAL: MW2GBL 0x100b2d0c
// GLOBAL: MW2PREMERCS 0x100bfaac
// GLOBAL: MW2MATROX 0x100a860c
// GLOBAL: MW23DFX 0x1025a624
// GLOBAL: MW2ATI 0x1018e91c
// GLOBAL: MW2S3 0x1007315c
// GLOBAL: MW2POWERVR 0x101b9c30
MechChar* g_otherTeamFormation = NULL;

// The player the world stream (BwdExecuteStream) created last, for ReelMotionTask.
// GLOBAL: MW2 0x100a8638
// GLOBAL: MW2GBL 0x100b2d10
// GLOBAL: MW2PREMERCS 0x100bfab0
// GLOBAL: MW2MATROX 0x100a8610
// GLOBAL: MW23DFX 0x1025a628
// GLOBAL: MW2ATI 0x1018e920
// GLOBAL: MW2S3 0x10073160
// GLOBAL: MW2POWERVR 0x101b9c34
struct Player* g_lastPlayer = NULL;

// The task kinds of a world stream's task record (BwdExecuteStream): 0 spins a star's object, 1
// cycles its face colors, 2 moves it around a circle, 3 moves a thing's object through an
// animation, 4 loops a sound on a star's object, 5 moves it along a path.
// GLOBAL: MW2 0x100a8640
// GLOBAL: MW2GBL 0x100b2d18
// GLOBAL: MW2PREMERCS 0x100bfab8
// GLOBAL: MW2MATROX 0x100a8618
// GLOBAL: MW23DFX 0x1025a630
// GLOBAL: MW2ATI 0x1018e928
// GLOBAL: MW2S3 0x10073168
// GLOBAL: MW2POWERVR 0x101b9c38
TimedCallbackFn g_taskFns[6] = {SpinTask, ColorCycleTask, OrbitTask, ReelMotionTask, AmbientSoundTask, PathTask};

// GLOBAL: MW2 0x100ea500
// GLOBAL: MW2GBL 0x100bf1d0
// GLOBAL: MW2PREMERCS 0x10156a30
// GLOBAL: MW2MATROX 0x101d4770
// GLOBAL: MW23DFX 0x10159510
// GLOBAL: MW2ATI 0x1008d520
// GLOBAL: MW2S3 0x100aae50
// GLOBAL: MW2POWERVR 0x10083b00
MissionTable* g_missionTables[16];

// The number of entries of each of g_missionTables.
// GLOBAL: MW2 0x100ea540
// GLOBAL: MW2GBL 0x100bf210
// GLOBAL: MW2PREMERCS 0x10156a70
// GLOBAL: MW2MATROX 0x101d4730
// GLOBAL: MW23DFX 0x101594d0
// GLOBAL: MW2ATI 0x1008d4e0
// GLOBAL: MW2S3 0x100aae90
// GLOBAL: MW2POWERVR 0x10083ac0
MechS32 g_missionTableCounts[16];

// GLOBAL: MW2 0x100ea580
// GLOBAL: MW2GBL 0x100bf250
// GLOBAL: MW2PREMERCS 0x10156ab0
// GLOBAL: MW2MATROX 0x101d47b0
// GLOBAL: MW23DFX 0x10159550
// GLOBAL: MW2ATI 0x1008d560
// GLOBAL: MW2S3 0x100aaed0
// GLOBAL: MW2POWERVR 0x10083b40
MechS32 g_thingRecordIndices[0x96];

// The number of names in g_scenarios.
// GLOBAL: MW2 0x100ea7d8
// GLOBAL: MW2GBL 0x100bf4a8
// GLOBAL: MW2PREMERCS 0x10156d08
// GLOBAL: MW2MATROX 0x101d4720
// GLOBAL: MW23DFX 0x101594cc
// GLOBAL: MW2ATI 0x1008d4d8
// GLOBAL: MW2S3 0x100ab128
// GLOBAL: MW2POWERVR 0x10083ab8
MechS32 g_scenarioCount;

// Copies a bitmap record's size to p_width and p_height and its data to p_data, each if not NULL.
// FUNCTION: MW2 0x1004f3f0
// FUNCTION: MW2GBL 0x10052490
// FUNCTION: MW2PREMERCS 0x1007d8c0
// FUNCTION: MW2MATROX 0x10048fb0
// FUNCTION: MW23DFX 0x10042970
// FUNCTION: MW2ATI 0x10040510
// FUNCTION: MW2S3 0x10032de0
// FUNCTION: MW2POWERVR 0x1003b270
void LoadMapBitmap(BwdRecord* p_record, MechS32* p_width, MechS32* p_height, MechS32* p_data)
{
	BitmapRecord* record;
	MechS32 count;
	MechS32 i;

	record = (BitmapRecord*) p_record;
	if (p_width) {
		*p_width = record->m_width;
	}

	if (p_height) {
		*p_height = record->m_height;
	}

	if (p_data) {
		count = (record->m_header.m_size - 0x10) >> 2;
		for (i = 0; i < count; i++) {
			p_data[i] = record->m_data[i];
		}
	}
}

// Replaces the scenario table with a copy of p_table.
// FUNCTION: MW2 0x1004f47a
// FUNCTION: MW2GBL 0x1005251a
// FUNCTION: MW2PREMERCS 0x1007d94a
// FUNCTION: MW2MATROX 0x1004903a
// FUNCTION: MW23DFX 0x100429b0
// FUNCTION: MW2ATI 0x10040550
// FUNCTION: MW2S3 0x10032e20
// FUNCTION: MW2POWERVR 0x1003b2b0
MechS32 LoadScenarioTable(ScenarioTable* p_table)
{
	MechS32 result;

	result = FALSE;
	if (g_scenarios) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_scenarios);
	}

	g_scenarios = NULL;
	g_scenarioCount = 0;
	g_nextScenario = 0;
	g_scenarios = MemAlloc(p_table->m_header.m_size);
	if (g_scenarios) {
		memcpy(g_scenarios, p_table, p_table->m_header.m_size);
		g_scenarioCount = (g_scenarios->m_header.m_size - 8) / 0xc;
		result = TRUE;
	}
	else {
		Error(0x3f, NULL);
	}

	return result;
}

// Replaces the mission table in p_table's slot with a copy of it.
// FUNCTION: MW2 0x1004f545
// FUNCTION: MW2GBL 0x100525e1
// FUNCTION: MW2PREMERCS 0x1007da11
// FUNCTION: MW2MATROX 0x10049105
// FUNCTION: MW23DFX 0x10042a50
// FUNCTION: MW2ATI 0x100405f0
// FUNCTION: MW2S3 0x10032ec0
// FUNCTION: MW2POWERVR 0x1003b350
MechS32 LoadMissionTable(MissionTable* p_table)
{
	MechS32 result;
	MechS32 slot;

	result = FALSE;
	slot = p_table->m_star;
	if (g_missionTables[slot]) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_missionTables[slot]);
	}

	g_missionTables[slot] = NULL;
	g_missionTableCounts[slot] = 0;
	g_missionTables[slot] = MemAlloc(p_table->m_header.m_size);
	if (!g_missionTables[slot]) {
		Error(0x40, NULL);
	}
	else {
		result = TRUE;
		memcpy(g_missionTables[slot], p_table, p_table->m_header.m_size);
		g_missionTableCounts[slot] =
			(g_missionTables[slot]->m_header.m_size - sizeof(BwdRecord)) / sizeof(MissionEntry);
		SetUpStarMission(g_missionTables[slot]);
	}

	return result;
}

// Adds a path to g_paths, or returns FALSE if the table or the path is full.
// FUNCTION: MW2 0x1004f64a
// FUNCTION: MW2GBL 0x100526e3
// FUNCTION: MW2PREMERCS 0x1007db13
// FUNCTION: MW2MATROX 0x1004920a
// FUNCTION: MW23DFX 0x10042b00
// FUNCTION: MW2ATI 0x100406a0
// FUNCTION: MW2S3 0x10032f70
// FUNCTION: MW2POWERVR 0x1003b400
MechS32 LoadPathTable(PathRecord* p_record)
{
	MechS32 index;
	MechS32 count;
	MechS32 result;
	MechS32 i;
	PathRecord* record;

	result = FALSE;
	record = p_record;
	count = (record->m_header.m_size - 0x48) / 0x1c;
	if (g_pathCount >= 0x40 || count > 0x40) {
		return result;
	}

	index = g_pathCount++;
	g_paths[index].m_count = count;
	strncpy(g_paths[index].m_name, record->m_name, 0x40);
	for (i = 0; i < count; i++) {
		g_paths[index].m_points[i].m_x = record->m_points[i].m_x;
		g_paths[index].m_points[i].m_y = record->m_points[i].m_y;
		g_paths[index].m_points[i].m_z = record->m_points[i].m_z;
		g_paths[index].m_points[i].m_pitch = FIXED_FROM_INT(record->m_points[i].m_pitch);
		g_paths[index].m_points[i].m_heading = FIXED_FROM_INT(record->m_points[i].m_heading);
		g_paths[index].m_points[i].m_roll = FIXED_FROM_INT(record->m_points[i].m_roll);
		g_paths[index].m_points[i].m_duration = record->m_points[i].m_duration;
	}

	return TRUE;
}

// Adds a formation to g_formationTemplates, or returns FALSE if the table or the formation is
// full.
// FUNCTION: MW2 0x1004f891
// FUNCTION: MW2GBL 0x1005292a
// FUNCTION: MW2PREMERCS 0x1007dd5a
// FUNCTION: MW2MATROX 0x1004946c
// FUNCTION: MW23DFX 0x10042bc0
// FUNCTION: MW2ATI 0x10040760
// FUNCTION: MW2S3 0x10033030
// FUNCTION: MW2POWERVR 0x1003b4c0
MechS32 LoadFormationTable(FormationRecord* p_record)
{
	MechS32 count;
	MechS32 result;
	MechS32 index;
	MechS32 i;
	FormationRecord* record;

	result = FALSE;
	record = p_record;
	count = (record->m_header.m_size - 0x18) / 0xc;
	if (g_formationTemplateCount >= 0x20 || count > 8) {
		return result;
	}

	index = g_formationTemplateCount++;
	strncpy(g_formationTemplates[index].m_name, record->m_name, 0x10);
	for (i = 0; i < count; i++) {
		g_formationTemplates[index].m_x[i] = record->m_slots[i].m_x;
		g_formationTemplates[index].m_z[i] = record->m_slots[i].m_z;
		g_formationTemplates[index].m_heading[i] = FIXED_TO_SCALAR(record->m_slots[i].m_heading);
	}

	return TRUE;
}

// Runs p_fn on the stream an include record names. A name of "^" with id -1 or -2 takes the
// scenario table's next name.
// FUNCTION: MW2 0x1004f9a8
// FUNCTION: MW2GBL 0x10052a41
// FUNCTION: MW2PREMERCS 0x1007de71
// FUNCTION: MW2MATROX 0x1004959b
// FUNCTION: MW23DFX 0x10042c60
// FUNCTION: MW2ATI 0x10040800
// FUNCTION: MW2S3 0x100330d0
// FUNCTION: MW2POWERVR 0x1003b560
MechS32 ExecuteInclude(IncludeRecord* p_record, BwdStreamFn p_fn)
{
	undefined buffer[0x20];
	BwdStreamKey keyData;
	IncludeRecord* record;
	MechS32 ok;
	BwdStreamKey* key;
	BwdStream* stream;
	MechS32 result;

	record = p_record;
	key = &keyData;
	ok = TRUE;
	result = FALSE;
	key->m_id = record->m_id;
	strncpy(key->m_name, record->m_name, 0xc);
	key->m_name[0xc] = '\0';
	if ((key->m_id == -2 || key->m_id == -1) && key->m_name[0] == '^') {
		if (!g_scenarios) {
			Error(0x39, NULL);
			ok = FALSE;
		}
		else if (g_nextScenario < g_scenarioCount) {
			strncpy(key->m_name, g_scenarios->m_names[g_nextScenario], 0xc);
			g_nextScenario++;
			key->m_name[0xc] = '\0';
		}
		else {
			Error(0x3b, NULL);
			ok = FALSE;
		}
	}

	if (ok) {
		stream = OpenBwdStream(key, (BwdStream*) buffer);
		if (stream) {
			result = TRUE;
			result &= p_fn(stream);
			UnloadResource(stream);
		}
		else {
			Error(0x34, NULL);
		}
	}

	return result;
}

// Sets up the teams from a star record: each team's values, and its formation.
// MW2MATROX: the local team is g_localStar itself, not the one after it.
// FUNCTION: MW2 0x1004fb0b
// FUNCTION: MW2GBL 0x10052ba4
// FUNCTION: MW2PREMERCS 0x1007dfd4
// FUNCTION: MW2MATROX 0x100496fe
// FUNCTION: MW23DFX 0x10042d40
// FUNCTION: MW2ATI 0x100408e0
// FUNCTION: MW2S3 0x100331b0
// FUNCTION: MW2POWERVR 0x1003b640
void LoadStarTable(StarTable* p_table)
{
	MechS32 count;
	StarTable* table;
	MechS32 i;

	table = p_table;
	count = (table->m_header.m_size - 8) / sizeof(StarEntry);
	for (i = 0; i < count; i++) {
		g_teams[i].m_affiliation = table->m_stars[i].m_affiliation;
		g_teams[i].m_side = table->m_stars[i].m_side;
		g_starSides[table->m_stars[i].m_affiliation] = table->m_stars[i].m_side;
#ifdef MW2_LOCAL_STAR_FROM_ZERO
		if (g_localStar == i && g_playerTeamFormation) {
			SetTeamFormationByName(i, g_playerTeamFormation);
		}
		else if (g_localStar != i && g_otherTeamFormation) {
#else
		if (g_localStar + 1 == i && g_playerTeamFormation) {
			SetTeamFormationByName(i, g_playerTeamFormation);
		}
		else if (g_localStar + 1 != i && g_otherTeamFormation) {
#endif
			SetTeamFormationByName(i, g_otherTeamFormation);
		}
		else {
			SetTeamFormationByName(i, table->m_stars[i].m_name);
		}

		g_teams[i].m_unk0x0c = 0;
	}
}

// Gives the sixteen teams the formations a record names.
// FUNCTION: MW2 0x1004fc48
// FUNCTION: MW2GBL 0x10052cdf
// FUNCTION: MW2PREMERCS 0x1007e10f
// FUNCTION: MW2MATROX 0x10049839
// FUNCTION: MW23DFX 0x10042de0
// FUNCTION: MW2ATI 0x10040980
// FUNCTION: MW2S3 0x10033250
// FUNCTION: MW2POWERVR 0x1003b6e0
void SetTeamFormations(FormationNames* p_record)
{
	FormationNames* record;
	MechS32 i;

	record = p_record;
	for (i = 0; i < 16; i++) {
		SetTeamFormationByName(i, record->m_names[i]);
		g_teams[i].m_unk0x0c = 0;
	}
}

// Runs p_fn on the stream a record names.
// FUNCTION: MW2 0x1004fcac
// FUNCTION: MW2GBL 0x10052d43
// FUNCTION: MW2PREMERCS 0x1007e173
// FUNCTION: MW2MATROX 0x1004989d
// FUNCTION: MW23DFX 0x10042e10
// FUNCTION: MW2ATI 0x100409b0
// FUNCTION: MW2S3 0x10033280
// FUNCTION: MW2POWERVR 0x1003b710
MechS32 RunIncludedStream(IncludeRecord2* p_record, BwdStreamFn p_fn)
{
	undefined buffer[0x20];
	BwdStreamKey keyData;
	MechS32 id;
	IncludeRecord2* record;
	BwdStreamKey* key;
	BwdStream* stream;
	MechS32 result;

	record = p_record;
	key = &keyData;
	result = FALSE;
	id = record->m_id;
	strncpy(key->m_name, record->m_name, 0xc);
	key->m_name[0xc] = '\0';
	key->m_id = id;
	stream = OpenBwdStream(key, (BwdStream*) buffer);
	if (stream) {
		result = TRUE;
		result = p_fn(stream);
		UnloadResource(stream);
	}
	else {
		Error(0x35, NULL);
	}

	return result;
}

// Frees the mission tables' blocks.
// FUNCTION: MW2 0x1004fd55
// FUNCTION: MW2GBL 0x10052dec
// FUNCTION: MW2PREMERCS 0x1007e21c
// FUNCTION: MW2MATROX 0x10049946
// FUNCTION: MW23DFX 0x10042e80
// FUNCTION: MW2ATI 0x10040a20
// FUNCTION: MW2S3 0x100332f0
// FUNCTION: MW2POWERVR 0x1003b780
void FreeMissionTables(void)
{
	MechS32 i;

	if (g_scenarios) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_scenarios);
	}

	g_scenarios = NULL;
	for (i = 0; i < 16; i++) {
		if (g_missionTables[i]) {
			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_missionTables[i]);
		}

		g_missionTables[i] = NULL;
	}

	if (g_unk0x100a860c) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_unk0x100a860c);
	}

	g_unk0x100a860c = NULL;
}

// Scales the vector (p_a, p_b, p_c) to integers whose absolute values add up to 2^29. A vector
// that small is left alone.
// FUNCTION: MW2 0x1004fe0f
// FUNCTION: MW2GBL 0x10052ea6
// FUNCTION: MW2PREMERCS 0x1007e2d6
// FUNCTION: MW2MATROX 0x10049a00
// FUNCTION: MW23DFX 0x10042f00
void ScaleNormal(MechFloat p_a, MechFloat p_b, MechFloat p_c, undefined4* p_x, undefined4* p_y, undefined4* p_z)
{
	MechFloat scale;

	scale = fabs(p_a);
	scale += fabs(p_b);
	if ((scale += fabs(p_c)) > 0.0001) {
		scale /= 536870912.0;
		*p_x = p_a / scale;
		*p_y = p_b / scale;
		*p_z = p_c / scale;
	}
}

// Scales the plane (p_a, p_b, p_c, p_d) like ScaleNormal.
// FUNCTION: MW2 0x1004fe85
// FUNCTION: MW2GBL 0x10052f1c
// FUNCTION: MW2PREMERCS 0x1007e34c
// FUNCTION: MW2MATROX 0x10049acb
// FUNCTION: MW23DFX 0x10042fb0
void ScalePlane(
	MechFloat p_a,
	MechFloat p_b,
	MechFloat p_c,
	MechFloat p_d,
	undefined4* p_x,
	undefined4* p_y,
	undefined4* p_z,
	undefined4* p_w
)
{
	MechFloat scale;

	scale = fabs(p_a);
	scale += fabs(p_b);
	scale += fabs(p_c);
	if ((scale += fabs(p_d)) > 0.0001) {
		scale /= 536870912.0;
		*p_x = p_a / scale;
		*p_y = p_b / scale;
		*p_z = p_c / scale;
		*p_w = p_d / scale;
	}
}

// The normal of the triangle (p_x1, p_y1, p_z1), (p_x2, p_y2, p_z2), (p_x3, p_y3, p_z3), scaled
// by ScaleNormal.
// FUNCTION: MW2 0x1004ff16
// FUNCTION: MW2GBL 0x10052fad
// FUNCTION: MW2PREMERCS 0x1007e3dd
// FUNCTION: MW2MATROX 0x10049bc4
// FUNCTION: MW23DFX 0x10043090
void GetTriangleNormal(
	MechFloat p_x1,
	MechFloat p_y1,
	MechFloat p_z1,
	MechFloat p_x2,
	MechFloat p_y2,
	MechFloat p_z2,
	MechFloat p_x3,
	MechFloat p_y3,
	MechFloat p_z3,
	undefined4* p_x,
	undefined4* p_y,
	undefined4* p_z
)
{
	MechFloat a;
	MechFloat b;
	MechFloat c;
	MechFloat ux;
	MechFloat uy;
	MechFloat uz;
	MechFloat vx;
	MechFloat vy;
	MechFloat vz;

	ux = p_x2 - p_x1;
	uy = p_y2 - p_y1;
	uz = p_z2 - p_z1;
	vx = p_x3 - p_x1;
	vy = p_y3 - p_y1;
	/* The original takes p_y1, not p_z1, from p_z3. */
	a = (vz = p_z3 - p_y1) * uy - vy * uz;
	b = vz * ux - vx * uz;
	c = vy * ux - vx * uy;
	ScaleNormal(a, b, c, p_x, p_y, p_z);
}

// The plane of the triangle, scaled by ScalePlane.
// FUNCTION: MW2 0x1004ffaa
// FUNCTION: MW2GBL 0x10053041
// FUNCTION: MW2PREMERCS 0x1007e471
// FUNCTION: MW2MATROX 0x10049c58
// FUNCTION: MW23DFX 0x10043130
void GetTrianglePlane(
	MechFloat p_x1,
	MechFloat p_y1,
	MechFloat p_z1,
	MechFloat p_x2,
	MechFloat p_y2,
	MechFloat p_z2,
	MechFloat p_x3,
	MechFloat p_y3,
	MechFloat p_z3,
	undefined4* p_x,
	undefined4* p_y,
	undefined4* p_z,
	undefined4* p_w
)
{
	MechFloat a;
	MechFloat c;
	MechFloat b;
	MechFloat d;
	MechFloat ux;
	MechFloat uy;
	MechFloat uz;
	MechFloat vx;
	MechFloat vy;
	MechFloat vz;

	ux = p_x2 - p_x1;
	uy = p_y2 - p_y1;
	uz = p_z2 - p_z1;
	vx = p_x3 - p_x1;
	vy = p_y3 - p_y1;
	/* The original takes p_y1, not p_z1, from p_z3. */
	a = (vz = p_z3 - p_y1) * uy - vy * uz;
	b = vz * ux - vx * uz;
#ifdef MW2_PREMERCS
	// The early Mercenaries build sums the distance in another order.
	c = vy * ux - vx * uy;
	d = -(a * p_x1 + c * p_z1 + b * p_y1);
#else
	d = -((c = vy * ux - vx * uy) * p_z1 + b * p_y1 + a * p_x1);
#endif
	ScalePlane(a, b, c, d, p_x, p_y, p_z, p_w);
}

// FUNCTION: MW2 0x1005005e
// FUNCTION: MW2GBL 0x100530f5
// FUNCTION: MW2PREMERCS 0x1007e528
// FUNCTION: MW2MATROX 0x10049d0f
// FUNCTION: MW23DFX 0x100431f0
void GetPointNormalPlane(
	MechFloat p_x,
	MechFloat p_y,
	MechFloat p_z,
	MechFloat p_nx,
	MechFloat p_ny,
	MechFloat p_nz,
	undefined4* p_planeX,
	undefined4* p_planeY,
	undefined4* p_planeZ,
	undefined4* p_planeW
)
{
	MechFloat a;
	MechFloat b;
	MechFloat c;
	MechFloat d;

	a = p_nx;
	b = -p_ny;
	c = p_nz;
	// The early Mercenaries build sums the distance in another order.
#ifdef MW2_PREMERCS
	d = -(c * p_z + b * p_y + a * p_x);
#else
	d = -(p_x * a + p_y * b + p_z * c);
#endif
	ScalePlane(a, b, c, d, p_planeX, p_planeY, p_planeZ, p_planeW);
}

// FUNCTION: MW2 0x100500c3
// FUNCTION: MW2GBL 0x1005315a
// FUNCTION: MW2PREMERCS 0x1007e58d
// FUNCTION: MW2MATROX 0x10049d71
// FUNCTION: MW23DFX 0x10043250
// FUNCTION: MW2ATI 0x10040aa0
// FUNCTION: MW2S3 0x10033370
// FUNCTION: MW2POWERVR 0x1003b800
MechS32 MapResourceId(MechS32 p_id)
{
	return g_mangleBase + p_id;
}

// FUNCTION: MW2 0x100500dc
// FUNCTION: MW2GBL 0x10053173
// FUNCTION: MW2PREMERCS 0x1007e5a5
// FUNCTION: MW2MATROX 0x10049d8a
// FUNCTION: MW23DFX 0x10043260
// FUNCTION: MW2ATI 0x10040ab0
// FUNCTION: MW2S3 0x10033380
// FUNCTION: MW2POWERVR 0x1003b810
void SetMangleBase(MechS32 p_base)
{
	g_mangleBase = p_base;
}

// Creates the shape of a world stream's object record: a static object of the current block
// (p_static), an entry of the class table (p_class, for level p_level), or else a shape of its own,
// in the world or under its parent's object.
// MW2MATROX: the record's transform is converted member by member.
// FUNCTION: MW2 0x100500ef
// FUNCTION: MW2GBL 0x10053186
// FUNCTION: MW2PREMERCS 0x1007e5b8
// FUNCTION: MW2MATROX 0x10049d9d
// FUNCTION: MW23DFX 0x10043270
// FUNCTION: MW2ATI 0x10040ac0
// FUNCTION: MW2S3 0x10033390
// FUNCTION: MW2POWERVR 0x1003b820
void CreateObjectNode(
	BwdObjectRecord* p_record,
	undefined4 p_unk0x04,
	MechS32 p_unk0x08,
	MechS32 p_static,
	MechS32 p_class,
	MechS32 p_level
)
{
	MechS32 offset;
	MechS32 shapeKind;
	Xform xform;
	MechS32 parent;
	MechS32 fromResource;
	MechS32 parentIndex;
	MechU8* data;
	MechS32 flags;
	MechS32 kind;
	MechChar name[13];
	BwdObjectRecord* record;
	MechS32 mapped;
	Shape* shape;
	MechS32 thing;
	Matrix matrix;
	Shape* classShape;
	SceneObject* obj;
	SceneObject* parentObj;
	MechS32 handle;
	MechS32 size;
	MechS32 id;
	MechS32 first;
	MechS32 resource;

	record = p_record;
	flags = 0;
	data = NULL;
	size = 0;
	offset = 0;
	first = TRUE;
	fromResource = FALSE;
	resource = record->m_resource;
#ifdef MW2_OBJECT_FILE_BY_NAME
	if (resource == -1) {
		resource = FindResourceIdByName(1, record->m_file);
	}

#endif
	id = record->m_id;
	parent = record->m_parent;
	kind = record->m_kind;
	shapeKind = record->m_shapeKind;
	if (kind < 0 || kind >= 8) {
		kind = 4;
	}

#ifdef MW2_FLOAT_SCALARS
	xform.m_scaleX = record->m_xform.m_scaleX;
	xform.m_scaleY = record->m_xform.m_scaleY;
	xform.m_scaleZ = record->m_xform.m_scaleZ;
	xform.m_angleX = FIXED_TO_SCALAR(record->m_xform.m_angleX);
	xform.m_angleY = FIXED_TO_SCALAR(record->m_xform.m_angleY);
	xform.m_angleZ = FIXED_TO_SCALAR(record->m_xform.m_angleZ);
	xform.m_x = record->m_xform.m_x;
	xform.m_y = record->m_xform.m_y;
	xform.m_z = record->m_xform.m_z;
#else
	xform = record->m_xform;
#endif
	flags = record->m_flags;
	if (resource != -1) {
		data = LoadCachedResource(g_mw2PrjHandle, resource, g_resTagPoly, 0);
		if (data) {
			size = GetPrjResourceSize(g_mw2PrjHandle, g_resTagPoly, resource);
			fromResource = TRUE;
		}
		else {
			Error(0x38, NULL);
			return;
		}
	}

	if (fromResource) {
		if (p_static && g_currentBlock != -1) {
			parentIndex = -1;
			if (parent == -2) {
				parentIndex = -2;
			}
			else if (parent != -1) {
				parent = MapResourceId(parent);
				parentIndex = FindStarIdxById(parent);
				if (parentIndex == -1) {
					Error(0x2d, NULL);
				}
			}

			id = MapResourceId(id);
			PlaceStaticObject(id, resource, xform, g_currentBlock, parentIndex, p_unk0x08, flags, kind, shapeKind);
			UnlockCachedResource(resource, g_resTagPoly);
			return;
		}
		else if (p_class && g_thingCapacity > g_thingCount) {
			g_thingIds[g_thingCount] = MapResourceId(id);
			mapped = MapResourceId(id);
			thing = FindThingIdxById(mapped);
			parent = MapResourceId(parent);
			parentIndex = FindThingIdxById(parent);
			g_thingIndices[g_thingCount] =
#ifdef MW2_CLASS_ENTRY_FLAGS
				AddClassEntryLevel(
					resource,
					xform.m_x,
					xform.m_y,
					xform.m_z,
					parentIndex,
					p_level,
					thing,
					shapeKind,
					flags
				);
#else
				AddClassEntryLevel(resource, xform.m_x, xform.m_y, xform.m_z, parentIndex, p_level, thing, shapeKind);
#endif
			g_thingCount++;
			UnlockCachedResource(resource, g_resTagPoly);
			return;
		}
	}

	if (!fromResource) {
		strncpy(name, record->m_file, 12);
		name[12] = '\0';
		if (strlen(name) <= 8) {
			strcat(name, ".wtb");
		}

		handle = LoadFile(BuildGamePath(name), &size, &data, NULL);
		if (handle != -1) {
			_close(handle);
		}
		else {
			Error(0x36, NULL);
			return;
		}
	}

	SetShapeScale(xform.m_scaleX, xform.m_scaleY, xform.m_scaleZ);
	SetShapeFlags(flags);
	shape = LoadShapes(data, &offset, size, NULL);
	if (shape) {
		shape->m_kind = shapeKind;
		if (kind >= 0 && kind < 8) {
			SetShapeCollisionType(shape, kind);
		}
		else {
			SetShapeCollisionType(shape, 4);
			Error(0x37, NULL);
		}

		if (first) {
			mapped = MapResourceId(id);
			AddClass(mapped, shape);
		}

		first = FALSE;
		if (parent == -2) {
			BuildMatrix(&matrix, xform.m_angleX, xform.m_angleY, xform.m_angleZ, xform.m_x, xform.m_y, xform.m_z);
			TransformShape(shape, &matrix);
			AddSceneShape(shape);
			if (shape->m_collisionType == 5) {
				BuildShapeQuadtree(shape);
			}
		}
		else {
			parentObj = NULL;
			parent = MapResourceId(parent);
			classShape = FindClassById(parent);
			if (classShape) {
				parentObj = GetShapeObject(classShape);
			}

			obj = CreateObj(parentObj, 10);
			SetObjShape(obj, shape);
			SetShapeObject(shape, obj);
			SetObjRotation(obj, xform.m_angleX, xform.m_angleY, xform.m_angleZ, 0);
			SetObjPosition(obj, xform.m_x, xform.m_y, xform.m_z);
#ifdef MW2_SHAPE_GRID
			UpdateObjTree(obj);
#else
			UpdateObj(obj);
#endif
			AddSceneShape(shape);
		}
	}

	if (!fromResource) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, data);
	}
	else {
		FreeCachedResource(resource, g_resTagPoly);
	}
}

// Returns the object of the next entry of g_thingRecordIndices, or NULL after the last.
// FUNCTION: MW2 0x100506d8
// FUNCTION: MW2GBL 0x1005375f
// FUNCTION: MW2PREMERCS 0x1007ebb9
// FUNCTION: MW2MATROX 0x1004a45a
// FUNCTION: MW23DFX 0x100436f0
// FUNCTION: MW2ATI 0x10040f40
// FUNCTION: MW2S3 0x10033810
// FUNCTION: MW2POWERVR 0x1003bca0
struct SceneObject* NextThingRecordObject(void)
{
	MechS32 id;
	struct SceneObject* obj;

	if (g_nextThingRecord < g_thingRecordCount) {
		id = g_thingRecordIndices[g_nextThingRecord];
		obj = GetClassObject(id);
		g_nextThingRecord++;
	}
	else {
		obj = NULL;
	}

	return obj;
}

// Returns the next free game thing index, or -1 when all 254 are taken.
// FUNCTION: MW2 0x1005072f
// FUNCTION: MW2GBL 0x100537b6
// FUNCTION: MW2PREMERCS 0x1007ec10
// FUNCTION: MW2MATROX 0x1004a4b1
// FUNCTION: MW23DFX 0x10043720
// FUNCTION: MW2ATI 0x10040f70
// FUNCTION: MW2S3 0x10033840
// FUNCTION: MW2POWERVR 0x1003bcd0
MechS32 FindFreeGameThing(void)
{
	MechS32 index;

	index = -1;
	if (g_gameThingCount < 0xfe) {
		index = g_gameThingCount;
		g_gameThingCount++;
	}
	else {
		Error(0x2f, "Too many gamethings", 0);
	}

	return index;
}
