#include "render.h"

#include "animation.h"
#include "cockpit.h"
#include "collision.h"
#include "decomp.h"
#include "depthsort.h"
#include "displaybackend.h"
#include "error.h"
#include "eyepoint.h"
#include "faceshade.h"
#include "fixedmul.h"
#include "geocache.h"
#include "hud.h"
#include "mss.h"
#include "muldiv14.h"
#include "object.h"
#include "objectanim.h"
#include "palette.h"
#include "palettecolor.h"
#include "palidentity.h"
#include "polydraw.h"
#include "recordstacks.h"
#include "refreshmode.h"
#include "screenscale.h"
#include "setres.h"
#include "shape.h"
#include "shapelists.h"
#include "simmain.h"
#include "targeting.h"
#include "types.h"
#include "vfxa.h"
#include "vfxrend.h"
#include "view.h"

#ifdef MW2_BLIT_DRAWS_OVERLAYS
#include "overlay.h"
#include "timedoverlays.h"
#endif

#include <string.h>
#include <windows.h>

#ifdef MW2_A3D
#include "accel/a3d.h"
#endif
#ifdef MW2_VFX16
#include "accel/vfx16.h"
#endif

// The draw mode the game starts in: none in 1.1, the first in the Matrox edition, which doesn't
// fall back to the others (InitRefreshMode's p_allowFallback). The S3 edition starts in the third;
// the PowerVR edition starts with none and doesn't fall back either.
#if defined(MW2_DEFAULT_DRAW_MODE) && defined(MW2_NO_INITIAL_DRAW_MODE)
#define INITIAL_DRAW_MODE -1
#define INITIAL_DRAW_MODE_FALLBACK 0
#elif defined(MW2_DEFAULT_DRAW_MODE)
#ifdef MW2_S3
#define INITIAL_DRAW_MODE 2
#else
#define INITIAL_DRAW_MODE 0
#endif
#define INITIAL_DRAW_MODE_FALLBACK 0
#else
#define INITIAL_DRAW_MODE -1
#define INITIAL_DRAW_MODE_FALLBACK 1
#endif

#ifndef MW2_PREMERCS
// GLOBAL: MW2 0x100a244c
// GLOBAL: MW2GBL 0x100a0dbc
// GLOBAL: MW2MATROX 0x100a49fc
// GLOBAL: MW23DFX 0x102498dc
// GLOBAL: MW2ATI 0x1017d784
// GLOBAL: MW2S3 0x10064064
// GLOBAL: MW2POWERVR 0x101a87c4
MechS32 g_drawModeIndex = INITIAL_DRAW_MODE;

// GLOBAL: MW2 0x100a2450
// GLOBAL: MW2GBL 0x100a0dc0
// GLOBAL: MW2MATROX 0x100a4a00
// GLOBAL: MW23DFX 0x102498e0
// GLOBAL: MW2ATI 0x1017d788
// GLOBAL: MW2S3 0x10064068
// GLOBAL: MW2POWERVR 0x101a87c8
MechS32 g_initDrawModeParam2 = INITIAL_DRAW_MODE_FALLBACK;
#endif

// GLOBAL: MW2 0x100a2454
// GLOBAL: MW2GBL 0x100a0dc4
// GLOBAL: MW2PREMERCS 0x100ae9e4
// GLOBAL: MW2MATROX 0x100a4a04
// GLOBAL: MW23DFX 0x102498e4
// GLOBAL: MW2ATI 0x1017d78c
// GLOBAL: MW2S3 0x1006406c
// GLOBAL: MW2POWERVR 0x101a87cc
MechS32 g_showBoundingSpheres = 0;

// The banner's file name, instead of sbannr (ShowBanner).
// GLOBAL: MW2 0x100a2458
// GLOBAL: MW2GBL 0x100a0dc8
// GLOBAL: MW2PREMERCS 0x100ae9e8
// GLOBAL: MW2MATROX 0x100a4a08
// GLOBAL: MW23DFX 0x102498e8
// GLOBAL: MW2ATI 0x1017d790
// GLOBAL: MW2S3 0x10064070
// GLOBAL: MW2POWERVR 0x101a87d0
MechChar* g_bannerName = NULL;

#ifdef MW2_PREMERCS
// The early Mercenaries build defines the draw mode after the banner's name.
// GLOBAL: MW2PREMERCS 0x100ae9ec
MechS32 g_drawModeIndex = INITIAL_DRAW_MODE;

// GLOBAL: MW2PREMERCS 0x100ae9f0
MechS32 g_initDrawModeParam2 = INITIAL_DRAW_MODE_FALLBACK;
#endif

