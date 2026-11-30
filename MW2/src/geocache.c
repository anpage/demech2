#include "geocache.h"

#include "audio.h"
#include "bwdblockrecord.h"
#include "callbacks.h"
#include "classtable.h"
#include "collision.h"
#include "debris.h"
#include "decomp.h"
#include "error.h"
#include "fixedfloat.h"
#include "gamething.h"
#include "loadres.h"
#include "mw2prj.h"
#include "object.h"
#include "players.h"
#include "poolsizes.h"
#include "prjfile.h"
#include "quadtree.h"
#include "resourcename.h"
#include "resourceref.h"
#include "shape.h"
#include "shapegeom.h"
#include "shapelists.h"
#include "simmain.h"
#include "soundconfig.h"
#include "staticblock.h"
#include "staticobject.h"
#include "transform.h"
#include "types.h"
#include "wtbshapes.h"
#include "xform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

DECOMP_SIZE_ASSERT(GeoClass, 0x08)
DECOMP_SIZE_ASSERT(StaticObject, 0x7c)
DECOMP_SIZE_ASSERT(StaticBlock, 0x7c)
DECOMP_SIZE_ASSERT(Xform, 0x24)

// Two maps from world stream IDs to indices: the game things' (FindThingIdxById, filled by
// CreateObjectNode), and the stars', the static objects' (FindStarIdxById, AllocStaticObject).
// Their sizes come from the static memory table (AllocGeoTables).
// GLOBAL: MW2 0x100a3850
// GLOBAL: MW2GBL 0x100b1b20
// GLOBAL: MW2PREMERCS 0x100b38e8
// GLOBAL: MW2MATROX 0x100aa378
// GLOBAL: MW23DFX 0x1024da98
// GLOBAL: MW2ATI 0x10181e18
// GLOBAL: MW2S3 0x100731a0
// GLOBAL: MW2POWERVR 0x101aced4
MechS32* g_thingIndices = NULL;

// GLOBAL: MW2 0x100a3854
// GLOBAL: MW2GBL 0x100b1b24
// GLOBAL: MW2PREMERCS 0x100b38ec
// GLOBAL: MW2MATROX 0x100aa37c
// GLOBAL: MW23DFX 0x1024da9c
// GLOBAL: MW2ATI 0x10181e1c
// GLOBAL: MW2S3 0x100731a4
// GLOBAL: MW2POWERVR 0x101aced8
MechS32* g_thingIds = NULL;

// Set inside a world stream's repeated section (REPR to ENDR); g_repeatPass counts its passes.
// GLOBAL: MW2 0x100a3858
// GLOBAL: MW2GBL 0x100b1b28
// GLOBAL: MW2PREMERCS 0x100b38f0
// GLOBAL: MW2MATROX 0x100aa380
// GLOBAL: MW23DFX 0x1024daa0
// GLOBAL: MW2ATI 0x10181e20
// GLOBAL: MW2S3 0x100731a8
// GLOBAL: MW2POWERVR 0x101acedc
MechS32 g_inRepeat = 0;

// GLOBAL: MW2 0x100a385c
// GLOBAL: MW2GBL 0x100b1b2c
// GLOBAL: MW2PREMERCS 0x100b38f4
// GLOBAL: MW2MATROX 0x100aa384
// GLOBAL: MW23DFX 0x1024daa4
// GLOBAL: MW2ATI 0x10181e24
// GLOBAL: MW2S3 0x100731ac
// GLOBAL: MW2POWERVR 0x101acee0
MechS32 g_repeatPass = 0;

// GLOBAL: MW2 0x100a3860
// GLOBAL: MW2GBL 0x100b1b30
// GLOBAL: MW2PREMERCS 0x100b38f8
// GLOBAL: MW2MATROX 0x100aa388
// GLOBAL: MW23DFX 0x1024daa8
// GLOBAL: MW2ATI 0x10181e28
// GLOBAL: MW2S3 0x100731b0
// GLOBAL: MW2POWERVR 0x101acee4
MechS32* g_starIndices = NULL;

// GLOBAL: MW2 0x100a3864
// GLOBAL: MW2GBL 0x100b1b34
// GLOBAL: MW2PREMERCS 0x100b38fc
// GLOBAL: MW2MATROX 0x100aa38c
// GLOBAL: MW23DFX 0x1024daac
// GLOBAL: MW2ATI 0x10181e2c
// GLOBAL: MW2S3 0x100731b4
// GLOBAL: MW2POWERVR 0x101acee8
MechS32* g_starIds = NULL;

// GLOBAL: MW2 0x100a3868
// GLOBAL: MW2GBL 0x100b1b38
// GLOBAL: MW2PREMERCS 0x100b3900
// GLOBAL: MW2MATROX 0x100aa390
// GLOBAL: MW23DFX 0x1024dab0
// GLOBAL: MW2ATI 0x10181e30
// GLOBAL: MW2S3 0x100731b8
// GLOBAL: MW2POWERVR 0x101aceec
MechS32 g_classCount = 0;

// GLOBAL: MW2 0x100a386c
// GLOBAL: MW2GBL 0x100b1b3c
// GLOBAL: MW2PREMERCS 0x100b3904
// GLOBAL: MW2MATROX 0x100aa394
// GLOBAL: MW23DFX 0x1024dab4
// GLOBAL: MW2ATI 0x10181e34
// GLOBAL: MW2S3 0x100731bc
// GLOBAL: MW2POWERVR 0x101acef0
MechS32 g_classCapacity = 0;

// GLOBAL: MW2 0x100a3870
// GLOBAL: MW2GBL 0x100b1b40
// GLOBAL: MW2PREMERCS 0x100b3908
// GLOBAL: MW2MATROX 0x100aa398
// GLOBAL: MW23DFX 0x1024dab8
// GLOBAL: MW2ATI 0x10181e38
// GLOBAL: MW2S3 0x100731c0
// GLOBAL: MW2POWERVR 0x101acef4
GeoClass* g_classes = NULL;

// GLOBAL: MW2 0x100a3874
// GLOBAL: MW2GBL 0x100b1b44
// GLOBAL: MW2PREMERCS 0x100b390c
// GLOBAL: MW2MATROX 0x100aa39c
// GLOBAL: MW23DFX 0x1024dabc
// GLOBAL: MW2ATI 0x10181e3c
// GLOBAL: MW2S3 0x100731c4
// GLOBAL: MW2POWERVR 0x101acef8
MechS32 g_staticObjectCount = 0;

// GLOBAL: MW2 0x100a3878
// GLOBAL: MW2GBL 0x100b1b48
// GLOBAL: MW2PREMERCS 0x100b3910
// GLOBAL: MW2MATROX 0x100aa3a0
// GLOBAL: MW23DFX 0x1024dac0
// GLOBAL: MW2ATI 0x10181e40
// GLOBAL: MW2S3 0x100731c8
// GLOBAL: MW2POWERVR 0x101acefc
undefined4 g_staticCacheReady = 0;

// The block BeginBlock opens next.
// GLOBAL: MW2 0x100a387c
// GLOBAL: MW2GBL 0x100b1b4c
// GLOBAL: MW2PREMERCS 0x100b3914
// GLOBAL: MW2MATROX 0x100aa3a4
// GLOBAL: MW23DFX 0x1024dac4
// GLOBAL: MW2ATI 0x10181e44
// GLOBAL: MW2S3 0x100731cc
// GLOBAL: MW2POWERVR 0x101acf00
MechS32 g_nextBlock = 0;

// The block BeginBlock opened last, -1: none.
// GLOBAL: MW2 0x100a3880
// GLOBAL: MW2GBL 0x100b1b50
// GLOBAL: MW2PREMERCS 0x100b3918
// GLOBAL: MW2MATROX 0x100aa3a8
// GLOBAL: MW23DFX 0x1024dac8
// GLOBAL: MW2ATI 0x10181e48
// GLOBAL: MW2S3 0x100731d0
// GLOBAL: MW2POWERVR 0x101acf04
MechS32 g_currentBlock = -1;

// GLOBAL: MW2 0x100a3884
// GLOBAL: MW2GBL 0x100b1b54
// GLOBAL: MW2PREMERCS 0x100b391c
// GLOBAL: MW2MATROX 0x100aa3ac
// GLOBAL: MW23DFX 0x1024dacc
// GLOBAL: MW2ATI 0x10181e4c
// GLOBAL: MW2S3 0x100731d4
// GLOBAL: MW2POWERVR 0x101acf08
MechS32 g_blockDepth = 0;

