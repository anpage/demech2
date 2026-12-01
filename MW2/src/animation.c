#include "animation.h"

#include "clock.h"
#include "decomp.h"
#include "loadres.h"
#include "mw2prj.h"
#include "render.h"
#include "resource.h"
#include "texpoly.h"
#include "types.h"
#include "vfx3d.h"
#include "window.h"
#if defined(MW2_ATI) || defined(MW2_S3) || defined(MW2_POWERVR)
#include "bandpoly.h"
#endif
#ifdef MW2_A3D
#include "accel/a3d.h"
#include "accel/texturepoly.h"
#include "eyepoint.h"
#include "fixedfloat.h"
#include "palette.h"
#include "polydraw.h"
#include "prjfile.h"
#include "projectedvertex.h"
#include "simmain.h"
#include "view.h"

#include <math.h>
#include <windows.h>
#endif
#ifdef MW2_POWERVR
#include <sgl.h>
#endif

// Animated textures: up to 0x200 animations, each playing one of 0x200 sets of up to 0x20 CEL
// frames. The frames load on first use; each animation advances with the clock.

#if defined(MW2_POWERVR)
DECOMP_SIZE_ASSERT(AnimFrame, 0x20)
#elif defined(MW2_A3D)
DECOMP_SIZE_ASSERT(AnimFrame, 0x14)
#else
DECOMP_SIZE_ASSERT(AnimFrame, 0x08)
#endif
#ifdef MW2_POWERVR
DECOMP_SIZE_ASSERT(Animation, 0x16)
#else
DECOMP_SIZE_ASSERT(Animation, 0x0e)
#endif

#ifdef MW2_POWERVR
// The counts of the SGL materials (StartAnimation) and textures (AddAnimFrame) the animations made.
// GLOBAL: MW2POWERVR 0x101ad7c4
MechS32 g_unk0x101ad7c4 = 0;

// GLOBAL: MW2POWERVR 0x101ad7c8
MechS32 g_unk0x101ad7c8 = 0;
#endif

// GLOBAL: MW2 0x100ad288
// GLOBAL: MW2GBL 0x1009ef28
// GLOBAL: MW2PREMERCS 0x100b3c70
// GLOBAL: MW2MATROX 0x100aa1b8
// GLOBAL: MW23DFX 0x1024e480
// GLOBAL: MW2ATI 0x10182790
// GLOBAL: MW2S3 0x100650a8
// GLOBAL: MW2POWERVR 0x101ad7cc
MechS32 g_animInitialized = -2;

// GLOBAL: MW2 0x100ad28c
// GLOBAL: MW2GBL 0x1009ef2c
// GLOBAL: MW2PREMERCS 0x100b3c74
// GLOBAL: MW2MATROX 0x100aa1bc
// GLOBAL: MW23DFX 0x1024e484
// GLOBAL: MW2ATI 0x10182794
// GLOBAL: MW2S3 0x100650ac
// GLOBAL: MW2POWERVR 0x101ad7d0
MechS32 g_lumaResourceId = 0;

// GLOBAL: MW2 0x100ad290
// GLOBAL: MW2GBL 0x1009ef30
// GLOBAL: MW2PREMERCS 0x100b3c78
// GLOBAL: MW2MATROX 0x100aa1c0
// GLOBAL: MW23DFX 0x1024e488
// GLOBAL: MW2ATI 0x10182798
// GLOBAL: MW2S3 0x100650b0
// GLOBAL: MW2POWERVR 0x101ad7d4
MechS32 g_currentAnimSet = 0;

// GLOBAL: MW2 0x100ad294
// GLOBAL: MW2GBL 0x1009ef34
// GLOBAL: MW2PREMERCS 0x100b3c7c
// GLOBAL: MW2MATROX 0x100aa1c4
// GLOBAL: MW23DFX 0x1024e48c
// GLOBAL: MW2ATI 0x1018279c
// GLOBAL: MW2S3 0x100650b4
// GLOBAL: MW2POWERVR 0x101ad7d8
MechS32 g_animSetUsed = 0;

// GLOBAL: MW2 0x100ad298
// GLOBAL: MW2GBL 0x1009ef38
// GLOBAL: MW2PREMERCS 0x100b3c80
// GLOBAL: MW2MATROX 0x100aa1c8
// GLOBAL: MW23DFX 0x1024e490
// GLOBAL: MW2ATI 0x101827a0
// GLOBAL: MW2S3 0x100650b8
// GLOBAL: MW2POWERVR 0x101ad7dc
MechS32 g_animSetIsSequence = 0;

// GLOBAL: MW2 0x100ad29c
// GLOBAL: MW2GBL 0x1009ef3c
// GLOBAL: MW2PREMERCS 0x100b3c84
// GLOBAL: MW2MATROX 0x100aa1cc
// GLOBAL: MW2ATI 0x101827a4
// GLOBAL: MW2S3 0x100650bc
// GLOBAL: MW2POWERVR 0x101ad7e0
MechU16* g_lumaTables = NULL;

#ifdef MW2_A3D
// The accelerated editions' tint of the animated textures, for the palettes 0xc, 0x10 and 0x11
// (StartPaletteFade): whether it is on, and its color.
// GLOBAL: MW2MATROX 0x100aa1d0
// GLOBAL: MW23DFX 0x1024e494
// GLOBAL: MW2ATI 0x101827a8
// GLOBAL: MW2S3 0x100650c0
// GLOBAL: MW2POWERVR 0x101ad7e4
MechS32 g_unk0x100aa1d0 = 0;
#endif

// GLOBAL: MW2 0x100ad2a0
// GLOBAL: MW2GBL 0x1009ef40
// GLOBAL: MW2PREMERCS 0x100b3c88
// GLOBAL: MW2MATROX 0x100aa1d8
// GLOBAL: MW23DFX 0x1024e498
// GLOBAL: MW2ATI 0x101827b0
// GLOBAL: MW2S3 0x100650c8
// GLOBAL: MW2POWERVR 0x101ad7e8
MechS32 g_preloadCels[] = {
#ifdef MW2_PRJ_CEL_IDS
	// The Matrox edition's resource file numbers the cels differently.
	598, 599, 600, 601, 602, 603, 604, 605, 606, 607, 608, 609, 610, 611, 612, 613, 614, 615, 616, 617, 618,
	619, 620, 621, 622, 623, 624, 625, 626, 627, 628, 629, 94,  95,  96,  97,  98,  99,  100, 101, 102, 103,
	104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124,
	125, 427, 428, 429, 430, 431, 432, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203,
	204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, -1,
#else
	562, 563, 564, 565, 566, 567, 568, 569, 570, 571, 572, 573, 574, 575, 576, 577, 578, 579, 580, 581, 582,
	583, 584, 585, 586, 587, 588, 589, 590, 591, 592, 593, 88,  89,  90,  91,  92,  93,  94,  95,  96,  97,
	98,  99,  100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118,
	119, 428, 429, 430, 431, 432, 433, 224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237,
	238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255, -1,
#endif
};

#ifdef MW2_3DFX
// The mode the ground's (2) and the sky's (1) polygons are drawn in (FUN_100674c0's p_mode).
// GLOBAL: MW23DFX 0x1024e634
MechS32 g_unk0x1024e634 = 0;
#endif

// GLOBAL: MW2 0x100c7610
// GLOBAL: MW2GBL 0x1013bcc0
// GLOBAL: MW2PREMERCS 0x10159cb0
// GLOBAL: MW2MATROX 0x10184710
// GLOBAL: MW23DFX 0x10160d20
// GLOBAL: MW2ATI 0x10094d10
// GLOBAL: MW2S3 0x100fb610
// GLOBAL: MW2POWERVR 0x1008c230
AnimFrame g_animFrames[0x200][0x20];

// GLOBAL: MW2 0x100e7610
// GLOBAL: MW2GBL 0x1015bcc0
// GLOBAL: MW2PREMERCS 0x10179cb0
// GLOBAL: MW2MATROX 0x10182b00
// GLOBAL: MW23DFX 0x1015f0f0
// GLOBAL: MW2ATI 0x100930e0
// GLOBAL: MW2S3 0x1014b610
// GLOBAL: MW2POWERVR 0x10089620
Animation g_animations[0x200];

#ifdef MW2_A3D
#ifdef MW2_S3
// The S3 edition's is a byte per component, blue first, as its renderer's colors are.
// GLOBAL: MW2S3 0x1014d210
MechU8 g_unk0x10184700[3];
#else
// GLOBAL: MW2MATROX 0x10184700
// GLOBAL: MW23DFX 0x10160cf0
// GLOBAL: MW2ATI 0x10094ce0
// GLOBAL: MW2POWERVR 0x1008c220
MechFloat g_unk0x10184700[3];
#endif
#endif

// GLOBAL: MW2 0x100e9210
// GLOBAL: MW2GBL 0x1015d8c0
// GLOBAL: MW2PREMERCS 0x1017b8b0
// GLOBAL: MW23DFX 0x10160d00
// GLOBAL: MW2ATI 0x10094cf0
// GLOBAL: MW2S3 0x1014d220
WINDOW g_animFrameBuffer;

