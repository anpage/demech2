#include "gdi.h"

#include "brightness.h"
#include "debugprint.h"
#include "decomp.h"
#include "displaybackend.h"
#include "drawbitmapinfo.h"
#include "palettecolor.h"
#include "refreshmode.h"
#include "simmain.h"
#include "types.h"
#include "window.h"

#include <string.h>
#include <windows.h>

// The GDI display back end and its refresh mode. Unlike the shell's, the simulator's draws into a
// heap buffer and hands it to the window with SetDIBitsToDevice; GdiUpdateDibSection, the shell's
// DIB section path, is left over and unreferenced. The DIB's color table holds palette indices
// (DIB_PAL_COLORS) into a logical palette realized in the window DC.

MechS32 GdiBegin(WINDOW* p_buffer, MechS32 p_width, MechS32 p_height);
MechS32 GdiEnd(void);
MechS32 GdiUpdateDibSection(void);
MechS32 GdiBlitFlip(void);
MechS32 GdiBitBltRect(MechS32 p_left, MechS32 p_top, MechS32 p_right, MechS32 p_bottom);
MechS32 GdiBitBltRectWithMenu(MechS32 p_left, MechS32 p_top, MechS32 p_right, MechS32 p_bottom);
MechS32 GdiStretchBlit(MechS32 p_left, MechS32 p_top, MechS32 p_right, MechS32 p_bottom);
MechS32 GdiStretchBlit2(MechS32 p_left, MechS32 p_top, MechS32 p_right, MechS32 p_bottom);
MechS32 GdiRealizePalette(MechS32 p_first, MechS32 p_count, PaletteColor* p_palette, MechS32 p_allColors);
MechS32 GdiSetPalette(MechS32 p_first, MechS32 p_count, PaletteColor* p_palette, MechS32 p_allColors);
MechS32 GdiSetPaletteWithBrightness(PaletteColor* p_palette);
MechS32 GdiBlendPalettes(PaletteColor* p_palette, MechS32 p_steps);
MechS32 GdiAcquireFramebuffer(void);

// SIZE 0x404
// A LOGPALETTE with room for all 256 entries.
typedef struct GdiLogPalette {
	WORD m_version;              // 0x00
	WORD m_numEntries;           // 0x02
	PALETTEENTRY m_entries[256]; // 0x04
} GdiLogPalette;

DECOMP_SIZE_ASSERT(GdiLogPalette, 0x404)

// GLOBAL: MW2 0x100ad5f0
// GLOBAL: MW2GBL 0x100aded8
// GLOBAL: MW2PREMERCS 0x100aea38
// GLOBAL: MW2MATROX 0x100a2d40
// GLOBAL: MW23DFX 0x10249930
// GLOBAL: MW2ATI 0x1017d7c0
// GLOBAL: MW2S3 0x100696c0
// GLOBAL: MW2POWERVR 0x101a8800
HDC g_gdiWindowDc = NULL;

// GLOBAL: MW2 0x100ad5f4
// GLOBAL: MW2GBL 0x100adedc
// GLOBAL: MW2PREMERCS 0x100aea3c
// GLOBAL: MW2MATROX 0x100a2d44
// GLOBAL: MW23DFX 0x10249934
// GLOBAL: MW2ATI 0x1017d7c4
// GLOBAL: MW2S3 0x100696c4
// GLOBAL: MW2POWERVR 0x101a8804
HPALETTE g_gdiPalette = NULL;

// GLOBAL: MW2 0x100ad5f8
// GLOBAL: MW2GBL 0x100adee0
// GLOBAL: MW2PREMERCS 0x100aea40
// GLOBAL: MW2MATROX 0x100a2d48
// GLOBAL: MW23DFX 0x10249938
// GLOBAL: MW2ATI 0x1017d7c8
// GLOBAL: MW2S3 0x100696c8
// GLOBAL: MW2POWERVR 0x101a8808
RGBQUAD g_gdiColorTable[256] = {0};

