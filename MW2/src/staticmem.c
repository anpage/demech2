#include "staticmem.h"

#include "bwd.h"
#include "decomp.h"
#include "error.h"
#include "loadres.h"
#include "mw2log.h"
#include "poolsizes.h"
#include "simmain.h"
#include "types.h"

#include <stdlib.h>
#include <windows.h>

DECOMP_SIZE_ASSERT(StaticPool, 0x14)
DECOMP_SIZE_ASSERT(StaticPoolGroup, 0x0c)

// GLOBAL: MW2 0x100a6ddc
// GLOBAL: MW2GBL 0x100a4520
// GLOBAL: MW2PREMERCS 0x100b3618
// GLOBAL: MW2MATROX 0x100b1450
// GLOBAL: MW23DFX 0x1024d7c4
// GLOBAL: MW2ATI 0x10181b44
// GLOBAL: MW2S3 0x1006a280
// GLOBAL: MW2POWERVR 0x101acbd4
MechS32 g_staticPoolGroupCount = 0;

// GLOBAL: MW2 0x100a6de0
// GLOBAL: MW2GBL 0x100a4524
// GLOBAL: MW2PREMERCS 0x100b361c
// GLOBAL: MW2MATROX 0x100b1454
// GLOBAL: MW23DFX 0x1024d7c8
// GLOBAL: MW2ATI 0x10181b48
// GLOBAL: MW2S3 0x1006a284
// GLOBAL: MW2POWERVR 0x101acbd8
MechS32 g_staticPoolCount = 0;

// GLOBAL: MW2 0x100be5e0
// GLOBAL: MW2GBL 0x100b9180
// GLOBAL: MW2PREMERCS 0x100cb0d8
// GLOBAL: MW2MATROX 0x101249b8
// GLOBAL: MW23DFX 0x1007c678
// GLOBAL: MW2ATI 0x10071678
// GLOBAL: MW2S3 0x1007cb70
// GLOBAL: MW2POWERVR 0x1006f6c0
static StaticPoolGroup g_staticPoolGroups[5];

// GLOBAL: MW2 0x100be620
// GLOBAL: MW2GBL 0x100b91c0
// GLOBAL: MW2PREMERCS 0x100cb118
// GLOBAL: MW2MATROX 0x10124738
// GLOBAL: MW23DFX 0x1007c3f8
// GLOBAL: MW2ATI 0x100713f8
// GLOBAL: MW2S3 0x1007cbb0
// GLOBAL: MW2POWERVR 0x1006f440
static StaticPool g_staticPools[32];

void ResetStaticPools(void);
MechS32 ParseStaticPoolConfig(char* p_mission);
int __cdecl CompareStaticPools(const void* p_a, const void* p_b);
MechS32 AddStaticPoolType(MechS32 p_size, BwdTag p_tag);

// Reads the mission's pool sizes, places the pools in groups of up to 0xffdc bytes, largest
// first, and allocates the groups. Returns whether it could read the sizes.
// FUNCTION: MW2 0x100498b0
// FUNCTION: MW2GBL 0x1002ccc0
// FUNCTION: MW2PREMERCS 0x10053c60
// FUNCTION: MW2MATROX 0x10078f20
// FUNCTION: MW23DFX 0x10023bb0
// FUNCTION: MW2ATI 0x10023e70
// FUNCTION: MW2S3 0x1002d9f0
// FUNCTION: MW2POWERVR 0x100230f0
MechS32 InitStaticMem(char* p_mission)
{
	MechS32 i;
	MechS32 j;
	StaticPoolGroup* group;
	MechS32 best;
	StaticPool* pool;

	g_staticPoolGroupCount = 0;
	g_staticPoolCount = 0;
	ResetStaticPools();
	if (!ParseStaticPoolConfig(p_mission)) {
		Error(0x44, NULL);
		return 0;
	}

	qsort(g_staticPools, g_staticPoolCount, sizeof(StaticPool), CompareStaticPools);
	for (i = 0; i < g_staticPoolCount; i++) {
		pool = &g_staticPools[i];
		best = -1;
		for (j = 0; j < g_staticPoolGroupCount; j++) {
			if (g_staticPoolGroups[j].m_free >= pool->m_size) {
				if (best < 0) {
					best = j;
				}
				else if (g_staticPoolGroups[j].m_free < g_staticPoolGroups[best].m_free) {
					best = j;
				}
			}
		}

		if (best == -1) {
			if (g_staticPoolGroupCount >= 5) {
				Error(0x44, NULL);
			}

			group = &g_staticPoolGroups[g_staticPoolGroupCount];
			best = g_staticPoolGroupCount++;
			group->m_block = NULL;
			group->m_free = 0xffdc;
			group->m_size = group->m_free;
		}
		else {
			group = &g_staticPoolGroups[best];
		}

		pool->m_offset = group->m_size - group->m_free;
		pool->m_group = best;
		pool->m_used = 0;
		group->m_free -= pool->m_size;
	}

	for (i = 0; i < g_staticPoolGroupCount; i++) {
		group = &g_staticPoolGroups[i];
		group->m_size -= group->m_free;
		group->m_free = group->m_size;
		group->m_block = MemAlloc(group->m_size);
		if (group->m_block == NULL) {
			Error(0x45, NULL);
		}
	}

	return 1;
}