#ifdef MW2_A3D
// Rotates the texture point (*p_u, *p_v) about the texture's centre by the angle whose cosine and
// sine are p_cos and p_sin.
#ifdef MW2_S3
// The S3 edition's texture coordinates are texels: the centre is half the texture's width p_size.
// FUNCTION: MW2S3 0x1001d9f0
void RotateTexturePoint(MechFloat p_cos, MechFloat p_sin, MechFloat* p_u, MechFloat* p_v, MechFloat p_size)
{
	MechFloat centre;
	MechFloat u;
	MechFloat v;

	centre = p_size * 0.5f;
	u = *p_u - centre;
	v = *p_v - centre;
	*p_u = u * p_cos - v * p_sin + centre;
	*p_v = v * p_cos + u * p_sin + centre;
}
#else
// FUNCTION: MW2MATROX 0x10050d60
// FUNCTION: MW23DFX 0x1002c830
// FUNCTION: MW2ATI 0x1002bcd0
void RotateTexturePoint(MechFloat p_cos, MechFloat p_sin, MechFloat* p_u, MechFloat* p_v)
{
	MechFloat u;
	MechFloat v;

	u = *p_u - 0.5f;
	v = *p_v - 0.5f;
	*p_u = u * p_cos - v * p_sin + 0.5;
	*p_v = v * p_cos + u * p_sin + 0.5;
}
#endif

#endif
// MW2MATROX's (0x10050dbc) is another function: it draws through the Matrox edition's renderer.
// MW23DFX's (0x1002c880) draws through its own renderer, in Glide's texture coordinates, and
// clips the polygon to the pane edges p_unk0x18 selects. MW2ATI's (0x1002bd20), six months older,
// draws through its own renderer too, a vertex at a time, its texture coordinates fractions of the
// texture: the 3Dfx edition's has the same steps in loops of their own, with MW2.MIP and Glide's
// 0-255 coordinates.
// FUNCTION: MW2 0x10068d10
// FUNCTION: MW2GBL 0x1001a8b0
// FUNCTION: MW2PREMERCS 0x100602e0
// FUNCTION: MW2MATROX 0x10050dbc
// FUNCTION: MW23DFX 0x1002c880
// FUNCTION: MW2ATI 0x1002bd20
// FUNCTION: MW2S3 0x1001da40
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
)
#else
MechS32 DrawAnimatedPolygon(
	MechS32 p_index,
	MechS32 p_count,
	MechU32* p_points,
	MechS32 p_luma,
	MechS32 p_scale,
	MechS32 p_direct
)
#endif
{
#if defined(MW2_3DFX)
	Animation* anim;
	MechS16 height;
	MechS16 width;
	MechU32 flags;
	MechS32 rotate;
	MechS32 useLuma;
	MechS32 shade;
	MechFloat offset;
	MechFloat angle;
	MechFloat cosine;
	MechFloat sine;
	A3DVertex color;
	MechFloat uScale;
	MechFloat vScale;
	MechFloat w;
	AnimFrame* frame;
	A3DVertex* vertex;
	ProjectedVertex* point;
	ProjectedVertex** points;
	MechS32 i;
	MechU16* data;

	points = p_points;
	flags = 0;
	rotate = FALSE;
	if (p_unk0x1c) {
		flags = 2;
	}

	if (p_count < 3) {
		return 0;
	}

	if (p_index == 0x8c) {
		rotate = TRUE;
		angle = p_unk0x1c * 0.017453292f;
		offset = p_scale / 100000.0f;
		cosine = cos(angle);
		sine = sin(angle);
		p_unk0x1c = 0;
		p_scale = 0;
		p_index += 0x100;
	}
	else {
		rotate = FALSE;
		if (!p_scale) {
			p_index += 0x100;
		}
	}

	anim = &g_animations[p_index];
	if (anim->m_mode == 0 || anim->m_flags < 0) {
		return 0;
	}

	frame = &g_animFrames[anim->m_set][anim->m_frame];
	if (frame->m_resourceId < 1) {
		return 0;
	}

	frame->m_useCount++;
	// A translucent texture is drawn from MW2.MIP, if it has it.
	data = NULL;
	if (p_unk0x1c) {
		data = (MechU16*) FUN_100669f0(frame->m_resourceId);
	}

	if (!data) {
		data = frame->m_data;
		if (!data) {
			data = LoadCachedResource(g_mw2PrjHandle, frame->m_resourceId, g_resTagCel, 0);
			if (!data) {
				return 0;
			}

			frame->m_data = data;
		}
	}

	width = data[0];
	height = data[1];
	data += 2;
	if (!(anim->m_flags & 4) && p_luma > -1 && p_luma < 15) {
		useLuma = TRUE;
	}
	else {
		useLuma = FALSE;
	}

	if (g_unk0x100aa1d0) {
		flags |= 1;
		shade = FALSE;
		color.m_red = g_unk0x10184700[0];
		color.m_green = g_unk0x10184700[1];
		color.m_blue = g_unk0x10184700[2];
	}
	else if ((p_direct || useLuma) && p_luma != (MechS32) 0x80000000) {
		shade = TRUE;
	}
	else {
		shade = FALSE;
		color.m_red = 255;
		color.m_green = 255;
		color.m_blue = 255;
	}

	vertex = g_a3dVertices;
	if (shade) {
		for (i = 0; i < p_count; i++) {
			point = *p_points++;
			vertex->m_x = point->m_screenX;
			vertex->m_blue = vertex->m_green = vertex->m_red = point->m_light * 255;
			vertex->m_y = point->m_screenY;
			vertex++;
		}
	}
	else {
		for (i = 0; i < p_count; i++) {
			point = *p_points++;
			vertex->m_red = color.m_red;
			vertex->m_green = color.m_green;
			vertex->m_blue = color.m_blue;
			vertex->m_x = point->m_screenX;
			vertex->m_y = point->m_screenY;
			vertex++;
		}
	}

	// Glide's texture coordinates run from 0 to 255 over the texture.
	vertex = g_a3dVertices;
	if (p_direct && !g_renderSettings.m_affineTextures) {
		uScale = 255.0f / width;
		vScale = 255.0f / height;
		for (i = 0; i < p_count; i++) {
			point = *points++;
			w = 2000.0f / point->m_z;
			vertex->m_tmuW = w;
			vertex->m_w = w;
			vertex->m_u = point->m_u * w * uScale;
			vertex->m_v = point->m_v * w * vScale;
			vertex++;
		}
	}
	else if (p_scale) {
		for (i = 0; i < p_count; i++) {
			point = *points++;
			vertex->m_tmuW = 1.0f;
			vertex->m_w = 1.0f;
			vertex->m_u = point->m_u * 255;
			vertex->m_v = point->m_v * 255;
			vertex++;
		}
	}
	else {
		uScale = 255.0f / width;
		vScale = 255.0f / height;
		if (rotate) {
			offset *= 255;
			for (i = 0; i < p_count; i++) {
				point = *points++;
				vertex->m_tmuW = 1.0f;
				vertex->m_u = point->m_u * uScale;
				vertex->m_v = point->m_v * vScale;
				vertex->m_u += offset;
				vertex->m_w = 1.0f;
				RotateTexturePoint(cosine, sine, &vertex->m_u, &vertex->m_v);
				vertex++;
			}
		}
		else {
			for (i = 0; i < p_count; i++) {
				point = *points++;
				vertex->m_tmuW = 1.0f;
				vertex->m_w = 1.0f;
				vertex->m_u = point->m_u * uScale;
				vertex->m_v = point->m_v * vScale;
				vertex++;
			}
		}
	}

	if (p_unk0x18) {
		p_count = FUN_10067b90(p_count, p_unk0x18, 0xd);
		if (p_count < 3) {
			return 0;
		}
	}

	if (p_direct) {
		FUN_1002d760(
			&g_currentPane,
			data,
			width,
			height,
			p_count,
			p_unk0x18 ? g_a3dClipped : g_a3dVertices,
			0,
			0,
			p_unk0x1c
		);
		return 1;
	}

	if (useLuma) {
		flags |= 1;
	}

	g_animFrameBuffer.m_buffer = (undefined*) data;
	g_animFrameBuffer.m_xMax = width - 1;
	g_animFrameBuffer.m_yMax = height - 1;
	A3D_map_polygon(&g_currentPane, p_count, p_unk0x18 ? g_a3dClipped : g_a3dVertices, &g_animFrameBuffer, flags);
	return 1;
#elif defined(MW2_MATROX)
	A3DTexture* texture;
	MechFloat w;
	AnimFrame* frame;
	MechU32 flags;
	undefined4 luma;
	MechFloat offset;
	Animation* anim;
	MechFloat angle;
	MechS32 rotate;
	MechFloat cosine;
	MechS32 i;
	MechS16 height;
	MechS32 useLuma;
	MechFloat sine;
	MechS16 width;
	A3DVertex* vertex;
	ProjectedVertex* point;
	undefined4 data;

	data = 0;
	luma = 0;
	flags = 0;
	rotate = FALSE;
	if (p_unk0x1c) {
		flags = 2;
	}

	if (p_count < 3) {
		return 0;
	}

	if (p_index == 0x8c) {
		rotate = TRUE;
		angle = p_unk0x1c * 0.017453292f;
		offset = p_scale / 100000.0f;
		cosine = cos(angle);
		sine = sin(angle);
		p_unk0x1c = 0;
		p_scale = 0;
		p_index += 0x100;
	}
	else {
		rotate = FALSE;
		if (!p_scale) {
			p_index += 0x100;
		}
	}

	anim = &g_animations[p_index];
	if (anim->m_mode == 0 || anim->m_flags < 0) {
		return 0;
	}

	frame = &g_animFrames[anim->m_set][anim->m_frame];
	if (frame->m_resourceId < 1) {
		return 0;
	}

	frame->m_useCount++;
	texture = A3D_LoadTexture(frame->m_resourceId, 1, 1);
	if (!texture) {
		return 0;
	}

	width = texture->m_width;
	height = texture->m_height;
	if (!(anim->m_flags & 4) && p_luma > -1 && p_luma < 15) {
		useLuma = TRUE;
	}
	else {
		useLuma = FALSE;
	}

	vertex = g_a3dVertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points++;
		vertex->m_x = point->m_screenX;
		vertex->m_y = point->m_screenY;
		if (p_direct && !g_renderSettings.m_affineTextures) {
			w = g_eyepoint->m_projectScaleX / point->m_z;
			vertex->m_z = point->m_z;
			vertex->m_w = w;
			vertex->m_u = w * point->m_u / width;
			vertex->m_v = point->m_v * w / height;
		}
		else if (p_scale) {
			vertex->m_u = point->m_u;
			vertex->m_v = point->m_v;
			vertex->m_w = 1;
		}
		else {
			vertex->m_u = point->m_u / width;
			vertex->m_v = point->m_v / height;
			vertex->m_w = 1;
			if (rotate) {
				vertex->m_u += offset;
				RotateTexturePoint(cosine, sine, &vertex->m_u, &vertex->m_v);
			}
		}

		if (g_unk0x100aa1d0) {
			vertex->m_blue = g_unk0x10184700[2];
			vertex->m_green = g_unk0x10184700[1];
			vertex->m_red = g_unk0x10184700[0];
			flags |= 1;
		}
		else if ((p_direct || useLuma) && p_luma != (MechS32) 0x80000000) {
			vertex->m_blue = point->m_light * 255;
			vertex->m_green = point->m_light * 255;
			vertex->m_red = point->m_light * 255;
		}
		else {
			vertex->m_blue = 255;
			vertex->m_green = 255;
			vertex->m_red = 255;
		}

		vertex++;
	}

	if (p_direct) {
		FUN_100172c0(&g_currentPane, texture, p_count, g_a3dVertices, 0, luma, p_unk0x1c);
	}
	else {
		if (useLuma) {
			flags |= 1;
		}

		A3D_map_polygon(&g_currentPane, p_count, g_a3dVertices, texture, flags);
	}

	return 1;
