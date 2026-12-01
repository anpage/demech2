/* The PowerVR edition's A3D renderer (accel/a3d.h): the game's shapes kept as VideoLogic's SGL
   (sgl.dll) scene graph, which SGL renders itself, through a3dsgl.c's layer over SGL. Its functions
   follow that object's and run up to the import thunks. Distances are in tenths: the game's
   coordinates are scaled by 0.1 on their way into SGL.

   SGL draws in DirectDraw mode (sgl_use_ddraw_mode) on a screen device the game window's size, with
   a callback that keeps the DirectDraw object and gives the locked frame to the 2D drawing. There
   are three views (A3DView): the 3D view, and two cockpit panels' inset views, each a viewport, a
   camera on a transform, lights and the list it renders. The scene's root list holds a list per
   kind of shape (terrain, things, pieces, sprites, and the detail levels the players' mechs load),
   the sky and ground (two convex planes: the ground, and the sky with a translucent white haze
   plane under it that fog shows or hides), and a list of camera-facing sprites. A shape is
   converted once (FUN_10061530, "Load3DObjects"): each model is a list with a mesh of its vertices
   and faces, the faces in materials by their color's draw mode (flat, Gouraud, textured), several
   models become an SGL detail levels object, and each scene object a list with a translation and a
   rotation. The textures are SGL cached textures of the animation frames, which SGL's texture
   callback loads when a frame needs them and unloads, the least recently used first, when the
   memory is full. A frame (FUN_10062b10) moves the camera with the eyepoint, renders the cockpit
   panels' views and the 3D view, and scrolls the sky.

   SGL reports errors only when asked (sgl_get_errors): after each call that can fail, the renderer
   prints the last one. */
#include "accel/a3d.h"

#include "accel/a3dvertex.h"
#include "animation.h"
#include "animframe.h"
#include "cockpit.h"
#include "cockpitpanel.h"
#include "config.h"
#include "debugprint.h"
#include "decomp.h"
#include "eyepoint.h"
#include "face.h"
#include "gridobject.h"
#include "logwindow.h"
#include "mech.h"
#include "model.h"
#include "object.h"
#include "palette.h"
#include "palettecolor.h"
#include "pane.h"
#include "players.h"
#include "polydraw.h"
#include "powervr/a3dsgl.h"
#include "rendersettings.h"
#include "shape.h"
#include "shapelists.h"
#include "simmain.h"
#include "types.h"
#include "vertex.h"
#include "window.h"

#include <ddraw.h>
#include <math.h>
#include <sgl.h>
#include <string.h>

// The animations the sky's and the ground's textures are.
enum SkyGroundAnimation {
	c_a3dGroundAnimation = 0x108,
	c_a3dSkyAnimation = 0x18c
};

// What the renderer finds at a cockpit panel's 0x30 to 0x94 in the PowerVR edition: a panel that
// shows a 3D view asks for a render, and is called around it.
// SIZE 0x14
typedef struct A3DPanelRect {
	undefined4 m_unk0x00; // 0x00
	MechS32 m_left;       // 0x04
	MechS32 m_top;        // 0x08
	MechS32 m_right;      // 0x0c
	MechS32 m_bottom;     // 0x10
} A3DPanelRect;

typedef struct A3DCockpitPanel A3DCockpitPanel;

// SIZE 0x98
struct A3DCockpitPanel {
	undefined m_unk0x00[0x30];                                         // 0x00
	MechS32 m_redraw;                                                  // 0x30 — its view is to be rendered
	A3DView* m_view;                                                   // 0x34
	A3DPanelRect* m_rect;                                              // 0x38
	undefined m_unk0x3c[0x64 - 0x3c];                                  // 0x3c
	void (*m_setRect)(A3DCockpitPanel* p_panel, A3DPanelRect* p_rect); // 0x64
	undefined m_unk0x68[0x90 - 0x68];                                  // 0x68
	void (*m_beforeRender)(A3DCockpitPanel* p_panel);                  // 0x90
	void (*m_afterRender)(A3DCockpitPanel* p_panel);                   // 0x94
};

#define A3D_PANEL(p_index) ((A3DCockpitPanel*) g_cockpitPanels[p_index])

// The vertex's flags the renderer keeps in Vertex's padding.
#define A3D_VERTEX_UV_SCALED(p_vertex) ((p_vertex)->m_unk0x29[0]) // u and v were divided by the texture's size
#define A3D_VERTEX_LIT(p_vertex) ((p_vertex)->m_unk0x29[1])       // lit through its normal

// The glows of FUN_10061c60's infrared colors.
// GLOBAL: MW2POWERVR 0x101c51a8
static sgl_colour g_a3dGlowHot = {0.7f, 0.2f, 0.2f};

// GLOBAL: MW2POWERVR 0x101c51b8
static sgl_colour g_a3dGlowRed = {0.5f, 0.0f, 0.0f};

// GLOBAL: MW2POWERVR 0x101c51d8
static sgl_colour g_a3dGlowCold = {0.0f, 0.0f, 0.7f};

// GLOBAL: MW2POWERVR 0x101c51e8
static sgl_colour g_a3dGlowCool = {0.0f, 0.0f, 0.5f};

// GLOBAL: MW2POWERVR 0x101c51f8
static sgl_colour g_a3dGlowWarm = {0.6f, 0.5f, 0.0f};

// GLOBAL: MW2POWERVR 0x101c5218
static sgl_colour g_a3dGrey = {0.5f, 0.5f, 0.5f};

// The viewport of the whole screen, the 3D view's with panel 13's inset taken out.
// GLOBAL: MW2POWERVR 0x101c5234
static MechS32 g_a3dScreenViewport = -1;

// The camera-facing sprites' list and its rotation.
// GLOBAL: MW2POWERVR 0x101c5238
static MechS32 g_a3dFacingList = -1;

// GLOBAL: MW2POWERVR 0x101c523c
static MechS32 g_a3dFacingTransform = -1;

// The light's color (FUN_100607d0).
// GLOBAL: MW2POWERVR 0x101c5240
sgl_colour g_a3dLightColour = {1.0f, 1.0f, 1.0f};

// The fog's density.
// GLOBAL: MW2POWERVR 0x101c524c
MechFloat g_a3dFogDensity = 0.0f;

// The next sgl_render recomputes the lights: set at the start of each frame (FUN_10062b10) and
// cleared by the frame's first render.
// GLOBAL: MW2POWERVR 0x101c5250
MechS32 g_a3dLightsChanged = 1;

// The frames rendered: when each texture was last used.
// GLOBAL: MW2POWERVR 0x101c5254
static MechS32 g_a3dFrame = 0;

// FUN_10060f30's lighting mode for every material.
// GLOBAL: MW2POWERVR 0x101c5258
static MechS32 g_a3dLightingMode = 0;

// The conversion prints what it makes.
// GLOBAL: MW2POWERVR 0x101c5264
static MechS32 g_a3dVerbose = 0;

// The objects and polygons converted, by kind.
// GLOBAL: MW2POWERVR 0x101c5268
static MechS32 g_a3dTerrainObjects = 0;

// GLOBAL: MW2POWERVR 0x101c526c
static MechS32 g_a3dTerrainPolys = 0;

// GLOBAL: MW2POWERVR 0x101c5270
static MechS32 g_a3dThingObjects = 0;

// GLOBAL: MW2POWERVR 0x101c5274
static MechS32 g_a3dThingPolys = 0;

// GLOBAL: MW2POWERVR 0x101c5278
static MechS32 g_a3dPieceObjects = 0;

// GLOBAL: MW2POWERVR 0x101c527c
static MechS32 g_a3dPiecePolys = 0;

// The list of the sky and the ground.
// GLOBAL: MW2POWERVR 0x10070e40
MechS32 g_a3dSkyGroundList;

// The list of the shapes of kind 0x400.
// GLOBAL: MW2POWERVR 0x10070e44
MechS32 g_a3dKind400List;

// Cockpit panel 13's view, lit from below.
// GLOBAL: MW2POWERVR 0x10070e50
A3DView g_a3dPanel13View;

// The cached textures SGL's texture callback is given.
// GLOBAL: MW2POWERVR 0x10070e80
sgl_tex_callback_struct g_a3dCacheEntries[2000];

// The lists by kind (FUN_10061910) and by detail level (FUN_100617b0).
// GLOBAL: MW2POWERVR 0x1007ca00
MechS32 g_a3dThingList;

// The background's color.
// GLOBAL: MW2POWERVR 0x1007ca10
sgl_colour g_a3dBackground;

// GLOBAL: MW2POWERVR 0x1007ca1c
MechS32 g_a3dLevel3List;

// GLOBAL: MW2POWERVR 0x1007ca20
MechS32 g_a3dLevel1List;

// GLOBAL: MW2POWERVR 0x1007ca24
MechS32 g_a3dLevel4List;

// The 3D view.
// GLOBAL: MW2POWERVR 0x1007ca30
A3DView g_a3dMainView;

// GLOBAL: MW2POWERVR 0x1007ca5c
MechS32 g_a3dLevel0List;

// GLOBAL: MW2POWERVR 0x1007ca60
MechS32 g_a3dSpriteList;

// The fog's color.
// GLOBAL: MW2POWERVR 0x1007ca70
sgl_colour g_a3dFogColour;

// GLOBAL: MW2POWERVR 0x1007ca7c
MechS32 g_a3dTerrainList;

