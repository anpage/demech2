#include "prjfile.h"

#include "decomp.h"
#include "types.h"

#include <io.h>
#include <string.h>

// PROJ resource files: a header listing resource types, each with an index of resources by ID.
// One file can be open at a time. Memory comes from the allocator SetPrjAllocator installs.

DECOMP_SIZE_ASSERT(PrjType, 0x18)
DECOMP_SIZE_ASSERT(PrjIndexEntry, 0x08)
DECOMP_SIZE_ASSERT(PrjTypeSlot, 0x08)
DECOMP_SIZE_ASSERT(PrjFile, 0x14a)

// GLOBAL: MW2 0x100ae734
// GLOBAL: MW2GBL 0x100b59a0
// GLOBAL: MW2PREMERCS 0x100bf024
// GLOBAL: MW2MATROX 0x100a4580
// GLOBAL: MW23DFX 0x102598fc
// GLOBAL: MW2ATI 0x1018dbfc
// GLOBAL: MW2S3 0x1006626c
// GLOBAL: MW2POWERVR 0x101b8e98
PrjAllocFn g_prjAlloc = NULL;

// GLOBAL: MW2 0x100ae738
// GLOBAL: MW2GBL 0x100b59a4
// GLOBAL: MW2PREMERCS 0x100bf028
// GLOBAL: MW2MATROX 0x100a4584
// GLOBAL: MW23DFX 0x10259900
// GLOBAL: MW2ATI 0x1018dc00
// GLOBAL: MW2S3 0x10066270
// GLOBAL: MW2POWERVR 0x101b8e9c
PrjFreeFn g_prjFree = NULL;

// GLOBAL: MW2 0x100c3120
// GLOBAL: MW2GBL 0x100bc950
// GLOBAL: MW2PREMERCS 0x101571b0
// GLOBAL: MW2MATROX 0x102157d0
// GLOBAL: MW23DFX 0x10159c50
// GLOBAL: MW2ATI 0x1008dc50
// GLOBAL: MW2S3 0x100abd30
// GLOBAL: MW2POWERVR 0x10084230
PrjFile g_prjFiles[1];

// FUNCTION: MW2 0x10071ad0
// FUNCTION: MW2GBL 0x1006b780
// FUNCTION: MW2PREMERCS 0x10075170
// FUNCTION: MW2MATROX 0x1000c110
// FUNCTION: MW23DFX 0x1003d090
// FUNCTION: MW2ATI 0x1003b050
// FUNCTION: MW2S3 0x10027b90
// FUNCTION: MW2POWERVR 0x10035eb0
void SetPrjAllocator(PrjAllocFn p_alloc, PrjFreeFn p_free)
{
	g_prjAlloc = p_alloc;
	g_prjFree = p_free;
}

// FUNCTION: MW2 0x10071aeb
// FUNCTION: MW2GBL 0x1006b79b
// FUNCTION: MW2PREMERCS 0x1007518b
// FUNCTION: MW2MATROX 0x1000c12b
// FUNCTION: MW23DFX 0x1003d0a0
// FUNCTION: MW2ATI 0x1003b060
// FUNCTION: MW2S3 0x10027ba0
// FUNCTION: MW2POWERVR 0x10035ec0
void* PrjAlloc(MechU32 p_size)
{
	return g_prjAlloc(p_size);
}

// FUNCTION: MW2 0x10071b08
// FUNCTION: MW2GBL 0x1006b7b8
// FUNCTION: MW2PREMERCS 0x100751a8
// FUNCTION: MW2MATROX 0x1000c148
// FUNCTION: MW23DFX 0x1003d0b0
// FUNCTION: MW2ATI 0x1003b070
// FUNCTION: MW2S3 0x10027bb0
// FUNCTION: MW2POWERVR 0x10035ed0
void PrjFreeBlock(void* p_block)
{
	g_prjFree(p_block);
}

// Writes in chunks of at most 16K. Returns p_length, or -1 on a short write.
// FUNCTION: MW2 0x10071b20
// FUNCTION: MW2GBL 0x1006b7d0
// FUNCTION: MW2PREMERCS 0x100751c0
// FUNCTION: MW2MATROX 0x1000c160
// FUNCTION: MW23DFX 0x1003d0c0
MechS32 WritePrjBytes(MechS32 p_fd, void* p_buffer, MechU32 p_length)
{
	MechU32 chunk;
	MechU32 left;
	MechU8* buffer;

	left = p_length;
	buffer = p_buffer;
	while (left > 0) {
		chunk = left < 0x4000 ? left : 0x4000;

		if (_write(p_fd, buffer, chunk) != chunk) {
			return -1;
		}

		left -= chunk;
		buffer += chunk;
	}

	return p_length;
}