// Cleared by GdiEnd, never set.
// GLOBAL: MW2 0x100ad9f8
// GLOBAL: MW2GBL 0x100ae2e0
// GLOBAL: MW2PREMERCS 0x100aee40
// GLOBAL: MW2MATROX 0x100a3148
// GLOBAL: MW23DFX 0x10249d38
// GLOBAL: MW2ATI 0x1017dbc8
// GLOBAL: MW2S3 0x10069ac8
// GLOBAL: MW2POWERVR 0x101a8c08
HANDLE g_unk0x100ad9f8 = NULL;

// GLOBAL: MW2 0x100ad9fc
// GLOBAL: MW2GBL 0x100ae2e4
// GLOBAL: MW2PREMERCS 0x100aee44
// GLOBAL: MW2MATROX 0x100a314c
// GLOBAL: MW23DFX 0x10249d3c
// GLOBAL: MW2ATI 0x1017dbcc
// GLOBAL: MW2S3 0x10069acc
// GLOBAL: MW2POWERVR 0x101a8c0c
HDC g_gdiMemoryDc = NULL;

// GLOBAL: MW2 0x100ada00
// GLOBAL: MW2GBL 0x100ae2e8
// GLOBAL: MW2PREMERCS 0x100aee48
// GLOBAL: MW2MATROX 0x100a3150
// GLOBAL: MW23DFX 0x10249d40
// GLOBAL: MW2ATI 0x1017dbd0
// GLOBAL: MW2S3 0x10069ad0
// GLOBAL: MW2POWERVR 0x101a8c10
HBITMAP g_gdiDibSection = NULL;

// GLOBAL: MW2 0x100ada04
// GLOBAL: MW2GBL 0x100ae2ec
// GLOBAL: MW2PREMERCS 0x100aee4c
// GLOBAL: MW2MATROX 0x100a3154
// GLOBAL: MW23DFX 0x10249d44
// GLOBAL: MW2ATI 0x1017dbd4
// GLOBAL: MW2S3 0x10069ad4
// GLOBAL: MW2POWERVR 0x101a8c14
undefined4 g_unk0x100ada04 = 0;

// GLOBAL: MW2 0x100ada08
// GLOBAL: MW2GBL 0x100ae2f0
// GLOBAL: MW2PREMERCS 0x100aee50
// GLOBAL: MW2MATROX 0x100a3158
// GLOBAL: MW23DFX 0x10249d48
// GLOBAL: MW2ATI 0x1017dbd8
// GLOBAL: MW2S3 0x10069ad8
// GLOBAL: MW2POWERVR 0x101a8c18
MechS32 g_gdiInitialized = FALSE;

// GLOBAL: MW2 0x100ada10
// GLOBAL: MW2GBL 0x100ae2f8
// GLOBAL: MW2PREMERCS 0x100aee58
// GLOBAL: MW2MATROX 0x100a3160
// GLOBAL: MW23DFX 0x10249d50
// GLOBAL: MW2ATI 0x1017dbe0
// GLOBAL: MW2S3 0x10069ae0
// GLOBAL: MW2POWERVR 0x101a8c20
GdiLogPalette g_gdiLogPalette = {0x300, 256};

// GLOBAL: MW2 0x100ade18
// GLOBAL: MW2GBL 0x100ae700
// GLOBAL: MW2PREMERCS 0x100af260
// GLOBAL: MW2MATROX 0x100a3568
// GLOBAL: MW23DFX 0x1024a158
// GLOBAL: MW2ATI 0x1017dfe8
// GLOBAL: MW2S3 0x10069ee8
// GLOBAL: MW2POWERVR 0x101a9028
DisplayBackend g_gdiBackend = {
	c_displayBackendGdi,
	c_windowModeWindowed,
	WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
	GdiBegin,
	GdiEnd,
	GdiSetPalette,
	GdiSetPaletteWithBrightness,
	GdiBlendPalettes,
	GdiAcquireFramebuffer,
	0
};

