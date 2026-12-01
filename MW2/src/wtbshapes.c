/* Builds shapes from "WTBO" shape records: the vertices, scaled and offset by the settings
   here, the faces with their mapped ids, and the objects that carry the shapes. */
#include "wtbshapes.h"

#include "collision.h"
#include "decomp.h"
#include "fixedfloat.h"
#include "object.h"
#include "players.h"
#include "shape.h"
#include "shapelists.h"
#include "team.h"
#include "types.h"
#include "wtbface.h"
#include "wtbheader.h"
#include "wtbvertex.h"
#ifdef MW2_VERTEX_SHADING
#include "face.h"
#include "model.h"
#include "vertex.h"
#endif

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

// GLOBAL: MW2 0x1009de38
// GLOBAL: MW2GBL 0x10098ca0
// GLOBAL: MW2PREMERCS 0x100a7e38
// GLOBAL: MW2MATROX 0x100a0414
// GLOBAL: MW23DFX 0x10248544
// GLOBAL: MW2ATI 0x1017c4ec
// GLOBAL: MW2S3 0x1005f5cc
// GLOBAL: MW2POWERVR 0x101a749c
const MechS32 g_wtbTag = 0x4f425457;

// GLOBAL: MW2 0x100ba65c
// GLOBAL: MW2GBL 0x100af618
// GLOBAL: MW2PREMERCS 0x100bfa4c
// GLOBAL: MW2MATROX 0x100a55d4
// GLOBAL: MW23DFX 0x1025a5c8
// GLOBAL: MW2ATI 0x1018e8c0
// GLOBAL: MW2S3 0x100771c8
// GLOBAL: MW2POWERVR 0x101b9ba8
MechS32 g_shapeLoadError = 0;

// GLOBAL: MW2 0x100ba660
// GLOBAL: MW2GBL 0x100af61c
// GLOBAL: MW2PREMERCS 0x100bfa50
// GLOBAL: MW2MATROX 0x100a55d8
// GLOBAL: MW23DFX 0x1025a5cc
// GLOBAL: MW2ATI 0x1018e8c4
// GLOBAL: MW2S3 0x100771cc
// GLOBAL: MW2POWERVR 0x101b9bac
MechS32 g_unk0x100ba660 = 0;

// GLOBAL: MW2 0x100ba664
// GLOBAL: MW2GBL 0x100af620
// GLOBAL: MW2PREMERCS 0x100bfa54
// GLOBAL: MW2MATROX 0x100a55dc
// GLOBAL: MW23DFX 0x1025a5d0
// GLOBAL: MW2ATI 0x1018e8c8
// GLOBAL: MW2S3 0x100771d0
// GLOBAL: MW2POWERVR 0x101b9bb0
MechS32 g_unk0x100ba664 = 0;

// GLOBAL: MW2 0x100ba668
// GLOBAL: MW2GBL 0x100af624
// GLOBAL: MW2PREMERCS 0x100bfa58
// GLOBAL: MW2MATROX 0x100a55e0
// GLOBAL: MW23DFX 0x1025a5d4
// GLOBAL: MW2ATI 0x1018e8cc
// GLOBAL: MW2S3 0x100771d4
// GLOBAL: MW2POWERVR 0x101b9bb4
MechScalar g_shapeOffsetX = 0;

// GLOBAL: MW2 0x100ba66c
// GLOBAL: MW2GBL 0x100af628
// GLOBAL: MW2PREMERCS 0x100bfa5c
// GLOBAL: MW2MATROX 0x100a55e4
// GLOBAL: MW23DFX 0x1025a5d8
// GLOBAL: MW2ATI 0x1018e8d0
// GLOBAL: MW2S3 0x100771d8
// GLOBAL: MW2POWERVR 0x101b9bb8
MechScalar g_shapeOffsetY = 0;

