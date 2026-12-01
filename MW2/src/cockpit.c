#include "cockpit.h"

#include "anim2d.h"
#include "bandpoly.h"
#include "classtable.h"
#include "clock.h"
#include "cockpitlayouts.h"
#include "cockpitpanel.h"
#include "cockpitreadout.h"
#include "collision.h"
#include "config.h"
#include "decomp.h"
#include "environment.h"
#include "eyepoint.h"
#include "face.h"
#include "faceshade.h"
#include "fixeddiv.h"
#include "fixedfloat.h"
#include "fixedmul.h"
#include "fixedtrig.h"
#include "gamething.h"
#include "geocache.h"
#include "hud.h"
#include "loadres.h"
#include "mappoint.h"
#include "mapview.h"
#include "mechclass.h"
#include "menu.h"
#include "mw2prj.h"
#include "navpoint.h"
#include "object.h"
#include "palette.h"
#include "players.h"
#include "point.h"
#include "polydraw.h"
#include "random.h"
#include "recttransition.h"
#include "render.h"
#include "rendersettings.h"
#include "screenscale.h"
#include "setres.h"
#include "simmain.h"
#include "soundfx.h"
#include "speech.h"
#include "targeting.h"
#include "team.h"
#include "types.h"
#include "vfx3d.h"
#include "vfxa.h"

#include <stdio.h>

#ifdef MW2_A3D
#include "accel/a3d.h"
#endif
#ifdef MW2_VFX16
#include "accel/vfx16.h"
#endif
#ifdef MW2_POWERVR
#include "gridobject.h"
#include "logwindow.h"
#include "powervr/a3dviews.h"
#endif

// The satellite view's display option, 0 or 1 (DrawSatelliteStatic).
// GLOBAL: MW2 0x100a5a18
// GLOBAL: MW2GBL 0x100b1e58
// GLOBAL: MW2PREMERCS 0x100ae818
// GLOBAL: MW2MATROX 0x100ae400
// GLOBAL: MW23DFX 0x10249898
// GLOBAL: MW2ATI 0x1017d740
// GLOBAL: MW2S3 0x100616c8
// GLOBAL: MW2POWERVR 0x101a873c
MechS32 g_satelliteStaticState = 0;

// The frame callback the satellite view replaces (SwitchCockpitView).
// GLOBAL: MW2 0x100a5a1c
// GLOBAL: MW2GBL 0x100b1e5c
// GLOBAL: MW2PREMERCS 0x100ae81c
// GLOBAL: MW2MATROX 0x100ae404
// GLOBAL: MW23DFX 0x1024989c
// GLOBAL: MW2ATI 0x1017d744
// GLOBAL: MW2S3 0x100616cc
// GLOBAL: MW2POWERVR 0x101a8740
void (*g_savedFrameDrawCallback)(void) = DrawScene;

// The overlay settings the satellite view keeps while a cockpit view shows (SwitchCockpitView):
// g_showCrosshair's, g_showHud's and g_showTargetMarker's, and whether they are held.

// GLOBAL: MW2 0x100a5a20
// GLOBAL: MW2GBL 0x100b1e60
// GLOBAL: MW2PREMERCS 0x100ae820
// GLOBAL: MW2MATROX 0x100ae408
// GLOBAL: MW23DFX 0x102498a0
// GLOBAL: MW2ATI 0x1017d748
// GLOBAL: MW2S3 0x100616d0
// GLOBAL: MW2POWERVR 0x101a8744
MechS32 g_savedShowCrosshair = 1;

// GLOBAL: MW2 0x100a5a24
// GLOBAL: MW2GBL 0x100b1e64
// GLOBAL: MW2PREMERCS 0x100ae824
// GLOBAL: MW2MATROX 0x100ae40c
// GLOBAL: MW23DFX 0x102498a4
// GLOBAL: MW2ATI 0x1017d74c
// GLOBAL: MW2S3 0x100616d4
// GLOBAL: MW2POWERVR 0x101a8748
undefined4 g_savedShowHud = 1;

// GLOBAL: MW2 0x100a5a28
// GLOBAL: MW2GBL 0x100b1e68
// GLOBAL: MW2PREMERCS 0x100ae828
// GLOBAL: MW2MATROX 0x100ae410
// GLOBAL: MW23DFX 0x102498a8
// GLOBAL: MW2ATI 0x1017d750
// GLOBAL: MW2S3 0x100616d8
// GLOBAL: MW2POWERVR 0x101a874c
MechS32 g_savedShowTargetMarker = 1;

// GLOBAL: MW2 0x100a5a2c
// GLOBAL: MW2GBL 0x100b1e6c
// GLOBAL: MW2PREMERCS 0x100ae82c
// GLOBAL: MW2MATROX 0x100ae414
// GLOBAL: MW23DFX 0x102498ac
// GLOBAL: MW2ATI 0x1017d754
// GLOBAL: MW2S3 0x100616dc
// GLOBAL: MW2POWERVR 0x101a8750
MechS32 g_hudSettingsSaved = 0;

// The height the map view's shading starts at (GetMapHeightShade).
// GLOBAL: MW2 0x100a5a30
// GLOBAL: MW2GBL 0x100b1e70
// GLOBAL: MW2PREMERCS 0x100ae830
// GLOBAL: MW2MATROX 0x100ae418
// GLOBAL: MW23DFX 0x102498b0
// GLOBAL: MW2ATI 0x1017d758
// GLOBAL: MW2S3 0x100616e0
// GLOBAL: MW2POWERVR 0x101a8754
MechS32 g_mapShadeBase = 0;

// GLOBAL: MW2 0x100a5a34
// GLOBAL: MW2GBL 0x100b1e74
// GLOBAL: MW2PREMERCS 0x100ae834
// GLOBAL: MW2MATROX 0x100ae41c
// GLOBAL: MW23DFX 0x102498b4
// GLOBAL: MW2ATI 0x1017d75c
// GLOBAL: MW2S3 0x100616e4
// GLOBAL: MW2POWERVR 0x101a8758
MechS32 g_mapShadeTop = 0x1900;

// The height range the map view's shading spans (GetMapHeightShade).
// GLOBAL: MW2 0x100a5a38
// GLOBAL: MW2GBL 0x100b1e78
// GLOBAL: MW2PREMERCS 0x100ae838
// GLOBAL: MW2MATROX 0x100ae420
// GLOBAL: MW23DFX 0x102498b8
// GLOBAL: MW2ATI 0x1017d760
// GLOBAL: MW2S3 0x100616e8
// GLOBAL: MW2POWERVR 0x101a875c
MechS32 g_mapShadeRange = 0x1900;

// The gauge functions of the cockpit layouts, by index.
// GLOBAL: MW2 0x100a5a40
// GLOBAL: MW2GBL 0x100b1e80
// GLOBAL: MW2PREMERCS 0x100ae840
CockpitGaugeFn g_cockpitGauges[10] = {
	NULL,
	(CockpitGaugeFn) OutlinePane,
	(CockpitGaugeFn) DrawGaugeEllipse,
	NULL,
	(CockpitGaugeFn) IsInsideGaugeEllipse,
	(CockpitGaugeFn) GetRectNeedleToward,
	(CockpitGaugeFn) GetEllipseNeedleToward,
	(CockpitGaugeFn) GetRectNeedleAt,
	(CockpitGaugeFn) GetEllipseNeedleAt,
	NULL
};

// The Matrox edition leaves them uninitialized (in .bss).
#ifdef MW2_ACCEL
// GLOBAL: MW2MATROX 0x1012fc80
// GLOBAL: MW23DFX 0x10244cd0
// GLOBAL: MW2ATI 0x10178b10
// GLOBAL: MW2S3 0x10161630
// GLOBAL: MW2POWERVR 0x101a3690
PANE g_cockpitGaugePanes[5];
#else
// GLOBAL: MW2 0x100a5a68
// GLOBAL: MW2GBL 0x100b1ea8
// GLOBAL: MW2PREMERCS 0x100ae868
PANE g_cockpitGaugePanes[5] = {
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0}
};
#endif

#ifdef MW2_COCKPIT_POINT_ONLY
// The accelerated editions keep only the cockpit layout's point (LoadCptFile), in .bss, and a
// pointer to it, where 1.1 has a table of four pointers whose last one is the point.
// GLOBAL: MW2MATROX 0x1012fcf0
// GLOBAL: MW23DFX 0x10244d40
// GLOBAL: MW2ATI 0x10178b80
// GLOBAL: MW2S3 0x10161608
// GLOBAL: MW2POWERVR 0x101a3700
Point g_unk0x100a5bb0;

// GLOBAL: MW2MATROX 0x100ae424
// GLOBAL: MW23DFX 0x102498bc
// GLOBAL: MW2ATI 0x1017d764
// GLOBAL: MW2S3 0x100616ec
// GLOBAL: MW2POWERVR 0x101a8760
Point* g_unk0x100ae424 = &g_unk0x100a5bb0;
#else
// GLOBAL: MW2 0x100a5ad0
// GLOBAL: MW2GBL 0x100b1f10
// GLOBAL: MW2PREMERCS 0x100ae8d0
PANE g_unk0x100a5ad0[8] = {
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0},
	{&g_mainPixelBuffer, 0, 0, 0, 0}
};

// GLOBAL: MW2 0x100a5b70
// GLOBAL: MW2GBL 0x100b1fb0
// GLOBAL: MW2PREMERCS 0x100ae970
Point g_unk0x100a5b70[4] = {0};

// GLOBAL: MW2 0x100a5b90
// GLOBAL: MW2GBL 0x100b1fd0
// GLOBAL: MW2PREMERCS 0x100ae990
Point g_unk0x100a5b90[4] = {0};

// GLOBAL: MW2 0x100a5bb0
// GLOBAL: MW2GBL 0x100b1ff0
// GLOBAL: MW2PREMERCS 0x100ae9b0
Point g_unk0x100a5bb0 = {0, 0};

// GLOBAL: MW2 0x100a5bb8
// GLOBAL: MW2GBL 0x100b1ff8
// GLOBAL: MW2PREMERCS 0x100ae9b8
void* g_unk0x100a5bb8[4] = {g_unk0x100a5b90, g_unk0x100a5b70, g_unk0x100a5ad0, &g_unk0x100a5bb0};
#endif

#ifdef MW2_POWERVR
// Whether the 3D view had fog, and the grid object was shown, when the satellite view turned them
// off (SwitchCockpitView), to turn them back on when it ends.

// GLOBAL: MW2POWERVR 0x101a8764
MechS32 g_satelliteSavedFog = 0;

// GLOBAL: MW2POWERVR 0x101a8768
MechS32 g_satelliteSavedGrid = 0;
#endif

// Whether cockpit view 1 and 2's map animation shows this frame (DrawDamagedMapView).
// GLOBAL: MW2 0x100a5bc8
// GLOBAL: MW2GBL 0x100b2008
// GLOBAL: MW2PREMERCS 0x100ae9c8
// GLOBAL: MW2MATROX 0x100ae428
// GLOBAL: MW23DFX 0x102498c0
// GLOBAL: MW2ATI 0x1017d768
// GLOBAL: MW2S3 0x100616f0
// GLOBAL: MW2POWERVR 0x101a876c
MechS32 g_mapDamageAnimShown = 0;

