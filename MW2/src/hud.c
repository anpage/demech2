#include "hud.h"

#include "bargauges.h"
#include "cockpitpanel.h"
#include "config.h"
#include "decomp.h"
#include "environment.h"
#include "eyepoint.h"
#include "fixedfloat.h"
#include "fixedmul.h"
#include "geocache.h"
#include "loadres.h"
#include "muldiv.h"
#include "muldiv14.h"
#include "mw2prj.h"
#include "object.h"
#include "palette.h"
#include "players.h"
#include "polydraw.h"
#include "ray.h"
#include "render.h"
#include "screenscale.h"
#include "setres.h"
#include "shape.h"
#include "targeting.h"
#include "team.h"
#include "types.h"
#include "vfxa.h"
#include "view.h"
#include "weapondata.h"
#include "weapons.h"

#ifdef MW2_LOCK_BOXES
#include "clock.h"
#include "fixeddiv.h"
#include "fixedmul29.h"
#include "fixedtrig.h"
#endif

#ifdef MW2_VFX16
#include "accel/vfx16.h"
#endif

// The Matrox edition's HUD art numbers the compass's and the crosshair's shapes three further on.
#ifdef MW2_HUD_ART
#define HUD_SHAPE(id) ((id) + 3)
#else
#define HUD_SHAPE(id) (id)
#endif

// The compass's bearing marks are drawn with the Matrox edition's FUN_1001e01a.
#ifdef MW2_KEY_COLOR
#define DRAW_MARK_SHAPE FUN_1001e01a
#else
#define DRAW_MARK_SHAPE DrawPaneShape
#endif

// And the target markers six further on.
#ifdef MW2_HUD_ART
#define HUD_MARKER_SHAPE(id) ((id) + 6)
#else
#define HUD_MARKER_SHAPE(id) (id)
#endif

// The size of the altimeter's mark shape (InitHudGauges), which spaces its columns.
// GLOBAL: MW2 0x100a5ed0
// GLOBAL: MW2GBL 0x100b6930
// GLOBAL: MW2PREMERCS 0x100b2f18
// GLOBAL: MW2MATROX 0x100a4de8
// GLOBAL: MW23DFX 0x1024d0d8
// GLOBAL: MW2ATI 0x10181458
// GLOBAL: MW2S3 0x10060558
// GLOBAL: MW2POWERVR 0x101ac488
MechS32 g_altimeterMarkWidth = 0xf0f;

// GLOBAL: MW2 0x100a5ed4
// GLOBAL: MW2GBL 0x100b6934
// GLOBAL: MW2PREMERCS 0x100b2f1c
// GLOBAL: MW2MATROX 0x100a4dec
// GLOBAL: MW23DFX 0x1024d0dc
// GLOBAL: MW2ATI 0x1018145c
// GLOBAL: MW2S3 0x1006055c
// GLOBAL: MW2POWERVR 0x101ac48c
MechS32 g_altimeterMarkHeight = 0xd79;

// The altimeter's place, in 16.16 fractions of its gauge until InitHudGauges scales it.
// GLOBAL: MW2 0x100a5ed8
// GLOBAL: MW2GBL 0x100b6938
// GLOBAL: MW2PREMERCS 0x100b2f20
// GLOBAL: MW2MATROX 0x100a4df0
// GLOBAL: MW23DFX 0x1024d0e0
// GLOBAL: MW2ATI 0x10181460
// GLOBAL: MW2S3 0x10060560
// GLOBAL: MW2POWERVR 0x101ac490
Point g_altimeterOrigin = {0xb333, 0x8000};

// The compass's place, likewise.
// GLOBAL: MW2 0x100a5ee0
// GLOBAL: MW2GBL 0x100b6940
// GLOBAL: MW2PREMERCS 0x100b2f28
// GLOBAL: MW2MATROX 0x100a4df8
// GLOBAL: MW23DFX 0x1024d0e8
// GLOBAL: MW2ATI 0x10181468
// GLOBAL: MW2S3 0x10060568
// GLOBAL: MW2POWERVR 0x101ac498
Point g_compassOrigin = {0x8000, 0x6666};

#ifdef MW2_LOCK_BOXES
// A square closing in on a target the local player has just picked, turning as it shrinks (UpdateLockBox).
typedef struct LockBox {
	MechS32 m_x;          // 0x00 — its center, in pixels
	MechS32 m_y;          // 0x04
	MechS32 m_halfWidth;  // 0x08
	MechS32 m_halfHeight; // 0x0c — it is drawn while positive
	MechS32 m_shrinkRate; // 0x10 — 16.16 pixels a clock tick (InitHudGauges)
	MechS32 m_angle;      // 0x14 — in degrees
	undefined4 m_unk0x18; // 0x18
	MechS32 m_color;      // 0x1c — the target's side's
	undefined4 m_unk0x20; // 0x20
	MechS32 m_target;     // 0x24 — the target it closes in on
} LockBox;

DECOMP_SIZE_ASSERT(LockBox, 0x28)

// The box and the two places it was drawn at before, which trail it.
// GLOBAL: MW2PREMERCS 0x100b2f30
LockBox g_lockBox = {0, 0, 0, 0, 0, 0, 0, 0, 0xffffffff, 0};

// GLOBAL: MW2PREMERCS 0x100b2f58
LockBox g_lockBoxTrail = {0, 0, 0, 0, 0, 0, 0, 0, 0xffffffff, 0};

// GLOBAL: MW2PREMERCS 0x100b2f80
LockBox g_lockBoxTrail2 = {0, 0, 0, 0, 0, 0, 0, 0, 0xffffffff, 0};
#endif

// GLOBAL: MW2 0x100a5ee8
// GLOBAL: MW2GBL 0x100b6948
// GLOBAL: MW2PREMERCS 0x100b2fa8
// GLOBAL: MW2MATROX 0x100a4e00
// GLOBAL: MW23DFX 0x1024d0f0
// GLOBAL: MW2ATI 0x10181470
// GLOBAL: MW2S3 0x10060570
// GLOBAL: MW2POWERVR 0x101ac4a0
Point g_hudGaugePositions[6] = {{0x73, 0x10}, {8, 0x4a}, {4, 0x28}, {4, 0x4a}, {0, 0}, {0, 0}};

// The HUD's display options: the HUD itself, the crosshair, the target marker, the compass and
// the altimeter.
// GLOBAL: MW2 0x100a5f18
// GLOBAL: MW2GBL 0x100b6978
// GLOBAL: MW2PREMERCS 0x100b2fd8
// GLOBAL: MW2MATROX 0x100a4e30
// GLOBAL: MW23DFX 0x1024d120
// GLOBAL: MW2ATI 0x101814a0
// GLOBAL: MW2S3 0x100605a0
// GLOBAL: MW2POWERVR 0x101ac4d0
undefined4 g_showHud = 1;

// GLOBAL: MW2 0x100a5f1c
// GLOBAL: MW2GBL 0x100b697c
// GLOBAL: MW2PREMERCS 0x100b2fdc
// GLOBAL: MW2MATROX 0x100a4e34
// GLOBAL: MW23DFX 0x1024d124
// GLOBAL: MW2ATI 0x101814a4
// GLOBAL: MW2S3 0x100605a4
// GLOBAL: MW2POWERVR 0x101ac4d4
MechS32 g_showCrosshair = 1;

// GLOBAL: MW2 0x100a5f20
// GLOBAL: MW2GBL 0x100b6980
// GLOBAL: MW2PREMERCS 0x100b2fe0
// GLOBAL: MW2MATROX 0x100a4e38
// GLOBAL: MW23DFX 0x1024d128
// GLOBAL: MW2ATI 0x101814a8
// GLOBAL: MW2S3 0x100605a8
// GLOBAL: MW2POWERVR 0x101ac4d8
MechS32 g_showTargetMarker = 1;

// GLOBAL: MW2 0x100a5f24
// GLOBAL: MW2GBL 0x100b6984
// GLOBAL: MW2PREMERCS 0x100b2fe4
// GLOBAL: MW2MATROX 0x100a4e3c
// GLOBAL: MW23DFX 0x1024d12c
// GLOBAL: MW2ATI 0x101814ac
// GLOBAL: MW2S3 0x100605ac
// GLOBAL: MW2POWERVR 0x101ac4dc
MechS32 g_showCompass = 1;

// GLOBAL: MW2 0x100a5f2c
// GLOBAL: MW2GBL 0x100b698c
// GLOBAL: MW2PREMERCS 0x100b2fe8
// GLOBAL: MW2MATROX 0x100a4e44
// GLOBAL: MW23DFX 0x1024d134
// GLOBAL: MW2ATI 0x101814b4
// GLOBAL: MW2S3 0x100605b4
// GLOBAL: MW2POWERVR 0x101ac4e4
MechS32 g_showAltimeter = 1;

#ifdef MW2_NO_HUD_ALTIMETER
// The early Mercenaries build's, after g_showAltimeter: nothing refers to any of the three.
// GLOBAL: MW2PREMERCS 0x100b2fec
undefined4 g_unk0x100b2fec = 1;

// GLOBAL: MW2PREMERCS 0x100b2ff0
undefined4 g_unk0x100b2ff0 = 1;
#endif

#ifdef MW2_HUD_MARKER_LAG
// Set while the target marker has a place kept (DrawTargetMarker), and the kind of target it marks.
// GLOBAL: MW2POWERVR 0x101ac4ec
MechS32 g_hudMarkerKept = 0;