// Reads in chunks of at most 16K. Returns p_length, or -1 on a short read.
// FUNCTION: MW2 0x10071b9e
// FUNCTION: MW2GBL 0x1006b84e
// FUNCTION: MW2PREMERCS 0x1007523e
// FUNCTION: MW2MATROX 0x1000c1de
// FUNCTION: MW23DFX 0x1003d110
// FUNCTION: MW2ATI 0x1003b080
// FUNCTION: MW2S3 0x10027bc0
// FUNCTION: MW2POWERVR 0x10035ee0
MechS32 ReadPrjBytes(MechS32 p_fd, void* p_buffer, MechU32 p_length)
{
	MechU32 chunk;
	MechU32 left;
	MechU8* buffer;

	left = p_length;
	buffer = p_buffer;
	while (left > 0) {
		chunk = left < 0x4000 ? left : 0x4000;

		if (_read(p_fd, buffer, chunk) != chunk) {
			return -1;
		}

		left -= chunk;
		buffer += chunk;
	}

	return p_length;
}

// Opens a PROJ file (p_mode 0: read-only, 2: read-write, which rejects a file marked 0xfe).
// Returns its slot, -1 on failure or -2 for a rejected file.
// FUNCTION: MW2 0x10071c1c
// FUNCTION: MW2GBL 0x1006b8cc
// FUNCTION: MW2PREMERCS 0x100752bc
// FUNCTION: MW2MATROX 0x1000c25c
// FUNCTION: MW23DFX 0x1003d160
// FUNCTION: MW2ATI 0x1003b0d0
// FUNCTION: MW2S3 0x10027c10
// FUNCTION: MW2POWERVR 0x10035f30
MechS32 OpenPrjFile(const MechChar* p_name, MechChar p_mode)
{
	MechChar tag[12];
	MechS32 fd;
	MechU32 size;
	MechU16 slot;
	PrjHeader* header;

	for (slot = 0; slot < 1 && g_prjFiles[slot].m_open; slot++) {
	}

	if (slot >= 1) {
		return -1;
	}

	if (p_mode == 2) {
		fd = _open(p_name, 0x8002);
		if (fd == -1) {
			return -1;
		}
		else {
			_read(fd, tag, 12);
			if (_strnicmp(tag, "PROJ", 4)) {
				return -1;
			}

			if ((MechU8) tag[8] == 0xfe) {
				_close(fd);
				return -2;
			}
		}
	}
	else if (p_mode == 0) {
		fd = _open(p_name, 0x8000);
		if (fd == -1) {
			return -1;
		}
		else {
			_read(fd, tag, 12);
			if (_strnicmp(tag, "PROJ", 4)) {
				return -1;
			}
		}
	}
	else {
		return -1;
	}

	_lseek(fd, 0x10, 0);
	if (ReadPrjBytes(fd, &size, 4) != 4) {
		return -1;
	}

	size += 8;
	header = PrjAlloc(size);
	if (!header) {
		return -1;
	}

	_lseek(fd, 0xc, 0);
	if (ReadPrjBytes(fd, header, size) != size) {
		PrjFreeBlock(header);
		return -1;
	}

	g_prjFiles[slot].m_fd = fd;
	g_prjFiles[slot].m_header = header;
	g_prjFiles[slot].m_open = TRUE;
	_strnset(g_prjFiles[slot].m_name, 0, 0x20);
	strncpy(g_prjFiles[slot].m_name, p_name, 0x20);
	return slot;
}

// FUNCTION: MW2 0x10071f09
// FUNCTION: MW2GBL 0x1006bbb9
// FUNCTION: MW2PREMERCS 0x100755a9
// FUNCTION: MW2MATROX 0x1000c549
// FUNCTION: MW23DFX 0x1003d370
// FUNCTION: MW2ATI 0x1003b2e0
// FUNCTION: MW2S3 0x10027e20
// FUNCTION: MW2POWERVR 0x10036140
MechS32 ClosePrjFile(MechS32 p_file)
{
	MechU16 i;

	PrjFreeBlock(g_prjFiles[p_file].m_header);
	g_prjFiles[p_file].m_header = NULL;
	for (i = 0; i < 32; i++) {
		if (g_prjFiles[p_file].m_types[i].m_index) {
			PrjFreeBlock(g_prjFiles[p_file].m_types[i].m_index);
			g_prjFiles[p_file].m_types[i].m_index = NULL;
		}

		if (g_prjFiles[p_file].m_types[i].m_unk0x04) {
			PrjFreeBlock(g_prjFiles[p_file].m_types[i].m_unk0x04);
			g_prjFiles[p_file].m_types[i].m_unk0x04 = NULL;
		}
	}

	g_prjFiles[p_file].m_open = FALSE;
	_strnset(g_prjFiles[p_file].m_name, 0, 0x20);
	return _close(g_prjFiles[p_file].m_fd);
}