// Cockpit panel 2's view.
// GLOBAL: MW2POWERVR 0x1007ca80
A3DView g_a3dPanel2View;

void __cdecl FUN_10061360(sgl_tex_callback_struct* p_entries, MechS32 p_count, MechU32 p_freeMemory);
void FUN_10060fd0(MechS32 p_index, MechFloat* p_colour);
void FUN_10061050(MechS32 p_set);
void FUN_100610d0(MechS32 p_index);
MechS32 FUN_100617b0(MechS32 p_level);
MechS32 FUN_10061810(MechS32 p_index, MechS32* p_width, MechS32* p_height, MechS32 p_lit);
void FUN_100618b0(MechS32 p_material, MechS32 p_texture);
void FUN_10062160(Shape* p_shape, MechS32 p_material);
MechS32 FUN_10062960(Shape* p_shape);
void FUN_10062af0(SceneObject* p_obj, MechS32 p_parent);

// Creates the viewports: the screen's, the 3D view's, and the insets of cockpit panels 2 and 13,
// which the screen's leaves out; and centers panel 14's rectangle on panel 13's.
// FUNCTION: MW2POWERVR 0x10060030
MechS32 FUN_10060030(void)
{
	MechS32 left;
	MechS32 top;
	MechS32 right;
	MechS32 bottom;
	MechS32 width;
	MechS32 halfHeight;
	A3DCockpitPanel* panel;
	A3DPanelRect* rect;

	g_a3dScreenViewport = FUN_1005e970(0, 0, g_gameWindowWidth, g_gameWindowHeight, &left, &top, &right, &bottom);
	if (g_a3dMainView.m_viewport < 0) {
		return FALSE;
	}

	g_a3dMainView.m_viewport = FUN_1005e970(0, 0, g_gameWindowWidth, g_gameWindowHeight, &left, &top, &right, &bottom);
	if (g_a3dMainView.m_viewport < 0) {
		return FALSE;
	}

	panel = A3D_PANEL(2);
	g_a3dPanel2View.m_viewport = FUN_1005e970(0x200, 0x160, 0x60, 0x60, &left, &top, &right, &bottom);
	if (g_a3dPanel2View.m_viewport < 0) {
		return FALSE;
	}

	panel->m_rect->m_left = left;
	panel->m_rect->m_top = top;
	panel->m_rect->m_right = right;
	panel->m_rect->m_bottom = bottom;
	panel->m_setRect(panel, panel->m_rect);
	panel->m_view = &g_a3dPanel2View;

	panel = A3D_PANEL(13);
	g_a3dPanel13View.m_viewport = FUN_1005e970(0x20, 0x160, 0x60, 0x60, &left, &top, &right, &bottom);
	if (g_a3dPanel13View.m_viewport < 0) {
		return FALSE;
	}

	panel->m_rect->m_left = left;
	panel->m_rect->m_top = top;
	panel->m_rect->m_right = right;
	panel->m_rect->m_bottom = bottom;
	panel->m_setRect(panel, panel->m_rect);
	panel->m_view = &g_a3dPanel13View;

	panel = A3D_PANEL(14);
	rect = panel->m_rect;
	width = rect->m_right - rect->m_left + 1;
	rect->m_left = left;
	rect->m_right = left + width - 1;
	halfHeight = (rect->m_bottom - rect->m_top + 1) >> 1;
	rect->m_top = top - halfHeight;
	rect->m_bottom = bottom + halfHeight - 1;
	panel->m_setRect(panel, rect);

	sgl_subtract_viewport(g_a3dScreenViewport, g_a3dPanel13View.m_viewport);
	return TRUE;
}

// Creates the sky and the ground, textured as the "Sky" and "Ground" settings say.
// FUNCTION: MW2POWERVR 0x10060200
void FUN_10060200(void)
{
	MechS32 width;
	MechS32 height;
	MechS32 material;

	if (g_renderSettings.m_texturedSky && g_skyTileU > 1.0f) {
		material = FUN_10061810(c_a3dSkyAnimation, &width, &height, FALSE);
	}
	else {
		material = -1;
	}
	FUN_1005ed90(g_a3dSkyGroundList, material, 2000000.0f, 64000000.0f, g_skyTileU, 55555.555f, g_a3dFogDensity);

	if (g_renderSettings.m_texturedGround && g_groundTile > 1.0f) {
		material = FUN_10061810(c_a3dGroundAnimation, &width, &height, TRUE);
	}
	else {
		material = -1;
	}
	FUN_1005ec90(g_a3dSkyGroundList, material, -10.0f, 16000000.0f, g_groundTile);
}

// Turns the ground's material to its texture (p_textured) or to its average color.
// FUNCTION: MW2POWERVR 0x100602c0
void FUN_100602c0(MechS32 p_textured)
{
	if (p_textured) {
		FUN_100610d0(c_a3dGroundAnimation);
	}
	else {
		FUN_10060fd0(c_a3dGroundAnimation, NULL);
	}
}

// Scales a fog density read as a distance down to SGL's.
// FUNCTION: MW2POWERVR 0x100602e0
void FUN_100602e0(void)
{
	if (g_a3dFogDensity > 0.7f) {
		g_a3dFogDensity *= 0.000244140625f;
	}

	DebugPrintInternal("fog_density: %f\n", g_a3dFogDensity);
}

// Computes the fog's and the background's colors from the ground's and the sky's textures and the
// eyepoint's ambient light.
// FUNCTION: MW2POWERVR 0x10060320
void FUN_10060320(void)
{
	MechFloat ground[3];
	MechFloat sky[3];
	MechFloat ambient;

	ambient = g_eyepoint->m_ambientLight * 0.01171875f;
	if (FIXED_IS_NEGATIVE(g_groundTile)) {
		FUN_10051ba1(c_a3dGroundAnimation, &ground[0], &ground[1], &ground[2]);
		g_a3dFogColour[0] = g_a3dBackground[0] = ground[0];
		g_a3dFogColour[1] = g_a3dBackground[1] = ground[1];
		g_a3dFogColour[2] = g_a3dBackground[2] = ground[2];
		return;
	}

	if (g_renderSettings.m_texturedGround && (MechFloat) fabs(g_groundTile - 1.0f) >= 1e-07f) {
		FUN_10051ba1(c_a3dGroundAnimation, &ground[0], &ground[1], &ground[2]);
		if (g_renderSettings.m_drawSky && (MechFloat) fabs(g_skyTileU - 1.0f) >= 1e-07f) {
			FUN_10051ba1(c_a3dSkyAnimation, &sky[0], &sky[1], &sky[2]);
			g_a3dFogColour[0] = (ground[0] + ambient + sky[0]) / 3.0f;
			g_a3dFogColour[1] = (ground[1] + ambient + sky[1]) / 3.0f;
			g_a3dFogColour[2] = (ground[2] + ambient + sky[2]) / 3.0f;
		}
		else {
			g_a3dFogColour[0] = (ground[0] + ambient) * 0.5f;
			g_a3dFogColour[1] = (ground[1] + ambient) * 0.5f;
			g_a3dFogColour[2] = (ground[2] + ambient) * 0.5f;
		}
		g_a3dBackground[0] = g_a3dFogColour[0];
		g_a3dBackground[1] = g_a3dFogColour[1];
		g_a3dBackground[2] = g_a3dFogColour[2];
	}
	else if (g_renderSettings.m_texturedSky && (MechFloat) fabs(g_skyTileU - 1.0f) >= 1e-07f) {
		FUN_10051ba1(c_a3dSkyAnimation, &sky[0], &sky[1], &sky[2]);
		g_a3dFogColour[0] = (sky[0] + ambient) * 0.5f;
		g_a3dFogColour[1] = (sky[1] + ambient) * 0.5f;
		g_a3dFogColour[2] = (sky[2] + ambient) * 0.5f;
		g_a3dBackground[0] = sky[0];
		g_a3dBackground[1] = sky[1];
		g_a3dBackground[2] = sky[2];
	}
	else {
		g_a3dFogColour[0] = g_a3dFogColour[1] = g_a3dFogColour[2] = ambient;
		g_a3dBackground[0] = g_a3dBackground[1] = g_a3dBackground[2] = ambient;
	}

	DebugPrintInternal(
		"ground avg = (%.2f,%.2f,%.2f) sky avg = (%.2f,%.2f,%.2f) fog = (%.2f,%.2f,%.2f)\n",
		ground[0],
		ground[1],
		ground[2],
		sky[0],
		sky[1],
		sky[2],
		g_a3dBackground[0],
		g_a3dBackground[1],
		g_a3dBackground[2]
	);
}

// Sets the view p_view's qualities again, in its list cleared.
// FUNCTION: MW2POWERVR 0x10060640
void FUN_10060640(A3DView* p_view)
{
	sgl_modify_list(p_view->m_list, TRUE);
	sgl_qual_fog(p_view->m_fog);
	sgl_qual_texturing(p_view->m_texturing);
	sgl_qual_smooth_shading(p_view->m_smoothShading);
	sgl_qual_generate_shadows(p_view->m_shadows);
}

