#include "faceshade.h"

#include "compat.h"
#include "decomp.h"
#include "face.h"
#include "fixeddiv.h"
#include "fixedfloat.h"
#include "fixedmul.h"
#include "objectanim.h"
#include "polydraw.h"
#include "ray.h"
#include "rendersettings.h"
#include "shape.h"
#include "transform.h"
#include "types.h"
#include "vertex.h"

// The background color the 3D view is cleared to.
// GLOBAL: MW2 0x100a5544
// GLOBAL: MW2GBL 0x100b5d1c
// GLOBAL: MW2PREMERCS 0x100b3c00
// GLOBAL: MW2MATROX 0x100a4940
// GLOBAL: MW23DFX 0x1024e410
// GLOBAL: MW2ATI 0x10182720
// GLOBAL: MW2S3 0x100771ac
// GLOBAL: MW2POWERVR 0x101ad704
MechS32 g_backgroundColor = 0;

// The sky's color (DrawSkyAndGround; the ground's is g_groundColor).
// GLOBAL: MW2 0x100a5548
// GLOBAL: MW2GBL 0x100b5d20
// GLOBAL: MW2PREMERCS 0x100b3c04
// GLOBAL: MW2MATROX 0x100a4944
// GLOBAL: MW23DFX 0x1024e414
// GLOBAL: MW2ATI 0x10182724
// GLOBAL: MW2S3 0x100771b0
// GLOBAL: MW2POWERVR 0x101ad708
MechS32 g_skyColor = 0xe0;

// The ground's color (DrawSkyAndGround; the sky's is g_skyColor).
// GLOBAL: MW2 0x100a554c
// GLOBAL: MW2GBL 0x100b5d24
// GLOBAL: MW2PREMERCS 0x100b3c08
// GLOBAL: MW2MATROX 0x100a4948
// GLOBAL: MW23DFX 0x1024e418
// GLOBAL: MW2ATI 0x10182728
// GLOBAL: MW2S3 0x100771b4
// GLOBAL: MW2POWERVR 0x101ad70c
MechS32 g_groundColor = 0xef;

// The horizon map's (LoadMapBitmap, from the world stream's hrzm record).
// GLOBAL: MW2 0x100a5550
// GLOBAL: MW2GBL 0x100b5d28
// GLOBAL: MW2PREMERCS 0x100b3c0c
// GLOBAL: MW2MATROX 0x100a494c
// GLOBAL: MW23DFX 0x1024e41c
// GLOBAL: MW2ATI 0x1018272c
// GLOBAL: MW2S3 0x100771b8
// GLOBAL: MW2POWERVR 0x101ad710
MechS32 g_horizonMapColor = 0xea;

// GLOBAL: MW2 0x100a5558
// GLOBAL: MW2GBL 0x100b5d30
// GLOBAL: MW2PREMERCS 0x100b3c14
// GLOBAL: MW2MATROX 0x100a4954
// GLOBAL: MW23DFX 0x1024e424
// GLOBAL: MW2ATI 0x10182734
// GLOBAL: MW2S3 0x100771c0
// GLOBAL: MW2POWERVR 0x101ad718
MechS32 g_unk0x100a5558 = -1;

// Set by the world stream (BwdExecuteStream): GetFaceColor brightens damaged shapes instead of
// dimming them.
// GLOBAL: MW2 0x100a555c
// GLOBAL: MW2GBL 0x100b5d34
// GLOBAL: MW2PREMERCS 0x100b3c18
// GLOBAL: MW2MATROX 0x100a4958
// GLOBAL: MW23DFX 0x1024e428
// GLOBAL: MW2ATI 0x10182738
// GLOBAL: MW2S3 0x100771c4
// GLOBAL: MW2POWERVR 0x101ad71c
MechS32 g_brightenDamage = 0;

// The eyepoint's ambient light (SelectEyepoint): ComputeShade's base shade, out of 0x80.
// GLOBAL: MW2 0x1010b540
// GLOBAL: MW2GBL 0x100e99f0
// GLOBAL: MW2PREMERCS 0x1017ba10
// GLOBAL: MW2MATROX 0x101d6960
// GLOBAL: MW23DFX 0x101b0ec0
// GLOBAL: MW2ATI 0x100e4ea0
// GLOBAL: MW2S3 0x100b1d00
// GLOBAL: MW2POWERVR 0x1010c3c0
MechS32 g_ambientLight;

