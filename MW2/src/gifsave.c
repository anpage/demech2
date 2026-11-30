#include "gifsave.h"

#include "types.h"

#include <stdio.h>
#include <stdlib.h>

// The screenshot GIF writer: Sverre H. Huseby's public-domain GIFSAVE, built with 32-bit
// words. GifCreate writes the header and the screen descriptor, GifSetColor fills the
// global color table, GifCompressImage writes an image LZW-compressed from a pixel
// callback, and GifClose writes the trailer.

// Reserved codes past the color codes: the clear code and the end-of-information code.
#define GIF_RESERVED_CODES 2

#define GIF_HASH_FREE 0xffff
#define GIF_NEXT_FIRST 0xffff

#define GIF_MAX_BITS 12
#define GIF_MAX_STRINGS (1 << GIF_MAX_BITS)

#define GIF_HASH_SIZE 9973
#define GIF_HASH_STEP 2039

#define GIF_HASH(p_index, p_lastByte) ((((p_lastByte) << 8) ^ (p_index)) % GIF_HASH_SIZE)

#pragma pack(push, 1)

// SIZE 0xb
typedef struct GifScreenDescriptor {
	MechU32 m_width;                   // 0x00
	MechU32 m_height;                  // 0x04
	MechU8 m_globalColorTableSize : 3; // 0x08
	MechU8 m_sortFlag : 1;             // 0x08
	MechU8 m_colorResolution : 3;      // 0x08
	MechU8 m_globalColorTableFlag : 1; // 0x08
	MechU8 m_backgroundColorIndex;     // 0x09
	MechU8 m_pixelAspectRatio;         // 0x0a
} GifScreenDescriptor;

// SIZE 0x12
typedef struct GifImageDescriptor {
	MechU8 m_separator;               // 0x00
	MechU32 m_left;                   // 0x01
	MechU32 m_top;                    // 0x05
	MechU32 m_width;                  // 0x09
	MechU32 m_height;                 // 0x0d
	MechU8 m_localColorTableSize : 3; // 0x11
	MechU8 m_reserved : 2;            // 0x11
	MechU8 m_sortFlag : 1;            // 0x11
	MechU8 m_interlaceFlag : 1;       // 0x11
	MechU8 m_localColorTableFlag : 1; // 0x11
} GifImageDescriptor;

#pragma pack(pop)

static MechS32 GifOpenFile(const MechChar* p_filename);
static MechS32 GifWrite(const void* p_buffer, MechU32 p_length);
static MechS32 BitsNeeded(MechU32 p_n);
static MechS32 WriteScreenDescriptor(GifScreenDescriptor* p_descriptor);
static MechS32 GifWriteByte(MechU8 p_byte);
static MechS32 GifWriteWord(MechU32 p_word);
static MechS32 LzwCompress(MechS32 p_codeSize, MechS32 (*p_inputByte)(void));
static void InitBitFile(void);
static MechS32 ResetOutBitFile(void);
static MechS32 WriteBits(MechS32 p_bits, MechS32 p_numBits);
static void FreeStringTable(void);
static MechS32 AllocStringTable(void);
static MechU32 AddCharString(MechU32 p_index, MechU8 p_byte);
static MechU32 FindCharString(MechU32 p_index, MechU8 p_byte);
static void ClearStringTable(MechS32 p_codeSize);
static MechS32 InputByte(void);
static MechS32 WriteImageDescriptor(GifImageDescriptor* p_descriptor);
static void GifCloseFile(void);

// The bit file: the current data sub-block and the bits left in its current byte.

// GLOBAL: MW2 0x100bf1b4
// GLOBAL: MW2GBL 0x100b8c44
// GLOBAL: MW2PREMERCS 0x100cc3e4
// GLOBAL: MW2MATROX 0x1012542c
// GLOBAL: MW23DFX 0x1007d71c
static FILE* g_outFile;

