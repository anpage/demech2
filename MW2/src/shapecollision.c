#include "shapecollision.h"

#include "boundbox.h"
#include "collision.h"
#include "decomp.h"
#include "face.h"
#include "fixedfloat.h"
#ifdef MW2_COLLISION_TRANSFORMS_MODELS
#include "object.h"
#endif
#include "quadtree.h"
#include "ray.h"
#include "shape.h"
#include "shapegeom.h"
#include "types.h"
#include "vertex.h"

/* The collision tests of the shape types (collision.c's g_shapeCollisionFns): a point or a
   ray against a shape's bounding box, its floor or ceiling faces, or the quadtree of a
   terrain shape. Each hit leaves the surface normal in g_hitNormal. */

// GLOBAL: MW2 0x100ad43c
// GLOBAL: MW2GBL 0x1009f0dc
// GLOBAL: MW2PREMERCS 0x100b0b90
// GLOBAL: MW2MATROX 0x100aa374
MechS32 g_rayBoxEntryBehind = 0;

// FUNCTION: MW2 0x100699a0
// FUNCTION: MW2GBL 0x1001b260
// FUNCTION: MW2PREMERCS 0x1002dd00
// FUNCTION: MW2MATROX 0x10052170
// FUNCTION: MW23DFX 0x1000d1b0
// FUNCTION: MW2ATI 0x1000d920
// FUNCTION: MW2S3 0x1001e870
// FUNCTION: MW2POWERVR 0x1000c4e0
MechS32 TestPointInBox(Shape* p_shape, MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
	MechS32 inColumn;
	MechScalar top;
	MechS32 inside;

	ClassifyPointInBox(p_shape, p_x, p_y, p_z, &inside, &inColumn, &top);
	return inside;
}

// Tests whether (p_x, p_z) lies over the shape's bounding box; if it does, returns the top in
// p_top and an upward normal.
// FUNCTION: MW2 0x100699da
// FUNCTION: MW2GBL 0x1001b29a
// FUNCTION: MW2PREMERCS 0x1002dd3a
// FUNCTION: MW2MATROX 0x100521aa
// FUNCTION: MW23DFX 0x1000d1f0
// FUNCTION: MW2ATI 0x1000d960
// FUNCTION: MW2S3 0x1001e8b0
// FUNCTION: MW2POWERVR 0x1000c520
MechS32 GetBoxTop(Shape* p_shape, MechScalar p_x, MechScalar p_y, MechScalar p_z, MechScalar* p_top)
{
	MechScalar top;
	MechS32 inColumn;
	MechS32 inside;

	inColumn = 0;
	ClassifyPointInBox(p_shape, p_x, p_y, p_z, &inside, &inColumn, &top);
	if (inColumn) {
		*p_top = top;
		g_hitNormalX = g_hitNormalZ = 0;
		g_hitNormalY = FIXED_CONST(1);
	}

	return inColumn;
}

// Tests the point against the shape's bounding box: p_inColumn is set when (p_x, p_z) lies
// within it, with the box's top in p_top, and p_inside when p_y does as well.
// FUNCTION: MW2 0x10069a4b
// FUNCTION: MW2GBL 0x1001b30b
// FUNCTION: MW2PREMERCS 0x1002ddab
// FUNCTION: MW2MATROX 0x1005221b
// FUNCTION: MW23DFX 0x1000d250
// FUNCTION: MW2ATI 0x1000d9c0
// FUNCTION: MW2S3 0x1001e910
// FUNCTION: MW2POWERVR 0x1000c580
void ClassifyPointInBox(
	Shape* p_shape,
	MechScalar p_x,
	MechScalar p_y,
	MechScalar p_z,
	MechS32* p_inside,
	MechS32* p_inColumn,
	MechScalar* p_top
)
{
	BoundBox* box;

	EnsureBoundBox(p_shape);
	box = p_shape->m_collisionData;
	if (!box) {
		*p_inColumn = 0;
		*p_inside = 0;
	}
	else if (p_x >= box->m_minX && p_x <= box->m_maxX && p_z >= box->m_minZ && p_z <= box->m_maxZ) {
		*p_inColumn = 1;
		*p_top = box->m_maxY;
		if (p_y >= box->m_minY && p_y <= box->m_maxY) {
			*p_inside = 1;
		}
		else {
			*p_inside = 0;
		}
	}
	else {
		*p_inColumn = 0;
		*p_inside = 0;
	}
}