// GLOBAL: MW2 0x100a245c
// GLOBAL: MW2GBL 0x100a0dcc
// GLOBAL: MW2PREMERCS 0x100ae9f4
// GLOBAL: MW2MATROX 0x100a4a0c
// GLOBAL: MW23DFX 0x102498ec
// GLOBAL: MW2ATI 0x1017d794
// GLOBAL: MW2S3 0x10064074
// GLOBAL: MW2POWERVR 0x101a87d4
void* g_bannerBuffer = NULL;

// GLOBAL: MW2 0x100a2460
// GLOBAL: MW2GBL 0x100a0dd0
// GLOBAL: MW2PREMERCS 0x100ae9f8
// GLOBAL: MW2MATROX 0x100a4a10
// GLOBAL: MW23DFX 0x102498f0
// GLOBAL: MW2ATI 0x1017d798
// GLOBAL: MW2S3 0x10064078
// GLOBAL: MW2POWERVR 0x101a87d8
MechS32 g_projectionDirty = 1;

// GLOBAL: MW2 0x100a2464
// GLOBAL: MW2GBL 0x100a0dd4
// GLOBAL: MW2PREMERCS 0x100ae9fc
// GLOBAL: MW2MATROX 0x100a4a14
// GLOBAL: MW23DFX 0x102498f4
// GLOBAL: MW2ATI 0x1017d79c
// GLOBAL: MW2S3 0x1006407c
// GLOBAL: MW2POWERVR 0x101a87dc
MechS32 g_displayReady = 0;

// GLOBAL: MW2 0x100a2468
// GLOBAL: MW2GBL 0x100a0dd8
// GLOBAL: MW2PREMERCS 0x100aea00
// GLOBAL: MW2MATROX 0x100a4a18
// GLOBAL: MW23DFX 0x102498f8
// GLOBAL: MW2ATI 0x1017d7a0
// GLOBAL: MW2S3 0x10064080
// GLOBAL: MW2POWERVR 0x101a87e0
MechS32 g_framePane = 0;

// GLOBAL: MW2 0x100a246c
// GLOBAL: MW2GBL 0x100a0ddc
// GLOBAL: MW2PREMERCS 0x100aea04
// GLOBAL: MW2MATROX 0x100a4a1c
// GLOBAL: MW23DFX 0x102498fc
// GLOBAL: MW2ATI 0x1017d7a4
// GLOBAL: MW2S3 0x10064084
// GLOBAL: MW2POWERVR 0x101a87e4
MechS32 g_hasLightObject = 0;

// Cleared while an effect has the camera, set again when it gives it back.
// GLOBAL: MW2 0x100a2470
// GLOBAL: MW2GBL 0x100a0de0
// GLOBAL: MW2PREMERCS 0x100aea08
// GLOBAL: MW2MATROX 0x100a4a20
// GLOBAL: MW23DFX 0x10249900
// GLOBAL: MW2ATI 0x1017d7a8
// GLOBAL: MW2S3 0x10064088
// GLOBAL: MW2POWERVR 0x101a87e8
MechS32 g_lightFollowsObject = 1;

// GLOBAL: MW2 0x100a2474
// GLOBAL: MW2GBL 0x100a0de4
// GLOBAL: MW2PREMERCS 0x100aea0c
// GLOBAL: MW2MATROX 0x100a4a24
// GLOBAL: MW23DFX 0x10249904
// GLOBAL: MW2ATI 0x1017d7ac
// GLOBAL: MW2S3 0x1006408c
// GLOBAL: MW2POWERVR 0x101a87ec
MechS32 g_lightObject = -1;

// The object of the scene's shape of kind 0x90, made by SecondRender.
// GLOBAL: MW2 0x100a2478
// GLOBAL: MW2GBL 0x100a0de8
// GLOBAL: MW2PREMERCS 0x100aea10
// GLOBAL: MW2MATROX 0x100a4a28
// GLOBAL: MW23DFX 0x10249908
// GLOBAL: MW2ATI 0x1017d7b0
// GLOBAL: MW2S3 0x10064090
// GLOBAL: MW2POWERVR 0x101a87f0
SceneObject* g_skyObject = NULL;

// The object of the scene's shape of kind 0xa0.
// GLOBAL: MW2 0x100a247c
// GLOBAL: MW2GBL 0x100a0dec
// GLOBAL: MW2PREMERCS 0x100aea14
// GLOBAL: MW2MATROX 0x100a4a2c
// GLOBAL: MW23DFX 0x1024990c
// GLOBAL: MW2ATI 0x1017d7b4
// GLOBAL: MW2S3 0x10064094
// GLOBAL: MW2POWERVR 0x101a87f4
SceneObject* g_cockpitObject = NULL;

