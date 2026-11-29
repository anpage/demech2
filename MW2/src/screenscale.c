#define FIXEDTRIG_FLOAT_SINE /* the accelerated editions' float sine, where they have it (fixedtrig.h) */
#ifdef MW2_PREMERCS
// (sic) The early Mercenaries build's unit declared VFX_pane_refresh, VFX's driver entry (a pointer
// variable), as a function (below): vfxa.h's declaration is kept out of its way. (The identity
// macro, not MW2_CENTERED_PIXEL_REFRESH: util/types.h isn't in yet.)
#define VFX_pane_refresh VFX_pane_refresh_entry
#endif
#include "screenscale.h"

#include "clock.h"
#include "decomp.h"
#include "fixeddiv.h"
#include "fixedfloat.h"
#include "fixedmul.h"
#include "fixedtrig.h"
#include "gaugequadrant.h"
#include "keyboard.h"
#include "menu.h"
#include "palette.h"
#include "point.h"
#include "polydraw.h"
#include "rect.h"
#include "refreshmode.h"
#include "render.h"
#include "simmain.h"
#include "targeting.h"
#include "types.h"
#include "window.h"

#include <string.h>
#include <windows.h>

#ifdef MW2_VFX16
#include "accel/vfx16.h"
#endif

#ifdef MW2_PREMERCS
#undef VFX_pane_refresh
void VFX_pane_refresh(PANE* p_target, MechS32 p_x0, MechS32 p_y0, MechS32 p_x1, MechS32 p_y1);
#endif

DECOMP_SIZE_ASSERT(GaugeQuadrant, 0x04)
DECOMP_SIZE_ASSERT(Rect, 0x10)

// Rectangles and points in 16.16 fractions of the screen (or of a frame rectangle), and in the
// 320x200 coordinates the HUD tables were authored in.

// The margins FitRectToText leaves around a text block, in 16.16 fractions.
// GLOBAL: MW2 0x100a9450
// GLOBAL: MW2GBL 0x1009bad8
// GLOBAL: MW2PREMERCS 0x100b00c8
// GLOBAL: MW2MATROX 0x100ae330
// GLOBAL: MW23DFX 0x1024a840
// GLOBAL: MW2ATI 0x1017ec98
// GLOBAL: MW2S3 0x10061370
// GLOBAL: MW2POWERVR 0x101a99b8
Point g_textMargins = {0x28f, 0x28f};

// DrawPulsingFrame's state: the frame's inset (1 or 2, alternating each call), its color (0xf0
// to 0xf7 and back), when the color last stepped and its step.
// GLOBAL: MW2 0x100a9458
// GLOBAL: MW2GBL 0x1009bae0
// GLOBAL: MW2PREMERCS 0x100b00d0
MechS32 g_pulseInset = 0;

// GLOBAL: MW2 0x100a945c
// GLOBAL: MW2GBL 0x1009bae4
// GLOBAL: MW2PREMERCS 0x100b00d4
MechS32 g_pulseColor = 0xf0;

// GLOBAL: MW2 0x100a9460
// GLOBAL: MW2GBL 0x1009bae8
// GLOBAL: MW2PREMERCS 0x100b00d8
MechS32 g_pulseTime = 0;

// GLOBAL: MW2 0x100a9464
// GLOBAL: MW2GBL 0x1009baec
// GLOBAL: MW2PREMERCS 0x100b00dc
MechS32 g_pulseStep = 0;

// Maps 16.16 fractions of the screen onto pixels.
// FUNCTION: MW2 0x10056920
// FUNCTION: MW2GBL 0x10007fa0
// FUNCTION: MW2PREMERCS 0x10023e60
// FUNCTION: MW2MATROX 0x10071320
// FUNCTION: MW23DFX 0x10005b70
// FUNCTION: MW2ATI 0x10006790
// FUNCTION: MW2S3 0x10006f00
// FUNCTION: MW2POWERVR 0x100054d0
PANE* ScaleRectToScreen(WINDOW* p_buffer, PANE* p_src, PANE* p_dst)
{
	p_dst->m_x0 = FixedMul16(g_screenWidthMinus1, p_src->m_x0);
	p_dst->m_y0 = FixedMul16(g_screenHeightMinus1, p_src->m_y0);
	p_dst->m_x1 = FixedMul16(g_screenWidthMinus1, p_src->m_x1);
	p_dst->m_y1 = FixedMul16(g_screenHeightMinus1, p_src->m_y1);
	return p_dst;
}

// Maps 16.16 fractions of p_frame onto pixels.
// FUNCTION: MW2 0x1005699f
// FUNCTION: MW2GBL 0x1000801f
// FUNCTION: MW2PREMERCS 0x10023edf
// FUNCTION: MW2MATROX 0x1007139f
// FUNCTION: MW23DFX 0x10005c20
// FUNCTION: MW2ATI 0x10006840
// FUNCTION: MW2S3 0x10006fb0
// FUNCTION: MW2POWERVR 0x10005580
PANE* ScaleRectToFrame(PANE* p_frame, PANE* p_src, PANE* p_dst)
{
	MechS32 width;
	MechS32 height;

	width = p_frame->m_x1 - p_frame->m_x0;
	height = p_frame->m_y1 - p_frame->m_y0;
	p_dst->m_x0 = FixedMul16(p_src->m_x0, width);
	p_dst->m_y0 = FixedMul16(p_src->m_y0, height);
	p_dst->m_x1 = FixedMul16(p_src->m_x1, width);
	p_dst->m_y1 = FixedMul16(p_src->m_y1, height);
	p_dst->m_x0 += p_frame->m_x0;
	p_dst->m_y0 += p_frame->m_y0;
	p_dst->m_x1 += p_frame->m_x0;
	p_dst->m_y1 += p_frame->m_y0;
	return p_dst;
}

// ScaleRectToScreen for a Rect.
// FUNCTION: MW2 0x10056a67
// FUNCTION: MW2GBL 0x100080e7
// FUNCTION: MW2PREMERCS 0x10023fa7
// FUNCTION: MW2MATROX 0x10071467
// FUNCTION: MW23DFX 0x10005d00
Rect* ScaleBoundsToScreen(WINDOW* p_buffer, Rect* p_src, Rect* p_dst)
{
	p_dst->m_left = FixedMul16(g_screenWidthMinus1, p_src->m_left);
	p_dst->m_top = FixedMul16(g_screenHeightMinus1, p_src->m_top);
	p_dst->m_right = FixedMul16(g_screenWidthMinus1, p_src->m_right);
	p_dst->m_bottom = FixedMul16(g_screenHeightMinus1, p_src->m_bottom);
	return p_dst;
}