// The transform the next block opens with (ApplyBlockXform).
// GLOBAL: MW2 0x100a3888
// GLOBAL: MW2GBL 0x100b1b58
// GLOBAL: MW2PREMERCS 0x100b3920
// GLOBAL: MW2MATROX 0x100aa3b0
// GLOBAL: MW23DFX 0x1024dad0
// GLOBAL: MW2ATI 0x10181e50
// GLOBAL: MW2S3 0x100731d8
// GLOBAL: MW2POWERVR 0x101acf10
Xform g_pendingXform = {1, 1, 1, 0, 0, 0, 0, 0, 0};

// The transform BeginBlock resets g_pendingXform to.
// GLOBAL: MW2 0x100a38b0
// GLOBAL: MW2GBL 0x100b1b80
// GLOBAL: MW2PREMERCS 0x100b3948
// GLOBAL: MW2MATROX 0x100aa3d8
// GLOBAL: MW23DFX 0x1024daf8
// GLOBAL: MW2ATI 0x10181e78
// GLOBAL: MW2S3 0x10073200
// GLOBAL: MW2POWERVR 0x101acf38
Xform g_defaultXform = {1, 1, 1, 0, 0, 0, 0, 0, 0};

// GLOBAL: MW2 0x100a38d4
// GLOBAL: MW2GBL 0x100b1ba4
// GLOBAL: MW2PREMERCS 0x100b396c
// GLOBAL: MW2MATROX 0x100aa3fc
// GLOBAL: MW23DFX 0x1024db1c
// GLOBAL: MW2ATI 0x10181e9c
// GLOBAL: MW2S3 0x10073224
// GLOBAL: MW2POWERVR 0x101acf5c
MechS32 g_explosionChunks = 1;

// GLOBAL: MW2 0x1010b6b0
// GLOBAL: MW2GBL 0x100c11e0
// GLOBAL: MW2PREMERCS 0x1018c020
// GLOBAL: MW2MATROX 0x10181a50
// GLOBAL: MW23DFX 0x101dd6f0
// GLOBAL: MW2ATI 0x10111440
// GLOBAL: MW2S3 0x1008ad40
// GLOBAL: MW2POWERVR 0x1013c100
StaticBlock g_staticBlocks[32];

// GLOBAL: MW2 0x1010c630
// GLOBAL: MW2GBL 0x100c2160
// GLOBAL: MW2PREMERCS 0x1018cfa0
// GLOBAL: MW2MATROX 0x10162940
// GLOBAL: MW23DFX 0x101be5e0
// GLOBAL: MW2ATI 0x100f2340
// GLOBAL: MW2S3 0x1008bcc0
// GLOBAL: MW2POWERVR 0x1011d000
StaticObject g_staticObjects[0x402];

// GLOBAL: MW2 0x1012b7b4
// GLOBAL: MW2GBL 0x100e12e4
// GLOBAL: MW2PREMERCS 0x101ac124
// GLOBAL: MW2MATROX 0x10181a38
// GLOBAL: MW23DFX 0x101dd6d8
// GLOBAL: MW2ATI 0x10111438
// GLOBAL: MW2S3 0x100aae44
// GLOBAL: MW2POWERVR 0x1013c0f8
MechS32 g_starCapacity;

// GLOBAL: MW2 0x1012b7b0
// GLOBAL: MW2GBL 0x100e12e0
// GLOBAL: MW2PREMERCS 0x101ac120
// GLOBAL: MW2MATROX 0x10182a60
// GLOBAL: MW23DFX 0x101de700
// GLOBAL: MW2ATI 0x101123c4
// GLOBAL: MW2S3 0x100aae40
// GLOBAL: MW2POWERVR 0x1013d084
MechS32 g_thingCount;

// The blocks BeginBlock opened.
// GLOBAL: MW2 0x1012b730
// GLOBAL: MW2GBL 0x100e1260
// GLOBAL: MW2PREMERCS 0x101ac0a0
// GLOBAL: MW2MATROX 0x10182a70
// GLOBAL: MW23DFX 0x101de710
// GLOBAL: MW2ATI 0x101123d0
// GLOBAL: MW2S3 0x100aadc0
// GLOBAL: MW2POWERVR 0x1013d090
MechS32 g_blockStack[32];

// Set when PropagateStaticObjectStates changed an entry; UpdateGeoCache propagates again.
// GLOBAL: MW2 0x1010b610
// GLOBAL: MW2GBL 0x100c1140
// GLOBAL: MW2PREMERCS 0x1018bf80
// GLOBAL: MW2MATROX 0x10182af0
// GLOBAL: MW23DFX 0x101de790
// GLOBAL: MW2ATI 0x10112450
// GLOBAL: MW2S3 0x1008ad30
// GLOBAL: MW2POWERVR 0x1013d110
MechS32 g_staticObjectsChanged;

// The shapes ToggleBlockBoxes shows for the blocks' boxes.
// GLOBAL: MW2 0x1010b620
// GLOBAL: MW2GBL 0x100c1150
// GLOBAL: MW2PREMERCS 0x1018bf90
// GLOBAL: MW2MATROX 0x101829e0
// GLOBAL: MW23DFX 0x101de680
Shape* g_blockBoxes[32];

// GLOBAL: MW2 0x1010b6a0
// GLOBAL: MW2GBL 0x100c11d0
// GLOBAL: MW2PREMERCS 0x1018c010
// GLOBAL: MW2MATROX 0x101829d0
// GLOBAL: MW23DFX 0x101de670
// GLOBAL: MW2ATI 0x101123c0
// GLOBAL: MW2S3 0x1008ad34
// GLOBAL: MW2POWERVR 0x1013d080
MechS32 g_thingCapacity;

// Whether ToggleBlockBoxes shows the blocks' boxes.
// GLOBAL: MW2 0x1010b6a4
// GLOBAL: MW2GBL 0x100c11d4
// GLOBAL: MW2PREMERCS 0x1018c014
// GLOBAL: MW2MATROX 0x10181a40
// GLOBAL: MW23DFX 0x101dd6e0
MechS32 g_blockBoxesShown;

// GLOBAL: MW2 0x1010b6a8
// GLOBAL: MW2GBL 0x100c11d8
// GLOBAL: MW2PREMERCS 0x1018c018
// GLOBAL: MW2MATROX 0x10181a3c
// GLOBAL: MW23DFX 0x101dd6dc
// GLOBAL: MW2ATI 0x1011143c
// GLOBAL: MW2S3 0x1008ad38
// GLOBAL: MW2POWERVR 0x1013c0fc
MechS32 g_starCount;

// Allocates the class, thing and star tables to the sizes in the mission's static memory table.
// Returns whether it could.
// FUNCTION: MW2 0x1001f3e0
// FUNCTION: MW2GBL 0x10049440
// FUNCTION: MW2PREMERCS 0x10054d50
// FUNCTION: MW2MATROX 0x10052a80
// FUNCTION: MW23DFX 0x10024780
// FUNCTION: MW2ATI 0x100249b0
// FUNCTION: MW2S3 0x10034030
// FUNCTION: MW2POWERVR 0x10023c30
MechS32 AllocGeoTables(void)
{
	MechU32 size;
	MechS32 result;

	result = 0;
	FreeGeoTables();
	size = GetStaticPoolSize(7);
	if (size) {
		g_classCapacity = size >> 3;
		g_classes = MemAlloc(size);
		if (g_classes) {
			size = GetStaticPoolSize(8);
			if (size) {
				g_thingCapacity = size >> 2;
				g_starCapacity = g_thingCapacity;
				g_starIndices = MemAlloc(size);
				if (g_starIndices) {
					g_thingIndices = MemAlloc(size);
					if (g_thingIndices) {
						size = GetStaticPoolSize(9);
						if (size) {
							g_starIds = MemAlloc(size);
							if (g_starIds) {
								g_thingIds = MemAlloc(size);
								if (g_thingIds) {
									result = 1;
								}
							}
						}
					}
				}
			}
		}
	}

	return result;
}

