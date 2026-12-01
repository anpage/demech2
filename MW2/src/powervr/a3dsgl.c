/* The PowerVR edition's layer over VideoLogic's SGL (sgl.dll): the device, viewports, lists,
   transforms, meshes, textures and detail levels, and the sky and ground planes. The renderer
   (powervr/a3d.c) builds the scene with it, and it uses nothing of the renderer's. Its functions
   start after GetFilterTextures. Distances are in tenths: the game's coordinates are scaled by 0.1
   on their way into SGL.

   It is an object of its own: many of this edition's objects start their data with a copy of the
   three axes (g_a3dAxisX to g_a3dAxisZ), which only this one uses, and the renderer's has its own.

   SGL reports errors only when asked (sgl_get_errors): after each call that can fail, the last one
   is printed. */
#include "powervr/a3dsgl.h"

#include "accel/a3d.h"
#include "debugprint.h"
#include "decomp.h"
#include "logwindow.h"
#include "types.h"

#include <ddraw.h>
#include <math.h>
#include <sgl.h>
#include <string.h>

// The scaling into SGL's units.
#define A3D_SCALE 0.1f

// Degrees to radians.
#define A3D_DEGREES (3.14159f / 180.0f)

// GLOBAL: MW2POWERVR 0x101c4d70
static sgl_vector g_a3dAxisX = {1.0f, 0.0f, 0.0f};

// GLOBAL: MW2POWERVR 0x101c4d80
static sgl_vector g_a3dAxisY = {0.0f, 1.0f, 0.0f};

// GLOBAL: MW2POWERVR 0x101c4d90
static sgl_vector g_a3dAxisZ = {0.0f, 0.0f, 1.0f};

// The renderer is open (FUN_10060f00). geocache.c reads it too.
// GLOBAL: MW2POWERVR 0x101c4d9c
MechS32 g_a3dInitialized = FALSE;

// GLOBAL: MW2POWERVR 0x101c4db0
static MechS32 g_a3dDevice = -1;

// The sky: a list of the sky's plane, and the haze plane's under it.
// GLOBAL: MW2POWERVR 0x101c4db4
MechS32 g_a3dSkyList = -1;

// GLOBAL: MW2POWERVR 0x101c4db8
static MechS32 g_a3dSkyConvex = -1;

// The list that turns the fog off for the sky.
// GLOBAL: MW2POWERVR 0x101c4dbc
static MechS32 g_a3dSkyFogList = -1;

// The haze plane's list, hidden while there is no fog.
// GLOBAL: MW2POWERVR 0x101c4dc0
static MechS32 g_a3dHazeList = -1;

// GLOBAL: MW2POWERVR 0x101c4dc4
static MechS32 g_a3dHazeMaterial = -1;

// GLOBAL: MW2POWERVR 0x101c4dc8
static MechS32 g_a3dGroundConvex = -1;

// The DirectDraw object SGL draws with, and the game's window (FUN_1005e880).
// GLOBAL: MW2POWERVR 0x101c4dcc
static LPDIRECTDRAW g_a3dDirectDraw = NULL;

// GLOBAL: MW2POWERVR 0x101c4dd0
static HWND g_a3dWindow = NULL;

// GLOBAL: MW2POWERVR 0x101c4dd8
sgl_colour g_a3dWhite = {1.0f, 1.0f, 1.0f};

// GLOBAL: MW2POWERVR 0x101c4de8
sgl_colour g_a3dBlack = {0.0f, 0.0f, 0.0f};

// The haze plane's texture: 32 by 32 white texels.
// GLOBAL: MW2POWERVR 0x101c4e04
static MechS32 g_a3dWhiteTexture = -1;

// GLOBAL: MW2POWERVR 0x1007cac0
MechU32 g_a3dWhiteTexels[0x400];

// GLOBAL: MW2POWERVR 0x101c4e08
static sgl_intermediate_map g_a3dWhiteMap = {{'I', 'M', 'A', 'P'}, 0x20, 0x20, g_a3dWhiteTexels};

// The faces added, and the errors adding them.
// GLOBAL: MW2POWERVR 0x101c4e18
static MechS32 g_a3dFaceCount = 0;

// GLOBAL: MW2POWERVR 0x101c4e1c
static MechS32 g_a3dFaceErrors = 0;

// The vertex, light direction or color being passed.
// GLOBAL: MW2POWERVR 0x1007cab0
sgl_vector g_a3dVertex;

MechS32 __cdecl FUN_10060000(CALLBACK_SURFACE_PARAMS* p_frame);

// Prints SGL's first and last errors.
// FUNCTION: MW2POWERVR 0x1005e820
void FUN_1005e820(void)
{
	MechS32 first = 0;
	MechS32 last = 0;

	sgl_get_errors(&first, &last);
	if (first) {
		DebugPrintInternal("***PowerVR SGL first error %d\n", first);
	}
	if (last) {
		DebugPrintInternal("***PowerVR SGL last error %d\n", last);
	}
}