// FUNCTION: MW2 0x10056ae4
// FUNCTION: MW2GBL 0x10008164
// FUNCTION: MW2PREMERCS 0x10024024
// FUNCTION: MW2MATROX 0x100714e4
// FUNCTION: MW23DFX 0x10005db0
// FUNCTION: MW2ATI 0x10006920
// FUNCTION: MW2S3 0x10007090
// FUNCTION: MW2POWERVR 0x10005660
Point* ScalePointToScreen(WINDOW* p_buffer, Point* p_src, Point* p_dst)
{
	p_dst->m_x = FixedMul16(g_screenWidthMinus1, p_src->m_x);
	p_dst->m_y = FixedMul16(g_screenHeightMinus1, p_src->m_y);
	return p_dst;
}

// Maps 16.16 fractions of p_frame's size onto pixels, relative to the frame (unlike
// ScaleRectToFrame, it doesn't add the frame's origin).
// FUNCTION: MW2 0x10056b2b
// FUNCTION: MW2GBL 0x100081ab
// FUNCTION: MW2PREMERCS 0x1002406b
// FUNCTION: MW2MATROX 0x1007152b
// FUNCTION: MW23DFX 0x10005e10
Rect* ScaleBoundsToFrame(PANE* p_frame, Rect* p_src, Rect* p_dst)
{
	MechS32 width;
	MechS32 height;

	width = p_frame->m_x1 - p_frame->m_x0;
	height = p_frame->m_y1 - p_frame->m_y0;
	p_dst->m_left = FixedMul16(width, p_src->m_left);
	p_dst->m_top = FixedMul16(height, p_src->m_top);
	p_dst->m_right = FixedMul16(width, p_src->m_right);
	p_dst->m_bottom = FixedMul16(height, p_src->m_bottom);
	return p_dst;
}

// Maps a point in 16.16 fractions of p_frame's size onto pixels, relative to the frame.
// FUNCTION: MW2 0x10056bc1
// FUNCTION: MW2GBL 0x10008241
// FUNCTION: MW2PREMERCS 0x10024101
// FUNCTION: MW2MATROX 0x100715c1
// FUNCTION: MW23DFX 0x10005ec0
// FUNCTION: MW2ATI 0x10006980
// FUNCTION: MW2S3 0x100070f0
// FUNCTION: MW2POWERVR 0x100056c0
Point* ScalePointToFrame(PANE* p_frame, Point* p_src, Point* p_dst)
{
	MechS32 width;
	MechS32 height;

	width = p_frame->m_x1 - p_frame->m_x0;
	height = p_frame->m_y1 - p_frame->m_y0;
	p_dst->m_x = FixedMul16(width, p_src->m_x);
	p_dst->m_y = FixedMul16(height, p_src->m_y);
	return p_dst;
}

// Scales 16.16 fractions to 320x200 (low resolution) coordinates, correcting the height for the aspect ratio
// p_aspect (16.16, 0xd555 = 5:6 for none).
// FUNCTION: MW2 0x10056c25
// FUNCTION: MW2GBL 0x100082a5
// FUNCTION: MW2PREMERCS 0x10024165
// FUNCTION: MW2MATROX 0x10071625
// FUNCTION: MW23DFX 0x10005f30
// FUNCTION: MW2ATI 0x100069f0
// FUNCTION: MW2S3 0x10007160
// FUNCTION: MW2POWERVR 0x10005730
PANE* ScaleRectToLowRes(PANE* p_rect, MechScalar p_aspect)
{
	MechScalar scale;

#ifdef MW2_FLOAT_SCALARS
	scale = p_aspect / 0.8333333f;
	p_rect->m_x0 = FixedMul16(p_rect->m_x0, 319);
	p_rect->m_y0 = FixedMul16(p_rect->m_y0, 199);
	p_rect->m_y0 = p_rect->m_y0 * scale;
	p_rect->m_x1 = FixedMul16(p_rect->m_x1, 319);
	p_rect->m_y1 = FixedMul16(p_rect->m_y1, 199);
	p_rect->m_y1 = p_rect->m_y1 * scale;
#else
	scale = FixedDiv16(p_aspect, 0xd555);
	p_rect->m_x0 = FixedMul16(p_rect->m_x0, 319);
	p_rect->m_y0 = FixedMul16(p_rect->m_y0, 199);
	p_rect->m_y0 = FixedMul16(p_rect->m_y0, scale);
	p_rect->m_x1 = FixedMul16(p_rect->m_x1, 319);
	p_rect->m_y1 = FixedMul16(p_rect->m_y1, 199);
	p_rect->m_y1 = FixedMul16(p_rect->m_y1, scale);
#endif
	return p_rect;
}

// Maps 320x200 coordinates to 16.16 fractions of the screen.
// FUNCTION: MW2 0x10056ce9
// FUNCTION: MW2GBL 0x10008369
// FUNCTION: MW2PREMERCS 0x10024229
// FUNCTION: MW2MATROX 0x100716f9
// FUNCTION: MW23DFX 0x10006000
// FUNCTION: MW2ATI 0x10006ac0
// FUNCTION: MW2S3 0x10007230
// FUNCTION: MW2POWERVR 0x10005800
PANE* ScaleRectFromLowRes(PANE* p_src, PANE* p_dst)
{
	p_dst->m_x0 = FixedDiv16(p_src->m_x0, 319);
	p_dst->m_y0 = FixedDiv16(p_src->m_y0, 199);
	p_dst->m_x1 = FixedDiv16(p_src->m_x1, 319);
	p_dst->m_y1 = FixedDiv16(p_src->m_y1, 199);
	return p_dst;
}

// FUNCTION: MW2 0x10056d64
// FUNCTION: MW2GBL 0x100083e4
// FUNCTION: MW2PREMERCS 0x100242a4
// FUNCTION: MW2MATROX 0x10071774
// FUNCTION: MW23DFX 0x100060a0
Rect* ScaleBoundsFromLowRes(Rect* p_src, Rect* p_dst)
{
	p_dst->m_left = FixedDiv16(p_src->m_left, 319);
	p_dst->m_top = FixedDiv16(p_src->m_top, 199);
	p_dst->m_right = FixedDiv16(p_src->m_right, 319);
	p_dst->m_bottom = FixedDiv16(p_src->m_bottom, 199);
	return p_dst;
}

// FUNCTION: MW2 0x10056ddd
// FUNCTION: MW2GBL 0x1000845d
// FUNCTION: MW2PREMERCS 0x1002431d
// FUNCTION: MW2MATROX 0x100717ed
// FUNCTION: MW23DFX 0x10006140
// FUNCTION: MW2ATI 0x10006b60
// FUNCTION: MW2S3 0x100072d0
// FUNCTION: MW2POWERVR 0x100058a0
Point* ScalePointFromLowRes(Point* p_src, Point* p_dst)
{
	p_dst->m_x = FixedDiv16(p_src->m_x, 319);
	p_dst->m_y = FixedDiv16(p_src->m_y, 199);
	return p_dst;
}

