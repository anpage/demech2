#ifndef POWERVR_A3DSGL_H
#define POWERVR_A3DSGL_H

#include "types.h"

#include <sgl.h>
#include <windows.h>

// The PowerVR edition's layer over SGL (powervr/a3dsgl.c), as its renderer (powervr/a3d.c) uses it.
// What the game uses of it is in accel/a3d.h.

// SGL's errors the renderer handles.
enum SglError {
	c_sglErrorFace = -100,             // sgl_add_face couldn't add the face
	c_sglErrorTextureMemoryFull = -243 // sgl_load_cached_texture: no room left
};

// The orders FUN_1005fbc0 rotates in.
enum RotationOrder {
	c_a3dRotateYXZ = 0,
	c_a3dRotateXYZ = 1,
	c_a3dRotateXZY = 2,
	c_a3dRotateZXY = 4,
	c_a3dRotateZYX = 5,
	c_a3dRotateYZX = 6
};

#ifdef __cplusplus
extern "C"
{
#endif

	extern MechS32 g_a3dInitialized;
	extern sgl_colour g_a3dWhite;
	extern sgl_colour g_a3dBlack;

	MechS32 FUN_1005e880(HWND p_window, MechS32 p_width, MechS32 p_height);
	MechS32 FUN_1005e8c0(MechS32 p_width, MechS32 p_height);
	MechS32 FUN_1005e970(
		MechS32 p_x,
		MechS32 p_y,
		MechS32 p_width,
		MechS32 p_height,
		MechS32* p_left,
		MechS32* p_top,
		MechS32* p_right,
		MechS32* p_bottom
	);
	MechS32 FUN_1005eba0(
		MechS32 p_list,
		MechFloat* p_background,
		MechFloat p_near,
		MechFloat p_far,
		MechS32* p_transform
	);
	void FUN_1005ec90(MechS32 p_list, MechS32 p_material, MechFloat p_height, MechFloat p_size, MechFloat p_tile);
	void FUN_1005ed90(
		MechS32 p_list,
		MechS32 p_material,
		MechFloat p_height,
		MechFloat p_size,
		MechFloat p_tile,
		MechFloat p_hazeHeight,
		MechFloat p_fogDensity
	);
	void FUN_1005ef90(MechS32 p_fog);
	void FUN_1005f180(void);
	void FUN_1005f560(MechS32 p_texture);
	void FUN_1005f5c0(MechS32 p_list);
	void FUN_1005f600(
		MechFloat p_x,
		MechFloat p_y,
		MechFloat p_z,
		MechFloat p_normalX,
		MechFloat p_normalY,
		MechFloat p_normalZ,
		MechFloat p_u,
		MechFloat p_v
	);
	void FUN_1005f6a0(MechFloat p_x, MechFloat p_y, MechFloat p_z, MechFloat p_u, MechFloat p_v);
	void FUN_1005f710(
		MechFloat p_x,
		MechFloat p_y,
		MechFloat p_z,
		MechFloat p_normalX,
		MechFloat p_normalY,
		MechFloat p_normalZ
	);
	void FUN_1005f790(MechFloat p_x, MechFloat p_y, MechFloat p_z);
	void FUN_1005f7f0(MechS32 p_count, MechS32* p_ids);
	void FUN_1005f8c0(MechS32 p_count, MechS32* p_ids, MechS32 p_material);
	void FUN_1005f920(MechS32 p_count, MechS32* p_ids, MechFloat p_red, MechFloat p_green, MechFloat p_blue);
	void FUN_1005f9b0(MechS32 p_count, MechS32* p_ids, MechFloat p_red, MechFloat p_green, MechFloat p_blue);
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
	);
	MechS32 FUN_1005fb30(MechS32 p_list);
	MechS32 FUN_1005fe60(MechS32 p_list, MechFloat p_x, MechFloat p_y, MechFloat p_z, MechFloat p_unk0x10);
	MechS32 FUN_1005ff00(MechS32 p_list, MechFloat p_level);

#ifdef __cplusplus
}
#endif

#endif // POWERVR_A3DSGL_H