// The clock times the satellite view's static starts and stops at (DrawSatelliteStatic).

// GLOBAL: MW2 0x100be410
// GLOBAL: MW2GBL 0x100ba148
// GLOBAL: MW2PREMERCS 0x100c8dc0
// GLOBAL: MW2MATROX 0x1012472c
// GLOBAL: MW23DFX 0x1007b008
// GLOBAL: MW2ATI 0x10070008
// GLOBAL: MW2S3 0x1007caac
// GLOBAL: MW2POWERVR 0x1006e008
static MechS32 g_staticCleanUntil;

// GLOBAL: MW2 0x100be414
// GLOBAL: MW2GBL 0x100ba14c
// GLOBAL: MW2PREMERCS 0x100c8dc4
// GLOBAL: MW2MATROX 0x10124730
// GLOBAL: MW23DFX 0x1007b00c
// GLOBAL: MW2ATI 0x1007000c
// GLOBAL: MW2S3 0x1007cab0
// GLOBAL: MW2POWERVR 0x1006e00c
static MechS32 g_staticNoiseUntil;

// The cockpit view before the current one (SwitchCockpitView).
// GLOBAL: MW2 0x10109c5c
// GLOBAL: MW2GBL 0x100bf880
// GLOBAL: MW2PREMERCS 0x10213a24
// GLOBAL: MW2MATROX 0x1012fc78
// GLOBAL: MW23DFX 0x10244cc8
// GLOBAL: MW2ATI 0x10178b04
// GLOBAL: MW2S3 0x10161610
// GLOBAL: MW2POWERVR 0x101a3684
MechS32 g_previousCockpitView;

// The map view's power mode, and the one before: 1 sliding in while the mech starts up
// (PowerUpMapView), 3 sliding out while it shuts down (PowerDownMapView), 4 running (RunMapView),
// 0 reset (ResetMapView). The readouts draw only while it runs.
// GLOBAL: MW2 0x10109c60
// GLOBAL: MW2GBL 0x100bf884
// GLOBAL: MW2PREMERCS 0x10213a28
// GLOBAL: MW2MATROX 0x1012fce4
// GLOBAL: MW23DFX 0x10244d34
// GLOBAL: MW2ATI 0x10178b74
// GLOBAL: MW2S3 0x10161614
// GLOBAL: MW2POWERVR 0x101a36f4
MechS32 g_previousMapViewMode;

// GLOBAL: MW2 0x10109c64
// GLOBAL: MW2GBL 0x100bf888
// GLOBAL: MW2PREMERCS 0x10213a2c
// GLOBAL: MW2MATROX 0x1012fcec
// GLOBAL: MW23DFX 0x10244d3c
// GLOBAL: MW2ATI 0x10178b7c
// GLOBAL: MW2S3 0x10161618
// GLOBAL: MW2POWERVR 0x101a36fc
MechS32 g_cockpitLayoutIndex;

// GLOBAL: MW2 0x10109c68
// GLOBAL: MW2GBL 0x100bf88c
// GLOBAL: MW2PREMERCS 0x10213a30
// GLOBAL: MW2MATROX 0x1012fc70
// GLOBAL: MW23DFX 0x10244cc0
// GLOBAL: MW2ATI 0x10178afc
// GLOBAL: MW2S3 0x1016161c
// GLOBAL: MW2POWERVR 0x101a367c
MechS32 g_mapViewMode;

// The view g_cockpitLayoutIndex switches to; 3 and 5 enter and leave the satellite view (4).
// GLOBAL: MW2 0x10109c6c
// GLOBAL: MW2GBL 0x100bf890
// GLOBAL: MW2PREMERCS 0x10213a38
// GLOBAL: MW2MATROX 0x1012fcf8
// GLOBAL: MW23DFX 0x10244d48
// GLOBAL: MW2ATI 0x10178b88
// GLOBAL: MW2S3 0x10161620
// GLOBAL: MW2POWERVR 0x101a3708
MechS32 g_requestedCockpitView;

// Set while the map views follow the free eyepoint instead of the player (the free-eye cheat).
// GLOBAL: MW2 0x10109c70
// GLOBAL: MW2GBL 0x100bf894
// GLOBAL: MW2PREMERCS 0x10213a3c
// GLOBAL: MW2MATROX 0x1012fc74
// GLOBAL: MW23DFX 0x10244cc4
// GLOBAL: MW2ATI 0x10178b00
// GLOBAL: MW2S3 0x10161694
// GLOBAL: MW2POWERVR 0x101a3680
MechS32 g_mapFollowsFreeEye;

// Set to draw the satellite view without its static once (DrawSatelliteStatic).
// GLOBAL: MW2 0x10109c74
// GLOBAL: MW2GBL 0x100bf898
// GLOBAL: MW2PREMERCS 0x10213a40
// GLOBAL: MW2MATROX 0x1012fce8
// GLOBAL: MW23DFX 0x10244d38
// GLOBAL: MW2ATI 0x10178b78
// GLOBAL: MW2S3 0x10161698
// GLOBAL: MW2POWERVR 0x101a36f8
MechS32 g_satelliteClean;

// Places the cockpit view p_cockpit on the screen: its viewport (kept in the render-target table,
// and for the normal cockpit also in g_cockpitPanelPanes), its points and extra rectangles, and its
// gauge functions.
// FUNCTION: MW2 0x1003dab0
// FUNCTION: MW2GBL 0x1004ce00
// FUNCTION: MW2PREMERCS 0x1001e740
// FUNCTION: MW2MATROX 0x10073800
// FUNCTION: MW23DFX 0x10003250
// FUNCTION: MW2ATI 0x10002ee0
// FUNCTION: MW2S3 0x10008ec0
// FUNCTION: MW2POWERVR 0x10002c90
void LoadCockpitLayout(MechS32 p_cockpit, CockpitLayout* p_layout)
{
#ifndef MW2_UNRESOLVED_GAUGE_INDICES
	MechS32 index;
#endif
	PANE* rect;
	RectTransition* transition;
	PANE* viewport;

	if (p_layout == NULL) {
		return;
	}

	viewport = p_layout->m_viewport;
	g_cockpitLayoutIndex = p_cockpit;
	viewport->m_window = &g_mainPixelBuffer;
	ScaleRectToScreen(&g_mainPixelBuffer, viewport, viewport);
	if (p_cockpit == 1) {
		g_cockpitPanelPanes[0] = *viewport;
	}

	g_panes[p_layout->m_paneSlot] = *viewport;
	ScalePointToFrame(viewport, &p_layout->m_extraTextOrigin, &p_layout->m_extraTextOrigin);
	ScalePointToFrame(viewport, &p_layout->m_rangeTextOrigin, &p_layout->m_rangeTextOrigin);
	ScalePointToFrame(viewport, &p_layout->m_headingTextOrigin, &p_layout->m_headingTextOrigin);
	transition = p_layout->m_transition;
	if (transition) {
		rect = transition->m_def->m_first;
		rect->m_window = &g_mainPixelBuffer;
		if (p_cockpit == 4) {
			ScaleRectToLowRes(rect, g_eyepoint->m_pixelAspect);
			CenterRectOnScreen(&g_mainPixelBuffer, rect, rect);
		}
		else {
			ScaleRectToFrame(viewport, rect, rect);
		}

		rect = transition->m_def->m_second;
		rect->m_window = &g_mainPixelBuffer;
		if (p_cockpit == 4) {
			ScaleRectToLowRes(rect, g_eyepoint->m_pixelAspect);
			CenterRectOnScreen(&g_mainPixelBuffer, rect, rect);
		}
		else {
			ScaleRectToFrame(viewport, rect, rect);
		}

		rect = transition->m_def->m_out;
		rect->m_window = &g_mainPixelBuffer;
	}

#ifndef MW2_UNRESOLVED_GAUGE_INDICES
	index = MECH_PTR_TO_S32(p_layout->m_gauges[0]);
	p_layout->m_gauges[0] = g_cockpitGauges[index];
	index = MECH_PTR_TO_S32(p_layout->m_gauges[1]);
	p_layout->m_gauges[1] = g_cockpitGauges[index];
	index = MECH_PTR_TO_S32(p_layout->m_gauges[2]);
	p_layout->m_gauges[2] = g_cockpitGauges[index];
	index = MECH_PTR_TO_S32(p_layout->m_gauges[3]);
	p_layout->m_gauges[3] = g_cockpitGauges[index];
#endif
	ZoomMapView(0);
}

// Places every cockpit view's layout on the screen and starts in cockpit view 0, then the text
// readout and the map view's shading range.
// FUNCTION: MW2 0x1003dce8
// FUNCTION: MW2GBL 0x1004d038
// FUNCTION: MW2PREMERCS 0x1001e978
// FUNCTION: MW2MATROX 0x100739c2
// FUNCTION: MW23DFX 0x10003380
// FUNCTION: MW2ATI 0x10003010
// FUNCTION: MW2S3 0x10008ff0
// FUNCTION: MW2POWERVR 0x10002dc0
void InitCockpitViews(void)
{
	MechS32 i;

	for (i = 0; i < 6; i++) {
		LoadCockpitLayout(i, g_cockpitLayouts[i]);
	}

	g_cockpitLayoutIndex = 0;
	g_requestedCockpitView = 1;
	g_previousCockpitView = 0;
	ScalePointToFrame(&g_currentPane, &g_cockpitReadout->m_position, &g_cockpitReadout->m_position);
	g_mapShadeBase -= 1000;
	g_mapShadeRange = g_mapShadeTop - g_mapShadeBase;
}

// The map view while the local mech runs: switches views as asked, drawing through the frame
// callback (DrawCockpitView), or the satellite view's own.
// FUNCTION: MW2 0x1003dd82
// FUNCTION: MW2GBL 0x1004d0d2
// FUNCTION: MW2PREMERCS 0x1001ea12
// FUNCTION: MW2MATROX 0x10073a5c
// FUNCTION: MW23DFX 0x100033e0
// FUNCTION: MW2ATI 0x10003070
// FUNCTION: MW2S3 0x10009050
// FUNCTION: MW2POWERVR 0x10002e20
void RunMapView(void)
{
	g_previousMapViewMode = g_mapViewMode;
	g_mapViewMode = 4;
	if (g_cockpitLayoutIndex <= 2) {
		DrawCockpitView();
	}
	else if (g_cockpitLayoutIndex == 4 && g_requestedCockpitView <= 2) {
		SwitchCockpitView();
	}
}