#elif defined(MW2_S3)
	// The S3 edition's texture coordinates are texels (its toolkit's), its vertices placed at the
	// pane's origin: the polygon's coordinates are moved by whole textures towards 0 along the axes
	// p_unk0x18 selects (0x50 u, 0xa0 v), and a direct polygon's w is its point's depth.
	Animation* anim;
	AnimFrame* frame;
	MechU16* data;
	MechS16 width;
	MechS16 height;
	MechU32 flags;
	MechFloat minV;
	MechFloat minU;
	MechS32 i;
	MechS32 useLuma;
	MechS32 rotate;
	MechFloat offset;
	MechFloat sine;
	MechFloat cosine;
	MechFloat angle;
	ProjectedVertex* point;
	A3DVertex* vertex;

	flags = 0;
	if (p_unk0x1c) {
		flags = 2;
	}

	if (p_count < 3) {
		return 0;
	}

	if (p_index == 0x8c) {
		rotate = TRUE;
		angle = p_unk0x1c * 0.017453292f;
		offset = p_scale * 0.00001f;
		cosine = cos(angle);
		sine = sin(angle);
		p_unk0x1c = 0;
		p_scale = 0;
		p_index += 0x100;
		flags = 0;
	}
	else {
		rotate = FALSE;
		if (!p_scale) {
			p_index += 0x100;
		}
	}

	anim = &g_animations[p_index];
	if (anim->m_mode == 0 || anim->m_flags < 0) {
		return 0;
	}

	frame = &g_animFrames[anim->m_set][anim->m_frame];
	if (frame->m_resourceId < 1) {
		return 0;
	}

	frame->m_useCount++;
	data = frame->m_data;
	if (!data) {
		data = LoadCachedResource(g_mw2PrjHandle, frame->m_resourceId, g_resTagCel, 0);
		if (!data) {
			return 0;
		}

		frame->m_data = data;
	}

	width = data[0];
	height = data[1];
	data += 2;
	if (!(anim->m_flags & 4) && p_luma > -1 && p_luma < 15) {
		useLuma = TRUE;
	}
	else {
		useLuma = FALSE;
	}

	vertex = g_a3dVertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points++;
		vertex->m_x = point->m_screenX + g_currentPane.m_x0;
		vertex->m_y = point->m_screenY + g_currentPane.m_y0;
		if (p_direct && !g_renderSettings.m_affineTextures) {
			vertex->m_w = point->m_z;
			vertex->m_u = point->m_u;
			vertex->m_v = point->m_v;
		}
		else if (p_scale) {
			vertex->m_w = 1.0f;
			vertex->m_u = width * point->m_u;
			vertex->m_v = height * point->m_v;
		}
		else {
			vertex->m_u = point->m_u;
			vertex->m_v = point->m_v;
			vertex->m_w = 1.0f;
			if (rotate) {
				vertex->m_u += offset * width;
				RotateTexturePoint(cosine, sine, &vertex->m_u, &vertex->m_v, width);
			}
		}

		if (!p_scale) {
			if (i == 0) {
				minU = vertex->m_u;
				minV = vertex->m_v;
			}
			else {
				minU = min(minU, vertex->m_u);
				minV = min(minV, vertex->m_v);
			}
		}

		if (g_unk0x100aa1d0) {
			flags |= 1;
			vertex->m_blue = g_unk0x10184700[0];
			vertex->m_green = g_unk0x10184700[1];
			vertex->m_red = g_unk0x10184700[2];
		}
		else if ((p_direct || useLuma) && p_luma != (MechS32) 0x80000000) {
			vertex->m_red = vertex->m_green = vertex->m_blue = point->m_light * 255.0f;
		}
		else {
			vertex->m_blue = 0xff;
			vertex->m_green = 0xff;
			vertex->m_red = 0xff;
		}

		vertex++;
	}

	minU = (MechFloat) floor(minU / width) * width;
	minV = (MechFloat) floor(minV / height) * height;
	vertex = g_a3dVertices;
	if ((p_unk0x18 & 0x50) && (p_unk0x18 & 0xa0)) {
		for (i = p_count; i--; vertex++) {
			vertex->m_u -= minU;
			vertex->m_v -= minV;
		}
	}
	else if (!(p_unk0x18 & 0x50)) {
		if (p_unk0x18 & 0xa0) {
			for (i = p_count; i--; vertex++) {
				vertex->m_v -= minV;
			}
		}
	}
	else {
		for (i = p_count; i--; vertex++) {
			vertex->m_u -= minU;
		}
	}

	if ((p_unk0x18 & 1) | 0xe) {
		p_count = FUN_10067b90(p_count, p_unk0x18, 0xd);
		if (p_count < 3) {
			return 0;
		}
	}

	if (p_direct) {
		FUN_1002a480(
			&g_currentPane,
			data,
			width,
			height,
			p_count,
			p_unk0x18 ? g_a3dClipped : g_a3dVertices,
			0,
			0,
			p_unk0x1c
		);
		return 1;
	}

	if (useLuma) {
		flags |= 1;
	}

	g_animFrameBuffer.m_buffer = (undefined*) data;
	g_animFrameBuffer.m_xMax = width - 1;
	g_animFrameBuffer.m_yMax = height - 1;
	A3D_map_polygon(&g_currentPane, p_count, p_unk0x18 ? g_a3dClipped : g_a3dVertices, &g_animFrameBuffer, flags);
	return 1;