// Puts SGL in DirectDraw mode in the window p_window, its frames to FUN_10060000.
// FUNCTION: MW2POWERVR 0x1005e880
MechS32 FUN_1005e880(HWND p_window, MechS32 p_width, MechS32 p_height)
{
	MechS32 result;

	result = sgl_use_ddraw_mode(p_window, FUN_10060000);
	if (result) {
		DebugPrintInternal("sgl_use_ddraw_mode: %d", result);
		return FALSE;
	}

	g_a3dWindow = p_window;
	return TRUE;
}

// Creates the screen device.
// FUNCTION: MW2POWERVR 0x1005e8c0
MechS32 FUN_1005e8c0(MechS32 p_width, MechS32 p_height)
{
	MechS32 first;
	MechS32 last;
	MechS32 number;
	MechS32 width;
	MechS32 height;
	MechS32 mode;
	sgl_bool doubleBuffer;

	g_a3dDevice = sgl_create_screen_device(0, p_width - 1, p_height - 1, sgl_device_16bit, TRUE);
	sgl_get_errors(&first, &last);
	if (last) {
		DebugPrintInternal("sgl_create_screen_device last error %d\n", last);
	}

	sgl_get_device(g_a3dDevice, &number, &width, &height, &mode, &doubleBuffer);
	DebugPrintInternal("device: %d (%d,%d), mode=%d, dbl_buf=%d\n", number, width, height, mode, doubleBuffer);
	return g_a3dDevice >= 0;
}

// Creates a viewport of p_width by p_height at p_x, p_y, its camera rectangle square, and returns
// the rectangle SGL gave it.
// FUNCTION: MW2POWERVR 0x1005e970
MechS32 FUN_1005e970(
	MechS32 p_x,
	MechS32 p_y,
	MechS32 p_width,
	MechS32 p_height,
	MechS32* p_left,
	MechS32* p_top,
	MechS32* p_right,
	MechS32* p_bottom
)
{
	MechS32 viewport;
	MechS32 first;
	MechS32 last;
	MechS32 left;
	MechS32 top;
	MechS32 right;
	MechS32 bottom;
	MechFloat camLeft;
	MechFloat camTop;
	MechFloat camRight;
	MechFloat camBottom;
	MechS32 width;
	MechS32 height;

	viewport = sgl_create_viewport(
		g_a3dDevice,
		p_x,
		p_y,
		p_x + p_width + 1,
		p_y + p_height - 1,
		(MechFloat) p_x,
		(MechFloat) p_y,
		(MechFloat) (p_x + p_width - 1),
		(MechFloat) (p_y + p_height - 1)
	);
	sgl_get_errors(&first, &last);
	if (last) {
		DebugPrintInternal("sgl_create_viewport last error %d\n", last);
	}

	sgl_get_viewport(viewport, &left, &top, &right, &bottom, &camLeft, &camTop, &camRight, &camBottom);
	width = right - left + 1;
	height = bottom - top + 1;
	if (height < width) {
		camLeft = (MechFloat) (left + (width - height) / 2);
		camTop = (MechFloat) top;
		camRight = (MechFloat) (left + width + (height - width) / 2 - 1);
		camBottom = (MechFloat) (top + height - 1);
	}
	else {
		camLeft = (MechFloat) left;
		camTop = (MechFloat) top;
		camRight = (MechFloat) (left + width - 1);
		camBottom = (MechFloat) (top + height - 1);
	}

	sgl_set_viewport(viewport, left, top, right, bottom, camLeft, camTop, camRight, camBottom);
	sgl_get_errors(&first, &last);
	if (last) {
		DebugPrintInternal("sgl_create_viewport last error %d\n", last);
	}

	sgl_get_viewport(viewport, &left, &top, &right, &bottom, &camLeft, &camTop, &camRight, &camBottom);
	*p_left = left;
	*p_top = top;
	*p_right = right;
	*p_bottom = bottom;
	FUN_1005e820();

	return viewport;
}

// Creates a camera in the list p_list, on a transform of its own, with the background p_background,
// and the near and far distances p_near and p_far (none for 0).
// FUNCTION: MW2POWERVR 0x1005eba0
MechS32 FUN_1005eba0(MechS32 p_list, MechFloat* p_background, MechFloat p_near, MechFloat p_far, MechS32* p_transform)
{
	MechS32 transform;
	MechS32 camera;

	if (p_list < 0) {
		return -1;
	}

	sgl_modify_list(p_list, FALSE);
	FUN_1005e820();
	sgl_create_list(FALSE, TRUE, FALSE);
	transform = sgl_create_transform(TRUE);
	camera = sgl_create_camera(1.3333f, p_near * A3D_SCALE, p_far == 0.0f ? 0.0f : 1.0f / (p_far * A3D_SCALE));
	FUN_1005e820();
	if (camera < 0) {
		sgl_delete_list(p_list);
		return -1;
	}

	sgl_set_background_colour(camera, p_background);
	sgl_to_parent();
	FUN_1005e820();
	if (p_transform) {
		*p_transform = transform;
	}

	return camera;
}