// Returns the type's index in the header, or 0xffff.
// FUNCTION: MW2 0x100720b7
// FUNCTION: MW2GBL 0x1006bd67
// FUNCTION: MW2PREMERCS 0x10075757
// FUNCTION: MW2MATROX 0x1000c6f7
// FUNCTION: MW23DFX 0x1003d410
// FUNCTION: MW2ATI 0x1003b380
// FUNCTION: MW2S3 0x10027ec0
// FUNCTION: MW2POWERVR 0x100361e0
MechU16 FindPrjType(MechS32 p_file, const MechChar* p_type)
{
	MechS8 found;
	MechU16 count;
	PrjType* types;
	MechU16 i;

	found = FALSE;
	count = g_prjFiles[p_file].m_header->m_typeCount;
	types = g_prjFiles[p_file].m_header->m_types;
	i = 0;
	while ((count > i) & !found) {
		if (strncmp(types[i].m_tag, p_type, 4) == 0) {
			found = TRUE;
		}
		else {
			i++;
		}
	}

	if (found) {
		return i;
	}
	else {
		return 0xffff;
	}
}

// Loads every type's index.
// FUNCTION: MW2 0x1007218f
// FUNCTION: MW2GBL 0x1006be3f
// FUNCTION: MW2PREMERCS 0x1007582f
// FUNCTION: MW2MATROX 0x1000c7cf
// FUNCTION: MW23DFX 0x1003d4a0
// FUNCTION: MW2ATI 0x1003b410
// FUNCTION: MW2S3 0x10027f50
// FUNCTION: MW2POWERVR 0x10036270
MechS32 LoadPrjIndexes(MechS32 p_file)
{
	PrjType* types;
	MechU16 count;
	PrjIndex* index;
	MechU16 i;
	MechU32 size;

	count = g_prjFiles[p_file].m_header->m_typeCount;
	types = g_prjFiles[p_file].m_header->m_types;
	for (i = 0; i < count; i++) {
		if (types[i].m_indexOffset) {
			size = types[i].m_indexSize;
			index = PrjAlloc(size);
			if (!index) {
				return -1;
			}

			_lseek(g_prjFiles[p_file].m_fd, types[i].m_indexOffset, 0);
			if (ReadPrjBytes(g_prjFiles[p_file].m_fd, index, size) != size) {
				PrjFreeBlock(index);
				return -1;
			}

			g_prjFiles[p_file].m_types[i].m_index = index;
		}
	}

	return 0;
}

// FUNCTION: MW2 0x100722f5
// FUNCTION: MW2GBL 0x1006bfa5
// FUNCTION: MW2PREMERCS 0x10075995
// FUNCTION: MW2MATROX 0x1000c935
// FUNCTION: MW23DFX 0x1003d580
// FUNCTION: MW2ATI 0x1003b4f0
// FUNCTION: MW2S3 0x10028030
// FUNCTION: MW2POWERVR 0x10036350
MechS32 GetPrjResourceSize(MechS32 p_file, const MechChar* p_type, MechU16 p_id)
{
	PrjIndexEntry* entries;
	MechS32 size;
	PrjType* types;
	MechS16 type;
	MechU16 id;

	if (!p_id) {
		return -1;
	}

	type = FindPrjType(p_file, p_type);
	if (type >= 0) {
		if (!g_prjFiles[p_file].m_types[type].m_index && LoadPrjIndexes(p_file) == -1) {
			return -1;
		}

		id = p_id;
		entries = g_prjFiles[p_file].m_types[type].m_index->m_entries;
		types = g_prjFiles[p_file].m_header->m_types;
		size = entries[id].m_end - types[type].m_indexBase;
		return size > 0 ? size : 0;
	}
	else {
		return -1;
	}
}

