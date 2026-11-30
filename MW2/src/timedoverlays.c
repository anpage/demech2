#include "timedoverlays.h"

#include "clock.h"
#include "decomp.h"
#include "loadres.h"
#include "menu.h"
#include "mw2prj.h"
#include "palette.h"
#include "point.h"
#include "render.h"
#include "screenscale.h"
#include "setres.h"
#include "targeting.h"
#include "timedoverlay.h"
#include "types.h"

#include <string.h>

#ifdef MW2_VFX16
#include "accel/vfx16.h"
#endif

DECOMP_SIZE_ASSERT(TimedOverlay, 0x24)

// GLOBAL: MW2 0x100adee0
// GLOBAL: MW2GBL 0x1009b0b0
// GLOBAL: MW2PREMERCS 0x100ae7a0
// GLOBAL: MW2MATROX 0x100b10c8
// GLOBAL: MW23DFX 0x10249820
// GLOBAL: MW2ATI 0x1017d6c8
// GLOBAL: MW2S3 0x10076530
// GLOBAL: MW2POWERVR 0x101a8698
PANE g_topMessagePane = {&g_mainPixelBuffer, 0, 0, 0x10000, 0x10000};

// GLOBAL: MW2 0x100adef4
// GLOBAL: MW2GBL 0x1009b0c4
// GLOBAL: MW2PREMERCS 0x100ae7b4
// GLOBAL: MW2MATROX 0x100b10dc
// GLOBAL: MW23DFX 0x10249834
// GLOBAL: MW2ATI 0x1017d6dc
// GLOBAL: MW2S3 0x10076544
// GLOBAL: MW2POWERVR 0x101a86ac
undefined4 g_unk0x100adef4 = 0;

// GLOBAL: MW2 0x100adef8
// GLOBAL: MW2GBL 0x1009b0c8
// GLOBAL: MW2PREMERCS 0x100ae7b8
// GLOBAL: MW2MATROX 0x100b10e0
// GLOBAL: MW23DFX 0x10249838
// GLOBAL: MW2ATI 0x1017d6e0
// GLOBAL: MW2S3 0x10076548
// GLOBAL: MW2POWERVR 0x101a86b0
PANE g_bottomMessagePane = {&g_mainPixelBuffer, 0, 0, 0x10000, 0x10000};

// GLOBAL: MW2 0x100adf0c
// GLOBAL: MW2GBL 0x1009b0dc
// GLOBAL: MW2PREMERCS 0x100ae7cc
// GLOBAL: MW2MATROX 0x100b10f4
// GLOBAL: MW23DFX 0x1024984c
// GLOBAL: MW2ATI 0x1017d6f4
// GLOBAL: MW2S3 0x1007655c
// GLOBAL: MW2POWERVR 0x101a86c4
undefined4 g_unk0x100adf0c = 0;

// GLOBAL: MW2 0x100c3360
// GLOBAL: MW2GBL 0x1015e010
// GLOBAL: MW2PREMERCS 0x10213a50
// GLOBAL: MW2MATROX 0x1012fa50
// GLOBAL: MW23DFX 0x10244d50
// GLOBAL: MW2ATI 0x10178b90
// GLOBAL: MW2S3 0x100844d0
// GLOBAL: MW2POWERVR 0x101a3710
static MechChar g_bottomMessageText[0x100];

// GLOBAL: MW2 0x100c3460
// GLOBAL: MW2GBL 0x1015e110
// GLOBAL: MW2PREMERCS 0x10213b50
// GLOBAL: MW2MATROX 0x1012fb50
// GLOBAL: MW23DFX 0x10244e50
// GLOBAL: MW2ATI 0x10178c90
// GLOBAL: MW2S3 0x100845d0
// GLOBAL: MW2POWERVR 0x101a3810
static MechChar g_topMessageText[0x100];

// The 3D editions' backgrounds are three shapes further on.
#ifdef MW2_MESSAGE_BACKGROUND_SHAPES
#define MESSAGE_BACKGROUND 0x4f
#else
#define MESSAGE_BACKGROUND 0x4c
#endif

// GLOBAL: MW2 0x100adf10
// GLOBAL: MW2GBL 0x1009b0e0
// GLOBAL: MW2PREMERCS 0x100ae7d0
// GLOBAL: MW2MATROX 0x100b10f8
// GLOBAL: MW23DFX 0x10249850
// GLOBAL: MW2ATI 0x1017d6f8
// GLOBAL: MW2S3 0x10076560
// GLOBAL: MW2POWERVR 0x101a86c8
TimedOverlay g_timedOverlays[2] = {
	{g_topMessageText, {0x28f, 0}, 0, 0, 1, MESSAGE_BACKGROUND, 0, &g_topMessagePane},
	{g_bottomMessageText, {0x28f, 0}, 0, 0, 1, MESSAGE_BACKGROUND, 0, &g_bottomMessagePane}
};