#ifdef MW2_POWERVR
// The PowerVR edition's: as the others' below, but the satellite view is the renderer's scene seen
// from above. Entering it (3) turns the 3D view's fog, the grid object and the ground's texture
// off, hides the sky and pulls the camera's far plane in to none; leaving it (5) restores them. The
// frame callback is put back when the view next moves from the satellite view to a cockpit view,
// and restoring the overlay settings also ends the satellite view's turn as the previous view.
// FUNCTION: MW2POWERVR 0x10002e60
MechS32 SwitchCockpitView(void)
{
	MechS32 changed;
	CockpitLayout* layout;
	MechS32 sound;

	changed = FALSE;
	if (g_cockpitLayoutIndex <= 2 && g_previousCockpitView == 4 && g_hudSettingsSaved) {
		g_showCrosshair = g_savedShowCrosshair;
		g_showTargetMarker = g_savedShowTargetMarker;
		g_hudSettingsSaved = 0;
		g_previousCockpitView = g_cockpitLayoutIndex;
	}

	if (g_cockpitLayoutIndex == 4 && (g_localMechLost || (g_players[g_localPlayerId]->m_flags & 6))) {
		g_requestedCockpitView = 5;
	}

	if (g_cockpitLayoutIndex != g_requestedCockpitView) {
		changed = TRUE;
		if (g_cockpitLayoutIndex == 4 && g_requestedCockpitView <= 2) {
			g_renderSettings.m_frameDrawCallback = g_savedFrameDrawCallback;
		}

		switch (g_requestedCockpitView) {
		case 0:
			g_previousCockpitView = g_cockpitLayoutIndex;
			g_cockpitLayoutIndex = 0;
			break;
		case 1:
			g_previousCockpitView = g_cockpitLayoutIndex;
			g_cockpitLayoutIndex = 1;
			break;
		case 2:
			g_previousCockpitView = g_cockpitLayoutIndex;
			g_cockpitLayoutIndex = 2;
			break;
		case 4:
			g_previousCockpitView = g_cockpitLayoutIndex;
			g_cockpitLayoutIndex = 4;
			if (!g_hudSettingsSaved) {
				g_savedShowCrosshair = g_showCrosshair;
				g_showCrosshair = 0;
				g_savedShowTargetMarker = g_showTargetMarker;
				g_showTargetMarker = 0;
				g_savedShowHud = g_showHud;
				g_hudSettingsSaved = 1;
			}
			break;
		case 3:
			g_requestedCockpitView = 4;
			g_savedFrameDrawCallback = g_renderSettings.m_frameDrawCallback;
			g_renderSettings.m_frameDrawCallback = DrawCockpitView;
			layout = g_cockpitLayouts[4];
			sound = layout->m_sounds[0];
			if (sound != -1) {
				PlaySoundEffect(sound, 100, 0x40, 5, 0x50);
			}

			PlayCockpitSound(0x12, -1);
			g_satelliteSavedFog = g_a3dMainView.m_fog;
			if (g_satelliteSavedFog) {
				A3D_SetQuality(&g_a3dMainView, c_a3dQualityFog, 0);
			}

			g_satelliteSavedGrid = g_gridObjectShown;
			if (g_satelliteSavedGrid) {
				ShowGridObject(0);
			}

			FUN_100602c0(0);
			FUN_1005f3f0(g_a3dSkyList);
			FUN_1005ff50(g_a3dMainView.m_camera, g_eyepoint->m_fovX, 50.0f, 0.0f);
			break;
		case 5:
			g_requestedCockpitView = g_previousCockpitView;
			layout = g_cockpitLayouts[4];
			sound = layout->m_sounds[1];
			if (sound != -1) {
				PlaySoundEffect(sound, 100, 0x40, 5, 0x50);
			}

			if (g_viewMode == c_viewTrack) {
				PlayCockpitSound(0x11, -1);
			}

			if (g_satelliteSavedFog) {
				A3D_SetQuality(&g_a3dMainView, c_a3dQualityFog, 1);
			}

			if (g_satelliteSavedGrid) {
				ShowGridObject(1);
			}

			FUN_100602c0(1);
			FUN_1005f450(g_a3dSkyList);
			FUN_1005ff50(g_a3dMainView.m_camera, g_eyepoint->m_fovX, 50.0f, g_eyepoint->m_farPlane);
			break;
		default:
			break;
		}
	}

	return changed;
}
#else
// Moves to the cockpit view g_requestedCockpitView asks for: 0 to 2 directly, 3 into the satellite view
// (4) with its own frame callback, and 5 back out to the view it was entered from. Keeps the
// overlay settings the satellite view changes while a cockpit view shows, and leaves it when the
// player dies. Returns whether the view changed.
// FUNCTION: MW2 0x1003ddd7
// FUNCTION: MW2GBL 0x1004d127
// FUNCTION: MW2PREMERCS 0x1001ea67
// FUNCTION: MW2MATROX 0x10073ab1
// FUNCTION: MW23DFX 0x10003420
// FUNCTION: MW2ATI 0x100030b0
// FUNCTION: MW2S3 0x10009090
MechS32 SwitchCockpitView(void)
{
	MechS32 changed;
	CockpitLayout* layout;
	MechS32 sound;

	changed = FALSE;
	if (g_cockpitLayoutIndex <= 2 && g_previousCockpitView == 4 && g_hudSettingsSaved) {
		g_showCrosshair = g_savedShowCrosshair;
		g_showTargetMarker = g_savedShowTargetMarker;
		g_hudSettingsSaved = 0;
	}

	if (g_cockpitLayoutIndex == 4 && (g_localMechLost || (g_players[g_localPlayerId]->m_flags & 6))) {
		g_requestedCockpitView = 5;
	}

	if (g_cockpitLayoutIndex != g_requestedCockpitView) {
		changed = TRUE;
		switch (g_requestedCockpitView) {
		case 0:
			g_previousCockpitView = g_cockpitLayoutIndex;
			g_cockpitLayoutIndex = 0;
			break;
		case 1:
			g_previousCockpitView = g_cockpitLayoutIndex;
			g_cockpitLayoutIndex = 1;
			break;
		case 2:
			g_previousCockpitView = g_cockpitLayoutIndex;
			g_cockpitLayoutIndex = 2;
			break;
		case 4:
			g_previousCockpitView = g_cockpitLayoutIndex;
			g_cockpitLayoutIndex = 4;
			if (!g_hudSettingsSaved) {
				g_savedShowCrosshair = g_showCrosshair;
				g_showCrosshair = 0;
				g_savedShowTargetMarker = g_showTargetMarker;
				g_showTargetMarker = 0;
				g_savedShowHud = g_showHud;
				g_hudSettingsSaved = 1;
			}
			break;
		case 3:
			g_requestedCockpitView = 4;
			g_savedFrameDrawCallback = g_renderSettings.m_frameDrawCallback;
			g_renderSettings.m_frameDrawCallback = DrawCockpitView;
			layout = g_cockpitLayouts[4];
			sound = layout->m_sounds[0];
			if (sound != -1) {
				PlaySoundEffect(sound, 100, 0x40, 5, 0x50);
			}

			PlayCockpitSound(0x12, -1);
			break;
		case 5:
			g_renderSettings.m_frameDrawCallback = g_savedFrameDrawCallback;
			g_requestedCockpitView = g_previousCockpitView;
			layout = g_cockpitLayouts[4];
			sound = layout->m_sounds[1];
			if (sound != -1) {
				PlaySoundEffect(sound, 100, 0x40, 5, 0x50);
			}

			if (g_viewMode == c_viewTrack) {
				PlayCockpitSound(0x11, -1);
			}
			break;
		default:
			break;
		}
	}

	return changed;
}
#endif

// Draws the current cockpit view (the frame callback in the satellite view): switches views as
// asked, then draws the map, damaged while the radar panel is.
// FUNCTION: MW2 0x1003e03c
// FUNCTION: MW2GBL 0x1004d38c
// FUNCTION: MW2PREMERCS 0x1001eccc
// FUNCTION: MW2MATROX 0x10073d16
// FUNCTION: MW23DFX 0x10003600
// FUNCTION: MW2ATI 0x10003290
// FUNCTION: MW2S3 0x10009270
// FUNCTION: MW2POWERVR 0x10003110
void DrawCockpitView(void)
{
	SwitchCockpitView();
	if (g_cockpitPanels[c_panelRadar]->m_damage) {
		DrawDamagedMapView();
	}
	else {
		DrawMapView();
	}
}

#ifdef MW2_POWERVR
// The PowerVR edition's map: as the others' below, but its satellite view (4) leaves the terrain to
// the renderer, installing none of the game's shape filter and hooks and wiping nothing, and draws
// its 2D part apart (FUN_10003310), so the view returns right after drawing the scene, without
// EndMapView. So does a map view while the previous cockpit view was the satellite view.
// FUNCTION: MW2POWERVR 0x10003130
void DrawMapView(void)
{
	MechS32 farPlane;
	MechScalar heading;
	MechScalar angle;
	struct SceneObject* obj;
	MechS32 zoom;
	MechScalar pose[7];
	PANE* viewport;
	CockpitLayout* layout;
	MechS32 range;
	MechScalar z;
	MechScalar y;
	MechScalar x;
	MechS32 slot;
	Player* player;
	MapViewFlags flags;

	if (g_cockpitLayoutIndex == 0) {
		return;
	}

	layout = g_cockpitLayouts[g_cockpitLayoutIndex];
	if (!layout) {
		return;
	}

	player = g_players[g_localPlayerId];
	viewport = layout->m_viewport;
	slot = layout->m_paneSlot;
	g_panes[slot] = *viewport;
	angle = player->m_mech->m_torsoTwist.m_value;
	heading = player->m_heading;
	pose[4] = FIXED_CONST(90);
	pose[5] = 0;
	switch (g_cockpitLayoutIndex) {
	case 1:
	case 2:
		pose[3] = heading;
		break;
	case 4:
		pose[3] = 0;
		angle += heading;
		break;
	default:
		pose[3] = 0;
		angle = 0;
		break;
	}

	if (!g_mapFollowsFreeEye) {
		x = y = z = 0;
		obj = player->m_eyeObj;
		if (obj) {
			GetObjPosition(obj, &x, &y, &z);
		}

		pose[0] = x;
		pose[2] = z;
	}
	else {
		pose[0] = g_eyepoint->m_x;
		pose[2] = g_eyepoint->m_z;
	}

	range = layout->m_range;
	pose[1] = range;
	if (g_mapShadeBase < 0) {
		farPlane = range - g_mapShadeBase;
	}
	else {
		farPlane = range;
	}

	BeginMapView(pose, slot, range, farPlane);
	if (g_cockpitLayoutIndex == 4) {
		zoom = GetViewMode();
		SetViewMode(c_viewSatellite);
		ChoosePlayerDetailLevels();
		SetViewMode(zoom);
		flags.m_bits = 0;
		DrawMapViewScene(flags);
	}

	if (g_cockpitLayoutIndex == 4 || g_previousCockpitView == 4) {
		return;
	}

	if (g_cockpitLayoutIndex != 4 || !(player->m_flags & 0x16)) {
		DrawMapFieldOfView(layout, angle);
	}

	DrawMapContents(layout);
	EndMapView();
	if (layout->m_gauges[0]) {
		layout->m_gauges[0](viewport, layout->m_colors[12]);
	}

	if (g_mapViewMode == 4 && (g_cockpitLayoutIndex != 4 || g_satelliteStaticState <= 1)) {
		DrawMapViewText(layout);
	}
}
#else
// Draws the current cockpit view's map: sets its pane up from the view, looking down on
// the player's weapon object (or the free eyepoint) from the view's range. The satellite view (4)
// draws the terrain with its own shape filter, face and polygon hooks, over a cleared view. Then
// the field of view, the icons, the view's own gauge and, in the map views, the readouts.
// The pose has a seventh element nothing uses.
// MW2MATROX clears the satellite view with the A3D pane wipe (FUN_1005f8a0); BeginMapView and
// EndMapView (mapview.c) have no MW2MATROX annotation yet.
// FUNCTION: MW2 0x1003e06c
// FUNCTION: MW2GBL 0x1004d3bc
// FUNCTION: MW2PREMERCS 0x1001ecfc
// FUNCTION: MW2MATROX 0x10073d46
// FUNCTION: MW23DFX 0x10003620
// FUNCTION: MW2ATI 0x100032b0
// FUNCTION: MW2S3 0x10009290
void DrawMapView(void)
{
	MechS32 farPlane;
	MechScalar heading;
	MechScalar angle;
	struct SceneObject* obj;
	MechS32 zoom;
	MechScalar pose[7];
	PANE* viewport;
	CockpitLayout* layout;
	MechS32 range;
	MechScalar z;
	MechScalar y;
	MechScalar x;
	MechS32 slot;
	Player* player;
	MapViewFlags flags;

	if (g_cockpitLayoutIndex == 0) {
		return;
	}

	layout = g_cockpitLayouts[g_cockpitLayoutIndex];
	if (!layout) {
		return;
	}

	player = g_players[g_localPlayerId];
	viewport = layout->m_viewport;
	slot = layout->m_paneSlot;
	g_panes[slot] = *viewport;
	angle = player->m_mech->m_torsoTwist.m_value;
	heading = player->m_heading;
	pose[4] = FIXED_CONST(90);
	pose[5] = 0;
	switch (g_cockpitLayoutIndex) {
	case 1:
	case 2:
		pose[3] = heading;
		break;
	case 4:
		pose[3] = 0;
		angle += heading;
		break;
	default:
		pose[3] = 0;
		angle = 0;
		break;
	}

	if (!g_mapFollowsFreeEye) {
		x = y = z = 0;
		obj = player->m_eyeObj;
		if (obj) {
			GetObjPosition(obj, &x, &y, &z);
		}

		pose[0] = x;
		pose[2] = z;
	}
	else {
		pose[0] = g_eyepoint->m_x;
		pose[2] = g_eyepoint->m_z;
	}

	range = layout->m_range;
	pose[1] = range;
	if (g_mapShadeBase < 0) {
		farPlane = range - g_mapShadeBase;
	}
	else {
		farPlane = range;
	}

	BeginMapView(pose, slot, range, farPlane);
	if (g_cockpitLayoutIndex == 4) {
		g_renderSettings.m_shapeFilter = MapShapeFilter;
		g_renderSettings.m_drawFace = (MechS32 (*)()) SatelliteFaceColor;
		g_renderSettings.m_drawPolygon = SatelliteDrawPolygon;
		zoom = GetViewMode();
		SetViewMode(c_viewSatellite);
		ChoosePlayerDetailLevels();
		SetViewMode(zoom);
#ifdef MW2_A3D
		A3D_PANE_WIPE(viewport, PIXEL_COLOR(g_groundColor));
#else
		VFX_pane_wipe(viewport, PIXEL_COLOR(g_groundColor));
#endif
		flags.m_bits = 0;
		DrawMapViewScene(flags);
	}

	if (g_cockpitLayoutIndex != 4 || !(player->m_flags & 0x16)) {
		DrawMapFieldOfView(layout, angle);
	}

	DrawMapContents(layout);
	EndMapView();
	if (layout->m_gauges[0]) {
		layout->m_gauges[0](viewport, layout->m_colors[12]);
	}

	if (g_mapViewMode == 4 && (g_cockpitLayoutIndex != 4 || g_satelliteStaticState <= 1)) {
		DrawMapViewText(layout);
	}
#ifdef MW2_KEY_COLOR

	FUN_10088280(viewport);
#endif
}
#endif