// Centers a rectangle of p_src's size on the screen.
// FUNCTION: MW2 0x10056e22
// FUNCTION: MW2GBL 0x100084a2
// FUNCTION: MW2PREMERCS 0x10024362
// FUNCTION: MW2MATROX 0x10071832
// FUNCTION: MW23DFX 0x100061a0
// FUNCTION: MW2ATI 0x10006bc0
// FUNCTION: MW2S3 0x10007330
// FUNCTION: MW2POWERVR 0x10005900
PANE* CenterRectOnScreen(WINDOW* p_buffer, PANE* p_src, PANE* p_dst)
{
	PANE rect;
	Point origin;

	rect = *p_src;
	rect.m_x1 -= rect.m_x0;
	rect.m_x0 = 0;
	rect.m_y1 -= rect.m_y0;
	rect.m_y0 = 0;
	origin.m_x = (g_screenWidthMinus1 - (rect.m_x1 - rect.m_x0 + 1) - 1) / 2;
	origin.m_y = (g_screenHeightMinus1 - (rect.m_y1 - rect.m_y0 + 1) - 1) / 2;
	p_dst->m_x0 = rect.m_x0 + origin.m_x;
	p_dst->m_x1 = rect.m_x1 + origin.m_x;
	p_dst->m_y0 = origin.m_y + rect.m_y0;
	p_dst->m_y1 = origin.m_y + rect.m_y1;
	return p_dst;
}

// Scales p_src about its center by p_scale (16.16).
// FUNCTION: MW2 0x10056ec5
// FUNCTION: MW2GBL 0x10008545
// FUNCTION: MW2PREMERCS 0x10024405
// FUNCTION: MW2MATROX 0x100718d5
// FUNCTION: MW23DFX 0x10006210
// FUNCTION: MW2ATI 0x10006c30
// FUNCTION: MW2S3 0x100073a0
// FUNCTION: MW2POWERVR 0x10005970
PANE* ScaleRectAboutCenter(PANE* p_src, PANE* p_dst, Point p_scale)
{
	MechS32 centerX;
	MechS32 centerY;

	centerX = ((p_src->m_x1 - p_src->m_x0 + 1) >> 1) + p_src->m_x0;
	centerY = ((p_src->m_y1 - p_src->m_y0 + 1) >> 1) + p_src->m_y0;
	p_dst->m_x0 = p_src->m_x0 - centerX;
	p_dst->m_y0 = p_src->m_y0 - centerY;
	p_dst->m_x1 = p_src->m_x1 - centerX;
	p_dst->m_y1 = p_src->m_y1 - centerY;
	p_dst->m_x0 = FixedMul16(p_dst->m_x0, p_scale.m_x);
	p_dst->m_y0 = FixedMul16(p_dst->m_y0, p_scale.m_y);
	p_dst->m_x1 = FixedMul16(p_dst->m_x1, p_scale.m_x);
	p_dst->m_y1 = FixedMul16(p_dst->m_y1, p_scale.m_y);
	p_dst->m_x0 += centerX;
	p_dst->m_y0 += centerY;
	p_dst->m_x1 += centerX;
	p_dst->m_y1 += centerY;
	return p_dst;
}

// Scales p_src about its center to the size of a shape frame.
// FUNCTION: MW2 0x10056fcf
// FUNCTION: MW2GBL 0x1000864f
// FUNCTION: MW2PREMERCS 0x1002450f
// FUNCTION: MW2MATROX 0x100719df
// FUNCTION: MW23DFX 0x10006310
// FUNCTION: MW2ATI 0x10006d30
// FUNCTION: MW2S3 0x100074a0
// FUNCTION: MW2POWERVR 0x10005a70
PANE* FitRectToShape(PANE* p_src, PANE* p_dst, void* p_shape, MechS32 p_frame)
{
	MechS32 size;
	Point scale;

	size = VFX_shape_bounds(p_shape, p_frame);
	scale.m_x = size >> 16;
	scale.m_y = size & 0xffff;
	scale.m_x = FixedDiv16(scale.m_x, p_src->m_x1 - p_src->m_x0 + 1);
	scale.m_y = FixedDiv16(scale.m_y, p_src->m_y1 - p_src->m_y0 + 1);
	ScaleRectAboutCenter(p_src, p_dst, scale);
	return p_dst;
}

// Scales p_src about its center to the size of a shape.
// FUNCTION: MW2 0x1005705e
// FUNCTION: MW2GBL 0x100086de
// FUNCTION: MW2PREMERCS 0x1002459e
// FUNCTION: MW2MATROX 0x10071a6e
// FUNCTION: MW23DFX 0x100063b0
PANE* FitRectToGif(PANE* p_src, PANE* p_dst, void* p_shape)
{
	MechS32 size;
	Point scale;

	size = VFX_GIF_resolution(p_shape);
	scale.m_x = size >> 16;
	scale.m_y = size & 0xffff;
	scale.m_x = FixedDiv16(scale.m_x, p_src->m_x1 - p_src->m_x0 + 1);
	scale.m_y = FixedDiv16(scale.m_y, p_src->m_y1 - p_src->m_y0 + 1);
	ScaleRectAboutCenter(p_src, p_dst, scale);
	return p_dst;
}

// Outlines a pane.
// FUNCTION: MW2 0x100570e9
// FUNCTION: MW2GBL 0x10008769
// FUNCTION: MW2PREMERCS 0x10024629
// FUNCTION: MW2MATROX 0x10071af9
// FUNCTION: MW23DFX 0x10006450
// FUNCTION: MW2ATI 0x10006dd0
// FUNCTION: MW2S3 0x10007540
// FUNCTION: MW2POWERVR 0x10005b10
void OutlinePane(PANE* p_target, MechS32 p_color)
{
	MechS32 width;
	MechS32 height;

	width = p_target->m_x1 - p_target->m_x0;
	height = p_target->m_y1 - p_target->m_y0;
	VFX_line_draw(p_target, 0, 0, width, 0, 0, PIXEL_COLOR(p_color));
	VFX_line_draw(p_target, width, 0, width, height, 0, PIXEL_COLOR(p_color));
	VFX_line_draw(p_target, width, height, 0, height, 0, PIXEL_COLOR(p_color));
	VFX_line_draw(p_target, 0, height, 0, 0, 0, PIXEL_COLOR(p_color));
}