// GLOBAL: MW2 0x100ba670
// GLOBAL: MW2GBL 0x100af62c
// GLOBAL: MW2PREMERCS 0x100bfa60
// GLOBAL: MW2MATROX 0x100a55e8
// GLOBAL: MW23DFX 0x1025a5dc
// GLOBAL: MW2ATI 0x1018e8d4
// GLOBAL: MW2S3 0x100771dc
// GLOBAL: MW2POWERVR 0x101b9bbc
MechScalar g_shapeOffsetZ = 0;

// GLOBAL: MW2 0x100ba674
// GLOBAL: MW2GBL 0x100af630
// GLOBAL: MW2PREMERCS 0x100bfa64
// GLOBAL: MW2MATROX 0x100a55ec
// GLOBAL: MW23DFX 0x1025a5e0
// GLOBAL: MW2ATI 0x1018e8d8
// GLOBAL: MW2S3 0x100771e0
// GLOBAL: MW2POWERVR 0x101b9bc0
MechScalar g_shapeScaleX = 1;

// GLOBAL: MW2 0x100ba678
// GLOBAL: MW2GBL 0x100af634
// GLOBAL: MW2PREMERCS 0x100bfa68
// GLOBAL: MW2MATROX 0x100a55f0
// GLOBAL: MW23DFX 0x1025a5e4
// GLOBAL: MW2ATI 0x1018e8dc
// GLOBAL: MW2S3 0x100771e4
// GLOBAL: MW2POWERVR 0x101b9bc4
MechScalar g_shapeScaleY = 1;

// GLOBAL: MW2 0x100ba67c
// GLOBAL: MW2GBL 0x100af638
// GLOBAL: MW2PREMERCS 0x100bfa6c
// GLOBAL: MW2MATROX 0x100a55f4
// GLOBAL: MW23DFX 0x1025a5e8
// GLOBAL: MW2ATI 0x1018e8e0
// GLOBAL: MW2S3 0x100771e8
// GLOBAL: MW2POWERVR 0x101b9bc8
MechScalar g_shapeScaleZ = 1;

// GLOBAL: MW2 0x100ba680
// GLOBAL: MW2GBL 0x100af63c
// GLOBAL: MW2PREMERCS 0x100bfa70
// GLOBAL: MW2MATROX 0x100a55f8
// GLOBAL: MW23DFX 0x1025a5ec
// GLOBAL: MW2ATI 0x1018e8e4
// GLOBAL: MW2S3 0x100771ec
// GLOBAL: MW2POWERVR 0x101b9bcc
MechU32 g_shapeFlags = 0;

// GLOBAL: MW2 0x100ba684
// GLOBAL: MW2GBL 0x100af640
// GLOBAL: MW2PREMERCS 0x100bfa74
// GLOBAL: MW2MATROX 0x100a55fc
// GLOBAL: MW23DFX 0x1025a5f0
// GLOBAL: MW2ATI 0x1018e8e8
// GLOBAL: MW2S3 0x100771f0
// GLOBAL: MW2POWERVR 0x101b9bd0
MechU32 g_faceIdCount = 0;

// GLOBAL: MW2 0x100ba688
// GLOBAL: MW2GBL 0x100af644
// GLOBAL: MW2PREMERCS 0x100bfa78
// GLOBAL: MW2MATROX 0x100a5600
// GLOBAL: MW23DFX 0x1025a5f4
// GLOBAL: MW2ATI 0x1018e8ec
// GLOBAL: MW2S3 0x100771f4
// GLOBAL: MW2POWERVR 0x101b9bd4
MechS32 g_subShapeCollisionType = 4;

// GLOBAL: MW2 0x100ba68c
// GLOBAL: MW2MATROX 0x100a5604
MechS32 g_unk0x100ba68c = 0;

// GLOBAL: MW2 0x100bfabc
// GLOBAL: MW2GBL 0x100ba118
// GLOBAL: MW2PREMERCS 0x100cc908
// GLOBAL: MW2MATROX 0x100c1e94
// GLOBAL: MW23DFX 0x1007dc34
// GLOBAL: MW2ATI 0x10072c34
// GLOBAL: MW2S3 0x1007f154
// GLOBAL: MW2POWERVR 0x10070c7c
static MechS32 g_shapeHasObject;