// Creates the ground in the list p_list: a plane at the height p_height, its texture (the material
// p_material) repeating every p_tile of p_size.
// FUNCTION: MW2POWERVR 0x1005ec90
void FUN_1005ec90(MechS32 p_list, MechS32 p_material, MechFloat p_height, MechFloat p_size, MechFloat p_tile)
{
	sgl_2d_vec uv1;
	sgl_2d_vec uv2;
	sgl_2d_vec uv3;
	sgl_vector point1;
	sgl_vector point2;
	sgl_vector point3;
	MechFloat height;
	MechFloat size;

	sgl_modify_list(p_list, FALSE);
	if (p_material < 0) {
		return;
	}

	sgl_create_list(FALSE, TRUE, FALSE);
	height = p_height * A3D_SCALE;
	size = p_size / p_tile * A3D_SCALE;
	point1[0] = 0.0f;
	point1[1] = height;
	point1[2] = 0.0f;
	point2[0] = size;
	point2[1] = height;
	point2[2] = 0.0f;
	point3[0] = 0.0f;
	point3[1] = height;
	point3[2] = size;
	uv1[0] = 0.0f;
	uv1[1] = 0.0f;
	uv2[0] = 1.0f;
	uv2[1] = 0.0f;
	uv3[0] = 0.0f;
	uv3[1] = 1.0f;

	g_a3dGroundConvex = sgl_create_convex(TRUE);
	if (p_material >= 0) {
		sgl_use_material_instance(p_material, TRUE);
	}
	FUN_1005e820();
	sgl_add_plane(point1, point2, point3, FALSE, NULL, NULL, NULL, uv1, uv2, uv3);
	FUN_1005e820();
	sgl_to_parent();
}

// Creates the sky in the list p_list: a plane at the height p_height, its texture (the material
// p_material) repeating every p_tile of p_size, and under it, at p_hazeHeight, a translucent white
// plane that the fog shows.
// FUNCTION: MW2POWERVR 0x1005ed90
void FUN_1005ed90(
	MechS32 p_list,
	MechS32 p_material,
	MechFloat p_height,
	MechFloat p_size,
	MechFloat p_tile,
	MechFloat p_hazeHeight,
	MechFloat p_fogDensity
)
{
	sgl_2d_vec uv1;
	sgl_2d_vec uv2;
	sgl_2d_vec uv3;
	sgl_vector point1;
	sgl_vector point2;
	sgl_vector point3;
	MechFloat height;
	MechFloat size;

	height = p_height * A3D_SCALE;
	size = p_size / p_tile * A3D_SCALE;
	point1[0] = 0.0f;
	point1[1] = height;
	point1[2] = size;
	point2[0] = size;
	point2[1] = height;
	point2[2] = 0.0f;
	point3[0] = 0.0f;
	point3[1] = height;
	point3[2] = 0.0f;
	uv1[0] = 0.0f;
	uv1[1] = 1.0f;
	uv2[0] = 1.0f;
	uv2[1] = 0.0f;
	uv3[0] = 0.0f;
	uv3[1] = 0.0f;

	sgl_modify_list(p_list, FALSE);
	if (p_material >= 0) {
		g_a3dSkyList = sgl_create_list(TRUE, TRUE, FALSE);
		g_a3dSkyFogList = sgl_create_list(TRUE, FALSE, FALSE);
		sgl_qual_fog(FALSE);
		sgl_to_parent();
		g_a3dSkyConvex = sgl_create_convex(TRUE);
		sgl_use_material_instance(p_material, TRUE);
		FUN_1005e820();
		sgl_add_plane(point1, point2, point3, FALSE, NULL, NULL, NULL, uv1, uv2, uv3);
		FUN_1005e820();

		g_a3dHazeList = FUN_1005f200(g_a3dSkyList);
		sgl_qual_fog(TRUE);
		sgl_new_translucent();
		if (g_a3dWhiteTexture == -1) {
			memset(g_a3dWhiteTexels, 0xff, sizeof(g_a3dWhiteTexels));
			g_a3dWhiteTexture =
				sgl_create_texture(sgl_map_16bit, sgl_map_32x32, sgl_mipmap_generate_none, FALSE, &g_a3dWhiteMap, NULL);
			FUN_1005e820();
		}

		g_a3dHazeMaterial = sgl_create_material(TRUE, TRUE);
		sgl_set_texture_map(g_a3dWhiteTexture, FALSE, FALSE);
		sgl_set_opacity(0.4f);
		height = p_hazeHeight * A3D_SCALE;
		point1[1] = height;
		point2[1] = height;
		point3[1] = height;
		sgl_add_plane(point1, point2, point3, FALSE, NULL, NULL, NULL, uv1, uv2, uv3);
		FUN_1005e820();
	}
	else {
		g_a3dSkyList = -1;
	}

	FUN_1005ef90(FALSE);
}