// GLOBAL: MW2 0x100bf0a0
// GLOBAL: MW2GBL 0x100b8b30
// GLOBAL: MW2PREMERCS 0x100cc2d0
// GLOBAL: MW2MATROX 0x10125318
// GLOBAL: MW23DFX 0x1007d608
static MechU8 g_gifBuffer[256];

// GLOBAL: MW2 0x100bf1b0
// GLOBAL: MW2GBL 0x100b8c40
// GLOBAL: MW2PREMERCS 0x100cc3e0
// GLOBAL: MW2MATROX 0x10125310
// GLOBAL: MW23DFX 0x1007d600
static MechS32 g_gifIndex;

// GLOBAL: MW2 0x100bf1b8
// GLOBAL: MW2GBL 0x100b8c48
// GLOBAL: MW2PREMERCS 0x100cc3e8
// GLOBAL: MW2MATROX 0x10125308
// GLOBAL: MW23DFX 0x1007d5f8
static MechS32 g_bitsLeft;

// The LZW string table: each string's last byte, its prefix string, and the hash table.

// GLOBAL: MW2 0x100b141c
// GLOBAL: MW2GBL 0x1009d740
// GLOBAL: MW2PREMERCS 0x100beac0
// GLOBAL: MW2MATROX 0x100bbe78
// GLOBAL: MW23DFX 0x10259410
// GLOBAL: MW2ATI 0x1018d720
// GLOBAL: MW2S3 0x100770b8
// GLOBAL: MW2POWERVR 0x101b8990
static MechU8* g_strChr = NULL;

// GLOBAL: MW2 0x100b1420
// GLOBAL: MW2GBL 0x1009d744
// GLOBAL: MW2PREMERCS 0x100beac4
// GLOBAL: MW2MATROX 0x100bbe7c
// GLOBAL: MW23DFX 0x10259414
// GLOBAL: MW2ATI 0x1018d724
// GLOBAL: MW2S3 0x100770bc
// GLOBAL: MW2POWERVR 0x101b8994
static MechU32* g_strNxt = NULL;

// GLOBAL: MW2 0x100b1424
// GLOBAL: MW2GBL 0x1009d748
// GLOBAL: MW2PREMERCS 0x100beac8
// GLOBAL: MW2MATROX 0x100bbe80
// GLOBAL: MW23DFX 0x10259418
// GLOBAL: MW2ATI 0x1018d728
// GLOBAL: MW2S3 0x100770c0
// GLOBAL: MW2POWERVR 0x101b8998
static MechU32* g_strHsh = NULL;

// GLOBAL: MW2 0x100bf1c0
// GLOBAL: MW2GBL 0x100b8c50
// GLOBAL: MW2PREMERCS 0x100cc3f0
// GLOBAL: MW2MATROX 0x10125420
// GLOBAL: MW23DFX 0x1007d710
static MechU32 g_numStrings;

// GLOBAL: MW2 0x100bf09c
// GLOBAL: MW2GBL 0x100b8b2c
// GLOBAL: MW2PREMERCS 0x100cc2cc
// GLOBAL: MW2MATROX 0x101252f4
// GLOBAL: MW23DFX 0x1007d5e4
static MechS32 g_bitsPrPrimColor;

// GLOBAL: MW2 0x100bf1bc
// GLOBAL: MW2GBL 0x100b8c4c
// GLOBAL: MW2PREMERCS 0x100cc3ec
// GLOBAL: MW2MATROX 0x1012530c
// GLOBAL: MW23DFX 0x1007d5fc
static MechS32 g_numColors;

// GLOBAL: MW2 0x100b1428
// GLOBAL: MW2GBL 0x1009d74c
// GLOBAL: MW2PREMERCS 0x100beacc
// GLOBAL: MW2MATROX 0x100bbe84
// GLOBAL: MW23DFX 0x1025941c
// GLOBAL: MW2ATI 0x1018d72c
// GLOBAL: MW2S3 0x100770c4
// GLOBAL: MW2POWERVR 0x101b899c
static MechU8* g_colorTable = NULL;