#elif defined(MW2_ATI) || defined(MW2_POWERVR)
	Animation* anim;
	AnimFrame* frame;
	MechU16* data;
	MechS16 width;
	MechS16 height;
	MechU32 flags;
	MechS32 rotate;
	MechS32 useLuma;
	MechS32 i;
	MechFloat offset;
	MechFloat angle;
	MechFloat cosine;
	MechFloat sine;
	MechFloat w;
	ProjectedVertex* point;
	A3DVertex* vertex;

	flags = 0;
	if (p_unk0x1c) {
		flags = 2;
	}

	if (p_count < 3) {
		return 0;
	}

	if (p_index == 0x8c) {
		rotate = TRUE;
		angle = p_unk0x1c * 0.017453292f;
		offset = p_scale / 100000.0f;
		cosine = cos(angle);
		sine = sin(angle);
		p_unk0x1c = 0;
		p_scale = 0;
		p_index += 0x100;
	}
	else {
		rotate = FALSE;
		if (!p_scale) {
			p_index += 0x100;
		}
	}

	anim = &g_animations[p_index];
	if (anim->m_mode == 0 || anim->m_flags < 0) {
		return 0;
	}

	frame = &g_animFrames[anim->m_set][anim->m_frame];
	if (frame->m_resourceId < 1) {
		return 0;
	}

	frame->m_useCount++;
	data = frame->m_data;
	if (!data) {
		data = LoadCachedResource(g_mw2PrjHandle, frame->m_resourceId, g_resTagCel, 0);
		if (!data) {
			return 0;
		}

		frame->m_data = data;
	}

	width = data[0];
	height = data[1];
	data += 2;
	if (!(anim->m_flags & 4) && p_luma > -1 && p_luma < 15) {
		useLuma = TRUE;
	}
	else {
		useLuma = FALSE;
	}

	// The texture coordinates are fractions of the texture.
	vertex = g_a3dVertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points++;
		vertex->m_x = point->m_screenX;
		vertex->m_y = point->m_screenY;
		if (p_direct && !g_renderSettings.m_affineTextures) {
			w = g_eyepoint->m_projectScaleX / point->m_z;
			vertex->m_w = w;
			vertex->m_u = (point->m_u * w) / width;
			vertex->m_v = (w * point->m_v) / height;
		}
		else if (p_scale) {
			vertex->m_u = point->m_u;
			vertex->m_v = point->m_v;
			vertex->m_w = 1.0f;
		}
		else {
			vertex->m_w = 1.0f;
			vertex->m_u = point->m_u / width;
			vertex->m_v = point->m_v / height;
			if (rotate) {
				vertex->m_u += offset;
				RotateTexturePoint(cosine, sine, &vertex->m_u, &vertex->m_v);
			}
		}

		if (g_unk0x100aa1d0) {
			flags |= 1;
			vertex->m_blue = g_unk0x10184700[2];
			vertex->m_green = g_unk0x10184700[1];
			vertex->m_red = g_unk0x10184700[0];
		}
		else if ((p_direct || useLuma) && p_luma != (MechS32) 0x80000000) {
			vertex->m_red = vertex->m_green = vertex->m_blue = point->m_light * 255;
		}
		else {
			vertex->m_blue = 255.0f;
			vertex->m_green = 255.0f;
			vertex->m_red = 255.0f;
		}

		vertex++;
	}

	if (p_unk0x18) {
		p_count = FUN_10067b90(p_count, p_unk0x18, 0xd);
		if (p_count < 3) {
			return 0;
		}
	}

	if (p_direct) {
		FUN_1002a480(
			&g_currentPane,
			data,
			width,
			height,
			p_count,
			p_unk0x18 ? g_a3dClipped : g_a3dVertices,
			0,
			0,
			p_unk0x1c
		);
		return 1;
	}

	if (useLuma) {
		flags |= 1;
	}

	g_animFrameBuffer.m_buffer = (undefined*) data;
	g_animFrameBuffer.m_xMax = width - 1;
	g_animFrameBuffer.m_yMax = height - 1;
	A3D_map_polygon(&g_currentPane, p_count, p_unk0x18 ? g_a3dClipped : g_a3dVertices, &g_animFrameBuffer, flags);
	return 1;
#else
	MechS16 height;
	MechS32 i;
	MechS32 useLuma;
	AnimFrame* frame;
	MechU16* data;
	Animation* anim;
	MechS16 width;
	MechU16* luma;
	MechS32 mode;

	data = NULL;
	luma = NULL;
	mode = 2;
	if (p_count < 3) {
		return 0;
	}

	if (!p_scale) {
		p_index += 0x100;
	}

	anim = &g_animations[p_index];
	if (anim->m_mode == 0 || anim->m_flags < 0) {
		return 0;
	}

	frame = &g_animFrames[anim->m_set][anim->m_frame];
	if (frame->m_resourceId < 1) {
		return 0;
	}

	frame->m_useCount++;
	data = frame->m_data;
	if (!data) {
		data = LoadCachedResource(g_mw2PrjHandle, frame->m_resourceId, g_resTagCel, 0);
		if (!data) {
			return 0;
		}

		frame->m_data = data;
	}

	width = data[0];
	height = data[1];
	data += 2;
	if (p_scale) {
		for (i = 0; i < 4; i++) {
			p_points[i * 6 + 3] *= (MechS16) (width - 1);
			p_points[i * 6 + 4] *= (MechS16) (height - 1);
		}
	}

	if (!(anim->m_flags & 4) && p_luma > -1 && p_luma < 15) {
		useLuma = TRUE;
	}
	else {
		useLuma = FALSE;
	}

	if (!g_lumaTables) {
		g_lumaTables = LoadCachedResource(g_mw2PrjHandle, g_lumaResourceId, g_resTagLuma, 0);
	}

	if (p_direct) {
		luma = g_lumaTables + p_luma * 0x80;
		DrawTexturedPolygon(&g_currentPane, (MechU8*) data, width, height, p_count, p_points, useLuma, luma);
	}
	else {
		if (useLuma) {
			luma = g_lumaTables + p_luma * 0x80;
			VFX_map_lookaside(luma);
			mode |= 1;
		}

		g_animFrameBuffer.m_buffer = (undefined*) data;
		g_animFrameBuffer.m_xMax = width - 1;
		g_animFrameBuffer.m_yMax = height - 1;
		VFX_map_polygon(&g_currentPane, p_count, p_points, &g_animFrameBuffer, mode);
	}

	return 1;
#endif
}

// FUNCTION: MW2 0x10068fb8
// FUNCTION: MW2GBL 0x1001ab58
// FUNCTION: MW2PREMERCS 0x10060588
// FUNCTION: MW2MATROX 0x10051278
// FUNCTION: MW23DFX 0x1002ce50
// FUNCTION: MW2ATI 0x1002c150
// FUNCTION: MW2S3 0x1001df50
// FUNCTION: MW2POWERVR 0x10026f30
void AdvanceAnimations(void)
{
	MechS32 remainder;
	MechS32 j;
	MechS32 now;
	MechS32 i;
	MechU32 frame;
	MechS32 steps;
	Animation* anim;
	MechS32 elapsed;
#ifdef MW2_POWERVR
	MechS32 texture;
#endif

	now = g_currentClock;
	for (i = 0; i < 0x200; i++) {
		anim = &g_animations[i];
		if (anim->m_flags >= 0 && anim->m_mode != 0 && anim->m_delay > 0) {
			if (anim->m_lastTime == 0) {
				anim->m_lastTime = now;
			}

			elapsed = now - anim->m_lastTime;
			steps = elapsed / anim->m_delay;
			remainder = elapsed - anim->m_delay * steps;
			frame = anim->m_frame;
			if (steps > 0) {
				for (j = 0; j < steps; j++) {
					frame++;
					frame &= 0x1f;
					if (g_animFrames[anim->m_set][frame].m_resourceId < 1) {
						frame = 0;
					}
				}

				if (anim->m_mode == 2 && anim->m_frame > frame) {
					anim->m_mode = 0;
					frame = 0;
				}

				anim->m_frame = frame;
				anim->m_lastTime = now - remainder;
#ifdef MW2_POWERVR
				// The PowerVR edition's material shows the new frame's texture.
				if (anim->m_material > 0 && anim->m_mode != 0) {
					texture = g_animFrames[anim->m_set][anim->m_frame].m_texture;
					if (texture < 0) {
						texture = -1;
					}

					FUN_100618b0(anim->m_material, texture);
				}
#endif
			}
		}
	}
}

// FUNCTION: MW2 0x10069124
// FUNCTION: MW2GBL 0x1001acc4
// FUNCTION: MW2PREMERCS 0x100606f4
// FUNCTION: MW2MATROX 0x100513ed
// FUNCTION: MW23DFX 0x1002cf10
// FUNCTION: MW2ATI 0x1002c210
// FUNCTION: MW2S3 0x1001e010
// FUNCTION: MW2POWERVR 0x10027030
MechS32 AddAnimFrame(MechS32 p_resourceId, MechS32 p_set)
{
	MechS32 found;
	MechS32 slot;
#ifdef MW2_POWERVR
	AnimFrame* frame;
	sgl_intermediate_map* map;
#endif

	slot = 0;
	found = FALSE;
	if (g_animInitialized == -2) {
		InitAnimations();
	}

	if (p_set == -1) {
		if (g_animSetUsed) {
			g_currentAnimSet++;
			g_animSetUsed = 0;
		}

		p_set = g_currentAnimSet;
	}

	if (p_resourceId <= 0 || p_set < 0 || p_set >= 0x200) {
		return -1;
	}

	if (g_animFrames[p_set][0].m_resourceId > 0) {
		g_animSetIsSequence = 1;
		while (!found) {
			slot++;
			if (slot >= 0x20) {
				return -1;
			}

			if (g_animFrames[p_set][slot].m_resourceId == -1) {
				found = TRUE;
			}
		}
	}
	else {
		g_animSetIsSequence = 0;
	}

#ifdef MW2_POWERVR
	// The PowerVR edition loads the frame's map now, and makes a cached texture of it.
	frame = &g_animFrames[p_set][slot];
	frame->m_resourceId = p_resourceId;
	map = LoadCachedResource(g_mw2PrjHandle, p_resourceId, g_resTagCel, 0);
	if (map) {
		frame->m_map = map;
		frame->m_size = FUN_10061870(map);
		frame->m_texture = FUN_1005f4b0(slot << 16 | (p_set & 0xffff), map);
		g_unk0x101ad7c8++;
	}
#else
	g_animFrames[p_set][slot].m_resourceId = p_resourceId;
#endif
	return 0;
}