// Clips the ray against the shape's bounding box, one slab per axis. On a hit, advances the
// ray's start to the entry point and sets the normal of the face it entered through.
// FUNCTION: MW2 0x10069b2a
// FUNCTION: MW2GBL 0x1001b3ea
// FUNCTION: MW2PREMERCS 0x1002de8a
// FUNCTION: MW2MATROX 0x10052318
// FUNCTION: MW23DFX 0x1000d310
// FUNCTION: MW2ATI 0x1000da80
// FUNCTION: MW2S3 0x1001e9d0
// FUNCTION: MW2POWERVR 0x1000c640
MechS32 TestRayBox(Shape* p_shape, Ray* p_ray)
{
	MechS32 axis;
	MechScalar tEnter;
	BoundBox* box;
	MechScalar tExit;
	MechScalar tNear;
	MechScalar tFar;

	EnsureBoundBox(p_shape);
	box = p_shape->m_collisionData;
	if (!box) {
		return 0;
	}

	if (ClipRaySlab(p_ray->m_x0, p_ray->m_dirX, box->m_minX, box->m_maxX, &tNear, &tFar)) {
		return 0;
	}

	axis = 0;
	if (ClipRaySlab(p_ray->m_y0, p_ray->m_dirY, box->m_minY, box->m_maxY, &tEnter, &tExit)) {
		return 0;
	}

	if (tNear < tEnter) {
		axis = 1;
		tNear = tEnter;
	}
	if (tFar > tExit) {
		tFar = tExit;
	}

	if (ClipRaySlab(p_ray->m_z0, p_ray->m_dirZ, box->m_minZ, box->m_maxZ, &tEnter, &tExit)) {
		return 0;
	}

	if (tNear < tEnter) {
		tNear = tEnter;
		axis = 2;
	}
	if (tFar > tExit) {
		tFar = tExit;
	}

	if (tFar < tNear) {
		return 0;
	}

	if (tNear < 0) {
#ifndef MW2_NO_RAY_BOX_ENTRY_BEHIND
		g_rayBoxEntryBehind = tNear;
#endif
		tNear = 0;
	}

	tEnter = GetRayLength(p_ray);
	if (tFar > tEnter) {
		tFar = tEnter;
	}

	if (tFar < tNear) {
		return 0;
	}

	SetRayLength(p_ray, tNear);
	switch (axis) {
	case 0:
		g_hitNormalY = g_hitNormalZ = 0;
		if (p_ray->m_dx > 0) {
			g_hitNormalX = -FIXED_CONST(1);
		}
		else {
			g_hitNormalX = FIXED_CONST(1);
		}
		break;
	case 1:
		g_hitNormalX = g_hitNormalZ = 0;
		if (p_ray->m_dy > 0) {
			g_hitNormalY = -FIXED_CONST(1);
		}
		else {
			g_hitNormalY = FIXED_CONST(1);
		}
		break;
	case 2:
		g_hitNormalX = g_hitNormalY = 0;
		if (p_ray->m_dz > 0) {
			g_hitNormalZ = -FIXED_CONST(1);
		}
		else {
			g_hitNormalZ = FIXED_CONST(1);
		}
		break;
	}

	return 1;
}

// Tests whether (p_x, p_z) lies over the shape's bounding box.
// FUNCTION: MW2 0x10069dd4
// FUNCTION: MW2GBL 0x1001b694
// FUNCTION: MW2PREMERCS 0x1002e134
// FUNCTION: MW2MATROX 0x10052602
// FUNCTION: MW23DFX 0x1000d520
// FUNCTION: MW2ATI 0x1000dc90
// FUNCTION: MW2S3 0x1001ebe0
// FUNCTION: MW2POWERVR 0x1000c850
MechS32 TestPointInBoxColumn(Shape* p_shape, MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
	BoundBox* box;

	EnsureBoundBox(p_shape);
	box = p_shape->m_collisionData;
	if (!box) {
		return 0;
	}

	return p_x >= box->m_minX && p_x <= box->m_maxX && p_z >= box->m_minZ && p_z <= box->m_maxZ;
}