#ifdef MW2_POWERVR
// The PowerVR edition's satellite view draws its 2D part apart, into the frame SGL hands over
// (FUN_10007db0): the field of view, the map's contents and the readouts.
// FUNCTION: MW2POWERVR 0x10003310
void FUN_10003310(void)
{
	CockpitLayout* layout;
	Player* player;
	MechScalar angle;

	layout = g_cockpitLayouts[g_cockpitLayoutIndex];
	if (layout) {
		player = g_players[g_localPlayerId];
		angle = player->m_mech->m_torsoTwist.m_value + player->m_heading;
		if (!(player->m_flags & 0x16)) {
			DrawMapFieldOfView(layout, angle);
		}

		DrawMapContents(layout);
		EndMapView();
		if (g_mapViewMode == 4 && g_satelliteStaticState <= 1) {
			DrawMapViewText(layout);
		}
	}
}
#endif

#ifdef MW2_MFD_PANELS
// Draws the satellite view into p_pane, as DrawMapView draws it into its own viewport, without
// the gauges and readouts: an MFD's mode 6.
// FUNCTION: MW2PREMERCS 0x1001efbc
void DrawSatelliteToPane(PANE* p_pane)
{
	MechS32 farPlane;
	MechScalar heading;
	MechScalar angle;
	struct SceneObject* obj;
	MechS32 zoom;
	MechScalar pose[7];
	CockpitLayout* layout;
	MechS32 range;
	MechScalar z;
	MechScalar y;
	MechScalar x;
	MechS32 slot;
	Player* player;
	MapViewFlags flags;
	MechS32 savedLayout;

	savedLayout = g_cockpitLayoutIndex;
	g_cockpitLayoutIndex = 4;
	layout = g_cockpitLayouts[g_cockpitLayoutIndex];
	if (!layout) {
		return;
	}

	player = g_players[g_localPlayerId];
	slot = layout->m_paneSlot;
	g_panes[slot] = *p_pane;
	angle = player->m_mech->m_torsoTwist.m_value;
	heading = player->m_heading;
	pose[4] = FIXED_CONST(90);
	pose[5] = 0;
	switch (g_cockpitLayoutIndex) {
	case 1:
	case 2:
		pose[3] = heading;
		break;
	case 4:
		pose[3] = 0;
		angle += heading;
		break;
	default:
		pose[3] = 0;
		angle = 0;
		break;
	}

	if (!g_mapFollowsFreeEye) {
		x = y = z = 0;
		obj = player->m_eyeObj;
		if (obj) {
			GetObjPosition(obj, &x, &y, &z);
		}

		pose[0] = x;
		pose[2] = z;
	}
	else {
		pose[0] = g_eyepoint->m_x;
		pose[2] = g_eyepoint->m_z;
	}

	range = layout->m_range;
	pose[1] = range;
	if (g_mapShadeBase < 0) {
		farPlane = range - g_mapShadeBase;
	}
	else {
		farPlane = range;
	}

	BeginMapView(pose, slot, range, farPlane);
	if (g_cockpitLayoutIndex == 4) {
		g_renderSettings.m_shapeFilter = MapShapeFilter;
		g_renderSettings.m_drawFace = (MechS32 (*)()) SatelliteFaceColor;
		g_renderSettings.m_drawPolygon = SatelliteDrawPolygon;
		zoom = GetViewMode();
		SetViewMode(c_viewSatellite);
		ChoosePlayerDetailLevels();
		SetViewMode(zoom);
		VFX_pane_wipe(p_pane, PIXEL_COLOR(g_groundColor));
		flags.m_bits = 0;
		DrawMapViewScene(flags);
	}

	if (g_cockpitLayoutIndex != 4 || !(player->m_flags & 0x16)) {
		DrawFieldOfViewToPane(p_pane, layout, angle);
	}

	DrawMapContents(layout);
	EndMapView();
	g_cockpitLayoutIndex = savedLayout;
}
#endif

// Draws the map view's contents: the nav points, the center icon and the other players and
// things, and the target.
// The original has an unused local (unused).
// MW2MATROX: DrawMapTarget has no MW2MATROX annotation (the Matrox edition places it before IsNavReached),
// so its call stays unnamed.
// FUNCTION: MW2 0x1003e32c
// FUNCTION: MW2GBL 0x1004d67c
// FUNCTION: MW2PREMERCS 0x1001f229
// FUNCTION: MW2MATROX 0x10074024
// FUNCTION: MW23DFX 0x10003830
// FUNCTION: MW2ATI 0x100034c0
// FUNCTION: MW2S3 0x100094a0
// FUNCTION: MW2POWERVR 0x10003380
void DrawMapContents(CockpitLayout* p_layout)
{
	MechS32 id;
	PANE* viewport;
#ifdef MW2_FLOAT_SCALARS
	MechS32 y;
	MechS32 x;
#else
	MapPoint center;
#endif
	Player* player;
	void* shape;

	viewport = p_layout->m_viewport;
	player = g_players[g_localPlayerId];
	DrawMapNavPoints(p_layout);
	if (g_cockpitLayoutIndex != 4) {
#ifdef MW2_FLOAT_SCALARS
		x = (viewport->m_x1 - viewport->m_x0 + 1) >> 1;
		y = (viewport->m_y1 - viewport->m_y0 + 1) >> 1;
#else
		center.m_xy.m_x = (viewport->m_x1 - viewport->m_x0 + 1) >> 1;
		center.m_xy.m_y = (viewport->m_y1 - viewport->m_y0 + 1) >> 1;
#endif
		id = p_layout->m_icons[0][0] + HUD_ART_RESOLUTION;
		shape = LoadCachedResource(g_mw2PrjHandle, id, g_resTagShp, 0);
		if (shape) {
#ifdef MW2_FLOAT_SCALARS
			VFX_shape_draw(viewport, shape, 0, x, y);
#else
			VFX_shape_draw(viewport, shape, 0, center.m_xy.m_x, center.m_xy.m_y);
#endif
			UnlockCachedResource(id, g_resTagShp);
			DrawMapUnits(p_layout);
		}
	}

	DrawMapTarget(p_layout);
}

#ifndef MW2_ACCEL
#include "mapicon.c"
#endif

// Draws the other live players and the live game things, by side.
// FUNCTION: MW2 0x1003e4cd
// FUNCTION: MW2GBL 0x1004d81b
// FUNCTION: MW2PREMERCS 0x1001f3ca
// FUNCTION: MW2MATROX 0x10074102
// FUNCTION: MW23DFX 0x10003960
// FUNCTION: MW2ATI 0x100035f0
// FUNCTION: MW2S3 0x100095c0
// FUNCTION: MW2POWERVR 0x100034b0
void DrawMapUnits(CockpitLayout* p_layout)
{
	MechS32 i;
	Player* player;
	MechS32 icon;
	GameThing* thing;
#ifdef MW2_FLOAT_SCALARS
	Vector3 pos;
#else
	MapPoint pos;
#endif

	for (i = 0; i < g_playerCount; i++) {
		if (i != g_localPlayerId) {
			player = g_players[i];
			if ((player->m_flags & 0x1400) && !(player->m_flags & 0x800) && !(player->m_flags & 0x4000) &&
				!(player->m_flags & 0x16)) {
#ifdef MW2_FLOAT_SCALARS
				pos.m_x = player->m_position.m_x;
				pos.m_y = player->m_position.m_y;
				pos.m_z = player->m_position.m_z;
				icon = p_layout->m_icons[1][GetPlayerSide(i)];
				DrawMapIcon(p_layout, &pos, icon);
#else
				pos.m_xy.m_x = player->m_position.m_x;
				pos.m_xy.m_y = player->m_position.m_y;
				pos.m_z = player->m_position.m_z;
				icon = p_layout->m_icons[1][GetPlayerSide(i)];
				DrawMapIcon(p_layout, pos, icon);
#endif
			}
		}
	}

	for (i = 0; i < g_gameThingCount; i++) {
		thing = &g_gameThings[i];
		if ((thing->m_flags & 0x1400) && !(thing->m_flags & 0x1e)) {
#ifdef MW2_FLOAT_SCALARS
			GetStaticObjectPosition(thing->m_staticObject, &pos.m_x, &pos.m_y, &pos.m_z);
			icon = p_layout->m_icons[1][GetThingSide(i)];
			DrawMapIcon(p_layout, &pos, icon);
#else
			GetStaticObjectPosition(thing->m_staticObject, &pos.m_xy.m_x, &pos.m_xy.m_y, &pos.m_z);
			icon = p_layout->m_icons[1][GetThingSide(i)];
			DrawMapIcon(p_layout, pos, icon);
#endif
		}
	}
}