#ifdef MW2_3DFX
// Creates MW2.MIP from the CEL resources 1-0x51b, unless it exists (FUN_10066b90): converts each
// into the file (FUN_10066c70), stopping at the first failure, and closes it.
// FUNCTION: MW23DFX 0x1002cfd0
void FUN_1002cfd0(void)
{
	MechS32 i;
	MechS32 failed;
	MechS16* data;

	if (FUN_10066b90()) {
		return;
	}

	for (i = 1; i < 0x51c; i++) {
		data = LoadCachedResource(g_mw2PrjHandle, i, g_resTagCel, 0);
		if (data) {
			failed = FUN_10066c70(data + 2, data[0], data[1], i);
			UnlockCachedResource(i, g_resTagCel);
			if (failed) {
				break;
			}
		}
	}

	FUN_10066c20();
}
#endif

// FUNCTION: MW2 0x1006923c
// FUNCTION: MW2GBL 0x1001addc
// FUNCTION: MW2PREMERCS 0x1006080c
// FUNCTION: MW2MATROX 0x1005151a
// FUNCTION: MW23DFX 0x1002d030
void PreloadAnimCels(void)
{
	MechS32 i;

	for (i = 0; g_preloadCels[i] != -1; i++) {
		PreloadResource(g_preloadCels[i], g_resTagCel);
	}
}

// FUNCTION: MW2 0x10069288
// FUNCTION: MW2GBL 0x1001ae28
// FUNCTION: MW2PREMERCS 0x10060858
// FUNCTION: MW2MATROX 0x10051566
// FUNCTION: MW23DFX 0x1002d060
// FUNCTION: MW2ATI 0x1002c2d0
// FUNCTION: MW2S3 0x1001e0d0
// FUNCTION: MW2POWERVR 0x10027150
MechS32 StartAnimation(MechS32 p_index, MechS32 p_set)
{
#ifdef MW2_POWERVR
	AnimFrame* frame;
	MechS32 material;
#endif

	if (p_set == -1) {
		p_set = g_currentAnimSet;
		g_animSetUsed = 1;
	}

	if (p_set < 0 || p_set >= 0x200 || p_index < 0 || p_index >= 0x200) {
		return 0;
	}

	g_animations[p_index].m_set = p_set;
	g_animations[p_index].m_flags = 1;
	g_animations[p_index].m_mode = 1;
	g_animations[p_index].m_frame = 0;
	if (g_animSetIsSequence) {
		g_animations[p_index].m_delay = 0x2d;
	}

#ifdef MW2_POWERVR
	// The PowerVR edition gives the animation an SGL material, with its set's first texture.
	frame = &g_animFrames[g_animations[p_index].m_set][0];
	if (g_animations[p_index].m_material < 0) {
		material = FUN_1005f570();
		g_animations[p_index].m_material = material;
		if (frame->m_texture >= 0) {
			FUN_100618b0(material, frame->m_texture);
		}

		g_unk0x101ad7c4++;
	}

#endif
	return 1;
}

// FUNCTION: MW2 0x10069360
// FUNCTION: MW2GBL 0x1001af00
// FUNCTION: MW2PREMERCS 0x10060930
// FUNCTION: MW2MATROX 0x1005163e
// FUNCTION: MW23DFX 0x1002d0e0
// FUNCTION: MW2ATI 0x1002c350
// FUNCTION: MW2S3 0x1001e150
// FUNCTION: MW2POWERVR 0x10027220
void InitAnimations(void)
{
	MechS32 j;
	MechS32 i;
	AnimFrame* frame;
	Animation* anim;

	for (i = 0; i < 0x200; i++) {
		for (j = 0; j < 0x20; j++) {
			frame = &g_animFrames[i][j];
			frame->m_resourceId = -1;
			frame->m_useCount = 0;
#ifdef MW2_POWERVR
			frame->m_size = 0;
			frame->m_map = NULL;
			frame->m_texture = -1;
			frame->m_lastUsed = 0;
#else
			frame->m_data = NULL;
#endif
		}
	}

	for (i = 0; i < 0x200; i++) {
		anim = &g_animations[i];
		anim->m_set = -1;
		anim->m_frame = 0;
		anim->m_delay = 0;
		anim->m_mode = 0;
		anim->m_flags = -2;
		anim->m_lastTime = -1;
#ifdef MW2_POWERVR
		anim->m_material = -1;
		anim->m_lit = FALSE;
#endif
	}

	g_animInitialized = 0;
	g_currentAnimSet = 0;
	g_animSetUsed = 0;
	g_animSetIsSequence = 0;
}

// FUNCTION: MW2 0x1006946f
// FUNCTION: MW2GBL 0x1001b00f
// FUNCTION: MW2PREMERCS 0x10060a3f
// FUNCTION: MW2MATROX 0x10051755
// FUNCTION: MW23DFX 0x1002d150
// FUNCTION: MW2ATI 0x1002c3c0
// FUNCTION: MW2S3 0x1001e1c0
// FUNCTION: MW2POWERVR 0x100272b0
void SetAnimMode(MechS16 p_index, MechS16 p_mode)
{
#ifdef MW2_POWERVR
	Animation* anim;

	anim = &g_animations[p_index];
	if (anim->m_flags != -2) {
		anim->m_mode = p_mode;
	}

	if (anim->m_delay == 0) {
		anim->m_delay = 0x2d;
	}
#else
	if (g_animations[p_index].m_flags != -2) {
		g_animations[p_index].m_mode = p_mode;
	}

	if (g_animations[p_index].m_delay == 0) {
		g_animations[p_index].m_delay = 0x2d;
	}
#endif
}

// FUNCTION: MW2 0x100694df
// FUNCTION: MW2GBL 0x1001b07f
// FUNCTION: MW2PREMERCS 0x10060aaf
// FUNCTION: MW2MATROX 0x100517c5
// FUNCTION: MW23DFX 0x1002d190
// FUNCTION: MW2ATI 0x1002c400
// FUNCTION: MW2S3 0x1001e200
// FUNCTION: MW2POWERVR 0x100272e0
void SetAnimFrame(MechS16 p_index, MechU16 p_frame)
{
	Animation* anim;

	if (p_frame >= 0x20) {
		p_frame = 0;
	}

	anim = &g_animations[p_index];
	if (anim->m_flags < 0) {
		return;
	}

	if (g_animFrames[anim->m_set][p_frame].m_resourceId > 0) {
		anim->m_frame = p_frame;
		anim->m_lastTime = 0;
	}
}

// FUNCTION: MW2 0x10069564
// FUNCTION: MW2GBL 0x1001b104
// FUNCTION: MW2PREMERCS 0x10060b34
// FUNCTION: MW2MATROX 0x10051853
// FUNCTION: MW23DFX 0x1002d1e0
// FUNCTION: MW2ATI 0x1002c450
// FUNCTION: MW2S3 0x1001e250
// FUNCTION: MW2POWERVR 0x10027330
void SetAnimDelay(MechS16 p_index, MechU16 p_delay)
{
	g_animations[p_index].m_delay = p_delay;
}

#ifdef MW2_POWERVR
// Returns frame p_number of animation set p_set's texture map (from the resource cache, loaded on
// first use) and its width and height; NULL if it has none.
// FUNCTION: MW2POWERVR 0x10027350
sgl_intermediate_map* FUN_10027350(MechS32 p_set, MechS32 p_number, MechS32* p_width, MechS32* p_height)
{
	AnimFrame* frame;
	sgl_intermediate_map* map;
	MechS32 size;

	frame = &g_animFrames[p_set][p_number];
	if (frame->m_resourceId < 1) {
		return NULL;
	}

	if (frame->m_map) {
		*p_width = *p_height = frame->m_size;
		return frame->m_map;
	}

	map = LoadCachedResource(g_mw2PrjHandle, frame->m_resourceId, g_resTagCel, 0);
	if (!map) {
		return NULL;
	}

	size = FUN_10061870(map);
	frame->m_map = map;
	frame->m_size = size;
	*p_width = *p_height = size;
	return map;
}

// Returns the texture map of animation p_index's current frame (FUN_10027350) and its size; NULL if
// it has none.
// FUNCTION: MW2POWERVR 0x100273e0
sgl_intermediate_map* FUN_100273e0(MechS32 p_index, MechS32* p_width, MechS32* p_height)
{
	Animation* anim;

	anim = &g_animations[p_index];
	if (anim->m_flags < 0) {
		return NULL;
	}

	return FUN_10027350(anim->m_set, anim->m_frame, p_width, p_height);
}
#endif