// GLOBAL: MW2 0x100bf08c
// GLOBAL: MW2GBL 0x100b8b1c
// GLOBAL: MW2PREMERCS 0x100cc2bc
// GLOBAL: MW2MATROX 0x101252fc
// GLOBAL: MW23DFX 0x1007d5ec
static MechU32 g_gifScreenHeight;

// GLOBAL: MW2 0x100bf088
// GLOBAL: MW2GBL 0x100b8b18
// GLOBAL: MW2PREMERCS 0x100cc2b8
// GLOBAL: MW2MATROX 0x10125300
// GLOBAL: MW23DFX 0x1007d5f0
static MechU32 g_gifScreenWidth;

// GLOBAL: MW2 0x100bf1a0
// GLOBAL: MW2GBL 0x100b8c30
// GLOBAL: MW2PREMERCS 0x100cc3d0
// GLOBAL: MW2MATROX 0x10125304
// GLOBAL: MW23DFX 0x1007d5f4
static MechU32 g_imageHeight;

// GLOBAL: MW2 0x100bf1ac
// GLOBAL: MW2GBL 0x100b8c3c
// GLOBAL: MW2PREMERCS 0x100cc3dc
// GLOBAL: MW2MATROX 0x10125424
// GLOBAL: MW23DFX 0x1007d714
static MechU32 g_imageWidth;

// GLOBAL: MW2 0x100bf1a8
// GLOBAL: MW2GBL 0x100b8c38
// GLOBAL: MW2PREMERCS 0x100cc3d8
// GLOBAL: MW2MATROX 0x101252f8
// GLOBAL: MW23DFX 0x1007d5e8
static MechU32 g_imageLeft;

// GLOBAL: MW2 0x100bf090
// GLOBAL: MW2GBL 0x100b8b20
// GLOBAL: MW2PREMERCS 0x100cc2c0
// GLOBAL: MW2MATROX 0x10125428
// GLOBAL: MW23DFX 0x1007d718
static MechU32 g_imageTop;

// GLOBAL: MW2 0x100bf098
// GLOBAL: MW2GBL 0x100b8b28
// GLOBAL: MW2PREMERCS 0x100cc2c8
// GLOBAL: MW2MATROX 0x10125418
// GLOBAL: MW23DFX 0x1007d708
static MechU32 g_relPixX;

// GLOBAL: MW2 0x100bf094
// GLOBAL: MW2GBL 0x100b8b24
// GLOBAL: MW2PREMERCS 0x100cc2c4
// GLOBAL: MW2MATROX 0x1012541c
// GLOBAL: MW23DFX 0x1007d70c
static MechU32 g_relPixY;

// GLOBAL: MW2 0x100bf1a4
// GLOBAL: MW2GBL 0x100b8c34
// GLOBAL: MW2PREMERCS 0x100cc3d4
// GLOBAL: MW2MATROX 0x101252f0
// GLOBAL: MW23DFX 0x1007d5e0
static MechS32 (*g_getPixel)(MechS32 p_x, MechS32 p_y);