MechS32 ComputeShade(MechS32 p_light, MechS32 p_value, MechScalar p_distance);

// Returns the color word of face p_face for the draw mode in bits 12-14 of p_color: its shade
// (ComputeShade, from the face's light and p_distance) with the color bits of p_color, or in the
// wireframe views (m_wireframe) a fixed color by the shape's type. Textured faces of the kinds in
// m_untexturedKinds are drawn in a flat color instead.
// The Matrox edition's lights its vertices instead (FUN_100689f5): it returns no shade, and
// draws untextured faces in mode 0xf000 (an animation's color) rather than 0x1000.
// FUNCTION: MW2 0x10036230
// FUNCTION: MW2GBL 0x10075be0
// FUNCTION: MW2PREMERCS 0x1005e380
// FUNCTION: MW2MATROX 0x10016b60
// FUNCTION: MW23DFX 0x1002a4b0
// FUNCTION: MW2ATI 0x1002a0c0
// FUNCTION: MW2S3 0x10047300
MechU32 GetFaceColor(Face* p_face, Vertex* p_vertices, MechU32 p_color, MechS32 p_distance)
{
#ifdef MW2_A3D
	MechU32 result;
	MechU32 kind;
	MechS32 mode;
	MechU32 shade;
	MechS32 value;
	MechU32 low;
	MechU32 high;
	MechS32 level;

	low = 0;
	value = 0;
	high = 0;
	shade = 0;
	mode = p_color & 0xf000;
	kind = p_face->m_shape->m_kind;
	if (g_renderSettings.m_wireframe) {
		if (g_renderSettings.m_wireframeColors == 1) {
			switch (p_face->m_shape->m_collisionType) {
			case 0:
				return 0xd;
			case 1:
				return 3;
			case 2:
				return 6;
			case 3:
				return 2;
			case 5:
				return 8;
			case 6:
				return 7;
			case 7:
				return 0xf;
			default:
				return 0xff;
			}
		}
		else if (g_renderSettings.m_wireframeColors == 2) {
			switch (p_face->m_shape->m_flags & 0x10f) {
			case 0:
				return 0xd;
			case 1:
				return 6;
			case 2:
				return 8;
			case 4:
				return 1;
			case 0x100:
				return 0xf;
			case 0x101:
				return 7;
			case 0x102:
				return 0xb;
			case 0x104:
				return 3;
			default:
				return 0xff;
			}
		}
		else if (kind & 0x200) {
			return 7;
		}
		else if (kind & 0x400) {
			return 0xb;
		}
		else if (kind & 0x100) {
			level = (p_face->m_shape->m_flags & 0xf0) >> 4;
			if (level < 1) {
				return 7;
			}
			else if (level < 12) {
				return 3;
			}
			else {
				return 0xb;
			}
		}
		else {
			return 8;
		}
	}

	switch (mode) {
	case 0:
		value = (p_color & 0xf0) >> 4;
		if (g_renderSettings.m_greyscale) {
			value >>= 2;
			high = 0xf0;
		}
		else {
			high = (p_color & 0xf00) >> 4;
		}

		p_color = high | value;
		return p_color;
	case 0x2000:
		result = (p_color & 0xff0) >> 4;
		return result | mode;
	case 0x3000:
		if (g_renderSettings.m_untexturedKinds) {
			if (kind & g_renderSettings.m_untexturedKinds) {
				mode = 0xf000;
				low = (p_color & 0xff0) >> 4;
			}
			else {
				return p_color;
			}
		}
		else {
			return p_color;
		}
		break;
	case 0x5000:
	case 0x6000:
	case 0x7000:
	case 0x8000:
	case 0x9000:
	case 0xa000:
	case 0xb000:
		value = 0xff;
		if (g_renderSettings.m_untexturedKinds) {
			if ((g_renderSettings.m_untexturedKinds & 0x100) && ((kind & 0x100) || (kind & 0xf0) == 0x50)) {
				mode = 0xf000;
				low = p_color & 0xff;
			}
			else if (kind & g_renderSettings.m_untexturedKinds) {
				mode = 0xf000;
				low = p_color & 0xff;
			}
			else {
				low = p_color & 0xff;
			}
		}
		else {
			low = p_color & 0xff;
		}
		break;
	default:
		break;
	}

	if (mode <= 0x4000U) {
		if (g_renderSettings.m_greyscale) {
			high = 0xf0;
		}
		else {
			high = (p_color & 0xf00) >> 4;
		}
	}

	result = shade | high | low | mode;
	return result;
#else
	MechU32 low;
	MechU32 high;
	MechS32 shade;
	MechS32 mode;
	MechU32 kind;
	MechS32 value;
	MechU32 result;
	MechS32 level;
	MechS32 detail;

	low = 0;
	shade = -1;
#ifdef MW2_SHOT_TRACERS
	mode = p_color & 0xf000;
#else
	mode = p_color & 0x7000;
#endif
	kind = p_face->m_shape->m_kind;
	if (g_renderSettings.m_wireframe) {
		if (g_renderSettings.m_wireframeColors == 1) {
			switch (p_face->m_shape->m_collisionType) {
			case 0:
				return 0xd;
			case 1:
				return 3;
			case 2:
				return 6;
			case 3:
				return 2;
			case 5:
				return 8;
			case 6:
				return 7;
			case 7:
				return 0xf;
			default:
				return 0xff;
			}
		}
		else if (g_renderSettings.m_wireframeColors == 2) {
			switch (p_face->m_shape->m_flags & 0x10f) {
			case 0:
				return 0xd;
			case 1:
				return 6;
			case 2:
				return 8;
			case 4:
				return 1;
			case 0x100:
				return 0xf;
			case 0x101:
				return 7;
			case 0x102:
				return 0xb;
			case 0x104:
				return 3;
			default:
				return 0xff;
			}
		}
		else if (kind & 0x200) {
			return 7;
		}
		else if (kind & 0x400) {
			return 0xb;
		}
		else if (kind & 0x100) {
			level = (p_face->m_shape->m_flags & 0xf0) >> 4;
			if (level < 1) {
				return 7;
			}
			else if (level < 12) {
				return 3;
			}
			else {
				return 0xb;
			}
		}
		else {
			return 8;
		}
	}

	switch (mode) {
	case 0:
		value = (p_color & 0xf0) >> 4;
		if (g_renderSettings.m_greyscale) {
			value >>= 2;
			high = 0xf0;
		}
		else {
			high = (p_color & 0xf00) >> 4;
		}

		p_color = high | value;
		return p_color;
	case 0x2000:
		result = (p_color & 0xff0) >> 4;
		return result | mode;
	case 0x3000:
		if (g_renderSettings.m_untexturedKinds) {
			if (kind & g_renderSettings.m_untexturedKinds) {
				mode = 0x1000;
				value = p_color & 0xf0;
			}
			else {
				return p_color;
			}
		}
		else {
			return p_color;
		}
		break;
	case 0x5000:
	case 0x6000:
	case 0x7000:
		value = 0xff;
		if (g_renderSettings.m_untexturedKinds) {
			if ((g_renderSettings.m_untexturedKinds & 0x100) && ((kind & 0x100) || (kind & 0xf0) == 0x50)) {
				mode = 0x1000;
				value = 0xa0;
			}
			else if (kind & g_renderSettings.m_untexturedKinds) {
				mode = 0x1000;
				if (kind & 0x200) {
					value = 0xd0;
				}
				else if (kind & 0x400) {
					value = 0xd0;
				}
				else {
					value = 0xd0;
				}
			}
			else {
				low = p_color & 0xff;
			}
		}
		else {
			low = p_color & 0xff;
		}
		break;
#ifdef MW2_SHOT_TRACERS
	case 0x8000:
		// An effect's face (premercs/tracers.c), which DrawScenePolygon hands to the effect.
		return p_color;
		break;
#endif
	default:
		value = p_color & 0xff;
		break;
	}

	shade = ComputeShade(GetFaceShade(p_face, p_vertices), value, p_distance);
	if ((kind & 0x100) || (kind & 0xf0) == 0x50) {
		detail = (p_face->m_shape->m_flags & 0xf0) >> 4;
		if (detail > 0) {
			if (g_brightenDamage) {
				shade += FixedMul16(detail, FixedDiv16(15 - shade, 15));
			}
			else {
				detail = (16 - detail) << 12;
				shade = FixedMul16(detail, shade) & 0xf;
			}
		}
	}

	if (mode == 0x7000 || mode == 0x5000 || mode == 0x6000) {
		shade <<= 8;
		high = 0;
	}
	else if (g_renderSettings.m_greyscale) {
		high = 0xf0;
	}
	else {
		high = (p_color & 0xf00) >> 4;
	}

	result = shade | high | low | mode;
	return result;
#endif
}