#ifndef MW2_POWERVR
// FUNCTION: MW2 0x10069586
// FUNCTION: MW2GBL 0x1001b126
// FUNCTION: MW2PREMERCS 0x10060b56
// FUNCTION: MW2MATROX 0x10051875
// FUNCTION: MW23DFX 0x1002d200
void FUN_10069586(void)
{
}
#endif

// FUNCTION: MW2 0x10069591
// FUNCTION: MW2GBL 0x1001b131
// FUNCTION: MW2PREMERCS 0x10060b61
// FUNCTION: MW2MATROX 0x10051880
// FUNCTION: MW23DFX 0x1002d210
// FUNCTION: MW2ATI 0x1002c470
// FUNCTION: MW2S3 0x1001e270
void FlushRenderer(void)
{
#if defined(MW2_ATI)
	FUN_10063d30();
#elif defined(MW2_S3)
	FUN_1000f840(NULL);
#elif defined(MW2_3DFX)
	FUN_100667f0();
#endif
}

// FUNCTION: MW2 0x1006959c
// FUNCTION: MW2GBL 0x1001b13c
// FUNCTION: MW2PREMERCS 0x10060b6c
// FUNCTION: MW2MATROX 0x1005188b
// FUNCTION: MW23DFX 0x1002d220
void FreeAnimations(void)
{
	MechS32 j;
	MechS32 i;
	AnimFrame* frame;
	Animation* anim;

	for (i = 0; i < 0x200; i++) {
		for (j = 0; j < 0x20; j++) {
			frame = &g_animFrames[i][j];
			if (frame->m_data) {
				UnlockCachedResource(frame->m_resourceId, g_resTagCel);
				frame->m_data = NULL;
			}

			frame->m_resourceId = 0;
			frame->m_useCount = 0;
		}
	}

	UnlockCachedResource(g_lumaResourceId, g_resTagLuma);
	for (i = 0; i < 0x200; i++) {
		anim = &g_animations[i];
		anim->m_set = -1;
		anim->m_frame = 0;
		anim->m_delay = 0;
		anim->m_mode = 0;
		anim->m_flags = -2;
		anim->m_lastTime = -1;
	}
}

#ifdef MW2_TILED_SKY
// Returns the pixels of animation p_index's current frame (its CEL resource, from the cache), and
// its size; NULL if it has none (the 3D editions' GetAnimFrameTexture).
// FUNCTION: MW2PREMERCS 0x10060c89
MechU16* GetAnimFrameTexture(MechS32 p_index, MechS16* p_width, MechS16* p_height)
{
	MechU16* data;
	AnimFrame* frame;
	Animation* anim;

	data = NULL;
	anim = &g_animations[p_index];
	frame = &g_animFrames[anim->m_set][anim->m_frame];
	if (frame->m_resourceId < 1) {
		return NULL;
	}

	data = frame->m_data;
	if (!data) {
		data = LoadCachedResource(g_mw2PrjHandle, frame->m_resourceId, g_resTagCel, 0);
		if (!data) {
			return NULL;
		}
	}

	*p_width = data[0];
	*p_height = data[1];
	data += 2;
	return data;
}

#endif
#ifdef MW2_A3D
#ifdef MW2_FRAME_TEXELS
// Returns the pixels of animation p_index's current frame (its CEL resource, from the cache), and
// its size; NULL if it has none.
// FUNCTION: MW23DFX 0x1002d2b0
// FUNCTION: MW2ATI 0x1002c480
// FUNCTION: MW2S3 0x1001e280
MechU16* GetAnimFrameTexture(MechS32 p_index, MechS16* p_width, MechS16* p_height)
{
	MechU16* data;
	AnimFrame* frame;
	Animation* anim;

	anim = &g_animations[p_index];
	frame = &g_animFrames[anim->m_set][anim->m_frame];
	if (frame->m_resourceId < 1) {
		return NULL;
	}

	data = frame->m_data;
	if (!data) {
		data = LoadCachedResource(g_mw2PrjHandle, frame->m_resourceId, g_resTagCel, 0);
		if (!data) {
			return NULL;
		}
	}

	*p_width = data[0];
	*p_height = data[1];
	return data + 2;
}

#endif
#ifdef MW2_S3
// The S3 edition's average color of animation p_index's current texture: its texels reduced to a
// single one through the renderer's mip levels (FUN_1000fd60), each component 0-248. Returns 0 if
// it has none.
// FUNCTION: MW2S3 0x1001e300
MechS32 FUN_1001e300(MechS32 p_index, MechFloat* p_red, MechFloat* p_green, MechFloat* p_blue)
{
	MechU16* data;
	MechU16* levels;
	MechU16 pixel;
	MechU32 red;
	MechU32 green;
	MechU32 blue;
	MechU32 log;
	MechS16 width;
	MechS16 height;

	data = GetAnimFrameTexture(p_index, &width, &height);
	if (!data) {
		return 0;
	}

	levels = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, (MechU32) (width * height * sizeof(MechU16)) / 4);
	if (!levels) {
		return 0;
	}

	for (log = FUN_1000f9b0(width); log;) {
		log--;
		FUN_1000fd60(data, levels, log);
		data = levels;
	}

	pixel = *levels;
	blue = pixel & 0x1f;
	pixel >>= 5;
	green = pixel & 0x1f;
	pixel >>= 5;
	red = pixel & 0x1f;
	*p_red = red << 3;
	*p_green = green << 3;
	*p_blue = blue << 3;
	if (levels) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, levels);
	}

	return 1;
}
#endif
#ifdef MW2_POWERVR
// The PowerVR edition's average color of animation p_index's current texture map (FUN_100273e0),
// 0-1 per component: the map's texels are 1555 or 4444 (its type, id[2]), and types 1 and 4 have a
// single texel after a word. Returns 0 if it has none.
// FUNCTION: MW2POWERVR 0x10027420
MechS32 FUN_100519b0(MechS32 p_index, MechFloat* p_red, MechFloat* p_green, MechFloat* p_blue)
{
	sgl_intermediate_map* map;
	MechU16* pixels;
	MechU16* end;
	MechU16 pixel;
	MechU16 mask;
	MechU16 shift;
	MechS32 type;
	MechS32 width;
	MechS32 height;
	MechU32 count;
	MechU32 red;
	MechU32 green;
	MechU32 blue;

	blue = 0;
	green = 0;
	map = FUN_100273e0(p_index, &width, &height);
	if (!map) {
		return 0;
	}

	pixels = map->pixels;
	type = map->id[2];
	if (type == 1 || type == 4) {
		count = 1;
		pixels++;
	}
	else {
		count = height * width;
	}

	if (type == 3 || type == 4) {
		mask = 0xf;
		shift = 4;
	}
	else {
		mask = 0x1f;
		shift = 5;
	}

	red = 0;
	end = pixels + count;
	for (; pixels < end; pixels++) {
		pixel = *pixels;
		blue += pixel & mask;
		pixel >>= shift;
		green += pixel & mask;
		pixel >>= shift;
		red += pixel & mask;
	}

	if (shift == 5) {
		*p_red = red / (count * 32.0f);
		*p_green = green / (count * 32.0f);
		*p_blue = blue / (count * 32.0f);
	}
	else {
		*p_red = red / (count * 16.0f);
		*p_green = green / (count * 16.0f);
		*p_blue = blue / (count * 16.0f);
	}

	return 1;
}
#else
// Computes the average color of animation p_index's current texture, 0-31 per component (the
// sums of the 5-bit components over an eighth of the pixel count); returns 0 if it has none.
// MW23DFX takes the texture from GetAnimFrameTexture (the resource cache) rather than reading it.
// FUNCTION: MW2MATROX 0x100519b0
// FUNCTION: MW23DFX 0x1002d330
// FUNCTION: MW2ATI 0x1002c500
// FUNCTION: MW2S3 0x1001e400
MechS32 FUN_100519b0(MechS32 p_index, MechFloat* p_red, MechFloat* p_green, MechFloat* p_blue)
{
#ifdef MW2_FRAME_TEXELS
	MechU16* pixels;
	MechU16* end;
	MechU16 pixel;
	MechS16 width;
	MechS16 height;
	MechU32 count;
	MechU32 red;
	MechU32 green;
	MechU32 blue;

	red = 0;
	green = 0;
	blue = 0;
	pixels = GetAnimFrameTexture(p_index, &width, &height);
	if (!pixels) {
		return 0;
	}

	count = height * width;
	end = pixels + count;
	while (pixels < end) {
		pixel = *pixels;
		blue += pixel & 0x1f;
		pixel >>= 5;
		green += pixel & 0x1f;
		pixel >>= 5;
		red += pixel & 0x1f;
		pixels++;
	}

#ifdef MW2_DARKER_AVERAGE_COLORS
	red <<= 3;
	green <<= 3;
	blue <<= 3;
	red = red / count - 12;
	green = green / count - 12;
	blue = blue / count - 12;
#else
	red /= count >> 3;
	green /= count >> 3;
	blue /= count >> 3;
#endif
	*p_red = red;
	*p_green = green;
	*p_blue = blue;
	return 1;
#else
	AnimFrame* frame;
	MechU16 pixel;
	MechU32 blue;
	MechU32 red;
	Animation* anim;
	MechU32 green;
	MechU16* end;
	MechS16 height;
	MechS32 size;
	MechS16 width;
	MechU16* data;
	MechU32 count;
	MechU16* pixels;

	pixels = NULL;
	red = 0;
	green = 0;
	blue = 0;
	anim = &g_animations[p_index];
	frame = &g_animFrames[anim->m_set][anim->m_frame];
	if (frame->m_resourceId < 1) {
		return 0;
	}

	size = GetPrjResourceSize(g_mw2PrjHandle, g_resTagCel, frame->m_resourceId);
	if (!size) {
		return 0;
	}

	data = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, size);
	ReadPrjResource(g_mw2PrjHandle, g_resTagCel, frame->m_resourceId, data);
	width = data[0];
	height = data[1];
	pixels = data + 2;
	if (!pixels) {
		return 0;
	}

	count = height * width;
	end = pixels + count;
	while (pixels < end) {
		pixel = *pixels;
		blue += pixel & 0x1f;
		pixel >>= 5;
		green += pixel & 0x1f;
		pixel >>= 5;
		red += pixel & 0x1f;
		pixels++;
	}

	red /= count >> 3;
	green /= count >> 3;
	blue /= count >> 3;
	*p_red = red;
	*p_green = green;
	*p_blue = blue;
	HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, data);
	return 1;