// The Matrox edition places DrawMapIcon here, and IsNavReached after DrawMapTarget.
#ifdef MW2_ACCEL
#include "mapicon.c"
#else
#include "navreached.c"
#endif

#ifdef MW2_PLAYER_UNK_MEMBERS
// The early Mercenaries build's draws the local player's target and then its nav target
// (m_navTargetInfo) the same way.
// FUNCTION: MW2PREMERCS 0x1001f588
void DrawMapTarget(CockpitLayout* p_layout)
{
	MechS32 index;
	Player* player;
	MechS32 visible;
	MechS32 icon;
	MechS32 side;
	MechS32 kind;
	PANE* viewport;
	MapPoint pos;
	MechS32 count;
	MechS32 row;
	MechU32 target;
	void* shape;

	viewport = p_layout->m_viewport;
	icon = -1;
	count = 2;
	player = g_players[g_localPlayerId];
	pos.m_xy.m_x = player->m_targetInfo.m_position.m_x;
	pos.m_xy.m_y = player->m_targetInfo.m_position.m_y;
	pos.m_z = player->m_targetInfo.m_position.m_z;
	visible = ProjectMapPoint(&pos);
	if (visible && p_layout->m_gauges[1]) {
		visible = p_layout->m_gauges[1](viewport, pos.m_xy);
	}

	target = player->m_targetInfo.m_target;
	while (count) {
		if (!target || (target & 0x1000)) {
		}
		else {
			kind = target & 0xf00;
			index = target & 0xff;
			switch (kind) {
			case 0x200:
				side = GetPlayerSide(index);
				if ((g_players[index]->m_flags & 0x1400) && !(g_players[index]->m_flags & 0x800)) {
					row = 2;
				}
				else {
					row = 3;
				}
				break;
			case 0x400:
				side = GetThingSide(index);
				if (g_gameThings[index].m_flags & 0x1400) {
					row = 2;
				}
				else {
					row = 3;
				}
				break;
			case 0x100:
				if (visible) {
					if (IsNavReached(&g_navTable[index], g_localStar)) {
						side = 1;
					}
					else {
						side = 0;
					}
				}
				else {
					side = 0;
				}

				row = 5;
				break;
			default:
				return;
				break;
			}

			if (!visible) {
				row = 6;
			}

			icon = p_layout->m_icons[row][side];
			if (!icon) {
				return;
			}

			shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + icon, g_resTagShp, 0);
			if (shape) {
				if (visible) {
					VFX_shape_draw(viewport, shape, 0, pos.m_xy.m_x, pos.m_xy.m_y);
				}
				else if (p_layout->m_gauges[2]) {
					p_layout->m_gauges[2](viewport, &pos, &pos);
					VFX_shape_draw(viewport, shape, 0, pos.m_xy.m_x, pos.m_xy.m_y);
				}

				UnlockCachedResource(HUD_ART_RESOLUTION + icon, g_resTagShp);
			}
		}

		pos.m_xy.m_x = player->m_navTargetInfo.m_position.m_x;
		pos.m_xy.m_y = player->m_navTargetInfo.m_position.m_y;
		pos.m_z = player->m_navTargetInfo.m_position.m_z;
		visible = ProjectMapPoint(&pos);
		if (visible && p_layout->m_gauges[1]) {
			visible = p_layout->m_gauges[1](viewport, pos.m_xy);
		}

		target = player->m_navTargetInfo.m_target;
		count--;
	}
}
#else
// Draws the local player's target: in the view, or clamped to its edge when outside it.
// FUNCTION: MW2 0x1003e689
// FUNCTION: MW2GBL 0x1004d9d7
// FUNCTION: MW2MATROX 0x1007432d
// FUNCTION: MW23DFX 0x10003a60
// FUNCTION: MW2ATI 0x100036f0
// FUNCTION: MW2S3 0x100096c0
// FUNCTION: MW2POWERVR 0x100035b0
void DrawMapTarget(CockpitLayout* p_layout)
{
	MechS32 row;
	MechS32 index;
	Player* player;
	MechS32 visible;
	MechS32 side;
	MechS32 kind;
	PANE* viewport;
	MechS32 icon;
#ifdef MW2_FLOAT_SCALARS
	Vector3 pos;
	Point screen;
#else
	MapPoint pos;
#endif
	MechU32 target;
	void* shape;

	viewport = p_layout->m_viewport;
	icon = -1;
	player = g_players[g_localPlayerId];
#ifdef MW2_FLOAT_SCALARS
	pos.m_x = player->m_targetInfo.m_position.m_x;
	pos.m_y = player->m_targetInfo.m_position.m_y;
	pos.m_z = player->m_targetInfo.m_position.m_z;
	visible = ProjectMapPoint(&pos, &screen);
	if (visible && p_layout->m_gauges[1]) {
		visible = p_layout->m_gauges[1](viewport, &screen);
	}
#else
	pos.m_xy.m_x = player->m_targetInfo.m_position.m_x;
	pos.m_xy.m_y = player->m_targetInfo.m_position.m_y;
	pos.m_z = player->m_targetInfo.m_position.m_z;
	visible = ProjectMapPoint(&pos);
	if (visible && p_layout->m_gauges[1]) {
		visible = p_layout->m_gauges[1](viewport, pos.m_xy);
	}
#endif

	target = player->m_targetInfo.m_target;
	if (!target || (target & 0x1000)) {
		return;
	}

	kind = target & 0xf00;
	index = target & 0xff;
	switch (kind) {
	case 0x200:
		side = GetPlayerSide(index);
		if ((g_players[index]->m_flags & 0x1400) && !(g_players[index]->m_flags & 0x800)) {
			row = 2;
		}
		else {
			row = 3;
		}
		break;
	case 0x400:
		side = GetThingSide(index);
		if (g_gameThings[index].m_flags & 0x1400) {
			row = 2;
		}
		else {
			row = 3;
		}
		break;
	case 0x100:
		if (visible) {
			if (IsNavReached(&g_navTable[index], g_localStar)) {
				side = 1;
			}
			else {
				side = 0;
			}
		}
		else {
			side = 0;
		}

		row = 5;
		break;
	default:
		return;
		break;
	}

	if (!visible) {
		row = 6;
	}

	icon = p_layout->m_icons[row][side];
	if (!icon) {
		return;
	}

	shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + icon, g_resTagShp, 0);
	if (shape) {
#ifdef MW2_FLOAT_SCALARS
		if (visible) {
			VFX_shape_draw(viewport, shape, 0, screen.m_x, screen.m_y);
		}
		else if (p_layout->m_gauges[2]) {
			p_layout->m_gauges[2](viewport, &screen, &screen);
			VFX_shape_draw(viewport, shape, 0, screen.m_x, screen.m_y);
		}
#else
		if (visible) {
			VFX_shape_draw(viewport, shape, 0, pos.m_xy.m_x, pos.m_xy.m_y);
		}
		else if (p_layout->m_gauges[2]) {
			p_layout->m_gauges[2](viewport, &pos, &pos);
			VFX_shape_draw(viewport, shape, 0, pos.m_xy.m_x, pos.m_xy.m_y);
		}
#endif

		UnlockCachedResource(HUD_ART_RESOLUTION + icon, g_resTagShp);
	}
}

#endif

#ifdef MW2_ACCEL
#include "navreached.c"
#endif

// Draws the local team's nav points, marking the ones reached.
// FUNCTION: MW2 0x1003e974
// FUNCTION: MW2GBL 0x1004dcc2
// FUNCTION: MW2PREMERCS 0x1001f902
// FUNCTION: MW2MATROX 0x1007465e
// FUNCTION: MW23DFX 0x10003c10
// FUNCTION: MW2ATI 0x100038a0
// FUNCTION: MW2S3 0x10009870
// FUNCTION: MW2POWERVR 0x10003760
void DrawMapNavPoints(CockpitLayout* p_layout)
{
#ifdef MW2_FLOAT_SCALARS
	Vector3 pos;
	Point screen;
#else
	MapPoint pos;
#endif
	MechS32 i;
	PANE* viewport;
	MechS32 icon;
	MechS32 visible;
	NavPoint* nav;
	void* shape;

	viewport = p_layout->m_viewport;
	for (i = 0; i < g_navCount; i++) {
		nav = &g_navTable[i];
		if (nav->m_team == g_localStar && nav->m_used && !(nav->m_flags & 1)) {
#ifdef MW2_FLOAT_SCALARS
			if (nav->m_obj) {
				GetObjPosition(nav->m_obj, &pos.m_x, &pos.m_y, &pos.m_z);
			}
			else {
				pos.m_x = nav->m_position[0];
				pos.m_y = nav->m_position[1];
				pos.m_z = nav->m_position[2];
			}

			visible = ProjectMapPoint(&pos, &screen);
			if (visible && p_layout->m_gauges[1]) {
				visible = p_layout->m_gauges[1](viewport, &screen);
			}
#else
			if (nav->m_obj) {
				GetObjPosition(nav->m_obj, &pos.m_xy.m_x, &pos.m_xy.m_y, &pos.m_z);
			}
			else {
				pos.m_xy.m_x = nav->m_position[0];
				pos.m_xy.m_y = nav->m_position[1];
				pos.m_z = nav->m_position[2];
			}

			visible = ProjectMapPoint(&pos);
			if (visible && p_layout->m_gauges[1]) {
				visible = p_layout->m_gauges[1](viewport, pos.m_xy);
			}
#endif

			if (visible) {
				if (IsNavReached(nav, g_localStar)) {
					icon = p_layout->m_icons[4][1];
				}
				else {
					icon = p_layout->m_icons[4][0];
				}

				if (icon != -1) {
					shape = LoadCachedResource(g_mw2PrjHandle, HUD_ART_RESOLUTION + icon, g_resTagShp, 0);
					if (shape) {
#ifdef MW2_FLOAT_SCALARS
						VFX_shape_draw(viewport, shape, 0, screen.m_x, screen.m_y);
#else
						VFX_shape_draw(viewport, shape, 0, pos.m_xy.m_x, pos.m_xy.m_y);
#endif
						UnlockCachedResource(HUD_ART_RESOLUTION + icon, g_resTagShp);
					}
				}
			}
		}
	}
}