// GLOBAL: MW2 0x100bfac0
// GLOBAL: MW2GBL 0x100ba11c
// GLOBAL: MW2PREMERCS 0x100cc90c
// GLOBAL: MW2MATROX 0x100c1e98
// GLOBAL: MW23DFX 0x1007dc38
// GLOBAL: MW2ATI 0x10072c38
// GLOBAL: MW2S3 0x1007f158
// GLOBAL: MW2POWERVR 0x10070c80
static MechU32* g_faceIds;

// GLOBAL: MW2 0x100bfac4
// GLOBAL: MW2GBL 0x100ba120
// GLOBAL: MW2PREMERCS 0x100cc910
// GLOBAL: MW2MATROX 0x100c1e90
// GLOBAL: MW23DFX 0x1007dc30
// GLOBAL: MW2ATI 0x10072c30
// GLOBAL: MW2S3 0x1007f15c
// GLOBAL: MW2POWERVR 0x10070c78
static MechS32 g_shapeHasKey;

// The owner whose team colour LoadShapes gives a shape's faces (MapFaceId), while m_set is set: a
// player (m_kind 0x100) or a game thing (0x200). One object: the optimized editions reload what
// LoadStaticObject read before storing to it (entry->m_thing) and store entry->m_shape before
// clearing m_set, as they do around a store to a struct member but not to a scalar global.
// GLOBAL: MW2 0x100bfd40
// GLOBAL: MW2GBL 0x100e98b0
// GLOBAL: MW2PREMERCS 0x10156d10
// GLOBAL: MW2MATROX 0x101d68f0
// GLOBAL: MW23DFX 0x101597b0
// GLOBAL: MW2ATI 0x1008d7c0
// GLOBAL: MW2S3 0x1007f3d0
// GLOBAL: MW2POWERVR 0x10083da0
ShapeOwner g_shapeOwner;

// FUNCTION: MW2 0x1007f140
// FUNCTION: MW2GBL 0x100436f0
// FUNCTION: MW2PREMERCS 0x1007cd70
// FUNCTION: MW2MATROX 0x10025230
// FUNCTION: MW23DFX 0x10042060
void SetFaceIds(MechU32* p_ids, MechU32 p_count)
{
	g_faceIds = p_ids;
	g_faceIdCount = p_count;
}

// FUNCTION: MW2 0x1007f15b
// FUNCTION: MW2GBL 0x1004370b
// FUNCTION: MW2PREMERCS 0x1007cd8b
// FUNCTION: MW2MATROX 0x1002524b
// FUNCTION: MW23DFX 0x10042070
// FUNCTION: MW2ATI 0x1003fc10
// FUNCTION: MW2S3 0x10047c20
// FUNCTION: MW2POWERVR 0x1003a970
void SetShapeOffset(MechS32 p_x, MechS32 p_y, MechS32 p_z)
{
	g_shapeOffsetX = p_x;
	g_shapeOffsetY = p_y;
	g_shapeOffsetZ = p_z;
}

// FUNCTION: MW2 0x1007f17e
// FUNCTION: MW2GBL 0x1004372e
// FUNCTION: MW2PREMERCS 0x1007cdae
// FUNCTION: MW2MATROX 0x10025286
// FUNCTION: MW23DFX 0x100420b0
// FUNCTION: MW2ATI 0x1003fc50
// FUNCTION: MW2S3 0x10047c60
// FUNCTION: MW2POWERVR 0x1003a9b0
void SetShapeScale(MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
#ifdef MW2_FLOAT_SCALARS
	if ((MechFloat) fabs(p_x) >= 1e-07f) {
		g_shapeScaleX = p_x;
	}
	else {
		g_shapeScaleX = 1;
	}

	if ((MechFloat) fabs(p_y) >= 1e-07f) {
		g_shapeScaleY = p_y;
	}
	else {
		g_shapeScaleY = 1;
	}

	if ((MechFloat) fabs(p_z) >= 1e-07f) {
		g_shapeScaleZ = p_z;
	}
	else {
		g_shapeScaleZ = 1;
	}
#else
	g_shapeScaleX = p_x;
	if (!g_shapeScaleX) {
		g_shapeScaleX = 1;
	}

	g_shapeScaleY = p_y;
	if (!g_shapeScaleY) {
		g_shapeScaleY = 1;
	}

	g_shapeScaleZ = p_z;
	if (!g_shapeScaleZ) {
		g_shapeScaleZ = 1;
	}
#endif
}

