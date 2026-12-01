#include "fadepal.h"

#include "animation.h"
#include "camerashake.h"
#include "clock.h"
#include "debris.h"
#include "decomp.h"
#include "depthsort.h"
#include "displaybackend.h"
#include "eyepoint.h"
#include "fixeddiv.h"
#include "fixedmul.h"
#include "fixedsqrt.h"
#include "loadres.h"
#include "mech.h"
#include "mw2prj.h"
#include "object.h"
#include "palette.h"
#include "players.h"
#include "polydraw.h"
#include "random.h"
#include "refreshmode.h"
#include "render.h"
#include "rendersettings.h"
#include "shapelists.h"
#include "shots.h"
#include "simmain.h"
#include "soundfx.h"
#include "types.h"
#include "view.h"

#ifdef MW2_MFD_PANELS
#include "hud.h"
#endif

// The launch sound of the local player's weapon, in the cockpit (p_shotType is unused).
// FUNCTION: MW2 0x1004c890
// FUNCTION: MW2GBL 0x1004fa30
// FUNCTION: MW2PREMERCS 0x10046d80
// FUNCTION: MW2MATROX 0x100450c0
// FUNCTION: MW23DFX 0x1001bc30
// FUNCTION: MW2ATI 0x1001bfc0
// FUNCTION: MW2S3 0x1002f300
// FUNCTION: MW2POWERVR 0x1001aee0
void PlayWeaponLaunchSound(undefined4 p_shotType, MechS32 p_sound, undefined4 p_pan)
{
	if (p_sound > 0) {
		PlayDelayedSound(0, 0, p_sound, 0x32, p_pan, 0x32);
	}
}

#ifndef MW2_MFD_PANELS
// Renders the scene into pane p_target from the camera p_view with a field of view of
// p_fovX (only the objects under p_object, if set), then restores the eyepoint, its field of view
// and the pending palette.
// FUNCTION: MW2 0x1004c8bd
// FUNCTION: MW2GBL 0x1004fa5d
// FUNCTION: MW2MATROX 0x100450ed
// FUNCTION: MW23DFX 0x1001bc50
// FUNCTION: MW2ATI 0x1001bfe0
// FUNCTION: MW2S3 0x1002f320
void RenderViewToPane(MechU32 p_target, MechScalar p_fovX, MechS32* p_view, struct SceneObject* p_object)
{
	MechScalar fovX;
	MechS32 palette;
	MechS32 view[7];
#ifdef MW2_A3D
	undefined4 saved0x28;
	undefined4 saved0x2c;
#endif

	fovX = g_eyepoint->m_fovX;
	palette = g_palettePending;
	SaveView(g_eyepoint, view);
	SelectPane(p_target);
	g_eyepoint->m_fovX = p_fovX;
	p_view[6] = 1;
	RestoreView(g_eyepoint, p_view);
	UpdateProjection(g_eyepoint);
	UpdateViewMatrix(g_eyepoint);
	SelectEyepoint(g_eyepoint);
	if (g_renderSettings.m_drawSky || g_renderSettings.m_drawGround) {
#ifdef MW2_A3D
		saved0x28 = g_renderSettings.m_texturedSky;
		saved0x2c = g_renderSettings.m_texturedGround;
		g_renderSettings.m_texturedSky = 0;
		g_renderSettings.m_texturedGround = 0;
		DrawSkyAndGround(g_eyepoint);
		g_renderSettings.m_texturedSky = saved0x28;
		g_renderSettings.m_texturedGround = saved0x2c;
#else
		DrawSkyAndGround(g_eyepoint);
#endif
	}

	if (p_object) {
		DrawObjTreeShapes(p_object);
	}
	else {
		DrawShapeList(g_sceneShapes);
	}

	FlushRenderer();
	g_palettePending = palette;
	ResetPane();
	g_eyepoint->m_fovX = fovX;
	g_projectionDirty = 1;
	RestoreView(g_eyepoint, view);
	UpdateProjection(g_eyepoint);
	UpdateViewMatrix(g_eyepoint);
	SelectEyepoint(g_eyepoint);
	g_projectionDirty = 0;
}

#endif