// GLOBAL: MW2POWERVR 0x101ac4f0
MechS32 g_hudMarkerKind = 0;
#endif

// The layout of the altimeter and the compass, from their shapes' extents (InitHudGauges).

// The climb and dive arrows' width and height, one object: DrawCompassMarkers adds the height ahead
// of g_compassOrigin.m_y, in the source's order, as the compiler leaves two struct members (a plain
// global goes after a member), and the pair stays together in every edition.
// GLOBAL: MW2 0x100be5a0
// GLOBAL: MW2GBL 0x100bb738
// GLOBAL: MW2PREMERCS 0x100cb0a8
// GLOBAL: MW2MATROX 0x100c1e58
// GLOBAL: MW23DFX 0x1007c3e0
// GLOBAL: MW2ATI 0x100713e0
// GLOBAL: MW2S3 0x1007c4f0
// GLOBAL: MW2POWERVR 0x1006f408
static Point g_compassArrowSize;

// GLOBAL: MW2 0x100be5a8
// GLOBAL: MW2GBL 0x100bb740
// GLOBAL: MW2PREMERCS 0x100cb0b0
// GLOBAL: MW2MATROX 0x100c1e50
// GLOBAL: MW23DFX 0x1007c3d8
// GLOBAL: MW2ATI 0x100713d8
// GLOBAL: MW2S3 0x1007c4f8
// GLOBAL: MW2POWERVR 0x1006f400
static MechS32 g_compassSideArrowWidth;

// GLOBAL: MW2 0x100be5ac
// GLOBAL: MW2GBL 0x100bb744
// GLOBAL: MW2PREMERCS 0x100cb0b4
// GLOBAL: MW2MATROX 0x100c1e54
// GLOBAL: MW23DFX 0x1007c3dc
// GLOBAL: MW2ATI 0x100713dc
// GLOBAL: MW2S3 0x1007c4fc
// GLOBAL: MW2POWERVR 0x1006f404
static MechS32 g_compassSideArrowHeight;

// GLOBAL: MW2 0x100be5b0
// GLOBAL: MW2GBL 0x100bb748
// GLOBAL: MW2PREMERCS 0x100cb0b8
// GLOBAL: MW2MATROX 0x100c1e48
// GLOBAL: MW23DFX 0x1007c3d0
// GLOBAL: MW2ATI 0x100713d0
// GLOBAL: MW2S3 0x1007c500
// GLOBAL: MW2POWERVR 0x1006f3f8
static MechS32 g_altimeterGroundX;

// GLOBAL: MW2 0x100be5b4
// GLOBAL: MW2GBL 0x100bb74c
// GLOBAL: MW2PREMERCS 0x100cb0bc
// GLOBAL: MW2MATROX 0x100c1e64
// GLOBAL: MW23DFX 0x1007c3ec
// GLOBAL: MW2ATI 0x100713ec
// GLOBAL: MW2S3 0x1007c504
// GLOBAL: MW2POWERVR 0x1006f418
static MechS32 g_altimeterTargetX;

// The altimeter's scale: pixels per 16.16 unit of height.
// GLOBAL: MW2 0x100be5b8
// GLOBAL: MW2GBL 0x100bb750
// GLOBAL: MW2PREMERCS 0x100cb0c0
// GLOBAL: MW2MATROX 0x100c1e6c
// GLOBAL: MW23DFX 0x1007c3f4
// GLOBAL: MW2ATI 0x100713f4
// GLOBAL: MW2S3 0x1007c508
// GLOBAL: MW2POWERVR 0x1006f428
static MechScalar g_altimeterScale;

// The compass's scale: pixels per degree, 16.16.
// GLOBAL: MW2 0x100be5bc
// GLOBAL: MW2GBL 0x100bb754
// GLOBAL: MW2PREMERCS 0x100cb0c4
// GLOBAL: MW2MATROX 0x100c1e44
// GLOBAL: MW23DFX 0x1007c3cc
// GLOBAL: MW2ATI 0x100713cc
// GLOBAL: MW2S3 0x1007c50c
// GLOBAL: MW2POWERVR 0x1006f3e4
static MechScalar g_compassScale;

// GLOBAL: MW2 0x100be5c0
// GLOBAL: MW2GBL 0x100bb758
// GLOBAL: MW2PREMERCS 0x100cb0c8
// GLOBAL: MW2MATROX 0x100c1e68
// GLOBAL: MW23DFX 0x1007c3f0
// GLOBAL: MW2ATI 0x100713f0
// GLOBAL: MW2S3 0x1007c510
// GLOBAL: MW2POWERVR 0x1006f41c
static MechS32 g_compassTapeAbove;

// GLOBAL: MW2 0x100be5c4
// GLOBAL: MW2GBL 0x100bb75c
// GLOBAL: MW2PREMERCS 0x100cb0cc
// GLOBAL: MW2MATROX 0x100c1e40
// GLOBAL: MW23DFX 0x1007c3c8
// GLOBAL: MW2ATI 0x100713c8
// GLOBAL: MW2S3 0x1007c514
// GLOBAL: MW2POWERVR 0x1006f3dc
static MechS32 g_altimeterLevelX;

// GLOBAL: MW2 0x100be5c8
// GLOBAL: MW2GBL 0x100bb760
// GLOBAL: MW2PREMERCS 0x100cb0d0
// GLOBAL: MW2MATROX 0x100c1e60
// GLOBAL: MW23DFX 0x1007c3e8
// GLOBAL: MW2ATI 0x100713e8
// GLOBAL: MW2S3 0x1007c518
// GLOBAL: MW2POWERVR 0x1006f410
static MechS32 g_compassTapeBelow;

#ifdef MW2_HUD_MARKER_LAG
// Where the target marker of a nav point was drawn, and its shape.
// GLOBAL: MW2POWERVR 0x1006f3e0
static MechS32 g_navMarkerX;

// GLOBAL: MW2POWERVR 0x1006f3f0
static MechS32 g_navMarkerY;

// GLOBAL: MW2POWERVR 0x1006f434
static MechS32 g_navMarkerShape;

// Where a player's brackets were drawn: their centre, their distance from it (negative: the arrow
// at the screen's edge, in g_playerBracketTopLeft) and their shapes.
// GLOBAL: MW2POWERVR 0x1006f3f4
static MechS32 g_playerBracketX;

// GLOBAL: MW2POWERVR 0x1006f430
static MechS32 g_playerBracketY;

// GLOBAL: MW2POWERVR 0x1006f3e8
static MechScalar g_playerBracketSize;

// GLOBAL: MW2POWERVR 0x1006f42c
static MechS32 g_playerBracketTopLeft;

// GLOBAL: MW2POWERVR 0x1006f3d0
static MechS32 g_playerBracketTopRight;

// GLOBAL: MW2POWERVR 0x1006f438
static MechS32 g_playerBracketBottomLeft;

// GLOBAL: MW2POWERVR 0x1006f3d4
static MechS32 g_playerBracketBottomRight;

// The same for an object's brackets.
// GLOBAL: MW2POWERVR 0x1006f420
static MechS32 g_objectBracketX;

// GLOBAL: MW2POWERVR 0x1006f3c8
static MechS32 g_objectBracketY;

// GLOBAL: MW2POWERVR 0x1006f414
static MechScalar g_objectBracketSize;

// GLOBAL: MW2POWERVR 0x1006f3cc
static MechS32 g_objectBracketTopLeft;

// GLOBAL: MW2POWERVR 0x1006f424
static MechS32 g_objectBracketTopRight;

// GLOBAL: MW2POWERVR 0x1006f3d8
static MechS32 g_objectBracketBottomLeft;

// GLOBAL: MW2POWERVR 0x1006f3ec
static MechS32 g_objectBracketBottomRight;
#endif

// Draws the HUD's overlays the display options enable: the compass and its target markers, the
// crosshair, the target marker and the altimeter, at the gauge positions.
// FUNCTION: MW2 0x10040b30
// FUNCTION: MW2GBL 0x1007eb80
// FUNCTION: MW2PREMERCS 0x10050fc0
void DrawHudAt(
	Mech* p_mech,
	MechScalar p_heading,
	MechScalar p_twist,
	MechScalar p_bearing,
	MechScalar p_twistBearing,
	MechScalar p_pitch,
	MechScalar p_distance
)
{
	if (!g_showHud) {
		return;
	}

	if (g_showCompass) {
		DrawCompass(g_hudGaugePositions[0].m_x, g_hudGaugePositions[0].m_y, p_heading, p_twist);
		DrawCompassMarkers(
			p_mech,
			g_hudGaugePositions[0].m_x,
			g_hudGaugePositions[0].m_y,
			p_bearing,
			p_twistBearing,
			p_pitch
		);
	}

	if (g_showCrosshair) {
		DrawCrosshair(p_mech, p_twistBearing, p_pitch, p_distance);
	}

	if (g_showTargetMarker) {
		DrawTargetMarker(p_mech);
	}
#ifndef MW2_NO_HUD_ALTIMETER

	if (g_showAltimeter) {
		DrawAltimeter(p_mech, g_hudGaugePositions[1].m_x, g_hudGaugePositions[1].m_y);
	}
#endif
}