// Draws the two lines of the view's field of view from the center, around heading p_heading.
// FUNCTION: MW2 0x1003eb22
// FUNCTION: MW2GBL 0x1004de71
// FUNCTION: MW2PREMERCS 0x1001fab0
// FUNCTION: MW2MATROX 0x1007480f
// FUNCTION: MW23DFX 0x10003d40
// FUNCTION: MW2ATI 0x100039d0
// FUNCTION: MW2S3 0x100099a0
// FUNCTION: MW2POWERVR 0x10003890
void DrawMapFieldOfView(CockpitLayout* p_layout, MechScalar p_heading)
{
	MechScalar halfFov;
	PANE* viewport;
	Point end;
	MechS32 y;
	MechS32 x;
	MechS32* colors;

	viewport = p_layout->m_viewport;
	colors = p_layout->m_colors;
#ifdef MW2_FLOAT_SCALARS
	p_heading = fmod(fmod(p_heading, 360.0) + 360.0, 360.0);
#else
	p_heading = (p_heading % 0x1680000 + 0x1680000) % 0x1680000;
#endif
	x = (viewport->m_x1 - viewport->m_x0 + 1) >> 1;
	y = (viewport->m_y1 - viewport->m_y0 + 1) >> 1;
#ifdef MW2_FLOAT_SCALARS
	halfFov = FixedAtan2(1.0f, g_eyepoint->m_fovX);
#else
	halfFov = FixedAtan2(0x10000, g_eyepoint->m_fovX);
#endif
	p_heading = FIXED_CONST(90) - p_heading;
	if (p_layout->m_gauges[3]) {
#ifdef MW2_FLOAT_SCALARS
		// The Matrox edition's map gauge takes a float heading.
		((void (*)(PANE*, MechFloat, Point*)) p_layout->m_gauges[3])(viewport, p_heading - halfFov, &end);
		VFX_line_draw(viewport, x, y, end.m_x, end.m_y, 0, PIXEL_COLOR(colors[11]));
		((void (*)(PANE*, MechFloat, Point*)) p_layout->m_gauges[3])(viewport, halfFov + p_heading, &end);
		VFX_line_draw(viewport, x, y, end.m_x, end.m_y, 0, PIXEL_COLOR(colors[11]));
#else
		p_layout->m_gauges[3](viewport, p_heading - halfFov, &end);
		VFX_line_draw(viewport, x, y, end.m_x, end.m_y, 0, colors[11]);
		p_layout->m_gauges[3](viewport, halfFov + p_heading, &end);
		VFX_line_draw(viewport, x, y, end.m_x, end.m_y, 0, colors[11]);
#endif
	}
}

#ifdef MW2_MFD_PANELS
// DrawMapFieldOfView into p_pane (DrawSatelliteToPane).
// FUNCTION: MW2PREMERCS 0x1001fbc3
void DrawFieldOfViewToPane(PANE* p_pane, CockpitLayout* p_layout, MechScalar p_heading)
{
	MechScalar halfFov;
	Point end;
	MechS32 y;
	MechS32 x;
	MechS32* colors;

	colors = p_layout->m_colors;
	p_heading = (p_heading % 0x1680000 + 0x1680000) % 0x1680000;
	x = (p_pane->m_x1 - p_pane->m_x0 + 1) >> 1;
	y = (p_pane->m_y1 - p_pane->m_y0 + 1) >> 1;
	halfFov = FixedAtan2(0x10000, g_eyepoint->m_fovX);
	p_heading = FIXED_CONST(90) - p_heading;
	if (p_layout->m_gauges[3]) {
		p_layout->m_gauges[3](p_pane, p_heading - halfFov, &end);
		VFX_line_draw(p_pane, x, y, end.m_x, end.m_y, 0, colors[11]);
		p_layout->m_gauges[3](p_pane, halfFov + p_heading, &end);
		VFX_line_draw(p_pane, x, y, end.m_x, end.m_y, 0, colors[11]);
	}
}
#endif