// Shows the haze plane (p_fog), with the fog off for the sky, or hides it.
// FUNCTION: MW2POWERVR 0x1005ef90
void FUN_1005ef90(MechS32 p_fog)
{
	if (g_a3dSkyList == -1 || g_a3dHazeList == -1) {
		return;
	}

	if (p_fog) {
		sgl_modify_list(g_a3dSkyFogList, TRUE);
		sgl_qual_fog(FALSE);
		FUN_1005f450(g_a3dHazeList);
	}
	else {
		FUN_1005f3f0(g_a3dHazeList);
	}
}

// Moves the sky's plane: FUN_1005ed90's, its texture scrolled by p_scroll.
// FUNCTION: MW2POWERVR 0x1005efe0
void FUN_1005efe0(MechFloat p_height, MechFloat p_size, MechFloat p_tile, MechFloat p_scroll)
{
	sgl_2d_vec uv1;
	sgl_2d_vec uv2;
	sgl_2d_vec uv3;
	sgl_vector point1;
	sgl_vector point2;
	sgl_vector point3;
	MechFloat height;
	MechFloat size;

	height = p_height * A3D_SCALE;
	size = p_size / p_tile * A3D_SCALE;
	point1[0] = 0.0f;
	point1[1] = height;
	point1[2] = size;
	point2[0] = size;
	point2[1] = height;
	point2[2] = 0.0f;
	point3[0] = 0.0f;
	point3[1] = height;
	point3[2] = 0.0f;
	uv1[0] = p_scroll;
	uv1[1] = p_scroll + 1.0f;
	uv2[0] = p_scroll + 1.0f;
	uv2[1] = p_scroll;
	uv3[0] = p_scroll;
	uv3[1] = p_scroll;

	sgl_modify_convex(g_a3dSkyConvex, FALSE);
	sgl_set_plane(0, point1, point2, point3, FALSE, NULL, NULL, NULL, uv1, uv2, uv3);
	FUN_1005e820();
}

// Moves the ground's plane: to the height p_height, its texture repeating every p_tile of p_size.
// FUNCTION: MW2POWERVR 0x1005f0b0
void FUN_1005f0b0(MechFloat p_height, MechFloat p_size, MechFloat p_tile)
{
	sgl_2d_vec uv1;
	sgl_2d_vec uv2;
	sgl_2d_vec uv3;
	sgl_vector point1;
	sgl_vector point2;
	sgl_vector point3;
	MechFloat height;
	MechFloat size;

	height = p_height * A3D_SCALE;
	size = p_size / p_tile * A3D_SCALE;
	point1[0] = 0.0f;
	point1[1] = height;
	point1[2] = size;
	point2[0] = size;
	point2[1] = height;
	point2[2] = 0.0f;
	point3[0] = 0.0f;
	point3[1] = height;
	point3[2] = 0.0f;
	uv1[0] = 0.0f;
	uv1[1] = 1.0f;
	uv2[0] = 1.0f;
	uv2[1] = 0.0f;
	uv3[0] = 0.0f;
	uv3[1] = 0.0f;

	sgl_modify_convex(g_a3dGroundConvex, FALSE);
	sgl_set_plane(0, point1, point2, point3, FALSE, NULL, NULL, NULL, uv1, uv2, uv3);
	FUN_1005e820();
}

// Closes SGL: the sky, the haze's texture and the scene, DirectDraw's cooperative level back to
// normal, and the device.
// FUNCTION: MW2POWERVR 0x1005f180
void FUN_1005f180(void)
{
	if (!g_a3dInitialized) {
		return;
	}

	if (g_a3dSkyList > 0) {
		sgl_delete_list(g_a3dSkyList);
	}
	g_a3dSkyList = -1;
	if (g_a3dWhiteTexture > 0) {
		sgl_delete_texture(g_a3dWhiteTexture);
	}
	g_a3dWhiteTexture = -1;

	sgl_modify_list(-1, TRUE);
	if (g_a3dDirectDraw) {
		IDirectDraw_SetCooperativeLevel(g_a3dDirectDraw, g_a3dWindow, DDSCL_NORMAL);
	}
	sgl_delete_device(g_a3dDevice);
	g_a3dInitialized = FALSE;
}