// DrawHudAt with the overlays at their default places, and the crosshair only with
// p_drawCrosshair (the view is the cockpit's).
// FUNCTION: MW2 0x10040bfd
// FUNCTION: MW2GBL 0x1007ec4d
// FUNCTION: MW2PREMERCS 0x10051068
// FUNCTION: MW2MATROX 0x1001ca30
// FUNCTION: MW23DFX 0x10022230
// FUNCTION: MW2ATI 0x10022500
// FUNCTION: MW2S3 0x10001000
// FUNCTION: MW2POWERVR 0x10021530
void DrawHud(
	Mech* p_mech,
	MechScalar p_heading,
	MechScalar p_twist,
	MechScalar p_bearing,
	MechScalar p_twistBearing,
	MechScalar p_pitch,
	MechScalar p_distance,
	MechS32 p_drawCrosshair
)
{
	if (!g_showHud) {
		return;
	}

	if (g_showCompass) {
		DrawCompass(0x73, 0x10, p_heading, p_twist);
		DrawCompassMarkers(p_mech, 0x73, 0x10, p_bearing, p_twistBearing, p_pitch);
	}

	if (p_drawCrosshair && g_showCrosshair) {
		DrawCrosshair(p_mech, p_twistBearing, p_pitch, p_distance);
	}

	if (g_showTargetMarker) {
		DrawTargetMarker(p_mech);
	}
#ifdef MW2_HUD_MARKER_LAG
	else {
		g_hudMarkerKept = 0;
	}
#endif

#ifndef MW2_NO_HUD_ALTIMETER
	if (g_showAltimeter) {
		DrawAltimeter(p_mech, 8, 0x4a);
	}
#endif
}

#ifndef MW2_NO_HUD_ALTIMETER
// Draws the altimeter: the mech's height, the height of m_player's mark (Player::m_unk0x74) and
// the height of the target, clamped to the gauge. p_x and p_y go unused.
// FUNCTION: MW2 0x10040cbc
// FUNCTION: MW2GBL 0x1007ed0c
// FUNCTION: MW2MATROX 0x1001caef
// FUNCTION: MW23DFX 0x100222e0
// FUNCTION: MW2ATI 0x100225b0
// FUNCTION: MW2S3 0x100010b0
// FUNCTION: MW2POWERVR 0x100215e0
void DrawAltimeter(Mech* p_mech, MechS32 p_x, MechS32 p_y)
{
	CockpitPanel* gauge;
	MechScalar height;
	Mech* mech;
	MechS32 x;
	PANE* target;
	MechS32 y;
	MechS32 mark;
	MechScalar unused;
	MechS32 shape;
	MechS32 level;
#ifdef MW2_FLOAT_SCALARS
	MechScalar objectY;
#endif

	gauge = g_cockpitPanels[c_panelAltimeter];
	target = g_cockpitPanels[c_panelAltimeter]->m_target;
	height = p_mech->m_player->m_position.m_y - p_mech->m_height;
#ifdef MW2_FLOAT_SCALARS
	level = (MechS32) ((height - 20100.0f) * g_altimeterScale / 100.0f) + g_altimeterOrigin.m_y;
#else
	level = (MulDiv64(g_altimeterScale, height - 20100, 100) >> 16) + g_altimeterOrigin.m_y;
#endif
#ifdef MW2_HUD_ART
	if (g_altimeterOrigin.m_y < level) {
		DrawPaneShape(g_altimeterOrigin.m_x, g_altimeterOrigin.m_y, 10, target);
	}
#else
	if (g_altimeterOrigin.m_y < level) {
		DrawPaneShape(g_altimeterOrigin.m_x, g_altimeterOrigin.m_y, 0x115, target);
	}
#endif

	DrawPaneShape(g_altimeterOrigin.m_x, level, 7, target);
	DrawPaneShape(g_altimeterLevelX, g_altimeterOrigin.m_y, 1, target);
#ifdef MW2_FLOAT_SCALARS
	mark = (MechS32) ((height - p_mech->m_player->m_groundHeight) * g_altimeterScale / 100.0f) + g_altimeterOrigin.m_y;
#else
	mark = (MulDiv64(g_altimeterScale, height - p_mech->m_player->m_groundHeight, 100) >> 16) + g_altimeterOrigin.m_y;
#endif
	DrawPaneShape(g_altimeterGroundX, mark, 4, target);
	if (!(p_mech->m_player->m_targetInfo.m_target & 0xf00) || (p_mech->m_player->m_targetInfo.m_target & 0x1000)) {
#ifdef MW2_KEY_COLOR
		FUN_10088280(target);
#endif
		return;
	}

	x = g_altimeterTargetX;
	if ((p_mech->m_player->m_targetInfo.m_target & 0xf00) == 0x200) {
		mech = g_players[p_mech->m_player->m_targetInfo.m_target & 0xff]->m_mech;
#ifdef MW2_FLOAT_SCALARS
		y = (MechS32) ((height - (mech->m_player->m_position.m_y - mech->m_height)) * g_altimeterScale / 100.0f) +
			g_altimeterOrigin.m_y;
#else
		y = (MulDiv64(g_altimeterScale, height - (mech->m_player->m_position.m_y - mech->m_height), 100) >> 16) +
			g_altimeterOrigin.m_y;
#endif
	}
	else if ((p_mech->m_player->m_targetInfo.m_target & 0xf00) == 0x400) {
#ifdef MW2_FLOAT_SCALARS
		GetStaticObjectPosition(
			g_gameThings[p_mech->m_player->m_targetInfo.m_target & 0xff].m_staticObject,
			&unused,
			&objectY,
			&unused
		);
		y = (MechS32) ((height - objectY) * g_altimeterScale / 100.0f) + g_altimeterOrigin.m_y;
#else
		GetStaticObjectPosition(
			g_gameThings[p_mech->m_player->m_targetInfo.m_target & 0xff].m_staticObject,
			&unused,
			&y,
			&unused
		);
		y = (MulDiv64(g_altimeterScale, height - y, 100) >> 16) + g_altimeterOrigin.m_y;
#endif
	}
	else if ((p_mech->m_player->m_targetInfo.m_target & 0xf00) == 0x100) {
#ifdef MW2_FLOAT_SCALARS
		y = (MechS32) ((height - g_navTable[p_mech->m_player->m_targetInfo.m_target & 0xff].m_position[1]) *
					   g_altimeterScale / 100.0f) +
			g_altimeterOrigin.m_y;
#else
		y = (MulDiv64(
				 g_altimeterScale,
				 height - g_navTable[p_mech->m_player->m_targetInfo.m_target & 0xff].m_position[1],
				 100
			 ) >>
			 16) +
			g_altimeterOrigin.m_y;
#endif
	}
	else {
		return;
	}

	if (y < 0) {
		y = 0;
		shape = HUD_SHAPE(0x25);
		x += g_altimeterMarkWidth;
	}
	else if (gauge->m_height < y) {
		y = gauge->m_height;
		shape = HUD_SHAPE(0x1c);
		x += g_altimeterMarkWidth;
	}
	else {
		shape = HUD_SHAPE(0x1f);
	}

	DrawShapeOverPane(x, y, shape, target);
#ifdef MW2_KEY_COLOR
	FUN_10088280(target);
#endif
}
#endif

// Lays out the altimeter and the compass from their shapes' extents. Each shape is released by
// its extent plus its id, not by the id it was loaded with.
// FUNCTION: MW2 0x10040f91
// FUNCTION: MW2GBL 0x1007efe1
// FUNCTION: MW2PREMERCS 0x1005110a
// FUNCTION: MW2MATROX 0x1001ce3d
// FUNCTION: MW23DFX 0x10022490
// FUNCTION: MW2ATI 0x10022760
// FUNCTION: MW2S3 0x10001260
// FUNCTION: MW2POWERVR 0x10021790
void InitHudGauges(void)
{
	void* shape;
	MechS32 height;
	MechS32 width;
	PANE* target;

	target = g_cockpitPanels[c_panelAltimeter]->m_target;
	ScalePointToFrame(target, &g_altimeterOrigin, &g_altimeterOrigin);
	shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + 1, g_resTagShp, 0);
	if (shape) {
		MechS32 extent;

		extent = VFX_shape_resolution(shape, 0);
		g_altimeterMarkWidth = extent >> 16;
		g_altimeterMarkHeight = extent & 0xffff;
		UnlockCachedResource(extent + 1, g_resTagShp);
	}

	g_altimeterLevelX = g_altimeterOrigin.m_x;
	g_altimeterGroundX = g_altimeterMarkWidth + g_altimeterLevelX;
	g_altimeterTargetX = g_altimeterMarkWidth + g_altimeterGroundX;
	shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + 7, g_resTagShp, 0);
	if (shape) {
		MechS32 extent;

		extent = VFX_shape_resolution(shape, 0);
		width = extent >> 16;
		height = extent & 0xffff;
		g_altimeterOrigin.m_x -= width;
		UnlockCachedResource(extent + 7, g_resTagShp);
#ifdef MW2_FLOAT_SCALARS
		g_altimeterScale = height / 232.0f;
#else
		g_altimeterScale = (height << 16) / 0xe8;
#endif
	}

	target = g_cockpitPanels[c_panelCompass]->m_target;
	ScalePointToFrame(target, &g_compassOrigin, &g_compassOrigin);
	shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + HUD_SHAPE(0x19), g_resTagShp, 0);
	if (shape) {
		MechS32 extent;

		extent = VFX_shape_resolution(shape, 0);
		width = extent >> 16;
		height = extent & 0xffff;
		UnlockCachedResource(extent + HUD_SHAPE(0x19), g_resTagShp);
#ifdef MW2_FLOAT_SCALARS
		g_compassScale = width / 360.0f;
#else
		g_compassScale = (width << 16) / 0x168;
#endif
	}

	shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + HUD_SHAPE(0x13), g_resTagShp, 0);
	if (shape) {
		MechS32 extent;
		MechS32 origin;

		extent = VFX_shape_resolution(shape, 0);
		origin = VFX_shape_origin(shape, 0);
		extent &= 0xffff;
		origin &= 0xffff;
		g_compassTapeBelow = extent - origin;
		g_compassTapeAbove = origin;
		UnlockCachedResource(extent + HUD_SHAPE(0x13), g_resTagShp);
	}

	shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + HUD_SHAPE(0x25), g_resTagShp, 0);
	if (shape) {
		MechS32 extent;

		extent = VFX_shape_resolution(shape, 0);
		g_compassArrowSize.m_x = extent >> 16;
		g_compassArrowSize.m_y = extent & 0xffff;
		UnlockCachedResource(extent + HUD_SHAPE(0x25), g_resTagShp);
	}

	shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + HUD_SHAPE(0x1f), g_resTagShp, 0);
	if (shape) {
		MechS32 extent;

		extent = VFX_shape_resolution(shape, 0);
		g_compassSideArrowWidth = extent >> 16;
		g_compassSideArrowHeight = extent & 0xffff;
		UnlockCachedResource(extent + HUD_SHAPE(0x1f), g_resTagShp);
	}