// GLOBAL: MW2 0x100a2480
// GLOBAL: MW2GBL 0x100a0df0
// GLOBAL: MW2PREMERCS 0x100aea18
// GLOBAL: MW2MATROX 0x100a4a30
// GLOBAL: MW23DFX 0x10249910
// GLOBAL: MW2ATI 0x1017d7b8
// GLOBAL: MW2S3 0x10064098
// GLOBAL: MW2POWERVR 0x101a87f8
MechS32 g_drawnPolygonCount = 0;

// GLOBAL: MW2 0x100bdff8
// GLOBAL: MW2GBL 0x100b9138
// GLOBAL: MW2PREMERCS 0x100c8dc8
// GLOBAL: MW2MATROX 0x100c1e28
// GLOBAL: MW23DFX 0x1007b010
// GLOBAL: MW2ATI 0x10070010
// GLOBAL: MW2S3 0x1007cac0
// GLOBAL: MW2POWERVR 0x1006e010
static PANE g_screenPane;

// GLOBAL: MW2 0x10176eb4
// GLOBAL: MW2GBL 0x10134ef4
// GLOBAL: MW2PREMERCS 0x102139d4
// GLOBAL: MW2MATROX 0x10212da8
// GLOBAL: MW23DFX 0x10244cb8
// GLOBAL: MW2ATI 0x10178af4
// GLOBAL: MW2S3 0x1014d934
// GLOBAL: MW2POWERVR 0x101a3674
GameWindowGeometry* g_gameWindowGeometry;

// GLOBAL: MW2 0x10176eb8
// GLOBAL: MW2GBL 0x10134ef8
// GLOBAL: MW2PREMERCS 0x102139d8
// GLOBAL: MW2MATROX 0x10212dac
// GLOBAL: MW23DFX 0x10244cbc
// GLOBAL: MW2ATI 0x10178af8
// GLOBAL: MW2S3 0x1014d938
// GLOBAL: MW2POWERVR 0x101a3678
MechS32 g_screenHeight;

// GLOBAL: MW2 0x10176eb0
// GLOBAL: MW2GBL 0x10134ef0
// GLOBAL: MW2PREMERCS 0x102139d0
// GLOBAL: MW2MATROX 0x10212d9c
// GLOBAL: MW23DFX 0x10244cac
undefined4 g_unk0x10176eb0;

// Set when the next Blit should stretch the current pane over the window.
// GLOBAL: MW2 0x10176ebc
// GLOBAL: MW2GBL 0x10134efc
// GLOBAL: MW2PREMERCS 0x102139dc
// GLOBAL: MW2MATROX 0x10212da4
// GLOBAL: MW23DFX 0x10244cb4
// GLOBAL: MW2ATI 0x10178af0
// GLOBAL: MW2S3 0x1014d93c
// GLOBAL: MW2POWERVR 0x101a3670
MechS32 g_stretchPending;

// GLOBAL: MW2 0x10176ec0
// GLOBAL: MW2GBL 0x10134f00
// GLOBAL: MW2PREMERCS 0x102139e0
// GLOBAL: MW2MATROX 0x10212da0
// GLOBAL: MW23DFX 0x10244cb0
// GLOBAL: MW2ATI 0x10178aec
// GLOBAL: MW2S3 0x1014d940
// GLOBAL: MW2POWERVR 0x101a366c
MechS32 g_screenHeightMinus1;

// GLOBAL: MW2 0x10176ec4
// GLOBAL: MW2GBL 0x10134f04
// GLOBAL: MW2PREMERCS 0x102139e4
// GLOBAL: MW2MATROX 0x10212d50
// GLOBAL: MW23DFX 0x10244c60
// GLOBAL: MW2ATI 0x10178aa8
// GLOBAL: MW2S3 0x1014d944
// GLOBAL: MW2POWERVR 0x101a3628
MechS32 g_screenPixelCount;

// GLOBAL: MW2 0x10176ec8
// GLOBAL: MW2GBL 0x10134f08
// GLOBAL: MW2PREMERCS 0x102139e8
// GLOBAL: MW2MATROX 0x10212d74
// GLOBAL: MW23DFX 0x10244c84
// GLOBAL: MW2ATI 0x10178ac4
// GLOBAL: MW2S3 0x1014d948
// GLOBAL: MW2POWERVR 0x101a3644
MechS32 g_screenWidth;

// GLOBAL: MW2 0x10176ed0
// GLOBAL: MW2GBL 0x10134f10
// GLOBAL: MW2PREMERCS 0x102139f0
// GLOBAL: MW2MATROX 0x10212d80
// GLOBAL: MW23DFX 0x10244c90
// GLOBAL: MW2ATI 0x10178ad0
// GLOBAL: MW2S3 0x1014d950
// GLOBAL: MW2POWERVR 0x101a3650
PANE g_currentPane;