// Lays out the message boxes: scales their rectangles to the screen and to their background
// shapes, moves them to the top (the first) and bottom (the second) edge, and centers the
// text vertically.
// FUNCTION: MW2 0x1006ee60
// FUNCTION: MW2GBL 0x10003710
// FUNCTION: MW2PREMERCS 0x1001e120
// FUNCTION: MW2MATROX 0x10078690
// FUNCTION: MW23DFX 0x10002e40
// FUNCTION: MW2ATI 0x10002b20
// FUNCTION: MW2S3 0x1003f2d0
// FUNCTION: MW2POWERVR 0x100028d0
void LayoutMessageBoxes(void)
{
	MechS32 fontHeight;
	MechS32 sign;
	MechS32 dy;
	MechS32 dx;
	PANE* target;
	void* font;
	MechS32 i;
	TimedOverlay* overlay;
	void* shape;
	MechS32 height;

	for (i = 0; i < 2; i++) {
		overlay = &g_timedOverlays[i];
		target = overlay->m_target;
		ScaleRectToScreen(&g_mainPixelBuffer, target, target);
		shape = LoadCachedResource(g_mw2PrjHandle, overlay->m_background + HUD_ART_RESOLUTION, g_resTagShp, 0);
		if (shape != NULL) {
			FitRectToShape(target, target, shape, 0);
		}

		if (i == 0) {
			sign = -1;
		}
		else {
			sign = 1;
		}

		dx = -target->m_x0;
		dy = target->m_y0 * sign;
		target->m_x0 += dx;
		target->m_y0 += dy;
		target->m_x1 += dx;
		target->m_y1 += dy;
		ScalePointToFrame(target, &overlay->m_textPos, &overlay->m_textPos);

		font = LoadCachedResource(g_mw2PrjHandle, overlay->m_font + HUD_ART_RESOLUTION, g_resTagFont, 0);
		if (font != NULL) {
			height = target->m_y1 - target->m_y0 + 1;
			fontHeight = VFX_font_height(font);
			overlay->m_textPos.m_y = (height - fontHeight) / 2;
		}
	}
}

// Shows p_text in a free message box for p_duration ticks, or replaces the one of the lowest
// priority not above p_priority (of those, the one that expires last). Returns 1 if shown.
// FUNCTION: MW2 0x1006efd4
// FUNCTION: MW2GBL 0x10003884
// FUNCTION: MW2PREMERCS 0x1001e294
// FUNCTION: MW2MATROX 0x10078804
// FUNCTION: MW23DFX 0x10002f20
// FUNCTION: MW2ATI 0x10002c00
// FUNCTION: MW2S3 0x1003f3b0
// FUNCTION: MW2POWERVR 0x100029b0
MechS32 ShowInGameMessage(MechChar* p_text, MechS32 p_font, MechS32 p_duration, MechS32 p_priority)
{
	MechS32 result;
	MechS32 slot;
	MechS32 latest;
	MechS32 i;
	MechS32 done;
	MechS32 lowestPriority;
	TimedOverlay* overlay;

	done = FALSE;
	result = 0;
	slot = -1;
	lowestPriority = 0x29a;
	i = 0;
	while (!done) {
		if (!g_timedOverlays[i].m_active) {
			slot = i;
			done = TRUE;
		}
		else {
			if (g_timedOverlays[i].m_priority <= p_priority) {
				if (g_timedOverlays[i].m_priority < lowestPriority) {
					slot = i;
					lowestPriority = g_timedOverlays[i].m_priority;
					latest = g_timedOverlays[i].m_expireTime;
				}
				else if (g_timedOverlays[i].m_priority == lowestPriority && g_timedOverlays[i].m_expireTime > latest) {
					slot = i;
					latest = g_timedOverlays[i].m_expireTime;
				}
			}

			i++;
			if (i == 2) {
				done = TRUE;
			}
		}
	}

	if (slot != -1) {
		result = 1;
		overlay = &g_timedOverlays[slot];
		strncpy(overlay->m_text, p_text, 0xff);
		overlay->m_text[0xff] = '\0';
		overlay->m_active = 1;
		overlay->m_priority = p_priority;
		overlay->m_expireTime = p_duration + GetGameClock();
		if (p_font > 0) {
			overlay->m_font = p_font;
		}
		else {
			overlay->m_font = 1;
		}
	}

	return result;
}