// Creates a list in p_parent, or a separate one when there is none.
// FUNCTION: MW2POWERVR 0x1005f200
MechS32 FUN_1005f200(MechS32 p_parent)
{
	MechS32 first = 0;
	MechS32 last = 0;
	MechS32 list;

	if (!g_a3dInitialized) {
		return -1;
	}

	if (p_parent > 0) {
		sgl_modify_list(p_parent, FALSE);
		list = sgl_create_list(TRUE, TRUE, FALSE);
	}
	else {
		list = sgl_create_list(TRUE, TRUE, TRUE);
	}

	sgl_get_errors(&first, &last);
	if (last) {
		DebugPrintInternal("sgl_create_list last error %d\n", last);
	}

	return list;
}

// Deletes the list p_list.
// FUNCTION: MW2POWERVR 0x1005f280
void FUN_1005f280(MechS32 p_list)
{
	if (g_a3dInitialized && p_list > 0) {
		sgl_delete_list(p_list);
	}
}

// Empties the list p_list.
// FUNCTION: MW2POWERVR 0x1005f2a0
void FUN_1005f2a0(MechS32 p_list)
{
	if (g_a3dInitialized && p_list > 0) {
		sgl_modify_list(p_list, TRUE);
	}
}

// Adds an instance of the list p_instance to the list p_list.
// FUNCTION: MW2POWERVR 0x1005f2c0
void FUN_1005f2c0(MechS32 p_list, MechS32 p_instance)
{
	MechS32 first;
	MechS32 last;

	if (g_a3dInitialized && p_list > 0 && p_instance > 0) {
		sgl_modify_list(p_list, FALSE);
		sgl_use_instance(p_instance);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("sgl_use_instance last error %d\n", last);
		}
	}
}

// Attaches the list p_list to p_parent, or to the root when there is none.
// FUNCTION: MW2POWERVR 0x1005f320
void FUN_1005f320(MechS32 p_list, MechS32 p_parent)
{
	MechS32 first = 0;
	MechS32 last = 0;

	if (g_a3dInitialized && p_list > 0) {
		if (p_parent <= 0) {
			sgl_modify_list(-1, FALSE);
		}
		else {
			sgl_modify_list(p_parent, FALSE);
		}
		FUN_1005e820();
		sgl_attach_list(p_list);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("sgl_attach_list last error %d\n", last);
		}
	}
}

// Detaches the list p_list from its parent.
// FUNCTION: MW2POWERVR 0x1005f390
void FUN_1005f390(MechS32 p_list)
{
	MechS32 first = 0;
	MechS32 last = 0;

	if (g_a3dInitialized && p_list > 0) {
		sgl_detach_list(p_list);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("sgl_detach_list last error %d\n", last);
		}
	}
}

// Hides the list p_list.
// FUNCTION: MW2POWERVR 0x1005f3f0
void FUN_1005f3f0(MechS32 p_list)
{
	MechS32 first = 0;
	MechS32 last = 0;

	if (g_a3dInitialized && p_list > 0) {
		sgl_set_ignore_list(p_list, TRUE);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("sgl_set_ignore_list (hide) last error %d\n", last);
		}
	}
}

// Shows the list p_list.
// FUNCTION: MW2POWERVR 0x1005f450
void FUN_1005f450(MechS32 p_list)
{
	MechS32 first = 0;
	MechS32 last = 0;

	if (g_a3dInitialized && p_list > 0) {
		sgl_set_ignore_list(p_list, FALSE);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("sgl_set_ignore_list (unhide) last error %d\n", last);
		}
	}
}

// Creates a cached texture of the pixels p_map, which the texture callback knows by p_id.
// FUNCTION: MW2POWERVR 0x1005f4b0
MechS32 FUN_1005f4b0(MechU32 p_id, sgl_intermediate_map* p_map)
{
	MechS32 first;
	MechS32 last;
	MechS32 size;
	MechS32 texture;

	if (p_map) {
		size = sgl_texture_size(p_map);
		if (size > 0) {
			p_map->pixels = p_map + 1;
			texture = sgl_create_cached_texture(p_id);
			if (texture < 0) {
				texture = -1;
			}
			sgl_get_errors(&first, &last);
			if (last) {
				DebugPrintInternal("sgl_create_cached_texture last error %d\n", last);
			}

			return texture;
		}

		DebugPrintInternal("sgl_texture_size() error: %d \n", size);
		DebugPrintInternal("type %c%c%d%d \n", p_map->id[0], p_map->id[1], p_map->id[2], p_map->id[3]);
	}

	return -1;
}

// Deletes the texture p_texture.
// FUNCTION: MW2POWERVR 0x1005f560
void FUN_1005f560(MechS32 p_texture)
{
	if (p_texture >= 0) {
		sgl_delete_texture(p_texture);
	}
}

// Creates a material.
// FUNCTION: MW2POWERVR 0x1005f570
MechS32 FUN_1005f570(void)
{
	MechS32 first;
	MechS32 last;
	MechS32 material;

	material = sgl_create_material(TRUE, FALSE);
	sgl_get_errors(&first, &last);
	if (last) {
		DebugPrintInternal("sgl_create_material last error %d\n", last);
	}

	return material;
}