// FUNCTION: MW2 0x10074920
// FUNCTION: MW2GBL 0x10010670
// FUNCTION: MW2PREMERCS 0x100730f0
// FUNCTION: MW2MATROX 0x10089dd0
MechS32 GifCreate(
	const MechChar* p_filename,
	MechU32 p_width,
	MechU32 p_height,
	MechU32 p_numColors,
	MechS32 p_colorRes
)
{
	MechS32 q;
	MechS32 tabSize;
	MechU8* bp;
	GifScreenDescriptor sd;

	g_numColors = p_numColors ? (1 << BitsNeeded(p_numColors)) : 0;
	g_bitsPrPrimColor = p_colorRes;
	g_gifScreenHeight = p_height;
	g_gifScreenWidth = p_width;

	if (GifOpenFile(p_filename) != c_gifOk) {
		return c_gifErrCreate;
	}

	if (GifWrite("GIF87a", 6) != c_gifOk) {
		return c_gifErrWrite;
	}

	sd.m_width = p_width;
	sd.m_height = p_height;
	if (g_numColors) {
		sd.m_globalColorTableSize = BitsNeeded(g_numColors) - 1;
		sd.m_globalColorTableFlag = 1;
	}
	else {
		sd.m_globalColorTableSize = 0;
		sd.m_globalColorTableFlag = 0;
	}
	sd.m_sortFlag = 0;
	sd.m_colorResolution = p_colorRes - 1;
	sd.m_backgroundColorIndex = 0;
	sd.m_pixelAspectRatio = 0;
	if (WriteScreenDescriptor(&sd) != c_gifOk) {
		return c_gifErrWrite;
	}

	if (g_colorTable) {
		free(g_colorTable);
		g_colorTable = NULL;
	}
	if (g_numColors) {
		tabSize = g_numColors * 3;
		if ((g_colorTable = (MechU8*) malloc(tabSize * sizeof(MechU8))) == NULL) {
			return c_gifOutOfMemory;
		}
		else {
			bp = g_colorTable;
			for (q = 0; q < tabSize; q++) {
				*bp++ = 0;
			}
		}
	}

	return c_gifOk;
}

// FUNCTION: MW2 0x10074ae9
// FUNCTION: MW2GBL 0x10010839
// FUNCTION: MW2PREMERCS 0x100732b9
// FUNCTION: MW2MATROX 0x10089f99
// FUNCTION: MW23DFX 0x1003ba80
static MechS32 GifOpenFile(const MechChar* p_filename)
{
	if ((g_outFile = fopen(p_filename, "wb")) == NULL) {
		return c_gifErrCreate;
	}

	return c_gifOk;
}

// FUNCTION: MW2 0x10074b28
// FUNCTION: MW2GBL 0x10010878
// FUNCTION: MW2PREMERCS 0x100732f8
// FUNCTION: MW2MATROX 0x10089fd8
// FUNCTION: MW23DFX 0x1003baa0
static MechS32 GifWrite(const void* p_buffer, MechU32 p_length)
{
	if (fwrite(p_buffer, sizeof(MechU8), p_length, g_outFile) < p_length) {
		return c_gifErrWrite;
	}

	return c_gifOk;
}

// FUNCTION: MW2 0x10074b65
// FUNCTION: MW2GBL 0x100108b5
// FUNCTION: MW2PREMERCS 0x10073335
// FUNCTION: MW2MATROX 0x1008a015
static MechS32 BitsNeeded(MechU32 p_n)
{
	MechS32 ret = 1;

	if (!p_n--) {
		return 0;
	}
	while (p_n >>= 1) {
		++ret;
	}

	return ret;
}

// FUNCTION: MW2 0x10074bb1
// FUNCTION: MW2GBL 0x10010901
// FUNCTION: MW2PREMERCS 0x10073381
// FUNCTION: MW2MATROX 0x1008a061
static MechS32 WriteScreenDescriptor(GifScreenDescriptor* p_descriptor)
{
	MechU8 tmp;

	if (GifWriteWord(p_descriptor->m_width) != c_gifOk) {
		return c_gifErrWrite;
	}
	if (GifWriteWord(p_descriptor->m_height) != c_gifOk) {
		return c_gifErrWrite;
	}
	tmp = (p_descriptor->m_globalColorTableFlag << 7) | (p_descriptor->m_colorResolution << 4) |
		  (p_descriptor->m_sortFlag << 3) | p_descriptor->m_globalColorTableSize;
	if (GifWriteByte(tmp) != c_gifOk) {
		return c_gifErrWrite;
	}
	if (GifWriteByte(p_descriptor->m_backgroundColorIndex) != c_gifOk) {
		return c_gifErrWrite;
	}
	if (GifWriteByte(p_descriptor->m_pixelAspectRatio) != c_gifOk) {
		return c_gifErrWrite;
	}

	return c_gifOk;
}