// FUNCTION: MW2POWERVR 0x10060690
MechS32 A3D_SetQuality(A3DView* p_view, MechS32 p_quality, MechS32 p_value)
{
	if (!p_view) {
		return 0;
	}

	sgl_modify_list(p_view->m_list, FALSE);
	switch (p_quality) {
	case c_a3dQualityFog:
		p_view->m_fog = p_value;
		sgl_qual_fog(p_value);
		if (p_view == &g_a3dMainView) {
			if ((MechFloat) fabs(g_a3dFogDensity) < 1e-07f) {
				p_value = FALSE;
			}
			FUN_1005ef90(p_value);
		}
		break;
	case c_a3dQualityTexturing:
		p_view->m_texturing = p_value;
		sgl_qual_texturing(p_value);
		break;
	case c_a3dQualitySmoothShading:
		p_view->m_smoothShading = p_value;
		sgl_qual_smooth_shading(p_value);
		break;
	case c_a3dQualityShadows:
		p_view->m_shadows = p_value;
		sgl_qual_generate_shadows(p_value);
		break;
	default:
		return 0;
	}

	return 1;
}

// Sets all of the view p_view's qualities, in its list cleared.
// FUNCTION: MW2POWERVR 0x10060770
void FUN_10060770(A3DView* p_view, MechS32 p_fog, MechS32 p_texturing, MechS32 p_smoothShading, MechS32 p_shadows)
{
	sgl_modify_list(p_view->m_list, TRUE);
	p_view->m_fog = p_fog;
	sgl_qual_fog(p_fog);
	p_view->m_texturing = p_texturing;
	sgl_qual_texturing(p_texturing);
	p_view->m_smoothShading = p_smoothShading;
	sgl_qual_smooth_shading(p_smoothShading);
	p_view->m_shadows = p_shadows;
	sgl_qual_generate_shadows(p_shadows);
}

// Colors the light p_red, p_green, p_blue (an effect's flash): the sky's and the ground's materials,
// the 3D view's lights, the fog and the background.
// FUNCTION: MW2POWERVR 0x100607d0
void FUN_100607d0(MechFloat p_red, MechFloat p_green, MechFloat p_blue)
{
	sgl_colour colour;
	sgl_vector direction;

	direction[0] = g_mainEyepoint.m_lightX;
	direction[1] = g_mainEyepoint.m_lightY;
	direction[2] = g_mainEyepoint.m_lightZ;
	g_a3dLightColour[0] = p_red;
	g_a3dLightColour[1] = p_green;
	g_a3dLightColour[2] = p_blue;
	FUN_100610d0(c_a3dSkyAnimation);
	FUN_100610d0(c_a3dGroundAnimation);
	sgl_set_parallel_light(g_a3dMainView.m_light, g_a3dLightColour, direction, FALSE, TRUE);

	if (g_a3dLightColour[0] == 1.0f && g_a3dLightColour[1] == 1.0f && g_a3dLightColour[2] == 1.0f) {
		colour[0] = g_eyepoint->m_ambientLight * g_a3dLightColour[0] * 0.01171875f;
		colour[1] = g_eyepoint->m_ambientLight * g_a3dLightColour[1] * 0.01171875f;
		colour[2] = g_eyepoint->m_ambientLight * g_a3dLightColour[2] * 0.01171875f;
	}
	else {
		colour[0] = g_a3dLightColour[0] * 0.1f;
		colour[1] = g_a3dLightColour[1] * 0.1f;
		colour[2] = g_a3dLightColour[2] * 0.1f;
	}
	sgl_set_ambient_light(g_a3dMainView.m_ambientLight, colour, FALSE);

	colour[0] = g_a3dLightColour[0] * g_a3dFogColour[0];
	colour[1] = g_a3dLightColour[1] * g_a3dFogColour[1];
	colour[2] = g_a3dLightColour[2] * g_a3dFogColour[2];
	sgl_set_fog(g_a3dMainView.m_camera, colour, g_a3dFogDensity);

	colour[0] = g_a3dLightColour[0] * g_a3dBackground[0];
	colour[1] = g_a3dLightColour[1] * g_a3dBackground[1];
	colour[2] = g_a3dLightColour[2] * g_a3dBackground[2];
	sgl_set_background_colour(g_a3dMainView.m_camera, colour);
}

// Creates the scene: its root and the lists in it, the views' qualities, lights and cameras, and
// the camera-facing sprites' list. The light points down, at least 0.3 of the way.
// FUNCTION: MW2POWERVR 0x100609a0
MechS32 FUN_100609a0(void)
{
	MechFloat length;
	MechFloat y;

	FUN_10060320();
	FUN_100602e0();

	g_a3dMainView.m_root = FUN_1005f200(0);
	if (g_a3dMainView.m_root < 0) {
		return FALSE;
	}

	g_a3dMainView.m_list = sgl_create_list(TRUE, FALSE, FALSE);
	if (g_a3dMainView.m_list < 0) {
		return FALSE;
	}

	FUN_10060770(&g_a3dMainView, g_a3dMainView.m_fog, TRUE, g_a3dMainView.m_smoothShading, FALSE);
	DebugPrintInternal(
		"light pos: (%6.3f, %6.3f, %6.3f)\n",
		g_mainEyepoint.m_lightX,
		g_mainEyepoint.m_lightY,
		g_mainEyepoint.m_lightZ
	);

	y = (MechFloat) fabs(g_mainEyepoint.m_lightY);
	length = (MechFloat) sqrt(
		g_mainEyepoint.m_lightX * g_mainEyepoint.m_lightX + y * y + g_mainEyepoint.m_lightZ * g_mainEyepoint.m_lightZ
	);
	g_mainEyepoint.m_lightX = -(g_mainEyepoint.m_lightX / length);
	g_mainEyepoint.m_lightZ = -(g_mainEyepoint.m_lightZ / length);
	g_mainEyepoint.m_lightY = -(y / length);
	if (g_mainEyepoint.m_lightY > -0.3f) {
		g_mainEyepoint.m_lightY = -0.3f;
	}
	DebugPrintInternal(
		"normalized light dir: (%6.3f, %6.3f, %6.3f)\n",
		g_mainEyepoint.m_lightX,
		g_mainEyepoint.m_lightY,
		g_mainEyepoint.m_lightZ
	);

	g_a3dMainView.m_light = FUN_1005fe60(
		g_a3dMainView.m_root,
		g_mainEyepoint.m_lightX,
		g_mainEyepoint.m_lightY,
		g_mainEyepoint.m_lightZ,
		1.0f
	);
	g_a3dMainView.m_ambientLight = FUN_1005ff00(g_a3dMainView.m_root, g_eyepoint->m_ambientLight * 0.01171875f);
	if (g_a3dMainView.m_light < 0 || g_a3dMainView.m_ambientLight < 0) {
		return FALSE;
	}

	g_a3dMainView.m_camera =
		FUN_1005eba0(g_a3dMainView.m_root, g_a3dBackground, 50.0f, g_eyepoint->m_farPlane, &g_a3dMainView.m_transform);
	if (g_a3dMainView.m_camera < 0) {
		return FALSE;
	}

	sgl_set_fog(g_a3dMainView.m_camera, g_a3dFogColour, g_a3dFogDensity);
	g_a3dPanel2View.m_camera = FUN_1005eba0(
		g_a3dMainView.m_root,
		g_a3dBackground,
		50.0f,
		g_eyepoint->m_farPlane * 0.5f,
		&g_a3dPanel2View.m_transform
	);
	if (g_a3dPanel2View.m_camera < 0) {
		return FALSE;
	}

	g_a3dPanel2View.m_root = g_a3dMainView.m_root;
	g_a3dPanel2View.m_list = g_a3dMainView.m_list;
	g_a3dPanel2View.m_light = g_a3dMainView.m_light;
	g_a3dPanel2View.m_ambientLight = g_a3dMainView.m_ambientLight;
	g_a3dLevel4List = FUN_1005f200(g_a3dMainView.m_root);
	g_a3dSkyGroundList = FUN_1005f200(g_a3dMainView.m_root);
	g_a3dSpriteList = FUN_1005f200(g_a3dMainView.m_root);
	g_a3dLevel0List = FUN_1005f200(g_a3dMainView.m_root);
	g_a3dTerrainList = FUN_1005f200(g_a3dMainView.m_root);
	g_a3dThingList = FUN_1005f200(g_a3dMainView.m_root);
	g_a3dLevel1List = FUN_1005f200(g_a3dMainView.m_root);
	g_a3dKind400List = FUN_1005f200(g_a3dMainView.m_root);
	g_a3dLevel3List = FUN_1005f200(g_a3dMainView.m_root);

	g_a3dPanel13View.m_root = FUN_1005f200(0);
	g_a3dPanel13View.m_camera = FUN_1005eba0(
		g_a3dPanel13View.m_root,
		g_a3dBlack,
		50.0f,
		g_eyepoint->m_farPlane * 0.5f,
		&g_a3dPanel13View.m_transform
	);
	if (g_a3dPanel13View.m_root < 0 || g_a3dPanel13View.m_camera < 0) {
		return FALSE;
	}

	g_a3dPanel13View.m_list = sgl_create_list(TRUE, FALSE, FALSE);
	FUN_10060770(&g_a3dPanel13View, FALSE, TRUE, FALSE, FALSE);
	g_a3dPanel13View.m_light = FUN_1005fe60(
		g_a3dPanel13View.m_root,
		g_mainEyepoint.m_lightX,
		-g_mainEyepoint.m_lightY,
		g_mainEyepoint.m_lightZ,
		1.0f
	);
	g_a3dPanel13View.m_ambientLight = FUN_1005ff00(g_a3dPanel13View.m_root, g_eyepoint->m_ambientLight * 0.00390625f);
	if (g_a3dPanel13View.m_light < 0 || g_a3dPanel13View.m_ambientLight < 0) {
		return FALSE;
	}

	g_a3dFacingList = sgl_create_list(TRUE, FALSE, TRUE);
	if (g_a3dFacingList < 0) {
		return FALSE;
	}

	g_a3dFacingTransform = FUN_1005fb30(g_a3dFacingList);
	return TRUE;
}