// Draws the view's range readout and, in the satellite view, the heading readout, formatting them
// again only when they change.
// MW2MATROX: formats the range and heading as floats.
// FUNCTION: MW2 0x1003ec35
// FUNCTION: MW2GBL 0x1004df84
// FUNCTION: MW2PREMERCS 0x1001fcce
// FUNCTION: MW2MATROX 0x10074945
// FUNCTION: MW23DFX 0x10003e50
// FUNCTION: MW2ATI 0x10003ae0
// FUNCTION: MW2S3 0x10009ab0
// FUNCTION: MW2POWERVR 0x100039a0
void DrawMapViewText(CockpitLayout* p_layout)
{
#ifdef MW2_FLOAT_SCALARS
	MechFloat value;
#else
	MechDouble value;
#endif
	MechChar* units;
#ifndef MW2_FLOAT_SCALARS
	MechS32 range;
#endif
	void* font;
	PANE* viewport;
	MechScalar heading;
	Player* player;
#ifndef MW2_FLOAT_SCALARS
	MechDouble degrees;
#endif

	viewport = p_layout->m_viewport;
	player = g_players[g_localPlayerId];
	font = LoadCachedResource(g_mw2PrjHandle, p_layout->m_font + HUD_ART_RESOLUTION, g_resTagFont, 0);
	if (font) {
		if (p_layout->m_range != p_layout->m_formattedRange) {
#ifdef MW2_FLOAT_SCALARS
			value = p_layout->m_range / 2;
			if (value >= 100000) {
				value = value / 100000;
				units = p_layout->m_longUnit;
			}
			else {
				value = value / 100;
				units = p_layout->m_shortUnit;
			}
#else
			range = p_layout->m_range / 2;
			if (range >= 100000) {
				range = FixedDiv16(range, 100000);
				units = p_layout->m_longUnit;
			}
			else {
				range = FixedDiv16(range, 100);
				units = p_layout->m_shortUnit;
			}

			value = range / 65536.0;
#endif
			sprintf(p_layout->m_rangeText, "%s%3.1lf%s", p_layout->m_rangeLabel, value, units);
			p_layout->m_formattedRange = p_layout->m_range;
		}

		VFX_string_draw(
			viewport,
			p_layout->m_rangeTextOrigin.m_x,
			p_layout->m_rangeTextOrigin.m_y,
			font,
			p_layout->m_rangeText,
			g_textColors
		);
		if (g_cockpitLayoutIndex == 4) {
			heading = player->m_heading;
#ifdef MW2_FLOAT_SCALARS
			heading = fmod(fmod(heading, 360.0) + 360.0, 360.0);
			if (p_layout->m_formattedHeading != heading) {
				sprintf(p_layout->m_headingText, "%s%3.1lf", p_layout->m_headingLabel, heading);
#else
			heading = (heading % 0x1680000 + 0x1680000) % 0x1680000;
			if (p_layout->m_formattedHeading != heading) {
				degrees = heading / 65536.0;
				sprintf(p_layout->m_headingText, "%s%3.1lf", p_layout->m_headingLabel, degrees);
#endif
				p_layout->m_formattedHeading = heading;
			}

			VFX_string_draw(
				viewport,
				p_layout->m_headingTextOrigin.m_x,
				p_layout->m_headingTextOrigin.m_y,
				font,
				p_layout->m_headingText,
				g_textColors
			);
		}

		UnlockCachedResource(p_layout->m_font + HUD_ART_RESOLUTION, g_resTagFont);
	}
}

// Cycles the three cockpit views.
// FUNCTION: MW2 0x1003ee26
// FUNCTION: MW2GBL 0x1004e175
// FUNCTION: MW2PREMERCS 0x1001febf
// FUNCTION: MW2MATROX 0x10074b45
// FUNCTION: MW23DFX 0x10003fb0
// FUNCTION: MW2ATI 0x10003c40
// FUNCTION: MW2S3 0x10009c10
// FUNCTION: MW2POWERVR 0x10003b00
void CycleCockpitView(void)
{
	if (g_cockpitLayoutIndex <= 2 && g_requestedCockpitView <= 2) {
		g_requestedCockpitView = g_cockpitLayoutIndex + 1;
		g_requestedCockpitView %= 3;
	}
}

// FUNCTION: MW2 0x1003ee69
// FUNCTION: MW2GBL 0x1004e1b8
// FUNCTION: MW2PREMERCS 0x1001ff02
// FUNCTION: MW2MATROX 0x10074b88
// FUNCTION: MW23DFX 0x10003fe0
// FUNCTION: MW2ATI 0x10003c70
// FUNCTION: MW2S3 0x10009c40
// FUNCTION: MW2POWERVR 0x10003b30
MechS32 IsSatelliteView(void)
{
	return g_cockpitLayoutIndex == 4;
}

// FUNCTION: MW2 0x1003ee92
// FUNCTION: MW2GBL 0x1004e1e1
// FUNCTION: MW2PREMERCS 0x1001ff2b
// FUNCTION: MW2MATROX 0x10074bb1
// FUNCTION: MW23DFX 0x10003ff0
// FUNCTION: MW2ATI 0x10003c80
// FUNCTION: MW2S3 0x10009c50
// FUNCTION: MW2POWERVR 0x10003b40
void LeaveSatelliteView(void)
{
	if (g_cockpitLayoutIndex == 4) {
		ToggleSatelliteView();
	}
}

#ifdef MW2_MFD_PANELS
// Asks for cockpit layout p_layout (the saved HUD's: ApplyMfdModes): straight from one map view
// to another, else by way of view 5 (from a layout above 2, back to p_layout after it) or 3.
// FUNCTION: MW2PREMERCS 0x1001ff48
void RequestCockpitLayout(MechS32 p_layout)
{
	if (g_cockpitLayoutIndex == p_layout) {
		return;
	}
	else if (g_cockpitLayoutIndex <= 2 && p_layout <= 2) {
		g_requestedCockpitView = p_layout;
	}
	else if (g_cockpitLayoutIndex > 2) {
		g_requestedCockpitView = 5;
		g_previousCockpitView = p_layout;
	}
	else {
		g_requestedCockpitView = 3;
	}
}
#endif

// Leaves the satellite view, or else enters it from a cockpit view.
// FUNCTION: MW2 0x1003eeaf
// FUNCTION: MW2GBL 0x1004e1fe
// FUNCTION: MW2PREMERCS 0x1001ffbe
// FUNCTION: MW2MATROX 0x10074bce
// FUNCTION: MW23DFX 0x10004000
// FUNCTION: MW2ATI 0x10003c90
// FUNCTION: MW2S3 0x10009c60
// FUNCTION: MW2POWERVR 0x10003b50
void ToggleSatelliteView(void)
{
#ifdef MW2_POWERVR
	DebugPrintInternal("ToggleRadarMap\n");
#endif
	if (g_cockpitLayoutIndex == 4 && g_requestedCockpitView == 4) {
		g_requestedCockpitView = 5;
	}
	else if (g_cockpitLayoutIndex <= 2 && g_requestedCockpitView <= 2) {
		g_requestedCockpitView = 3;
	}
}

// Zooms the current view's map: p_zoom 0 resets the range, 1 halves it (wrapping to the longest
// below the shortest) and 2 doubles it (wrapping to the shortest).
// FUNCTION: MW2 0x1003ef07
// FUNCTION: MW2GBL 0x1004e256
// FUNCTION: MW2PREMERCS 0x10020016
// FUNCTION: MW2MATROX 0x10074c26
// FUNCTION: MW23DFX 0x10004040
// FUNCTION: MW2ATI 0x10003cd0
// FUNCTION: MW2S3 0x10009ca0
// FUNCTION: MW2POWERVR 0x10003ba0
void ZoomMapView(MechS32 p_zoom)
{
	CockpitLayout* layout;

	layout = g_cockpitLayouts[g_cockpitLayoutIndex];
	if (!layout) {
		return;
	}

	switch (p_zoom) {
	case 0:
		layout->m_range = layout->m_startRange;
		break;
	case 1:
#ifdef MW2_FLOAT_SCALARS
		layout->m_range /= 2;
#else
		layout->m_range = FixedDiv16(layout->m_range, 0x20000);
#endif
		if (layout->m_minRange > layout->m_range) {
			layout->m_range = layout->m_maxRange;
		}
		break;
	case 2:
#ifdef MW2_FLOAT_SCALARS
		layout->m_range <<= 1;
#else
		layout->m_range = FixedMul16(layout->m_range, 0x20000);
#endif
		if (layout->m_maxRange < layout->m_range) {
			layout->m_range = layout->m_minRange;
		}
		break;
	}

#ifdef MW2_FLOAT_SCALARS
	layout->m_zoom = layout->m_startRange / layout->m_range;
#else
	layout->m_zoom = FixedDiv16(layout->m_startRange, layout->m_range);
#endif
}

// The map view's shape filter (RenderSettings::m_shapeFilter): skips dead players' shapes and
// shapes of types 0x30 and 0x70, then culls through CullMapViewShape.
// FUNCTION: MW2 0x1003f00d
// FUNCTION: MW2GBL 0x1004e35c
// FUNCTION: MW2PREMERCS 0x1002011c
// FUNCTION: MW2MATROX 0x10074d0c
// FUNCTION: MW23DFX 0x100040b0
// FUNCTION: MW2ATI 0x10003d40
// FUNCTION: MW2S3 0x10009d10
MechS32 MapShapeFilter(Shape* p_shape)
{
	MechS32 type;
	MechS32 flags;
	MechS32 skip;
	MechS32 kind;

	skip = FALSE;
	kind = p_shape->m_kind & 0xf00;
	if (kind == 0x100) {
		flags = g_players[p_shape->m_owner]->m_flags;
		if (flags & 0x16) {
			skip = TRUE;
		}
		else {
			skip = FALSE;
		}
	}
	else {
		type = p_shape->m_kind & 0xf0;
		switch (type) {
		case 0x30:
		case 0x70:
			skip = TRUE;
			break;
		default:
			break;
		}
	}

	if (!skip) {
		skip = CullMapViewShape(p_shape);
	}

	return skip;
}

#if defined(MW2_FACE_KIND_BIT15) || defined(MW2_SATELLITE_KIND_FOUR_BITS)
#define FACE_KIND_MASK 0xf000
#else
#define FACE_KIND_MASK 0x7000
#endif

// The satellite view's face hook (RenderSettings::m_drawFace): the color a face of p_face's shape
// draws in, from the view's colors by the shape's kind and side, or the face's own (p_flags).
// It takes the hook's four arguments: the 3Dfx edition pops p_depth too (ret 8), unused.
// Faces of a textured kind (0x3000) draw in the view's color 10.
// MW2MATROX tests the kind with the face flags' whole top nibble (0xf000).
// MW2MATROX: also ends the outer default with a break.
// FUNCTION: MW2 0x1003f0e7
// FUNCTION: MW2GBL 0x1004e436
// FUNCTION: MW2PREMERCS 0x100201f6
// FUNCTION: MW2MATROX 0x10074de6
// FUNCTION: MW23DFX 0x10004100
// FUNCTION: MW2ATI 0x10003d90
// FUNCTION: MW2S3 0x10009d60
MechU32 SatelliteFaceColor(Face* p_face, undefined4 p_unk0x04, MechU32 p_flags, MechS32 p_depth)
{
	MechU32 color;
	MechU32 type;
	MechU32 result;
	MechU32 index;
	CockpitLayout* layout;
	Shape* shape;
	MechS32 kind;
	MechS32* colors;

	result = 0;
	layout = g_cockpitLayouts[g_cockpitLayoutIndex];
	if (!layout) {
		return result;
	}

	colors = layout->m_colors;
	result = 0;
	if (g_renderSettings.m_greyscale) {
		result |= 0xf0;
	}

	shape = p_face->m_shape;
	kind = shape->m_kind & 0xf00;
	switch (kind) {
	case 0x100:
		index = p_face->m_shape->m_owner;
		result |= colors[GetPlayerSide(index)];
		break;
	case 0x200:
		index = p_face->m_shape->m_owner;
		result |= colors[GetThingSide(index) + 3];
		break;
	case 0x400:
		result |= colors[6];
		break;
	case 0x800:
		if ((p_flags & FACE_KIND_MASK) == 0x3000) {
			color = colors[10];
		}
		else {
			color = (p_flags & 0xf00) >> 4;
		}

		result = color | 0x4000;
		break;
	default:
		type = shape->m_kind & 0xf0;
		switch (type) {
		case 0x40:
			result |= colors[7];
			break;
		case 0x50:
			result |= colors[8];
			break;
		case 0x80:
			result |= colors[9];
			break;
		case 0x10:
		case 0x20:
		case 0x60:
			result = p_flags;
			break;
		default:
			if ((p_flags & FACE_KIND_MASK) == 0x3000) {
				color = colors[10];
			}
			else {
				color = (p_flags & 0xf00) >> 4;
			}

			result = color | 0x4000;
			break;
		}
#ifdef MW2_ACCEL
		break;
#endif
	}

	return result;
}

// The pane edges the satellite view clips its polygons to: all four in the S3 edition, which
// passes them in place of its fourth argument; none in the others.
#ifdef MW2_SATELLITE_CLIP_ALL_EDGES
#define SATELLITE_CLIP_EDGES 0xf
#else
#define SATELLITE_CLIP_EDGES 0
#endif

// The satellite view's polygon hook (RenderSettings::m_drawPolygon): terrain faces (0x4000) are
// shaded by height, textured ones (0x3000) drawn as bands, and the rest as usual; plain faces
// (0) twice, the second time outlined (0x2000).
// FUNCTION: MW2 0x1003f393
// FUNCTION: MW2GBL 0x1004e6e2
// FUNCTION: MW2PREMERCS 0x100204a2
// FUNCTION: MW2MATROX 0x10075097
// FUNCTION: MW23DFX 0x100042e0
// FUNCTION: MW2ATI 0x10003f70
// FUNCTION: MW2S3 0x10009f40
#ifdef MW2_A3D
void SatelliteDrawPolygon(MechS32 p_count, ProjectedVertex** p_points, MechU32 p_flags, MechS32 p_unk0x0c)
#else
void SatelliteDrawPolygon(MechS32 p_count, MechU32* p_points, MechU32 p_flags)
#endif
{
#ifdef MW2_A3D
	MechU32 kind;
	CockpitLayout* layout;
	MechU32 color;

	layout = g_cockpitLayouts[g_cockpitLayoutIndex];
	if (!layout) {
		return;
	}

	kind = p_flags & 0xf000;
	switch (kind) {
	case 0x4000:
		p_flags &= 0xf0;
		FUN_100751a9(layout, p_count, p_points, p_flags);
		break;
	case 0x3000:
		color = (p_flags & 0xff0) >> 4;
#ifdef MW2_SATELLITE_CLIP_ALL_EDGES
		DrawBand(color, p_count, p_points, -1, 1, SATELLITE_CLIP_EDGES);
#else
		DrawBand(color, p_count, p_points, -1, 1, p_unk0x0c);
#endif
		break;
	case 0:
		DrawScenePolygon(p_count, p_points, 0, SATELLITE_CLIP_EDGES);
		DrawScenePolygon(p_count, p_points, p_flags | 0x2000, SATELLITE_CLIP_EDGES);
		break;
	default:
		DrawScenePolygon(p_count, p_points, p_flags, SATELLITE_CLIP_EDGES);
		break;
	}
#else
	MechU32 shade;
	MechU32 kind;
	MechS32 i;
	MechU32* point;
	CockpitLayout* layout;
	MechU32 color;

	layout = g_cockpitLayouts[g_cockpitLayoutIndex];
	if (!layout) {
		return;
	}

#ifdef MW2_SATELLITE_KIND_FOUR_BITS
	kind = p_flags & 0xf000;
#else
	kind = p_flags & 0x7000;
#endif
	point = p_points;
	switch (kind) {
	case 0x4000:
		p_flags &= 0xf0;
		for (i = 0; i < p_count; i++) {
			shade = GetMapHeightShade(layout, point[5]);
			point[2] = (p_flags | shade) << 16;
			point += 6;
		}

		if (g_renderSettings.m_gouraud) {
			VFX_dithered_Gouraud_polygon(&g_currentPane, 0x7fff, p_count, p_points);
		}
		else {
			VFX_flat_polygon(&g_currentPane, p_count, p_points);
		}
		break;
	case 0x3000:
		color = (p_flags & 0xff0) >> 4;
		DrawBand(color, p_count, (MechS32*) p_points, -1, 1);
		break;
	case 0:
		DrawScenePolygon(p_count, p_points, 0);
		DrawScenePolygon(p_count, p_points, p_flags | 0x2000);
		break;
	default:
		DrawScenePolygon(p_count, p_points, p_flags);
		break;
	}
#endif
}

#ifdef MW2_A3D
#ifdef MW2_S3
// The S3 edition's places the faces in the frame buffer (the pane's origin added) and clips them to
// the pane's edges.
// FUNCTION: MW2S3 0x10009fe0
void FUN_100751a9(CockpitLayout* p_layout, MechS32 p_count, ProjectedVertex** p_points, MechU32 p_flags)
{
	MechU32 color;
	MechS32 i;
	A3DVertex* vertex;
	ProjectedVertex* point;

	vertex = g_a3dVertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points++;
		vertex->m_x = (MechFloat) point->m_screenX + g_currentPane.m_x0;
		vertex->m_y = (MechFloat) point->m_screenY + g_currentPane.m_y0;
		color = GetMapHeightShade(p_layout, point->m_z) | p_flags;
		vertex->m_blue = g_a3dPalette[color].m_blue;
		vertex->m_green = g_a3dPalette[color].m_green;
		vertex->m_red = g_a3dPalette[color].m_red;
		vertex->m_alpha = 0xff;
		vertex++;
	}

	p_count = FUN_10067b90(p_count, 0xf, 1);
	if (p_count > 2) {
		if (g_renderSettings.m_gouraud) {
			A3D_DrawPolygon(&g_currentPane, p_count, g_a3dClipped);
		}
		else {
			A3D_DrawPolygon(&g_currentPane, p_count, g_a3dClipped);
		}
	}
}
#else
// The Matrox edition's terrain faces in the satellite view: shaded by height (GetMapHeightShade)
// in the colors p_flags picks.
// FUNCTION: MW2MATROX 0x100751a9
// FUNCTION: MW23DFX 0x10004390
// FUNCTION: MW2ATI 0x10004020
void FUN_100751a9(CockpitLayout* p_layout, MechS32 p_count, ProjectedVertex** p_points, MechU32 p_flags)
{
	A3DVertex* vertices;
	MechS32 x;
	MechS32 y;
	MechU32 shade;
	MechS32 i;
	A3DVertex* vertex;
	ProjectedVertex* point;

	vertices = g_a3dClipped;
	vertex = vertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points++;
		x = point->m_screenX;
		y = point->m_screenY;
		vertex->m_x = x;
		vertex->m_y = y;
		shade = GetMapHeightShade(p_layout, point->m_z);
		// The 3Dfx edition stores the color's components red first, the ATI and Matrox editions blue
		// first, the ATI edition with an opaque alpha (as in polydraw.c's FUN_100688fe).
#if defined(MW2_3DFX)
		vertex->m_red = g_paletteRgb[shade | p_flags][0];
		vertex->m_green = g_paletteRgb[shade | p_flags][1];
		vertex->m_blue = g_paletteRgb[shade | p_flags][2];
#elif defined(MW2_ATI)
		vertex->m_blue = g_paletteRgb[shade | p_flags][2];
		vertex->m_green = g_paletteRgb[shade | p_flags][1];
		vertex->m_alpha = 255.0f;
		vertex->m_red = g_paletteRgb[shade | p_flags][0];
#else
		vertex->m_blue = g_paletteRgb[shade | p_flags][2];
		vertex->m_green = g_paletteRgb[shade | p_flags][1];
		vertex->m_red = g_paletteRgb[shade | p_flags][0];
#endif
		vertex++;
	}

	if (g_renderSettings.m_gouraud) {
		A3D_DrawPolygon(&g_currentPane, p_count, vertices);
	}
	else {
		A3D_DrawPolygon(&g_currentPane, p_count, vertices);
	}
}
#endif
#endif

