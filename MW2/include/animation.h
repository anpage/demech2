#ifndef ANIMATION_H
#define ANIMATION_H

#include "animframe.h"
#include "projectedvertex.h"
#include "types.h"

#pragma pack(push, 1)

// An animated texture: which frame set it plays, where it is, and how fast.
// SIZE 0x0e (0x16 in the PowerVR edition)
typedef struct Animation {
	MechS16 m_set;      // 0x00 — in g_animFrames
	MechS16 m_frame;    // 0x02
	MechU16 m_delay;    // 0x04 — ticks per frame; 0 stops it
	MechU16 m_mode;     // 0x06 — 0 stopped, 1 looping, 2 playing once
	MechS16 m_flags;    // 0x08 — -2 for a free slot
	MechS32 m_lastTime; // 0x0a
#ifdef MW2_POWERVR
	// The PowerVR edition's animations are 0x16 bytes: the renderer keeps an SGL material for each.
	MechS32 m_material; // 0x0e
	MechS32 m_lit;      // 0x12 — lit by the scene's lights (0: the texture glows)
#endif
} Animation;

#pragma pack(pop)

// The functions and globals of animation.c that other units use.
#ifdef __cplusplus
extern "C"
{
#endif

	extern AnimFrame g_animFrames[0x200][0x20];
	extern MechS32 g_lumaResourceId;
	extern Animation g_animations[0x200];
#ifdef MW2_TILED_SKY
	extern MechU16* g_lumaTables;
#endif
#ifdef MW2_A3D
	extern MechS32 g_unk0x100aa1d0;
#ifdef MW2_S3
	extern MechU8 g_unk0x10184700[3];
#else
	extern MechFloat g_unk0x10184700[3];
#endif
#endif

#ifdef MW2_A3D
	MechS32 DrawAnimatedPolygon(
		MechS32 p_index,
		MechS32 p_count,
		ProjectedVertex** p_points,
		MechS32 p_luma,
		MechS32 p_scale,
		MechS32 p_direct,
		MechS32 p_unk0x18,
		MechS32 p_unk0x1c
	);
#else
MechS32 DrawAnimatedPolygon(
	MechS32 p_index,
	MechS32 p_count,
	MechU32* p_points,
	MechS32 p_luma,
	MechS32 p_scale,
	MechS32 p_direct
);
#endif
	void AdvanceAnimations(void);
	MechS32 AddAnimFrame(MechS32 p_resourceId, MechS32 p_set);
	void PreloadAnimCels(void);
	MechS32 StartAnimation(MechS32 p_index, MechS32 p_set);
	void InitAnimations(void);
	void SetAnimMode(MechS16 p_index, MechS16 p_mode);
	void SetAnimFrame(MechS16 p_index, MechU16 p_frame);
	void SetAnimDelay(MechS16 p_index, MechU16 p_delay);
	// The PowerVR edition's header doesn't declare FUN_10069586, which it doesn't define: it has as
	// many symbols as the others' with its frames' union (animframe.h).
#ifndef MW2_POWERVR
	void FUN_10069586(void);
#endif
	void FlushRenderer(void);
	void FreeAnimations(void);
#ifdef MW2_TILED_SKY
	MechU16* GetAnimFrameTexture(MechS32 p_index, MechS16* p_width, MechS16* p_height);
#endif
#ifdef MW2_A3D
	MechS32 FUN_100519b0(MechS32 p_index, MechFloat* p_red, MechFloat* p_green, MechFloat* p_blue);
	void FUN_10051ba1(MechS32 p_index, MechFloat* p_red, MechFloat* p_green, MechFloat* p_blue);
#ifdef MW2_3DFX
	extern MechS32 g_unk0x1024e634;
	void FUN_1002cfd0(void);
	MechU16* GetAnimFrameTexture(MechS32 p_index, MechS16* p_width, MechS16* p_height);
	MechS32 FUN_10051c07(MechS32 p_index, struct ProjectedVertex** p_points, MechS32 p_count);
	MechS32 FUN_10051ea2(MechS32 p_index, struct ProjectedVertex** p_points, MechS32 p_count);
	void FUN_1002d760(
		struct PANE* p_pane,
		MechU16* p_pixels,
		MechS16 p_width,
		MechS16 p_height,
		MechS32 p_count,
		struct A3DVertex* p_vertices,
		undefined4 p_unk0x18,
		undefined4 p_unk0x1c,
		MechS32 p_unk0x20
	);
#elif defined(MW2_ATI) || defined(MW2_S3) || defined(MW2_POWERVR)
	MechU16* GetAnimFrameTexture(MechS32 p_index, MechS16* p_width, MechS16* p_height);
	MechS32 FUN_10051c07(MechS32 p_index, struct ProjectedVertex** p_points, MechS32 p_count);
	MechS32 FUN_10051ea2(MechS32 p_index, struct ProjectedVertex** p_points, MechS32 p_count);
#else
	MechS32 FUN_10051c07(MechS32 p_index, struct ProjectedVertex** p_points, MechS32 p_count, MechS32 p_unk0x0c);
	struct A3DTexture* GetAnimFrameTexture(MechS32 p_index, MechS16* p_width, MechS16* p_height, MechU32 p_mode);
	MechS32 FUN_10051ea2(
		MechS32 p_index,
		struct ProjectedVertex** p_points,
		MechS32 p_count,
		MechS32 p_unk0x0c,
		MechS32 p_unk0x10
	);
#endif
	void CalcAverageBitmapColors(void);
#endif

#ifdef __cplusplus
}
#endif

#endif // ANIMATION_H