// Registers the texture callback.
// FUNCTION: MW2POWERVR 0x10060e00
MechS32 FUN_10060e00(void)
{
	MechS32 first;
	MechS32 last;

	sgl_register_texture_callback(FUN_10061360, g_a3dCacheEntries, 2000);
	sgl_get_errors(&first, &last);
	if (last) {
		DebugPrintInternal("sgl_register_texture_callback error: %d\n", last);
		return FALSE;
	}

	return TRUE;
}

// FUNCTION: MW2POWERVR 0x10060e60
MechS32 FUN_10060e60(HWND p_window, MechS32 p_width, MechS32 p_height)
{
	MechS32 first;
	MechS32 last;

	if (!FUN_1005e880(p_window, p_width, p_height)) {
		return FALSE;
	}
	if (!FUN_1005e8c0(g_gameWindowWidth, g_gameWindowHeight)) {
		return FALSE;
	}
	if (!FUN_10060030()) {
		return FALSE;
	}

	sgl_render(g_a3dMainView.m_viewport, g_a3dMainView.m_camera, TRUE);
	sgl_get_errors(&first, &last);
	if (last) {
		DebugPrintInternal("sgl_render error: %d\n", last);
	}

	return TRUE;
}

// Opens the renderer: the texture callback and the scene.
// FUNCTION: MW2POWERVR 0x10060f00
MechS32 FUN_10060f00(void)
{
	g_a3dInitialized = TRUE;
	if (!FUN_10060e00()) {
		return FALSE;
	}

	return FUN_100609a0() != 0;
}

// Lights the material being modified: dim grey (p_mode), lit white (the animation p_animation is
// lit), or glowing its texture.
// FUNCTION: MW2POWERVR 0x10060f30
void FUN_10060f30(Animation* p_animation, MechFloat* p_colour, MechS32 p_mode)
{
	if (p_mode) {
		sgl_set_ambient(g_a3dBlack);
		sgl_set_diffuse(g_a3dGrey);
	}
	else if (!p_animation->m_lit) {
		sgl_set_ambient(g_a3dBlack);
		sgl_set_diffuse(g_a3dBlack);
		sgl_set_glow(g_a3dWhite);
		sgl_set_texture_effect(FALSE, FALSE, FALSE, TRUE);
	}
	else {
		sgl_set_ambient(g_a3dWhite);
		sgl_set_diffuse(g_a3dWhite);
		sgl_set_texture_effect(TRUE, TRUE, FALSE, FALSE);
	}

	sgl_set_opacity(1.0f);
}

// Colors the animation p_index's material p_colour, or its texture's average color.
// FUNCTION: MW2POWERVR 0x10060fd0
void FUN_10060fd0(MechS32 p_index, MechFloat* p_colour)
{
	Animation* animation;
	sgl_colour colour;

	animation = &g_animations[p_index];
	if (!p_colour) {
		FUN_10051ba1(p_index, &colour[0], &colour[1], &colour[2]);
	}
	else {
		colour[0] = p_colour[0];
		colour[1] = p_colour[1];
		colour[2] = p_colour[2];
	}

	if (animation->m_material >= 0) {
		sgl_modify_material(animation->m_material, TRUE);
		sgl_set_ambient(colour);
		sgl_set_diffuse(colour);
	}
}

// Colors the materials of the animations of the set p_set their first frame's average color (their
// texture unloaded).
// FUNCTION: MW2POWERVR 0x10061050
void FUN_10061050(MechS32 p_set)
{
	Animation* animation;
	sgl_colour colour;
	AnimFrame* frame;

	frame = g_animFrames[p_set];
	colour[0] = frame->m_red;
	colour[1] = frame->m_green;
	colour[2] = frame->m_blue;
	for (animation = g_animations; animation < g_animations + 0x200; animation++) {
		if (animation->m_set == p_set && animation->m_material >= 0) {
			sgl_modify_material(animation->m_material, TRUE);
			sgl_set_ambient(colour);
			sgl_set_diffuse(colour);
		}
	}
}

// Sets the animation p_index's material to its frame's texture, lit as FUN_10060f30 says (the sky
// and the ground lit only when the flag at 0x101ad7e4 is set).
// FUNCTION: MW2POWERVR 0x100610d0
void FUN_100610d0(MechS32 p_index)
{
	Animation* animation;
	AnimFrame* frame;

	animation = &g_animations[p_index];
	frame = &g_animFrames[animation->m_set][animation->m_frame];
	if (animation->m_material > 0 && frame->m_texture > 0) {
		if (p_index == c_a3dSkyAnimation || p_index == c_a3dGroundAnimation) {
			animation->m_lit = TRUE;
			if (!g_unk0x100aa1d0) {
				animation->m_lit = FALSE;
			}
		}

		sgl_modify_material(animation->m_material, TRUE);
		FUN_100618b0(animation->m_material, frame->m_texture);
		FUN_10060f30(animation, g_a3dLightColour, g_a3dLightingMode);
	}
}

// Sets every animation's material to its texture (FUN_100610d0) in the lighting mode p_mode, but the
// ground's in cockpit layout 4.
// FUNCTION: MW2POWERVR 0x10061160
void FUN_10061160(MechFloat* p_colour, MechS32 p_mode)
{
	MechS32 i;

	g_a3dLightingMode = p_mode;
	for (i = 0; i < 0x200; i++) {
		if (g_cockpitLayoutIndex != 4 || i != c_a3dGroundAnimation) {
			FUN_100610d0(i);
		}
	}
}

// Unloads a texture to make room for the entry p_index's: the least recently used one of its size
// (p_size) that this frame doesn't need, or else the needed one of the lowest priority, whose
// animations then take their average color.
// FUNCTION: MW2POWERVR 0x100611a0
MechS32 FUN_100611a0(sgl_tex_callback_struct* p_entries, MechS32 p_count, MechS32 p_index, MechS32 p_size)
{
	sgl_tex_callback_struct* entry;
	AnimFrame* frame;
	MechS32 first;
	MechS32 last;
	MechS32 oldest;
	MechS32 oldestEntry;
	MechS32 priority;
	MechS32 priorityEntry;
	MechS32 set;
	MechS32 number;
	MechS32 i;

	oldest = g_a3dFrame;
	oldestEntry = -1;
	priorityEntry = -1;
	priority = p_entries[p_index].approx_object_size;
	for (i = 0, entry = p_entries; i < p_count; i++, entry++) {
		if (i == p_index) {
			continue;
		}

		set = entry->user_id & 0xffff;
		number = entry->user_id >> 16;
		if (set < 0 || set >= 0x200 || number < 0 || number >= 0x20) {
			DebugPrintInternal("invalid user id\n");
			continue;
		}

		frame = &g_animFrames[set][number];
		if (frame->m_size == p_size && entry->loaded && !entry->used_previous_render) {
			if (!entry->needed) {
				if (oldest > frame->m_lastUsed) {
					oldestEntry = i;
					oldest = frame->m_lastUsed;
				}
			}
			else if (priority > entry->approx_object_size) {
				priority = entry->approx_object_size;
				priorityEntry = i;
			}
		}
	}

	if (oldestEntry >= 0) {
		entry = &p_entries[oldestEntry];
		sgl_unload_cached_texture(entry->texture_name);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("sgl_unload_cached_texture error: %d\n", last);
			return FALSE;
		}

		entry->loaded = FALSE;
		return TRUE;
	}

	if (priorityEntry >= 0) {
		entry = &p_entries[priorityEntry];
		sgl_unload_cached_texture(entry->texture_name);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("sgl_unload_cached_texture error: %d\n", last);
			return FALSE;
		}

		FUN_10061050(entry->user_id & 0xffff);
		entry->loaded = FALSE;
		return TRUE;
	}

	return FALSE;
}