#ifdef MW2_LOCK_BOXES
	g_lockBox.m_shrinkRate = FixedDiv16(g_screenHalfHeight << 16, FIXED_CONST(50));
	g_lockBox.m_target = -1;
#endif
}

// Returns the HUD gauges' positions (the compass's, then the altimeter's).
// FUNCTION: MW2 0x100412c8
// FUNCTION: MW2GBL 0x1007f318
// FUNCTION: MW2PREMERCS 0x1005146c
// FUNCTION: MW2MATROX 0x1001d1a4
// FUNCTION: MW23DFX 0x10022700
Point* GetHudGaugePositions(void)
{
	return g_hudGaugePositions;
}

// Draws the crosshair at the end of the aim ray: for a selected weapon that follows its locked
// target, the locked shape when the target is in range and within 3 units and 3 degrees of the
// aim (returns TRUE then); otherwise the lock or guided-state shapes, or 0x67 without a ready
// weapon.
// FUNCTION: MW2 0x100412dd
// FUNCTION: MW2GBL 0x1007f32d
// FUNCTION: MW2PREMERCS 0x10051481
// FUNCTION: MW2MATROX 0x1001d1b9
// FUNCTION: MW23DFX 0x10022710
// FUNCTION: MW2ATI 0x100229d0
// FUNCTION: MW2S3 0x100014d0
// FUNCTION: MW2POWERVR 0x10021a00
MechS32 DrawCrosshair(Mech* p_mech, MechScalar p_bearing, MechScalar p_pitch, MechScalar p_distance)
{
	MechS32 x;
	MechS32 pitch;
	MechS32 shape;
	MechS32 shapeOut;
	MechS32 shapeIn;
	WeaponSlot* slot;
	WeaponDef* def;
	MechS32 range;
	MechS32 result;
	MechS32 y;

	result = FALSE;
	shape = HUD_SHAPE(0x76);
	slot = &p_mech->m_weapons[p_mech->m_selectedWeapon];
	def = &g_weaponDefs[slot->m_type];
	if (slot->m_state == 1) {
		if (def->m_shotType == 3) {
			shapeIn = HUD_SHAPE(0x6a);
			shapeOut = HUD_SHAPE(0x6d);
		}
		else {
			shapeOut = HUD_SHAPE(0x76);
			shapeIn = HUD_SHAPE(0x73);
		}

		if (def->m_guided == 0) {
			range = FIXED_FROM_INT(3);
			pitch = 3;
			if (p_mech->m_player->m_targetInfo.m_target && !(p_mech->m_player->m_targetInfo.m_target & 0x1100) &&
				def->m_shortRange < p_distance && def->m_longRange > p_distance && range > p_pitch &&
				-range < p_pitch && pitch > p_bearing && -pitch < p_bearing) {
				result = TRUE;
				shape = shapeIn;
			}
			else {
				shape = shapeOut;
			}
		}
		else if (p_mech->m_flags & 0x80) {
			shape = HUD_SHAPE(0x61);
		}
		else if (p_mech->m_flags & 0x8000) {
			shape = HUD_SHAPE(0x70);
		}
		else {
			shape = HUD_SHAPE(0x6d);
		}
	}
	else {
		shape = HUD_SHAPE(0x67);
	}

	if (!ProjectAimPoint(p_mech, &x, &y)) {
		return result;
	}

	DrawHudShape(x, y, shape);
	return result;
}

#ifdef MW2_LOCK_BOXES
// Marks p_mech's player's nav target (Player::m_navTargetInfo) as DrawTargetMarker marks its
// target.
// FUNCTION: MW2PREMERCS 0x10051652
void DrawNavTargetMarker(Mech* p_mech)
{
	MechS32 index;
	Player* player;
	MechScalar x;
	MechScalar y;
	MechScalar z;
	MechS32 onScreen;
	MechS32 offScreen;
	MechS32 target;
	Point point;

	player = p_mech->m_player;
	target = player->m_navTargetInfo.m_target;
	if (!target || target & 0x1000) {
		return;
	}

	index = target & 0xff;
	target &= 0xf00;
	switch (target) {
	case 0x200:
		DrawPlayerBrackets(g_players[index], GetPlayerSide(index));
		return;
	case 0x400:
		DrawObjectBrackets(index, GetLocalTargetObject(), GetThingSide(index));
		return;
	case 0x100:
		onScreen = HUD_MARKER_SHAPE(0xe5);
		offScreen = HUD_MARKER_SHAPE(0xeb);
		break;
	default:
		return;
	}

	x = player->m_navTargetInfo.m_position.m_x;
	y = player->m_navTargetInfo.m_position.m_y;
	z = player->m_navTargetInfo.m_position.m_z;
	if (ProjectWorldPoint(&x, &y, &z)) {
		DrawHudShape(x, y, onScreen);
	}
	else {
		point.m_x = x;
		point.m_y = y;
		GetRectNeedleToward(&g_currentPane, &point, &point);
		DrawHudShape(point.m_x, point.m_y, offScreen);
	}
}

// Turns (p_x, p_y) by p_angle degrees.
// FUNCTION: MW2PREMERCS 0x100517ca
void RotateHudPoint(MechS32* p_outX, MechS32* p_outY, MechS32 p_x, MechS32 p_y, MechS32 p_angle)
{
	MechScalar sin;
	MechScalar cos;

	if (p_angle) {
		p_x <<= 16;
		p_y <<= 16;
		sin = FixedSin(p_angle << 16);
		cos = FixedCos(p_angle << 16);
		*p_outX = FixedMul29(p_x, cos) - FixedMul29(p_y, sin);
		*p_outY = FixedMul29(p_y, cos) + FixedMul29(p_x, sin);
		*p_outX = *p_outX >> 16;
		*p_outY = *p_outY >> 16;
	}
	else {
		*p_outX = p_x;
		*p_outY = p_y;
	}
}

// FUNCTION: MW2PREMERCS 0x10051881
void DrawLockBox(LockBox* p_box)
{
	MechS32 y;
	MechS32 x;

	RotateHudPoint(&x, &y, -p_box->m_halfWidth, -p_box->m_halfHeight, p_box->m_angle);
	g_lineEndX = p_box->m_x + x;
	g_lineEndY = p_box->m_y + y;
	RotateHudPoint(&x, &y, p_box->m_halfWidth, -p_box->m_halfHeight, p_box->m_angle);
	DrawLineTo(p_box->m_x + x, p_box->m_y + y, p_box->m_color);
	RotateHudPoint(&x, &y, p_box->m_halfWidth, p_box->m_halfHeight, p_box->m_angle);
	DrawLineTo(p_box->m_x + x, p_box->m_y + y, p_box->m_color);
	RotateHudPoint(&x, &y, -p_box->m_halfWidth, p_box->m_halfHeight, p_box->m_angle);
	DrawLineTo(p_box->m_x + x, p_box->m_y + y, p_box->m_color);
	RotateHudPoint(&x, &y, -p_box->m_halfWidth, -p_box->m_halfHeight, p_box->m_angle);
	DrawLineTo(p_box->m_x + x, p_box->m_y + y, p_box->m_color);
}