#endif
}
#endif

// Returns the average color of animation p_index's current frame (CalcAverageBitmapColors); the
// PowerVR edition's, of its set's first frame.
// FUNCTION: MW2MATROX 0x10051ba1
// FUNCTION: MW23DFX 0x1002d410
// FUNCTION: MW2ATI 0x1002c5e0
// FUNCTION: MW2S3 0x1001e4f0
// FUNCTION: MW2POWERVR 0x10027620
void FUN_10051ba1(MechS32 p_index, MechFloat* p_red, MechFloat* p_green, MechFloat* p_blue)
{
	AnimFrame* frame;
	Animation* anim;

	anim = &g_animations[p_index];
#ifdef MW2_POWERVR
	frame = &g_animFrames[anim->m_set][0];
#else
	frame = &g_animFrames[anim->m_set][anim->m_frame];
#endif
	*p_red = frame->m_red;
	*p_green = frame->m_green;
	*p_blue = frame->m_blue;
}

#ifdef MW2_MATROX

// Draws the polygon of p_count projected points with animation p_index + 0x100's texture, through
// the renderer (A3D_GroundSkyPolyPlot), at three quarters of the far plane's depth; returns 0 for fewer than
// three points or no texture.
// FUNCTION: MW2MATROX 0x10051c07
MechS32 FUN_10051c07(MechS32 p_index, ProjectedVertex** p_points, MechS32 p_count, MechS32 p_unk0x0c)
{
	A3DTexture* texture;
	MechS32 i;
	MechS16 height;
	MechS16 width;
	ProjectedVertex* point;
	A3DPolyVertex vertices[16];
	A3DPolyVertex* vertex;

	if (p_count < 3) {
		return 0;
	}

	p_index += 0x100;
	texture = GetAnimFrameTexture(p_index, &width, &height, g_unk0x100ac924);
	if (!texture) {
		return 0;
	}

	vertex = vertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points;
		p_points++;
		vertex->m_x = point->m_screenX;
		vertex->m_y = point->m_screenY;
		vertex->m_z = point->m_z;
		vertex->m_w = g_eyepoint->m_projectScaleX / vertex->m_z;
		vertex->m_u = point->m_u * vertex->m_w;
		vertex->m_v = point->m_v * vertex->m_w;
		if (g_unk0x100aa1d0) {
			vertex->m_blue = g_unk0x10184700[2];
			vertex->m_green = g_unk0x10184700[1];
			vertex->m_red = g_unk0x10184700[0];
		}
		else {
			vertex->m_blue = 255.0;
			vertex->m_green = 255.0;
			vertex->m_red = 255.0;
		}

		vertex++;
	}

	// The original returns without a return statement (eax as A3D_GroundSkyPolyPlot leaves it).
	A3D_GroundSkyPolyPlot(
		&g_currentPane,
		p_count,
		vertices,
		texture,
		p_unk0x0c,
		g_viewFarPlane * 0.75,
		g_unk0x100ac924 > 1
	);
}

// Returns the texture of animation p_index's current frame (A3D_LoadTexture), and its size.
// FUNCTION: MW2MATROX 0x10051dfe
A3DTexture* GetAnimFrameTexture(MechS32 p_index, MechS16* p_width, MechS16* p_height, MechU32 p_mode)
{
	A3DTexture* texture;
	AnimFrame* frame;
	Animation* anim;

	anim = &g_animations[p_index];
	frame = &g_animFrames[anim->m_set][anim->m_frame];
	if (frame->m_resourceId < 1) {
		return NULL;
	}

	texture = A3D_LoadTexture(frame->m_resourceId, 1, p_mode);
	if (!texture) {
		return NULL;
	}

	*p_width = texture->m_width;
	*p_height = texture->m_height;
	return texture;
}

// FUN_10051c07 without its point count test (its callers pass a fifth argument it doesn't read), at
// a fixed depth (-500000) and in its own texture mode.
// FUNCTION: MW2MATROX 0x10051ea2
MechS32 FUN_10051ea2(MechS32 p_index, ProjectedVertex** p_points, MechS32 p_count, MechS32 p_unk0x0c, MechS32 p_unk0x10)
{
	A3DTexture* texture;
	MechS32 i;
	MechS16 height;
	MechS16 width;
	ProjectedVertex* point;
	A3DPolyVertex vertices[16];
	A3DPolyVertex* vertex;

	p_index += 0x100;
	texture = GetAnimFrameTexture(p_index, &width, &height, g_unk0x100ac928);
	if (!texture) {
		return 0;
	}

	vertex = vertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points;
		p_points++;
		vertex->m_x = point->m_screenX;
		vertex->m_y = point->m_screenY;
		vertex->m_z = point->m_z;
		vertex->m_w = g_eyepoint->m_projectScaleX / vertex->m_z;
		vertex->m_u = point->m_u * vertex->m_w;
		vertex->m_v = point->m_v * vertex->m_w;
		if (g_unk0x100aa1d0) {
			vertex->m_blue = g_unk0x10184700[2];
			vertex->m_green = g_unk0x10184700[1];
			vertex->m_red = g_unk0x10184700[0];
		}
		else {
			vertex->m_blue = 255.0;
			vertex->m_green = 255.0;
			vertex->m_red = 255.0;
		}

		vertex++;
	}

	// The original returns without a return statement (eax as A3D_GroundSkyPolyPlot leaves it).
	A3D_GroundSkyPolyPlot(&g_currentPane, p_count, vertices, texture, p_unk0x0c, -500000.0, g_unk0x100ac928 > 1);
}

#endif
#ifdef MW2_SKY_GROUND_CLIPPED_HELPERS
// Draws the polygon of p_count projected points with animation p_index + 0x100's texture (the
// ground's), clipped to the pane, perspective-corrected by the ATI edition's renderer, subdivided
// for its perspective (FUN_100674c0's mode 2) in the 3Dfx edition. Returns 0.
#ifdef MW2_S3
// The S3 edition's: texel coordinates (GetAnimFrameTexture's size), the vertices placed at the pane's
// origin, and each w its point's depth over the nearest point's.
// FUNCTION: MW2S3 0x1001e540
MechS32 FUN_10051c07(MechS32 p_index, ProjectedVertex** p_points, MechS32 p_count)
{
	MechU16* pixels;
	MechS32 i;
	MechS16 height;
	MechS16 width;
	ProjectedVertex* point;
	A3DVertex* vertex;
	MechFloat nearest;
	MechFloat z;

	p_index += 0x100;
	pixels = GetAnimFrameTexture(p_index, &width, &height);
	nearest = (*p_points)->m_z;
	vertex = g_a3dVertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points;
		p_points++;
		vertex->m_x = point->m_screenX + g_currentPane.m_x0;
		vertex->m_y = point->m_screenY + g_currentPane.m_y0;
		z = point->m_z;
		nearest = min(nearest, z);
		vertex->m_w = z;
		vertex->m_u = width * point->m_u;
		vertex->m_v = height * point->m_v;
		if (g_unk0x100aa1d0) {
			vertex->m_blue = g_unk0x10184700[0];
			vertex->m_green = g_unk0x10184700[1];
			vertex->m_red = g_unk0x10184700[2];
		}
		else {
			vertex->m_blue = 0xff;
			vertex->m_green = 0xff;
			vertex->m_red = 0xff;
		}

		vertex++;
	}

	vertex = g_a3dVertices;
	for (i = 0; i < p_count; i++) {
		vertex->m_w /= nearest;
		vertex++;
	}

	p_count = FUN_10067b90(p_count, 0xf, 0xc);
	if (p_count < 3) {
		return 0;
	}

	FUN_1002a480(&g_currentPane, pixels, width, height, p_count, g_a3dClipped, 1, 0, 0);
	return 0;
}