// Starts a mesh in the list p_list, its faces drawn from both sides.
// FUNCTION: MW2POWERVR 0x1005f5c0
void FUN_1005f5c0(MechS32 p_list)
{
	if (g_a3dInitialized && p_list > 0) {
		sgl_modify_list(p_list, FALSE);
		FUN_1005e820();
		sgl_create_mesh(FALSE);
		FUN_1005e820();
		sgl_set_cull_mode(sgl_cull_clockwise);
		FUN_1005e820();
	}
}

// Adds a vertex to the mesh, with a normal and a texture coordinate.
// FUNCTION: MW2POWERVR 0x1005f600
void FUN_1005f600(
	MechFloat p_x,
	MechFloat p_y,
	MechFloat p_z,
	MechFloat p_normalX,
	MechFloat p_normalY,
	MechFloat p_normalZ,
	MechFloat p_u,
	MechFloat p_v
)
{
	sgl_2d_vec uv;
	sgl_vector normal;

	if (g_a3dInitialized) {
		g_a3dVertex[0] = p_x * A3D_SCALE;
		g_a3dVertex[1] = p_y * A3D_SCALE;
		g_a3dVertex[2] = p_z * A3D_SCALE;
		normal[0] = -p_normalX;
		normal[1] = -p_normalY;
		normal[2] = -p_normalZ;
		uv[0] = p_u;
		uv[1] = p_v;
		sgl_add_vertices(1, &g_a3dVertex, &normal, &uv);
		FUN_1005e820();
	}
}

// Adds a vertex to the mesh, with a texture coordinate.
// FUNCTION: MW2POWERVR 0x1005f6a0
void FUN_1005f6a0(MechFloat p_x, MechFloat p_y, MechFloat p_z, MechFloat p_u, MechFloat p_v)
{
	sgl_2d_vec uv;

	if (g_a3dInitialized) {
		g_a3dVertex[0] = p_x * A3D_SCALE;
		g_a3dVertex[1] = p_y * A3D_SCALE;
		g_a3dVertex[2] = p_z * A3D_SCALE;
		uv[0] = p_u;
		uv[1] = p_v;
		sgl_add_vertices(1, &g_a3dVertex, NULL, &uv);
		FUN_1005e820();
	}
}

// Adds a vertex to the mesh, with a normal.
// FUNCTION: MW2POWERVR 0x1005f710
void FUN_1005f710(
	MechFloat p_x,
	MechFloat p_y,
	MechFloat p_z,
	MechFloat p_normalX,
	MechFloat p_normalY,
	MechFloat p_normalZ
)
{
	sgl_vector normal;

	if (g_a3dInitialized) {
		g_a3dVertex[0] = p_x * A3D_SCALE;
		g_a3dVertex[1] = p_y * A3D_SCALE;
		g_a3dVertex[2] = p_z * A3D_SCALE;
		normal[0] = -p_normalX;
		normal[1] = -p_normalY;
		normal[2] = -p_normalZ;
		sgl_add_vertices(1, &g_a3dVertex, &normal, NULL);
		FUN_1005e820();
	}
}

// Adds a vertex to the mesh.
// FUNCTION: MW2POWERVR 0x1005f790
void FUN_1005f790(MechFloat p_x, MechFloat p_y, MechFloat p_z)
{
	if (g_a3dInitialized) {
		g_a3dVertex[0] = p_x * A3D_SCALE;
		g_a3dVertex[1] = p_y * A3D_SCALE;
		g_a3dVertex[2] = p_z * A3D_SCALE;
		sgl_add_vertices(1, &g_a3dVertex, NULL, NULL);
		FUN_1005e820();
	}
}

// Adds the face of the p_count vertices p_ids to the mesh, as a fan of faces of up to four (SGL's
// limit): each takes the first vertex and the last one of the one before. A face SGL refuses is
// deleted again.
// FUNCTION: MW2POWERVR 0x1005f7f0
void FUN_1005f7f0(MechS32 p_count, MechS32* p_ids)
{
	MechS32 first;
	MechS32 last;
	MechS32 count;
	MechS32 i;
	MechS32 j;

	count = p_count >= 4 ? 4 : p_count;
	while (count) {
		sgl_add_face(count, p_ids);
		g_a3dFaceCount++;
		sgl_get_errors(&first, &last);
		if (last) {
			g_a3dFaceErrors++;
			if (last == c_sglErrorFace) {
				DebugPrintInternal("add face last error=%d, deleting\n", last);
				sgl_delete_face(sgl_num_faces() - 1);
			}
		}

		if (p_count <= count) {
			count = 0;
		}
		else {
			j = 1;
			for (i = count - 1; i < p_count; i++) {
				p_ids[j++] = p_ids[i];
			}
			p_count = j;
			count = p_count >= 4 ? 4 : p_count;
		}
	}
}