// FUNCTION: MW2 0x10069e54
// FUNCTION: MW2GBL 0x1001b714
// FUNCTION: MW2PREMERCS 0x1002e1b4
// FUNCTION: MW2MATROX 0x10052696
// FUNCTION: MW23DFX 0x1000d580
// FUNCTION: MW2ATI 0x1000dcf0
// FUNCTION: MW2S3 0x1001ec40
// FUNCTION: MW2POWERVR 0x1000c8b0
MechS32 TestPointNever(Shape* p_shape, MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
	return 0;
}

// FUNCTION: MW2 0x10069e66
// FUNCTION: MW2GBL 0x1001b726
// FUNCTION: MW2PREMERCS 0x1002e1c6
// FUNCTION: MW2MATROX 0x100526a8
// FUNCTION: MW23DFX 0x1000d590
// FUNCTION: MW2ATI 0x1000dd00
// FUNCTION: MW2S3 0x1001ec50
// FUNCTION: MW2POWERVR 0x1000c8c0
MechS32 TestRayNever(Shape* p_shape, Ray* p_ray)
{
	return 0;
}

// Finds the upward-facing face under (p_x, p_z) and tests whether p_y lies below it.
// FUNCTION: MW2 0x10069e78
// FUNCTION: MW2GBL 0x1001b738
// FUNCTION: MW2PREMERCS 0x1002e1d8
// FUNCTION: MW2MATROX 0x100526ba
// FUNCTION: MW23DFX 0x1000d5a0
// FUNCTION: MW2ATI 0x1000dd10
// FUNCTION: MW2S3 0x1001ec60
// FUNCTION: MW2POWERVR 0x1000c8d0
MechS32 TestPointUnderFloor(Shape* p_shape, MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
	MechS32 i;
	MechScalar height;
	MechS32 done;
	Face* face;

	i = 0;
	done = FALSE;
#ifdef MW2_COLLISION_TRANSFORMS_MODELS
	if (p_shape->m_transformCount != p_shape->m_model->m_transformCount) {
		TransformShapeModel(p_shape);
	}
#endif
	while (!done) {
		face = (Face*) ((MechU8*) p_shape->m_model + p_shape->m_model->m_faceOffset) + i;
		if (face->m_normal[1] > 0 && IsPointInFaceXZ(face, (Vertex*) (p_shape->m_model + 1), p_x, p_z)) {
			done = TRUE;
			if (IsBelowFacePlane(face, (Vertex*) (p_shape->m_model + 1), p_x, p_y, p_z, &height)) {
				return 1;
			}
			else {
				return 0;
			}
		}
		else {
			i++;
			if (i == p_shape->m_model->m_faceCount) {
				done = TRUE;
			}
		}
	}

	return 0;
}

// FUNCTION: MW2 0x10069f67
// FUNCTION: MW2GBL 0x1001b827
// FUNCTION: MW2PREMERCS 0x1002e2c7
// FUNCTION: MW2MATROX 0x100527b3
// FUNCTION: MW23DFX 0x1000d640
// FUNCTION: MW2ATI 0x1000ddb0
// FUNCTION: MW2S3 0x1001ed00
// FUNCTION: MW2POWERVR 0x1000c980
MechS32 TestPointTerrain(Shape* p_shape, MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
	Model* model;

	model = p_shape->m_models;
	if (p_shape->m_collisionData) {
		return ClassifyQuadtreePoint(p_shape->m_collisionData, model, p_x, p_y, p_z) & 1;
	}
	else {
		return TestPointUnderFloor(p_shape, p_x, p_y, p_z);
	}
}

// FUNCTION: MW2 0x10069fd4
// FUNCTION: MW2GBL 0x1001b894
// FUNCTION: MW2PREMERCS 0x1002e334
// FUNCTION: MW2MATROX 0x10052820
// FUNCTION: MW23DFX 0x1000d680
// FUNCTION: MW2ATI 0x1000ddf0
// FUNCTION: MW2S3 0x1001ed40
// FUNCTION: MW2POWERVR 0x1000c9c0
MechS32 TestRayTerrain(Shape* p_shape, Ray* p_ray)
{
	return TestQuadtreeRay(p_shape->m_collisionData, p_shape->m_models, p_ray) & 1;
}