// FUNCTION: MW2 0x1007f1e6
// FUNCTION: MW2GBL 0x10043796
// FUNCTION: MW2PREMERCS 0x1007ce16
// FUNCTION: MW2MATROX 0x10025318
// FUNCTION: MW23DFX 0x10042130
// FUNCTION: MW2ATI 0x1003fcd0
// FUNCTION: MW2S3 0x10047ce0
// FUNCTION: MW2POWERVR 0x1003aa30
void SetShapeFlags(MechU32 p_flags)
{
	g_shapeFlags = p_flags;
}

// Reads the shape records from p_offset up to p_size; the first becomes the shape, the others
// its levels of detail.
// FUNCTION: MW2 0x1007f1f9
// FUNCTION: MW2GBL 0x100437a9
// FUNCTION: MW2PREMERCS 0x1007ce29
// FUNCTION: MW2MATROX 0x1002532b
// FUNCTION: MW23DFX 0x100428c0
// FUNCTION: MW2ATI 0x10040460
// FUNCTION: MW2S3 0x10047cf0
// FUNCTION: MW2POWERVR 0x1003b1c0
Shape* LoadShapes(MechU8* p_data, MechS32* p_offset, MechS32 p_size, SceneObject* p_parent)
{
	Shape* next;
	Shape* shape;
	MechS32 count;

	shape = NULL;
	next = NULL;
	count = 0;
	g_shapeLoadError = 0;

	if (*p_offset < p_size && LoadShapeRecord(p_data, p_offset, &shape, p_parent, &count) == 0) {
		next = shape;
		while (*p_offset < p_size && LoadShapeRecord(p_data, p_offset, &next, p_parent, &count) == 0) {
			if (next) {
				SetShapeLoadFlags(next, g_shapeFlags);
			}
		}
	}

	if (shape) {
		SetShapeLoadFlags(shape, g_shapeFlags);
	}

	return shape;
}