// Returns the shade (0-15) of a height p_height in the map view.
// FUNCTION: MW2 0x1003f513
// FUNCTION: MW2GBL 0x1004e862
// FUNCTION: MW2PREMERCS 0x10020622
// FUNCTION: MW2MATROX 0x100752b7
// FUNCTION: MW23DFX 0x10004440
// FUNCTION: MW2ATI 0x100040d0
// FUNCTION: MW2S3 0x1000a0b0
MechS32 GetMapHeightShade(CockpitLayout* p_layout, MechScalar p_height)
{
	MechS32 shade;
	MechS32 height;
	MechScalar fraction;

#ifdef MW2_FLOAT_SCALARS
	height = p_layout->m_range - (MechS32) p_height;
	height -= g_mapShadeBase;
	fraction = (MechFloat) height / g_mapShadeRange;
	shade = fraction * 16;
#else
	height = p_layout->m_range - (p_height >> 2);
	height -= g_mapShadeBase;
	fraction = FixedDiv16(height, g_mapShadeRange);
	shade = FixedMul16(fraction, 0x10);
#endif
	if (shade < 0) {
		shade = 0;
	}
	else if (shade > 15) {
		shade = 15;
	}

	return shade;
}

// Draws the layout's view into the rectangle p_transition has reached, restoring the viewport
// afterwards. Returns FALSE once the transition is over; then, with p_final, it draws into the
// transition's final rectangle and has it stretched to the screen.
// FUNCTION: MW2 0x1003f594
// FUNCTION: MW2GBL 0x1004e8e3
// FUNCTION: MW2PREMERCS 0x100206a3
// FUNCTION: MW2MATROX 0x1007534f
// FUNCTION: MW23DFX 0x100044b0
// FUNCTION: MW2ATI 0x10004140
// FUNCTION: MW2S3 0x1000a110
// FUNCTION: MW2POWERVR 0x10003c10
MechS32 DrawMapViewTransition(MechS32 p_reverse, CockpitLayout* p_layout, RectTransition* p_transition, MechS32 p_final)
{
	MechS32 result;
	PANE* rect;
	PANE* viewport;

	viewport = p_layout->m_viewport;
	result = TRUE;
	rect = UpdateRectTransition(p_reverse, p_transition);
	if (!rect) {
		result = FALSE;
		if (p_final) {
			if (!p_reverse) {
				rect = p_transition->m_def->m_second;
			}
			else {
				rect = p_transition->m_def->m_first;
			}
		}
	}

	if (rect) {
		*p_layout->m_savedViewport = *viewport;
		*viewport = *rect;
		DrawMapView();
		*viewport = *p_layout->m_savedViewport;
		if (p_final) {
			g_currentPane = *rect;
			g_stretchPending = 1;
		}
	}

	return result;
}

// The map view while the local mech starts up: slides the view's rectangle in (its transition),
// then draws it.
// FUNCTION: MW2 0x1003f66d
// FUNCTION: MW2GBL 0x1004e9bc
// FUNCTION: MW2PREMERCS 0x1002077c
// FUNCTION: MW2MATROX 0x10075428
// FUNCTION: MW23DFX 0x10004560
// FUNCTION: MW2ATI 0x100041f0
// FUNCTION: MW2S3 0x1000a1c0
// FUNCTION: MW2POWERVR 0x10003cc0
void PowerUpMapView(void)
{
	RectTransition* transition;
	CockpitLayout* layout;

	if (g_cockpitLayoutIndex <= 2) {
		SwitchCockpitView();
		if (g_cockpitLayoutIndex > 2) {
			return;
		}

		if (g_cockpitLayoutIndex != 0) {
			g_previousMapViewMode = g_mapViewMode;
			g_mapViewMode = 1;
		}

		layout = g_cockpitLayouts[g_cockpitLayoutIndex];
		if (layout) {
			transition = layout->m_transition;
			if (transition) {
				if (g_previousMapViewMode != g_mapViewMode) {
					StartRectTransition(transition);
				}

				if (!DrawMapViewTransition(0, layout, transition, 0)) {
					DrawCockpitView();
				}
			}
		}
	}
	else if (g_cockpitLayoutIndex == 4 && g_requestedCockpitView <= 2) {
		SwitchCockpitView();
	}
}

// Draws the satellite view through its static: while the mission menu is open, or after a
// reset (g_satelliteClean), cleanly; otherwise clean until a random time, then the view's
// transition breaks it up until another random time.
// FUNCTION: MW2 0x1003f74e
// FUNCTION: MW2GBL 0x1004ea9d
// FUNCTION: MW2PREMERCS 0x1002085d
// FUNCTION: MW2MATROX 0x10075509
// FUNCTION: MW23DFX 0x100045f0
// FUNCTION: MW2ATI 0x10004280
// FUNCTION: MW2S3 0x1000a250
// FUNCTION: MW2POWERVR 0x10003d50
void DrawSatelliteStatic(void)
{
	RectTransition* transition;
	CockpitLayout* layout;

	layout = g_cockpitLayouts[g_cockpitLayoutIndex];
	if (!layout || !(transition = layout->m_transition)) {
		return;
	}

	if (GetMenuSlotState(4) || g_satelliteClean) {
		g_satelliteClean = 0;
		DrawMapView();
		return;
	}

	switch (g_satelliteStaticState) {
	case 0:
		g_staticCleanUntil = g_currentClock + RandomIntBelow(transition->m_def->m_duration);
		g_satelliteStaticState = 1;
	case 1:
		if (g_staticCleanUntil > g_currentClock) {
			DrawMapView();
			break;
		}

		g_satelliteStaticState = 2;
		g_staticNoiseUntil = g_currentClock + RandomIntBelow(transition->m_def->m_duration);
		StartRectTransition(transition);
	case 2:
		g_showHud = 0;
		transition->m_state->m_elapsed = RandomIntBelow(transition->m_def->m_duration - g_deltaTime - 1);
		DrawMapViewTransition(1, layout, transition, 1);
		if (g_staticNoiseUntil < g_currentClock) {
			g_satelliteStaticState = 0;
		}
		break;
	default:
		break;
	}
}

// Draws the current cockpit view while the radar panel is damaged: the satellite view through its
// static, or the map with the view's damage animation over it, flickering at damage 1 and steady
// at 2.
// FUNCTION: MW2 0x1003f8d1
// FUNCTION: MW2GBL 0x1004ec20
// FUNCTION: MW2PREMERCS 0x100209e0
// FUNCTION: MW2MATROX 0x1007568c
// FUNCTION: MW23DFX 0x10004710
// FUNCTION: MW2ATI 0x100043a0
// FUNCTION: MW2S3 0x1000a370
// FUNCTION: MW2POWERVR 0x10003e70
void DrawDamagedMapView(void)
{
	MechS32 threshold;
	PANE* viewport;
	CockpitLayout* layout;
	MechS32 anim;

	layout = g_cockpitLayouts[g_cockpitLayoutIndex];
	if (!layout) {
		return;
	}

	if (g_cockpitLayoutIndex == 4) {
		DrawSatelliteStatic();
		return;
	}

	anim = layout->m_anims[2];
	if (anim != -1) {
		if (g_cockpitPanels[c_panelRadar]->m_damage == 1) {
			if (g_mapDamageAnimShown) {
				threshold = 7;
			}
			else {
				threshold = 3;
			}

			g_mapDamageAnimShown = RandomIntBelow(10) < threshold;
		}
		else if (g_cockpitPanels[c_panelRadar]->m_damage == 2) {
			g_mapDamageAnimShown = 1;
		}

		DrawMapView();
		if (g_mapDamageAnimShown) {
			viewport = layout->m_viewport;
#ifndef MW2_NO_MAP_DAMAGE_ANIM
			DrawAnim2d(viewport, anim, 0, 0);
#endif
			if (layout->m_gauges[0]) {
				layout->m_gauges[0](viewport, layout->m_colors[12]);
			}
		}
	}
	else {
		DrawMapView();
	}
}

// The map view while the local mech shuts down or is off: slides the view's rectangle out.
// FUNCTION: MW2 0x1003fa05
// FUNCTION: MW2GBL 0x1004ed54
// FUNCTION: MW2PREMERCS 0x10020b14
// FUNCTION: MW2MATROX 0x100757c0
// FUNCTION: MW23DFX 0x100047d0
// FUNCTION: MW2ATI 0x10004460
// FUNCTION: MW2S3 0x1000a430
// FUNCTION: MW2POWERVR 0x10003f10
void PowerDownMapView(void)
{
	RectTransition* transition;
	CockpitLayout* layout;

	if (g_cockpitLayoutIndex <= 2) {
		SwitchCockpitView();
		if (g_cockpitLayoutIndex > 2) {
			return;
		}

		if (g_cockpitLayoutIndex != 0) {
			g_previousMapViewMode = g_mapViewMode;
			g_mapViewMode = 3;
		}

		layout = g_cockpitLayouts[g_cockpitLayoutIndex];
		if (layout) {
			transition = layout->m_transition;
			if (transition) {
				if (g_previousMapViewMode != g_mapViewMode) {
					StartRectTransition(transition);
				}

				DrawMapViewTransition(1, layout, transition, 0);
			}
		}
	}
	else if (g_cockpitLayoutIndex == 4 && g_requestedCockpitView <= 2) {
		SwitchCockpitView();
	}
}

// Resets the map view's power modes (ShutdownCockpitPanels).
// FUNCTION: MW2 0x1003fad9
// FUNCTION: MW2GBL 0x1004ee28
// FUNCTION: MW2PREMERCS 0x10020be8
// FUNCTION: MW2MATROX 0x10075894
// FUNCTION: MW23DFX 0x10004860
// FUNCTION: MW2ATI 0x100044f0
// FUNCTION: MW2S3 0x1000a4c0
// FUNCTION: MW2POWERVR 0x10003fa0
void ResetMapView(void)
{
	g_previousMapViewMode = 0;
	g_mapViewMode = 0;
}