// Adds a class to the class table. Returns whether there was room.
// FUNCTION: MW2 0x1001f504
// FUNCTION: MW2GBL 0x10049564
// FUNCTION: MW2PREMERCS 0x10054e74
// FUNCTION: MW2MATROX 0x10052ba4
// FUNCTION: MW23DFX 0x10024830
// FUNCTION: MW2ATI 0x10024a60
// FUNCTION: MW2S3 0x100340e0
// FUNCTION: MW2POWERVR 0x10023ce0
MechS32 AddClass(MechS32 p_id, Shape* p_class)
{
	MechS32 result;

	result = 0;
	if (g_classCount < g_classCapacity) {
		g_classes[g_classCount].m_id = p_id;
		g_classes[g_classCount].m_class = p_class;
		g_classCount++;
		result = 1;
	}

	return result;
}

// Returns the class of an ID (the last one added), or NULL.
// FUNCTION: MW2 0x1001f564
// FUNCTION: MW2GBL 0x100495c4
// FUNCTION: MW2PREMERCS 0x10054ed4
// FUNCTION: MW2MATROX 0x10052c04
// FUNCTION: MW23DFX 0x10024860
// FUNCTION: MW2ATI 0x10024a90
// FUNCTION: MW2S3 0x10034110
// FUNCTION: MW2POWERVR 0x10023d10
Shape* FindClassById(MechS32 p_id)
{
	Shape* result;
	MechS32 i;

	result = NULL;
	for (i = g_classCount - 1; i >= 0; i--) {
		if (g_classes[i].m_id == p_id) {
			result = g_classes[i].m_class;
			break;
		}
	}

	return result;
}

// Frees the class, thing and star tables.
// FUNCTION: MW2 0x1001f5cb
// FUNCTION: MW2GBL 0x1004962b
// FUNCTION: MW2PREMERCS 0x10054f3b
// FUNCTION: MW2MATROX 0x10052c6b
// FUNCTION: MW23DFX 0x10024890
// FUNCTION: MW2ATI 0x10024ac0
// FUNCTION: MW2S3 0x10034140
// FUNCTION: MW2POWERVR 0x10023d40
void FreeGeoTables(void)
{
	if (g_classes) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_classes);
		g_classes = NULL;
	}

	if (g_starIndices) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_starIndices);
		g_starIndices = NULL;
	}

	if (g_thingIndices) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_thingIndices);
		g_thingIndices = NULL;
	}

	if (g_starIds) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_starIds);
		g_starIds = NULL;
	}

	if (g_thingIds) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_thingIds);
		g_thingIds = NULL;
	}

	g_classCount = 0;
	g_classCapacity = 0;
	g_starCapacity = g_thingCapacity = 0;
	g_starCount = g_thingCount = 0;
}

// Returns the thing index of an ID (the last one listed), or -1.
// FUNCTION: MW2 0x1001f6e9
// FUNCTION: MW2GBL 0x10049749
// FUNCTION: MW2PREMERCS 0x10055059
// FUNCTION: MW2MATROX 0x10052d89
// FUNCTION: MW23DFX 0x10024970
// FUNCTION: MW2ATI 0x10024ba0
// FUNCTION: MW2S3 0x10034210
// FUNCTION: MW2POWERVR 0x10023e20
MechS32 FindThingIdxById(MechS32 p_id)
{
	MechS32 i;
	MechS32 result;

	result = -1;
	for (i = 0; i < g_thingCount; i++) {
		if (g_thingIds[i] == p_id) {
			result = g_thingIndices[i];
		}
	}

	return result;
}

// FUNCTION: MW2 0x1001f74c
// FUNCTION: MW2GBL 0x100497ad
// FUNCTION: MW2PREMERCS 0x100550bc
// FUNCTION: MW2MATROX 0x10052dec
// FUNCTION: MW23DFX 0x100249b0
// FUNCTION: MW2ATI 0x10024be0
// FUNCTION: MW2S3 0x10034250
// FUNCTION: MW2POWERVR 0x10023e60
void UpdateGeoCache(void)
{
	if (g_staticObjectsChanged) {
		PropagateStaticObjectStates();
		g_staticObjectsChanged = 0;
	}

	ChoosePlayerDetailLevels();
	RunStaticObjectTasks();
}

// Returns the star index of an ID (the last one listed), or -1.
// FUNCTION: MW2 0x1001f77d
// FUNCTION: MW2GBL 0x100497de
// FUNCTION: MW2PREMERCS 0x100550ed
// FUNCTION: MW2MATROX 0x10052e1d
// FUNCTION: MW23DFX 0x100249e0
// FUNCTION: MW2ATI 0x10024c10
// FUNCTION: MW2S3 0x10034280
// FUNCTION: MW2POWERVR 0x10023e90
MechS32 FindStarIdxById(MechS32 p_id)
{
	MechS32 i;
	MechS32 result;

	result = -1;
	if (p_id >= 0) {
		for (i = 0; i < g_starCount; i++) {
			if (g_starIds[i] == p_id) {
				result = g_starIndices[i];
			}
		}
	}

	return result;
}

// Takes the next free static object for ID p_id, mapping the ID to it. Returns its index, or -1
// when the cache or the map is full.
// FUNCTION: MW2 0x1001f7eb
// FUNCTION: MW2GBL 0x1004984c
// FUNCTION: MW2PREMERCS 0x1005515b
// FUNCTION: MW2MATROX 0x10052e8b
// FUNCTION: MW23DFX 0x10024a20
// FUNCTION: MW2ATI 0x10024c50
// FUNCTION: MW2S3 0x100342c0
// FUNCTION: MW2POWERVR 0x10023ed0
MechS32 AllocStaticObject(undefined4 p_id)
{
	MechS32 result = -1;

	if (!g_staticCacheReady) {
		ResetStaticCache();
	}

	if (g_staticObjectCount < 0x402 && g_starCapacity > g_starCount) {
		result = g_staticObjectCount;
		g_starIndices[g_starCount] = result;
		g_starIds[g_starCount] = p_id;
		g_staticObjectCount++;
		g_starCount++;
	}

	return result;
}

// FUNCTION: MW2 0x1001f873
// FUNCTION: MW2GBL 0x100498d4
// FUNCTION: MW2PREMERCS 0x100551e3
// FUNCTION: MW2MATROX 0x10052f13
// FUNCTION: MW23DFX 0x10024a80
// FUNCTION: MW2ATI 0x10024cb0
// FUNCTION: MW2S3 0x10034320
// FUNCTION: MW2POWERVR 0x10023f30
Shape** GetStaticShapeSlot(MechS32 p_index)
{
	return &g_staticObjects[p_index].m_shape;
}

// FUNCTION: MW2 0x1001f894
// FUNCTION: MW2GBL 0x100498f5
// FUNCTION: MW2PREMERCS 0x10055204
// FUNCTION: MW2MATROX 0x10052f34
// FUNCTION: MW23DFX 0x10024a90
Shape* GetStaticShape(MechS32 p_index)
{
	return g_staticObjects[p_index].m_shape;
}

// Places static object p_id: its resource, transform, block and parent, and the object it hangs
// from (none for a shape-only entry, -2). Returns its index, or -1 if p_id isn't cached.
// FUNCTION: MW2 0x1001f8b5
// FUNCTION: MW2GBL 0x10049916
// FUNCTION: MW2PREMERCS 0x10055225
// FUNCTION: MW2MATROX 0x10052f55
// FUNCTION: MW23DFX 0x10024aa0
// FUNCTION: MW2ATI 0x10024cc0
// FUNCTION: MW2S3 0x10034330
// FUNCTION: MW2POWERVR 0x10023f40
MechS32 PlaceStaticObject(
	MechS32 p_id,
	MechS32 p_resource,
	Xform p_xform,
	MechS32 p_block,
	MechS32 p_parent,
	MechS32 p_unk0x3c,
	MechU32 p_flags,
	MechU32 p_kind,
	undefined4 p_shapeKind
)
{
	MechS32 index;
	StaticObject* entry;
	Matrix matrix;

	index = FindStarIdxById(p_id);
	if (index == -1) {
		index = AllocStaticObject(p_id);
	}

	if (index != -1) {
		entry = &g_staticObjects[index];
		BuildMatrix(
			&matrix,
			p_xform.m_angleX,
			p_xform.m_angleY,
			p_xform.m_angleZ,
			p_xform.m_x,
			p_xform.m_y,
			p_xform.m_z
		);
		CopyMatrix(&matrix, &entry->m_matrix);
		entry->m_xform = p_xform;
		entry->m_resource = p_resource;
		entry->m_parent = p_parent;
		entry->m_block = p_block;
		entry->m_shape = NULL;
		if (p_parent == -2) {
			entry->m_object = NULL;
		}
		else if (p_parent == -1) {
			entry->m_object = CreateObj(NULL, 10);
		}
		else {
			entry->m_object = CreateObj(g_staticObjects[p_parent].m_object, 10);
		}

		entry->m_flags |= p_flags & 0x1ff;
		entry->m_flags |= (p_kind << 12) & 0xf000;
		entry->m_shapeKind = p_shapeKind;
		PropagateStaticObjectStates();
	}

	return index;
}