#ifdef MW2_MFD_PANELS
// The early Mercenaries build's RenderViewToPane renders the shape grid's cells ahead of the
// eyepoint, and over p_mech's view its crosshair (RenderViewToPaneFor).
// FUNCTION: MW2PREMERCS 0x10046dad
void RenderViewToPane(MechU32 p_target, MechScalar p_fovX, MechS32* p_view, struct SceneObject* p_object)
{
	RenderViewToPaneFor(p_target, p_fovX, p_view, p_object, NULL);
}

// FUNCTION: MW2PREMERCS 0x10046dd2
void RenderViewToPaneFor(
	MechU32 p_target,
	MechScalar p_fovX,
	MechS32* p_view,
	struct SceneObject* p_object,
	Mech* p_mech
)
{
	MechScalar fovX;
	MechS32 palette;
	MechS32 view[7];
	MechS32 i;
	Shape* list;

	fovX = g_eyepoint->m_fovX;
	palette = g_palettePending;
	SaveView(g_eyepoint, view);
	SelectPane(p_target);
	g_eyepoint->m_fovX = p_fovX;
	p_view[6] = 1;
	RestoreView(g_eyepoint, p_view);
	UpdateProjection(g_eyepoint);
	UpdateViewMatrix(g_eyepoint);
	SelectEyepoint(g_eyepoint);
	if ((g_renderSettings.m_drawSky || g_renderSettings.m_drawGround) && !g_renderSettings.m_wireframe) {
		DrawSkyAndGround(g_eyepoint);
	}

	if (p_object) {
		DrawObjTreeShapes(p_object);
	}
	else {
		ListShapeGridCellsAhead(g_eyepoint);
		i = 0;
		for (list = g_shapeGridLists[i]; list; list = g_shapeGridLists[i]) {
			DrawShapeList(list);
			i++;
		}
	}

	FlushRenderer();
	if (p_mech) {
		DrawCrosshair(p_mech, 0, 0, 0);
	}

	g_palettePending = palette;
	ResetPane();
	g_eyepoint->m_fovX = fovX;
	g_projectionDirty = 1;
	RestoreView(g_eyepoint, view);
	UpdateProjection(g_eyepoint);
	UpdateViewMatrix(g_eyepoint);
	SelectEyepoint(g_eyepoint);
	g_projectionDirty = 0;
}

#endif
// Flashes palette slot 0x11 (the ZAPPED palette, solid red) over two seconds (0x16a clock ticks).
// FUNCTION: MW2 0x1004ca0d
// FUNCTION: MW2GBL 0x1004fbad
// FUNCTION: MW2PREMERCS 0x10046f8f
// FUNCTION: MW2MATROX 0x1004526f
// FUNCTION: MW23DFX 0x1001bd80
// FUNCTION: MW2ATI 0x1001c110
// FUNCTION: MW2S3 0x1002f450
// FUNCTION: MW2POWERVR 0x1001af00
void FlashZappedPalette(void)
{
	StartPaletteFade(0x11, 0x16a, 1);
}

// Flashes palette slot 0x11 (ZAPPED) over p_level (0-15) fifteenths of two seconds.
// FUNCTION: MW2 0x1004ca29
// FUNCTION: MW2GBL 0x1004fbc9
// FUNCTION: MW2PREMERCS 0x10046fab
// FUNCTION: MW2MATROX 0x1004528b
// FUNCTION: MW23DFX 0x1001bda0
// FUNCTION: MW2ATI 0x1001c130
// FUNCTION: MW2S3 0x1002f470
// FUNCTION: MW2POWERVR 0x1001af20
void FlashZappedPaletteLevel(MechU32 p_level)
{
	MechS32 duration;

#ifdef MW2_FLOAT_SCALARS
	if (p_level > 15) {
		duration = 0x16a;
	}
	else {
		duration = (p_level / 15.0f) * 362.0f;
	}
#else
	if (p_level > 15) {
		p_level = 0x10000;
	}
	else {
		p_level = FixedDiv16(p_level, 15);
	}

	duration = FixedMul16(0x16a, p_level);
#endif
	StartPaletteFade(0x11, duration, 1);
}