// SGL's texture callback: loads each needed texture that isn't, unloading others while the memory
// is full, and marks the loaded ones used this frame. An animation set whose texture can't be loaded
// takes its average color.
// FUNCTION: MW2POWERVR 0x10061360
void __cdecl FUN_10061360(sgl_tex_callback_struct* p_entries, MechS32 p_count, MechU32 p_freeMemory)
{
	sgl_tex_callback_struct* entry;
	AnimFrame* frame;
	sgl_intermediate_map* map;
	MechS32 width;
	MechS32 height;
	MechS32 first;
	MechS32 result;
	MechS32 size;
	MechS32 failed;
	MechS32 set;
	MechS32 number;
	MechS32 i;

	for (i = 0, entry = p_entries; i < p_count; i++, entry++) {
		if (!entry->needed) {
			continue;
		}

		set = entry->user_id & 0xffff;
		number = entry->user_id >> 16;
		if (set < 0 || set >= 0x200 || number < 0 || number >= 0x20) {
			DebugPrintInternal("invalid user id: 0x%08x\n", entry->user_id);
			continue;
		}

		frame = &g_animFrames[set][number];
		if (frame->m_resourceId <= 0) {
			DebugPrintInternal("invalid cache id\n");
			continue;
		}
		if (entry->loaded) {
			frame->m_lastUsed = g_a3dFrame;
			continue;
		}

		map = FUN_10027350(set, number, &width, &height);
		if (!map) {
			DebugPrintInternal("can't get texture bits\n");
			continue;
		}

		failed = FALSE;
		result = 0;
		size = sgl_texture_size(map);
		while (!entry->loaded) {
			if (failed) {
				break;
			}

			if (size < (MechS32) p_freeMemory) {
				sgl_load_cached_texture(
					entry->texture_name,
					sgl_map_16bit,
					sgl_map_32x32,
					sgl_mipmap_generate_none,
					FALSE,
					map,
					NULL,
					FALSE
				);
				sgl_get_errors(&first, &result);
			}
			else {
				result = c_sglErrorTextureMemoryFull;
			}

			if (result == c_sglErrorTextureMemoryFull) {
				if (!FUN_100611a0(p_entries, p_count, i, width)) {
					DebugPrintInternal("can't unload anything else\n");
					failed = TRUE;
				}
				else {
					p_freeMemory = sgl_get_free_texture_mem();
				}
			}
			else if (!result) {
				entry->loaded = TRUE;
				frame->m_lastUsed = g_a3dFrame;
			}
			else {
				failed = TRUE;
			}
		}

		if (failed) {
			FUN_10061050(set);
		}
	}
}

// Converts the scene ("Load3DObjects"): the sky and the ground, the players' mechs at their detail
// levels, the shapes of the scene and the hidden ones, and the sky object; then prints the counts.
// FUNCTION: MW2POWERVR 0x10061530
void FUN_10061530(void)
{
	Player* player;
	Shape* shape;
	MechS32 i;
	MechS32 j;

	DebugPrintInternal("Load3DObjects\n");
	FUN_10060200();
	for (i = 0; i < g_playerCount; i++) {
		player = g_players[i];
		if (player->m_detailLevel > -1) {
			FUN_10062af0(player->m_obj, FUN_100617b0(player->m_detailLevel));
		}
	}

	FUN_100259c0();
	for (i = 0; i < g_playerCount; i++) {
		player = g_players[i];
		for (j = 0; j <= player->m_baseLevel; j++) {
			LoadClassLevel(player->m_index, j);
		}
	}

	for (shape = g_sceneShapes->m_next; shape; shape = shape->m_next) {
		if (!FUN_10062960(shape)) {
			if (shape->m_object) {
				FUN_10062af0(shape->m_object, -1);
			}
			else {
				FUN_10062160(shape, -1);
			}
		}
	}

	g_a3dVerbose = FALSE;
	for (shape = g_hiddenShapes->m_next; shape; shape = shape->m_next) {
		if (!FUN_10062960(shape)) {
			if (shape->m_object) {
				FUN_10062af0(shape->m_object, -1);
			}
			else {
				FUN_10062160(shape, -1);
			}
		}
	}

	if (g_skyObject) {
		FUN_10062af0(g_skyObject, -1);
	}

	FUN_10061160(g_a3dLightColour, 0);
	if (g_a3dMainView.m_fog && (MechFloat) fabs(g_a3dFogDensity) >= 1e-07f) {
		FUN_1005ef90(TRUE);
	}

	DebugPrintInternal(
		"terrain: %d objects, %d polys, %d avg polys\n",
		g_a3dTerrainObjects,
		g_a3dTerrainPolys,
		g_a3dTerrainObjects ? g_a3dTerrainPolys / g_a3dTerrainObjects : 0
	);
	DebugPrintInternal(
		"gamethings: %d objects, %d polys, %d avg polys\n",
		g_a3dThingObjects,
		g_a3dThingPolys,
		g_a3dThingObjects ? g_a3dThingPolys / g_a3dThingObjects : 0
	);
	DebugPrintInternal(
		"gamepieces: %d objects, %d polys, %d avg polys\n",
		g_a3dPieceObjects,
		g_a3dPiecePolys,
		g_a3dPieceObjects ? g_a3dPiecePolys / g_a3dPieceObjects : 0
	);
	DebugPrintInternal(
		"total: %d objs, %d polys\n",
		g_a3dTerrainObjects + g_a3dThingObjects + g_a3dPieceObjects,
		g_a3dTerrainPolys + g_a3dThingPolys + g_a3dPiecePolys
	);
	DebugPrintInternal("done Load3DObjects\n");
}

// Frees the shape p_shape's models, now that SGL has them, but its first (which collision uses),
// or all of them for a shape that collides without them.
// FUNCTION: MW2POWERVR 0x10061750
void FUN_10061750(Shape* p_shape)
{
	Model* model;
	Model* next;

	if (p_shape->m_collisionType == 4 || p_shape->m_collisionType == 6 || (p_shape->m_kind & 0x100)) {
		p_shape->m_model = NULL;
		model = p_shape->m_models;
		p_shape->m_models = NULL;
	}
	else {
		p_shape->m_model = p_shape->m_models;
		model = p_shape->m_models->m_next;
		p_shape->m_models->m_next = NULL;
	}

	while (model) {
		next = model->m_next;
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, model);
		model = next;
	}
}

// The list of the detail level p_level's shapes.
// FUNCTION: MW2POWERVR 0x100617b0
MechS32 FUN_100617b0(MechS32 p_level)
{
	switch (p_level) {
	case 0:
		return g_a3dLevel0List;
	case 1:
	case 2:
		return g_a3dLevel1List;
	case 3:
		return g_a3dLevel3List;
	case 4:
		return g_a3dLevel4List;
	default:
		return g_a3dMainView.m_root;
	}
}

// Moves the player p_player's mech into the list of the detail level p_level.
// FUNCTION: MW2POWERVR 0x100617f0
void FUN_100617f0(Player* p_player, MechS32 p_level)
{
	FUN_1005f320(p_player->m_obj->m_list, FUN_100617b0(p_level));
}

// The animation p_index's material, its texture loaded (FUN_100273e0, which gives its size), and
// lit (p_lit); -1 when there is none.
// FUNCTION: MW2POWERVR 0x10061810
MechS32 FUN_10061810(MechS32 p_index, MechS32* p_width, MechS32* p_height, MechS32 p_lit)
{
	Animation* animation;

	if (p_index < 0 || p_index >= 0x200) {
		return -1;
	}
	if (!FUN_100273e0(p_index, p_width, p_height)) {
		return -1;
	}

	animation = &g_animations[p_index];
	if (p_lit) {
		animation->m_lit = TRUE;
	}

	return animation->m_material;
}

// The size of the texture p_map, by its type.
// FUNCTION: MW2POWERVR 0x10061870
MechS32 FUN_10061870(sgl_intermediate_map* p_map)
{
	switch (p_map->id[3]) {
	case 0:
		return 0x20;
	case 1:
		return 0x40;
	case 2:
		return 0x80;
	case 3:
		return 0x100;
	default:
		return 0;
	}
}

// Sets the material p_material's texture to p_texture.
// FUNCTION: MW2POWERVR 0x100618b0
void FUN_100618b0(MechS32 p_material, MechS32 p_texture)
{
	MechS32 first;
	MechS32 last;

	if (p_material >= 0 && p_texture >= 0) {
		sgl_modify_material(p_material, FALSE);
		sgl_set_texture_map(p_texture, FALSE, FALSE);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("sgl_set_texture_map error %d\n", last);
		}
	}
}

// The list a shape of p_shape's kind goes in.
// FUNCTION: MW2POWERVR 0x10061910
MechS32 FUN_10061910(Shape* p_shape)
{
	MechU16 kind;
	MechU16 type;

	if (!p_shape) {
		return g_a3dMainView.m_root;
	}

	kind = p_shape->m_kind;
	type = kind & 0xf0;
	if (type == 0x20 || type == 0x10 || type == 0x60) {
		return g_a3dSpriteList;
	}
	if (type == 0xa0) {
		return g_a3dLevel4List;
	}
	if (kind & 0x100) {
		return g_a3dLevel0List;
	}
	if (kind & 0x200) {
		return g_a3dThingList;
	}
	if (kind & 0x400) {
		return g_a3dKind400List;
	}
	if (kind & 0x800) {
		return g_a3dTerrainList;
	}
	if (p_shape->m_models &&
		(((Face*) ((MechU8*) p_shape->m_models + p_shape->m_models->m_faceOffset))->m_color & 0xf000) == 0x3000) {
		return g_a3dSpriteList;
	}

	return g_a3dMainView.m_root;
}