// Opens the next block (g_nextBlock) inside the current one: its box, from a corner and a
// size, its center, and the matrix that places its objects, from the pending transform
// (g_pendingXform, reset afterwards) and every enclosing block's matrix. The outermost block
// also clears the placed-object list.
// MW2MATROX: reccmp can't name the original's g_blockStack[g_blockDepth - 1] (the address before
// the array).
// FUNCTION: MW2 0x1001fa05
// FUNCTION: MW2GBL 0x10049a66
// FUNCTION: MW2PREMERCS 0x10055375
// FUNCTION: MW2MATROX 0x100530a5
// FUNCTION: MW23DFX 0x10024ba0
// FUNCTION: MW2ATI 0x10024dc0
// FUNCTION: MW2S3 0x10034430
// FUNCTION: MW2POWERVR 0x10024040
void BeginBlock(BwdBlockRecord* p_record)
{
	StaticBlock* block;
	Matrix* matrix;
	Matrix scale;
	MechS32 i;
	StaticBlock* parent;
	Matrix translate;
	Matrix rotation;

	if (g_blockDepth == 0) {
		g_starCount = 0;
		for (i = 0; i < g_starCapacity; i++) {
			g_starIndices[i] = -1;
		}

		g_blockStack[g_blockDepth] = -1;
	}

	if (g_nextBlock < 32 && g_nextBlock >= 0) {
		g_blockDepth++;
		g_blockStack[g_blockDepth] = g_nextBlock;
		block = &g_staticBlocks[g_nextBlock];
		block->m_minX = p_record->m_origin[0];
		block->m_minY = p_record->m_origin[1];
		block->m_minZ = p_record->m_origin[2];
		block->m_maxX = p_record->m_size[0];
		block->m_maxY = p_record->m_size[1];
		block->m_maxZ = p_record->m_size[2];
		block->m_parent = g_blockStack[g_blockDepth - 1];
		block->m_xform = g_pendingXform;
		if (FIXED_IS_NEGATIVE(block->m_maxX)) {
			block->m_minX += block->m_maxX;
			block->m_maxX = -block->m_maxX;
		}

		block->m_maxX += block->m_minX;
		if (FIXED_IS_NEGATIVE(block->m_maxY)) {
			block->m_minY += block->m_maxY;
			block->m_maxY = -block->m_maxY;
		}

		block->m_maxY += block->m_minY;
		if (FIXED_IS_NEGATIVE(block->m_maxZ)) {
			block->m_minZ += block->m_maxZ;
			block->m_maxZ = -block->m_maxZ;
		}

		block->m_maxZ += block->m_minZ;
		block->m_centerX = (block->m_maxX + block->m_minX) / 2;
		block->m_centerY = (block->m_maxY + block->m_minY) / 2;
		block->m_centerZ = (block->m_maxZ + block->m_minZ) / 2;
		matrix = &block->m_matrix;
		SetIdentityMatrix(&rotation);
#ifdef MW2_FLOAT_SCALARS
		rotation.m_rows[0][0] = block->m_xform.m_scaleX;
		rotation.m_rows[1][1] = block->m_xform.m_scaleY;
		rotation.m_rows[2][2] = block->m_xform.m_scaleZ;
#else
		rotation.m_rows[0][0] = block->m_xform.m_scaleX << 29;
		rotation.m_rows[1][1] = block->m_xform.m_scaleY << 29;
		rotation.m_rows[2][2] = block->m_xform.m_scaleZ << 29;
#endif
		BuildMatrix(&translate, 0, 0, 0, -block->m_centerX, -block->m_centerY, -block->m_centerZ);
		BuildMatrix(&scale, block->m_xform.m_angleX, block->m_xform.m_angleY, block->m_xform.m_angleZ, 0, 0, 0);
		MultiplyMatrix(&scale, &translate, matrix);
		BuildMatrix(&translate, 0, 0, 0, block->m_xform.m_x, block->m_xform.m_y, block->m_xform.m_z);
		MultiplyMatrix(&translate, matrix, matrix);
		BuildMatrix(&translate, 0, 0, 0, block->m_centerX, block->m_centerY, block->m_centerZ);
		MultiplyMatrix(&translate, matrix, matrix);
		parent = block;
		while (parent->m_parent != -1) {
			parent = &g_staticBlocks[parent->m_parent];
			MultiplyMatrix(&parent->m_matrix, matrix, matrix);
		}

		g_pendingXform = g_defaultXform;
		g_currentBlock = g_nextBlock;
		g_nextBlock++;
	}
}

// FUNCTION: MW2 0x1001fe41
// FUNCTION: MW2GBL 0x10049ea2
// FUNCTION: MW2PREMERCS 0x100557b1
// FUNCTION: MW2MATROX 0x100534fb
// FUNCTION: MW23DFX 0x10024e50
// FUNCTION: MW2ATI 0x10025070
// FUNCTION: MW2S3 0x100346e0
// FUNCTION: MW2POWERVR 0x100242e0
void HandleElseBlock(void)
{
}

// Closes the block BeginBlock opened last.
// FUNCTION: MW2 0x1001fe4c
// FUNCTION: MW2GBL 0x10049ead
// FUNCTION: MW2PREMERCS 0x100557bc
// FUNCTION: MW2MATROX 0x10053506
// FUNCTION: MW23DFX 0x10024e60
// FUNCTION: MW2ATI 0x10025080
// FUNCTION: MW2S3 0x100346f0
// FUNCTION: MW2POWERVR 0x100242f0
void EndBlock(struct BwdStream* p_stream)
{
	g_blockDepth--;
	if (g_blockDepth <= -1) {
		Error(0x22, NULL);
	}
	else {
		g_currentBlock = g_blockStack[g_blockDepth];
	}
}

// Sets the transform the next block opens with.
// The Matrox edition converts the stream's 16.16 values (FileXform).
// FUNCTION: MW2 0x1001fe8c
// FUNCTION: MW2GBL 0x10049eed
// FUNCTION: MW2PREMERCS 0x100557fc
// FUNCTION: MW2MATROX 0x10053546
// FUNCTION: MW23DFX 0x10024e90
// FUNCTION: MW2ATI 0x100250b0
// FUNCTION: MW2S3 0x10034720
// FUNCTION: MW2POWERVR 0x10024320
void ApplyBlockXform(FileXform p_xform)
{
#ifdef MW2_FLOAT_SCALARS
	g_pendingXform.m_scaleX = p_xform.m_scaleX;
	g_pendingXform.m_scaleY = p_xform.m_scaleY;
	g_pendingXform.m_scaleZ = p_xform.m_scaleZ;
	g_pendingXform.m_angleX = FIXED_TO_SCALAR(p_xform.m_angleX);
	g_pendingXform.m_angleY = FIXED_TO_SCALAR(p_xform.m_angleY);
	g_pendingXform.m_angleZ = FIXED_TO_SCALAR(p_xform.m_angleZ);
	g_pendingXform.m_x = p_xform.m_x;
	g_pendingXform.m_y = p_xform.m_y;
	g_pendingXform.m_z = p_xform.m_z;
#else
	g_pendingXform = p_xform;
#endif
}

// Transforms a point by the current block's matrix.
// FUNCTION: MW2 0x1001fea6
// FUNCTION: MW2GBL 0x10049f07
// FUNCTION: MW2PREMERCS 0x10055816
// FUNCTION: MW2MATROX 0x100535ed
// FUNCTION: MW23DFX 0x10024f20
// FUNCTION: MW2ATI 0x10025140
// FUNCTION: MW2S3 0x100347b0
// FUNCTION: MW2POWERVR 0x100243b0
void TransformBlockPoint(MechScalar* p_point)
{
	if (g_currentBlock != -1) {
		TransformPoint(&g_staticBlocks[g_currentBlock].m_matrix, p_point, p_point + 1, p_point + 2);
	}
}