// Fades (blocking, over 60 steps) to palette slot 0x10, or 0x11 if p_alternate is set, then applies
// that slot.
// FUNCTION: MW2 0x1004ca82
// FUNCTION: MW2GBL 0x1004fc22
// FUNCTION: MW2PREMERCS 0x10047004
// FUNCTION: MW2MATROX 0x100452f9
// FUNCTION: MW23DFX 0x1001bde0
// FUNCTION: MW2ATI 0x1001c170
// FUNCTION: MW2S3 0x1002f4b0
// FUNCTION: MW2POWERVR 0x1001af60
void FadeToEndPalette(MechS32 p_alternate)
{
	MechS32 slot;
	PaletteColor* palette;

	if (p_alternate) {
		slot = 0x11;
	}
	else {
		slot = 0x10;
	}

	palette = LoadCachedResource(g_mw2PrjHandle, g_paletteResourceIds[slot], g_resTagPal, 0);
	if (palette) {
#ifndef MW2_FADE_TO_END_UNBLENDED
		g_currentDisplayBackend->m_blendPalettes(palette, 0x3c);
#endif
		UnlockCachedResource(g_paletteResourceIds[slot], g_resTagPal);
		ApplyPaletteResource(slot);
	}
}

// Sets off the smoke of a wrecked mech, or now and then a spark while m_stateTime is set.
// FUNCTION: MW2 0x1004cb11
// FUNCTION: MW2GBL 0x1004fcb1
// FUNCTION: MW2PREMERCS 0x10047082
// FUNCTION: MW2MATROX 0x10045388
// FUNCTION: MW23DFX 0x1001be40
// FUNCTION: MW2ATI 0x1001c1d0
// FUNCTION: MW2S3 0x1002f510
// FUNCTION: MW2POWERVR 0x1001afc0
void EmitWreckSmoke(Mech* p_mech)
{
	MechScalar x;
	MechScalar y;
	MechScalar z;

	x = p_mech->m_player->m_position.m_x;
	y = p_mech->m_player->m_position.m_y;
	z = p_mech->m_player->m_position.m_z;
	if (!p_mech->m_stateTime) {
		SpawnEffect(p_mech->m_player->m_killer, 0xd, x, y, z, x, y, z);
	}
	else if (RandomIntBelow(100) <= 20) {
#ifdef MW2_FLOAT_SCALARS
		x += RandomNormal() / 2.0f;
		z += RandomNormal() / 2.0f;
#else
		x += RandomNormal() / 2;
		z += RandomNormal() / 2;
#endif
		if (RandomIntBelow(100) < 0x3c) {
			SpawnEffect(p_mech->m_player->m_killer, 3, x, y, z, x, y, z);
		}
		else {
			SpawnEffect(p_mech->m_player->m_killer, 0x10b, x, y, z, x, y, z);
		}
	}
}

// Breaks a destroyed mech's model into debris.
// FUNCTION: MW2 0x1004cc27
// FUNCTION: MW2GBL 0x1004fdc7
// FUNCTION: MW2PREMERCS 0x10047198
// FUNCTION: MW2MATROX 0x100454de
// FUNCTION: MW23DFX 0x1001bf30
void BreakUpMech(Mech* p_mech)
{
	SceneObject* obj;
	SceneObject* upper;
	SceneObject* lower;
	MechS32 upperIndex;
	MechS32 lowerIndex;
	MechS32 objIndex;

	ShowObjTree(p_mech->m_player->m_obj);
	obj = p_mech->m_player->m_obj;
	upper = p_mech->m_pitchObj;
	lower = p_mech->m_torsoObj;
	upperIndex = AddDebrisPiece(upper, 1);
	ThrowDebrisPiece(upperIndex);
	lowerIndex = AddDebrisPiece(lower, 1);
	ThrowDebrisPiece(lowerIndex);
	objIndex = AddDebrisPiece(obj, 1);
	ThrowDebrisPiece(objIndex);
}