// GLOBAL: MW2 0x100ade40
// GLOBAL: MW2GBL 0x100ae728
// GLOBAL: MW2PREMERCS 0x100af288
// GLOBAL: MW2MATROX 0x100a3590
// GLOBAL: MW23DFX 0x1024a180
// GLOBAL: MW2ATI 0x1017e010
// GLOBAL: MW2S3 0x10069f10
// GLOBAL: MW2POWERVR 0x101a9050
RefreshMode g_gdiRefreshMode =
	{5, c_displayBackendGdi, 1, 0, GdiBegin, GdiEnd, GdiBlitFlip, GdiBitBltRect, GdiStretchBlit};

// The shell's GdiSetPalette keeps its p_allColors here; the simulator's never touches it.
// GLOBAL: MW2 0x100ade64
// GLOBAL: MW2GBL 0x100ae74c
// GLOBAL: MW2PREMERCS 0x100af2ac
// GLOBAL: MW2MATROX 0x100a35b4
// GLOBAL: MW23DFX 0x1024a1a4
// GLOBAL: MW2ATI 0x1017e034
// GLOBAL: MW2S3 0x10069f34
// GLOBAL: MW2POWERVR 0x101a9074
MechS32 g_gdiAllColors = TRUE;

// GLOBAL: MW2 0x100c3560
// GLOBAL: MW2GBL 0x100e98bc
// GLOBAL: MW2PREMERCS 0x102139c0
// GLOBAL: MW2MATROX 0x102183fc
// GLOBAL: MW23DFX 0x10244c50
// GLOBAL: MW2ATI 0x10178aa0
// GLOBAL: MW2S3 0x100abc18
// GLOBAL: MW2POWERVR 0x101a3620
MechS32 g_gdiResult;

// GLOBAL: MW2 0x100c3564
// GLOBAL: MW2GBL 0x100e98c0
// GLOBAL: MW2PREMERCS 0x102139c4
// GLOBAL: MW2MATROX 0x10218404
// GLOBAL: MW23DFX 0x10244c5c
HGDIOBJ g_gdiOldBitmap;

// GLOBAL: MW2 0x100c356c
// GLOBAL: MW2GBL 0x100e98c4
// GLOBAL: MW2PREMERCS 0x102139cc
// GLOBAL: MW2MATROX 0x10218400
// GLOBAL: MW23DFX 0x10244c58
// GLOBAL: MW2ATI 0x10178aa4
// GLOBAL: MW2S3 0x100abc1c
// GLOBAL: MW2POWERVR 0x101a3624
HPALETTE g_gdiOldPalette;

// The bytes of p_count 8-bit pixels: the Matrox edition writes them as bits over 8.
#ifdef MW2_ACCEL
#define PIXEL_BYTES(p_count) ((p_count) * 8 / 8)
#else
#define PIXEL_BYTES(p_count) (p_count)
#endif

// Switches to the GDI extension and allocates the frame p_buffer describes: a p_width x p_height
// buffer of palette indices, presented with SetDIBitsToDevice. Returns 0 on success, -1 if the
// palette fails, 2 if the allocation fails and 1 if the first present fails.
// FUNCTION: MW2 0x1006de70
// FUNCTION: MW2GBL 0x1003f9d0
// FUNCTION: MW2PREMERCS 0x10021880
// FUNCTION: MW2MATROX 0x10007fb0
// FUNCTION: MW23DFX 0x10005120
// FUNCTION: MW2ATI 0x10004b10
// FUNCTION: MW2S3 0x1002b270
// FUNCTION: MW2POWERVR 0x100042c0
MechS32 GdiBegin(WINDOW* p_buffer, MechS32 p_width, MechS32 p_height)
{
	MechU16* indices;
	MechS32 i;

	if (g_gdiWindowDc) {
		return 0;
	}

	if (g_currentDisplayBackend->m_id != c_displayBackendGdi) {
		g_currentDisplayBackend->m_end();
		if (g_gdiBackend.m_windowMode != g_windowMode) {
			AdjustWindowSize(&g_gdiBackend);
		}

		g_currentDisplayBackend = g_displayBackends[c_displayBackendGdi];
	}

	g_gdiWindowDc = GetDC(g_gameWindow);
	InitBitmapInfo(p_width, p_height);
	indices = (MechU16*) g_bitmapInfo.m_colors;
	for (i = 0; i < 256; i++) {
		indices[i] = i;
	}

	if (!GdiRealizePalette(0, 256, g_paletteColors, 0)) {
		return -1;
	}

	p_buffer->m_buffer = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE | HEAP_ZERO_MEMORY, p_width * p_height);
	if (p_buffer->m_buffer == NULL) {
		return 2;
	}

	g_dibBits = p_buffer->m_buffer;
	p_buffer->m_xMax = PIXEL_BYTES(p_width) - 1;
	p_buffer->m_yMax = p_height - 1;
	p_buffer->m_shadow = 0;
	p_buffer->m_bitmapInfo = &g_bitmapInfo;
	memset(p_buffer->m_buffer, 0, PIXEL_BYTES(p_width * p_height));
	if (GdiBlitFlip()) {
		GdiEnd();
		return 1;
	}

	g_gdiInitialized = TRUE;
	return 0;
}

