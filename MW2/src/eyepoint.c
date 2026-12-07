#define FIXEDTRIG_FLOAT_SINE /* the accelerated editions' float sine, where they have it (fixedtrig.h) */
#include "eyepoint.h"

#include "camerashake.h"
#include "clock.h"
#include "cockpit.h"
#include "collision.h"
#include "decomp.h"
#include "fixedmul.h"
#include "fixedtrig.h"
#include "gridobject.h"
#include "inputmap.h"
#include "integrate.h"
#include "mechclass.h"
#include "muldiv.h"
#include "object.h"
#include "players.h"
#include "polydraw.h"
#include "ramp.h"
#include "render.h"
#include "savedview.h"
#include "shape.h"
#include "shapelists.h"
#include "shots.h"
#include "simmain.h"
#include "soundfx.h"
#include "speech.h"
#include "targeting.h"
#include "transform.h"
#include "types.h"

#ifdef MW2_POWERVR
#include "accel/a3d.h"
#include "powervr/a3dclient.h"
#endif

#include <stdlib.h>

// The track view's distance from the mech; UpdateFreeEyeView also starts the free camera that far
// back from it.
// GLOBAL: MW2 0x100a23ec
// GLOBAL: MW2GBL 0x100b394c
// GLOBAL: MW2PREMERCS 0x100b3e2c
// GLOBAL: MW2MATROX 0x100a362c
// GLOBAL: MW23DFX 0x1024e644
// GLOBAL: MW2ATI 0x10182954
// GLOBAL: MW2S3 0x100765a8
// GLOBAL: MW2POWERVR 0x101ad9bc
MechScalar g_trackDistance = 0;

// The track view's distance limits, height and turn around the mech (UpdateTrackView).

// GLOBAL: MW2 0x100a23f0
// GLOBAL: MW2GBL 0x100b3950
// GLOBAL: MW2PREMERCS 0x100b3e30
// GLOBAL: MW2MATROX 0x100a3630
// GLOBAL: MW23DFX 0x1024e648
// GLOBAL: MW2ATI 0x10182958
// GLOBAL: MW2S3 0x100765ac
// GLOBAL: MW2POWERVR 0x101ad9c0
MechScalar g_trackMinDistance = 0;

// GLOBAL: MW2 0x100a23f4
// GLOBAL: MW2GBL 0x100b3954
// GLOBAL: MW2PREMERCS 0x100b3e34
// GLOBAL: MW2MATROX 0x100a3634
// GLOBAL: MW23DFX 0x1024e64c
// GLOBAL: MW2ATI 0x1018295c
// GLOBAL: MW2S3 0x100765b0
// GLOBAL: MW2POWERVR 0x101ad9c4
MechScalar g_trackMaxDistance = 0;

// GLOBAL: MW2 0x100a23f8
// GLOBAL: MW2GBL 0x100b3958
// GLOBAL: MW2PREMERCS 0x100b3e38
// GLOBAL: MW2MATROX 0x100a3638
// GLOBAL: MW23DFX 0x1024e650
// GLOBAL: MW2ATI 0x10182960
// GLOBAL: MW2S3 0x100765b4
// GLOBAL: MW2POWERVR 0x101ad9c8
MechScalar g_trackHeight = 0;

#ifdef MW2_PREMERCS
// The early Mercenaries build's unit defines the track view's height limits here, which the
// operand order of UpdateTrackView's comparisons with g_trackHeight shows.
// GLOBAL: MW2PREMERCS 0x10159b7c
MechScalar g_trackMaxHeight;

// GLOBAL: MW2PREMERCS 0x10159bc4
MechScalar g_trackMinHeight;
#endif

// GLOBAL: MW2 0x100a23fc
// GLOBAL: MW2GBL 0x100b395c
// GLOBAL: MW2PREMERCS 0x100b3e3c
// GLOBAL: MW2MATROX 0x100a363c
// GLOBAL: MW23DFX 0x1024e654
// GLOBAL: MW2ATI 0x10182964
// GLOBAL: MW2S3 0x100765b8
// GLOBAL: MW2POWERVR 0x101ad9cc
MechScalar g_trackTurn = FIXED_LITERAL(0xb40000, 180.0f);

// GLOBAL: MW2 0x100a2400
// GLOBAL: MW2GBL 0x100b3960
// GLOBAL: MW2PREMERCS 0x100b3e40
// GLOBAL: MW2MATROX 0x100a3640
// GLOBAL: MW23DFX 0x1024e658
// GLOBAL: MW2ATI 0x10182968
// GLOBAL: MW2S3 0x100765bc
// GLOBAL: MW2POWERVR 0x101ad9d0
MechScalar g_normalFov = FIXED_CONST(1);

// GLOBAL: MW2 0x100a2404
// GLOBAL: MW2GBL 0x100b3964
// GLOBAL: MW2PREMERCS 0x100b3e44
// GLOBAL: MW2MATROX 0x100a3644
// GLOBAL: MW23DFX 0x1024e65c
// GLOBAL: MW2ATI 0x1018296c
// GLOBAL: MW2S3 0x100765c0
// GLOBAL: MW2POWERVR 0x101ad9d4
MechScalar g_zoomFov = FIXED_CONST(1);

// The view mode the camera was updated in last (c_view...), or -1.
// GLOBAL: MW2 0x100a2408
// GLOBAL: MW2GBL 0x100b3968
// GLOBAL: MW2PREMERCS 0x100b3e48
// GLOBAL: MW2MATROX 0x100a3648
// GLOBAL: MW23DFX 0x1024e660
// GLOBAL: MW2ATI 0x10182970
// GLOBAL: MW2S3 0x100765c4
// GLOBAL: MW2POWERVR 0x101ad9d8
MechS32 g_viewMode = -1;

// The view mode to return to from the ordinance view.
// GLOBAL: MW2 0x100a240c
// GLOBAL: MW2GBL 0x100b396c
// GLOBAL: MW2PREMERCS 0x100b3e4c
// GLOBAL: MW2MATROX 0x100a364c
// GLOBAL: MW23DFX 0x1024e664
// GLOBAL: MW2ATI 0x10182974
// GLOBAL: MW2S3 0x100765c8
// GLOBAL: MW2POWERVR 0x101ad9dc
MechS32 g_ordinanceReturnMode = -1;

// The view mode FirstEyepoint starts the camera in.
// GLOBAL: MW2 0x100a2410
// GLOBAL: MW2GBL 0x100b3970
// GLOBAL: MW2PREMERCS 0x100b3e50
// GLOBAL: MW2MATROX 0x100a3650
// GLOBAL: MW23DFX 0x1024e668
// GLOBAL: MW2ATI 0x10182978
// GLOBAL: MW2S3 0x100765cc
// GLOBAL: MW2POWERVR 0x101ad9e0
MechS32 g_initialViewMode = 0;

// The view mode SetViewMode asked for; UpdateEyepoint switches to it.
// GLOBAL: MW2 0x100a2414
// GLOBAL: MW2GBL 0x100b3974
// GLOBAL: MW2PREMERCS 0x100b3e54
// GLOBAL: MW2MATROX 0x100a3654
// GLOBAL: MW23DFX 0x1024e66c
// GLOBAL: MW2ATI 0x1018297c
// GLOBAL: MW2S3 0x100765d0
// GLOBAL: MW2POWERVR 0x101ad9e4
MechS32 g_requestedViewMode = 0;

// Set when a mech starts under the autopilot (mechclass.c); nothing reads it.
// GLOBAL: MW2 0x100a2418
// GLOBAL: MW2GBL 0x100b3978
// GLOBAL: MW2PREMERCS 0x100b3e58
// GLOBAL: MW2MATROX 0x100a3658
// GLOBAL: MW23DFX 0x1024e670
// GLOBAL: MW2ATI 0x10182980
// GLOBAL: MW2S3 0x100765d4
// GLOBAL: MW2POWERVR 0x101ad9e8
MechS32 g_autopilotStart = 1;

