#ifndef INPUTMAP_H
#define INPUTMAP_H

#include "fixedfloat.h"
#include "playersteering.h"
#include "types.h"

// The outputs of INPUT.MAP's sinks past the steering, which the originals keep in one block (their
// byte sinks lie back to back): pilot_tilt and pilot_pan are the cockpit view's look offsets,
// zoom_factor the view scale (16.16, reset to 1 by FirstEyepoint), and the glance sinks look aside
// while one is held.
// SIZE 0x40
typedef struct ViewSinks {
	MechScalar m_pilotTilt;          // 0x00
	MechScalar m_pilotPan;           // 0x04
	MechScalar m_eyepointTilt;       // 0x08
	MechScalar m_eyepointPanDelta;   // 0x0c
	MechScalar m_eyepointSlideDelta; // 0x10
	MechScalar m_trackDistanceDelta; // 0x14
	MechScalar m_trackHeightDelta;   // 0x18
	MechScalar m_zoomFactor;         // 0x1c
	MechS8 m_pilotTiltPlus;          // 0x20
	MechS8 m_pilotTiltMinus;         // 0x21
	MechS8 m_pilotTiltReset;         // 0x22
	MechS8 m_pilotPanPlus;           // 0x23
	MechS8 m_pilotPanMinus;          // 0x24
	MechS8 m_pilotPanReset;          // 0x25
	volatile MechS8
		m_glanceLeft; // 0x26 — volatile: the optimized 3Dfx edition loads the glance keys again for every test
	volatile MechS8 m_glanceRight;    // 0x27
	volatile MechS8 m_glanceUp;       // 0x28
	volatile MechS8 m_glanceDown;     // 0x29
	MechS8 m_eyepointTiltPlus;        // 0x2a
	MechS8 m_eyepointTiltMinus;       // 0x2b
	MechS8 m_eyepointTiltReset;       // 0x2c
	MechS8 m_eyepointPanPlus;         // 0x2d
	MechS8 m_eyepointPanMinus;        // 0x2e
	MechS8 m_eyepointPanReset;        // 0x2f
	MechS8 m_eyepointSlidePlus;       // 0x30
	MechS8 m_eyepointSlideMinus;      // 0x31
	MechS8 m_trackDistancePlus;       // 0x32
	MechS8 m_trackDistanceMinus;      // 0x33
	MechS8 m_trackHeightPlus;         // 0x34
	MechS8 m_trackHeightMinus;        // 0x35
	MechS8 m_zoomFactorPlus;          // 0x36
	MechS8 m_zoomFactorMinus;         // 0x37
	MechS8 m_zoomFactorReset;         // 0x38
	undefined m_unk0x39[0x40 - 0x39]; // 0x39
} ViewSinks;

// The menu's sinks: its item and value axes and their keys.
// SIZE 0x10
typedef struct MenuSinks {
	MechScalar m_item;      // 0x00
	MechScalar m_value;     // 0x04
	undefined m_unk0x08[2]; // 0x08
	MechS8 m_itemReset;     // 0x0a
	undefined m_unk0x0b[2]; // 0x0b
	MechS8 m_valueReset;    // 0x0d
	MechS8 m_enter;         // 0x0e
	MechS8 m_abort;         // 0x0f
} MenuSinks;

// The functions and globals of inputmap.c that other units use.
#ifdef __cplusplus
extern "C"
{
#endif

	extern PlayerSteering g_localSteering;
	extern ViewSinks g_viewSinks;
	extern MenuSinks g_menuSinks;

	MechS32 RegisterInputDevice(MechChar* p_name);
	MechS32 FindInputDevice(MechChar* p_name);
	MechS32 FindInputAxis(MechS32 p_device, MechChar* p_name);
	MechS32 FindInputButton(MechS32 p_device, MechChar* p_name);
	MechS32 LoadInputMap(void);
	MechS32 LoadGamekeyMap(void);
	void FirstInputs(void);
	void UpdateInputs(void);
	void CloseInputDevices(void);
	void DisableGameplayInput(void);
	void EnableGameplayInput(void);
	MechS16 LookupGameKey(MechS16 p_keyCode);
	void ReportInputDeviceError(MechS32 p_code, MechChar* p_channel, MechChar* p_device);

#ifdef __cplusplus
}
#endif

#endif // INPUTMAP_H