// FUNCTION: MW2 0x1006dffe
// FUNCTION: MW2GBL 0x1003fb5a
// FUNCTION: MW2PREMERCS 0x10021a0a
// FUNCTION: MW2MATROX 0x10008158
// FUNCTION: MW23DFX 0x10005280
// FUNCTION: MW2ATI 0x10004c70
// FUNCTION: MW2S3 0x1002b3d0
// FUNCTION: MW2POWERVR 0x10004420
MechS32 GdiEnd(void)
{
	g_gdiInitialized = FALSE;
	if (g_gdiWindowDc) {
		if (g_gdiPalette) {
			SelectObject(g_gdiWindowDc, g_gdiOldPalette);
			DeleteObject(g_gdiPalette);
		}

		if (g_dibBits) {
			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_dibBits);
		}

		ReleaseDC(g_gameWindow, g_gdiWindowDc);
	}

	g_gdiWindowDc = NULL;
	g_gdiPalette = NULL;
	g_unk0x100ad9f8 = NULL;
	g_gdiMemoryDc = NULL;
	g_gdiDibSection = NULL;
	g_refreshModeBuffer->m_buffer = g_dibBits = NULL;
	g_unk0x100ada04 = 0;
	return 0;
}

// Unreferenced: an older path that drew into a DIB section instead of a heap buffer. The first call
// creates the section as the frame; later calls only refresh its colour table.
// FUNCTION: MW2 0x1006e0d8
// FUNCTION: MW2GBL 0x1003fc34
// FUNCTION: MW2PREMERCS 0x10021ae4
// FUNCTION: MW2MATROX 0x10008232
// FUNCTION: MW23DFX 0x10005320
MechS32 GdiUpdateDibSection(void)
{
	if (g_gdiDibSection) {
		g_gdiResult = SetDIBColorTable(g_gdiMemoryDc, 0, 256, g_gdiColorTable);
	}
	else {
		g_gdiDibSection = CreateDIBSection(
			g_gdiWindowDc,
			(BITMAPINFO*) &g_bitmapInfo,
			DIB_PAL_COLORS,
			(void**) &g_refreshModeBuffer->m_buffer,
			NULL,
			0
		);
		if (g_gdiDibSection == NULL || g_refreshModeBuffer->m_buffer == NULL) {
			DebugPrint("GDI CreateDIBSection failed: %d\n", GetLastError());
			return 0;
		}

		g_dibBits = g_refreshModeBuffer->m_buffer;
		g_gdiOldBitmap = SelectObject(g_gdiMemoryDc, g_gdiDibSection);
	}

	return 1;
}