// FUNCTION: MW2 0x1007f2d5
// FUNCTION: MW2GBL 0x10043885
// FUNCTION: MW2PREMERCS 0x1007cf05
// FUNCTION: MW2MATROX 0x10025407
// FUNCTION: MW2S3 0x10047da0
MechS32 LoadShapeRecord(MechU8* p_data, MechS32* p_offset, Shape** p_shape, SceneObject* p_parent, MechS32* p_count)
{
	MechS32 checksum;
	MechU16* indices;
	MechScalar key;
	MechS32 facesSize;
	MechS32 vertexCount;
	MechU8* extra;
	MechS32 extraSize;
	SceneObject* obj;
	WtbVertex* vertices;
	MechS32 id;
#ifdef MW2_FLOAT_SCALARS
	MechFloat u;
#else
	MechS32 u;
#endif
	MechS32 count;
	MechScalar x;
#ifdef MW2_FLOAT_SCALARS
	MechFloat v;
#else
	MechS32 v;
#endif
	MechChar name[40];
	WtbVertex* vertex;
	struct Face* polygon;
	MechS32 j;
	MechScalar z;
	MechU8* record;
	WtbHeader* header;
	MechS32 i;
	MechScalar y;
	MechU8* faces;
	MechU8* face;
	MechS32 size;
	MechChar* suffix;
#ifdef MW2_VERTEX_SHADING
	MechFloat red;
	MechFloat green;
	MechFloat blue;
	MechFloat normalX;
	MechFloat normalY;
	MechFloat normalZ;
	struct Face* modelFace;
	Vertex* modelVertices;
	Vertex* modelVertex;
#endif

#ifndef MW2_ACCEL
	key = 0;
#endif
	checksum = 0;
	if (!*p_shape) {
		g_shapeHasObject = 0;
		g_shapeHasKey = 0;
		g_unk0x100ba660 = 0;
		g_unk0x100ba664 = 0;
	}

	record = p_data + *p_offset;
	header = (WtbHeader*) record;
	if (header->m_tag != g_wtbTag) {
		g_shapeLoadError = -2;
		return -1;
	}

	if (header->m_flags & 0x2000) {
		g_shapeHasObject = 1;
	}
	else if (header->m_flags & 0x1000) {
		g_shapeHasKey = 1;
	}

	switch (header->m_flags & ~0x3000) {
	case 1:
		g_unk0x100ba660 = 0;
		g_unk0x100ba664 = 1;
		break;
	case 2:
		g_unk0x100ba664 = 0;
		g_unk0x100ba660 = 1;
		break;
	default:
		g_unk0x100ba660 = g_unk0x100ba664 = 0;
		break;
	}

#ifdef MW2_WTB_NEGATED_NAMES
	if ((MechU8) header->m_name[0] > 0x80) {
#else
	if (header->m_name[0] > 0x80) {
#endif
		for (i = 0; i < 16; i++) {
			j = header->m_name[i];
			j = 0x100 - j;
			header->m_name[i] = j;
		}
	}

	strncpy(name, header->m_name, 16);
	key = 0;
	if (g_shapeHasKey && (suffix = strchr(name, '_')) != NULL) {
		*suffix = '\0';
		suffix++;
		if (isdigit(*suffix)) {
#ifdef MW2_FLOAT_SCALARS
			key = atof(suffix);
#else
			key = atol(suffix);
#endif
		}
	}

	vertices = (WtbVertex*) (record + sizeof(WtbHeader));
	faces = (MechU8*) (vertices + header->m_vertexCount);
	face = faces;
	extraSize = 0;
	i = header->m_faceCount;
	while (i--) {
		count = ((WtbFace*) face)->m_count;
		if (count > 4) {
#ifdef MW2_VERTEX_SHADING
			size = 0x2e;
#else
			size = 0x12;
#endif
		}
		else {
#ifdef MW2_VERTEX_SHADING
			size = 0x28;
#else
			size = 0xc;
#endif
		}

		extraSize += count * 4;
		face += size;
	}

	if (g_shapeHasObject) {
		vertexCount = header->m_vertexCount - 1;
	}
	else {
		vertexCount = header->m_vertexCount;
	}

	if (!*p_shape || g_shapeHasObject) {
		*p_shape = CreateShape(vertexCount, header->m_faceCount, extraSize, (void**) &extra);
		if (!*p_shape) {
			g_shapeLoadError = -2;
			return -1;
		}

		SetModelKey(*p_shape, key);
	}
	else if (g_shapeHasKey && !AddModel(*p_shape, key, vertexCount, header->m_faceCount, extraSize, (void**) &extra)) {
		g_shapeLoadError = -2;
		return -1;
	}

	for (i = 0; i < header->m_vertexCount; i++) {
		vertex = &vertices[i];
		x = vertex->m_x;
		y = vertex->m_y;
		z = vertex->m_z;
#ifdef MW2_VERTEX_SHADING
		u = vertex->m_texture.m_uv[0];
		v = vertex->m_texture.m_uv[1];
		red = vertex->m_texture.m_bytes[1];
		green = vertex->m_texture.m_bytes[2];
		blue = vertex->m_texture.m_bytes[3];
		normalX = -vertex->m_normalX;
		normalY = -vertex->m_normalY;
		normalZ = -vertex->m_normalZ;
		if (i < vertexCount) {
			AddShapeVertex(
				*p_shape,
				x * g_shapeScaleX + g_shapeOffsetX,
				y * g_shapeScaleY + g_shapeOffsetY,
				z * g_shapeScaleZ + g_shapeOffsetZ,
				u,
				v,
				red,
				green,
				blue,
				normalX,
				normalY,
				normalZ
			);
		}

		checksum += vertex->m_x;
		checksum += vertex->m_y;
		checksum += vertex->m_z;
		checksum += vertex->m_texture.m_uv[0];
		checksum += vertex->m_texture.m_uv[1];
#else
		u = vertex->m_u;
		v = vertex->m_v;
		if (i < vertexCount) {
			AddShapeVertex(
				*p_shape,
				x * g_shapeScaleX + g_shapeOffsetX,
				y * g_shapeScaleY + g_shapeOffsetY,
				z * g_shapeScaleZ + g_shapeOffsetZ,
				u,
				v
			);
		}

		checksum += vertex->m_x;
		checksum += vertex->m_y;
		checksum += vertex->m_z;
		checksum += vertex->m_u;
		checksum += vertex->m_v;
#endif
		checksum = checksum % 0x100000;
	}

	face = faces;
	facesSize = 0;
	for (i = 0; i < header->m_faceCount; i++) {
		count = ((WtbFace*) face)->m_count;
		if (count > 4) {
#ifdef MW2_VERTEX_SHADING
			size = 0x2e;
#else
			size = 0x12;
#endif
		}
		else {
#ifdef MW2_VERTEX_SHADING
			size = 0x28;
#else
			size = 0xc;
#endif
		}

		id = MapFaceId(((WtbFace*) face)->m_id);
#ifdef MW2_POWERVR
		polygon = AddShapeFace(*p_shape, id, extra, count, ((WtbFace*) face)->m_indices);
#else
		polygon = AddShapeFace(*p_shape, id, extra);
#endif
		if (!polygon) {
			g_shapeLoadError = -9;
			return -1;
		}

#ifdef MW2_VERTEX_SHADING
		polygon->m_modelNormalX = polygon->m_normal[0] = -((WtbFace*) face)->m_normalX;
		polygon->m_modelNormalY = polygon->m_normal[1] = -((WtbFace*) face)->m_normalY;
		polygon->m_modelNormalZ = polygon->m_normal[2] = -((WtbFace*) face)->m_normalZ;
#endif

		extra += count * 4;
		indices = ((WtbFace*) face)->m_indices;
		for (j = 0; j < count; j++) {
#ifndef MW2_POWERVR
			AddShapeFaceIndex(*p_shape, polygon, indices[j]);
#endif
			checksum += indices[j];
		}

		for (j = count; j < 4; j++) {
			checksum += indices[j];
		}

		checksum += ((WtbFace*) face)->m_id;
		checksum += count;
		checksum = checksum % 0x100000;
#ifdef MW2_VERTEX_SHADING
		// Faces of draw mode 4 give their vertices the record's three bytes.
		modelFace = (struct Face*) ((MechU8*) (*p_shape)->m_model + (*p_shape)->m_model->m_faceOffset) + i;
		if ((modelFace->m_color & 0xf000) == 0x4000) {
			modelVertices = (Vertex*) ((*p_shape)->m_model + 1);
			for (j = 0; j < modelFace->m_indexCount; j++) {
				modelVertex = &modelVertices[((MechU8*) modelFace)[modelFace->m_indexOffset + j]];
				modelVertex->m_red = ((WtbFace*) face)->m_bytes[0];
				modelVertex->m_green = ((WtbFace*) face)->m_bytes[1];
				modelVertex->m_blue = ((WtbFace*) face)->m_bytes[2];
			}
		}
#endif
		facesSize += size;
		face += size;
	}

	*p_offset = *p_offset + sizeof(WtbHeader);
	*p_offset += header->m_vertexCount * sizeof(WtbVertex);
	*p_offset += facesSize;

	if (header->m_checksum != checksum) {
		g_shapeLoadError = -2;
		return -1;
	}

	ComputeNormalsAndBounds(*p_shape);
	g_shapeLoadError = 0;

	if (g_shapeHasObject) {
		if ((!p_parent || (obj = GetObjChild(p_parent, *p_count)) == NULL) &&
			(obj = CreateObj(p_parent, 0x14)) == NULL) {
			g_shapeLoadError = -2;
			return -1;
		}

		if (obj->m_shape && (obj = CreateObj(p_parent, 0xc)) == NULL) {
			g_shapeLoadError = -2;
			return -1;
		}

		SetObjPosition(obj, vertex->m_x, vertex->m_y, vertex->m_z);
		SetObjShape(obj, *p_shape);
		SetShapeObject(*p_shape, obj);
		UpdateObj(obj);
		if (*p_count) {
			AddSceneShape(*p_shape);
			SetShapeCollisionType(*p_shape, g_subShapeCollisionType);
			SetShapeKind(*p_shape, 0x50);
		}

		(*p_count)++;
	}

	return 0;
}

// Maps a face id: ids 0 and 0x14 take the team colour of g_shapeOwner while its m_set is
// set (in the early Mercenaries build ids 0, 2, 4, 6, 0xa and 0xc add 1 for a team on a side,
// and 0x3f the colour); ids with bit 15 index g_faceIds.
// FUNCTION: MW2 0x1007fae3
// FUNCTION: MW2GBL 0x10044090
// FUNCTION: MW2PREMERCS 0x1007d710
// FUNCTION: MW2MATROX 0x10025e94
MechU32 MapFaceId(MechU32 p_id)
{
	MechS32 team;
	MechS32 offset;

	offset = 0;
#ifdef MW2_FACE_SIDE_COLORS
	if (g_shapeOwner.m_set) {
		if ((p_id & 0xff) == 0 || (p_id & 0xff) == 2 || (p_id & 0xff) == 4 || (p_id & 0xff) == 6 ||
			(p_id & 0xff) == 0xa || (p_id & 0xff) == 0xc) {
			if (g_shapeOwner.m_kind == 0x100) {
				team = g_players[g_shapeOwner.m_id]->m_team;
				if (g_teams[team].m_side) {
					offset = 1;
				}
			}
			else if (g_gameThings[g_shapeOwner.m_id].m_affiliation != -1) {
				offset = g_gameThings[g_shapeOwner.m_id].m_affiliation;
			}

			p_id += offset;
			return p_id;
		}
		else if ((p_id & 0xff) == 0x3f) {
			if (g_shapeOwner.m_kind == 0x100) {
				team = g_players[g_shapeOwner.m_id]->m_team;
				offset = g_teams[team].m_affiliation;
			}
			else if (g_gameThings[g_shapeOwner.m_id].m_affiliation != -1) {
				offset = g_gameThings[g_shapeOwner.m_id].m_affiliation;
			}

			p_id += offset;
			return p_id;
		}
	}
#else
	if (g_shapeOwner.m_set && ((p_id & 0xff) == 0 || (p_id & 0xff) == 0x14)) {
		if (g_shapeOwner.m_kind == 0x100) {
			team = g_players[g_shapeOwner.m_id]->m_team;
			offset = g_teams[team].m_affiliation;
		}
		else if (g_gameThings[g_shapeOwner.m_id].m_affiliation != -1) {
			offset = g_gameThings[g_shapeOwner.m_id].m_affiliation;
		}

		p_id += offset;
#ifndef MW2_FACE_KIND_BIT15
		return p_id;
#endif
	}
#endif

#ifdef MW2_FACE_KIND_BIT15
	return p_id;
#else
	if (!(p_id & 0x8000)) {
		return p_id;
	}

	p_id &= 0x7fff;
	if (!g_faceIds) {
		return p_id;
	}

	if (p_id > g_faceIdCount) {
		return p_id;
	}

	return g_faceIds[p_id];
#endif
}