// Resets a static object cache entry.
// FUNCTION: MW2 0x1001feef
// FUNCTION: MW2GBL 0x10049f50
// FUNCTION: MW2PREMERCS 0x1005585f
// FUNCTION: MW2MATROX 0x10053636
// FUNCTION: MW23DFX 0x10024f50
// FUNCTION: MW2ATI 0x10025170
// FUNCTION: MW2S3 0x100347e0
// FUNCTION: MW2POWERVR 0x100243e0
void ResetStaticObject(MechS32 p_index)
{
	StaticObject* entry;

	entry = &g_staticObjects[p_index];
	entry->m_resource = -1;
	entry->m_block = -1;
	entry->m_parent = -1;
	entry->m_flags = 0;
	entry->m_shapeKind = 0;
	entry->m_replacement = -1;
	entry->m_thing = -1;
	entry->m_shape = NULL;
	entry->m_object = NULL;
	entry->m_xform.m_scaleX = entry->m_xform.m_scaleY = entry->m_xform.m_scaleZ = 1;
	entry->m_xform.m_angleX = entry->m_xform.m_angleY = entry->m_xform.m_angleZ = 0;
	entry->m_xform.m_x = entry->m_xform.m_y = entry->m_xform.m_z = 0;
	entry->m_callback = NULL;
}

// FUNCTION: MW2 0x1001ffda
// FUNCTION: MW2GBL 0x1004a03b
// FUNCTION: MW2PREMERCS 0x1005594a
// FUNCTION: MW2MATROX 0x10053721
// FUNCTION: MW23DFX 0x10024fb0
// FUNCTION: MW2ATI 0x100251d0
// FUNCTION: MW2S3 0x10034840
// FUNCTION: MW2POWERVR 0x10024440
void ResetStaticCache(void)
{
	MechS32 i;

	for (i = 0; i < 0x402; i++) {
		ResetStaticObject(i);
	}

	g_staticObjectCount = 0;
	g_staticCacheReady = 1;
}

// FUNCTION: MW2 0x10020029
// FUNCTION: MW2GBL 0x1004a08a
// FUNCTION: MW2PREMERCS 0x10055999
// FUNCTION: MW2MATROX 0x10053770
// FUNCTION: MW23DFX 0x10024fe0
// FUNCTION: MW2ATI 0x10025200
// FUNCTION: MW2S3 0x10034870
// FUNCTION: MW2POWERVR 0x10024470
void FirstStaticCache(void)
{
	MechS32 i;
	StaticObject* entry;

	for (i = 0; i < g_staticObjectCount; i++) {
		entry = &g_staticObjects[i];
		LoadStaticObject(i, entry->m_block);
	}
}

// FUNCTION: MW2 0x10020080
// FUNCTION: MW2GBL 0x1004a0e1
// FUNCTION: MW2PREMERCS 0x100559f0
// FUNCTION: MW2MATROX 0x100537c7
// FUNCTION: MW23DFX 0x10025010
// FUNCTION: MW2ATI 0x10025230
// FUNCTION: MW2S3 0x100348a0
// FUNCTION: MW2POWERVR 0x100244a0
void AttachTaskToObj(MechS32 p_index, TimedCallbackFn p_fn, MechS32 p_period, MechChar* p_data)
{
	StaticObject* entry;

	entry = &g_staticObjects[p_index];
	CreateDetachedTask(&entry->m_callback, p_fn, p_period, p_data);
}

// Runs the timed callbacks of the cache entries.
// FUNCTION: MW2 0x100200bd
// FUNCTION: MW2GBL 0x1004a11e
// FUNCTION: MW2PREMERCS 0x10055a2d
// FUNCTION: MW2MATROX 0x10053804
// FUNCTION: MW23DFX 0x10025040
// FUNCTION: MW2ATI 0x10025260
// FUNCTION: MW2S3 0x100348d0
// FUNCTION: MW2POWERVR 0x100244d0
void RunStaticObjectTasks(void)
{
	MechS32 i;
	StaticObject* entry;

	for (i = 0; i < g_staticObjectCount; i++) {
		entry = &g_staticObjects[i];
		if (!(entry->m_flags & 0x800) && entry->m_callback) {
			RunTimedCallbacks(&entry->m_callback);
		}
	}
}

// The static object's timed callbacks: removes one, removes them all, or signals them all (-1)
// when the object is loaded again.
// FUNCTION: MW2 0x1002012a
// FUNCTION: MW2GBL 0x1004a18b
// FUNCTION: MW2PREMERCS 0x10055a9b
// FUNCTION: MW2MATROX 0x10053872
// FUNCTION: MW23DFX 0x10025080
void RemoveStaticObjectTask(MechS32 p_index, TimedCallback* p_callback)
{
	StaticObject* entry;

	entry = &g_staticObjects[p_index];
	RemoveTask(&entry->m_callback, p_callback);
}

// FUNCTION: MW2 0x1002015f
// FUNCTION: MW2GBL 0x1004a1c0
// FUNCTION: MW2PREMERCS 0x10055ad0
// FUNCTION: MW2MATROX 0x100538a7
// FUNCTION: MW23DFX 0x100250a0
// FUNCTION: MW2ATI 0x100252a0
// FUNCTION: MW2S3 0x10034910
// FUNCTION: MW2POWERVR 0x10024510
void RemoveStaticObjectTasks(MechS32 p_index)
{
	StaticObject* entry;

	entry = &g_staticObjects[p_index];
	RemoveAllTasks(&entry->m_callback);
}

// FUNCTION: MW2 0x10020190
// FUNCTION: MW2GBL 0x1004a1f1
// FUNCTION: MW2PREMERCS 0x10055b01
// FUNCTION: MW2MATROX 0x100538d8
// FUNCTION: MW23DFX 0x100250c0
// FUNCTION: MW2ATI 0x100252c0
// FUNCTION: MW2S3 0x10034930
// FUNCTION: MW2POWERVR 0x10024530
void SignalStaticObjectTasks(MechS32 p_index)
{
	StaticObject* entry;

	entry = &g_staticObjects[p_index];
	SignalAllTasks(&entry->m_callback);
}

// FUNCTION: MW2 0x100201c1
// FUNCTION: MW2GBL 0x1004a222
// FUNCTION: MW2PREMERCS 0x10055b32
// FUNCTION: MW2MATROX 0x10053909
// FUNCTION: MW23DFX 0x100250e0
void SetStaticObjectKind(MechS32 p_index, MechU32 p_kind)
{
	StaticObject* entry;

	entry = &g_staticObjects[p_index];
	entry->m_flags &= ~0xf000;
	entry->m_flags |= (p_kind << 12) & 0xf000;
}

// Links cache entry p_index to its game thing and to the entry that replaces it when the thing is
// destroyed (DestroyStaticObject), which stays unloaded (0x800) until then.
// FUNCTION: MW2 0x100201fe
// FUNCTION: MW2GBL 0x1004a25f
// FUNCTION: MW2PREMERCS 0x10055b6f
// FUNCTION: MW2MATROX 0x10053946
// FUNCTION: MW23DFX 0x10025110
// FUNCTION: MW2ATI 0x100252e0
// FUNCTION: MW2S3 0x10034950
// FUNCTION: MW2POWERVR 0x10024550
void LinkStaticObjectThing(MechS32 p_index, MechS32 p_replacement, MechS32 p_thing)
{
	StaticObject* replacement;
	StaticObject* entry;

	if (p_index < 0 || p_index >= g_staticObjectCount) {
		return;
	}

	entry = &g_staticObjects[p_index];
	entry->m_flags |= 0x400;
	entry->m_shapeKind |= 0x200;
	entry->m_replacement = (MechS16) p_replacement;
	entry->m_thing = (MechS16) p_thing;
	if (p_replacement > -1) {
		replacement = &g_staticObjects[p_replacement];
		replacement->m_flags |= 0x800;
		PropagateStaticObjectStates();
	}
}