// Set while the cockpit view is placed at the eye (GetCockpitEyeView), not shaking: the HUD
// draws the crosshair only then.
// GLOBAL: MW2 0x100a241c
// GLOBAL: MW2GBL 0x100b397c
// GLOBAL: MW2PREMERCS 0x100b3e5c
// GLOBAL: MW2MATROX 0x100a365c
// GLOBAL: MW23DFX 0x1024e674
// GLOBAL: MW2ATI 0x10182984
// GLOBAL: MW2S3 0x100765d8
// GLOBAL: MW2POWERVR 0x101ad9ec
MechS32 g_cockpitEyeSteady = 0;

// Set while the camera is in the cockpit view: the cockpit's own shape (g_cockpitObject) is drawn
// separately, and the 3D sound calls get it.
// GLOBAL: MW2 0x100a2420
// GLOBAL: MW2GBL 0x100b3980
// GLOBAL: MW2PREMERCS 0x100b3e60
// GLOBAL: MW2MATROX 0x100a3660
// GLOBAL: MW23DFX 0x1024e678
// GLOBAL: MW2ATI 0x10182988
// GLOBAL: MW2S3 0x100765dc
// GLOBAL: MW2POWERVR 0x101ad9f0
undefined4 g_inCockpitView = 0;

// The view mode SetViewMode forces once the local mech is lost (g_localMechLost): the track view.
// GLOBAL: MW2 0x100a2424
// GLOBAL: MW2GBL 0x100b3984
// GLOBAL: MW2PREMERCS 0x100b3e64
// GLOBAL: MW2MATROX 0x100a3664
// GLOBAL: MW23DFX 0x1024e67c
// GLOBAL: MW2ATI 0x1018298c
// GLOBAL: MW2S3 0x100765e0
// GLOBAL: MW2POWERVR 0x101ad9f4
MechS32 g_lostViewMode = -1;

// Set while a network game's lost player advances the viewpoint between players; until then the
// track view circles the mech.
// GLOBAL: MW2 0x100a2428
// GLOBAL: MW2GBL 0x100b3988
// GLOBAL: MW2PREMERCS 0x100b3e68
// GLOBAL: MW2MATROX 0x100a3668
// GLOBAL: MW23DFX 0x1024e680
// GLOBAL: MW2ATI 0x10182990
// GLOBAL: MW2S3 0x100765e4
// GLOBAL: MW2POWERVR 0x101ad9f8
MechS32 g_spectating = 0;

// GLOBAL: MW2 0x100a242c
// GLOBAL: MW2GBL 0x100b398c
// GLOBAL: MW2PREMERCS 0x100b3e6c
// GLOBAL: MW2MATROX 0x100a366c
// GLOBAL: MW23DFX 0x1024e684
// GLOBAL: MW2ATI 0x10182994
// GLOBAL: MW2S3 0x100765e8
// GLOBAL: MW2POWERVR 0x101ad9fc
struct Player* g_localPlayer = NULL;

// The player the camera tracks.
// GLOBAL: MW2 0x100a2430
// GLOBAL: MW2GBL 0x100b3990
// GLOBAL: MW2PREMERCS 0x100b3e70
// GLOBAL: MW2MATROX 0x100a3670
// GLOBAL: MW23DFX 0x1024e688
// GLOBAL: MW2ATI 0x10182998
// GLOBAL: MW2S3 0x100765ec
// GLOBAL: MW2POWERVR 0x101ada00
MechS32 g_trackedPlayer = 0;

// The local mech's cockpit height and torso twist (InitCockpitPanels): the first raises the eye
// (GetPlayerEyeView, the aim ray); nothing reads the second.
// GLOBAL: MW2 0x100a2434
// GLOBAL: MW2GBL 0x100b3994
// GLOBAL: MW2PREMERCS 0x100b3e74
// GLOBAL: MW2MATROX 0x100a3674
// GLOBAL: MW23DFX 0x1024e68c
// GLOBAL: MW2ATI 0x1018299c
// GLOBAL: MW2S3 0x100765f0
// GLOBAL: MW2POWERVR 0x101ada04
MechScalar* g_eyeHeightOffset = NULL;

// GLOBAL: MW2 0x100a2438
// GLOBAL: MW2GBL 0x100b3998
// GLOBAL: MW2PREMERCS 0x100b3e78
// GLOBAL: MW2MATROX 0x100a3678
// GLOBAL: MW23DFX 0x1024e690
// GLOBAL: MW2ATI 0x101829a0
// GLOBAL: MW2S3 0x100765f4
// GLOBAL: MW2POWERVR 0x101ada08
MechS32* g_eyeTwist = NULL;

// The drop camera (UpdateDropView): its vertical speed, acceleration and start clock.
// GLOBAL: MW2 0x100a243c
// GLOBAL: MW2GBL 0x100b399c
// GLOBAL: MW2PREMERCS 0x100b3e7c
// GLOBAL: MW2MATROX 0x100a367c
// GLOBAL: MW23DFX 0x1024e694
// GLOBAL: MW2ATI 0x101829a4
// GLOBAL: MW2S3 0x100765f8
// GLOBAL: MW2POWERVR 0x101ada0c
MechScalar g_dropSpeed = 0;

// GLOBAL: MW2 0x100a2440
// GLOBAL: MW2GBL 0x100b39a0
// GLOBAL: MW2PREMERCS 0x100b3e80
// GLOBAL: MW2MATROX 0x100a3680
// GLOBAL: MW23DFX 0x1024e698
// GLOBAL: MW2ATI 0x101829a8
// GLOBAL: MW2S3 0x100765fc
// GLOBAL: MW2POWERVR 0x101ada10
MechScalar g_dropAcceleration = FIXED_LITERAL(0x3ca0, 0.2368f);

// GLOBAL: MW2 0x100a2444
// GLOBAL: MW2GBL 0x100b39a4
// GLOBAL: MW2PREMERCS 0x100b3e84
// GLOBAL: MW2MATROX 0x100a3684
// GLOBAL: MW23DFX 0x1024e69c
// GLOBAL: MW2ATI 0x101829ac
// GLOBAL: MW2S3 0x10076600
// GLOBAL: MW2POWERVR 0x101ada14
MechS32 g_dropStartClock = 0;

// Set while no glance key is held (UpdateCockpitView).
// GLOBAL: MW2 0x100a2448
// GLOBAL: MW2GBL 0x100b39a8
// GLOBAL: MW2PREMERCS 0x100b3e88
// GLOBAL: MW2MATROX 0x100a3688
// GLOBAL: MW23DFX 0x1024e6a0
// GLOBAL: MW2ATI 0x101829b0
// GLOBAL: MW2S3 0x10076604
// GLOBAL: MW2POWERVR 0x101ada18
MechS8 g_glanceReleased = 0;

// The view UpdateOrdinanceView saves when it enters the ordinance view.
// GLOBAL: MW2 0x10176f10
// GLOBAL: MW2GBL 0x100bf050
// GLOBAL: MW2PREMERCS 0x10159b60
// GLOBAL: MW2MATROX 0x10218350
// GLOBAL: MW23DFX 0x1015f040
// GLOBAL: MW2ATI 0x10093030
// GLOBAL: MW2S3 0x10084380
// GLOBAL: MW2POWERVR 0x10089570
MechScalar g_ordinanceSavedView[7];

