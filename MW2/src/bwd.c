#include "bwd.h"

#include "bwdkeywords.h"
#include "bwdstreamkey.h"
#include "config.h"
#include "decomp.h"
#include "error.h"
#include "loadres.h"
#include "mw2prj.h"
#include "overlay.h"
#include "resourcename.h"
#include "simmain.h"
#include "types.h"

#include <io.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

DECOMP_SIZE_ASSERT(BwdNode, 0x08)
DECOMP_SIZE_ASSERT(BwdHeader, 0x0c)
DECOMP_SIZE_ASSERT(BwdStream, 0x1f)

// A word every edition has here, which nothing refers to.
// GLOBAL: MW2 0x100a5be4
// GLOBAL: MW2GBL 0x100af648
// GLOBAL: MW2PREMERCS 0x100bf2e8
// GLOBAL: MW2MATROX 0x100a5990
// GLOBAL: MW23DFX 0x10259ea0
// GLOBAL: MW2ATI 0x1018e198
// GLOBAL: MW2S3 0x100661d8
// GLOBAL: MW2POWERVR 0x101b9480
undefined4 g_unk0x100a5be4 = 0;

// GLOBAL: MW2 0x100a5be8
// GLOBAL: MW2GBL 0x100af64c
// GLOBAL: MW2PREMERCS 0x100bf2ec
// GLOBAL: MW2MATROX 0x100a5994
// GLOBAL: MW23DFX 0x10259ea4
// GLOBAL: MW2ATI 0x1018e19c
// GLOBAL: MW2S3 0x100661dc
// GLOBAL: MW2POWERVR 0x101b9484
undefined4 g_unk0x100a5be8 = 0;

// Set by a command-line switch: OpenBwdStream reads every stream from a file, even one with a
// resource id.
// GLOBAL: MW2 0x100a5bec
// GLOBAL: MW2GBL 0x100af650
// GLOBAL: MW2PREMERCS 0x100bf2f0
// GLOBAL: MW2MATROX 0x100a5998
// GLOBAL: MW23DFX 0x10259ea8
// GLOBAL: MW2ATI 0x1018e1a0
// GLOBAL: MW2S3 0x100661e0
// GLOBAL: MW2POWERVR 0x101b9488
MechS32 g_streamsFromFiles = 0;

// Set by a command-line switch: OpenBwdStream logs each stream it opens to mw2debug.txt.
// GLOBAL: MW2 0x100a5bf0
// GLOBAL: MW2GBL 0x100af654
// GLOBAL: MW2PREMERCS 0x100bf2f4
// GLOBAL: MW2MATROX 0x100a599c
// GLOBAL: MW23DFX 0x10259eac
// GLOBAL: MW2ATI 0x1018e1a4
// GLOBAL: MW2S3 0x100661e4
// GLOBAL: MW2POWERVR 0x101b948c
MechS32 g_logStreams = 0;

// Only LogKeywordName's dead first store takes its address. 28 bytes in 1.1 and in the Matrox
// edition, each with other globals after it.
// GLOBAL: MW2 0x10109c40
// GLOBAL: MW2GBL 0x100e9890
// GLOBAL: MW2PREMERCS 0x10156d90
// GLOBAL: MW2MATROX 0x101d6830
MechChar g_keywordNameBuffer[28];

// Opens the BWD stream p_key names into p_stream: from a file when the key has no resource id
// (a name without an extension gets ".BWD"), or always with g_streamsFromFiles, and otherwise, or
// when there is no such file, from the resource file. Returns p_stream, or NULL.
// FUNCTION: MW2 0x1003fb00
// FUNCTION: MW2GBL 0x10044190
// FUNCTION: MW2PREMERCS 0x1007ae30
// FUNCTION: MW2MATROX 0x10029ef0
// FUNCTION: MW23DFX 0x10040c60
// FUNCTION: MW2ATI 0x1003e810
// FUNCTION: MW2S3 0x100277d0
// FUNCTION: MW2POWERVR 0x10039570
BwdStream* OpenBwdStream(BwdStreamKey* p_key, BwdStream* p_stream)
{
	MechChar line[256];
	MechS32 size;
	BwdStream* result;
	MechS32 file;
	MechChar* dot;
	BwdHeader* header;
	MechS32 id;
	void* data;

	result = NULL;
	data = NULL;
	id = p_key->m_id;
	strncpy(p_stream->m_name, p_key->m_name, 8);
	p_stream->m_name[8] = '\0';
	if (g_logStreams) {
		if (p_key->m_name[0]) {
			sprintf(line, "\n%s: ", p_key->m_name);
		}
		else {
			sprintf(line, "\nPrj file ID# %d: ", p_key->m_id);
		}

		LogDebugLine(line);
	}

	if (id != -2 && id == -1) {
		id = FindResourceIdByName(0xe, p_key->m_name);
		if (id == -1) {
			Error(0x3d, "%s ID %d", p_key->m_name, p_key->m_id, 0);
		}
	}

	if (id == -2 || id == -1 || g_streamsFromFiles) {
		p_stream->m_fromResource = 0;
		p_stream->m_id = -1;
		dot = strchr(p_key->m_name, '.');
		if (!dot) {
			strcat(p_key->m_name, ".");
			strcat(p_key->m_name, g_bwdExtension);
		}

		file = LoadFile(BuildGamePath(p_key->m_name), &size, &data, NULL);
		if (file != -1) {
			_close(file);
		}
		else {
			if (!g_streamsFromFiles) {
				Error(0x29, "%s ID %d", p_key->m_name, p_key->m_id, 0);
			}

			data = NULL;
		}
	}

	if (!data && id != -1) {
		p_stream->m_fromResource = 1;
		p_stream->m_id = id;
		data = LoadCachedResource(g_mw2PrjHandle, id, g_resTagBwd, 1);
		if (!data) {
			Error(0x2a, "%s ID %d", p_key->m_name, p_key->m_id, 0);
		}
	}

	if (data) {
		header = data;
		if (header->m_type.m_code == g_bwdTypeCodes[0].m_code) {
			p_stream->m_size = header->m_size;
			p_stream->m_maxNodeSize = header->m_maxNodeSize;
			p_stream->m_data = data;
			p_stream->m_current = data;
			result = p_stream;
		}
		else {
			Error(0x2b, "%s ID %d", p_key->m_name, p_key->m_id, 0);
		}
	}

	return result;
}