// Draws a line across the pane under a line of text at p_pos.
// FUNCTION: MW2 0x1005718d
// FUNCTION: MW2GBL 0x1000880d
// FUNCTION: MW2PREMERCS 0x100246cd
// FUNCTION: MW2MATROX 0x10071bc1
// FUNCTION: MW23DFX 0x100064e0
// FUNCTION: MW2ATI 0x10006e60
// FUNCTION: MW2S3 0x100075d0
// FUNCTION: MW2POWERVR 0x10005ba0
void DrawRuleUnderRow(PANE* p_target, Point p_pos, void* p_font, MechS32 p_color)
{
	MechS32 height;
	MechS32 width;

	height = VFX_font_height(p_font);
	p_pos.m_x = 0;
	p_pos.m_y += height;
	width = p_target->m_x1 - p_target->m_x0 + 1;
	VFX_line_draw(p_target, p_pos.m_x, p_pos.m_y, width - 1, p_pos.m_y, 0, PIXEL_COLOR(p_color));
}

// Underlines text drawn at p_pos.
// FUNCTION: MW2 0x100571ea
// FUNCTION: MW2GBL 0x1000886a
// FUNCTION: MW2PREMERCS 0x1002472a
// FUNCTION: MW2MATROX 0x10071c27
// FUNCTION: MW23DFX 0x10006520
// FUNCTION: MW2ATI 0x10006ea0
// FUNCTION: MW2S3 0x10007610
// FUNCTION: MW2POWERVR 0x10005be0
void UnderlineText(PANE* p_target, MechChar* p_text, Point p_pos, void* p_font, MechS32 p_color)
{
	MechS32 width;
	MechS32 height;
	MechU32 i;

	width = 0;
	height = VFX_font_height(p_font);
	p_pos.m_y += height;
	for (i = 0; i < strlen(p_text); i++) {
		width += VFX_character_width(p_font, p_text[i]);
	}

	VFX_line_draw(p_target, p_pos.m_x, p_pos.m_y, p_pos.m_x + width - 1, p_pos.m_y, 0, PIXEL_COLOR(p_color));
}

// Draws a box around text drawn at p_pos.m_x, p_pos.m_y.
// FUNCTION: MW2 0x10057282
// FUNCTION: MW2GBL 0x100088fd
// FUNCTION: MW2PREMERCS 0x100247bd
// FUNCTION: MW2MATROX 0x10071cc8
// FUNCTION: MW23DFX 0x100065c0
// FUNCTION: MW2ATI 0x10006f40
// FUNCTION: MW2S3 0x100076b0
// FUNCTION: MW2POWERVR 0x10005c80
void BoxText(PANE* p_target, MechChar* p_text, Point p_pos, void* p_font, MechS32 p_color)
{
	MechS32 left;
	MechS32 top;
	MechS32 bottom;
	MechS32 right;
	MechS32 height;
	MechS32 width;
	MechU32 i;

	width = 0;
	height = VFX_font_height(p_font);
	for (i = 0; i < strlen(p_text); i++) {
		width += VFX_character_width(p_font, p_text[i]);
	}

	left = p_pos.m_x;
	top = p_pos.m_y - 1;
	right = p_pos.m_x + width;
	bottom = p_pos.m_y + height + 1;
	VFX_line_draw(p_target, left, top, right, top, 0, PIXEL_COLOR(p_color));
	VFX_line_draw(p_target, left, bottom, right, bottom, 0, PIXEL_COLOR(p_color));
	VFX_line_draw(p_target, left, top, left, bottom, 0, PIXEL_COLOR(p_color));
	VFX_line_draw(p_target, right, top, right, bottom, 0, PIXEL_COLOR(p_color));
}

// Draws text word-wrapped into a pane, inside the margins, until it runs out of lines.
// FUNCTION: MW2 0x10057396
// FUNCTION: MW2GBL 0x10008a0c
// FUNCTION: MW2PREMERCS 0x100248cc
// FUNCTION: MW2MATROX 0x10071e00
// FUNCTION: MW23DFX 0x100066c0
// FUNCTION: MW2ATI 0x10007040
// FUNCTION: MW2S3 0x100077b0
// FUNCTION: MW2POWERVR 0x10005d80
void DrawWrappedText(PANE* p_target, MechChar* p_text, void* p_font)
{
	MechS32 x;
	MechChar* line;
	Point origin;
	MechChar* end;
	MechS32 length;
	MechChar* breakAt;
	MechS32 lineHeight;
	MechChar* buffer;
	MechChar* p;
	MechS32 width;
	MechS32 height;

	if (p_target == NULL || p_text == NULL || p_font == NULL) {
		return;
	}

	length = strlen(p_text);
	if (length == 0) {
		return;
	}

	buffer = p = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, length + 1);
	end = buffer + length;
	strcpy(buffer, p_text);
	ScalePointToFrame(p_target, &g_textMargins, &origin);
	width = p_target->m_x1 - p_target->m_x0;
	height = p_target->m_y1 - p_target->m_y0;
	lineHeight = VFX_font_height(p_font);

	while (p <= end && origin.m_y < height) {
		line = p;
		x = origin.m_x;
		while (p <= end) {
			if (*p == '\n') {
				break;
			}

			x += VFX_character_width(p_font, *p);
			if (x > width) {
				break;
			}

			p++;
		}

		if (p <= end) {
			if (*p == '\n') {
				*p = '\0';
			}
			else {
				breakAt = p;
				while (p >= line && *p != ' ' && *p != '\t') {
					p--;
				}

				if (p < line) {
					p = breakAt;
					*p = '\0';
				}
				else {
					*p = '\0';
				}
			}
		}

		if (*line != '\0') {
			VFX_string_draw(p_target, origin.m_x, origin.m_y, p_font, line, g_textColors);
		}

		origin.m_y += lineHeight;
		p++;
	}

	HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, buffer);
}

// Sizes p_rect to fit a block of text, lines separated by newlines, plus the margins.
// FUNCTION: MW2 0x100575b9
// FUNCTION: MW2GBL 0x10008c15
// FUNCTION: MW2PREMERCS 0x10024ad5
// FUNCTION: MW2MATROX 0x10072023
// FUNCTION: MW23DFX 0x10006860
// FUNCTION: MW2ATI 0x100071e0
// FUNCTION: MW2S3 0x10007950
// FUNCTION: MW2POWERVR 0x10005f20
PANE* FitRectToText(MechChar* p_text, void* p_font, PANE* p_rect)
{
	MechS32 lineWidth;
	MechS32 lineHeight;
	MechChar* c;
	MechS32 maxWidth;
	MechS32 height;
	MechChar ch;

	maxWidth = 0;
	height = 0;
	lineWidth = 0;
	if (p_rect == NULL || p_text == NULL || p_font == NULL) {
		return NULL;
	}

	c = p_text;
	height = lineHeight = VFX_font_height(p_font);
	while ((ch = *c++) != '\0') {
		if (ch == '\n') {
			if (lineWidth > maxWidth) {
				maxWidth = lineWidth;
			}

			lineWidth = 0;
			height += lineHeight;
		}
		else {
			lineWidth += VFX_character_width(p_font, ch);
		}
	}

	if (lineWidth > maxWidth) {
		maxWidth = lineWidth;
	}

	p_rect->m_x0 = p_rect->m_y0 = 0;
	p_rect->m_x1 = FixedDiv16(maxWidth, 0x10000 - g_textMargins.m_x);
	p_rect->m_y1 = FixedDiv16(height, 0x10000 - g_textMargins.m_y);
	return p_rect;
}