// What a face of the color p_color is drawn with: translucent (p_translucent, set only), lit
// through its normals (p_lit), textured (p_textured) by the animation p_index.
// FUNCTION: MW2POWERVR 0x100619a0
void FUN_100619a0(MechU16 p_color, MechS32* p_translucent, MechS32* p_lit, MechS32* p_textured, MechS32* p_index)
{
	switch (p_color & 0xf000) {
	case 0x1000:
	case 0x4000:
		*p_textured = FALSE;
		*p_lit = TRUE;
		break;
	case 0x3000:
		*p_textured = TRUE;
		*p_lit = FALSE;
		*p_index = (p_color & 0xff0) >> 4;
		if (*p_index >= 0x100) {
			*p_index -= 0x100;
		}
		break;
	case 0x5000:
	case 0x6000:
	case 0x7000:
		*p_textured = TRUE;
		*p_lit = TRUE;
		*p_index = (p_color & 0xff) + 0x100;
		break;
	case 0x8000:
	case 0xb000:
		*p_translucent = TRUE;
		*p_textured = TRUE;
		*p_lit = FALSE;
		*p_index = (p_color & 0xff) + 0x100;
		break;
	case 0x9000:
	case 0xa000:
		*p_translucent = TRUE;
		*p_textured = TRUE;
		*p_lit = TRUE;
		*p_index = (p_color & 0xff) + 0x100;
		break;
	default:
		*p_lit = FALSE;
		*p_textured = FALSE;
		break;
	}
}

// The RGB565 color p_color's components, 0 to 1.
// FUNCTION: MW2POWERVR 0x10061b20
void FUN_10061b20(MechU32 p_color, MechFloat* p_red, MechFloat* p_green, MechFloat* p_blue)
{
	*p_red = ((p_color & 0xf800) >> 11) * 0.03125f;
	*p_green = ((p_color & 0x7e0) >> 5) * 0.015625f;
	*p_blue = (p_color & 0x1f) * 0.03125f;
}

// A flat face's color: the palette's at the color's bits 4 to 11.
// FUNCTION: MW2POWERVR 0x10061ba0
void FUN_10061ba0(MechU16 p_color, MechFloat* p_red, MechFloat* p_green, MechFloat* p_blue)
{
	MechU32 pixel;

	pixel = VFX_lookaside_read16((p_color & 0xff0) >> 4);
	FUN_10061b20(pixel, p_red, p_green, p_blue);
}

// FUNCTION: MW2POWERVR 0x10061be0
void FUN_10061be0(MechU16 p_color, MechFloat* p_red, MechFloat* p_green, MechFloat* p_blue)
{
	MechU32 pixel;

	pixel = VFX_lookaside_read16((p_color & 0xff0) >> 4);
	FUN_10061b20(pixel, p_red, p_green, p_blue);
}

// A Gouraud face's color: the palette's at the middle of its shade range.
// FUNCTION: MW2POWERVR 0x10061c20
void FUN_10061c20(MechU16 p_color, MechFloat* p_red, MechFloat* p_green, MechFloat* p_blue)
{
	MechU32 pixel;

	pixel = VFX_lookaside_read16(((p_color & 0xf00) | 0x80) >> 4);
	FUN_10061b20(pixel, p_red, p_green, p_blue);
}

// Makes the materials of the object tree p_obj glow by their shapes' kinds and damage (p_flags bit
// 0), or not.
// FUNCTION: MW2POWERVR 0x10061c60
void FUN_10061c60(SceneObject* p_obj, MechU32 p_flags)
{
	Shape* shape;
	MechU32 damage;

	if (p_obj && (shape = p_obj->m_shape) != NULL) {
		if (p_obj->m_material != -1) {
			sgl_modify_material(p_obj->m_material, TRUE);
			if (p_flags & 1) {
				if (shape->m_kind & 0x200) {
					sgl_set_glow(g_a3dGlowCold);
				}
				else if (shape->m_kind & 0x400) {
					sgl_set_glow(g_a3dGlowHot);
				}
				else if (shape->m_kind & 0x100) {
					damage = (shape->m_flags & 0xf0) >> 4;
					if (damage < 1) {
						sgl_set_glow(g_a3dGlowCool);
					}
					else if (damage < 0xc) {
						sgl_set_glow(g_a3dGlowWarm);
					}
					else {
						sgl_set_glow(g_a3dGlowRed);
					}
				}
				else {
					sgl_set_glow(g_a3dGlowCold);
				}
			}
		}
		else {
			DebugPrint("ERROR! Segment w/o damage material %08x:%08x(%d)\n", p_obj, shape, shape->m_partId);
		}
	}

	for (p_obj = p_obj->m_firstChild; p_obj; p_obj = p_obj->m_nextSibling) {
		FUN_10061c60(p_obj, p_flags);
	}
}

// The size on the screen, in pixels and at least one, of p_size at the distance p_distance.
// FUNCTION: MW2POWERVR 0x10061d60
MechS32 FUN_10061d60(MechFloat p_distance, MechFloat p_size)
{
	MechS32 pixels;

	pixels = (MechS32) ((MechFloat) (g_gameWindowWidth * 0.5f) * (p_size / (g_eyepoint->m_detailScale * p_distance)));
	if (!pixels) {
		pixels = 1;
	}

	return pixels;
}

// Converts the model p_model of a sprite shape p_shape: each of its triangles is a textured quad
// between the triangle's two corners at u 0, kept above the ground; a camera-facing sprite (type
// 0x30) is a mesh of its own, translated and in an instance of the camera-facing list.
// FUNCTION: MW2POWERVR 0x10061db0
void FUN_10061db0(Shape* p_shape, Model* p_model)
{
	Vertex* vertices;
	Face* face;
	Vertex* vertex;
	MechU8* indices;
	MechS32 ids[4];
	MechS32 foundTop;
	MechS32 foundBottom;
	MechFloat topX;
	MechFloat topY;
	MechFloat topZ;
	MechFloat bottomX;
	MechFloat bottomY;
	MechFloat bottomZ;
	MechFloat halfX;
	MechFloat halfY;
	MechS32 translucent;
	MechS32 lit;
	MechS32 textured;
	MechS32 index;
	MechS32 size;
	MechS32 material;
	MechS32 base;
	MechU16 lastColor;
	MechS32 i;
	MechS32 k;

	foundBottom = FALSE;
	foundTop = FALSE;
	lastColor = 0xfffe;
	if (!p_model) {
		return;
	}

	p_model->m_list = FUN_1005f200(0);
	if ((p_shape->m_kind & 0xf0) != 0x30) {
		FUN_1005f5c0(p_model->m_list);
	}

	vertices = (Vertex*) (p_model + 1);
	base = 0;
	for (i = 0; i < p_model->m_faceCount; i++) {
		face = (Face*) ((MechU8*) p_model + p_model->m_faceOffset) + i;
		if (face->m_indexCount != 3) {
			continue;
		}

		indices = (MechU8*) face + face->m_indexOffset;
		for (k = 0; k < 3; k++) {
			vertex = &vertices[indices[k]];
			if ((MechFloat) fabs(vertex->m_u) < 1e-07f) {
				if ((MechFloat) fabs(vertex->m_v) < 1e-07f) {
					foundBottom = TRUE;
					bottomX = vertex->m_worldX;
					bottomY = vertex->m_worldY;
					bottomZ = vertex->m_worldZ;
				}
				else {
					foundTop = TRUE;
					topX = vertex->m_worldX;
					topY = vertex->m_worldY;
					topZ = vertex->m_worldZ;
				}
			}
		}

		if (!foundBottom || !foundTop) {
			continue;
		}

		halfY = (topY - bottomY) * 0.5f;
		halfX = (topX - bottomX) * 0.5f;
		if (topY < -10.0f) {
			bottomY = (MechFloat) (-10.0f - topY) + bottomY;
			topY = -10.0f;
		}

		if ((p_shape->m_kind & 0xf0) == 0x30) {
			sgl_modify_list(p_model->m_list, FALSE);
			sgl_create_list(FALSE, TRUE, FALSE);
			sgl_create_transform(FALSE);
			sgl_translate(topX * 0.1f, topY * 0.1f, topZ * 0.1f);
			sgl_use_instance(g_a3dFacingList);
			bottomX -= topX;
			bottomY -= topY;
			bottomZ -= topZ;
			topX = 0.0f;
			topY = 0.0f;
			topZ = 0.0f;
			base = 0;
			sgl_create_mesh(FALSE);
		}

		FUN_1005f6a0(bottomX - halfY, bottomY + halfX, bottomZ, 1.0f, 0.0f);
		FUN_1005f6a0(bottomX + halfY, bottomY - halfX, bottomZ, 0.0f, 0.0f);
		FUN_1005f6a0(topX + halfY, topY - halfX, topZ, 0.0f, 1.0f);
		FUN_1005f6a0(topX - halfY, topY + halfX, topZ, 1.0f, 1.0f);
		for (k = 0; k < 4; k++) {
			ids[k] = base++;
		}

		if (face->m_color == lastColor && (p_shape->m_kind & 0xf0) != 0x30) {
			FUN_1005f7f0(4, ids);
		}
		else {
			FUN_100619a0(face->m_color, &translucent, &lit, &textured, &index);
			material = FUN_10061810(index, &size, &size, lit);
			if (material >= 0) {
				FUN_1005f8c0(4, ids, material);
				lastColor = face->m_color;
			}
		}
	}
}

