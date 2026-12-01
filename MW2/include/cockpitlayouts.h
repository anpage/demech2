#ifndef COCKPITLAYOUTS_H
#define COCKPITLAYOUTS_H

struct CockpitLayout;
struct CockpitReadout;

// The globals of cockpitlayouts.c that other units use.
#ifdef __cplusplus
extern "C"
{
#endif

	extern struct CockpitReadout* g_cockpitReadout;
	extern struct CockpitLayout* g_cockpitLayouts[6];

#ifdef __cplusplus
}
#endif

#endif // COCKPITLAYOUTS_H