// FUNCTION: MW2 0x1006e197
// FUNCTION: MW2GBL 0x1003fcf3
// FUNCTION: MW2PREMERCS 0x10021ba3
// FUNCTION: MW2MATROX 0x100082f1
// FUNCTION: MW23DFX 0x100053c0
// FUNCTION: MW2ATI 0x10004d10
// FUNCTION: MW2S3 0x1002b470
// FUNCTION: MW2POWERVR 0x100044c0
MechS32 GdiBlitFlip(void)
{
	g_gdiResult = SetDIBitsToDevice(
		g_gdiWindowDc,
		0,
		0,
		g_refreshModeWidth,
		g_refreshModeHeight,
		0,
		0,
		0,
		g_refreshModeHeight,
		g_dibBits,
		(BITMAPINFO*) &g_bitmapInfo,
		DIB_PAL_COLORS
	);
	if (g_gdiResult == 0) {
		DebugPrint("GDI StretchBlt err: %d\n", GetLastError());
	}

	return g_refreshModeHeight == g_gdiResult ? 0 : -1;
}

// Presents the inclusive rectangle (p_left, p_top)-(p_right, p_bottom). The DIB is bottom-up.
// FUNCTION: MW2 0x1006e21f
// FUNCTION: MW2GBL 0x1003fd7b
// FUNCTION: MW2PREMERCS 0x10021c2b
// FUNCTION: MW2MATROX 0x10008379
// FUNCTION: MW23DFX 0x10005430
// FUNCTION: MW2ATI 0x10004d80
// FUNCTION: MW2S3 0x1002b4e0
// FUNCTION: MW2POWERVR 0x10004530
MechS32 GdiBitBltRect(MechS32 p_left, MechS32 p_top, MechS32 p_right, MechS32 p_bottom)
{
	g_gdiResult = SetDIBitsToDevice(
		g_gdiWindowDc,
		p_left,
		p_top,
		p_right - p_left + 1,
		p_bottom - p_top + 1,
		p_left,
		g_refreshModeHeight - p_bottom - 1,
		0,
		g_refreshModeHeight,
		g_dibBits,
		(BITMAPINFO*) &g_bitmapInfo,
		DIB_PAL_COLORS
	);
	if (g_gdiResult == 0) {
		DebugPrint("GDI BitBlt Rect err: %d\n", GetLastError());
	}

	return g_refreshModeHeight == g_gdiResult ? 0 : -1;
}

// Unreferenced: GdiBitBltRect shifted up by the menu bar, without flipping the source.
// FUNCTION: MW2 0x1006e2b9
// FUNCTION: MW2GBL 0x1003fe15
// FUNCTION: MW2PREMERCS 0x10021cc5
// FUNCTION: MW2MATROX 0x10008413
// FUNCTION: MW23DFX 0x100054b0
MechS32 GdiBitBltRectWithMenu(MechS32 p_left, MechS32 p_top, MechS32 p_right, MechS32 p_bottom)
{
	g_gdiResult = SetDIBitsToDevice(
		g_gdiWindowDc,
		p_left,
		p_top - GetSystemMetrics(SM_CYMENU),
		p_right - p_left + 1,
		p_bottom - p_top + 1,
		p_left,
		p_top,
		0,
		g_refreshModeHeight,
		g_dibBits,
		(BITMAPINFO*) &g_bitmapInfo,
		DIB_PAL_COLORS
	);
	if (g_gdiResult == 0) {
		DebugPrint("GDI BitBlt Rect err: %d\n", GetLastError());
	}

	return g_refreshModeHeight == g_gdiResult ? 0 : -1;
}

// Stretches the inclusive rectangle (p_left, p_top)-(p_right, p_bottom) over the whole window.
// FUNCTION: MW2 0x1006e357
// FUNCTION: MW2GBL 0x1003feb3
// FUNCTION: MW2PREMERCS 0x10021d63
// FUNCTION: MW2MATROX 0x100084b1
// FUNCTION: MW23DFX 0x10005540
// FUNCTION: MW2ATI 0x10004e00
// FUNCTION: MW2S3 0x1002b560
// FUNCTION: MW2POWERVR 0x100045b0
MechS32 GdiStretchBlit(MechS32 p_left, MechS32 p_top, MechS32 p_right, MechS32 p_bottom)
{
	g_gdiResult = StretchDIBits(
		g_gdiWindowDc,
		0,
		0,
		g_refreshModeWidth,
		g_refreshModeHeight,
		p_left,
		g_refreshModeHeight - p_bottom - 1,
		p_right - p_left + 1,
		p_bottom - p_top + 1,
		g_dibBits,
		(BITMAPINFO*) &g_bitmapInfo,
		DIB_PAL_COLORS,
		SRCCOPY
	);

	return g_refreshModeHeight == g_gdiResult ? 0 : -1;
}