// Destroys the game thing of cache entry p_index: marks both (0x200 and 0x800, 4), frees its shape
// and loads the entry that replaces it (m_replacement) where the old object was. Returns the
// replacement's index, or -1.
// FUNCTION: MW2 0x10020292
// FUNCTION: MW2GBL 0x1004a2f3
// FUNCTION: MW2PREMERCS 0x10055c03
// FUNCTION: MW2MATROX 0x100539da
// FUNCTION: MW23DFX 0x10025180
// FUNCTION: MW2ATI 0x10025350
// FUNCTION: MW2S3 0x100349c0
// FUNCTION: MW2POWERVR 0x100245c0
MechS32 DestroyStaticObject(MechS32 p_index)
{
	Matrix matrix;
	MechS32 replacement;
	struct SceneObject* obj;
	StaticObject* entry;
	Shape* shape;
	GameThing* thing;

	obj = NULL;
	entry = &g_staticObjects[p_index];
	if (entry->m_thing == -1) {
		return -1;
	}

	thing = &g_gameThings[entry->m_thing];
	entry->m_flags |= 0x200;
	entry->m_flags |= 0x800;
	thing->m_flags |= 4;
	thing->m_staticObject = -1;
	RemoveStaticObjectTasks(p_index);
	shape = entry->m_shape;
	if (shape) {
		obj = entry->m_object;
		if (obj) {
#ifdef MW2_STRUCT_COPY_MEMCPY
			memcpy(&matrix, GetObjWorldMatrix(obj), sizeof(Matrix));
#else
			matrix = *GetObjWorldMatrix(obj);
#endif
		}

		DestroyObjShape(shape);
		entry->m_shape = NULL;
		entry->m_object = NULL;
	}

	replacement = entry->m_replacement;
	if (replacement != -1) {
		entry = &g_staticObjects[replacement];
		entry->m_flags &= ~0x800;
		if (LoadStaticObject(replacement, entry->m_block)) {
			obj = entry->m_object;
			if (obj) {
				SetObjLocalMatrix(obj, &matrix);
			}

			SignalStaticObjectTasks(replacement);
			if (obj) {
				UpdateObjWorld(obj);
			}
		}
		else {
			entry->m_flags &= 0x800;
			replacement = -1;
		}
	}

	return replacement;
}

// Marks p_thing's cache entry (flag 0x200) and has DestroyStaticObject replace it. When the replacement's
// game thing has flag 0x8000, its object tree is handed to BlowOffObjTree and FreeStaticObjectTree.
// FUNCTION: MW2 0x10020429
// FUNCTION: MW2GBL 0x1004a48d
// FUNCTION: MW2PREMERCS 0x10055d9d
// FUNCTION: MW2MATROX 0x10053b71
// FUNCTION: MW23DFX 0x10025290
// FUNCTION: MW2ATI 0x10025460
// FUNCTION: MW2S3 0x10034ad0
// FUNCTION: MW2POWERVR 0x100246d0
void DestroyThingObject(GameThing* p_thing)
{
	MechS32 index;
	MechS32 current;
	GameThing* thing;
	StaticObject* entry;

	index = -1;
	entry = &g_staticObjects[p_thing->m_staticObject];
	entry->m_flags |= 0x200;
	current = p_thing->m_staticObject;
	if (current != -1) {
		index = DestroyStaticObject(current);
	}

	if (index != -1) {
		thing = &g_gameThings[g_staticObjects[index].m_thing];
		if (thing->m_flags & 0x8000) {
			BlowOffObjTree(g_staticObjects[index].m_object, DestroyObjTreeAndShapes, 0);
			FreeStaticObjectTree(index);
		}
	}

	PropagateStaticObjectStates();
}

// Propagates the parents' states to the cache entries hanging from them: a hidden parent (0x200)
// hides the entry (DestroyStaticObject); a parent flagged 0x800 flags the entry and unloads it
// (UnloadStaticObject), and an entry whose parent no longer is is loaded again (LoadStaticObject), its game
// thing's object marked when the thing has bit 0x8000.
// FUNCTION: MW2 0x100204e8
// FUNCTION: MW2GBL 0x1004a54c
// FUNCTION: MW2PREMERCS 0x10055e5c
// FUNCTION: MW2MATROX 0x10053c30
// FUNCTION: MW23DFX 0x10025310
// FUNCTION: MW2ATI 0x100254e0
// FUNCTION: MW2S3 0x10034b50
// FUNCTION: MW2POWERVR 0x10024750
void PropagateStaticObjectStates(void)
{
	GameThing* thing;
	MechS32 i;
	MechS32 index;
	StaticObject* entry;

	for (i = 0; i < g_staticObjectCount; i++) {
		entry = &g_staticObjects[i];
		if (entry->m_parent > -1) {
			if (g_staticObjects[entry->m_parent].m_flags & 0x200 && !(entry->m_flags & 0x200)) {
				g_staticObjectsChanged = 1;
				DestroyStaticObject(i);
			}

			if (g_staticObjects[entry->m_parent].m_flags & 0x800) {
				if (!(entry->m_flags & 0x800)) {
					g_staticObjectsChanged = 1;
					entry->m_flags |= 0x800;
					UnloadStaticObject(i);
				}
			}
			else if (entry->m_flags & 0x800 && !(entry->m_flags & 0x200)) {
				g_staticObjectsChanged = 1;
				entry->m_flags &= ~0x800;
				if (LoadStaticObject(i, entry->m_block)) {
					index = g_staticObjects[i].m_thing;
					if (index != -1) {
						thing = &g_gameThings[index];
						if (thing->m_flags & 0x8000) {
							BlowOffObjTree(g_staticObjects[i].m_object, DestroyObjTreeAndShapes, 0);
							FreeStaticObjectTree(i);
						}
					}
				}
				else {
					entry->m_flags &= 0x800;
				}
			}
		}
	}
}

// Returns whether every static object in use has a resource (the world loader's check).
// FUNCTION: MW2 0x10020684
// FUNCTION: MW2GBL 0x1004a6e8
// FUNCTION: MW2PREMERCS 0x10055ff9
// FUNCTION: MW2MATROX 0x10053dcd
// FUNCTION: MW23DFX 0x10025410
// FUNCTION: MW2ATI 0x100255e0
// FUNCTION: MW2S3 0x10034c50
// FUNCTION: MW2POWERVR 0x10024850
MechS32 AreStaticObjectsComplete(void)
{
	MechS32 i;
	MechS32 found;

	found = FALSE;
	for (i = 0; i < g_staticObjectCount && !found; i++) {
		if (g_staticObjects[i].m_resource == -1) {
			found = TRUE;
		}
	}

	if (found) {
		return FALSE;
	}
	else {
		return TRUE;
	}
}

#ifdef MW2_POWERVR
// powervr/a3d.c's: the renderer is open, and its conversions of a shape and of an object tree.
extern MechS32 g_a3dInitialized;
void FUN_10062160(struct Shape* p_shape, MechS32 p_material);
void FUN_10062af0(struct SceneObject* p_obj, MechS32 p_parent);
#endif