// Returns a shade from 0 to 15 for a light level p_light (out of 0x80) and a brightness
// p_value, dimmed with the distance p_distance.
// FUNCTION: MW2 0x100367c5
// FUNCTION: MW2GBL 0x10076175
// FUNCTION: MW2PREMERCS 0x1005e92f
// FUNCTION: MW2MATROX 0x10017042
// FUNCTION: MW23DFX 0x1002a810
MechS32 ComputeShade(MechS32 p_light, MechS32 p_value, MechScalar p_distance)
{
	MechS32 shade;

	shade = (((0x80 - g_ambientLight) * p_light >> 7) + g_ambientLight) * (p_value >> 1) / 0x440;
	if (g_renderSettings.m_fadeDistance) {
		shade -= (MechS32) FIXED_SHL(p_distance, 4) / g_renderSettings.m_fadeDistance >> 4;
	}

	if (shade < 1) {
		shade = 0;
	}
	else if (shade > 15) {
		shade = 15;
	}

	return shade;
}

// Switches the texture maps of the shape kinds in p_flags on or off (the TOGGLE_..._TEXT_MAPS
// keys).
// FUNCTION: MW2 0x10036853
// FUNCTION: MW2GBL 0x10076203
// FUNCTION: MW2PREMERCS 0x1005e9bd
// FUNCTION: MW2MATROX 0x100170d8
// FUNCTION: MW23DFX 0x1002a880
// FUNCTION: MW2ATI 0x1002a420
// FUNCTION: MW2S3 0x10047660
// FUNCTION: MW2POWERVR 0x100269f0
void ToggleTextureMaps(MechU32 p_flags)
{
	g_renderSettings.m_untexturedKinds ^= p_flags;
}