// Seeks the file to a resource, and returns its offset and size. The type test never fails (a
// 16-bit index compared with -1).
// FUNCTION: MW2 0x10072405
// FUNCTION: MW2GBL 0x1006c0b5
// FUNCTION: MW2PREMERCS 0x10075aa5
// FUNCTION: MW2MATROX 0x1000ca45
// FUNCTION: MW23DFX 0x1003d620
MechS32 SeekPrjResource(MechS32 p_file, const MechChar* p_type, MechU16 p_id, MechS32* p_offset, MechS32* p_size)
{
	PrjIndexEntry* entries;
	PrjType* types;
	MechS32 offset;
	MechU16 type;

	type = FindPrjType(p_file, p_type);
	if (type == -1) {
		return -1;
	}

	if (!g_prjFiles[p_file].m_types[type].m_index && LoadPrjIndexes(p_file) == -1) {
		return -1;
	}

	entries = g_prjFiles[p_file].m_types[type].m_index->m_entries;
	types = g_prjFiles[p_file].m_header->m_types;
	offset = types[type].m_indexBase + entries[p_id].m_offset;
	if (p_offset) {
		*p_offset = offset;
	}

	if (p_size) {
		*p_size = entries[p_id].m_end - types[type].m_indexBase;
	}

	_lseek(g_prjFiles[p_file].m_fd, offset, 0);
	return 0;
}

// FUNCTION: MW2 0x10072560
// FUNCTION: MW2GBL 0x1006c210
// FUNCTION: MW2PREMERCS 0x10075c00
// FUNCTION: MW2MATROX 0x1000cba0
// FUNCTION: MW23DFX 0x1003d6e0
MechS32 ReadPrjAt(void* p_buffer, MechS32 p_file, MechS32 p_offset, MechU32 p_length)
{
	p_file = g_prjFiles[p_file].m_fd;
	_lseek(p_file, p_offset, 0);
	return ReadPrjBytes(p_file, p_buffer, p_length);
}

// FUNCTION: MW2 0x100725ae
// FUNCTION: MW2GBL 0x1006c25e
// FUNCTION: MW2PREMERCS 0x10075c4e
// FUNCTION: MW2MATROX 0x1000cbee
// FUNCTION: MW23DFX 0x1003d720
// FUNCTION: MW2ATI 0x1003b590
// FUNCTION: MW2S3 0x100280d0
// FUNCTION: MW2POWERVR 0x100363f0
MechS32 ReadPrjResource(MechS32 p_file, const MechChar* p_type, MechU16 p_id, void* p_buffer)
{
	PrjIndexEntry* entries;
	PrjType* types;
	MechS32 offset;
	MechS16 type;
	MechU32 size;
	MechU16 id;

	type = FindPrjType(p_file, p_type);
	if (type != -1) {
		if (!g_prjFiles[p_file].m_types[type].m_index && LoadPrjIndexes(p_file) == -1) {
			return -1;
		}

		id = p_id;
		entries = g_prjFiles[p_file].m_types[type].m_index->m_entries;
		types = g_prjFiles[p_file].m_header->m_types;
		offset = types[type].m_indexBase + entries[id].m_offset;
		size = entries[id].m_end - types[type].m_indexBase;
		if (_lseek(g_prjFiles[p_file].m_fd, offset, 0) == -1) {
			return -1;
		}

		if (ReadPrjBytes(g_prjFiles[p_file].m_fd, p_buffer, size) != size) {
			return -1;
		}
		else {
			return 0;
		}
	}
	else {
		return -1;
	}
}

// Returns a resource's offset in the file, and the file's descriptor.
// FUNCTION: MW2 0x10072734
// FUNCTION: MW2GBL 0x1006c3e4
// FUNCTION: MW2PREMERCS 0x10075dd4
// FUNCTION: MW2MATROX 0x1000cd74
// FUNCTION: MW23DFX 0x1003d7f0
MechS32 GetPrjResourceOffset(MechS32 p_file, const MechChar* p_type, MechU16 p_id, MechS32* p_fd)
{
	PrjIndexEntry* entries;
	PrjType* types;
	MechS32 offset;
	MechS16 type;
	MechU16 id;

	type = FindPrjType(p_file, p_type);
	if (type != -1) {
		if (!g_prjFiles[p_file].m_types[type].m_index && LoadPrjIndexes(p_file) == -1) {
			return 0;
		}

		id = p_id;
		entries = g_prjFiles[p_file].m_types[type].m_index->m_entries;
		types = g_prjFiles[p_file].m_header->m_types;
		offset = types[type].m_indexBase + entries[id].m_offset;
		*p_fd = g_prjFiles[p_file].m_fd;
		return offset;
	}
	else {
		return 0;
	}
}