// Loads cache entry p_index's shape and places it: a shape-only entry (-2) in block p_block's
// frame, otherwise on its object. Returns TRUE while the shape is loaded, FALSE if it can't be or
// shouldn't be: a hidden entry (0x800), or a destroyed game thing's (without explosion chunks).
// FUNCTION: MW2 0x10020704
// FUNCTION: MW2GBL 0x1004a768
// FUNCTION: MW2PREMERCS 0x1005607a
// FUNCTION: MW2MATROX 0x10053e4e
// FUNCTION: MW23DFX 0x10025450
// FUNCTION: MW2ATI 0x10025620
// FUNCTION: MW2S3 0x10034c90
// FUNCTION: MW2POWERVR 0x10024890
MechS32 LoadStaticObject(MechS32 p_index, MechS32 p_block)
{
	MechS32 size;
	MechS32 offset;
	MechS32 thing;
	MechU8* data;
	struct SceneObject* parent;
	MechU32 kind;
	StaticObject* entry;
	Matrix matrix;

	size = 0;
	offset = 0;
	entry = &g_staticObjects[p_index];
	if (entry->m_flags & 0x800) {
		return FALSE;
	}

	if (entry->m_resource == -1) {
		return FALSE;
	}

	thing = entry->m_thing;
	if (thing != -1 && (g_gameThings[thing].m_flags & 0x8000) && (!g_explosionChunks || IsDebrisFull())) {
		return FALSE;
	}

	if (entry->m_shape && !(GetShapeState(entry->m_shape) & 0x400)) {
		return TRUE;
	}

	data = LoadCachedResource(g_mw2PrjHandle, entry->m_resource, g_resTagPoly, 0);
	if (data) {
		size = GetPrjResourceSize(g_mw2PrjHandle, g_resTagPoly, entry->m_resource);
	}
	else {
		return FALSE;
	}

	SetShapeScale(entry->m_xform.m_scaleX, entry->m_xform.m_scaleY, entry->m_xform.m_scaleZ);
	SetShapeFlags(entry->m_flags & 0x1ff);
	parent = NULL;
	if (entry->m_parent > -1) {
		parent = g_staticObjects[entry->m_parent].m_object;
	}

	if (entry->m_thing != -1) {
		g_shapeOwner.m_set = 1;
		g_shapeOwner.m_kind = 0x200;
		g_shapeOwner.m_id = entry->m_thing;
	}

	entry->m_shape = LoadShapes(data, &offset, size, parent);
	g_shapeOwner.m_set = 0;
	UnlockCachedResource(entry->m_resource, g_resTagPoly);
	if (!entry->m_shape) {
		return FALSE;
	}

	kind = (entry->m_flags & 0xf000) >> 12;
	if (entry->m_parent == -2) {
		MultiplyMatrix(&g_staticBlocks[p_block].m_matrix, &entry->m_matrix, &matrix);
		TransformShape(entry->m_shape, &matrix);
		entry->m_object = NULL;
		if (entry->m_flags & 0x400) {
			SetShapeKind(entry->m_shape, entry->m_shapeKind);
			SetShapeOwner(entry->m_shape, entry->m_thing);
		}
		else {
			SetShapeKind(entry->m_shape, entry->m_shapeKind);
			SetShapeOwner(entry->m_shape, p_index);
		}

		SetShapeCollisionType(entry->m_shape, kind);
		AddSceneShape(entry->m_shape);
	}
	else if (entry->m_object) {
		SetObjShape(entry->m_object, entry->m_shape);
		SetShapeObject(entry->m_shape, entry->m_object);
		AddSceneShape(entry->m_shape);
		if (entry->m_parent == -1) {
			MultiplyMatrix(&g_staticBlocks[p_block].m_matrix, &entry->m_matrix, &matrix);
			SetObjTransform(entry->m_object, &matrix);
			UpdateObj(entry->m_object);
		}
		else {
			SetObjRotation(
				entry->m_object,
				entry->m_xform.m_angleX,
				entry->m_xform.m_angleY,
				entry->m_xform.m_angleZ,
				0
			);
			SetObjPosition(entry->m_object, entry->m_xform.m_x, entry->m_xform.m_y, entry->m_xform.m_z);
			UpdateObj(entry->m_object);
		}

		if (entry->m_flags & 0x400) {
			SetObjTreeKind(entry->m_object, entry->m_shapeKind);
			SetObjTreeOwner(entry->m_object, entry->m_thing);
		}
		else {
			SetShapeKind(entry->m_shape, entry->m_shapeKind);
			SetShapeOwner(entry->m_shape, p_index);
		}

		SetObjTreeCollisionType(entry->m_object, kind);
	}
	else {
		return FALSE;
	}

	if (kind == 5) {
		BuildShapeQuadtree(entry->m_shape);
	}

#ifdef MW2_POWERVR
	// The PowerVR edition's hands the object's tree, or the shape, to its renderer once it is open.
	if (g_a3dInitialized) {
		if (entry->m_object) {
			FUN_10062af0(entry->m_object, -1);
		}
		else {
			FUN_10062160(entry->m_shape, -1);
		}
	}
#endif

	return TRUE;
}

// Frees a cache entry's shape.
// FUNCTION: MW2 0x10020b95
// FUNCTION: MW2GBL 0x1004abf9
// FUNCTION: MW2PREMERCS 0x1005650b
// FUNCTION: MW2MATROX 0x100542df
// FUNCTION: MW23DFX 0x10025730
// FUNCTION: MW2ATI 0x10025900
// FUNCTION: MW2S3 0x10034f70
// FUNCTION: MW2POWERVR 0x10024b90
void UnloadStaticObject(MechS32 p_index)
{
	StaticObject* entry;

	entry = &g_staticObjects[p_index];
	if (entry->m_shape) {
		DestroyObjShape(entry->m_shape);
		entry->m_shape = NULL;
	}
}

// FUNCTION: MW2 0x10020bdd
// FUNCTION: MW2GBL 0x1004ac41
// FUNCTION: MW2PREMERCS 0x10056553
// FUNCTION: MW2MATROX 0x10054327
// FUNCTION: MW23DFX 0x10025760
// FUNCTION: MW2ATI 0x10025930
// FUNCTION: MW2S3 0x10034fa0
// FUNCTION: MW2POWERVR 0x10024bc0
struct SceneObject* GetStaticSceneObject(MechS32 p_index)
{
	struct SceneObject* result;

	result = NULL;
	if (p_index < g_staticObjectCount && p_index >= 0) {
		result = g_staticObjects[p_index].m_object;
	}

	return result;
}

// FUNCTION: MW2 0x10020c26
// FUNCTION: MW2GBL 0x1004ac8a
// FUNCTION: MW2PREMERCS 0x1005659d
// FUNCTION: MW2MATROX 0x10054371
// FUNCTION: MW23DFX 0x10025780
// FUNCTION: MW2ATI 0x10025950
// FUNCTION: MW2S3 0x10034fc0
// FUNCTION: MW2POWERVR 0x10024be0
Shape* GetStaticObjectShape(MechS32 p_index)
{
	Shape* result;

	result = NULL;
	if (p_index < g_staticObjectCount && p_index >= 0) {
		result = g_staticObjects[p_index].m_shape;
	}

	return result;
}

// Returns a cache entry's position: its shape's, or its object's. A bad index (the test lets
// g_staticObjectCount itself through) or an empty entry gives 0, 0, 0.
// FUNCTION: MW2 0x10020c6f
// FUNCTION: MW2GBL 0x1004acd3
// FUNCTION: MW2PREMERCS 0x100565e6
// FUNCTION: MW2MATROX 0x100543ba
// FUNCTION: MW23DFX 0x100257a0
// FUNCTION: MW2ATI 0x10025970
// FUNCTION: MW2S3 0x10034fe0
// FUNCTION: MW2POWERVR 0x10024c00
void GetStaticObjectPosition(MechS32 p_index, MechScalar* p_x, MechScalar* p_y, MechScalar* p_z)
{
	struct SceneObject* obj;
	StaticObject* entry;
	Shape* shape;

	if (p_index > g_staticObjectCount || p_index < 0) {
		*p_x = *p_y = *p_z = 0;
	}
	else {
		entry = &g_staticObjects[p_index];
		shape = entry->m_shape;
		if (shape) {
			*p_x = shape->m_centerX;
			*p_y = shape->m_centerY;
			*p_z = shape->m_centerZ;
		}
		else {
			obj = entry->m_object;
			if (obj) {
				GetObjPosition(obj, p_x, p_y, p_z);
			}
			else {
				*p_x = *p_y = *p_z = 0;
			}
		}
	}
}

// Shows the static blocks' boxes (the "unitbox" model scaled to each), or frees them when they are
// shown. Returns whether any is shown.
// The scale is one vector: the 3Dfx edition keeps it in memory and pushes its members.
// FUNCTION: MW2 0x10020d51
// FUNCTION: MW2GBL 0x1004adb5
// FUNCTION: MW2PREMERCS 0x100566c9
// FUNCTION: MW2MATROX 0x1005449d
// FUNCTION: MW23DFX 0x10025840
MechS32 ToggleBlockBoxes(void)
{
	MechS32 result;
	MechS32 size;
	ResourceRef* ref;
	MechScalar dz;
	MechScalar dy;
	MechScalar dx;
	Vector3 scale;
	MechS32 offset;
	Shape* shape;
	StaticBlock* block;
	MechS32 i;
	ResourceRef local;
	Matrix matrix;
	FILE* file;
	MechU8* data;

	result = FALSE;
	if (!g_blockBoxesShown) {
		g_blockBoxesShown = TRUE;
		ref = &local;
		ref->m_id = -1;
		strncpy(ref->m_name, "unitbox", 12);
		ref->m_name[12] = '\0';
		data = LoadResourceByRef(ref, g_resTagPoly, g_resExtWtb, 1, &size, NULL);
		if (data) {
			for (i = 0; i < g_nextBlock; i++) {
				block = &g_staticBlocks[i];
				if (block->m_maxX == block->m_minX) {
					continue;
				}

				dx = block->m_maxX - block->m_minX;
				dy = block->m_maxY - block->m_minY;
				dz = block->m_maxZ - block->m_minZ;
#ifdef MW2_FLOAT_SCALARS
				dx = fabs(dx);
				dy = fabs(dy);
				dz = fabs(dz);
#else
				dx = abs(dx);
				dy = abs(dy);
				dz = abs(dz);
#endif
				scale.m_x = (dx + 9) / 10;
				scale.m_y = (dy + 9) / 10;
				scale.m_z = (dz + 9) / 10;
				SetShapeScale(scale.m_x, scale.m_y, scale.m_z);
				SetShapeFlags(0);
				offset = 0;
				g_blockBoxes[i] = LoadShapes(data, &offset, size, NULL);
				shape = g_blockBoxes[i];
				if (shape) {
					result = TRUE;
					SetShapeCollisionType(shape, 4);
					BuildMatrix(&matrix, 0, 0, 0, block->m_centerX, block->m_centerY, block->m_centerZ);
					MultiplyMatrix(&block->m_matrix, &matrix, &matrix);
					TransformShape(shape, &matrix);
					AddSceneShape(shape);
				}
			}

			if (ref->m_id == -1) {
				HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, data);
			}
			else {
				UnlockCachedResource(ref->m_id, g_resTagPoly);
			}
		}
		else {
			file = fopen("symlog.txt", "a");
			if (file) {
				fprintf(file, "Couldn't load ID=%s Type=%s\n", ref->m_name, g_resTagPoly);
			}

			fclose(file);
		}
	}
	else {
		g_blockBoxesShown = FALSE;
		result = TRUE;
		for (i = 0; i < g_nextBlock; i++) {
			if (g_blockBoxes[i]) {
				DestroyObjShape(g_blockBoxes[i]);
				g_blockBoxes[i] = NULL;
			}
		}
	}

	return result;
}