// FUNCTION: MW2 0x1006a001
// FUNCTION: MW2GBL 0x1001b8c1
// FUNCTION: MW2PREMERCS 0x1002e361
// FUNCTION: MW2MATROX 0x1005284d
// FUNCTION: MW23DFX 0x1000d690
// FUNCTION: MW2ATI 0x1000de00
// FUNCTION: MW2S3 0x1001ed50
// FUNCTION: MW2POWERVR 0x1000c9d0
MechS32 GetTerrainShapeTop(Shape* p_shape, MechScalar p_x, MechScalar p_y, MechScalar p_z, MechScalar* p_top)
{
	return GetQuadtreeTop(p_shape->m_collisionData, p_shape->m_models, p_x, p_y, p_z, p_top);
}

// Finds the downward-facing face over (p_x, p_z) and tests whether p_y lies above it.
// FUNCTION: MW2 0x1006a037
// FUNCTION: MW2GBL 0x1001b8f7
// FUNCTION: MW2PREMERCS 0x1002e397
// FUNCTION: MW2MATROX 0x10052883
// FUNCTION: MW23DFX 0x1000d6b0
// FUNCTION: MW2ATI 0x1000de20
// FUNCTION: MW2S3 0x1001ed70
// FUNCTION: MW2POWERVR 0x1000c9f0
MechS32 TestPointAboveFaces(Shape* p_shape, MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
	MechS32 i;
	Vertex* vertices;
	MechS32 done;
	Face* face;
	MechScalar height;
	Vertex* vertex;

	i = 0;
	done = FALSE;
#ifdef MW2_COLLISION_TRANSFORMS_MODELS
	if (p_shape->m_transformCount != p_shape->m_model->m_transformCount) {
		TransformShapeModel(p_shape);
	}
#endif
	vertices = (Vertex*) (p_shape->m_model + 1);
	while (!done) {
		face = (Face*) ((MechU8*) p_shape->m_model + p_shape->m_model->m_faceOffset) + i;
		if (face->m_normal[1] < 0 && IsPointInFaceXZ(face, vertices, p_x, p_z)) {
			done = TRUE;
			vertex = &vertices[*((MechU8*) face + face->m_indexOffset)];
#ifdef MW2_FLOAT_SCALARS
			height = vertex->m_worldY -
					 ((p_z - vertex->m_worldZ) * face->m_normal[2] + (p_x - vertex->m_worldX) * face->m_normal[0]) /
						 face->m_normal[1];
			g_hitNormalX = face->m_normal[0];
			g_hitNormalY = face->m_normal[1];
			g_hitNormalZ = face->m_normal[2];
			if (height < p_y) {
#else
			height = vertex->m_worldY - SolvePlaneY(
											face->m_normal[0],
											face->m_normal[1],
											face->m_normal[2],
											0,
											p_x - vertex->m_worldX,
											p_z - vertex->m_worldZ
										);
			g_hitNormalX = face->m_normal[0] >> 13;
			g_hitNormalY = face->m_normal[1] >> 13;
			g_hitNormalZ = face->m_normal[2] >> 13;
			if (p_y > height) {
#endif
				return 1;
			}
			else {
				return 0;
			}
		}
		else {
			i++;
			if (i == p_shape->m_model->m_faceCount) {
				done = TRUE;
			}
		}
	}

	return 0;
}

// Tests the ray against each face of the shape's model.
// FUNCTION: MW2 0x1006a190
// FUNCTION: MW2GBL 0x1001ba50
// FUNCTION: MW2PREMERCS 0x1002e4f0
// FUNCTION: MW2MATROX 0x100529df
// FUNCTION: MW23DFX 0x1000d7b0
// FUNCTION: MW2ATI 0x1000df20
// FUNCTION: MW2S3 0x1001ee60
// FUNCTION: MW2POWERVR 0x1000cb10
MechS32 TestRayFaces(Shape* p_shape, Ray* p_ray)
{
	Model* model;
	Vertex* vertices;
	MechS32 i;
	Face* face;

	model = p_shape->m_model;
	if (!model) {
		return 0;
	}

#ifdef MW2_COLLISION_TRANSFORMS_MODELS
	if (p_shape->m_transformCount != model->m_transformCount) {
		TransformShapeModel(p_shape);
	}

#endif
	vertices = (Vertex*) (model + 1);
	for (i = 0; i < model->m_faceCount; i++) {
		face = (Face*) ((MechU8*) model + model->m_faceOffset) + i;
		if (IntersectRayFace(face, vertices, p_ray)) {
			return 1;
		}
	}

	return 0;
}