// Closes the lock box in on target p_target at (p_x, p_y), starting it from the whole screen
// for a new target (in p_side's color), and draws it and its trail unless p_hidden. Returns
// whether the box has closed: the brackets show then (DrawPlayerBrackets, DrawObjectBrackets).
// FUNCTION: MW2PREMERCS 0x100519f7
MechS32 UpdateLockBox(MechS32 p_hidden, MechS32 p_target, MechS32 p_x, MechS32 p_y, MechS32 p_side)
{
	MechS32 step;

	if (g_lockBox.m_target != p_target) {
		g_lockBox.m_x = g_screenHalfWidth;
		g_lockBox.m_y = g_screenHalfHeight;
		g_lockBox.m_halfWidth = g_screenHalfHeight;
		g_lockBox.m_halfHeight = g_screenHalfHeight;
		g_lockBox.m_unk0x20 = 1;
		switch (p_side) {
		case 0:
			g_lockBox.m_color = 0xe;
			break;
		case 2:
			g_lockBox.m_color = 6;
			break;
		default:
			g_lockBox.m_color = 10;
			break;
		}

		g_lockBox.m_target = p_target;
		g_lockBoxTrail2 = g_lockBox;
		g_lockBoxTrail = g_lockBoxTrail2;
		if (!p_hidden) {
			DrawLockBox(&g_lockBox);
		}
	}
	else if (!p_hidden) {
		g_lockBoxTrail2 = g_lockBoxTrail;
		g_lockBoxTrail = g_lockBox;
		if (g_lockBox.m_halfHeight > 0) {
			step = g_lockBox.m_shrinkRate * g_deltaTime >> 16;
			g_lockBox.m_angle = (g_lockBox.m_angle + 15) % 360;
			DrawLockBox(&g_lockBox);
			g_lockBox.m_halfWidth -= step;
			g_lockBox.m_halfHeight -= step;
			g_lockBox.m_x = p_x;
			g_lockBox.m_y = p_y;
		}

		if (g_lockBoxTrail.m_halfHeight > 0) {
			g_lockBoxTrail.m_angle = (g_lockBoxTrail.m_angle + 15) % 360;
			DrawLockBox(&g_lockBoxTrail);
		}

		if (g_lockBoxTrail2.m_halfHeight > 0) {
			g_lockBoxTrail2.m_angle = (g_lockBoxTrail2.m_angle + 30) % 360;
			DrawLockBox(&g_lockBoxTrail2);
		}
		else {
			return 1;
		}
	}

	return 0;
}

#endif
#ifndef MW2_HUD_MARKER_LAG
#ifdef MW2_PLAYER_UNK_MEMBERS
// The early Mercenaries build's marks the player's target as 1.1 does, then its nav target
// (DrawNavTargetMarker) unless the target is a nav.
// FUNCTION: MW2PREMERCS 0x10051bf0
void DrawTargetMarker(Mech* p_mech)
{
	MechS32 index;
	Player* player;
	MechScalar x;
	MechScalar y;
	MechScalar z;
	MechS32 onScreen;
	MechS32 offScreen;
	MechS32 target;
	Point point;

	player = p_mech->m_player;
	target = player->m_targetInfo.m_target;
	if (target && !(target & 0x1000)) {
		index = target & 0xff;
		target &= 0xf00;
		switch (target) {
		case 0x200:
			DrawPlayerBrackets(g_players[index], GetPlayerSide(index));
			break;
		case 0x400:
			DrawObjectBrackets(index, GetLocalTargetObject(), GetThingSide(index));
			break;
		case 0x100:
			onScreen = HUD_MARKER_SHAPE(0xe5);
			offScreen = HUD_MARKER_SHAPE(0xeb);
			x = player->m_targetInfo.m_position.m_x;
			y = player->m_targetInfo.m_position.m_y;
			z = player->m_targetInfo.m_position.m_z;
			if (ProjectWorldPoint(&x, &y, &z)) {
				DrawHudShape(x, y, onScreen);
			}
			else {
				point.m_x = x;
				point.m_y = y;
				GetRectNeedleToward(&g_currentPane, &point, &point);
				DrawHudShape(point.m_x, point.m_y, offScreen);
			}
			break;
		default:
			break;
		}
	}

	if (target != 0x100) {
		DrawNavTargetMarker(p_mech);
	}
}
#else
// Marks the player's target on the screen: a player's or a game thing's mech with its side's
// markers (DrawPlayerBrackets, DrawObjectBrackets), a nav with shape 0xe5, or 0xeb at the edge when it is
// off the screen.
// FUNCTION: MW2 0x100414ab
// FUNCTION: MW2GBL 0x1007f4fc
// FUNCTION: MW2MATROX 0x1001d3c9
// FUNCTION: MW23DFX 0x10022830
// FUNCTION: MW2ATI 0x10022af0
// FUNCTION: MW2S3 0x100015f0
void DrawTargetMarker(Mech* p_mech)
{
	MechS32 index;
	Player* player;
	MechScalar x;
	MechScalar y;
	MechScalar z;
	MechS32 onScreen;
	MechS32 offScreen;
	MechS32 target;
	Point point;

	player = p_mech->m_player;
	target = player->m_targetInfo.m_target;
	if (!target || target & 0x1000) {
		return;
	}

	index = target & 0xff;
	target &= 0xf00;
	switch (target) {
	case 0x200:
		DrawPlayerBrackets(g_players[index], GetPlayerSide(index));
		return;
	case 0x400:
		DrawObjectBrackets(GetLocalTargetObject(), GetThingSide(index));
		return;
	case 0x100:
		onScreen = HUD_MARKER_SHAPE(0xe5);
		offScreen = HUD_MARKER_SHAPE(0xeb);
		break;
	default:
		return;
	}

	x = player->m_targetInfo.m_position.m_x;
	y = player->m_targetInfo.m_position.m_y;
	z = player->m_targetInfo.m_position.m_z;
	if (ProjectWorldPoint(&x, &y, &z)) {
		DrawHudShape(x, y, onScreen);
	}
	else {
		point.m_x = x;
		point.m_y = y;
		GetRectNeedleToward(&g_currentPane, &point, &point);
		DrawHudShape(point.m_x, point.m_y, offScreen);
	}
}
#endif
#else
// The PowerVR edition's: the marker drawn is the one kept from the frame before (a new kind of
// target drops it); the nav point's is moved, and drawn only when none was kept.
// FUNCTION: MW2POWERVR 0x10021b20
void DrawTargetMarker(Mech* p_mech)
{
	MechS32 index;
	Player* player;
	MechScalar x;
	MechScalar y;
	MechScalar z;
	MechS32 onScreen;
	MechS32 offScreen;
	MechS32 target;
	Point point;

	player = p_mech->m_player;
	target = player->m_targetInfo.m_target;
	if (!target || target & 0x1000) {
		g_hudMarkerKept = 0;
		return;
	}

	index = target & 0xff;
	target &= 0xf00;
	if (g_hudMarkerKept && target != g_hudMarkerKind) {
		g_hudMarkerKept = 0;
	}

	g_hudMarkerKind = target;
	switch (target) {
	case 0x200:
		DrawPlayerBrackets(g_players[index], GetPlayerSide(index));
		return;
	case 0x400:
		DrawObjectBrackets(GetLocalTargetObject(), GetThingSide(index));
		return;
	case 0x100:
		onScreen = HUD_MARKER_SHAPE(0xe5);
		offScreen = HUD_MARKER_SHAPE(0xeb);
		break;
	default:
		return;
	}

	x = player->m_targetInfo.m_position.m_x;
	y = player->m_targetInfo.m_position.m_y;
	z = player->m_targetInfo.m_position.m_z;
	if (g_hudMarkerKept) {
		DrawHudShape(g_navMarkerX, g_navMarkerY, g_navMarkerShape);
	}

	if (ProjectWorldPoint(&x, &y, &z)) {
		g_navMarkerX = x;
		g_navMarkerY = y;
		g_navMarkerShape = onScreen;
	}
	else {
		point.m_x = x;
		point.m_y = y;
		GetRectNeedleToward(&g_currentPane, &point, &point);
		g_navMarkerX = point.m_x;
		g_navMarkerY = point.m_y;
		g_navMarkerShape = offScreen;
	}

	if (!g_hudMarkerKept) {
		DrawHudShape(g_navMarkerX, g_navMarkerY, g_navMarkerShape);
	}

	g_hudMarkerKept = 1;
}
#endif

// Draws the compass's target markers: the target's bearing p_bearing from the heading (from the
// torso, p_twistBearing, unless the target is a nav point), and the arrows above and below while
// its pitch p_pitch is beyond 3 degrees. p_x and p_y go unused.
// FUNCTION: MW2 0x1004161f
// FUNCTION: MW2GBL 0x1007f670
// FUNCTION: MW2PREMERCS 0x10051d7c
// FUNCTION: MW2MATROX 0x1001d551
// FUNCTION: MW23DFX 0x10022960
// FUNCTION: MW2ATI 0x10022c20
// FUNCTION: MW2S3 0x10001720
// FUNCTION: MW2POWERVR 0x10021cc0
void DrawCompassMarkers(
	Mech* p_mech,
	MechS32 p_x,
	MechS32 p_y,
	MechScalar p_bearing,
	MechScalar p_twistBearing,
	MechScalar p_pitch
)
{
	CockpitPanel* gauge;
	PANE* target;
	MechS32 x;
	MechS32 y;
	MechS32 x2;
	MechS32 y2;

	gauge = g_cockpitPanels[c_panelCompass];
	target = g_cockpitPanels[c_panelCompass]->m_target;
	if (!(p_mech->m_player->m_targetInfo.m_target & 0x100)) {
		p_bearing = p_twistBearing;
	}

	if (p_mech->m_autopilot != 2) {
		if (!(p_mech->m_player->m_targetInfo.m_target & 0xf00) || (p_mech->m_player->m_targetInfo.m_target & 0x1000)) {
			return;
		}

		if (p_pitch > -FIXED_CONST(3)) {
			DrawShapeOverPane(
				g_compassOrigin.m_x,
				g_compassOrigin.m_y - g_compassArrowSize.m_y - g_compassTapeAbove,
				HUD_SHAPE(0x25),
				target
			);
		}

		if (p_pitch < FIXED_CONST(3)) {
			DrawShapeOverPane(
				g_compassOrigin.m_x,
				g_compassArrowSize.m_y + g_compassOrigin.m_y + g_compassTapeBelow,
				HUD_SHAPE(0x1c),
				target
			);
		}
	}

	if (!FIXED_IS_NONZERO(p_bearing)) {
		DRAW_MARK_SHAPE(g_compassOrigin.m_x, g_compassOrigin.m_y, HUD_SHAPE(0x10), target);
	}
	else {
#ifdef MW2_FLOAT_SCALARS
		DRAW_MARK_SHAPE(
			g_compassOrigin.m_x + (MechS32) (g_compassScale * p_bearing),
			g_compassOrigin.m_y,
			HUD_SHAPE(0xd),
			target
		);
#else
		DrawPaneShape(g_compassOrigin.m_x + FixedMul16(g_compassScale, p_bearing), g_compassOrigin.m_y, 0xd, target);
#endif
	}

	if (!FIXED_IS_NONZERO(p_bearing)) {
		DRAW_MARK_SHAPE(g_compassOrigin.m_x, g_compassOrigin.m_y, HUD_SHAPE(0x16), target);
	}

	if (p_bearing > -3) {
		x = gauge->m_width + g_compassSideArrowWidth - 1;
		y = g_compassOrigin.m_y + g_compassSideArrowHeight / 2;
		DrawShapeOverPane(x, y, HUD_SHAPE(0x22), target);
		if (p_bearing > 0x5a) {
			DrawShapeOverPane(x + 1, y, HUD_SHAPE(0x22), target);
		}
	}

	if (p_bearing < 3) {
		x2 = -g_compassSideArrowWidth;
		y2 = g_compassOrigin.m_y + g_compassSideArrowHeight / 2;
		DrawShapeOverPane(x2, y2, HUD_SHAPE(0x1f), target);
		if (p_bearing < -0x5a) {
			DrawShapeOverPane(x2 - 1, y2, HUD_SHAPE(0x1f), target);
		}
	}
}