// A pane and the colour PlotCenteredPixel draws into it.
typedef struct CenteredDraw {
	PANE* m_target; // 0x00
	MechU8 m_color; // 0x04
} CenteredDraw;

// Plots a pixel of p_draw's colour at (p_width / 2, -p_height / 2) from the centre of its target
// (16.16 fractions of the target), shows the frame, and returns FALSE if Esc was pressed.
// FUNCTION: MW2 0x100576e9
// FUNCTION: MW2GBL 0x10008d45
// FUNCTION: MW2PREMERCS 0x10024c05
MechS32 PlotCenteredPixel(CenteredDraw* p_draw, MechS32 p_width, MechS32 p_height)
{
	MechS32 result;
	PANE* target;
	Point pos;

	result = TRUE;
	if (!p_draw) {
		return result;
	}

	target = p_draw->m_target;
	if (!target) {
		return result;
	}

	pos.m_x = p_width;
	pos.m_y = p_height;
	pos.m_x = pos.m_x / 2 + 0x8000;
	pos.m_y = -(pos.m_y / 2) + 0x8000;
	ScalePointToFrame(target, &pos, &pos);
	VFX_pixel_write(target, pos.m_x, pos.m_y, p_draw->m_color);
#ifdef MW2_CENTERED_PIXEL_REFRESH
	// (sic) The early Mercenaries build calls the driver entry's variable itself (a direct call to
	// its address), not the function it holds: see VFX_pane_refresh's declaration above.
	VFX_pane_refresh(target, target->m_x0, target->m_y0, target->m_x1, target->m_y1);
#else
	if (g_windowActive) {
		g_currentRefreshMode->m_flip();
	}
#endif

	if (KeyboardPollKeyCode() == 0x1b) {
		result = FALSE;
	}

	return result;
}

// Draws a pulsing frame just inside a pane.
// FUNCTION: MW2 0x100577be
// FUNCTION: MW2GBL 0x10008e1a
// FUNCTION: MW2PREMERCS 0x10024ced
void DrawPulsingFrame(PANE* p_target)
{
	Point corner;

	if (g_currentClock - g_pulseTime >= 0x5a) {
		g_pulseTime = g_currentClock;
		g_pulseColor += g_pulseStep;
		if (g_pulseColor == 0xf0) {
			g_pulseStep = 1;
		}
		else if (g_pulseColor == 0xf7) {
			g_pulseStep = g_pulseStep * -1;
		}
	}

	g_pulseInset %= 2;
	g_pulseInset++;
	corner.m_x = p_target->m_x1 - g_pulseInset;
	corner.m_y = p_target->m_y1 - g_pulseInset;
	VFX_rectangle_hash(p_target, g_pulseInset, g_pulseInset, corner.m_x, corner.m_y, g_pulseColor);
}

// Tiles a pane with a shape frame.
// FUNCTION: MW2 0x10057896
// FUNCTION: MW2GBL 0x10008ef2
// FUNCTION: MW2PREMERCS 0x10024dc5
// FUNCTION: MW2MATROX 0x10072153
// FUNCTION: MW23DFX 0x10006960
// FUNCTION: MW2ATI 0x100072e0
// FUNCTION: MW2S3 0x10007a50
// FUNCTION: MW2POWERVR 0x10006020
void TilePane(PANE* p_target, void* p_shape, MechS32 p_frame)
{
	MechS32 size;
	MechS32 tileWidth;
	MechS32 tileHeight;
	MechS32 columns;
	MechS32 rows;
	MechS32 row;
	MechS32 column;
	MechS32 x;
	MechS32 y;

	x = 0;
	y = 0;
	if (p_target == NULL || p_shape == NULL) {
		return;
	}

	size = VFX_shape_bounds(p_shape, p_frame);
	tileWidth = size >> 16;
	tileHeight = size & 0xffff;
	columns = (p_target->m_x1 - p_target->m_x0 + tileWidth) / tileWidth;
	rows = (p_target->m_y1 - p_target->m_y0 + tileHeight) / tileHeight;
	for (row = 0; row < rows; row++) {
		for (column = 0; column < columns; column++) {
			VFX_shape_draw(p_target, p_shape, p_frame, x, y);
			x += tileWidth;
		}

		x = 0;
		y += tileHeight;
	}
}

// The Matrox edition's slopes are floats: a product or a quotient with one converts to an integer.
#ifdef MW2_FLOAT_SCALARS
#define SLOPE_DIV(a, b) ((MechS32) ((a) / (b)))
#define SLOPE_MUL(a, b) ((MechS32) ((a) * (b)))
#else
#define SLOPE_DIV(a, b) FixedDiv16(a, b)
#define SLOPE_MUL(a, b) FixedMul16(a, b)
#endif

// Returns 1 if the line through (0, 0) and (p_dx, p_dy) is too steep for a 16.16 slope,
// otherwise 0 with the slope in p_slope.
// FUNCTION: MW2 0x1005798d
// FUNCTION: MW2GBL 0x10008fe9
// FUNCTION: MW2PREMERCS 0x10024ebc
// FUNCTION: MW2MATROX 0x1007224a
// FUNCTION: MW23DFX 0x10006a20
// FUNCTION: MW2ATI 0x100073a0
// FUNCTION: MW2S3 0x10007b10
// FUNCTION: MW2POWERVR 0x100060e0
MechS32 GetLineSlope(MechScalar p_dx, MechScalar p_dy, MechScalar* p_slope)
{
	MechS32 steep;

#ifdef MW2_FLOAT_SCALARS
	steep = !FIXED_IS_NONZERO(p_dx);
#else
	if (p_dx == 0 || p_dy / p_dx > 0x7fff || p_dy / p_dx < -0x8000) {
		steep = 1;
	}
	else {
		steep = 0;
	}
#endif

	if (!steep) {
#ifdef MW2_FLOAT_SCALARS
		*p_slope = p_dy / p_dx;
#else
		*p_slope = FixedDiv16(p_dy, p_dx);
#endif
	}

	return steep;
}