// GLOBAL: MW2 0x10176ee4
// GLOBAL: MW2GBL 0x10134f24
// GLOBAL: MW2PREMERCS 0x10213a04
// GLOBAL: MW2MATROX 0x10212d54
// GLOBAL: MW23DFX 0x10244c64
// GLOBAL: MW2ATI 0x10178aac
// GLOBAL: MW2S3 0x1014d964
// GLOBAL: MW2POWERVR 0x101a362c
MechS32 g_screenWidthMinus1;

// GLOBAL: MW2 0x10176ee8
// GLOBAL: MW2GBL 0x10134f28
// GLOBAL: MW2PREMERCS 0x10213a08
// GLOBAL: MW2MATROX 0x10212d94
// GLOBAL: MW23DFX 0x10244ca4
// GLOBAL: MW2ATI 0x10178ae4
// GLOBAL: MW2S3 0x1014d968
// GLOBAL: MW2POWERVR 0x101a3664
MechS32 g_screenHalfWidth;

// GLOBAL: MW2 0x10176eec
// GLOBAL: MW2GBL 0x10134f2c
// GLOBAL: MW2PREMERCS 0x10213a0c
// GLOBAL: MW2MATROX 0x10212d98
// GLOBAL: MW23DFX 0x10244ca8
// GLOBAL: MW2ATI 0x10178ae8
// GLOBAL: MW2S3 0x1014d96c
// GLOBAL: MW2POWERVR 0x101a3668
MechS32 g_screenHalfHeight;

// GLOBAL: MW2 0x10176ef0
// GLOBAL: MW2GBL 0x10134f30
// GLOBAL: MW2PREMERCS 0x10213a10
// GLOBAL: MW2MATROX 0x10212d60
// GLOBAL: MW23DFX 0x10244c70
// GLOBAL: MW2ATI 0x10178ab0
// GLOBAL: MW2S3 0x1014d970
// GLOBAL: MW2POWERVR 0x101a3630
WINDOW g_mainPixelBuffer;

// FUNCTION: MW2 0x10012720
// FUNCTION: MW2GBL 0x100228d0
// FUNCTION: MW2PREMERCS 0x10020c10
// FUNCTION: MW2MATROX 0x10017370
// FUNCTION: MW23DFX 0x10004870
// FUNCTION: MW2ATI 0x10004500
// FUNCTION: MW2S3 0x100142e0
// FUNCTION: MW2POWERVR 0x10003fb0
MechS32 InitGameWindowGeometry(void)
{
	g_gameWindowGeometry = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE | HEAP_ZERO_MEMORY, sizeof(GameWindowGeometry));
	if (g_gameWindowGeometry == NULL) {
		return 0;
	}

	g_gameWindowGeometry->m_width = g_gameWindowWidth;
	g_gameWindowGeometry->m_height = g_gameWindowHeight;
	g_gameWindowGeometry->m_unk0x08 = 1;
	g_gameWindowGeometry->m_numColors = 0x100;
	g_gameWindowGeometry->m_unk0x10 = 1;
	g_gameWindowGeometry->m_unk0x14 = 0;
	g_screenPixelCount = g_gameWindowHeight * g_gameWindowWidth;
	g_screenWidth = g_gameWindowWidth;
	g_screenHeight = g_gameWindowHeight;
	g_screenWidthMinus1 = g_gameWindowWidth - 1;
	g_screenHeightMinus1 = g_gameWindowHeight - 1;
	g_screenHalfWidth = g_screenWidth / 2;
	g_screenHalfHeight = g_screenHeight / 2;
	return 1;
}

// FUNCTION: MW2 0x10012802
// FUNCTION: MW2GBL 0x100229b2
// FUNCTION: MW2PREMERCS 0x10020cf2
// FUNCTION: MW2MATROX 0x10017452
// FUNCTION: MW23DFX 0x10004910
// FUNCTION: MW2ATI 0x100045a0
// FUNCTION: MW2S3 0x10014380
// FUNCTION: MW2POWERVR 0x10004050
MechS32 InitDisplayGeometry(void)
{
	MechS32 result;

	result = 0;
	if (InitGameWindowGeometry()) {
		ChooseArtResolution(g_gameWindowGeometry);
		SetPixelAspect(g_gameWindowGeometry);
		g_currentPane.m_window = &g_mainPixelBuffer;
		g_currentPane.m_x0 = 0;
		g_currentPane.m_y0 = 0;
		g_currentPane.m_x1 = g_gameWindowGeometry->m_width - 1;
		g_currentPane.m_y1 = g_gameWindowGeometry->m_height - 1;
		g_screenPane = g_currentPane;
		result = 1;
		InitPanes(&g_currentPane);
		ResetTextColors();
		g_displayReady = 1;
		// The early Mercenaries build returns here as well.
#ifdef MW2_PREMERCS
		return result;
#endif
	}

	return result;
}