// Draws the compass tape at heading p_heading (degrees), twice to wrap around, and the torso twist
// p_twist as a bar from the center. p_x and p_y go unused.
// FUNCTION: MW2 0x1004183a
// FUNCTION: MW2GBL 0x1007f88b
// FUNCTION: MW2PREMERCS 0x10051f9d
// FUNCTION: MW2MATROX 0x1001d7b6
// FUNCTION: MW23DFX 0x10022b10
// FUNCTION: MW2ATI 0x10022dd0
// FUNCTION: MW2S3 0x100018d0
// FUNCTION: MW2POWERVR 0x10021e70
void DrawCompass(MechS32 p_x, MechS32 p_y, MechScalar p_heading, MechScalar p_twist)
{
#ifndef MW2_COMPASS_REVERSED
	CockpitPanel* gauge;
#endif
	MechS32 x2;
	MechS32 x;
	MechScalar heading;
	PANE* target;
	MechScalar offset;

#if defined(MW2_COMPASS_REVERSED)
	// The early Mercenaries build's tape runs the other way.
	target = g_cockpitPanels[c_panelCompass]->m_target;
	heading = (p_heading + 360) % 360;
	x = g_compassOrigin.m_x - FixedMul16(g_compassScale, heading);
	if (x < 0) {
		x2 = x + FixedMul16(g_compassScale, 360);
	}
	else {
		x2 = x - FixedMul16(g_compassScale, 360);
	}
#elif defined(MW2_FLOAT_SCALARS)
	gauge = g_cockpitPanels[c_panelCompass];
	target = g_cockpitPanels[c_panelCompass]->m_target;
	heading = fmod(fmod(p_heading, 360.0) + 360.0, 360.0);
	x = g_compassOrigin.m_x + (MechS32) (heading * g_compassScale);
	if (gauge->m_width > x) {
		x2 = x + (MechS32) (g_compassScale * 360);
	}
	else {
		x2 = x - (MechS32) (g_compassScale * 360);
	}
#else
	gauge = g_cockpitPanels[c_panelCompass];
	target = g_cockpitPanels[c_panelCompass]->m_target;
	heading = (p_heading + 360) % 360;
	x = g_compassOrigin.m_x + FixedMul16(g_compassScale, heading);
	if (gauge->m_width > x) {
		x2 = x + FixedMul16(g_compassScale, 360);
	}
	else {
		x2 = x - FixedMul16(g_compassScale, 360);
	}
#endif

	DrawPaneShape(x, g_compassOrigin.m_y, HUD_SHAPE(0x19), target);
	DrawPaneShape(x2, g_compassOrigin.m_y, HUD_SHAPE(0x19), target);
	if (FIXED_IS_NONZERO(p_twist)) {
		offset = p_twist;
		if (FIXED_IS_NEGATIVE(offset)) {
			DrawHorizontalBar(
				target,
				g_compassOrigin.m_x + (MechS32) offset,
				g_compassOrigin.m_y - g_compassTapeAbove,
				-(MechS32) offset,
				g_compassTapeAbove,
				0xf
			);
		}
		else {
			DrawHorizontalBar(
				target,
				g_compassOrigin.m_x,
				g_compassOrigin.m_y - g_compassTapeAbove,
				(MechS32) offset,
				g_compassTapeAbove,
				0xf
			);
		}
	}

	DrawPaneShape(g_compassOrigin.m_x, g_compassOrigin.m_y, HUD_SHAPE(0x13), target);
#ifdef MW2_KEY_COLOR
	FUN_10088280(target);
#endif
}

// Projects the end of the mech's player's aim ray to the screen: returns ProjectWorldPoint's result,
// and the point in p_x and p_y.
// FUNCTION: MW2 0x10041998
// FUNCTION: MW2GBL 0x1007f9e9
// FUNCTION: MW2PREMERCS 0x100520f0
// FUNCTION: MW2MATROX 0x1001d942
// FUNCTION: MW23DFX 0x10022c40
// FUNCTION: MW2ATI 0x10022f00
// FUNCTION: MW2S3 0x10001a00
// FUNCTION: MW2POWERVR 0x10021fa0
MechS32 ProjectAimPoint(Mech* p_mech, MechS32* p_x, MechS32* p_y)
{
	MechS32 result;
	Ray ray;
	MechScalar z;
	MechScalar y;
	MechScalar x;

	BuildAimRay(p_mech->m_player, &ray);
	SetRayLength(&ray, GetAimRange(p_mech->m_player));
	x = ray.m_x1;
	y = ray.m_y1;
	z = ray.m_z1;
	result = ProjectWorldPoint(&x, &y, &z);
	*p_x = x;
	*p_y = y;
	return result;
}

#ifndef MW2_HUD_MARKER_LAG
// Marks player p_player on the screen: brackets at the corners of its mech, sized by its radius
// and depth, in its side's shapes; off the screen, an arrow at the edge.
// The 3Dfx edition declares point and size in the blocks that use them, where VC++ 2.2 gives
// them one slot.
// FUNCTION: MW2 0x10041a14
// FUNCTION: MW2GBL 0x1007fa65
// FUNCTION: MW2PREMERCS 0x1005216c
// FUNCTION: MW2MATROX 0x1001d9cd
// FUNCTION: MW23DFX 0x10022cc0
// FUNCTION: MW2ATI 0x10022f80
// FUNCTION: MW2S3 0x10001a80
void DrawPlayerBrackets(Player* p_player, MechS32 p_side)
{
	MechS32 topLeft;
	MechS32 topRight;
	MechS32 bottomLeft;
	MechS32 bottomRight;
	MechScalar sx;
	MechScalar sy;
	MechScalar x;
	MechScalar y;
	MechScalar z;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	MechScalar size;
	Point point;
#endif

	x = p_player->m_position.m_x;
	y = p_player->m_position.m_y;
	z = p_player->m_position.m_z;
	if (!ProjectWorldPoint(&x, &y, &z)) {
#ifdef MW2_BLOCK_SCOPED_LOCALS
		Point point;

#endif
		point.m_x = x;
		point.m_y = y;
		GetRectNeedleToward(&g_currentPane, &point, &point);
		switch (p_side) {
		case 0:
			topLeft = HUD_MARKER_SHAPE(0xeb);
			break;
		case 2:
			topLeft = HUD_MARKER_SHAPE(0xee);
			break;
		default:
			topLeft = HUD_MARKER_SHAPE(0xe8);
			break;
		}

#ifdef MW2_LOCK_BOXES
		UpdateLockBox(1, p_player->m_index, x, y, p_side);
#endif
		DrawHudShape(point.m_x, point.m_y, topLeft);
	}
	else {
#ifdef MW2_BLOCK_SCOPED_LOCALS
		MechScalar size;

#endif
		size = p_player->m_mech->m_radius;
#ifdef MW2_FLOAT_SCALARS
		size = g_eyepoint->m_projectScaleX * size / z;
#else
		size = ProjectRadius(g_eyepoint->m_projectScaleX, size, z);
#endif
		switch (p_side) {
		case 0:
			topLeft = HUD_MARKER_SHAPE(0xb8);
			topRight = HUD_MARKER_SHAPE(0xc1);
			bottomLeft = HUD_MARKER_SHAPE(0xca);
			bottomRight = HUD_MARKER_SHAPE(0xd3);
			break;
		case 2:
			topLeft = HUD_MARKER_SHAPE(0xbe);
			topRight = HUD_MARKER_SHAPE(0xc7);
			bottomLeft = HUD_MARKER_SHAPE(0xd0);
			bottomRight = HUD_MARKER_SHAPE(0xd9);
			break;
		case 1:
			topLeft = HUD_MARKER_SHAPE(0xbb);
			topRight = HUD_MARKER_SHAPE(0xc4);
			bottomLeft = HUD_MARKER_SHAPE(0xcd);
			bottomRight = HUD_MARKER_SHAPE(0xd6);
			break;
		}

#ifdef MW2_LOCK_BOXES
		if (UpdateLockBox(0, p_player->m_index, x, y, p_side)) {
			sx = x - size;
			sy = y - size;
			DrawHudShape(sx, sy, topLeft);
			sx = x + size;
			sy = y - size;
			DrawHudShape(sx, sy, topRight);
			sx = x - size;
			sy = y + size;
			DrawHudShape(sx, sy, bottomLeft);
			sx = x + size;
			sy = y + size;
			DrawHudShape(sx, sy, bottomRight);
		}
#else
		sx = x - size;
		sy = y - size;
		DrawHudShape(sx, sy, topLeft);
		sx = x + size;
		sy = y - size;
		DrawHudShape(sx, sy, topRight);
		sx = x - size;
		sy = y + size;
		DrawHudShape(sx, sy, bottomLeft);
		sx = x + size;
		sy = y + size;
		DrawHudShape(sx, sy, bottomRight);
#endif
	}
}