// FUNCTION: MW2 0x10074cba
// FUNCTION: MW2GBL 0x10010a0a
// FUNCTION: MW2PREMERCS 0x1007348a
// FUNCTION: MW2MATROX 0x1008a16a
// FUNCTION: MW23DFX 0x1003bac0
static MechS32 GifWriteByte(MechU8 p_byte)
{
	if (putc(p_byte, g_outFile) == EOF) {
		return c_gifErrWrite;
	}

	return c_gifOk;
}

// FUNCTION: MW2 0x10074cf3
// FUNCTION: MW2GBL 0x10010a43
// FUNCTION: MW2PREMERCS 0x100734c3
// FUNCTION: MW2MATROX 0x1008a1a3
// FUNCTION: MW23DFX 0x1003bb00
static MechS32 GifWriteWord(MechU32 p_word)
{
	if (putc(p_word & 0xff, g_outFile) == EOF) {
		return c_gifErrWrite;
	}
	if (putc(p_word >> 8, g_outFile) == EOF) {
		return c_gifErrWrite;
	}

	return c_gifOk;
}

// FUNCTION: MW2 0x10074d57
// FUNCTION: MW2GBL 0x10010aa7
// FUNCTION: MW2PREMERCS 0x10073527
// FUNCTION: MW2MATROX 0x1008a207
void GifSetColor(MechS32 p_colorNum, MechS32 p_red, MechS32 p_green, MechS32 p_blue)
{
	MechS32 maxColor;
	MechU8* p;

	maxColor = (1L << g_bitsPrPrimColor) - 1L;
	p = g_colorTable + p_colorNum * 3;
	*p++ = (MechU8) ((p_red * 255L) / maxColor);
	*p++ = (MechU8) ((p_green * 255L) / maxColor);
	*p++ = (MechU8) ((p_blue * 255L) / maxColor);
}

// FUNCTION: MW2 0x10074dc7
// FUNCTION: MW2GBL 0x10010b17
// FUNCTION: MW2PREMERCS 0x10073597
// FUNCTION: MW2MATROX 0x1008a277
MechS32 GifCompressImage(
	MechS32 p_left,
	MechS32 p_top,
	MechS32 p_width,
	MechS32 p_height,
	MechS32 (*p_getPixel)(MechS32 p_x, MechS32 p_y)
)
{
	MechS32 codeSize;
	MechS32 errCode;
	GifImageDescriptor id;

	if (p_width < 0) {
		p_width = g_gifScreenWidth;
		p_left = 0;
	}
	if (p_height < 0) {
		p_height = g_gifScreenHeight;
		p_top = 0;
	}
	if (p_left < 0) {
		p_left = 0;
	}
	if (p_top < 0) {
		p_top = 0;
	}

	if (g_numColors) {
		if (GifWrite(g_colorTable, g_numColors * 3) != c_gifOk) {
			return c_gifErrWrite;
		}
	}

	id.m_separator = ',';
	id.m_left = g_imageLeft = p_left;
	id.m_top = g_imageTop = p_top;
	id.m_width = g_imageWidth = p_width;
	id.m_height = g_imageHeight = p_height;
	id.m_localColorTableSize = 0;
	id.m_reserved = 0;
	id.m_sortFlag = 0;
	id.m_interlaceFlag = 0;
	id.m_localColorTableFlag = 0;
	if (WriteImageDescriptor(&id) != c_gifOk) {
		return c_gifErrWrite;
	}

	codeSize = BitsNeeded(g_numColors);
	if (codeSize == 1) {
		++codeSize;
	}
	if (GifWriteByte(codeSize) != c_gifOk) {
		return c_gifErrWrite;
	}

	g_relPixX = g_relPixY = 0;
	g_getPixel = p_getPixel;

	if ((errCode = LzwCompress(codeSize, InputByte)) != c_gifOk) {
		return errCode;
	}

	if (GifWriteByte(0) != c_gifOk) {
		return c_gifErrWrite;
	}

	return c_gifOk;
}