#ifdef MW2_POWERVR
// The PowerVR edition's: sets up the vertex buffers and the scene, and installs only the frame draw
// callback, since its renderer culls, projects and draws the shapes itself (FUN_10062b10).
// FUNCTION: MW2POWERVR 0x100040d0
void FirstRender(void)
{
	InitializeDrawBuffer(0x140, 0xbb8);
	g_maxPolygons = 0xaf0;
	InitShapeLists();
	g_renderSettings.m_frameDrawCallback = DrawScene;
	g_unk0x100a5558 = 0xff;
	if (g_renderSettings.m_drawSky || g_renderSettings.m_drawGround) {
		g_renderSettings.m_clearFrame = 0;
	}

	g_renderSettings.m_flags |= 8;
}
#else
// Makes the code block writable (the drawing routines patch themselves), sets up the vertex
// buffers and the scene, and installs the normal render hooks.
// FUNCTION: MW2 0x100128b5
// FUNCTION: MW2GBL 0x10022a65
// FUNCTION: MW2PREMERCS 0x10020dad
// FUNCTION: MW2MATROX 0x10017505
// FUNCTION: MW23DFX 0x10004990
// FUNCTION: MW2ATI 0x10004620
// FUNCTION: MW2S3 0x10014400
void FirstRender(void)
{
	MechS32 segment;
	MechS32 size;
	DWORD oldProtect;
	undefined4 start;

	size = 0;
	start = 0;
	segment = 0;
	oldProtect = 0;
#ifndef MW2_NO_VFXREND
	size = GetCodeBlock(&start, &segment);
	if (!VirtualProtect(
			(void*) start,
			size,
			(GetVersion() & 0x80000000) ? PAGE_READWRITE : PAGE_EXECUTE_READWRITE,
			&oldProtect
		)) {
		Error(0x4d, NULL);
	}
#endif

#ifdef MW2_LARGER_POLYGON_BUFFERS
	InitializeDrawBuffer(0x140, 0xbb8);
	g_maxPolygons = 0xaf0;
#else
	InitializeDrawBuffer(0x80, 0x5dc);
	g_maxPolygons = 0x578;
#endif
	InitShapeLists();
	g_renderSettings.m_frameDrawCallback = DrawScene;
	g_renderSettings.m_shapeFilter = CullSceneShape;
	g_renderSettings.m_projectVertex = ProjectVertex;
	g_renderSettings.m_drawFace = (MechS32 (*)()) GetFaceColor;
	g_renderSettings.m_drawPolygon = DrawScenePolygon;
	g_unk0x100a5558 = 0xff;
	if (g_renderSettings.m_drawSky || g_renderSettings.m_drawGround) {
		g_renderSettings.m_clearFrame = 0;
	}

	g_renderSettings.m_flags |= 8;
}
#endif

// Makes the objects of the scene's shapes of kinds 0x90 and 0xa0, and sets up its shapes of kind
// 0x70 and type 4.
// FUNCTION: MW2 0x100129b7
// FUNCTION: MW2GBL 0x10022b67
// FUNCTION: MW2PREMERCS 0x10020eaf
// FUNCTION: MW2MATROX 0x10017607
// FUNCTION: MW23DFX 0x10004a90
// FUNCTION: MW2ATI 0x10004720
// FUNCTION: MW2S3 0x10014480
// FUNCTION: MW2POWERVR 0x10004130
void SecondRender(void)
{
#ifdef MW2_SHAPE_GRID
	Shape* root;
	Shape* shape;
	MechS32 i;
	Shape* next;

	i = 0;
	root = g_sceneShapes;
	if (!root) {
		return;
	}

	// The early Mercenaries build's walks every cell of the shape grid.
	ListAllShapeGridCells();
	for (root = g_shapeGridLists[i]; root; root = g_shapeGridLists[i]) {
		i++;
		for (shape = root->m_next; shape; shape = shape->m_next) {
			if ((shape->m_kind & 0xf0) == 0x90) {
				g_skyObject = GetShapeObject(shape);
				DetachObjTreeShapes(g_skyObject);
				break;
			}
		}

		for (shape = root->m_next; shape; shape = shape->m_next) {
			if ((shape->m_kind & 0xf0) == 0xa0) {
				g_cockpitObject = GetShapeObject(shape);
				break;
			}
		}

		for (shape = root->m_next; shape; shape = next) {
			next = shape->m_next;
			if ((shape->m_kind & 0xf0) == 0x70) {
				HideShape(shape);
				DisableShapeCollision(shape);
			}

			if (shape->m_collisionType == 4) {
				DisableShapeCollision(shape);
			}
		}
	}
#else
	Shape* root;
	Shape* shape;
	Shape* next;

	root = g_sceneShapes;
	if (!root) {
		return;
	}

	for (shape = root->m_next; shape; shape = shape->m_next) {
		if ((shape->m_kind & 0xf0) == 0x90) {
			g_skyObject = GetShapeObject(shape);
			DetachObjTreeShapes(g_skyObject);
			break;
		}
	}

	for (shape = root->m_next; shape; shape = shape->m_next) {
		if ((shape->m_kind & 0xf0) == 0xa0) {
			g_cockpitObject = GetShapeObject(shape);
			break;
		}
	}

	for (shape = root->m_next; shape; shape = next) {
		next = shape->m_next;
		if ((shape->m_kind & 0xf0) == 0x70) {
			HideShape(shape);
			DisableShapeCollision(shape);
		}

		if (shape->m_collisionType == 4) {
			DisableShapeCollision(shape);
		}
	}
#endif
}