// FUNCTION: MW2 0x10036867
// FUNCTION: MW2GBL 0x10076217
// FUNCTION: MW2PREMERCS 0x1005e9d1
// FUNCTION: MW2MATROX 0x100170ec
// FUNCTION: MW23DFX 0x1002a890
// FUNCTION: MW2ATI 0x1002a430
// FUNCTION: MW2S3 0x10047670
// FUNCTION: MW2POWERVR 0x10026a00
MechS32 AreTextureMapsOn(MechU32 p_flags)
{
	return !(p_flags & g_renderSettings.m_untexturedKinds);
}

// FUNCTION: MW2 0x10036891
// FUNCTION: MW2GBL 0x10076241
// FUNCTION: MW2PREMERCS 0x1005e9fb
// FUNCTION: MW2MATROX 0x10017116
// FUNCTION: MW23DFX 0x1002a8a0
// FUNCTION: MW2ATI 0x1002a440
// FUNCTION: MW2S3 0x10047680
// FUNCTION: MW2POWERVR 0x10026a10
void EnableTextureMaps(MechU32 p_flags, MechS32 p_enable)
{
	if (p_enable) {
		g_renderSettings.m_untexturedKinds &= ~p_flags;
	}
	else {
		g_renderSettings.m_untexturedKinds |= p_flags;
	}
}

// The display detail setting: textures with perspective correction.
// FUNCTION: MW2 0x100368bf
// FUNCTION: MW2GBL 0x1007626f
// FUNCTION: MW2PREMERCS 0x1005ea29
// FUNCTION: MW2MATROX 0x10017144
// FUNCTION: MW23DFX 0x1002a8c0
// FUNCTION: MW2ATI 0x1002a460
// FUNCTION: MW2S3 0x100476a0
// FUNCTION: MW2POWERVR 0x10026a30
MechS32 ArePerspectiveTexturesOn(undefined4 p_unk0x00)
{
	return !g_renderSettings.m_affineTextures;
}

// FUNCTION: MW2 0x100368e8
// FUNCTION: MW2GBL 0x10076298
// FUNCTION: MW2PREMERCS 0x1005ea52
// FUNCTION: MW2MATROX 0x1001716d
// FUNCTION: MW23DFX 0x1002a8d0
// FUNCTION: MW2ATI 0x1002a470
// FUNCTION: MW2S3 0x100476b0
// FUNCTION: MW2POWERVR 0x10026a40
void EnablePerspectiveTextures(undefined4 p_unk0x00, MechS32 p_enable)
{
	g_renderSettings.m_affineTextures = !p_enable;
}