// FUNCTION: MW2 0x10074f76
// FUNCTION: MW2GBL 0x10010cc6
// FUNCTION: MW2PREMERCS 0x10073746
// FUNCTION: MW2MATROX 0x1008a426
static MechS32 LzwCompress(MechS32 p_codeSize, MechS32 (*p_inputByte)(void))
{
	MechS32 c;
	MechU32 index;
	MechS32 clearCode;
	MechS32 endOfInfo;
	MechS32 numBits;
	MechS32 limit;
	MechS32 errCode;
	MechU32 prefix = 0xffff;

	InitBitFile();

	clearCode = 1 << p_codeSize;
	endOfInfo = clearCode + 1;

	numBits = p_codeSize + 1;
	limit = (1 << numBits) - 1;

	if ((errCode = AllocStringTable()) != c_gifOk) {
		return errCode;
	}
	ClearStringTable(p_codeSize);

	WriteBits(clearCode, numBits);

	while ((c = p_inputByte()) != -1) {
		if ((index = FindCharString(prefix, c)) != 0xffff) {
			prefix = index;
		}
		else {
			WriteBits(prefix, numBits);
			if (AddCharString(prefix, c) > limit) {
				if (++numBits > GIF_MAX_BITS) {
					WriteBits(clearCode, numBits - 1);
					ClearStringTable(p_codeSize);
					numBits = p_codeSize + 1;
				}
				limit = (1 << numBits) - 1;
			}
			prefix = c;
		}
	}

	if (prefix != 0xffff) {
		WriteBits(prefix, numBits);
	}

	WriteBits(endOfInfo, numBits);

	ResetOutBitFile();

	FreeStringTable();

	return c_gifOk;
}

// FUNCTION: MW2 0x100750db
// FUNCTION: MW2GBL 0x10010e2b
// FUNCTION: MW2PREMERCS 0x100738ab
// FUNCTION: MW2MATROX 0x1008a58b
// FUNCTION: MW23DFX 0x1003bb90
static void InitBitFile(void)
{
	g_gifBuffer[g_gifIndex = 0] = 0;
	g_bitsLeft = 8;
}

// FUNCTION: MW2 0x10075106
// FUNCTION: MW2GBL 0x10010e56
// FUNCTION: MW2PREMERCS 0x100738d6
// FUNCTION: MW2MATROX 0x1008a5b6
// FUNCTION: MW23DFX 0x1003bbb0
static MechS32 ResetOutBitFile(void)
{
	MechU8 numBytes;

	numBytes = g_gifIndex + (g_bitsLeft == 8 ? 0 : 1);
	if (numBytes) {
		if (GifWriteByte(numBytes) != c_gifOk) {
			return -1;
		}
		if (GifWrite(g_gifBuffer, numBytes) != c_gifOk) {
			return -1;
		}
		g_gifBuffer[g_gifIndex = 0] = 0;
		g_bitsLeft = 8;
	}

	return 0;
}

// FUNCTION: MW2 0x100751a0
// FUNCTION: MW2GBL 0x10010ef0
// FUNCTION: MW2PREMERCS 0x10073970
// FUNCTION: MW2MATROX 0x1008a650
// FUNCTION: MW23DFX 0x1003bc10
static MechS32 WriteBits(MechS32 p_bits, MechS32 p_numBits)
{
	MechS32 bitsWritten = 0;
	MechU8 numBytes = 255;

	do {
		if ((g_gifIndex == 254 && !g_bitsLeft) || g_gifIndex > 254) {
			if (GifWriteByte(numBytes) != c_gifOk) {
				return -1;
			}
			if (GifWrite(g_gifBuffer, numBytes) != c_gifOk) {
				return -1;
			}
			g_gifBuffer[g_gifIndex = 0] = 0;
			g_bitsLeft = 8;
		}

		if (p_numBits <= g_bitsLeft) {
			g_gifBuffer[g_gifIndex] |= (p_bits & ((1 << p_numBits) - 1)) << (8 - g_bitsLeft);
			bitsWritten += p_numBits;
			g_bitsLeft -= p_numBits;
			p_numBits = 0;
		}
		else {
			g_gifBuffer[g_gifIndex] |= (p_bits & ((1 << g_bitsLeft) - 1)) << (8 - g_bitsLeft);
			bitsWritten += g_bitsLeft;
			p_bits >>= g_bitsLeft;
			p_numBits -= g_bitsLeft;
			g_gifBuffer[++g_gifIndex] = 0;
			g_bitsLeft = 8;
		}
	} while (p_numBits);

	return bitsWritten;
}