// Marks the object p_object on the screen like DrawPlayerBrackets a player: brackets around its shape,
// at most half the screen apart, or an arrow at the edge.
// The 3Dfx edition declares point and maxSize in the blocks that use them, where VC++ 2.2 gives
// them one slot.
// FUNCTION: MW2 0x10041c3c
// FUNCTION: MW2GBL 0x1007fc8d
// FUNCTION: MW2PREMERCS 0x100523d6
// FUNCTION: MW2MATROX 0x1001dc23
// FUNCTION: MW23DFX 0x10022ea0
// FUNCTION: MW2ATI 0x10023160
// FUNCTION: MW2S3 0x10001c50
#ifdef MW2_LOCK_BOXES
void DrawObjectBrackets(MechS32 p_thing, struct SceneObject* p_object, MechS32 p_side)
#else
void DrawObjectBrackets(struct SceneObject* p_object, MechS32 p_side)
#endif
{
#ifndef MW2_BLOCK_SCOPED_LOCALS
	MechScalar maxSize;
#endif
	MechScalar size;
	MechS32 topLeft;
	MechS32 topRight;
	MechS32 bottomLeft;
	MechS32 bottomRight;
	MechScalar sx;
	MechScalar sy;
	MechScalar x;
	MechScalar y;
	MechScalar z;
#ifndef MW2_BLOCK_SCOPED_LOCALS
	Point point;
#endif

	if (!p_object || !p_object->m_shape) {
		return;
	}

	size = GetShapeBounds(p_object->m_shape, &x, &y, &z);
	if (!ProjectWorldPoint(&x, &y, &z)) {
#ifdef MW2_BLOCK_SCOPED_LOCALS
		Point point;

#endif
		point.m_x = x;
		point.m_y = y;
		GetRectNeedleToward(&g_currentPane, &point, &point);
		switch (p_side) {
		case 0:
			topLeft = HUD_MARKER_SHAPE(0xeb);
			break;
		case 2:
			topLeft = HUD_MARKER_SHAPE(0xee);
			break;
		default:
			topLeft = HUD_MARKER_SHAPE(0xe8);
			break;
		}

#ifdef MW2_LOCK_BOXES
		UpdateLockBox(1, p_thing, x, y, p_side);
#endif
		DrawHudShape(point.m_x, point.m_y, topLeft);
	}
	else {
#ifdef MW2_BLOCK_SCOPED_LOCALS
		MechScalar maxSize;

#endif
#ifdef MW2_FLOAT_SCALARS
		size = ((size / 2) * g_eyepoint->m_projectScaleX) / z;
		if (size > (maxSize = (MechScalar) g_eyepoint->m_halfWidth / 2)) {
			size = maxSize;
		}
#else
		size = ProjectRadius(g_eyepoint->m_projectScaleX, size >> 1, z);
		maxSize = g_eyepoint->m_halfWidth >> 1;
		if (size > maxSize) {
			size = maxSize;
		}
#endif
		switch (p_side) {
		case 0:
			topLeft = HUD_MARKER_SHAPE(0xb8);
			topRight = HUD_MARKER_SHAPE(0xc1);
			bottomLeft = HUD_MARKER_SHAPE(0xca);
			bottomRight = HUD_MARKER_SHAPE(0xd3);
			break;
		case 2:
			topLeft = HUD_MARKER_SHAPE(0xbe);
			topRight = HUD_MARKER_SHAPE(0xc7);
			bottomLeft = HUD_MARKER_SHAPE(0xd0);
			bottomRight = HUD_MARKER_SHAPE(0xd9);
			break;
		case 1:
			topLeft = HUD_MARKER_SHAPE(0xbb);
			topRight = HUD_MARKER_SHAPE(0xc4);
			bottomLeft = HUD_MARKER_SHAPE(0xcd);
			bottomRight = HUD_MARKER_SHAPE(0xd6);
			break;
		}

#ifdef MW2_LOCK_BOXES
		if (UpdateLockBox(0, p_thing, x, y, p_side)) {
			sx = x - size;
			sy = y - size;
			DrawHudShape(sx, sy, topLeft);
			sx = x + size;
			sy = y - size;
			DrawHudShape(sx, sy, topRight);
			sx = x - size;
			sy = y + size;
			DrawHudShape(sx, sy, bottomLeft);
			sx = x + size;
			sy = y + size;
			DrawHudShape(sx, sy, bottomRight);
		}
#else
		sx = x - size;
		sy = y - size;
		DrawHudShape(sx, sy, topLeft);
		sx = x + size;
		sy = y - size;
		DrawHudShape(sx, sy, topRight);
		sx = x - size;
		sy = y + size;
		DrawHudShape(sx, sy, bottomLeft);
		sx = x + size;
		sy = y + size;
		DrawHudShape(sx, sy, bottomRight);
#endif
	}
}

#else
// The PowerVR edition's (MW2_HUD_MARKER_LAG): the four brackets at p_size from (p_x, p_y).
// FUNCTION: MW2POWERVR 0x10022020
void DrawBrackets(
	MechS32 p_x,
	MechS32 p_y,
	MechS32 p_size,
	MechS32 p_topLeft,
	MechS32 p_topRight,
	MechS32 p_bottomLeft,
	MechS32 p_bottomRight
)
{
	DrawHudShape(p_x - p_size, p_y - p_size, p_topLeft);
	DrawHudShape(p_x + p_size, p_y - p_size, p_topRight);
	DrawHudShape(p_x - p_size, p_y + p_size, p_bottomLeft);
	DrawHudShape(p_x + p_size, p_y + p_size, p_bottomRight);
}

// Marks player p_player like the other editions, from the frame before: the brackets (or the
// arrow) kept are drawn, then moved, and drawn there only when none were kept.
// FUNCTION: MW2POWERVR 0x10022090
void DrawPlayerBrackets(Player* p_player, MechS32 p_side)
{
	MechScalar x;
	MechScalar y;
	MechScalar z;

	if (g_hudMarkerKept) {
		if (g_playerBracketSize >= 0) {
			DrawBrackets(
				g_playerBracketX,
				g_playerBracketY,
				g_playerBracketSize,
				g_playerBracketTopLeft,
				g_playerBracketTopRight,
				g_playerBracketBottomLeft,
				g_playerBracketBottomRight
			);
		}
		else {
			DrawHudShape(g_playerBracketX, g_playerBracketY, g_playerBracketTopLeft);
		}
	}

	x = p_player->m_position.m_x;
	y = p_player->m_position.m_y;
	z = p_player->m_position.m_z;
	if (!ProjectWorldPoint(&x, &y, &z)) {
		Point point;

		point.m_x = x;
		point.m_y = y;
		GetRectNeedleToward(&g_currentPane, &point, &point);
		switch (p_side) {
		case 0:
			g_playerBracketTopLeft = HUD_MARKER_SHAPE(0xeb);
			break;
		case 2:
			g_playerBracketTopLeft = HUD_MARKER_SHAPE(0xee);
			break;
		default:
			g_playerBracketTopLeft = HUD_MARKER_SHAPE(0xe8);
			break;
		}

		g_playerBracketX = point.m_x;
		g_playerBracketY = point.m_y;
		g_playerBracketSize = -1;
		if (!g_hudMarkerKept) {
			DrawHudShape(g_playerBracketX, g_playerBracketY, g_playerBracketTopLeft);
		}

		g_hudMarkerKept = 1;
		return;
	}
	else {
		g_playerBracketSize = g_eyepoint->m_projectScaleX * p_player->m_mech->m_radius / z;
		switch (p_side) {
		case 0:
			g_playerBracketTopLeft = HUD_MARKER_SHAPE(0xb8);
			g_playerBracketTopRight = HUD_MARKER_SHAPE(0xc1);
			g_playerBracketBottomLeft = HUD_MARKER_SHAPE(0xca);
			g_playerBracketBottomRight = HUD_MARKER_SHAPE(0xd3);
			break;
		case 2:
			g_playerBracketTopLeft = HUD_MARKER_SHAPE(0xbe);
			g_playerBracketTopRight = HUD_MARKER_SHAPE(0xc7);
			g_playerBracketBottomLeft = HUD_MARKER_SHAPE(0xd0);
			g_playerBracketBottomRight = HUD_MARKER_SHAPE(0xd9);
			break;
		case 1:
			g_playerBracketTopLeft = HUD_MARKER_SHAPE(0xbb);
			g_playerBracketTopRight = HUD_MARKER_SHAPE(0xc4);
			g_playerBracketBottomLeft = HUD_MARKER_SHAPE(0xcd);
			g_playerBracketBottomRight = HUD_MARKER_SHAPE(0xd6);
			break;
		}

		g_playerBracketX = x;
		g_playerBracketY = y;
		if (!g_hudMarkerKept) {
			DrawBrackets(
				g_playerBracketX,
				g_playerBracketY,
				g_playerBracketSize,
				g_playerBracketTopLeft,
				g_playerBracketTopRight,
				g_playerBracketBottomLeft,
				g_playerBracketBottomRight
			);
		}
	}

	g_hudMarkerKept = 1;
}