// Steps p_stream to its next node and returns it, or NULL at the end of the stream or on a node
// of a bad size.
// FUNCTION: MW2 0x1003fdfb
// FUNCTION: MW2GBL 0x10044464
// FUNCTION: MW2PREMERCS 0x1007b104
// FUNCTION: MW2MATROX 0x1002a1eb
// FUNCTION: MW23DFX 0x10040eb0
// FUNCTION: MW2ATI 0x1003ea60
// FUNCTION: MW2S3 0x10027a20
// FUNCTION: MW2POWERVR 0x100397c0
BwdNode* GetNextNode(BwdStream* p_stream)
{
	BwdNode* next;
	MechS32 size;
	BwdNode* result;

	result = NULL;
	if (p_stream->m_current->m_type.m_code == g_bwdTypeCodes[0].m_code) {
		size = sizeof(BwdHeader);
	}
	else {
		size = p_stream->m_current->m_size;
	}

	next = (BwdNode*) ((MechU8*) p_stream->m_current + size);
	if ((MechU8*) next - (MechU8*) p_stream->m_data < p_stream->m_size) {
		if (next->m_size <= p_stream->m_maxNodeSize && next->m_size >= sizeof(BwdNode)) {
			p_stream->m_current = next;
			result = next;
		}
		else {
			Error(0x2c, "%s ID %d", p_stream->m_name, p_stream->m_id, 0);
		}
	}

	return result;
}

// Frees a stream's data, or releases its resource.
// FUNCTION: MW2 0x1003feb8
// FUNCTION: MW2GBL 0x10044521
// FUNCTION: MW2PREMERCS 0x1007b1c1
// FUNCTION: MW2MATROX 0x1002a2a8
// FUNCTION: MW23DFX 0x10040f20
// FUNCTION: MW2ATI 0x1003ead0
// FUNCTION: MW2S3 0x10027a90
// FUNCTION: MW2POWERVR 0x10039830
void UnloadResource(BwdStream* p_stream)
{
	if (p_stream) {
		if (p_stream->m_fromResource == 0) {
			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, p_stream->m_data);
		}
		else {
			FreeCachedResource(p_stream->m_id, g_resTagBwd);
		}
	}
}

// Returns the name of the keyword with tag p_code, or "unknown".
// FUNCTION: MW2 0x1003ff09
// FUNCTION: MW2GBL 0x10044572
// FUNCTION: MW2PREMERCS 0x1007b212
// FUNCTION: MW2MATROX 0x1002a2f9
// FUNCTION: MW23DFX 0x10040f60
// FUNCTION: MW2ATI 0x1003eb10
// FUNCTION: MW2S3 0x10027ad0
// FUNCTION: MW2POWERVR 0x10039870
MechChar* GetKeywordName(BwdTag p_code)
{
	MechS32 i;

	for (i = 0; i < BWD_TYPE_CODE_COUNT; i++) {
		if (g_bwdTypeCodes[i].m_code == p_code.m_code) {
			break;
		}
	}

	if (i < BWD_TYPE_CODE_COUNT) {
		// The early Mercenaries build reads a name past the table's end for its campaign records.
		return g_bwdKeywordNames[i];
	}
	else {
		return "unknown";
	}
}

// Appends a line to mw2debug.txt and shows it on screen.
// FUNCTION: MW2 0x1003ff75
// FUNCTION: MW2GBL 0x100445de
// FUNCTION: MW2PREMERCS 0x1007b27e
// FUNCTION: MW2MATROX 0x1002a365
// FUNCTION: MW23DFX 0x10040fa0
// FUNCTION: MW2ATI 0x1003eb50
// FUNCTION: MW2S3 0x10027b10
// FUNCTION: MW2POWERVR 0x100398b0
void LogDebugLine(MechChar* p_text)
{
	FILE* file;

	file = fopen("mw2debug.txt", "a");
	if (file) {
		fprintf(file, "%s", p_text);
	}
	fclose(file);
	MonoPrint(p_text);
}

// Logs a keyword's name with LogDebugLine.
// FUNCTION: MW2 0x1003ffcf
// FUNCTION: MW2GBL 0x10044638
// FUNCTION: MW2PREMERCS 0x1007b2d8
// FUNCTION: MW2MATROX 0x1002a3bf
// FUNCTION: MW23DFX 0x10040fe0
// FUNCTION: MW2ATI 0x1003eb90
// FUNCTION: MW2S3 0x10027b50
// FUNCTION: MW2POWERVR 0x100398f0
void LogKeywordName(BwdTag p_code)
{
	MechChar line[256];
	MechChar* name;

	name = g_keywordNameBuffer;
	name = GetKeywordName(p_code);
	sprintf(line, "%s, ", name);
	LogDebugLine(line);
}