// FUNCTION: MW2 0x1007532b
// FUNCTION: MW2GBL 0x1001107b
// FUNCTION: MW2PREMERCS 0x10073afb
// FUNCTION: MW2MATROX 0x1008a7db
// FUNCTION: MW23DFX 0x1003bd30
static void FreeStringTable(void)
{
	if (g_strHsh) {
		free(g_strHsh);
		g_strHsh = NULL;
	}
	if (g_strNxt) {
		free(g_strNxt);
		g_strNxt = NULL;
	}
	if (g_strChr) {
		free(g_strChr);
		g_strChr = NULL;
	}
}

// FUNCTION: MW2 0x100753a5
// FUNCTION: MW2GBL 0x100110f5
// FUNCTION: MW2PREMERCS 0x10073b75
// FUNCTION: MW2MATROX 0x1008a855
// FUNCTION: MW23DFX 0x1003bd90
static MechS32 AllocStringTable(void)
{
	FreeStringTable();

	if ((g_strChr = (MechU8*) malloc(GIF_MAX_STRINGS * sizeof(MechU8))) == NULL) {
		FreeStringTable();
		return c_gifOutOfMemory;
	}
	if ((g_strNxt = (MechU32*) malloc(GIF_MAX_STRINGS * sizeof(MechU32))) == NULL) {
		FreeStringTable();
		return c_gifOutOfMemory;
	}
	if ((g_strHsh = (MechU32*) malloc(GIF_HASH_SIZE * sizeof(MechU32))) == NULL) {
		FreeStringTable();
		return c_gifOutOfMemory;
	}

	return c_gifOk;
}

// FUNCTION: MW2 0x10075446
// FUNCTION: MW2GBL 0x10011196
// FUNCTION: MW2PREMERCS 0x10073c16
// FUNCTION: MW2MATROX 0x1008a8f6
// FUNCTION: MW23DFX 0x1003be00
static MechU32 AddCharString(MechU32 p_index, MechU8 p_byte)
{
	MechU32 hshIdx;

	if (g_numStrings >= GIF_MAX_STRINGS) {
		return 0xffff;
	}

	hshIdx = GIF_HASH(p_index, p_byte);
	while (g_strHsh[hshIdx] != 0xffff) {
		hshIdx = (hshIdx + GIF_HASH_STEP) % GIF_HASH_SIZE;
	}

	g_strHsh[hshIdx] = g_numStrings;
	g_strChr[g_numStrings] = p_byte;
	g_strNxt[g_numStrings] = (p_index != 0xffff) ? p_index : GIF_NEXT_FIRST;

	return g_numStrings++;
}

// FUNCTION: MW2 0x10075523
// FUNCTION: MW2GBL 0x10011273
// FUNCTION: MW2PREMERCS 0x10073cf3
// FUNCTION: MW2MATROX 0x1008a9d3
// FUNCTION: MW23DFX 0x1003be90
static MechU32 FindCharString(MechU32 p_index, MechU8 p_byte)
{
	MechU32 hshIdx;
	MechU32 nxtIdx;

	if (p_index == 0xffff) {
		return p_byte;
	}

	hshIdx = GIF_HASH(p_index, p_byte);
	while ((nxtIdx = g_strHsh[hshIdx]) != 0xffff) {
		if (g_strNxt[nxtIdx] == p_index && g_strChr[nxtIdx] == p_byte) {
			return nxtIdx;
		}
		hshIdx = (hshIdx + GIF_HASH_STEP) % GIF_HASH_SIZE;
	}

	return 0xffff;
}