// Where the needle from the center of a gauge rectangle towards p_point leaves the rectangle.
// FUNCTION: MW2 0x10057a03
// FUNCTION: MW2GBL 0x1000905f
// FUNCTION: MW2PREMERCS 0x10024f32
// FUNCTION: MW2MATROX 0x100722b1
// FUNCTION: MW23DFX 0x10006a60
// FUNCTION: MW2ATI 0x100073e0
// FUNCTION: MW2S3 0x10007b40
// FUNCTION: MW2POWERVR 0x10006120
Point* GetRectNeedleToward(PANE* p_target, Point* p_point, Point* p_out)
{
	GaugeQuadrant quadrant;
	MechScalar slope;
	Point half;
	MechS32 dx;
	MechS32 dy;

	half.m_x = (p_target->m_x1 - p_target->m_x0 + 1) >> 1;
	half.m_y = (p_target->m_y1 - p_target->m_y0 + 1) >> 1;
	quadrant.m_value = 0;

	dx = half.m_x - p_point->m_x;
	if (dx >= 0) {
		quadrant.m_bits.m_left = 1;
	}

	dy = half.m_y - p_point->m_y;
	if (dy >= 0) {
		quadrant.m_bits.m_up = 1;
	}

	quadrant.m_bits.m_steep = GetLineSlope(dx, dy, &slope);
	GetRectEdgeAtSlope(&half, quadrant, slope, p_out);
	return p_out;
}

// Where the needle from the center of a gauge rectangle at the heading p_angle (16.16 degrees)
// leaves the rectangle.
// FUNCTION: MW2 0x10057ac4
// FUNCTION: MW2GBL 0x10009120
// FUNCTION: MW2PREMERCS 0x10024ff3
// FUNCTION: MW2MATROX 0x10072388
// FUNCTION: MW23DFX 0x10006b10
// FUNCTION: MW2ATI 0x10007490
// FUNCTION: MW2S3 0x10007bf0
// FUNCTION: MW2POWERVR 0x100061d0
Point* GetRectNeedleAt(PANE* p_target, MechScalar p_angle, Point* p_out)
{
	GaugeQuadrant quadrant;
	MechScalar slope;
	Point half;
	MechScalar dx;
	MechScalar dy;

#ifdef MW2_FLOAT_SCALARS
	p_angle = fmod(fmod(p_angle, 360.0) + 360.0, 360.0);
#else
	p_angle = (p_angle % 0x1680000 + 0x1680000) % 0x1680000;
#endif
	half.m_x = (p_target->m_x1 - p_target->m_x0 + 1) >> 1;
	half.m_y = (p_target->m_y1 - p_target->m_y0 + 1) >> 1;
	quadrant.m_value = 0;

	if (p_angle >= FIXED_CONST(90) && p_angle <= FIXED_CONST(270)) {
		quadrant.m_bits.m_left = 1;
	}
	else {
		quadrant.m_bits.m_left = 0;
	}

#ifdef MW2_CONDITIONAL_EXPRESSIONS
	quadrant.m_bits.m_up = p_angle <= FIXED_CONST(180);
#else
	if (p_angle <= FIXED_CONST(180)) {
		quadrant.m_bits.m_up = 1;
	}
	else {
		quadrant.m_bits.m_up = 0;
	}
#endif

#ifdef MW2_FLOAT_SCALARS
	dx = FixedCos(p_angle);
	dy = FixedSin(p_angle);
	dy = dy * g_eyepoint->m_pixelAspect;
#else
	dx = FixedCos(p_angle) >> 13;
	dy = FixedSin(p_angle) >> 13;
	dy = FixedMul16(dy, g_eyepoint->m_pixelAspect);
#endif
	quadrant.m_bits.m_steep = GetLineSlope(dx, dy, &slope);
	slope = -slope;
	GetRectEdgeAtSlope(&half, quadrant, slope, p_out);
	return p_out;
}

// Where a line from the center of a rectangle (p_half: its half size) leaves it, for the
// slope p_slope and the direction bits of p_quadrant (GetRectNeedleToward).
// FUNCTION: MW2 0x10057bf3
// FUNCTION: MW2GBL 0x1000924f
// FUNCTION: MW2PREMERCS 0x10025122
// FUNCTION: MW2MATROX 0x100724c7
// FUNCTION: MW23DFX 0x10006c20
// FUNCTION: MW2ATI 0x100075a0
// FUNCTION: MW2S3 0x10007d00
// FUNCTION: MW2POWERVR 0x100062e0
Point* GetRectEdgeAtSlope(Point* p_half, GaugeQuadrant p_quadrant, MechScalar p_slope, Point* p_out)
{
	MechS32 height;
	MechS32 width;
	MechScalar ratio;
	MechScalar negRatio;
	Point result;

	width = p_half->m_x * 2;
	height = p_half->m_y * 2;
	if (p_half->m_x == 0) {
		ratio = 0;
	}
	else {
#ifdef MW2_FLOAT_SCALARS
		ratio = (MechScalar) p_half->m_y / p_half->m_x;
#else
		ratio = FixedDiv16(p_half->m_y, p_half->m_x);
#endif
	}
	negRatio = -ratio;

	switch (p_quadrant.m_value) {
	case 3:
		if (ratio < p_slope) {
			result.m_y = 0;
			result.m_x = p_half->m_x - SLOPE_DIV(p_half->m_y, p_slope);
		}
		else {
			result.m_x = 0;
			result.m_y = p_half->m_y - SLOPE_MUL(p_half->m_x, p_slope);
		}
		break;
	case 2:
		if (p_slope < negRatio) {
			result.m_y = 0;
			result.m_x = p_half->m_x - SLOPE_DIV(p_half->m_y, p_slope);
		}
		else {
			result.m_x = width;
			result.m_y = p_half->m_y + SLOPE_MUL(p_half->m_x, p_slope);
		}
		break;
	case 0:
		if (ratio < p_slope) {
			result.m_y = height;
			result.m_x = p_half->m_x + SLOPE_DIV(p_half->m_y, p_slope);
		}
		else {
			result.m_x = width;
			result.m_y = p_half->m_y + SLOPE_MUL(p_half->m_x, p_slope);
		}
		break;
	case 1:
		if (p_slope < negRatio) {
			result.m_y = height;
			result.m_x = p_half->m_x + SLOPE_DIV(p_half->m_y, p_slope);
		}
		else {
			result.m_x = 0;
			result.m_y = p_half->m_y - SLOPE_MUL(p_half->m_x, p_slope);
		}
		break;
	case 7:
		result.m_y = 0;
		result.m_x = p_half->m_x;
		break;
	case 5:
		result.m_y = height;
		result.m_x = p_half->m_x;
		break;
	default:
		result.m_y = 0;
		result.m_x = 0;
		break;
	}

	*p_out = result;
	return p_out;
}

