#ifndef DAMAGEPANEL_H
#define DAMAGEPANEL_H

#include "mech.h"
#include "targeting.h"
#include "types.h"

// The functions and globals of damagepanel.c that other units use.
#ifdef __cplusplus
extern "C"
{
#endif

#ifdef MW2_EIGHT_HUD_LAYOUTS
	extern PANE g_outlinePartRects[8][16];
#else
extern PANE g_outlinePartRects[16];
#endif
	extern MechS32 g_frameOutlineParts;

	void InitDamagePanel(void);
#ifdef MW2_MFD_PANELS
	void DrawDamageOutline(Mech* p_mech, PANE* p_target, MechS32 p_slot);
#else
void DrawDamageOutline(Mech* p_mech, PANE* p_target);
#endif
	void DrawArmorBars(Mech* p_mech, PANE* p_target);

#ifdef __cplusplus
}
#endif

#endif // DAMAGEPANEL_H