// FUNCTION: MW2 0x1006f179
// FUNCTION: MW2GBL 0x10003a29
// FUNCTION: MW2PREMERCS 0x1001e439
// FUNCTION: MW2MATROX 0x100789a9
// FUNCTION: MW23DFX 0x10003010
// FUNCTION: MW2ATI 0x10002cf0
// FUNCTION: MW2S3 0x1003f4a0
// FUNCTION: MW2POWERVR 0x10002aa0
void DrawTimedOverlays(void)
{
	MechS32 i;
	TimedOverlay* overlay;
	void* font;
	void* background;

	for (i = 0; i < 2; i++) {
		overlay = &g_timedOverlays[i];
		if (overlay->m_active) {
			if (GetGameClock() < overlay->m_expireTime) {
				font = LoadCachedResource(g_mw2PrjHandle, overlay->m_font + HUD_ART_RESOLUTION, g_resTagFont, 0);
				if (font != NULL) {
					background =
						LoadCachedResource(g_mw2PrjHandle, overlay->m_background + HUD_ART_RESOLUTION, g_resTagShp, 0);
					if (background != NULL) {
						VFX_shape_draw(overlay->m_target, background, 0, 0, 0);
						VFX_string_draw(
							overlay->m_target,
							overlay->m_textPos.m_x,
							overlay->m_textPos.m_y,
							font,
							overlay->m_text,
							g_textColors
						);
#ifdef MW2_KEY_COLOR
						FUN_10088280(overlay->m_target);
#endif
					}
				}
			}
			else {
				g_timedOverlays[i].m_active = 0;
			}
		}
	}
}

// Draws text in a box sized to it, on a tiled background shape (p_background, -1 for none),
// at p_x, p_y or centered on the screen along an axis where that is negative.
// FUNCTION: MW2 0x1006f28f
// FUNCTION: MW2GBL 0x10003b3f
// FUNCTION: MW2PREMERCS 0x1001e54f
// FUNCTION: MW2MATROX 0x10078ace
// FUNCTION: MW23DFX 0x100030c0
// FUNCTION: MW2ATI 0x10002da0
// FUNCTION: MW2S3 0x1003f550
// FUNCTION: MW2POWERVR 0x10002b50
void DrawTextBox(MechS32 p_background, MechS32 p_font, MechChar* p_text, MechS32 p_x, MechS32 p_y)
{
	PANE centered;
	void* background;
	PANE rect;
	void* font;

	background = NULL;
	if (p_text == NULL) {
		return;
	}

	if (p_background != -1) {
		background = LoadCachedResource(g_mw2PrjHandle, p_background + HUD_ART_RESOLUTION, g_resTagShp, 0);
	}

	font = LoadCachedResource(g_mw2PrjHandle, p_font + HUD_ART_RESOLUTION, g_resTagFont, 0);
	if (font != NULL) {
		rect.m_window = &g_mainPixelBuffer;
		FitRectToText(p_text, font, &rect);
		if (p_x >= 0) {
			rect.m_x0 += p_x;
			rect.m_x1 += p_x;
		}
		else {
			centered = rect;
			CenterRectOnScreen(&g_mainPixelBuffer, &centered, &centered);
			rect.m_x0 = centered.m_x0;
			rect.m_x1 = centered.m_x1;
		}

		if (p_y >= 0) {
			rect.m_y0 += p_y;
			rect.m_y1 += p_y;
		}
		else {
			centered = rect;
			CenterRectOnScreen(&g_mainPixelBuffer, &centered, &centered);
			rect.m_y0 = centered.m_y0;
			rect.m_y1 = centered.m_y1;
		}

		if (background != NULL) {
			TilePane(&rect, background, 0);
		}

		DrawWrappedText(&rect, p_text, font);
#ifdef MW2_KEY_COLOR
		FUN_10088280(&rect);
#endif
	}
}

// Draws a TEXT resource, stored with each character negated (mod 256), as DrawTextBox does.
// FUNCTION: MW2 0x1006f3ea
// FUNCTION: MW2GBL 0x10003c98
// FUNCTION: MW2PREMERCS 0x1001e6aa
// FUNCTION: MW2MATROX 0x10078c33
// FUNCTION: MW23DFX 0x10003200
void DrawTextResourceBox(MechS32 p_background, MechS32 p_font, MechS32 p_id, MechS32 p_x, MechS32 p_y)
{
	MechChar* text;
	MechChar* c;
	MechS32 ch;

	text = LoadCachedResource(g_mw2PrjHandle, p_id, g_resTagText, 0);
	if (text != NULL) {
		c = text;
		while (*c != '\0') {
			ch = *c;
			ch = 0x100 - ch;
			*c = ch;
			c++;
		}

		DrawTextBox(p_background, p_font, text, p_x, p_y);
	}
}