// Marks the object p_object like DrawPlayerBrackets a player, from the frame before; no object
// drops the marker kept.
// FUNCTION: MW2POWERVR 0x10022300
void DrawObjectBrackets(struct SceneObject* p_object, MechS32 p_side)
{
	MechScalar x;
	MechScalar y;
	MechScalar z;

	if (!p_object || !p_object->m_shape) {
		g_hudMarkerKept = 0;
		return;
	}

	if (g_hudMarkerKept) {
		if (g_objectBracketSize >= 0) {
			DrawBrackets(
				g_objectBracketX,
				g_objectBracketY,
				g_objectBracketSize,
				g_objectBracketTopLeft,
				g_objectBracketTopRight,
				g_objectBracketBottomLeft,
				g_objectBracketBottomRight
			);
		}
		else {
			DrawHudShape(g_objectBracketX, g_objectBracketY, g_objectBracketTopLeft);
		}
	}

	g_objectBracketSize = GetShapeBounds(p_object->m_shape, &x, &y, &z);
	if (!ProjectWorldPoint(&x, &y, &z)) {
		Point point;

		point.m_x = x;
		point.m_y = y;
		GetRectNeedleToward(&g_currentPane, &point, &point);
		switch (p_side) {
		case 0:
			g_objectBracketTopLeft = HUD_MARKER_SHAPE(0xeb);
			break;
		case 2:
			g_objectBracketTopLeft = HUD_MARKER_SHAPE(0xee);
			break;
		default:
			g_objectBracketTopLeft = HUD_MARKER_SHAPE(0xe8);
			break;
		}

		g_objectBracketX = point.m_x;
		g_objectBracketY = point.m_y;
		g_objectBracketSize = -1;
		if (!g_hudMarkerKept) {
			DrawHudShape(g_objectBracketX, g_objectBracketY, g_objectBracketTopLeft);
		}

		g_hudMarkerKept = 1;
		return;
	}
	else {
		MechScalar maxSize;

		g_objectBracketSize = ((g_objectBracketSize / 2) * g_eyepoint->m_projectScaleX) / z;
		if (g_objectBracketSize > (maxSize = (MechScalar) g_eyepoint->m_halfWidth / 2)) {
			g_objectBracketSize = maxSize;
		}

		switch (p_side) {
		case 0:
			g_objectBracketTopLeft = HUD_MARKER_SHAPE(0xb8);
			g_objectBracketTopRight = HUD_MARKER_SHAPE(0xc1);
			g_objectBracketBottomLeft = HUD_MARKER_SHAPE(0xca);
			g_objectBracketBottomRight = HUD_MARKER_SHAPE(0xd3);
			break;
		case 2:
			g_objectBracketTopLeft = HUD_MARKER_SHAPE(0xbe);
			g_objectBracketTopRight = HUD_MARKER_SHAPE(0xc7);
			g_objectBracketBottomLeft = HUD_MARKER_SHAPE(0xd0);
			g_objectBracketBottomRight = HUD_MARKER_SHAPE(0xd9);
			break;
		case 1:
			g_objectBracketTopLeft = HUD_MARKER_SHAPE(0xbb);
			g_objectBracketTopRight = HUD_MARKER_SHAPE(0xc4);
			g_objectBracketBottomLeft = HUD_MARKER_SHAPE(0xcd);
			g_objectBracketBottomRight = HUD_MARKER_SHAPE(0xd6);
			break;
		}

		g_objectBracketX = x;
		g_objectBracketY = y;
		if (!g_hudMarkerKept) {
			DrawBrackets(
				g_objectBracketX,
				g_objectBracketY,
				g_objectBracketSize,
				g_objectBracketTopLeft,
				g_objectBracketTopRight,
				g_objectBracketBottomLeft,
				g_objectBracketBottomRight
			);
		}
	}

	g_hudMarkerKept = 1;
}

#endif
// Draws frame 0 of the "SHP" resource p_id (relative to g_artResolution) at p_x, p_y of the
// current pane.
// FUNCTION: MW2 0x10041e98
// FUNCTION: MW2GBL 0x1007fee9
// FUNCTION: MW2PREMERCS 0x1005266e
// FUNCTION: MW2MATROX 0x1001dee6
// FUNCTION: MW23DFX 0x100230c0
// FUNCTION: MW2ATI 0x10023380
// FUNCTION: MW2S3 0x10001e50
// FUNCTION: MW2POWERVR 0x100225c0
void DrawHudShape(MechS32 p_x, MechS32 p_y, MechS32 p_id)
{
	void* shape;
#ifdef MW2_KEY_COLOR
	Rect bounds;
#endif

	shape = LoadCachedResource(g_mw2PrjHandle, p_id + HUD_ART_RESOLUTION, g_resTagShp, 0);
	if (shape) {
		VFX_shape_draw(&g_currentPane, shape, 0, p_x, p_y);
#ifdef MW2_KEY_COLOR
		VFX_shape_visible_rectangle(shape, 0, p_x, p_y, 0, &bounds.m_left);
		ClipRectToPane(&g_currentPane, &bounds);
		FUN_10088246(bounds.m_left, bounds.m_top, bounds.m_right, bounds.m_bottom);
#endif
		UnlockCachedResource(p_id + HUD_ART_RESOLUTION, g_resTagShp);
	}
}

#ifdef MW2_KEY_COLOR
// The Matrox edition's: clips p_rect to p_pane's rectangle.
// FUNCTION: MW2MATROX 0x1001df99
void ClipRectToPane(PANE* p_pane, Rect* p_rect)
{
	if (p_rect->m_left < p_pane->m_x0) {
		p_rect->m_left = p_pane->m_x0;
	}
	if (p_pane->m_x1 < p_rect->m_right) {
		p_rect->m_right = p_pane->m_x1;
	}
	if (p_rect->m_top < p_pane->m_y0) {
		p_rect->m_top = p_pane->m_y0;
	}
	if (p_pane->m_y1 < p_rect->m_bottom) {
		p_rect->m_bottom = p_pane->m_y1;
	}
}

// The Matrox edition's DrawPaneShape that also passes the drawn rectangle, clipped to p_target, on to
// FUN_10088246 (DrawCompassMarkers' bearing marks).
// FUNCTION: MW2MATROX 0x1001e01a
void FUN_1001e01a(MechS32 p_x, MechS32 p_y, MechS32 p_id, PANE* p_target)
{
	void* shape;
	Rect bounds;

	shape = LoadCachedResource(g_mw2PrjHandle, p_id + HUD_ART_RESOLUTION, g_resTagShp, 0);
	if (shape) {
		VFX_shape_draw(p_target, shape, 0, p_x, p_y);
		VFX_shape_visible_rectangle(shape, 0, p_x, p_y, 0, &bounds.m_left);
		ClipRectToPane(p_target, &bounds);
		FUN_10088246(bounds.m_left, bounds.m_top, bounds.m_right, bounds.m_bottom);
		UnlockCachedResource(p_id + HUD_ART_RESOLUTION, g_resTagShp);
	}
}
#endif

// Draws frame 0 of the "SHP" resource p_id (relative to g_artResolution) at p_x, p_y.
// FUNCTION: MW2 0x10041f06
// FUNCTION: MW2GBL 0x1007ff55
// FUNCTION: MW2PREMERCS 0x100526dc
// FUNCTION: MW2MATROX 0x1001e0cb
// FUNCTION: MW23DFX 0x10023120
// FUNCTION: MW2ATI 0x100233e0
// FUNCTION: MW2S3 0x10001eb0
// FUNCTION: MW2POWERVR 0x10022620
void DrawPaneShape(MechS32 p_x, MechS32 p_y, MechS32 p_id, PANE* p_target)
{
	void* shape;

	shape = LoadCachedResource(g_mw2PrjHandle, p_id + HUD_ART_RESOLUTION, g_resTagShp, 0);
	if (shape) {
		VFX_shape_draw(p_target, shape, 0, p_x, p_y);
		UnlockCachedResource(p_id + HUD_ART_RESOLUTION, g_resTagShp);
	}
}

// Draws DrawHudShape's shape at p_x, p_y of pane p_target.
// FUNCTION: MW2 0x10041f73
// FUNCTION: MW2GBL 0x1007ffc2
// FUNCTION: MW2PREMERCS 0x10052749
// FUNCTION: MW2MATROX 0x1001e136
// FUNCTION: MW23DFX 0x10023180
// FUNCTION: MW2ATI 0x10023440
// FUNCTION: MW2S3 0x10001f10
// FUNCTION: MW2POWERVR 0x10022680
void DrawShapeOverPane(MechS32 p_x, MechS32 p_y, MechS32 p_id, PANE* p_target)
{
	DrawHudShape(p_target->m_x0 + p_x, p_target->m_y0 + p_y, p_id);
}