// Converts the shape p_shape: each model a list with a mesh of its vertices and faces (a sprite's
// through FUN_10061db0), the models an object of detail levels or the first model attached to the
// shape's list; then frees the models SGL has.
// FUNCTION: MW2POWERVR 0x10062160
void FUN_10062160(Shape* p_shape, MechS32 p_material)
{
	Model* model;
	Vertex* vertices;
	Face* face;
	Vertex* vertex;
	MechS32 ids[16];
	MechS32 translucent;
	MechS32 levels;
	MechS32 lit;
	MechS32 textured;
	MechS32 index;
	MechS32 material;
	MechS32 width;
	MechS32 height;
	MechFloat red;
	MechFloat green;
	MechFloat blue;
	MechU16 lastColor;
	MechFloat minX;
	MechFloat minY;
	MechFloat minZ;
	MechFloat maxX;
	MechFloat maxY;
	MechFloat maxZ;
	MechFloat extent;
	MechS32 i;
	MechS32 k;

	levels = 0;
	if (!g_a3dInitialized || FUN_10062960(p_shape)) {
		return;
	}

	if (p_shape->m_kind & 0x800) {
		g_a3dTerrainObjects++;
	}
	if (p_shape->m_kind & 0x200) {
		g_a3dThingObjects++;
	}
	if (p_shape->m_kind & 0x100) {
		g_a3dPieceObjects++;
	}

	translucent = FALSE;
	p_shape->m_flags |= 0x2000;
	for (model = p_shape->m_models; model; model = model->m_next) {
		if (model->m_vertexCount < 3 || model->m_faceCount < 1) {
			continue;
		}

		if ((((Face*) ((MechU8*) model + model->m_faceOffset))->m_color & 0xf000) == 0x3000) {
			if (!(p_shape->m_kind & 0xf0)) {
				p_shape->m_kind = (p_shape->m_kind & ~0xf0) | 0x20;
			}
			FUN_10061db0(p_shape, model);
			translucent = TRUE;
			continue;
		}

		model->m_list = FUN_1005f200(0);
		if (g_a3dVerbose) {
			DebugPrint("Rep:%d\n", model->m_list);
		}
		FUN_1005f5c0(model->m_list);
		if (g_a3dVerbose) {
			DebugPrint("Mesh\n");
		}

		lastColor = 0xfffe;
		if (g_a3dVerbose) {
			DebugPrint("Polys:%d\n", model->m_faceCount);
		}

		vertices = (Vertex*) (model + 1);
		for (i = 0; i < model->m_faceCount; i++) {
			face = (Face*) ((MechU8*) model + model->m_faceOffset) + i;
			if (face->m_indexCount < 2) {
				continue;
			}

			FUN_100619a0(face->m_color, &translucent, &lit, &textured, &index);
			if (textured && FUN_10061810(index, &width, &height, lit) < 0) {
				textured = FALSE;
			}

			for (k = 0; k < face->m_indexCount; k++) {
				vertex = vertices + ((MechU8*) face + face->m_indexOffset)[k];
				if (textured && A3D_VERTEX_UV_SCALED(vertex) != 1) {
					vertex->m_u = vertex->m_u / width;
					vertex->m_v = vertex->m_v / height;
					A3D_VERTEX_UV_SCALED(vertex) = 1;
				}
				if (lit) {
					A3D_VERTEX_LIT(vertex) = 1;
				}
			}
		}

		if (g_a3dVerbose) {
			DebugPrint("Verts:%d\n", model->m_vertexCount);
		}

		for (i = 0; i < model->m_vertexCount; i++, vertices++) {
			vertex = vertices;
			if (p_shape->m_models == model) {
				if (!i) {
					minX = maxX = vertex->m_worldX;
					minY = maxY = vertex->m_worldY;
					minZ = maxZ = vertex->m_worldZ;
				}
				else {
					if (vertex->m_worldX < minX) {
						minX = vertex->m_worldX;
					}
					if (vertex->m_worldY < minY) {
						minY = vertex->m_worldY;
					}
					if (vertex->m_worldZ < minZ) {
						minZ = vertex->m_worldZ;
					}
					if (vertex->m_worldX > maxX) {
						maxX = vertex->m_worldX;
					}
					if (vertex->m_worldY > maxY) {
						maxY = vertex->m_worldY;
					}
					if (vertex->m_worldZ > maxZ) {
						maxZ = vertex->m_worldZ;
					}
				}
			}

			if (A3D_VERTEX_UV_SCALED(vertex) == 1) {
				if (A3D_VERTEX_LIT(vertex) == 1) {
					FUN_1005f600(
						vertex->m_worldX,
						vertex->m_worldY,
						vertex->m_worldZ,
						vertex->m_modelNormalX,
						vertex->m_modelNormalY,
						vertex->m_modelNormalZ,
						vertex->m_u,
						vertex->m_v
					);
				}
				else {
					FUN_1005f6a0(vertex->m_worldX, vertex->m_worldY, vertex->m_worldZ, vertex->m_u, vertex->m_v);
				}
			}
			else if (A3D_VERTEX_LIT(vertex) == 1) {
				FUN_1005f710(
					vertex->m_worldX,
					vertex->m_worldY,
					vertex->m_worldZ,
					vertex->m_modelNormalX,
					vertex->m_modelNormalY,
					vertex->m_modelNormalZ
				);
			}
			else {
				FUN_1005f790(vertex->m_worldX, vertex->m_worldY, vertex->m_worldZ);
			}
		}

		for (i = 0; i < model->m_faceCount; i++) {
			if (p_shape->m_kind & 0x800) {
				g_a3dTerrainPolys++;
			}
			if (p_shape->m_kind & 0x200) {
				g_a3dThingPolys++;
			}
			if (p_shape->m_kind & 0x100) {
				g_a3dPiecePolys++;
			}

			face = (Face*) ((MechU8*) model + model->m_faceOffset) + i;
			if (face->m_indexCount <= 2 || face->m_indexCount >= 0x10) {
				continue;
			}

			for (k = 0; k < face->m_indexCount; k++) {
				ids[k] = ((MechU8*) face + face->m_indexOffset)[k];
			}

			if (lastColor == face->m_color) {
				FUN_1005f7f0(face->m_indexCount, ids);
				continue;
			}

			switch (face->m_color & 0xf000) {
			case 0:
				FUN_10061ba0(face->m_color, &red, &green, &blue);
				FUN_1005f9b0(face->m_indexCount, ids, red, green, blue);
				lastColor = face->m_color;
				break;
			case 0x1000:
				FUN_10061c20(face->m_color, &red, &green, &blue);
				FUN_1005f920(face->m_indexCount, ids, red, green, blue);
				lastColor = face->m_color;
				break;
			case 0x2000:
				FUN_10061be0(face->m_color, &red, &green, &blue);
				FUN_1005f9b0(face->m_indexCount, ids, red, green, blue);
				lastColor = face->m_color;
				break;
			case 0x4000:
				vertex = (Vertex*) (model + 1) + ((MechU8*) face + face->m_indexOffset)[0];
				red = vertex->m_red * 0.00390625f;
				green = vertex->m_green * 0.00390625f;
				blue = vertex->m_blue * 0.00390625f;
				FUN_1005f920(face->m_indexCount, ids, red, green, blue);
				lastColor = face->m_color;
				break;
			case 0xf000:
				DebugPrintInternal("MAPSOLID poly\n");
				index = (face->m_color & 0xff) + 0x100;
				FUN_10051ba1(index, &red, &green, &blue);
				FUN_1005f920(face->m_indexCount, ids, red, green, blue);
				lastColor = face->m_color;
				break;
			default:
				FUN_100619a0(face->m_color, &translucent, &lit, &textured, &index);
				material = FUN_10061810(index, &width, &height, lit);
				if (material < 0) {
					continue;
				}
				FUN_1005f8c0(face->m_indexCount, ids, material);
				lastColor = face->m_color;
				break;
			}
		}

		levels++;
	}

	model = p_shape->m_models;
	if (model->m_list <= 0) {
		return;
	}

	if (p_shape->m_object) {
		p_shape->m_list = FUN_1005f200(p_shape->m_object->m_list);
	}
	else {
		p_shape->m_list = FUN_1005f200(FUN_10061910(p_shape));
	}
	if (g_a3dVerbose) {
		DebugPrint("Object:%d\n", p_shape->m_list);
	}
	if (translucent) {
		sgl_new_translucent();
	}

	if (levels > 1 && (MechFloat) fabs(model->m_key) >= 1e-07f) {
		MechS32 models[3];
		MechS32 changePoints[2];

		extent = maxX - minX;
		if (maxY - minY > extent) {
			extent = maxY - minY;
		}
		if (maxZ - minZ > extent) {
			extent = maxZ - minZ;
		}

		models[0] = model->m_list;
		for (i = levels / 2; i > 0; i--) {
			model = model->m_next;
		}
		models[1] = model->m_list;
		changePoints[0] = FUN_10061d60(model->m_key, extent);
		if (!model->m_next) {
			models[2] = -2;
			changePoints[1] = 1;
		}
		else {
			do {
				model = model->m_next;
			} while (model->m_next);
			models[2] = model->m_list;
			changePoints[1] = FUN_10061d60(model->m_key, extent);
		}

		FUN_1005fa50(p_shape->m_list, models, minX, minY, minZ, maxX, maxY, maxZ, changePoints);
		if (g_a3dVerbose) {
			DebugPrint("Set LODs\n");
		}
	}
	else {
		FUN_1005f320(model->m_list, p_shape->m_list);
		if (g_a3dVerbose) {
			DebugPrint("Attatch Rep:%d to Object:%d\n", model->m_list, p_shape->m_list);
		}
	}

	if (p_shape->m_flags & 0x1000) {
		FUN_1005f3f0(p_shape->m_list);
	}

	FUN_10061750(p_shape);
}