// FUNCTION: MW2 0x100755d6
// FUNCTION: MW2GBL 0x10011326
// FUNCTION: MW2PREMERCS 0x10073da6
// FUNCTION: MW2MATROX 0x1008aa86
// FUNCTION: MW23DFX 0x1003bf10
static void ClearStringTable(MechS32 p_codeSize)
{
	MechS32 q;
	MechS32 w;
	MechU32* wp;

	g_numStrings = 0;

	wp = g_strHsh;
	for (q = 0; q < GIF_HASH_SIZE; q++) {
		*wp++ = GIF_HASH_FREE;
	}

	w = (1 << p_codeSize) + GIF_RESERVED_CODES;
	for (q = 0; q < w; q++) {
		AddCharString(0xffff, q);
	}
}

// FUNCTION: MW2 0x10075665
// FUNCTION: MW2GBL 0x100113b5
// FUNCTION: MW2PREMERCS 0x10073e35
// FUNCTION: MW2MATROX 0x1008ab15
// FUNCTION: MW23DFX 0x1003c090
static MechS32 InputByte(void)
{
	MechS32 ret;

	if (g_relPixY >= g_imageHeight) {
		return -1;
	}

	ret = g_getPixel(g_imageLeft + g_relPixX, g_imageTop + g_relPixY);
	if (++g_relPixX >= g_imageWidth) {
		g_relPixX = 0;
		++g_relPixY;
	}

	return ret;
}

// FUNCTION: MW2 0x100756e1
// FUNCTION: MW2GBL 0x10011431
// FUNCTION: MW2PREMERCS 0x10073eb1
// FUNCTION: MW2MATROX 0x1008ab91
// FUNCTION: MW23DFX 0x1003c160
static MechS32 WriteImageDescriptor(GifImageDescriptor* p_descriptor)
{
	MechU8 tmp;

	if (GifWriteByte(p_descriptor->m_separator) != c_gifOk) {
		return c_gifErrWrite;
	}
	if (GifWriteWord(p_descriptor->m_left) != c_gifOk) {
		return c_gifErrWrite;
	}
	if (GifWriteWord(p_descriptor->m_top) != c_gifOk) {
		return c_gifErrWrite;
	}
	if (GifWriteWord(p_descriptor->m_width) != c_gifOk) {
		return c_gifErrWrite;
	}
	if (GifWriteWord(p_descriptor->m_height) != c_gifOk) {
		return c_gifErrWrite;
	}
	tmp = (p_descriptor->m_localColorTableFlag << 7) | (p_descriptor->m_interlaceFlag << 6) |
		  (p_descriptor->m_sortFlag << 5) | (p_descriptor->m_reserved << 3) | p_descriptor->m_localColorTableSize;
	if (GifWriteByte(tmp) != c_gifOk) {
		return c_gifErrWrite;
	}

	return c_gifOk;
}

// FUNCTION: MW2 0x10075823
// FUNCTION: MW2GBL 0x10011573
// FUNCTION: MW2PREMERCS 0x10073ff3
// FUNCTION: MW2MATROX 0x1008acd3
// FUNCTION: MW23DFX 0x1003c500
MechS32 GifClose(void)
{
	GifImageDescriptor id;

	id.m_separator = ';';
	if (WriteImageDescriptor(&id) != c_gifOk) {
		return c_gifErrWrite;
	}

	GifCloseFile();

	if (g_colorTable) {
		free(g_colorTable);
		g_colorTable = NULL;
	}

	return c_gifOk;
}

// FUNCTION: MW2 0x10075884
// FUNCTION: MW2GBL 0x100115d4
// FUNCTION: MW2PREMERCS 0x10074054
// FUNCTION: MW2MATROX 0x1008ad34
static void GifCloseFile(void)
{
	fclose(g_outFile);
}