// Unreferenced: the same as GdiStretchBlit.
// FUNCTION: MW2 0x1006e3d5
// FUNCTION: MW2GBL 0x1003ff31
// FUNCTION: MW2PREMERCS 0x10021de1
// FUNCTION: MW2MATROX 0x1000852f
// FUNCTION: MW23DFX 0x100055b0
MechS32 GdiStretchBlit2(MechS32 p_left, MechS32 p_top, MechS32 p_right, MechS32 p_bottom)
{
	g_gdiResult = StretchDIBits(
		g_gdiWindowDc,
		0,
		0,
		g_refreshModeWidth,
		g_refreshModeHeight,
		p_left,
		g_refreshModeHeight - p_bottom - 1,
		p_right - p_left + 1,
		p_bottom - p_top + 1,
		g_dibBits,
		(BITMAPINFO*) &g_bitmapInfo,
		DIB_PAL_COLORS,
		SRCCOPY
	);

	return g_refreshModeHeight == g_gdiResult ? 0 : -1;
}

// Stores p_count colours from p_first in g_paletteColors, then loads all 256 into the GDI palette
// (scaled from 6 to 8 bits) and realizes it.
// FUNCTION: MW2 0x1006e453
// FUNCTION: MW2GBL 0x1003ffaf
// FUNCTION: MW2PREMERCS 0x10021e5f
// FUNCTION: MW2MATROX 0x100085ad
// FUNCTION: MW23DFX 0x10005620
// FUNCTION: MW2ATI 0x10004e70
// FUNCTION: MW2S3 0x1002b5d0
// FUNCTION: MW2POWERVR 0x10004620
MechS32 GdiRealizePalette(MechS32 p_first, MechS32 p_count, PaletteColor* p_palette, MechS32 p_allColors)
{
	MechS32 i;

	if (p_palette == NULL || p_first < 0 || p_first > 255 || p_count <= 0 || 256 - p_first < p_count) {
		return FALSE;
	}

	for (i = 0; i < p_count; i++) {
		g_paletteColors[p_first + i] = p_palette[i];
	}

	for (i = 0; i < 256; i++) {
		g_gdiLogPalette.m_entries[i].peRed = g_paletteColors[i].m_red * 4;
		g_gdiLogPalette.m_entries[i].peGreen = g_paletteColors[i].m_green * 4;
		g_gdiLogPalette.m_entries[i].peBlue = g_paletteColors[i].m_blue * 4;
		g_gdiLogPalette.m_entries[i].peFlags = PC_NOCOLLAPSE;
	}

	if (g_gdiPalette == NULL) {
		g_gdiPalette = CreatePalette((LOGPALETTE*) &g_gdiLogPalette);
		g_gdiOldPalette = SelectPalette(g_gdiWindowDc, g_gdiPalette, FALSE);
	}
	else {
		SetPaletteEntries(g_gdiPalette, 0, 256, g_gdiLogPalette.m_entries);
	}

	RealizePalette(g_gdiWindowDc);
	return TRUE;
}

// FUNCTION: MW2 0x1006e5d8
// FUNCTION: MW2GBL 0x10040134
// FUNCTION: MW2PREMERCS 0x10021fe4
// FUNCTION: MW2MATROX 0x10008732
// FUNCTION: MW23DFX 0x10005710
// FUNCTION: MW2ATI 0x10004f60
// FUNCTION: MW2S3 0x1002b6c0
// FUNCTION: MW2POWERVR 0x10004710
MechS32 GdiSetPalette(MechS32 p_first, MechS32 p_count, PaletteColor* p_palette, MechS32 p_allColors)
{
	MechS32 result;

	if (!g_gdiInitialized) {
		return -1;
	}

	result = GdiRealizePalette(p_first, p_count, p_palette, p_allColors);
	if (!result) {
		return -1;
	}

	return 0;
}