#ifndef MW2_PREMERCS
// The track view's height limits (UpdateTrackView).
// GLOBAL: MW2 0x10176f2c
// GLOBAL: MW2GBL 0x100bf06c
// GLOBAL: MW2MATROX 0x102182e0
// GLOBAL: MW23DFX 0x1015efd0
// GLOBAL: MW2ATI 0x10092fc0
// GLOBAL: MW2S3 0x1008439c
// GLOBAL: MW2POWERVR 0x10089500
MechScalar g_trackMaxHeight;
#endif

// The track view's eased offsets from the mech and its eased heading and pitch.
// GLOBAL: MW2 0x10176f30
// GLOBAL: MW2GBL 0x100bf070
// GLOBAL: MW2PREMERCS 0x10159b80
// GLOBAL: MW2MATROX 0x10218310
// GLOBAL: MW23DFX 0x1015f000
// GLOBAL: MW2ATI 0x10092ff0
// GLOBAL: MW2S3 0x100843a0
// GLOBAL: MW2POWERVR 0x10089530
ScalarRamp g_trackOffsetZ;

// GLOBAL: MW2 0x10176f40
// GLOBAL: MW2GBL 0x100bf080
// GLOBAL: MW2PREMERCS 0x10159b90
// GLOBAL: MW2MATROX 0x10218330
// GLOBAL: MW23DFX 0x1015f020
// GLOBAL: MW2ATI 0x10093010
// GLOBAL: MW2S3 0x100843b0
// GLOBAL: MW2POWERVR 0x10089550
WrappedRamp g_trackPitch;

// GLOBAL: MW2 0x10176f60
// GLOBAL: MW2GBL 0x100bf0a0
// GLOBAL: MW2PREMERCS 0x10159bb0
// GLOBAL: MW2MATROX 0x102182f0
// GLOBAL: MW23DFX 0x1015efe0
// GLOBAL: MW2ATI 0x10092fd0
// GLOBAL: MW2S3 0x100843d0
// GLOBAL: MW2POWERVR 0x10089510
WrappedRamp g_trackHeading;

#ifndef MW2_PREMERCS
// GLOBAL: MW2 0x10176f74
// GLOBAL: MW2GBL 0x100bf0b4
// GLOBAL: MW2MATROX 0x10218344
// GLOBAL: MW23DFX 0x1015f034
// GLOBAL: MW2ATI 0x10093024
// GLOBAL: MW2S3 0x100843e4
// GLOBAL: MW2POWERVR 0x10089564
MechScalar g_trackMinHeight;
#endif

// The cockpit view's tilt, eased toward g_viewSinks.m_pilotTilt.
// GLOBAL: MW2 0x10176f80
// GLOBAL: MW2GBL 0x100bf0c0
// GLOBAL: MW2PREMERCS 0x10159bd0
// GLOBAL: MW2MATROX 0x10218320
// GLOBAL: MW23DFX 0x1015f010
// GLOBAL: MW2ATI 0x10093000
// GLOBAL: MW2S3 0x100843f0
// GLOBAL: MW2POWERVR 0x10089540
ScalarRamp g_pilotTilt;

// GLOBAL: MW2 0x10176f90
// GLOBAL: MW2GBL 0x100bf0d0
// GLOBAL: MW2PREMERCS 0x10159be0
// GLOBAL: MW2MATROX 0x102182d0
// GLOBAL: MW23DFX 0x1015efc0
// GLOBAL: MW2ATI 0x10092fb0
// GLOBAL: MW2S3 0x10084400
// GLOBAL: MW2POWERVR 0x100894f0
ScalarRamp g_trackOffsetY;

// GLOBAL: MW2 0x10176fa0
// GLOBAL: MW2GBL 0x100bf0e0
// GLOBAL: MW2PREMERCS 0x10159bf0
// GLOBAL: MW2MATROX 0x10218370
// GLOBAL: MW23DFX 0x1015f060
// GLOBAL: MW2ATI 0x10093050
// GLOBAL: MW2S3 0x10084410
// GLOBAL: MW2POWERVR 0x10089590
SavedView g_savedViews[5];

// The cockpit view's pan, eased toward g_viewSinks.m_pilotPan.
// GLOBAL: MW2 0x10177030
// GLOBAL: MW2GBL 0x100bf170
// GLOBAL: MW2PREMERCS 0x10159c80
// GLOBAL: MW2MATROX 0x102182c0
// GLOBAL: MW23DFX 0x1015efb0
// GLOBAL: MW2ATI 0x10092fa0
// GLOBAL: MW2S3 0x100844a0
// GLOBAL: MW2POWERVR 0x100894e0
ScalarRamp g_pilotPan;

// The free camera's forward speed.
// GLOBAL: MW2 0x10177040
// GLOBAL: MW2GBL 0x100bf180
// GLOBAL: MW2PREMERCS 0x10159c90
// GLOBAL: MW2MATROX 0x102182b0
// GLOBAL: MW23DFX 0x1015efa0
// GLOBAL: MW2ATI 0x10092f90
// GLOBAL: MW2S3 0x100844b0
// GLOBAL: MW2POWERVR 0x100894d0
ScalarRamp g_freeEyeSpeed;

// GLOBAL: MW2 0x10177050
// GLOBAL: MW2GBL 0x100bf190
// GLOBAL: MW2PREMERCS 0x10159ca0
// GLOBAL: MW2MATROX 0x102182a0
// GLOBAL: MW23DFX 0x1015ef90
// GLOBAL: MW2ATI 0x10092f80
// GLOBAL: MW2S3 0x100844c0
// GLOBAL: MW2POWERVR 0x100894c0
ScalarRamp g_trackOffsetX;

// Resets the camera: its ramps, the saved views and the view scale, follows the local player
// and resets the camera shake and the zoom.
// FUNCTION: MW2 0x10010ee0
// FUNCTION: MW2GBL 0x10054940
// FUNCTION: MW2PREMERCS 0x100611c0
// FUNCTION: MW2MATROX 0x10008b70
// FUNCTION: MW23DFX 0x1002db70
// FUNCTION: MW2ATI 0x1002ccc0
// FUNCTION: MW2S3 0x1003f690
// FUNCTION: MW2POWERVR 0x10027aa0
void FirstEyepoint(void)
{
	MechS32 i;

	StartScalarRamp(&g_trackOffsetX, 0, 0, 0.5);
	StartScalarRamp(&g_trackOffsetZ, 0, 0, 0.5);
	StartScalarRamp(&g_trackOffsetY, 0, 0, 0.7);
	StartScalarRamp(&g_freeEyeSpeed, 0, 0, 1.0);
	StartScalarRamp(&g_pilotPan, 0, 0, 0.2);
	StartScalarRamp(&g_pilotTilt, 0, 0, 0.2);
	StartWrappedRamp(&g_trackHeading, 0, 0, 0.2, FIXED_CONST(360));
	StartWrappedRamp(&g_trackPitch, 0, 0, 0.2, FIXED_CONST(360));
	g_viewSinks.m_zoomFactor = FIXED_CONST(1);
	for (i = 0; i < 5; i++) {
		g_savedViews[i].m_x = g_savedViews[i].m_y = g_savedViews[i].m_z = 0;
		g_savedViews[i].m_heading = g_savedViews[i].m_pitch = g_savedViews[i].m_roll = 0;
		g_savedViews[i].m_set = 0;
	}

	if (g_players[g_localPlayerId]) {
		g_localPlayer = g_players[g_localPlayerId];
		g_trackedPlayer = g_localPlayerId;
	}

	ResetCameraShake();
	SetViewMode(g_initialViewMode);
}