// Adds a textured face, in the material p_material.
// FUNCTION: MW2POWERVR 0x1005f8c0
void FUN_1005f8c0(MechS32 p_count, MechS32* p_ids, MechS32 p_material)
{
	MechS32 first;
	MechS32 last;

	if (g_a3dInitialized && p_count > 2) {
		sgl_use_material_instance(p_material, TRUE);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("textured poly material last error %d\n", last);
		}
		FUN_1005f7f0(p_count, p_ids);
	}
}

// Adds a Gouraud-shaded face, lit in the color p_red, p_green, p_blue.
// FUNCTION: MW2POWERVR 0x1005f920
void FUN_1005f920(MechS32 p_count, MechS32* p_ids, MechFloat p_red, MechFloat p_green, MechFloat p_blue)
{
	MechS32 first;
	MechS32 last;
	sgl_colour colour;

	if (g_a3dInitialized && p_count > 2) {
		sgl_create_material(FALSE, TRUE);
		colour[0] = p_red;
		colour[1] = p_green;
		colour[2] = p_blue;
		sgl_set_ambient(colour);
		sgl_set_diffuse(colour);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("gouraud poly material last error %d\n", last);
		}
		FUN_1005f7f0(p_count, p_ids);
	}
}

// Adds a flat face of the color p_red, p_green, p_blue, which glows it rather than lights it.
// FUNCTION: MW2POWERVR 0x1005f9b0
void FUN_1005f9b0(MechS32 p_count, MechS32* p_ids, MechFloat p_red, MechFloat p_green, MechFloat p_blue)
{
	MechS32 first;
	MechS32 last;
	sgl_colour colour;

	if (g_a3dInitialized && p_count > 2) {
		sgl_create_material(FALSE, TRUE);
		colour[0] = p_red;
		colour[1] = p_green;
		colour[2] = p_blue;
		sgl_set_ambient(g_a3dBlack);
		sgl_set_diffuse(g_a3dBlack);
		sgl_set_glow(colour);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("flat poly material last error %d\n", last);
		}
		FUN_1005f7f0(p_count, p_ids);
	}
}

// Makes the models p_models (three, the last -2 for none) the detail levels of an object in the
// list p_list, inside the box p_x0..p_z1, changing at the sizes p_changePoints.
// FUNCTION: MW2POWERVR 0x1005fa50
void FUN_1005fa50(
	MechS32 p_list,
	MechS32* p_models,
	MechFloat p_x0,
	MechFloat p_y0,
	MechFloat p_z0,
	MechFloat p_x1,
	MechFloat p_y1,
	MechFloat p_z1,
	MechS32* p_changePoints
)
{
	MechS32 first = 0;
	MechS32 last = 0;
	sgl_vector corner1;
	sgl_vector corner2;

	if (g_a3dInitialized && p_list >= 0) {
		corner1[0] = p_x0 * A3D_SCALE;
		corner1[1] = p_y0 * A3D_SCALE;
		corner1[2] = p_z0 * A3D_SCALE;
		corner2[0] = p_x1 * A3D_SCALE;
		corner2[1] = p_y1 * A3D_SCALE;
		corner2[2] = p_z1 * A3D_SCALE;
		sgl_modify_list(p_list, FALSE);
		sgl_create_detail_levels(FALSE, corner1, corner2, p_models, p_changePoints);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("sgl_create_detail_levels last error %d\n", last);
		}
	}
}

// Creates a transform in the list p_list.
// FUNCTION: MW2POWERVR 0x1005fb30
MechS32 FUN_1005fb30(MechS32 p_list)
{
	if (g_a3dInitialized && p_list > 0) {
		sgl_modify_list(p_list, FALSE);
		return sgl_create_transform(TRUE);
	}

	return -1;
}

// Translates the transform p_transform by p_x, p_y, p_z, cleared first (p_clear).
// FUNCTION: MW2POWERVR 0x1005fb60
void FUN_1005fb60(MechS32 p_transform, MechS32 p_clear, MechFloat p_x, MechFloat p_y, MechFloat p_z)
{
	if (g_a3dInitialized && p_transform > 0) {
		sgl_modify_transform(p_transform, p_clear);
		sgl_translate(p_x * A3D_SCALE, p_y * A3D_SCALE, p_z * A3D_SCALE);
		FUN_1005e820();
	}
}