// Keeps p_palette in g_paletteColorsPreBrightness and loads their brightness-adjusted copies.
// FUNCTION: MW2 0x1006e633
// FUNCTION: MW2GBL 0x1004018f
// FUNCTION: MW2PREMERCS 0x1002203f
// FUNCTION: MW2MATROX 0x1000878d
// FUNCTION: MW23DFX 0x10005740
// FUNCTION: MW2ATI 0x10004f90
// FUNCTION: MW2S3 0x1002b6f0
// FUNCTION: MW2POWERVR 0x10004740
MechS32 GdiSetPaletteWithBrightness(PaletteColor* p_palette)
{
	MechS32 i;

	for (i = 0; i < 256; i++) {
		g_paletteColorsPreBrightness[i] = p_palette[i];
		CopyPaletteColorWithBrightness(&p_palette[i], &g_paletteColors[i]);
	}

	GdiRealizePalette(0, 256, g_paletteColors, 0);
	GdiBlitFlip();
	g_refreshModeBuffer->m_buffer = g_dibBits;
	return 0;
}

// Fades linearly from the current palette to p_palette over p_steps / 2 frames, writing each
// in-between palette to p_palette (which ends back at the target).
// FUNCTION: MW2 0x1006e6d0
// FUNCTION: MW2GBL 0x1004022c
// FUNCTION: MW2PREMERCS 0x100220dc
// FUNCTION: MW2MATROX 0x1000882a
// FUNCTION: MW23DFX 0x100057a0
// FUNCTION: MW2ATI 0x10004ff0
// FUNCTION: MW2S3 0x1002b750
// FUNCTION: MW2POWERVR 0x100047a0
MechS32 GdiBlendPalettes(PaletteColor* p_palette, MechS32 p_steps)
{
	MechS32 i;
	MechS32 j;
	MechDouble deltas[0x100][3];

	if (p_palette == NULL) {
		return -1;
	}

	p_steps >>= 1;
	for (i = 0; i < 256; i++) {
		g_paletteColorsPreBrightness[i] = g_paletteColors[i];
		deltas[i][0] = (MechDouble) (p_palette[i].m_red - g_paletteColorsPreBrightness[i].m_red) / p_steps;
		deltas[i][1] = (MechDouble) (p_palette[i].m_green - g_paletteColorsPreBrightness[i].m_green) / p_steps;
		deltas[i][2] = (MechDouble) (p_palette[i].m_blue - g_paletteColorsPreBrightness[i].m_blue) / p_steps;
	}

	i = p_steps;
	while (i--) {
		for (j = 0; j < 256; j++) {
			p_palette[j].m_red = (MechU8) ((p_steps - i) * deltas[j][0]) + g_paletteColorsPreBrightness[j].m_red;
			p_palette[j].m_green = (MechU8) ((p_steps - i) * deltas[j][1]) + g_paletteColorsPreBrightness[j].m_green;
			p_palette[j].m_blue = (MechU8) ((p_steps - i) * deltas[j][2]) + g_paletteColorsPreBrightness[j].m_blue;
		}

		GdiRealizePalette(0, 256, p_palette, 0);
		GdiBlitFlip();
	}

	g_refreshModeBuffer->m_buffer = g_dibBits;
	return 0;
}

// FUNCTION: MW2 0x1006e94f
// FUNCTION: MW2GBL 0x100404ab
// FUNCTION: MW2PREMERCS 0x1002235b
// FUNCTION: MW2MATROX 0x10008b45
// FUNCTION: MW23DFX 0x10005990
// FUNCTION: MW2ATI 0x100051e0
// FUNCTION: MW2S3 0x1002b8f0
// FUNCTION: MW2POWERVR 0x10004990
MechS32 GdiAcquireFramebuffer(void)
{
	g_refreshModeBuffer->m_buffer = g_dibBits;
	return 0;
}