// Updates the camera for the frame in the view mode GetViewMode picks (the free camera without a
// local player): the cockpit, tracking, external, drop or free camera, driven by INPUT.MAP's
// eyepoint and track sinks.
// FUNCTION: MW2 0x100110f7
// FUNCTION: MW2GBL 0x10054b57
// FUNCTION: MW2PREMERCS 0x100613d7
// FUNCTION: MW2MATROX 0x10008d87
// FUNCTION: MW23DFX 0x1002dc90
// FUNCTION: MW2ATI 0x1002cde0
// FUNCTION: MW2S3 0x1003f7b0
// FUNCTION: MW2POWERVR 0x10027bc0
void UpdateEyepoint(void)
{
	MechS32 mode;
	MechScalar climb;
	MechScalar strafe;
	MechScalar turn;
	MechScalar speed;
	MechScalar pitch;
	MechScalar pan;

	g_normalFov = g_viewSinks.m_zoomFactor;
	ApplyCameraFov(0);
	g_inCockpitView = g_cockpitEyeSteady = 0;
	if (!g_playerCount) {
		mode = c_viewFreeEye;
		SetViewMode(c_viewFreeEye);
		g_localPlayer = NULL;
	}
	else {
		mode = GetViewMode();
		if (!mode) {
			g_localPlayer = g_players[g_localPlayerId];
		}

		if (!g_localPlayer) {
			mode = c_viewFreeEye;
		}
	}

	g_renderSettings.m_blankScene = 0;
	switch (mode) {
	case c_viewOrdinance:
		UpdateOrdinanceView();
		break;
	case c_viewTrack:
#ifdef MW2_FLOAT_SCALARS
		speed = g_deltaTime * g_viewSinks.m_trackDistanceDelta / 0xb5;
		strafe = g_deltaTime * g_viewSinks.m_trackHeightDelta / 0xb5;
		turn = g_viewSinks.m_eyepointTilt;
		pan = g_deltaTime * g_viewSinks.m_eyepointPanDelta / 0xb5;
		if (g_localMechLost && !g_spectating) {
			pan = g_deltaTime * 0.25f;
		}
#else
		speed = MulDiv64(g_viewSinks.m_trackDistanceDelta, g_deltaTime, 0xb5) >> 16;
		strafe = MulDiv64(g_viewSinks.m_trackHeightDelta, g_deltaTime, 0xb5) >> 16;
		turn = g_viewSinks.m_eyepointTilt;
		pan = MulDiv64(g_viewSinks.m_eyepointPanDelta, g_deltaTime, 0xb5);
		if (g_localMechLost && !g_spectating) {
			pan = g_deltaTime << 14;
		}
#endif

		UpdateTrackView(speed, strafe, turn, pan);
		break;
	case c_viewCockpit:
	case c_viewSatellite:
		UpdateCockpitView();
		break;
	case c_viewDrop:
		UpdateDropView();
		break;
	default:
#ifdef MW2_FLOAT_SCALARS
		climb = g_deltaTime * g_viewSinks.m_trackHeightDelta / 0xb5 * 2;
		speed = g_deltaTime * g_viewSinks.m_trackDistanceDelta / 0xb5 * 2;
		strafe = g_deltaTime * g_viewSinks.m_eyepointSlideDelta / 0xb5;
		turn = g_deltaTime * g_viewSinks.m_eyepointPanDelta / 0xb5;
		if (g_viewSinks.m_eyepointTilt > 1e-07f) {
			pitch = g_deltaTime * 45.0f / 0xb5;
		}
		else if (FIXED_IS_NEGATIVE(g_viewSinks.m_eyepointTilt)) {
			pitch = g_deltaTime * -45.0f / 0xb5;
		}
		else {
			pitch = 0;
		}
#else
		climb = MulDiv64(g_viewSinks.m_trackHeightDelta, g_deltaTime, 0xb5) >> 15;
		speed = MulDiv64(g_viewSinks.m_trackDistanceDelta, g_deltaTime, 0xb5) >> 15;
		strafe = MulDiv64(g_viewSinks.m_eyepointSlideDelta, g_deltaTime, 0xb5) >> 16;
		turn = MulDiv64(g_viewSinks.m_eyepointPanDelta, g_deltaTime, 0xb5);
		if (g_viewSinks.m_eyepointTilt > 0) {
			pitch = g_deltaTime * 0x2d0000 / 0xb5;
		}
		else if (g_viewSinks.m_eyepointTilt < 0) {
			pitch = g_deltaTime * -0x2d0000 / 0xb5;
		}
		else {
			pitch = 0;
		}
#endif

		g_viewSinks.m_eyepointTiltReset = 1;
		UpdateFreeEyeView(climb, speed, strafe, turn, pitch);
		break;
	}

	g_viewMode = mode;
	UpdateGridObject();
	TurnBillboards();
}