// The 3D view's pane wipe: the accelerated editions' take a 16-bit pixel (A3D_PANE_WIPE).
#ifdef MW2_A3D
#define SCENE_PANE_WIPE(p_pane, p_color) A3D_PANE_WIPE(p_pane, PIXEL_COLOR(p_color))
#else
#define SCENE_PANE_WIPE(p_pane, p_color) VFX_pane_wipe(p_pane, p_color)
#endif

#ifdef MW2_POWERVR
// The PowerVR edition's 3D view, the normal frame draw callback: updates the projection and the
// light, and has the renderer draw the frame (FUN_10062b10), which SGL culls, sorts and clears
// itself.
// FUNCTION: MW2POWERVR 0x100041d0
void DrawScene(void)
{
	if (g_projectionDirty) {
		UpdateProjection(g_eyepoint);
		g_projectionDirty = 0;
	}

	if (g_hasLightObject && g_lightFollowsObject && g_lightObject != -1) {
		GetStaticObjectPosition(g_lightObject, &g_eyepoint->m_lightX, &g_eyepoint->m_lightY, &g_eyepoint->m_lightZ);
	}

	FUN_10062b10();
}
#else
// Draws the 3D view, the normal frame draw callback: clears the frame first when drawing to
// another pane, updates the eyepoint, draws the scene (without the extra pass on the
// DirectDraw backend), then the objects of the shapes of kinds 0x90 and 0xa0 with their own clip
// distances, the scene's objects, and the animations.
// MW2MATROX: wipes with the background's 16-bit pixel, keeps the clip distance it restores as a
// float, and doesn't draw the bounding spheres.
// FUNCTION: MW2 0x10012afe
// FUNCTION: MW2GBL 0x10022cae
// FUNCTION: MW2PREMERCS 0x10021033
// FUNCTION: MW2MATROX 0x1001774e
// FUNCTION: MW23DFX 0x10004b30
// FUNCTION: MW2ATI 0x100047c0
// FUNCTION: MW2S3 0x10014520
void DrawScene(void)
{
	MechScalar saved;
	MechS32 pass;
#ifdef MW2_SHAPE_GRID
	Shape* list;
	MechS32 i;
#endif

	if (g_framePane) {
		memset(g_mainPixelBuffer.m_buffer, g_backgroundColor, g_refreshModePixelCount);
		SelectPane(g_framePane);
	}

	if (g_projectionDirty) {
		UpdateProjection(g_eyepoint);
		g_projectionDirty = 0;
	}

	if (g_renderSettings.m_blankScene) {
		SCENE_PANE_WIPE(&g_currentPane, g_backgroundColor);
		return;
	}

	UpdateViewMatrix(g_eyepoint);
	SelectEyepoint(g_eyepoint);
	if (g_renderSettings.m_clearFrame || g_renderSettings.m_wireframe) {
		SCENE_PANE_WIPE(&g_currentPane, g_backgroundColor);
	}
	else if (g_renderSettings.m_drawSky || g_renderSettings.m_drawGround) {
		if (g_currentDisplayBackend->m_id == c_displayBackendDirectDraw) {
			pass = g_renderSettings.m_drawGround;
			g_renderSettings.m_drawGround = 0;
			DrawSkyAndGround(g_eyepoint);
			g_renderSettings.m_drawGround = pass;
		}
		else {
			DrawSkyAndGround(g_eyepoint);
		}
	}

	if (g_hasLightObject && g_lightFollowsObject && g_lightObject != -1) {
		GetStaticObjectPosition(g_lightObject, &g_eyepoint->m_lightX, &g_eyepoint->m_lightY, &g_eyepoint->m_lightZ);
	}

	g_drawnPolygonCount = 0;
	if (g_skyObject) {
		saved = g_eyepoint->m_farPlane;
		SetFarPlane(g_eyepoint, 0x7fffffff);
		g_renderSettings.m_shapeFilter = CullShapeToFrustum;
		DrawObjTreeShapes(g_skyObject);
		g_drawnPolygonCount += g_depthEntryCount;
		SetFarPlane(g_eyepoint, saved);
		g_renderSettings.m_shapeFilter = CullSceneShape;
	}

#ifdef MW2_SHAPE_GRID
	// The early Mercenaries build's draws the shape grid's cells ahead of the eyepoint.
	ListShapeGridCellsAhead(g_eyepoint);
	i = 0;
	for (list = g_shapeGridLists[i]; list; list = g_shapeGridLists[i]) {
		DrawShapeList(list);
		i++;
	}
#else
	DrawShapeList(g_sceneShapes);
#endif
	g_drawnPolygonCount += g_depthEntryCount;
	if (g_inCockpitView && g_cockpitObject) {
		saved = g_eyepoint->m_nearPlane;
		SetNearPlane(g_eyepoint, 8);
		g_renderSettings.m_shapeFilter = CullHiddenShape;
		DrawObjTreeShapes(g_cockpitObject);
		g_drawnPolygonCount += g_depthEntryCount;
		SetNearPlane(g_eyepoint, saved);
		g_renderSettings.m_shapeFilter = CullSceneShape;
	}

#ifndef MW2_NO_BOUNDING_SPHERES
	if (g_showBoundingSpheres) {
		DrawBoundingSpheres(g_sceneShapes);
	}
#endif

	FlushRenderer();
	SelectPane(0);
}
#endif

