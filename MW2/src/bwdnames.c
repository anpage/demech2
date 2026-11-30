#include "bwdnames.h"

#include "bwdname.h"
#include "bwdnamenode.h"
#include "decomp.h"
#include "error.h"
#include "loadres.h"
#include "simmain.h"
#include "types.h"

#include <string.h>
#include <windows.h>

DECOMP_SIZE_ASSERT(BwdName, 0x10)
DECOMP_SIZE_ASSERT(BwdNameNode, 0xf)

// The list of BWD names AddBwdName adds to.
// GLOBAL: MW2 0x100a9470
// GLOBAL: MW2GBL 0x1009d968
// GLOBAL: MW2PREMERCS 0x100bf0c4
// GLOBAL: MW2MATROX 0x100a6224
// GLOBAL: MW23DFX 0x10259c8c
// GLOBAL: MW2ATI 0x1018df8c
// GLOBAL: MW2S3 0x10062208
// GLOBAL: MW2POWERVR 0x101b9254
BwdNameNode* g_bwdNames = NULL;

// GLOBAL: MW2 0x100a9474
// GLOBAL: MW2S3 0x1006220c
undefined4 g_unk0x100a9474 = 0;

// GLOBAL: MW2 0x100e9694
// GLOBAL: MW2GBL 0x1015de40
// GLOBAL: MW2PREMERCS 0x10156dac
// GLOBAL: MW2MATROX 0x101d4a90
// GLOBAL: MW23DFX 0x1015984c
// GLOBAL: MW2ATI 0x1008d840
// GLOBAL: MW2S3 0x1015e7dc
// GLOBAL: MW2POWERVR 0x10083e20
BwdNameNode* g_bwdNamesTail;

// Appends a copy of a BWD name to the list.
// FUNCTION: MW2 0x10058560
// FUNCTION: MW2GBL 0x100117b0
// FUNCTION: MW2PREMERCS 0x10078f60
// FUNCTION: MW2MATROX 0x1002ddf0
// FUNCTION: MW23DFX 0x1003f7e0
// FUNCTION: MW2ATI 0x1003d540
// FUNCTION: MW2S3 0x1000f4e0
// FUNCTION: MW2POWERVR 0x100383a0
MechS32 AddBwdName(BwdName* p_name)
{
	MechS32 result;
	BwdNameNode* node;

	result = 0;
	node = MemAlloc(sizeof(BwdNameNode));
	if (node != NULL) {
		node->m_next = NULL;
		node->m_id = p_name->m_id;
		strncpy(node->m_name, p_name->m_name, 8);
		node->m_name[8] = '\0';

		if (g_bwdNames == NULL) {
			g_bwdNames = node;
		}
		else {
			g_bwdNamesTail->m_next = node;
		}

		g_bwdNamesTail = node;
		result = 1;
	}
	else {
		Error(0x42, NULL);
	}

	return result;
}

// Finds a BWD name in the list: by name for a named entry (-1 or -2), by number otherwise.
// FUNCTION: MW2 0x1005860e
// FUNCTION: MW2GBL 0x1001185e
// FUNCTION: MW2PREMERCS 0x1007900e
// FUNCTION: MW2MATROX 0x1002de9e
// FUNCTION: MW23DFX 0x1003f850
// FUNCTION: MW2ATI 0x1003d5b0
// FUNCTION: MW2S3 0x1000f550
// FUNCTION: MW2POWERVR 0x10038410
MechS16* FindBwdName(BwdName* p_name)
{
	BwdNameNode* node;
	MechS16* found;

	node = g_bwdNames;
	found = NULL;
	while (node != NULL && found == NULL) {
		if (node->m_id == -2 || node->m_id == -1) {
			if (strcmp(node->m_name, p_name->m_name) == 0) {
				found = &node->m_id;
			}
		}
		else if (node->m_id == p_name->m_id) {
			found = &node->m_id;
		}

		node = node->m_next;
	}

	return found;
}

// FUNCTION: MW2 0x100586ec
// FUNCTION: MW2GBL 0x1001190e
// FUNCTION: MW2PREMERCS 0x100790be
// FUNCTION: MW2MATROX 0x1002df7c
// FUNCTION: MW23DFX 0x1003f8c0
// FUNCTION: MW2ATI 0x1003d620
// FUNCTION: MW2S3 0x1000f5c0
// FUNCTION: MW2POWERVR 0x10038480
void FreeBwdNames(void)
{
	BwdNameNode* node;
	BwdNameNode* next;

	next = g_bwdNames;
	while (next != NULL) {
		node = next;
		next = next->m_next;
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, node);
	}

	g_bwdNames = NULL;
	g_bwdNamesTail = NULL;
}