// Loads the "unitbox" model into every box of the tree p_root.
// FUNCTION: MW2 0x10021067
// FUNCTION: MW2GBL 0x1004b0cb
// FUNCTION: MW2PREMERCS 0x100569df
// FUNCTION: MW2MATROX 0x100547f6
// FUNCTION: MW23DFX 0x10025a90
void ShowQuadtreeBoxes(QuadtreeNode* p_root)
{
	MechS32 size;
	ResourceRef* ref;
	ResourceRef local;
	MechU8* data;
	FILE* file;

	ref = &local;
	ref->m_id = -1;
	strncpy(ref->m_name, "unitbox", 12);
	ref->m_name[12] = '\0';
	data = LoadResourceByRef(ref, g_resTagPoly, g_resExtWtb, 1, &size, NULL);
	if (data) {
		LoadQuadtreeBoxes(p_root, data, size);
		if (ref->m_id == -1) {
			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, data);
		}
		else {
			UnlockCachedResource(ref->m_id, g_resTagPoly);
		}
	}
	else {
		file = fopen("symlog.txt", "a");
		if (file) {
			fprintf(file, "Couldn't load ID=%s Type=%s\n", ref->m_name, g_resTagPoly);
		}

		fclose(file);
	}
}

// Loads model p_data scaled to the box of p_node at its center, then to its children's.
// The scale is one vector: the 3Dfx edition keeps it in memory and pushes its members.
// FUNCTION: MW2 0x1002116a
// FUNCTION: MW2GBL 0x1004b1ce
// FUNCTION: MW2PREMERCS 0x10056ae2
// FUNCTION: MW2MATROX 0x100548f9
// FUNCTION: MW23DFX 0x10025b70
void LoadQuadtreeBoxes(QuadtreeNode* p_node, MechU8* p_data, MechS32 p_size)
{
	MechS32 result;
	MechScalar dz;
	MechScalar dy;
	MechScalar dx;
	Vector3 scale;
	MechS32 offset;
	MechScalar x;
	Shape* shape;
	MechScalar z;
	MechS32 i;
	MechScalar y;
	Matrix matrix;

	result = FALSE;
	if (!p_node) {
		return;
	}

	dx = p_node->m_maxX - p_node->m_minX;
	dy = p_node->m_maxY - p_node->m_minY;
	dz = p_node->m_maxZ - p_node->m_minZ;
#ifdef MW2_FLOAT_SCALARS
	dx = fabs(dx);
	dy = fabs(dy);
	dz = fabs(dz);
#else
	dx = abs(dx);
	dy = abs(dy);
	dz = abs(dz);
#endif
	scale.m_x = (dx + 9) / 10;
	scale.m_y = (dy + 9) * 2 / 10;
	scale.m_z = (dz + 9) / 10;
	SetShapeScale(scale.m_x, scale.m_y, scale.m_z);
	SetShapeFlags(4);
	offset = 0;
	shape = LoadShapes(p_data, &offset, p_size, NULL);
	if (shape) {
		result = TRUE;
		SetShapeCollisionType(shape, 4);
		x = FIXED_SHR(p_node->m_maxX + p_node->m_minX, 1);
		y = FIXED_SHR(p_node->m_minY + p_node->m_maxY, 1);
		z = FIXED_SHR(p_node->m_maxZ + p_node->m_minZ, 1);
		BuildMatrix(&matrix, 0, 0, 0, x, y, z);
		TransformShape(shape, &matrix);
		AddSceneShape(shape);
	}

	for (i = 0; i < 4; i++) {
		LoadQuadtreeBoxes(p_node->m_children[i], p_data, p_size);
	}
}

// Frees cache entry p_index and, first, every entry hanging from it, zeroing its game thing.
// Returns whether p_index is an entry.
// FUNCTION: MW2 0x10021314
// FUNCTION: MW2GBL 0x1004b378
// FUNCTION: MW2PREMERCS 0x10056c8c
// FUNCTION: MW2MATROX 0x10054b2f
// FUNCTION: MW23DFX 0x10025ca0
// FUNCTION: MW2ATI 0x10025a10
// FUNCTION: MW2S3 0x10035080
// FUNCTION: MW2POWERVR 0x10024ca0
MechS32 FreeStaticObjectTree(MechU32 p_index)
{
	MechS32 result;
	MechU32 thing;
	MechS32 i;
	StaticObject* entry;

	result = FALSE;
	for (i = 0; i < g_staticObjectCount; i++) {
		if (g_staticObjects[i].m_parent == p_index) {
			FreeStaticObjectTree(i);
		}
	}

	if (p_index < 0x402) {
		entry = &g_staticObjects[p_index];
		thing = entry->m_thing;
		if (thing < 0xfe) {
			ZeroGameThing(thing);
		}

		ResetStaticObject(p_index);
		result = TRUE;
	}

	return result;
}

// Frees a scene object tree, and the shapes on it when the object has one.
// FUNCTION: MW2 0x100213cf
// FUNCTION: MW2GBL 0x1004b433
// FUNCTION: MW2PREMERCS 0x10056d48
// FUNCTION: MW2MATROX 0x10054beb
// FUNCTION: MW23DFX 0x10025d10
// FUNCTION: MW2ATI 0x10025a80
// FUNCTION: MW2S3 0x100350f0
// FUNCTION: MW2POWERVR 0x10024d10
void DestroyObjTreeAndShapes(struct SceneObject* p_obj)
{
	ShapeCallback callback;
	Shape* shape;

	callback = NULL;
	if (!p_obj) {
		return;
	}

	shape = GetObjShape(p_obj);
	if (shape) {
		callback = DestroyObjShape;
	}

	DestroyObjTree(p_obj, callback);
}

// FUNCTION: MW2 0x10021423
// FUNCTION: MW2GBL 0x1004b487
// FUNCTION: MW2PREMERCS 0x10056d9c
// FUNCTION: MW2MATROX 0x10054c3f
// FUNCTION: MW23DFX 0x10025d40
// FUNCTION: MW2ATI 0x10025ab0
// FUNCTION: MW2S3 0x10035120
// FUNCTION: MW2POWERVR 0x10024d40
MechS32 GetExplosionChunks(MechS32 p_arg)
{
	return g_explosionChunks;
}

// FUNCTION: MW2 0x10021438
// FUNCTION: MW2GBL 0x1004b49c
// FUNCTION: MW2PREMERCS 0x10056db1
// FUNCTION: MW2MATROX 0x10054c54
// FUNCTION: MW23DFX 0x10025d50
// FUNCTION: MW2ATI 0x10025ac0
// FUNCTION: MW2S3 0x10035130
// FUNCTION: MW2POWERVR 0x10024d50
void SetExplosionChunks(MechS32 p_arg, MechS32 p_explosionChunks)
{
	g_explosionChunks = p_explosionChunks;
	g_mw2SndCfgData->m_explosionChunks = p_explosionChunks;
}