// FUNCTION: MW2 0x10012dca
// FUNCTION: MW2GBL 0x10022f67
// FUNCTION: MW2PREMERCS 0x10021330
// FUNCTION: MW2MATROX 0x10017a14
// FUNCTION: MW23DFX 0x10004d80
void SetFramePane(MechS32 p_value)
{
	if (p_value >= 0 && p_value < 11) {
		g_framePane = p_value;
	}
	else {
		g_framePane = 0;
	}
}

// FUNCTION: MW2 0x10012e00
// FUNCTION: MW2GBL 0x10022f9d
// FUNCTION: MW2PREMERCS 0x10021366
// FUNCTION: MW2MATROX 0x10017a4a
// FUNCTION: MW23DFX 0x10004da0
// FUNCTION: MW2ATI 0x10004a10
// FUNCTION: MW2S3 0x10014770
// FUNCTION: MW2POWERVR 0x10004230
void ResetPane(void)
{
	SelectPane(0);
}

// Presents the frame, or stretches the current pane over the window when a stretch is
// pending, restoring the pane afterwards.
// FUNCTION: MW2 0x10012e15
// FUNCTION: MW2GBL 0x10022fb2
// FUNCTION: MW2PREMERCS 0x1002137b
// FUNCTION: MW2MATROX 0x10017a5f
// FUNCTION: MW23DFX 0x10004db0
// FUNCTION: MW2ATI 0x10004a20
// FUNCTION: MW2S3 0x10014780
void Blit(void)
{
#ifdef MW2_BLIT_DRAWS_OVERLAYS
	DrawTimedOverlays();
	DrawDebugOverlays();
	UpdatePaletteFade();
	ApplyPendingPalette();
#endif
	if (g_stretchPending) {
		g_currentRefreshMode
			->m_stretchBlit(g_currentPane.m_x0 + 1, g_currentPane.m_y0 + 1, g_currentPane.m_x1, g_currentPane.m_y1);
		g_currentPane = g_screenPane;
		g_showHud = g_savedShowHud;
		g_stretchPending = 0;
	}
	else if (g_windowActive) {
		g_currentRefreshMode->m_flip();
	}
}

// MW2MATROX: wipes with a 16-bit pixel, through the Matrox edition's own (16-bit) VFX_pane_wipe.
// FUNCTION: MW2 0x10012e91
// FUNCTION: MW2GBL 0x1002302e
// FUNCTION: MW2PREMERCS 0x1002140b
// FUNCTION: MW2MATROX 0x10017adb
// FUNCTION: MW23DFX 0x10004e20
// FUNCTION: MW2ATI 0x10004a90
// FUNCTION: MW2S3 0x100147f0
// FUNCTION: MW2POWERVR 0x10004240
void ShutdownRender(void)
{
	FreeSceneShapes();
	ShutdownDrawBuffer();
	if (g_bannerBuffer && g_currentPane.m_window) {
		VFX_pane_wipe(&g_currentPane, PIXEL_COLOR(0));
		if (g_windowActive) {
			g_currentRefreshMode->m_flip();
		}
	}

	if (g_bannerBuffer) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_bannerBuffer);
	}

	g_displayReady = 0;
#ifdef MW2_POWERVR
	FUN_10062df0();
#endif
	ShutdownRefreshMode();
}

