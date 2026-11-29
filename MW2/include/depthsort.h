#ifndef DEPTHSORT_H
#define DEPTHSORT_H

#include "fixedfloat.h"
#include "types.h"

// Both accelerated editions' sources include it (the 3Dfx edition's code shows it), for the Matrox
// edition's DepthEntry.
#ifdef MW2_ACCEL
#include "decomp.h"
#endif

struct SceneObject;
struct ProjectedVertex;
struct Eyepoint;
struct QueuedPolygon;
struct Shape;

// An entry of the depth-sorted draw lists (g_depthQueue, g_drawList): a polygon, or a
// shape whose polygons are queued once the list is sorted (QueuedPolygon::m_count bit 15).
// SIZE 0x8 (0xc in the Matrox edition)
typedef struct DepthEntry {
#ifdef MW2_DEPTH_ENTRY_TAG
	undefined4 m_unk0x00;         // 0x00
	struct QueuedPolygon* m_poly; // 0x04 — QueueFace writes these two
	MechFloat m_depth;            // 0x08
#else
	struct QueuedPolygon* m_poly; // 0x00
	MechScalar m_depth;           // 0x04
#endif
#ifdef MW2_DEPTH_ENTRY_UNK_MEMBERS
	// The early Mercenaries build's entries are 0x20 bytes, with the polygon's bounds (IsDrawnBefore).
	MechScalar m_maxX; // 0x08
	MechScalar m_maxY; // 0x0c
	MechScalar m_maxZ; // 0x10
	MechScalar m_minX; // 0x14
	MechScalar m_minY; // 0x18
	MechScalar m_minZ; // 0x1c
#endif
} DepthEntry;

// The functions and globals of depthsort.c that other units use.
#ifdef __cplusplus
extern "C"
{
#endif

	extern MechS32 g_depthEntryCount;
	extern MechS32 g_polygonCount;
	extern MechS32 g_maxPolygons;
	extern MechS32 g_shapesDrawn;
	extern MechScalar g_queueDepth;
	extern DepthEntry* g_depthList;
	extern MechU32 g_queuedShapeFlags;
	extern MechS32 g_shapesConsidered;

	MechS32 QueueShapeLod(struct Shape* p_shape, MechScalar p_depth);
	void SortDepthEntries(DepthEntry* p_first, DepthEntry* p_last);
	void DrawShapeList(struct Shape* p_root);
	void DrawDepthQueue(void);
	void DrawObjTreeShapes(struct SceneObject* p_root);
	void QueueObjTree(struct SceneObject* p_object);
	void DrawShapeListFrom(struct Shape* p_root, struct Eyepoint* p_eyepoint);
	void DrawQueuedPolygon(struct QueuedPolygon* p_poly);
	MechS32 ClipPolygonToScreen(struct QueuedPolygon* p_poly, MechU32* p_points);
#ifdef MW2_TILED_SKY
	MechS32 ClipPolygonToScreenEdges(struct ProjectedVertex** p_points, MechS32 p_count, MechS32* p_out);
#endif
	MechS32 GetEdgeCrossingDepth(MechS32 p_a0, MechS32 p_a1, MechS32 p_edge, MechS32 p_isX, MechS32 p_z0, MechS32 p_z1);
	void ClipEdgeToColumn(
		struct ProjectedVertex* p_a,
		struct ProjectedVertex* p_b,
		MechS32 p_x,
		struct ProjectedVertex* p_out
	);
	void ClipEdgeToRow(
		struct ProjectedVertex* p_a,
		struct ProjectedVertex* p_b,
		MechS32 p_y,
		struct ProjectedVertex* p_out
	);

#ifdef __cplusplus
}
#endif

// The 3Dfx edition places these out of depthsort.c's order, so they are annotated here, by name.

// The 3Dfx edition's diff is register allocation and instruction scheduling only.
// FUNCTION: MW23DFX 0x1002a390
// FUNCTION: MW2ATI 0x10029fa0
// FUNCTION: MW2S3 0x10021cf0
// DrawQueuedPolygon

// The early Mercenaries build's ClipPolygonToScreenEdges is 1.1's ClipPolygonToScreen under another
// name and parameters, defined with it: the definition has the other targets' annotations, and this
// one is here.
// FUNCTION: MW2PREMERCS 0x1005d6f0
// ClipPolygonToScreenEdges

#endif // DEPTHSORT_H