// The shape p_shape is converted already.
// FUNCTION: MW2POWERVR 0x10062960
MechS32 FUN_10062960(Shape* p_shape)
{
	if (p_shape && (p_shape->m_flags & 0x2000)) {
		return TRUE;
	}

	return FALSE;
}

// Converts the object tree p_obj: each object a list in its parent's (or in p_parent, or in its
// shape's kind's list), with a translation and a rotation from its local transform, a material, and
// its shape.
// FUNCTION: MW2POWERVR 0x10062980
void FUN_10062980(SceneObject* p_obj, MechS32 p_parent)
{
	MechScalar angleX;
	MechScalar angleY;
	MechScalar angleZ;

	if (!g_a3dInitialized || !p_obj) {
		return;
	}

	if (p_obj->m_list <= 0) {
		if (p_obj->m_parent) {
			p_obj->m_list = FUN_1005f200(p_obj->m_parent->m_list);
			if (g_a3dVerbose) {
				DebugPrint("Segment:%d  Parent:%d\n", p_obj->m_list, p_obj->m_parent->m_list);
			}
		}
		else if (p_parent >= 0) {
			p_obj->m_list = FUN_1005f200(p_parent);
			if (g_a3dVerbose) {
				DebugPrint("Segment:%d  Parent:%d\n", p_obj->m_list, p_parent);
			}
		}
		else {
			p_obj->m_list = FUN_1005f200(FUN_10061910(p_obj->m_shape));
			if (g_a3dVerbose) {
				DebugPrint("Segment:%d  Parent:%d\n", p_obj->m_list, FUN_10061910(p_obj->m_shape));
			}
		}

		p_obj->m_translation = FUN_1005fb30(p_obj->m_list);
		FUN_1005fb60(
			p_obj->m_translation,
			TRUE,
			p_obj->m_local.m_rows[3][0],
			p_obj->m_local.m_rows[3][1],
			p_obj->m_local.m_rows[3][2]
		);
		p_obj->m_rotation = FUN_1005fb30(p_obj->m_list);
		GetObjAngles(p_obj, &angleX, &angleY, &angleZ);
		FUN_1005fbc0(p_obj->m_rotation, c_a3dRotateYXZ, angleX, angleY, angleZ, TRUE);
		p_obj->m_material = FUN_1005f570();
		if (g_a3dVerbose) {
			DebugPrint("Material:%d\n", p_obj->m_material);
		}
	}

	if (p_obj->m_shape) {
		FUN_10062160(p_obj->m_shape, p_obj->m_material);
	}

	for (p_obj = p_obj->m_firstChild; p_obj; p_obj = p_obj->m_nextSibling) {
		FUN_10062980(p_obj, p_parent);
	}
}

// Converts the object tree of p_obj, from its root.
// FUNCTION: MW2POWERVR 0x10062af0
void FUN_10062af0(SceneObject* p_obj, MechS32 p_parent)
{
	if (!g_a3dInitialized) {
		return;
	}

	while (p_obj->m_parent) {
		p_obj = p_obj->m_parent;
	}
	FUN_10062980(p_obj, p_parent);
}

// Renders a frame: turns the camera-facing sprites to the camera, moves the 3D view's camera to the
// eyepoint, renders cockpit panel 13's view, the 3D view and (the local mech hidden) the other
// panels' views, and scrolls the sky.
// FUNCTION: MW2POWERVR 0x10062b10
void FUN_10062b10(void)
{
	MechS32 first;
	MechS32 last;
	A3DCockpitPanel* panel;
	Mech* mech;
	MechS32 i;

	if (!g_a3dInitialized) {
		return;
	}

	g_a3dFrame++;
	if (g_gridObjectShown) {
		if (IsSatelliteView()) {
			FUN_1005fbc0(g_a3dFacingTransform, c_a3dRotateYXZ, -45.0f, 180.0f, 0.0f, TRUE);
		}
		else {
			FUN_1005fbc0(g_a3dFacingTransform, c_a3dRotateYXZ, 0.0f, g_eyepoint->m_heading, 0.0f, TRUE);
		}
	}

	FUN_1005fb60(
		g_a3dMainView.m_transform,
		TRUE,
		g_eyepoint->m_x,
		g_cockpitLayoutIndex == 4 ? g_eyepoint->m_y * 0.5f : g_eyepoint->m_y,
		g_eyepoint->m_z
	);
	FUN_1005fbc0(
		g_a3dMainView.m_transform,
		c_a3dRotateYXZ,
		g_eyepoint->m_pitch,
		g_eyepoint->m_heading,
		g_eyepoint->m_roll,
		FALSE
	);

	panel = A3D_PANEL(13);
	g_a3dLightsChanged = TRUE;
	mech = g_players[g_localPlayerId]->m_mech;
	if (panel->m_beforeRender) {
		panel->m_beforeRender(panel);
		if (panel->m_redraw) {
			sgl_render(panel->m_view->m_viewport, panel->m_view->m_camera, g_a3dLightsChanged);
			sgl_get_errors(&first, &last);
			if (last) {
				DebugPrintInternal("sgl_render error %d\n", last);
			}

			panel->m_redraw = FALSE;
			g_a3dLightsChanged = FALSE;
			if (panel->m_afterRender) {
				panel->m_afterRender(panel);
			}
		}
	}

	FUN_10060640(&g_a3dMainView);
	if (g_a3dLightsChanged) {
		sgl_render(g_a3dMainView.m_viewport, g_a3dMainView.m_camera, g_a3dLightsChanged);
		g_a3dLightsChanged = FALSE;
	}
	else {
		sgl_render(g_a3dScreenViewport, g_a3dMainView.m_camera, g_a3dLightsChanged);
	}
	sgl_get_errors(&first, &last);
	if (last) {
		DebugPrintInternal("sgl_render error %d\n", last);
	}

	FUN_1005f3f0(mech->m_player->m_obj->m_list);
	for (i = 0; i < c_panelCount; i++) {
		if (i == 13) {
			continue;
		}

		panel = A3D_PANEL(i);
		if (panel->m_beforeRender) {
			panel->m_beforeRender(panel);
			if (panel->m_redraw) {
				sgl_render(panel->m_view->m_viewport, panel->m_view->m_camera, g_a3dLightsChanged);
				sgl_get_errors(&first, &last);
				if (last) {
					DebugPrintInternal("sgl_render error %d\n", last);
				}

				A3D_PANEL(i)->m_redraw = FALSE;
				if (panel->m_afterRender) {
					panel->m_afterRender(panel);
				}
			}
		}
	}
	FUN_1005f450(mech->m_player->m_obj->m_list);

	if (!g_simPaused && g_skyScrollSpeed > 1e-07f && !IsSatelliteView()) {
		g_skyScroll += g_skyScrollSpeed;
		FUN_1005efe0(2000000.0f, 64000000.0f, g_skyTileU, g_skyScroll);
		if ((MechFloat) fabs(fmod(g_skyScroll, g_skyTileU)) < 1e-07f) {
			g_skyScroll = 0.0f;
		}
	}
}

// Closes the renderer: the animations' materials and textures, the scene and SGL.
// FUNCTION: MW2POWERVR 0x10062df0
void FUN_10062df0(void)
{
	Animation* animation;
	AnimFrame* frame;
	MechS32 set;
	MechS32 number;

	for (animation = g_animations; animation < g_animations + 0x200; animation++) {
		if (animation->m_material > 0) {
			sgl_modify_material(animation->m_material, TRUE);
		}
		animation->m_material = -1;
	}

	frame = &g_animFrames[0][0];
	for (set = 0; set < 0x200; set++) {
		for (number = 0; number < 0x20; number++, frame++) {
			if (frame->m_texture > 0) {
				FUN_1005f560(frame->m_texture);
			}
			frame->m_texture = -1;
		}
	}

	if (g_a3dPanel13View.m_root > 0) {
		FUN_1005f280(g_a3dPanel13View.m_root);
	}
	if (g_a3dMainView.m_root > 0) {
		FUN_1005f280(g_a3dMainView.m_root);
	}
	g_a3dPanel13View.m_root = -1;
	g_a3dMainView.m_root = -1;
	FUN_1005f180();
}

// Stand-ins for the entry points the shared client code calls under the ATI edition's names, which
// the PowerVR edition's renderer doesn't have.

void A3D_SetPalette(PaletteColor* p_palette)
{
}

void A3D_DrawOutline(PANE* p_pane, A3DVertex* p_vertices, MechU32 p_count)
{
}

void A3D_DrawPolygon(PANE* p_pane, MechU32 p_count, A3DVertex* p_vertices)
{
}

void A3D_EdgeCrossing(
	MechS32 p_axis,
	MechFloat p_edge,
	A3DVertex* p_a,
	A3DVertex* p_b,
	A3DVertex* p_out,
	MechU32 p_flags
)
{
}

void A3D_map_polygon(PANE* p_pane, MechU32 p_count, A3DVertex* p_vertices, WINDOW* p_texture, MechU32 p_flags)
{
}

void A3D_polygon_clip_XY_and_render(
	PANE* p_pane,
	MechU32 p_count,
	A3DVertex* p_vertices,
	MechU32 p_flags,
	MechS32 p_mip,
	A3DTextureRows* p_texture,
	undefined4 p_unk0x18,
	undefined4 p_unk0x1c
)
{
}

void A3D_shutdown(void)
{
}