// Draws the ellipse inscribed in a pane, corrected for the pixel aspect.
// FUNCTION: MW2 0x10057e56
// FUNCTION: MW2GBL 0x100094b2
// FUNCTION: MW2PREMERCS 0x10025385
// FUNCTION: MW2MATROX 0x100727aa
// FUNCTION: MW23DFX 0x10006e80
// FUNCTION: MW2ATI 0x10007800
// FUNCTION: MW2S3 0x10007ef0
// FUNCTION: MW2POWERVR 0x10006540
void DrawGaugeEllipse(PANE* p_target, MechS32 p_color)
{
	MechS32 centerX;
	MechS32 centerY;
	MechS32 radiusY;
	MechS32 radius;
#ifdef MW2_FLOAT_SCALARS
	centerX = (p_target->m_x1 - p_target->m_x0 + 1) >> 1;
	centerY = (p_target->m_y1 - p_target->m_y0 + 1) >> 1;
	radius = (p_target->m_x1 - p_target->m_x0 + 1) / 2 - 1;
	radiusY = (MechS32) (radius * g_eyepoint->m_pixelAspect);
#else
	MechS32 aspect;

	aspect = g_eyepoint->m_pixelAspect;
	centerX = (p_target->m_x1 - p_target->m_x0 + 1) >> 1;
	centerY = (p_target->m_y1 - p_target->m_y0 + 1) >> 1;
	radius = (p_target->m_x1 - p_target->m_x0 + 1) / 2 - 1;
	radiusY = FixedMul16(radius, aspect);
#endif
#ifdef MW2_VFX16
	VFX_ellipse_draw(p_target, centerX, centerY, radius, radiusY, PIXEL_COLOR(p_color));
#else
	VFX_ellipse_draw(p_target, centerX, centerY, radius, radiusY, p_color);
#endif
}

#ifdef MW2_SCALED_GAUGE_ELLIPSES
// DrawGaugeEllipse at p_percent (16.16) of the pane's size.
// FUNCTION: MW2PREMERCS 0x1002540b
void DrawScaledGaugeEllipse(PANE* p_target, MechS32 p_color, MechU32 p_percent)
{
	MechS32 aspect;
	MechS32 centerX;
	MechS32 centerY;
	MechS32 radius;
	MechS32 radiusY;
	MechS32 scale;

	aspect = g_eyepoint->m_pixelAspect;
	centerX = (p_target->m_x1 - p_target->m_x0 + 1) >> 1;
	centerY = (p_target->m_y1 - p_target->m_y0 + 1) >> 1;
	radius = (p_target->m_x1 - p_target->m_x0 + 1) / 2 - 1;
	scale = FixedDiv16(p_percent, FIXED_CONST(100));
	radius = FixedMul16(radius, scale);
	radiusY = FixedMul16(radius, aspect);
	VFX_ellipse_draw(p_target, centerX, centerY, radius, radiusY, p_color);
}

// The same ellipse, filled.
// FUNCTION: MW2PREMERCS 0x100254b8
void FillScaledGaugeEllipse(PANE* p_target, MechS32 p_color, MechU32 p_percent)
{
	MechS32 aspect;
	MechS32 centerX;
	MechS32 centerY;
	MechS32 radius;
	MechS32 radiusY;
	MechS32 scale;

	aspect = g_eyepoint->m_pixelAspect;
	centerX = (p_target->m_x1 - p_target->m_x0 + 1) >> 1;
	centerY = (p_target->m_y1 - p_target->m_y0 + 1) >> 1;
	radius = (p_target->m_x1 - p_target->m_x0 + 1) / 2 - 1;
	scale = FixedDiv16(p_percent, FIXED_CONST(100));
	radius = FixedMul16(radius, scale);
	radiusY = FixedMul16(radius, aspect);
	VFX_ellipse_fill(p_target, centerX, centerY, radius, radiusY, p_color);
}

#endif
// Fills the part of the ellipse inscribed in a pane that lies in p_rect.
// FUNCTION: MW2 0x10057edc
// FUNCTION: MW2GBL 0x10009538
// FUNCTION: MW2PREMERCS 0x10025565
void FillGaugeEllipse(PANE* p_target, Rect* p_rect, MechS32 p_color)
{
	PANE clip;
	MechS32 centerX;
	MechS32 centerY;
	MechS32 radiusY;
	MechS32 radius;
	MechS32 aspect;

	aspect = g_eyepoint->m_pixelAspect;
	centerX = (p_target->m_x1 - p_target->m_x0 + 1) >> 1;
	centerY = (p_target->m_y1 - p_target->m_y0 + 1) >> 1;
	radius = (p_target->m_x1 - p_target->m_x0 + 1) / 2 - 1;
	radiusY = FixedMul16(radius, aspect);
	clip.m_window = p_target->m_window;
	clip.m_x0 = p_target->m_x0 + p_rect->m_left;
	clip.m_y0 = p_target->m_y0 + p_rect->m_top;
	clip.m_x1 = p_target->m_x0 + p_rect->m_right;
	clip.m_y1 = p_target->m_y0 + p_rect->m_bottom;
	centerX -= p_rect->m_left;
	centerY -= p_rect->m_top;
	VFX_ellipse_fill(&clip, centerX, centerY, radius, radiusY, p_color);
}

// Tests whether a point lies inside the ellipse inscribed in a pane.
// The Matrox edition takes the point as a Point and divides by the float aspect.
// FUNCTION: MW2 0x10057fbe
// FUNCTION: MW2GBL 0x1000961a
// FUNCTION: MW2PREMERCS 0x10025647
// FUNCTION: MW2MATROX 0x10072834
// FUNCTION: MW23DFX 0x10006ef0
// FUNCTION: MW2ATI 0x10007870
// FUNCTION: MW2S3 0x10007f60
// FUNCTION: MW2POWERVR 0x100065b0
#ifdef MW2_FLOAT_SCALARS
MechS32 IsInsideGaugeEllipse(PANE* p_target, Point* p_point)
#else
MechS32 IsInsideGaugeEllipse(PANE* p_target, MechS32 p_x, MechS32 p_y)
#endif
{
	MechS32 centerX;
	MechS32 centerY;
	MechS32 radiusSquared;
	MechS32 dx;
	MechS32 dy;
	MechS32 distanceSquared;
#ifndef MW2_FLOAT_SCALARS
	MechS32 aspect;

	aspect = g_eyepoint->m_pixelAspect;
#endif
	centerX = (p_target->m_x1 - p_target->m_x0 + 1) >> 1;
	centerY = (p_target->m_y1 - p_target->m_y0 + 1) >> 1;
	radiusSquared = (p_target->m_x1 - p_target->m_x0 + 1) / 2 - 1;
	radiusSquared = radiusSquared * radiusSquared;
#ifdef MW2_FLOAT_SCALARS
	dx = p_point->m_x - centerX;
	dy = (p_point->m_y - centerY) / g_eyepoint->m_pixelAspect;
#else
	dx = p_x - centerX;
	dy = FixedDiv16(p_y - centerY, aspect);
#endif
	distanceSquared = dy * dy + dx * dx;
	return distanceSquared <= radiusSquared;
}