// Sets off the flames of the jump jets and plays their sound.
// FUNCTION: MW2 0x1004ccba
// FUNCTION: MW2GBL 0x1004fe5a
// FUNCTION: MW2PREMERCS 0x1004722b
// FUNCTION: MW2MATROX 0x10045571
// FUNCTION: MW23DFX 0x1001bf90
// FUNCTION: MW2ATI 0x1001c2c0
// FUNCTION: MW2S3 0x1002f600
// FUNCTION: MW2POWERVR 0x1001b0b0
void FireJumpJetEffects(Mech* p_mech)
{
	MechScalar z;
	MechScalar y;
	MechScalar x;
	Player* player;
	MechS32 jet;
	MechS32 fired;

	fired = FALSE;
	player = p_mech->m_player;
	jet = 6;
	if (p_mech->m_objects[jet]) {
		fired = TRUE;
		player->m_firingObj = p_mech->m_objects[jet];
		SpawnLaunchEffect(0x19, p_mech->m_player);
		GetObjPosition(player->m_firingObj, &x, &y, &z);
	}

	jet = 7;
	if (p_mech->m_objects[jet]) {
		fired = TRUE;
		player->m_firingObj = p_mech->m_objects[jet];
		SpawnLaunchEffect(0x19, p_mech->m_player);
		GetObjPosition(player->m_firingObj, &x, &y, &z);
	}

	if (fired) {
		x -= g_eyepoint->m_x;
		y -= g_eyepoint->m_y;
		z -= g_eyepoint->m_z;
		if (p_mech->m_player->m_index == g_localPlayerId && p_mech->m_jumpFuel < 0x1c4 &&
			p_mech->m_jumpFuel + g_deltaTime > 0x1c4) {
			PlaySoundEffect(0xde, 100, 0x40, 5, 0x50);
		}
		else {
			PlaySoundAt(x, y, z, 0xdf, g_inCockpitView);
		}
	}
}

// Plays a mech's landing: the thud, and the camera shake for the local player.
// FUNCTION: MW2 0x1004ce3e
// FUNCTION: MW2GBL 0x1004ffde
// FUNCTION: MW2PREMERCS 0x100473af
// FUNCTION: MW2MATROX 0x100456ef
// FUNCTION: MW23DFX 0x1001c0a0
// FUNCTION: MW2ATI 0x1001c3d0
// FUNCTION: MW2S3 0x1002f710
// FUNCTION: MW2POWERVR 0x1001b1c0
void PlayMechLanding(Mech* p_mech, MechScalar p_speed)
{
	MechS32 sound;

	if (p_mech->m_player->m_index == g_localPlayerId) {
		PlayPlayerHitFeedback(0, -p_speed, 0);
	}

	sound = p_speed >= FIXED_RAW(-0x102762) ? 0xe6 : 0xe5;

	PlaySoundAt(
		p_mech->m_player->m_position.m_x - g_eyepoint->m_x,
		p_mech->m_player->m_position.m_y - p_mech->m_height - g_eyepoint->m_y,
		p_mech->m_player->m_position.m_z - g_eyepoint->m_z,
		sound,
		g_inCockpitView
	);
}

// Shakes the camera away from a hit's direction, unless a shake is already playing.
// MW2MATROX: the products are float products.
// FUNCTION: MW2 0x1004cee2
// FUNCTION: MW2GBL 0x10050082
// FUNCTION: MW2PREMERCS 0x10047453
// FUNCTION: MW2MATROX 0x100457ab
// FUNCTION: MW23DFX 0x1001c120
// FUNCTION: MW2ATI 0x1001c450
// FUNCTION: MW2S3 0x1002f790
// FUNCTION: MW2POWERVR 0x1001b240
void PlayPlayerHitFeedback(MechScalar p_x, MechScalar p_y, MechScalar p_z)
{
	MechScalar off10;
	MechScalar off0c;
	MechScalar off14;

	if (IsCameraShaking()) {
		return;
	}

	NormalizeVectorGuarded(&p_x, &p_y, &p_z);
	if (p_x == 0 && p_z == 0) {
		off10 = p_y * 30;
	}
	else {
		off10 = (p_y - p_z) * 5;
	}

	off0c = 0;
	off14 = 0;
#ifdef MW2_FLOAT_SCALARS
	p_x = p_x * -25;
	p_y = p_y * -25;
	p_z = p_z * -25;
#else
	p_x = FixedMul16(p_x, -25);
	p_y = FixedMul16(p_y, -25);
	p_z = FixedMul16(p_z, -25);
#endif
	ClearCameraShakeKeys();
	AddCameraShakeKey(p_x, p_y, p_z, off10, off0c, off14, 0.2);
	AddCameraShakeKey(
		-FIXED_SHR(p_x, 1),
		-FIXED_SHR(p_y, 1),
		-FIXED_SHR(p_z, 1),
		-FIXED_SHR(off10, 1),
		-FIXED_SHR(off0c, 1),
		-FIXED_SHR(off14, 1),
		0.5
	);
	AddCameraShakeKey(0, 0, 0, 0, 0, 0, 0.2);
	StartCameraShake();
}