// Takes a block from the pool of a tag, logging the call to mw2.log.
// FUNCTION: MW2 0x10049afb
// FUNCTION: MW2GBL 0x1002cf08
// FUNCTION: MW2PREMERCS 0x10053ea9
// FUNCTION: MW2MATROX 0x1007916a
// FUNCTION: MW23DFX 0x10023d40
// FUNCTION: MW2ATI 0x10024000
// FUNCTION: MW2S3 0x1002db80
// FUNCTION: MW2POWERVR 0x10023280
void* StaticPoolAlloc(MechU32 p_size, BwdTag p_tag)
{
	MechS32 i;
	StaticPool* pool;
	void* block;
	StaticPoolGroup* group;

	block = NULL;
	for (i = 0; i < g_staticPoolCount && g_staticPools[i].m_tag.m_code != p_tag.m_code; i++) {
	}

	if (g_staticPoolCount == i) {
		Error(0x46, NULL);
		WriteToMw2Log(" ");
		WriteToMw2Log(GetKeywordName(p_tag));
		return NULL;
	}

	pool = &g_staticPools[i];
	WriteToMw2Log("\nstatic_malloc called ");
	WriteToMw2Log(GetKeywordName(p_tag));
	if (pool->m_size - pool->m_used >= (MechS32) p_size) {
		group = &g_staticPoolGroups[pool->m_group];
		block = group->m_size - group->m_free + group->m_block;
		group->m_free = group->m_free - p_size;
		pool->m_used = pool->m_used + p_size;
	}
	else {
		Error(0x47, NULL);
		WriteToMw2Log(" ");
		WriteToMw2Log(GetKeywordName(p_tag));
	}

	return block;
}

// Frees the groups' blocks.
// FUNCTION: MW2 0x10049c55
// FUNCTION: MW2GBL 0x1002d062
// FUNCTION: MW2PREMERCS 0x10054003
// FUNCTION: MW2MATROX 0x100792c2
// FUNCTION: MW23DFX 0x10023e40
void FreeStaticMem(void)
{
	MechS32 i;

	for (i = 0; i < g_staticPoolGroupCount; i++) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_staticPoolGroups[i].m_block);
		g_staticPoolGroups[i].m_block = NULL;
	}

	g_staticPoolGroupCount = 0;
	g_staticPoolCount = 0;
}

// Orders pools by size, largest first (for qsort).
// FUNCTION: MW2 0x10049cc7
// FUNCTION: MW2GBL 0x1002d0d3
// FUNCTION: MW2PREMERCS 0x10054075
// FUNCTION: MW2MATROX 0x10079334
// FUNCTION: MW23DFX 0x10023e90
// FUNCTION: MW2ATI 0x10024100
// FUNCTION: MW2S3 0x1002dc80
// FUNCTION: MW2POWERVR 0x10023380
int __cdecl CompareStaticPools(const void* p_a, const void* p_b)
{
	StaticPool* a;
	MechS32 difference;
	StaticPool* b;

	a = (StaticPool*) p_a;
	b = (StaticPool*) p_b;
	difference = b->m_size - a->m_size;
	if (difference < 0) {
		return -1;
	}

	if (difference > 0) {
		return 1;
	}

	return 0;
}

// FUNCTION: MW2 0x10049d1f
// FUNCTION: MW2GBL 0x1002d12b
// FUNCTION: MW2PREMERCS 0x100540cd
// FUNCTION: MW2MATROX 0x1007938c
// FUNCTION: MW23DFX 0x10023ec0
// FUNCTION: MW2ATI 0x10024130
// FUNCTION: MW2S3 0x1002dcb0
// FUNCTION: MW2POWERVR 0x100233b0
void ResetStaticPools(void)
{
}

// Adds the pool sizes of the mission's static memory table (seven tag and size pairs).
// Returns whether the mission has the table.
// FUNCTION: MW2 0x10049d2a
// FUNCTION: MW2GBL 0x1002d136
// FUNCTION: MW2PREMERCS 0x100540d8
// FUNCTION: MW2MATROX 0x10079397
// FUNCTION: MW23DFX 0x10023ed0
// FUNCTION: MW2ATI 0x10024140
// FUNCTION: MW2S3 0x1002dcc0
// FUNCTION: MW2POWERVR 0x100233c0
MechS32 ParseStaticPoolConfig(char* p_mission)
{
	StaticPoolSize* entry;
	MechS32 i;
	MechS32 result;

	result = 1;
	entry = ReadStaticMemoryTable(p_mission);
	if (entry != NULL) {
		for (i = 0; i < 7; i++) {
			AddStaticPoolType(entry->m_size, entry->m_tag);
			entry++;
		}
	}
	else {
		result = 0;
	}

	return result;
}

// Adds room for a tag, making its pool on first use. Returns whether the pool still fits in a
// group.
// FUNCTION: MW2 0x10049da3
// FUNCTION: MW2GBL 0x1002d1af
// FUNCTION: MW2PREMERCS 0x10054151
// FUNCTION: MW2MATROX 0x10079410
// FUNCTION: MW23DFX 0x10023f10
// FUNCTION: MW2ATI 0x10024180
// FUNCTION: MW2S3 0x1002dd00
// FUNCTION: MW2POWERVR 0x10023400
MechS32 AddStaticPoolType(MechS32 p_size, BwdTag p_tag)
{
	StaticPool* pool;
	MechS32 i;

	for (i = 0; i < g_staticPoolCount && g_staticPools[i].m_tag.m_code != p_tag.m_code; i++) {
	}

	pool = &g_staticPools[i];
	if (i == g_staticPoolCount) {
		pool->m_tag = p_tag;
		pool->m_size = 0;
		g_staticPoolCount++;
		if (g_staticPoolCount > 32) {
			Error(0x44, NULL);
		}
	}

	pool->m_size += p_size;
	if (pool->m_size > 0xffdc) {
		return FALSE;
	}

	return TRUE;
}

// The Matrox edition ends this object with the cockpit panels, which 1.1 has in config.c's.
#ifdef MW2_MATROX
#include "cockpitpanels.c"
#endif