// Where the needle of the gauge ellipse towards p_point ends.
// FUNCTION: MW2 0x1005806a
// FUNCTION: MW2GBL 0x100096c6
// FUNCTION: MW2PREMERCS 0x100256f3
// FUNCTION: MW2MATROX 0x100728f3
// FUNCTION: MW23DFX 0x10006f70
// FUNCTION: MW2ATI 0x100078f0
// FUNCTION: MW2S3 0x10007fd0
// FUNCTION: MW2POWERVR 0x10006630
Point* GetEllipseNeedleToward(PANE* p_target, Point* p_point, Point* p_out)
{
	MechScalar angle;
	GaugeQuadrant quadrant;
	Point half;
	MechS32 dx;
	MechS32 dy;

	half.m_x = (p_target->m_x1 - p_target->m_x0 + 1) >> 1;
	half.m_y = (p_target->m_y1 - p_target->m_y0 + 1) >> 1;
	quadrant.m_value = 0;

	dx = half.m_x - p_point->m_x;
	if (dx >= 0) {
		quadrant.m_bits.m_left = 1;
	}

	dy = half.m_y - p_point->m_y;
	if (dy >= 0) {
		quadrant.m_bits.m_up = 1;
	}

	if (dx == 0 || dy / dx > 0x7fff || dy / dx < -0x8000) {
		quadrant.m_bits.m_steep = 1;
	}
	else {
		quadrant.m_bits.m_steep = 0;
	}

#ifdef MW2_FLOAT_SCALARS
	dy = dy / g_eyepoint->m_pixelAspect;
#else
	dy = FixedDiv16(dy, g_eyepoint->m_pixelAspect);
#endif
	angle = FixedAtan2(dy, dx);
	GetEllipseEdgeAtAngle(p_target, &half, quadrant, angle, p_out);
	return p_out;
}

// Where the needle of the gauge ellipse at the heading p_angle (16.16 degrees) ends.
// FUNCTION: MW2 0x1005816f
// FUNCTION: MW2GBL 0x100097cb
// FUNCTION: MW2PREMERCS 0x100257f8
// FUNCTION: MW2MATROX 0x10072a22
// FUNCTION: MW23DFX 0x10007070
// FUNCTION: MW2ATI 0x100079f0
// FUNCTION: MW2S3 0x100080b0
// FUNCTION: MW2POWERVR 0x10006730
Point* GetEllipseNeedleAt(PANE* p_target, MechScalar p_angle, Point* p_out)
{
	MechScalar angle;
	GaugeQuadrant quadrant;
	Point half;
	MechScalar dx;
	MechScalar dy;

#ifdef MW2_FLOAT_SCALARS
	p_angle = fmod(fmod(p_angle, 360.0) + 360.0, 360.0);
#else
	p_angle = (p_angle % 0x1680000 + 0x1680000) % 0x1680000;
#endif
	half.m_x = (p_target->m_x1 - p_target->m_x0 + 1) >> 1;
	half.m_y = (p_target->m_y1 - p_target->m_y0 + 1) >> 1;
	quadrant.m_value = 0;

	if (p_angle >= FIXED_CONST(90) && p_angle <= FIXED_CONST(270)) {
		quadrant.m_bits.m_left = 1;
	}
	else {
		quadrant.m_bits.m_left = 0;
	}

#ifdef MW2_CONDITIONAL_EXPRESSIONS
	quadrant.m_bits.m_up = p_angle <= FIXED_CONST(180);
#else
	if (p_angle <= FIXED_CONST(180)) {
		quadrant.m_bits.m_up = 1;
	}
	else {
		quadrant.m_bits.m_up = 0;
	}
#endif

#ifdef MW2_FLOAT_SCALARS
	dx = FixedCos(p_angle);
	dy = FixedSin(p_angle);
	dy = dy * g_eyepoint->m_pixelAspect;
#ifdef MW2_CONDITIONAL_EXPRESSIONS
	quadrant.m_bits.m_steep = !FIXED_IS_NONZERO(dx);
#else
	if (!FIXED_IS_NONZERO(dx)) {
		quadrant.m_bits.m_steep = 1;
	}
	else {
		quadrant.m_bits.m_steep = 0;
	}
#endif
#else
	dx = FixedCos(p_angle) >> 13;
	dy = FixedSin(p_angle) >> 13;
	dy = FixedMul16(dy, g_eyepoint->m_pixelAspect);
	if (dx == 0 || dy / dx > 0x7fff || dy / dx < -0x8000) {
		quadrant.m_bits.m_steep = 1;
	}
	else {
		quadrant.m_bits.m_steep = 0;
	}
#endif

	angle = FixedAtan2(dy, -dx);
	GetEllipseEdgeAtAngle(p_target, &half, quadrant, angle, p_out);
	return p_out;
}

// Where a needle of the gauge ellipse at p_angle ends, from p_center.
// FUNCTION: MW2 0x100582c4
// FUNCTION: MW2GBL 0x10009920
// FUNCTION: MW2PREMERCS 0x1002594d
// FUNCTION: MW2MATROX 0x10072b74
// FUNCTION: MW23DFX 0x100071a0
// FUNCTION: MW2ATI 0x10007b20
// FUNCTION: MW2S3 0x100081e0
// FUNCTION: MW2POWERVR 0x10006860
Point* GetEllipseEdgeAtAngle(
	PANE* p_target,
	Point* p_center,
	GaugeQuadrant p_quadrant,
	MechScalar p_angle,
	Point* p_out
)
{
	MechS32 radius;
	MechS32 radiusY;
	Point result;
	Point center;

	center = *p_center;
	radius = (p_target->m_x1 - p_target->m_x0 + 1) / 2 - 1;
#ifdef MW2_FLOAT_SCALARS
	radiusY = radius * g_eyepoint->m_pixelAspect;
#else
	radiusY = FixedMul16(radius, g_eyepoint->m_pixelAspect);
#endif
	radius--;
	radiusY--;

	switch (p_quadrant.m_value) {
	case 0:
	case 1:
	case 2:
	case 3:
#ifdef MW2_FLOAT_SCALARS
		result.m_x = center.m_x - (MechS32) (radius * FixedCos(p_angle));
		result.m_y = center.m_y - (MechS32) (radiusY * FixedSin(p_angle));
#else
		result.m_x = center.m_x - (FixedMul16(radius, FixedCos(p_angle)) >> 13);
		result.m_y = center.m_y - (FixedMul16(radiusY, FixedSin(p_angle)) >> 13);
#endif
		break;
	case 7:
		result.m_y = center.m_y - radiusY;
		result.m_x = center.m_x;
		break;
	case 5:
		result.m_y = center.m_y + radiusY;
		result.m_x = center.m_x;
		break;
	default:
		result.m_y = 0;
		result.m_x = 0;
		break;
	}

	*p_out = result;
	return p_out;
}