// Rotates the transform p_transform by the angles p_x, p_y, p_z (degrees) in the order p_order
// (c_a3dRotate...), cleared first (p_clear).
// FUNCTION: MW2POWERVR 0x1005fbc0
void FUN_1005fbc0(MechS32 p_transform, MechS32 p_order, MechFloat p_x, MechFloat p_y, MechFloat p_z, MechS32 p_clear)
{
	if (!g_a3dInitialized || p_transform <= 0) {
		return;
	}

	sgl_modify_transform(p_transform, p_clear);
	switch (p_order) {
	case c_a3dRotateYXZ:
		sgl_rotate(g_a3dAxisY, p_y * A3D_DEGREES);
		sgl_rotate(g_a3dAxisX, p_x * A3D_DEGREES);
		sgl_rotate(g_a3dAxisZ, p_z * A3D_DEGREES);
		break;
	case c_a3dRotateXYZ:
		sgl_rotate(g_a3dAxisX, p_x * A3D_DEGREES);
		sgl_rotate(g_a3dAxisY, p_y * A3D_DEGREES);
		sgl_rotate(g_a3dAxisZ, p_z * A3D_DEGREES);
		break;
	case c_a3dRotateXZY:
		sgl_rotate(g_a3dAxisX, p_x * A3D_DEGREES);
		sgl_rotate(g_a3dAxisZ, p_z * A3D_DEGREES);
		sgl_rotate(g_a3dAxisY, p_y * A3D_DEGREES);
		break;
	case c_a3dRotateZXY:
		sgl_rotate(g_a3dAxisZ, p_z * A3D_DEGREES);
		sgl_rotate(g_a3dAxisX, p_x * A3D_DEGREES);
		sgl_rotate(g_a3dAxisY, p_y * A3D_DEGREES);
		break;
	case c_a3dRotateZYX:
		sgl_rotate(g_a3dAxisZ, p_z * A3D_DEGREES);
		sgl_rotate(g_a3dAxisY, p_y * A3D_DEGREES);
		sgl_rotate(g_a3dAxisX, p_x * A3D_DEGREES);
		break;
	case c_a3dRotateYZX:
		sgl_rotate(g_a3dAxisY, p_y * A3D_DEGREES);
		sgl_rotate(g_a3dAxisZ, p_z * A3D_DEGREES);
		sgl_rotate(g_a3dAxisX, p_x * A3D_DEGREES);
		break;
	}

	FUN_1005e820();
}

// Creates a white parallel light in the list p_list, shining along p_x, p_y, p_z.
// FUNCTION: MW2POWERVR 0x1005fe60
MechS32 FUN_1005fe60(MechS32 p_list, MechFloat p_x, MechFloat p_y, MechFloat p_z, MechFloat p_unk0x10)
{
	MechS32 first;
	MechS32 last;
	MechS32 light;

	if (g_a3dInitialized && p_list >= 0) {
		sgl_modify_list(p_list, FALSE);
		g_a3dVertex[0] = p_x;
		g_a3dVertex[1] = p_y;
		g_a3dVertex[2] = p_z;
		light = sgl_create_parallel_light(TRUE, g_a3dWhite, g_a3dVertex, FALSE, TRUE);
		sgl_get_errors(&first, &last);
		if (last) {
			DebugPrintInternal("sgl_create_parallel_light last error %d\n", last);
		}

		return light;
	}

	return -1;
}

// Creates a grey ambient light of the level p_level in the list p_list.
// FUNCTION: MW2POWERVR 0x1005ff00
MechS32 FUN_1005ff00(MechS32 p_list, MechFloat p_level)
{
	if (g_a3dInitialized && p_list >= 0) {
		sgl_modify_list(p_list, FALSE);
		g_a3dVertex[0] = p_level;
		g_a3dVertex[1] = p_level;
		g_a3dVertex[2] = p_level;
		return sgl_create_ambient_light(TRUE, g_a3dVertex, FALSE);
	}

	return -1;
}

// Sets the camera p_camera's zoom and its near and far distances (none for 0).
// FUNCTION: MW2POWERVR 0x1005ff50
void FUN_1005ff50(MechS32 p_camera, MechFloat p_zoom, MechFloat p_near, MechFloat p_far)
{
	if (p_camera > 0) {
		if (p_far == 0.0f) {
			sgl_set_camera(p_camera, p_zoom * 1.3333f, p_near * A3D_SCALE, 0.0f);
		}
		else {
			sgl_set_camera(p_camera, p_zoom * 1.3333f, p_near * A3D_SCALE, 1.0f / (p_far * A3D_SCALE));
		}
	}
}

// sgl_use_ddraw_mode's callback: keeps the DirectDraw object, and draws the 2D over the frame.
// FUNCTION: MW2POWERVR 0x10060000
MechS32 __cdecl FUN_10060000(CALLBACK_SURFACE_PARAMS* p_frame)
{
	if (!g_a3dDirectDraw) {
		g_a3dDirectDraw = (LPDIRECTDRAW) p_frame->pDDObject;
	}
	if (p_frame->p3DSurfaceMemory) {
		FUN_10007db0(p_frame->p3DSurfaceMemory, p_frame->dwStride);
	}

	return 0;
}