// FUN_10051c07 for the sky: drawn unclipped when the clipper leaves it whole; each w its point's
// depth.
// FUNCTION: MW2S3 0x1001e6b0
MechS32 FUN_10051ea2(MechS32 p_index, ProjectedVertex** p_points, MechS32 p_count)
{
	MechU16* pixels;
	MechS32 i;
	MechS32 count;
	MechS16 height;
	MechS16 width;
	ProjectedVertex* point;
	A3DVertex* vertex;

	p_index += 0x100;
	pixels = GetAnimFrameTexture(p_index, &width, &height);
	vertex = g_a3dVertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points;
		p_points++;
		vertex->m_x = point->m_screenX + g_currentPane.m_x0;
		vertex->m_y = point->m_screenY + g_currentPane.m_y0;
		vertex->m_w = point->m_z;
		vertex->m_u = width * point->m_u;
		vertex->m_v = height * point->m_v;
		if (g_unk0x100aa1d0) {
			vertex->m_blue = g_unk0x10184700[0];
			vertex->m_green = g_unk0x10184700[1];
			vertex->m_red = g_unk0x10184700[2];
		}
		else {
			vertex->m_blue = 0xff;
			vertex->m_green = 0xff;
			vertex->m_red = 0xff;
		}

		vertex++;
	}

	count = FUN_10067b90(p_count, 0xf, 0xc);
	if (count < 0) {
		return 0;
	}

	if (!count) {
		FUN_1002a480(&g_currentPane, pixels, width, height, p_count, g_a3dVertices, 1, 0, 0);
	}
	else {
		FUN_1002a480(&g_currentPane, pixels, width, height, count, g_a3dClipped, 1, 0, 0);
	}

	return 0;
}
#else
// FUNCTION: MW23DFX 0x1002d460
// FUNCTION: MW2ATI 0x1002c630
MechS32 FUN_10051c07(MechS32 p_index, ProjectedVertex** p_points, MechS32 p_count)
{
	MechU16* pixels;
	MechS32 i;
	MechS16 height;
	MechS16 width;
	ProjectedVertex* point;
	A3DVertex* vertex;
	MechFloat w;

	p_index += 0x100;
	pixels = GetAnimFrameTexture(p_index, &width, &height);
	vertex = g_a3dVertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points;
		p_points++;
		// The ATI edition's 1 / w is the projection's scale over z, the 3Dfx edition's 2000 / z.
#ifdef MW2_3DFX
		vertex->m_x = point->m_screenX;
		vertex->m_y = point->m_screenY;
		w = 2000.0f / point->m_z;
#else
		w = g_eyepoint->m_projectScaleX / point->m_z;
		vertex->m_x = point->m_screenX;
		vertex->m_y = point->m_screenY;
#endif
		vertex->m_w = w;
		vertex->m_u = point->m_u * w;
		vertex->m_v = point->m_v * w;
		if (g_unk0x100aa1d0) {
			vertex->m_blue = g_unk0x10184700[2];
			vertex->m_green = g_unk0x10184700[1];
			vertex->m_red = g_unk0x10184700[0];
		}
		else {
#ifdef MW2_3DFX
			vertex->m_red = 255.0f;
			vertex->m_green = 255.0f;
			vertex->m_blue = 255.0f;
#else
			vertex->m_blue = 255.0f;
			vertex->m_green = 255.0f;
			vertex->m_red = 255.0f;
#endif
		}

		vertex++;
	}

	p_count = FUN_10067b90(p_count, 0xf, 0xc);
	if (p_count < 3) {
		return 0;
	}

#ifdef MW2_3DFX
	g_unk0x1024e634 = 2;
	FUN_1002d760(&g_currentPane, pixels, width, height, p_count, g_a3dClipped, 1, 0, 0);
	g_unk0x1024e634 = 0;
#else
	FUN_1002a480(&g_currentPane, pixels, width, height, p_count, g_a3dClipped, 1, 0, 0);
#endif
	return 0;
}

// FUN_10051c07 for the sky: drawn unclipped when the clipper leaves it whole, in FUN_100674c0's
// mode 1 and its texture coordinates scaled to Glide's 0-255 in the 3Dfx edition.
// FUNCTION: MW23DFX 0x1002d590
// FUNCTION: MW2ATI 0x1002c740
MechS32 FUN_10051ea2(MechS32 p_index, ProjectedVertex** p_points, MechS32 p_count)
{
	MechU16* pixels;
	MechS32 i;
	MechS32 count;
	MechS16 height;
	MechS16 width;
	ProjectedVertex* point;
	A3DVertex* vertex;
	MechFloat w;

	p_index += 0x100;
	pixels = GetAnimFrameTexture(p_index, &width, &height);
	vertex = g_a3dVertices;
	for (i = 0; i < p_count; i++) {
		point = *p_points;
		p_points++;
		vertex->m_x = point->m_screenX;
		vertex->m_y = point->m_screenY;
#ifdef MW2_3DFX
		w = 2000.0f / point->m_z;
		vertex->m_tmuW = w;
		vertex->m_w = w;
		vertex->m_u = point->m_u * w * 255.0f;
		vertex->m_v = point->m_v * w * 255.0f;
#else
		w = g_eyepoint->m_projectScaleX / point->m_z;
		vertex->m_w = w;
		vertex->m_u = point->m_u * w;
		vertex->m_v = point->m_v * w;
#endif
		if (g_unk0x100aa1d0) {
			vertex->m_blue = g_unk0x10184700[2];
			vertex->m_green = g_unk0x10184700[1];
			vertex->m_red = g_unk0x10184700[0];
		}
		else {
			vertex->m_red = 255.0f;
			vertex->m_green = 255.0f;
			vertex->m_blue = 255.0f;
		}

		vertex++;
	}

	count = FUN_10067b90(p_count, 0xf, 0xc);
	if (count < 0) {
		return 0;
	}

#ifdef MW2_3DFX
	g_unk0x1024e634 = 1;
	if (!count) {
		FUN_1002d760(&g_currentPane, pixels, width, height, p_count, g_a3dVertices, 1, 0, 0);
	}
	else {
		FUN_1002d760(&g_currentPane, pixels, width, height, count, g_a3dClipped, 1, 0, 0);
	}

	g_unk0x1024e634 = 0;
#else
	if (!count) {
		FUN_1002a480(&g_currentPane, pixels, width, height, p_count, g_a3dVertices, 1, 0, 0);
	}
	else {
		FUN_1002a480(&g_currentPane, pixels, width, height, count, g_a3dClipped, 1, 0, 0);
	}
#endif
	return 0;
}
#endif
#endif

// Computes the average color of every playing animation's current frame (FUN_100519b0).
// FUNCTION: MW2MATROX 0x1005207d
// FUNCTION: MW23DFX 0x1002d6e0
// FUNCTION: MW2ATI 0x1002c880
// FUNCTION: MW2S3 0x1001e7f0
// FUNCTION: MW2POWERVR 0x10027660
void CalcAverageBitmapColors(void)
{
	MechFloat blue;
	MechFloat red;
	AnimFrame* frame;
	Animation* anim;
	MechFloat green;
	MechU32 i;

	for (i = 0; i < 0x200; i++) {
		anim = &g_animations[i];
		// The Matrox edition's source tests the animation's address, which is never null.
#ifdef MW2_MATROX
		if (!anim) {
			continue;
		}
#endif

		if (anim->m_mode == 0 || anim->m_flags < 0) {
			continue;
		}

		frame = &g_animFrames[anim->m_set][anim->m_frame];
		if (frame->m_resourceId < 1) {
			continue;
		}

		if (FUN_100519b0(i, &red, &green, &blue)) {
			frame->m_red = red;
			frame->m_green = green;
			frame->m_blue = blue;
		}
	}
}
#endif

#ifdef MW2_3DFX
// Draws the textured polygon of p_count vertices p_vertices on p_pane (FUN_100674c0, in
// g_unk0x1024e634's mode), its texture the p_width x p_height pixels p_pixels, translucent with
// p_unk0x20.
// FUNCTION: MW23DFX 0x1002d760
void FUN_1002d760(
	PANE* p_pane,
	MechU16* p_pixels,
	MechS16 p_width,
	MechS16 p_height,
	MechS32 p_count,
	A3DVertex* p_vertices,
	undefined4 p_unk0x18,
	undefined4 p_unk0x1c,
	MechS32 p_unk0x20
)
{
	WINDOW texture;
	MechU32 flags;

	flags = 0;
	if (p_unk0x20) {
		flags = 2;
	}

	texture.m_buffer = (undefined*) p_pixels;
	texture.m_xMax = p_width - 1;
	texture.m_yMax = p_height - 1;
	FUN_100674c0(p_pane, p_count, p_vertices, &texture, flags, g_unk0x1024e634);
}
#endif