// FUNCTION: MW2 0x10012f14
// FUNCTION: MW2GBL 0x100230b1
// FUNCTION: MW2PREMERCS 0x1002148e
// FUNCTION: MW2MATROX 0x10017b67
// FUNCTION: MW23DFX 0x10004ea0
undefined4 FUN_10012f14(void)
{
	return g_unk0x10176eb0;
}

// FUNCTION: MW2 0x10012f29
// FUNCTION: MW2GBL 0x100230c6
// FUNCTION: MW2PREMERCS 0x100214a3
// FUNCTION: MW2MATROX 0x10017b7c
// FUNCTION: MW23DFX 0x10004eb0
void FUN_10012f29(undefined4 p_unk0x00, undefined4 p_value)
{
	g_unk0x10176eb0 = p_value;
}

// Shows the banner GIF (sbannr, or g_bannerName's name, with the art resolution's suffix) and
// fades its palette in. Nothing calls it.
// The Matrox edition's takes the suffix from the art resolution before its 512x384 override
// (g_unk0x1012c1e4).
// FUNCTION: MW2 0x10012f3c
// FUNCTION: MW2GBL 0x100230d9
// FUNCTION: MW2PREMERCS 0x100214b6
// FUNCTION: MW2MATROX 0x10017b8f
// FUNCTION: MW23DFX 0x10004ec0
void ShowBanner(void)
{
	void* gif;
	PANE target;
	MechU8* state;
	MechChar path[256];
	PaletteColor* palette;

	if (g_bannerName == NULL || *g_bannerName == '\0') {
		strcpy(path, "sbannr");
#ifdef MW2_HUD_ART
		strcat(path, g_artResolutionSuffixes[g_unk0x1012c1e4]);
#else
		strcat(path, g_artResolutionSuffixes[g_artResolution]);
#endif
		strcat(path, ".");
		strcat(path, "gif");
	}
	else {
		strcpy(path, g_bannerName);
#ifdef MW2_HUD_ART
		strcat(path, g_artResolutionSuffixes[g_unk0x1012c1e4]);
#else
		strcat(path, g_artResolutionSuffixes[g_artResolution]);
#endif
		strcat(path, ".");
		strcat(path, "gif");
	}

	gif = FILE_read(path, NULL);
	if (gif) {
		state = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, 0x502e);
		if (state) {
			palette = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE | HEAP_ZERO_MEMORY, 0x100 * sizeof(PaletteColor));
			if (palette) {
				g_currentDisplayBackend->m_setPalette(0, 0x100, palette, 1);
				target = g_currentPane;
				FitRectToGif(&target, &target, gif);
				if ((g_windowActive ? g_currentDisplayBackend->m_acquireFramebuffer() : -1) == 0) {
					VFX_GIF_draw(&target, gif, state);
					if (g_windowActive) {
						g_currentRefreshMode->m_flip();
					}
				}

				VFX_GIF_palette(gif, (MechU8*) palette);
#ifdef MW2_BANNER_BLEND_STEPS
				g_currentDisplayBackend->m_blendPalettes(palette, MW2_BANNER_BLEND_STEPS);
#else
				g_currentDisplayBackend->m_blendPalettes(palette, 30);
#endif
				HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, palette);
			}

			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, state);
		}

		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, gif);
	}
}

#ifndef MW2_NO_BOUNDING_SPHERES
// Draws the bounding spheres (the "michelin" cheat) of the list p_root's colliding mech shapes
// (kind 0x100 without flag 0x800) and of kind 0x50, as circles of their radius in color 0xf.
// FUNCTION: MW2 0x100131f1
// FUNCTION: MW2GBL 0x1002331d
// FUNCTION: MW2PREMERCS 0x100216fa
void DrawBoundingSpheres(Shape* p_root)
{
	MechS32 color;
	Shape* shape;
	MechS32 x;
	MechS32 y;
	MechS32 z;
	MechS32 radius;
	MechS32 radiusY;

	if (!p_root || !p_root->m_next || p_root->m_prev == p_root->m_next) {
		return;
	}

	for (shape = p_root->m_next; shape; shape = shape->m_next) {
		if ((((shape->m_kind & 0x100) && !(shape->m_flags & 0x800)) || (shape->m_kind & 0xf0) == 0x50) &&
			!g_renderSettings.m_shapeFilter(shape)) {
			x = shape->m_centerX;
			y = shape->m_centerY;
			z = shape->m_centerZ;
			radius = shape->m_radius;
			color = 0xf;
			if (ProjectWorldPoint(&x, &y, &z)) {
				radius = ProjectRadius(g_eyepoint->m_projectScaleX, radius, z);
				radiusY = FixedMul16(radius, g_eyepoint->m_pixelAspect);
				VFX_ellipse_draw(&g_currentPane, x, y, radius, radiusY, color);
			}
		}
	}
}
#endif