// FUNCTION: MW2 0x100113af
// FUNCTION: MW2GBL 0x10054e0f
// FUNCTION: MW2PREMERCS 0x1006168f
// FUNCTION: MW2MATROX 0x10009107
// FUNCTION: MW23DFX 0x1002ded0
// FUNCTION: MW2ATI 0x1002d020
// FUNCTION: MW2S3 0x1003f9f0
// FUNCTION: MW2POWERVR 0x10027e00
MechScalar GetCameraFloor(Eyepoint* p_eyepoint)
{
	MechScalar height;

	height = GetHighestSurface(p_eyepoint->m_x, p_eyepoint->m_y, p_eyepoint->m_z);
#ifdef MW2_FLOAT_SCALARS
	if (height > 1e-07f) {
#else
	if (height > 0) {
#endif
		height += 500;
	}
	else {
		height += 200;
	}

	return height;
}

// FUNCTION: MW2 0x10011401
// FUNCTION: MW2GBL 0x10054e61
// FUNCTION: MW2PREMERCS 0x100616e1
// FUNCTION: MW2MATROX 0x1000916a
// FUNCTION: MW23DFX 0x1002df20
// FUNCTION: MW2ATI 0x1002d070
// FUNCTION: MW2S3 0x1003fa40
// FUNCTION: MW2POWERVR 0x10027e50
void SetViewMode(MechS32 p_zoom)
{
	if (g_localMechLost) {
		if (g_lostViewMode == -1) {
			g_lostViewMode = 1;
		}

		p_zoom = g_lostViewMode;
	}

	g_requestedViewMode = p_zoom;
}

// FUNCTION: MW2 0x10011440
// FUNCTION: MW2GBL 0x10054ea0
// FUNCTION: MW2PREMERCS 0x10061720
// FUNCTION: MW2MATROX 0x100091a9
// FUNCTION: MW23DFX 0x1002df50
// FUNCTION: MW2ATI 0x1002d0a0
// FUNCTION: MW2S3 0x1003fa70
// FUNCTION: MW2POWERVR 0x10027e80
MechS32 GetViewMode(void)
{
	return g_requestedViewMode;
}

// Sets the eyepoint's field of view to the normal or the zoomed one (both reset to 1.0 if
// p_reset), and plays a sound when it changes.
// FUNCTION: MW2 0x10011455
// FUNCTION: MW2GBL 0x10054eb5
// FUNCTION: MW2PREMERCS 0x10061735
// FUNCTION: MW2MATROX 0x100091be
// FUNCTION: MW23DFX 0x1002df60
// FUNCTION: MW2ATI 0x1002d0b0
// FUNCTION: MW2S3 0x1003fa80
// FUNCTION: MW2POWERVR 0x10027e90
void ApplyCameraFov(MechS32 p_reset)
{
	MechScalar fov;

	fov = g_eyepoint->m_fovX;
	if (p_reset) {
		g_normalFov = FIXED_CONST(1);
		g_zoomFov = FIXED_CONST(1);
	}

	if (!GetViewMode()) {
		g_eyepoint->m_fovX = g_normalFov;
	}
	else {
		g_eyepoint->m_fovX = g_zoomFov;
	}

	if (g_eyepoint->m_fovX != fov) {
		g_projectionDirty = 1;
		PlaySoundEffect(0x147, 100, 0x40, 5, 0x50);
#ifdef MW2_POWERVR
		// The PowerVR edition's SGL camera takes the field of view too, with the eyepoint's far
		// plane, or none in the map layout (4).
		if (g_cockpitLayoutIndex == 4) {
			FUN_1005ff50(g_a3dMainView.m_camera, g_eyepoint->m_fovX, 50.0f, 0.0f);
		}
		else {
			FUN_1005ff50(g_a3dMainView.m_camera, g_eyepoint->m_fovX, 50.0f, g_eyepoint->m_farPlane);
		}
#endif
	}
}

// Saves the eyepoint's position and orientation (0x00-0x14) to p_view, marking it (p_view[6])
// as set. Returns 0 without both.
// FUNCTION: MW2 0x100114ea
// FUNCTION: MW2GBL 0x10054f4a
// FUNCTION: MW2PREMERCS 0x100617ca
// FUNCTION: MW2MATROX 0x10009258
// FUNCTION: MW23DFX 0x1002dfe0
// FUNCTION: MW2ATI 0x1002d130
// FUNCTION: MW2S3 0x1003fb00
// FUNCTION: MW2POWERVR 0x10027f50
MechS32 SaveView(Eyepoint* p_eyepoint, MechScalar* p_view)
{
	if (p_view == NULL || p_eyepoint == NULL) {
		return 0;
	}

	p_view[0] = p_eyepoint->m_x;
	p_view[1] = p_eyepoint->m_y;
	p_view[2] = p_eyepoint->m_z;
	p_view[3] = p_eyepoint->m_heading;
	p_view[4] = p_eyepoint->m_pitch;
	p_view[5] = p_eyepoint->m_roll;
#ifdef MW2_FLOAT_SCALARS
	/* The mark stays an integer word after the Matrox edition's floats. */
	*(MechS32*) &p_view[6] = 1;
#else
	p_view[6] = 1;
#endif
	return 1;
}

// Restores the eyepoint's position and orientation from p_view, if SaveView set it. Returns
// 0 without both, or when the view is not set.
// FUNCTION: MW2 0x1001156a
// FUNCTION: MW2GBL 0x10054fca
// FUNCTION: MW2PREMERCS 0x1006184a
// FUNCTION: MW2MATROX 0x100092d8
// FUNCTION: MW23DFX 0x1002e020
// FUNCTION: MW2ATI 0x1002d170
// FUNCTION: MW2S3 0x1003fb40
// FUNCTION: MW2POWERVR 0x10027f90
MechS32 RestoreView(Eyepoint* p_eyepoint, MechScalar* p_view)
{
	if (p_view == NULL || p_eyepoint == NULL) {
		return 0;
	}

#ifdef MW2_FLOAT_SCALARS
	if (!*(MechS32*) &p_view[6]) {
		return 0;
	}
#else
	if (!p_view[6]) {
		return 0;
	}
#endif

	p_eyepoint->m_x = p_view[0];
	p_eyepoint->m_y = p_view[1];
	p_eyepoint->m_z = p_view[2];
	p_eyepoint->m_heading = p_view[3];
	p_eyepoint->m_pitch = p_view[4];
	p_eyepoint->m_roll = p_view[5];
	return 1;
}

// Moves the camera to the next (p_next) or previous player, or back to the local player
// (p_home), skipping players who left or whose mechs are gone.
// FUNCTION: MW2 0x100115f4
// FUNCTION: MW2GBL 0x10055054
// FUNCTION: MW2PREMERCS 0x100618d4
// FUNCTION: MW2MATROX 0x10009362
// FUNCTION: MW23DFX 0x1002e070
// FUNCTION: MW2ATI 0x1002d1c0
// FUNCTION: MW2S3 0x1003fb90
// FUNCTION: MW2POWERVR 0x10027fe0
void CycleTrackedPlayer(MechS32 p_next, MechS32 p_home)
{
	MechS32 step;

	step = -1;
	if (!g_playerCount) {
		return;
	}

	if (p_home) {
		g_trackedPlayer = g_localPlayerId;
		step = 0;
	}
	else if (p_next) {
		step = 1;
	}

	g_trackedPlayer += step;
	if (g_trackedPlayer < 0) {
		g_trackedPlayer = g_playerCount - 1;
	}
	else if (g_trackedPlayer >= g_playerCount) {
		g_trackedPlayer = 0;
	}

	g_localPlayer = g_players[g_trackedPlayer];
	if (g_localPlayer->m_flags & 0x4800) {
		CycleTrackedPlayer(p_next, p_home);
	}

	g_viewMode = -1;
}

// Returns the camera player's view: its orientation and, from the cockpit, the position of its
// eye object (at half the object's height outside the external views).
// FUNCTION: MW2 0x100116c3
// FUNCTION: MW2GBL 0x10055123
// FUNCTION: MW2PREMERCS 0x100619a3
// FUNCTION: MW2MATROX 0x10009431
// FUNCTION: MW23DFX 0x1002e0f0
// FUNCTION: MW2ATI 0x1002d240
// FUNCTION: MW2S3 0x1003fc10
// FUNCTION: MW2POWERVR 0x10028060
void GetPlayerEyeView(
	MechScalar* p_pitch,
	MechScalar* p_heading,
	MechScalar* p_roll,
	MechScalar* p_x,
	MechScalar* p_y,
	MechScalar* p_z
)
{
	Player* player;
	MechScalar x;
	MechScalar y;
	MechScalar z;

	*p_pitch = *p_heading = *p_roll = *p_x = *p_y = *p_z = 0;
	player = g_localPlayer;
	if (!player) {
		return;
	}

	*p_pitch = player->m_pitch;
	*p_heading = player->m_heading;
	*p_roll = player->m_roll;
	if (player->m_eyeObj) {
		if (g_eyeHeightOffset) {
			*p_y += *g_eyeHeightOffset;
		}

		TransformPoint(GetObjWorldMatrix(player->m_eyeObj), p_x, p_y, p_z);
		GetObjWorldAngles(player->m_eyeObj, &x, &y, &z);
		if (g_localMechLost) {
			*p_pitch = x;
			*p_heading = y;
			*p_roll = z;
		}
		else {
			*p_pitch += player->m_torsoPitch;
			*p_heading += player->m_torsoTwist;
			*p_roll = FIXED_SHR(z, 1);
		}
	}
	else {
		*p_x = player->m_position.m_x;
		*p_y = player->m_position.m_y;
		*p_z = player->m_position.m_z;
	}
}

// The ordinance view: saves the view and zooms out the first time, then follows the tracked
// shot; once it is gone, returns to the previous view mode (restoring the saved view for the free
// camera).
// FUNCTION: MW2 0x10011819
// FUNCTION: MW2GBL 0x10055279
// FUNCTION: MW2PREMERCS 0x10061af9
// FUNCTION: MW2MATROX 0x100095b0
// FUNCTION: MW23DFX 0x1002e210
// FUNCTION: MW2ATI 0x1002d360
// FUNCTION: MW2S3 0x1003fd30
// FUNCTION: MW2POWERVR 0x10028180
void UpdateOrdinanceView(void)
{
	MechScalar* camera;

	if (g_viewMode != c_viewOrdinance) {
		g_ordinanceReturnMode = g_viewMode;
		SaveView(g_eyepoint, g_ordinanceSavedView);
		g_zoomFov = FIXED_CONST(2);
		ApplyCameraFov(0);
	}

	camera = GetTrackedShotView();
	if (camera) {
		RestoreView(g_eyepoint, camera);
	}
	else {
		SetViewMode(g_ordinanceReturnMode);
		if (g_ordinanceReturnMode == c_viewFreeEye) {
			RestoreView(g_eyepoint, g_ordinanceSavedView);
		}
	}
}

// The track view: places the camera behind the tracked player's mech: p_distance and p_height move it out and up,
// within limits taken from the mech's size the first time, p_turn turns it around the mech and
// p_tilt tilts it. The first call after another view starts its ramps from the current eyepoint.
// FUNCTION: MW2 0x100118bc
// FUNCTION: MW2GBL 0x1005531c
// FUNCTION: MW2PREMERCS 0x10061b9c
// FUNCTION: MW2MATROX 0x10009653
// FUNCTION: MW23DFX 0x1002e280
// FUNCTION: MW2ATI 0x1002d3d0
// FUNCTION: MW2S3 0x1003fda0
// FUNCTION: MW2POWERVR 0x100281f0
void UpdateTrackView(MechScalar p_distance, MechScalar p_height, MechScalar p_tilt, MechScalar p_turn)
{
#ifdef MW2_PREMERCS
	MechScalar dx;
	MechScalar z;
	MechScalar dy;
	MechScalar angle;
	MechScalar dz;
	MechScalar turn;
	MechScalar tilt;
	MechScalar floor;
	MechScalar offsetX;
	MechScalar y;
	MechScalar pitch;
	MechScalar offsetY;
	MechScalar heading;
	MechScalar sine;
	MechScalar cosine;
#else
	MechScalar y;
	MechScalar dx;
	MechScalar z;
	MechScalar dy;
	MechScalar angle;
	MechScalar dz;
	MechScalar turn;
	MechScalar tilt;
	MechScalar floor;
	MechScalar offsetX;
	MechScalar pitch;
	MechScalar offsetY;
	MechScalar sine;
	MechScalar heading;
	MechScalar cosine;
#endif
	MechScalar height;
	BearingDistance distance;
	MechScalar roll;
	MechScalar offsetZ;
	Mech* mech;
	MechScalar unused;
	MechScalar x;

#ifdef MW2_FLOAT_SCALARS
	GetPlayerEyeView(&pitch, &heading, &roll, &x, &y, &z);
	if (g_viewMode != c_viewTrack) {
		if (!g_localMechLost) {
			PlayCockpitSound(0x11, -1);
		}

		if (g_trackDistance == 0) {
			mech = g_players[0]->m_mech;
			g_trackDistance = mech->m_radius * 3;
			g_trackMinDistance = g_trackDistance / 2;
			g_trackMaxDistance = g_trackDistance * 4;
			g_trackHeight = g_trackDistance / 4;
			g_trackMaxHeight = g_trackMaxDistance;
			g_trackMinHeight = -mech->m_height + 200;
		}

		g_trackOffsetX.m_time = g_currentClock;
		g_trackOffsetY.m_time = g_currentClock;
		g_trackOffsetZ.m_time = g_currentClock;
		g_trackHeading.m_time = g_currentClock;
		g_trackPitch.m_time = g_currentClock;
		g_trackOffsetX.m_value = g_eyepoint->m_x - x;
		g_trackOffsetY.m_value = g_eyepoint->m_y - y;
		g_trackOffsetZ.m_value = g_eyepoint->m_z - z;
		g_trackHeading.m_value = g_eyepoint->m_heading;
		g_trackPitch.m_value = g_eyepoint->m_pitch;
		g_eyepoint->m_roll = 0;
		if ((MechFloat) fabs(g_eyepoint->m_x - x) < 1e-07f) {
			g_eyepoint->m_x += 10;
		}

		g_zoomFov = 1;
		ApplyCameraFov(0);
	}

	if ((g_trackDistance += p_distance) > g_trackMaxDistance) {
		g_trackDistance = g_trackMaxDistance;
	}
	else if (g_trackDistance < g_trackMinDistance) {
		g_trackDistance = g_trackMinDistance;
	}

	height = p_height + g_trackHeight;
	g_trackTurn += p_turn;
	g_trackTurn = fmod(g_trackTurn, 360.0);
	dy = y - g_eyepoint->m_y;
	dz = z - g_eyepoint->m_z;
	dx = x - g_eyepoint->m_x;
	GetBearingAndRange(dx, dy, dz, &turn, &unused, &distance, &tilt);
	SetWrappedRampTarget(&g_trackPitch, -tilt - (MechScalar) (p_tilt / 2));
	g_eyepoint->m_pitch = UpdateWrappedRamp(&g_trackPitch);
	SetWrappedRampTarget(&g_trackHeading, turn);
	g_eyepoint->m_heading = UpdateWrappedRamp(&g_trackHeading);
	angle = heading - g_trackTurn;
	angle = fmod(angle, 360.0);
	if (angle < -180) {
		angle += 360;
	}
	else if (angle > 180) {
		angle -= 360;
	}

	cosine = FixedCos(angle);
	sine = FixedSin(angle);
	offsetX = sine * g_trackDistance;
	offsetZ = g_trackDistance * cosine;
	offsetY = height;
	g_trackOffsetX.m_target = offsetX;
	g_eyepoint->m_x = x + UpdateFloatRamp(&g_trackOffsetX);
	g_trackOffsetZ.m_target = offsetZ;
	g_eyepoint->m_z = z + UpdateFloatRamp(&g_trackOffsetZ);
	floor = GetCameraFloor(g_eyepoint);
	if (y + offsetY < floor) {
		offsetY = floor - y;
	}

	g_trackHeight = height;
	if (g_trackHeight > g_trackMaxHeight) {
		g_trackHeight = g_trackMaxHeight;
	}
	else if (g_trackHeight < g_trackMinHeight) {
		g_trackHeight = g_trackMinHeight;
	}

	g_trackOffsetY.m_target = offsetY;
	g_eyepoint->m_y = y + UpdateFloatRamp(&g_trackOffsetY);
#else
	GetPlayerEyeView(&pitch, &heading, &roll, &x, &y, &z);
	if (g_viewMode != c_viewTrack) {
		if (!g_localMechLost) {
			PlayCockpitSound(0x11, -1);
		}

		if (g_trackDistance == 0) {
			mech = g_players[0]->m_mech;
			g_trackDistance = mech->m_radius * 3;
			g_trackMinDistance = g_trackDistance >> 1;
			g_trackMaxDistance = g_trackDistance << 2;
			g_trackHeight = g_trackDistance >> 2;
			g_trackMaxHeight = g_trackMaxDistance;
			g_trackMinHeight = -mech->m_height + 200;
		}

		g_trackOffsetX.m_time = g_currentClock;
		g_trackOffsetY.m_time = g_currentClock;
		g_trackOffsetZ.m_time = g_currentClock;
		g_trackHeading.m_time = g_currentClock;
		g_trackPitch.m_time = g_currentClock;
		g_trackOffsetX.m_value = g_eyepoint->m_x - x;
		g_trackOffsetY.m_value = g_eyepoint->m_y - y;
		g_trackOffsetZ.m_value = g_eyepoint->m_z - z;
		g_trackHeading.m_value = g_eyepoint->m_heading;
		g_trackPitch.m_value = g_eyepoint->m_pitch;
		g_eyepoint->m_roll = 0;
		if (g_eyepoint->m_x == x) {
			g_eyepoint->m_x += 10;
		}

		g_zoomFov = 0x10000;
		ApplyCameraFov(0);
	}

	g_trackDistance += p_distance;
	if (g_trackDistance > g_trackMaxDistance) {
		g_trackDistance = g_trackMaxDistance;
	}
	else if (g_trackDistance < g_trackMinDistance) {
		g_trackDistance = g_trackMinDistance;
	}

	height = p_height + g_trackHeight;
	g_trackTurn += p_turn;
	g_trackTurn %= 0x1680000;
	dy = y - g_eyepoint->m_y;
	dz = z - g_eyepoint->m_z;
	dx = x - g_eyepoint->m_x;
	GetBearingAndRange(dx, dy, dz, &turn, &unused, &distance, &tilt);
	SetWrappedRampTarget(&g_trackPitch, -tilt - (p_tilt >> 1));
	g_eyepoint->m_pitch = UpdateWrappedRamp(&g_trackPitch);
	SetWrappedRampTarget(&g_trackHeading, turn);
	g_eyepoint->m_heading = UpdateWrappedRamp(&g_trackHeading);
	angle = heading - g_trackTurn;
	angle %= 0x1680000;
	if (angle < -0xb40000) {
		angle += 0x1680000;
	}
	else if (angle > 0xb40000) {
		angle -= 0x1680000;
	}

	cosine = FixedCos(angle);
	sine = FixedSin(angle);
	offsetX = FixedMul16(g_trackDistance, sine) >> 13;
	offsetZ = FixedMul16(g_trackDistance, cosine) >> 13;
	offsetY = height;
	g_trackOffsetX.m_target = offsetX;
	g_eyepoint->m_x = x + UpdateRamp(&g_trackOffsetX);
	g_trackOffsetZ.m_target = offsetZ;
	g_eyepoint->m_z = z + UpdateRamp(&g_trackOffsetZ);
	floor = GetCameraFloor(g_eyepoint);
	if (y + offsetY < floor) {
		offsetY = floor - y;
	}

	g_trackHeight = height;
	if (g_trackHeight > g_trackMaxHeight) {
		g_trackHeight = g_trackMaxHeight;
	}
	else if (g_trackHeight < g_trackMinHeight) {
		g_trackHeight = g_trackMinHeight;
	}

	g_trackOffsetY.m_target = offsetY;
	g_eyepoint->m_y = y + UpdateRamp(&g_trackOffsetY);
#endif
}

// Updates the cockpit view each frame: resets the pilot's look ramps after an external view, turns
// the view towards a held glance key (or back ahead once all are released), then places the
// eyepoint unless the camera is shaking.
// FUNCTION: MW2 0x10011cb0
// FUNCTION: MW2GBL 0x10055710
// FUNCTION: MW2PREMERCS 0x10061f8f
// FUNCTION: MW2MATROX 0x10009ae7
// FUNCTION: MW23DFX 0x1002e640
// FUNCTION: MW2ATI 0x1002d790
// FUNCTION: MW2S3 0x10040160
// FUNCTION: MW2POWERVR 0x100285b0
void UpdateCockpitView(void)
{
	if (g_viewMode) {
		g_pilotPan.m_time = g_currentClock;
		g_pilotPan.m_value = 0;
		g_pilotTilt.m_time = g_currentClock;
		g_pilotTilt.m_value = 0;
		ClearCameraShakeKeys();
		ApplyCameraFov(0);
	}

	g_inCockpitView = 1;
	g_cockpitEyeSteady = 0;
	if (g_viewSinks.m_glanceLeft) {
		g_viewSinks.m_pilotPan = FIXED_CONST(-70);
	}
	else if (g_viewSinks.m_glanceRight) {
		g_viewSinks.m_pilotPan = FIXED_CONST(70);
	}
	else if (g_viewSinks.m_glanceUp) {
		g_viewSinks.m_pilotTilt = FIXED_CONST(-50);
	}
	else if (g_viewSinks.m_glanceDown) {
		g_viewSinks.m_pilotTilt = FIXED_CONST(40);
	}
	else if (!g_glanceReleased) {
		g_viewSinks.m_pilotPan = 0;
		g_viewSinks.m_pilotTilt = 0;
	}

	if (!g_viewSinks.m_glanceRight && !g_viewSinks.m_glanceLeft && !g_viewSinks.m_glanceUp &&
		!g_viewSinks.m_glanceDown) {
		g_glanceReleased = 1;
	}
	else {
		g_glanceReleased = 0;
	}

	if (!UpdateCameraShake()) {
		GetCockpitEyeView(
			&g_eyepoint->m_pitch,
			&g_eyepoint->m_heading,
			&g_eyepoint->m_roll,
			&g_eyepoint->m_x,
			&g_eyepoint->m_y,
			&g_eyepoint->m_z
		);
	}
}

// GetPlayerEyeView's view, turned from the cockpit by the pilot's pan and tilt.
// FUNCTION: MW2 0x10011e45
// FUNCTION: MW2GBL 0x100558a5
// FUNCTION: MW2PREMERCS 0x10062124
// FUNCTION: MW2MATROX 0x10009c7c
// FUNCTION: MW23DFX 0x1002e750
// FUNCTION: MW2ATI 0x1002d8a0
// FUNCTION: MW2S3 0x10040270
// FUNCTION: MW2POWERVR 0x100286c0
void GetCockpitEyeView(
	MechScalar* p_pitch,
	MechScalar* p_heading,
	MechScalar* p_roll,
	MechScalar* p_x,
	MechScalar* p_y,
	MechScalar* p_z
)
{
	MechScalar pan;
	MechScalar tilt;

	pan = 0;
	tilt = 0;
	GetPlayerEyeView(p_pitch, p_heading, p_roll, p_x, p_y, p_z);
	if (!g_localMechLost) {
		g_pilotPan.m_target = g_viewSinks.m_pilotPan;
		pan = UpdateScalarRamp(&g_pilotPan);
		g_pilotTilt.m_target = g_viewSinks.m_pilotTilt;
		tilt = UpdateScalarRamp(&g_pilotTilt);
		*p_heading += pan;
		*p_pitch += tilt;
	}

	g_cockpitEyeSteady = 1;
}

// Switches to the drop view (mode 4): the camera starts level at the mech and falls, turning.
// FUNCTION: MW2 0x10011edc
// FUNCTION: MW2GBL 0x1005593c
// FUNCTION: MW2PREMERCS 0x100621bb
// FUNCTION: MW2MATROX 0x10009d1d
// FUNCTION: MW23DFX 0x1002e7d0
// FUNCTION: MW2ATI 0x1002d920
// FUNCTION: MW2S3 0x100402f0
// FUNCTION: MW2POWERVR 0x10028740
void UpdateDropView(void)
{
	MechScalar pitch;
	MechScalar heading;
	MechScalar roll;
	MechScalar x;
	MechScalar y;
	MechScalar z;

	GetPlayerEyeView(&pitch, &heading, &roll, &x, &y, &z);
	if (g_viewMode != c_viewDrop) {
		g_dropSpeed = 0;
		g_eyepoint->m_pitch = FIXED_CONST(90);
		g_dropStartClock = g_currentClock;
		ApplyCameraFov(0);
	}

	IntegrateMidpoint(&g_eyepoint->m_y, &g_dropSpeed, g_dropAcceleration, g_deltaTime);
	g_eyepoint->m_x = x;
	g_eyepoint->m_z = z;
	g_eyepoint->m_heading += (g_currentClock - g_dropStartClock) * FIXED_LITERAL(300, 0.007f);
}

// Moves the free camera (mode 2): p_climb raises it, p_speed drives it forward (eased),
// p_strafe moves it sideways, and p_turn and p_pitch turn it. It stays above the ground.
// FUNCTION: MW2 0x10011f9a
// FUNCTION: MW2GBL 0x100559fa
// FUNCTION: MW2PREMERCS 0x10062279
// FUNCTION: MW2MATROX 0x10009e0a
// FUNCTION: MW23DFX 0x1002e8a0
// FUNCTION: MW2ATI 0x1002d9f0
// FUNCTION: MW2S3 0x100403c0
// FUNCTION: MW2POWERVR 0x10028810
void UpdateFreeEyeView(
	MechScalar p_climb,
	MechScalar p_speed,
	MechScalar p_strafe,
	MechScalar p_turn,
	MechScalar p_pitch
)
{
	MechScalar sinHeading;
	MechScalar cosHeading;
	MechScalar sinPitch;
	MechScalar floor;
	MechScalar speed;
	MechScalar cosPitch;

#ifdef MW2_FLOAT_SCALARS
	sinHeading = FixedSin(g_eyepoint->m_heading);
	cosHeading = FixedCos(g_eyepoint->m_heading);
	sinPitch = FixedSin(g_eyepoint->m_pitch);
	cosPitch = FixedCos(g_eyepoint->m_pitch);
	if (g_viewMode != c_viewFreeEye) {
		if (g_localMechLost) {
			g_eyepoint->m_x -= g_trackDistance * sinHeading;
			g_eyepoint->m_z -= g_trackDistance * cosHeading;
		}

		g_eyepoint->m_roll = 0;
		g_freeEyeSpeed.m_value = 0;
		g_freeEyeSpeed.m_time = g_currentClock;
		g_zoomFov = g_normalFov;
		ApplyCameraFov(0);
	}

	g_eyepoint->m_x += p_strafe * cosHeading;
	g_eyepoint->m_z -= p_strafe * sinHeading;
	g_eyepoint->m_pitch -= p_pitch;
	if (g_eyepoint->m_pitch > 90) {
		g_eyepoint->m_pitch = 90;
	}
	else if (g_eyepoint->m_pitch < -90) {
		g_eyepoint->m_pitch = -90;
	}

	g_eyepoint->m_y += p_climb * 4;
	g_freeEyeSpeed.m_target = p_speed * 16;
	speed = UpdateFloatRamp(&g_freeEyeSpeed);
	if ((MechFloat) fabs(speed) < 32.0f) {
		speed = 0;
	}

	g_eyepoint->m_heading += p_turn;
	g_eyepoint->m_x -= (speed * sinHeading) * cosPitch;
	g_eyepoint->m_z -= (speed * cosHeading) * cosPitch;
	floor = GetCameraFloor(g_eyepoint);
	if (g_eyepoint->m_y < floor) {
		g_eyepoint->m_y = max(g_eyepoint->m_y, floor);
	}
#else
	sinHeading = FixedSin(g_eyepoint->m_heading);
	cosHeading = FixedCos(g_eyepoint->m_heading);
	sinPitch = FixedSin(g_eyepoint->m_pitch);
	cosPitch = FixedCos(g_eyepoint->m_pitch);
	if (g_viewMode != c_viewFreeEye) {
		if (g_localMechLost) {
			g_eyepoint->m_x -= FixedMul16(g_trackDistance, sinHeading) >> 13;
			g_eyepoint->m_z -= FixedMul16(g_trackDistance, cosHeading) >> 13;
		}

		g_eyepoint->m_roll = 0;
		g_freeEyeSpeed.m_value = 0;
		g_freeEyeSpeed.m_time = g_currentClock;
		g_zoomFov = g_normalFov;
		ApplyCameraFov(0);
	}

	g_eyepoint->m_x += FixedMul16(p_strafe, cosHeading) >> 11;
	g_eyepoint->m_z -= FixedMul16(p_strafe, sinHeading) >> 11;
	g_eyepoint->m_pitch -= p_pitch;
	if (g_eyepoint->m_pitch > 0x5a0000) {
		g_eyepoint->m_pitch = 0x5a0000;
	}
	else if (g_eyepoint->m_pitch < -0x5a0000) {
		g_eyepoint->m_pitch = -0x5a0000;
	}

	g_eyepoint->m_y += p_climb * 4;
	g_freeEyeSpeed.m_target = p_speed * 16;
	speed = UpdateRamp(&g_freeEyeSpeed);
	if (speed < 0x20 && speed > -0x20) {
		speed = 0;
	}

	g_eyepoint->m_heading += p_turn;
	g_eyepoint->m_x -= FixedMul16(FixedMul16(speed, sinHeading) >> 13, cosPitch) >> 13;
	g_eyepoint->m_z -= FixedMul16(FixedMul16(speed, cosHeading) >> 13, cosPitch) >> 13;
	floor = GetCameraFloor(g_eyepoint);
	if (g_eyepoint->m_y < floor) {
		g_eyepoint->m_y = max(g_eyepoint->m_y, floor);
	}
#endif
}

// Turns the world's shapes of types 0x10 and 0x60 to face the eyepoint, or to a fixed angle when
// IsSatelliteView is set.
#ifdef MW2_SHAPE_GRID
// FUNCTION: MW2PREMERCS 0x100624e9
void TurnBillboards(void)
{
	MechScalar pitch;
	Shape* shape;
	SceneObject* obj;
	MechScalar z;
	MechScalar y;
	MechScalar x;
	MechScalar heading;
	MechS32 cell;
	Shape* root;

	// The early Mercenaries build's walks every cell of the shape grid.
	cell = 0;
	ListAllShapeGridCells();
	for (root = g_shapeGridLists[cell]; root; root = g_shapeGridLists[cell]) {
		cell++;
		for (shape = root->m_next; shape; shape = shape->m_next) {
			if ((shape->m_kind & 0xf0) == 0x10 || (shape->m_kind & 0xf0) == 0x60) {
				obj = shape->m_object;
				if (obj) {
					GetObjPosition(obj, &x, &y, &z);
					if (IsSatelliteView()) {
						heading = FIXED_CONST(180);
						pitch = FIXED_CONST(-45);
					}
					else {
						heading = FixedAtan2(g_eyepoint->m_x - x, g_eyepoint->m_z - z);
						pitch = 0;
					}

					SetObjRotation(obj, pitch, heading, 0, 0);
					UpdateObj(obj);
				}
			}
		}
	}
}
#else
// FUNCTION: MW2 0x1001220a
// FUNCTION: MW2GBL 0x10055c6a
// FUNCTION: MW2MATROX 0x1000a065
// FUNCTION: MW23DFX 0x1002ea80
// FUNCTION: MW2ATI 0x1002dbd0
// FUNCTION: MW2S3 0x100405a0
// FUNCTION: MW2POWERVR 0x100289f0
void TurnBillboards(void)
{
	MechScalar pitch;
	Shape* shape;
	SceneObject* obj;
	MechScalar z;
	MechScalar y;
	MechScalar x;
	MechScalar heading;

	for (shape = g_sceneShapes->m_next; shape; shape = shape->m_next) {
		if ((shape->m_kind & 0xf0) == 0x10 || (shape->m_kind & 0xf0) == 0x60) {
			obj = shape->m_object;
			if (obj) {
				GetObjPosition(obj, &x, &y, &z);
				if (IsSatelliteView()) {
					heading = FIXED_CONST(180);
					pitch = FIXED_CONST(-45);
				}
				else {
					heading = FixedAtan2(g_eyepoint->m_x - x, g_eyepoint->m_z - z);
					pitch = 0;
				}

				SetObjRotation(obj, pitch, heading, 0, 0);
				UpdateObj(obj);
			}
		}
	}
}
#endif

#ifdef MW2_POWERVR
// Turns the world's shapes of type 0x20 to the eyepoint's heading, or to a fixed angle when
// IsSatelliteView is set; the PowerVR edition's renderer draws them as SGL objects.
// FUNCTION: MW2POWERVR 0x10028ac0
void FUN_10028ac0(void)
{
	Shape* shape;
	SceneObject* obj;

	for (shape = g_sceneShapes->m_next; shape; shape = shape->m_next) {
		if ((shape->m_kind & 0xf0) == 0x20) {
			obj = shape->m_object;
			if (obj) {
				if (IsSatelliteView()) {
					SetObjRotation(obj, FIXED_CONST(-45), FIXED_CONST(180), 0, 0);
				}
				else {
					SetObjRotation(obj, 0, g_eyepoint->m_heading, 0, 0);
				}
			}
		}
	}
}
#endif

// The S3 edition ends this object with the cockpit panels, which 1.1 has in config.c's.
#ifdef MW2_S3
#include "cockpitpanels.c"
#endif
