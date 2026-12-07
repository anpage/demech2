/* The cockpit panels: their layout, set-up, per-frame update and warnings. Not a unit of its own
   but in GBL: 1.1 has these in config.c's object, ahead of its other functions, the Matrox edition
   at the end of staticmem.c's, the S3 edition at the end of eyepoint.c's, and the 3Dfx edition at
   the end of targeting.c's, so config.c includes this file in 1.1's build, staticmem.c in the
   Matrox edition's, eyepoint.c in the S3 edition's and targeting.c in the 3Dfx edition's. GBL has
   them in an object of their own, after timedoverlays.c's, and builds this file as a unit. */
#include "ammobin.h"
#include "anim2d.h"
#include "approxlen.h"
#include "bargauges.h"
#include "cockpit.h"
#include "cockpitframe.h"
#include "cockpitpanel.h"
#include "config.h"
#include "damagepanel.h"
#include "decomp.h"
#include "environment.h"
#include "eyepoint.h"
#include "fadepal.h"
#include "fixedfloat.h"
#include "gamekeys.h"
#include "hud.h"
#include "loadres.h"
#include "mech.h"
#include "mechdamage.h"
#include "mechviewpanel.h"
#include "midi.h"
#include "mw2prj.h"
#include "network.h"
#include "objectanim.h"
#include "palette.h"
#include "players.h"
#include "point.h"
#include "poolsizes.h"
#include "random.h"
#include "recttransition.h"
#include "reel.h"
#include "render.h"
#include "resource.h"
#include "resourcename.h"
#include "resourceref.h"
#include "screenscale.h"
#include "screenshot.h"
#include "simmain.h"
#include "soundconfig.h"
#include "soundfx.h"
#include "speech.h"
#include "staticmem.h"
#include "statuspanels.h"
#include "targeting.h"
#include "targetpanel.h"
#include "types.h"
#include "weapondata.h"
#include "weaponpanel.h"
#include "weapons.h"
#include "weaponslot.h"

#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

// The cockpit panels' rectangles (c_panelCount: 26, GBL's 30, the early Mercenaries build's 34), in 320x200 screen
// coordinates (ScaleCockpitLayout scales them to the screen).
#if defined(MW2_THIRTY_FOUR_PANELS)
// The early Mercenaries build's 34.
// GLOBAL: MW2PREMERCS 0x100b2100
PANE g_cockpitPanelPanes[c_panelCount] = {
	{&g_mainPixelBuffer, 13, 10, 80, 60},     {&g_mainPixelBuffer, 260, 145, 312, 197},
	{&g_mainPixelBuffer, 258, 145, 309, 179}, {&g_mainPixelBuffer, 214, 15, 256, 23},
	{&g_mainPixelBuffer, 214, 25, 256, 33},   {&g_mainPixelBuffer, 214, 35, 256, 43},
	{&g_mainPixelBuffer, 214, 45, 256, 53},   {&g_mainPixelBuffer, 214, 55, 256, 63},
	{&g_mainPixelBuffer, 214, 65, 256, 73},   {&g_mainPixelBuffer, 214, 75, 256, 83},
	{&g_mainPixelBuffer, 268, 15, 319, 23},   {&g_mainPixelBuffer, 268, 25, 319, 33},
	{&g_mainPixelBuffer, 268, 35, 319, 43},   {&g_mainPixelBuffer, 268, 45, 319, 53},
	{&g_mainPixelBuffer, 268, 55, 319, 63},   {&g_mainPixelBuffer, 268, 65, 319, 73},
	{&g_mainPixelBuffer, 268, 75, 319, 83},   {&g_mainPixelBuffer, 10, 145, 61, 179},
	{&g_mainPixelBuffer, 10, 183, 70, 199},   {&g_mainPixelBuffer, 30, 70, 300, 170},
	{&g_mainPixelBuffer, 30, 70, 300, 170},   {&g_mainPixelBuffer, 55, 190, 120, 199},
	{&g_mainPixelBuffer, 258, 95, 309, 129},  {&g_mainPixelBuffer, 250, 188, 273, 199},
	{&g_mainPixelBuffer, 122, 130, 199, 194}, {&g_mainPixelBuffer, 144, 136, 177, 188},
	{&g_mainPixelBuffer, 10, 95, 61, 129},    {&g_mainPixelBuffer, 5, 74, 80, 84},
	{&g_mainPixelBuffer, 115, 1, 205, 35},    {&g_mainPixelBuffer, 10, 136, 70, 145},
	{&g_mainPixelBuffer, 0, 0, 20, 20},       {&g_mainPixelBuffer, 71, 145, 122, 179},
	{&g_mainPixelBuffer, 132, 145, 183, 179}, {&g_mainPixelBuffer, 193, 145, 244, 179},
};
#elif defined(MW2_FOURTEEN_WEAPON_SLOTS)
// GBL's 30: seven weapon panels in each column.
PANE g_cockpitPanelPanes[c_panelCount] = {
	{&g_mainPixelBuffer, 13, 10, 80, 60},     {&g_mainPixelBuffer, 260, 145, 312, 197},
	{&g_mainPixelBuffer, 258, 145, 309, 175}, {&g_mainPixelBuffer, 214, 15, 256, 23},
	{&g_mainPixelBuffer, 214, 25, 256, 33},   {&g_mainPixelBuffer, 214, 35, 256, 43},
	{&g_mainPixelBuffer, 214, 45, 256, 53},   {&g_mainPixelBuffer, 214, 55, 256, 63},
	{&g_mainPixelBuffer, 214, 65, 256, 73},   {&g_mainPixelBuffer, 214, 75, 256, 83},
	{&g_mainPixelBuffer, 268, 15, 319, 23},   {&g_mainPixelBuffer, 268, 25, 319, 33},
	{&g_mainPixelBuffer, 268, 35, 319, 43},   {&g_mainPixelBuffer, 268, 45, 319, 53},
	{&g_mainPixelBuffer, 268, 55, 319, 63},   {&g_mainPixelBuffer, 268, 65, 319, 73},
	{&g_mainPixelBuffer, 268, 75, 319, 83},   {&g_mainPixelBuffer, 10, 145, 62, 179},
	{&g_mainPixelBuffer, 10, 183, 70, 199},   {&g_mainPixelBuffer, 30, 70, 300, 170},
	{&g_mainPixelBuffer, 30, 70, 300, 170},   {&g_mainPixelBuffer, 55, 190, 120, 199},
	{&g_mainPixelBuffer, 275, 130, 317, 195}, {&g_mainPixelBuffer, 250, 188, 273, 199},
	{&g_mainPixelBuffer, 110, 175, 169, 189}, {&g_mainPixelBuffer, 170, 175, 209, 189},
	{&g_mainPixelBuffer, 210, 175, 249, 189}, {&g_mainPixelBuffer, 1, 74, 35, 111},
	{&g_mainPixelBuffer, 115, 1, 205, 35},    {&g_mainPixelBuffer, 10, 136, 70, 145},
};
#else
// GLOBAL: MW2 0x100adf58
// GLOBAL: MW2GBL 0x1009b128
// GLOBAL: MW2MATROX 0x100b1478
// GLOBAL: MW23DFX 0x1024c8b8
// GLOBAL: MW2ATI 0x10180c38
// GLOBAL: MW2S3 0x10076608
// GLOBAL: MW2POWERVR 0x101abb68
PANE g_cockpitPanelPanes[c_panelCount] = {
	{&g_mainPixelBuffer, 13, 10, 80, 60},
	{&g_mainPixelBuffer, 260, 145, 312, 197},
	{&g_mainPixelBuffer, 258, 145, 309, 175},
	{&g_mainPixelBuffer, 214, 15, 256, 23},
	{&g_mainPixelBuffer, 214, 25, 256, 33},
	{&g_mainPixelBuffer, 214, 35, 256, 43},
	{&g_mainPixelBuffer, 214, 45, 256, 53},
	{&g_mainPixelBuffer, 214, 55, 256, 63},
	{&g_mainPixelBuffer, 268, 15, 319, 23},
	{&g_mainPixelBuffer, 268, 25, 319, 33},
	{&g_mainPixelBuffer, 268, 35, 319, 43},
	{&g_mainPixelBuffer, 268, 45, 319, 53},
	{&g_mainPixelBuffer, 268, 55, 319, 63},
	{&g_mainPixelBuffer, 10, 145, 62, 179},
	{&g_mainPixelBuffer, 10, 183, 70, 199},
	{&g_mainPixelBuffer, 30, 70, 300, 170},
	{&g_mainPixelBuffer, 30, 70, 300, 170},
	{&g_mainPixelBuffer, 55, 190, 120, 199},
	{&g_mainPixelBuffer, 275, 130, 317, 195},
	{&g_mainPixelBuffer, 250, 188, 273, 199},
	{&g_mainPixelBuffer, 110, 175, 169, 189},
	{&g_mainPixelBuffer, 170, 175, 209, 189},
	{&g_mainPixelBuffer, 210, 175, 249, 189},
	{&g_mainPixelBuffer, 1, 74, 35, 111},
	{&g_mainPixelBuffer, 115, 1, 205, 35},
#ifdef MW2_POWERVR
	// The PowerVR edition's last panel is 6 pixels higher.
	{&g_mainPixelBuffer, 10, 130, 70, 139},
#else
	{&g_mainPixelBuffer, 10, 136, 70, 145},
#endif
};
#endif

// The panels' text positions (16.16 fractions of their rectangles).
#if defined(MW2_THIRTY_FOUR_PANELS)
// GLOBAL: MW2PREMERCS 0x100b23a8
Point g_cockpitPanelTextOrigins[c_panelCount] = {{0, 0},           {0, 0},
												 {0, 0},           {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0, 0},
												 {0, 0},           {0, 0},
												 {0, 0},           {0, 0},
												 {0x0, 0x4000},    {0, 0},
												 {0x3333, 0x3333}, {0x0, 0x8000},
												 {0x3333, 0x4000}, {0, 0},
												 {0, 0},           {0, 0},
												 {0, 0},           {0, 0},
												 {0, 0},           {0, 0}};
#elif defined(MW2_FOURTEEN_WEAPON_SLOTS)
Point g_cockpitPanelTextOrigins[c_panelCount] = {
	{0, 0},           {0, 0},           {0, 0},           {0x11ec, 0x2148}, {0x11ec, 0x2148}, {0x11ec, 0x2148},
	{0x11ec, 0x2148}, {0x11ec, 0x2148}, {0x11ec, 0x2148}, {0x11ec, 0x2148}, {0x11ec, 0x2148}, {0x11ec, 0x2148},
	{0x11ec, 0x2148}, {0x11ec, 0x2148}, {0x11ec, 0x2148}, {0x11ec, 0x2148}, {0x11ec, 0x2148}, {0, 0},
	{0, 0},           {0, 0},           {0, 0},           {0, 0},           {0, 0xe666},      {0, 0},
	{0, 0xa666},      {0, 0xa666},      {0, 0xa666},      {0, 0},           {0, 0},           {0, 0},
};
#else
// GLOBAL: MW2 0x100ae160
// GLOBAL: MW2GBL 0x1009b380
// GLOBAL: MW2MATROX 0x100b1680
// GLOBAL: MW23DFX 0x1024cac0
// GLOBAL: MW2ATI 0x10180e40
// GLOBAL: MW2S3 0x10076810
// GLOBAL: MW2POWERVR 0x101abd70
Point g_cockpitPanelTextOrigins[c_panelCount] = {{0, 0},           {0, 0},
												 {0, 0},           {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0x11ec, 0x2148},
												 {0x11ec, 0x2148}, {0, 0},
												 {0, 0},           {0, 0},
												 {0, 0},           {0, 0},
												 {0, 0xe666},      {0, 0},
												 {0, 0xa666},      {0, 0xa666},
												 {0, 0xa666},      {0, 0},
												 {0, 0},           {0, 0}};
#endif

// The transitions of panels 13 and 2.

// GLOBAL: MW2 0x100ae230
// GLOBAL: MW2GBL 0x1009b470
// GLOBAL: MW2PREMERCS 0x100b24b8
// GLOBAL: MW2MATROX 0x100b1750
// GLOBAL: MW23DFX 0x1024cb90
// GLOBAL: MW2ATI 0x10180f10
// GLOBAL: MW2S3 0x100768e0
// GLOBAL: MW2POWERVR 0x101abe40
RectTransitionState g_targetTransitionState = {0, 0, 0};

// GLOBAL: MW2 0x100ae240
// GLOBAL: MW2GBL 0x1009b480
// GLOBAL: MW2PREMERCS 0x100b24c8
// GLOBAL: MW2MATROX 0x100b1760
// GLOBAL: MW23DFX 0x1024cba0
// GLOBAL: MW2ATI 0x10180f20
// GLOBAL: MW2S3 0x100768f0
// GLOBAL: MW2POWERVR 0x101abe50
RectTransitionState g_mechViewTransitionState = {0, 0, 0};

// GLOBAL: MW2 0x100ae250
// GLOBAL: MW2GBL 0x1009b490
// GLOBAL: MW2PREMERCS 0x100b24d8
// GLOBAL: MW2MATROX 0x100b1770
// GLOBAL: MW23DFX 0x1024cbb0
// GLOBAL: MW2ATI 0x10180f30
// GLOBAL: MW2S3 0x10076900
// GLOBAL: MW2POWERVR 0x101abe60
PANE g_targetTransitionFirst = {NULL, 0x8000, 0x8000, 0x8000, 0x8000};

// GLOBAL: MW2 0x100ae268
// GLOBAL: MW2GBL 0x1009b4a8
// GLOBAL: MW2PREMERCS 0x100b24f0
// GLOBAL: MW2MATROX 0x100b1788
// GLOBAL: MW23DFX 0x1024cbc8
// GLOBAL: MW2ATI 0x10180f48
// GLOBAL: MW2S3 0x10076918
// GLOBAL: MW2POWERVR 0x101abe78
PANE g_targetTransitionSecond = {NULL, 0, 0, 0x10000, 0x10000};

// GLOBAL: MW2 0x100ae280
// GLOBAL: MW2GBL 0x1009b4c0
// GLOBAL: MW2PREMERCS 0x100b2508
// GLOBAL: MW2MATROX 0x100b17a0
// GLOBAL: MW23DFX 0x1024cbe0
// GLOBAL: MW2ATI 0x10180f60
// GLOBAL: MW2S3 0x10076930
// GLOBAL: MW2POWERVR 0x101abe90
PANE g_targetTransitionRect = {NULL, 0, 0, 0, 0};

// GLOBAL: MW2 0x100ae298
// GLOBAL: MW2GBL 0x1009b4d8
// GLOBAL: MW2PREMERCS 0x100b2520
// GLOBAL: MW2MATROX 0x100b17b8
// GLOBAL: MW23DFX 0x1024cbf8
// GLOBAL: MW2ATI 0x10180f78
// GLOBAL: MW2S3 0x10076948
// GLOBAL: MW2POWERVR 0x101abea8
RectTransitionDef g_targetTransitionDef =
	{0xb5, &g_targetTransitionFirst, &g_targetTransitionSecond, &g_targetTransitionRect};

// GLOBAL: MW2 0x100ae2a8
// GLOBAL: MW2GBL 0x1009b4e8
// GLOBAL: MW2PREMERCS 0x100b2530
// GLOBAL: MW2MATROX 0x100b17c8
// GLOBAL: MW23DFX 0x1024cc08
// GLOBAL: MW2ATI 0x10180f88
// GLOBAL: MW2S3 0x10076958
// GLOBAL: MW2POWERVR 0x101abeb8
RectTransition g_targetTransition = {&g_targetTransitionState, &g_targetTransitionDef};

// GLOBAL: MW2 0x100ae2b0
// GLOBAL: MW2GBL 0x1009b4f0
// GLOBAL: MW2PREMERCS 0x100b2538
// GLOBAL: MW2MATROX 0x100b17d0
// GLOBAL: MW23DFX 0x1024cc10
// GLOBAL: MW2ATI 0x10180f90
// GLOBAL: MW2S3 0x10076960
// GLOBAL: MW2POWERVR 0x101abec0
PANE g_mechViewTransitionFirst = {NULL, 0x8000, 0x8000, 0x8000, 0x8000};

// GLOBAL: MW2 0x100ae2c8
// GLOBAL: MW2GBL 0x1009b508
// GLOBAL: MW2PREMERCS 0x100b2550
// GLOBAL: MW2MATROX 0x100b17e8
// GLOBAL: MW23DFX 0x1024cc28
// GLOBAL: MW2ATI 0x10180fa8
// GLOBAL: MW2S3 0x10076978
// GLOBAL: MW2POWERVR 0x101abed8
PANE g_mechViewTransitionSecond = {NULL, 0, 0, 0x10000, 0x10000};

// GLOBAL: MW2 0x100ae2e0
// GLOBAL: MW2GBL 0x1009b520
// GLOBAL: MW2PREMERCS 0x100b2568
// GLOBAL: MW2MATROX 0x100b1800
// GLOBAL: MW23DFX 0x1024cc40
// GLOBAL: MW2ATI 0x10180fc0
// GLOBAL: MW2S3 0x10076990
// GLOBAL: MW2POWERVR 0x101abef0
PANE g_mechViewTransitionRect = {NULL, 0, 0, 0, 0};

// GLOBAL: MW2 0x100ae2f8
// GLOBAL: MW2GBL 0x1009b538
// GLOBAL: MW2PREMERCS 0x100b2580
// GLOBAL: MW2MATROX 0x100b1818
// GLOBAL: MW23DFX 0x1024cc58
// GLOBAL: MW2ATI 0x10180fd8
// GLOBAL: MW2S3 0x100769a8
// GLOBAL: MW2POWERVR 0x101abf08
RectTransitionDef g_mechViewTransitionDef =
	{0xb5, &g_mechViewTransitionFirst, &g_mechViewTransitionSecond, &g_mechViewTransitionRect};

// GLOBAL: MW2 0x100ae308
// GLOBAL: MW2GBL 0x1009b548
// GLOBAL: MW2PREMERCS 0x100b2590
// GLOBAL: MW2MATROX 0x100b1828
// GLOBAL: MW23DFX 0x1024cc68
// GLOBAL: MW2ATI 0x10180fe8
// GLOBAL: MW2S3 0x100769b8
// GLOBAL: MW2POWERVR 0x101abf18
RectTransition g_mechViewTransition = {&g_mechViewTransitionState, &g_mechViewTransitionDef};

// The panels' transitions.
#if defined(MW2_THIRTY_FOUR_PANELS)
// GLOBAL: MW2PREMERCS 0x100b2598
RectTransition* g_cockpitPanelTransitions[c_panelCount] = {
	NULL,
	NULL,
	&g_mechViewTransition,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	&g_targetTransition,
	NULL,
	NULL,
	NULL,
	NULL,
	&g_mechViewTransition,
	NULL,
	NULL,
	NULL,
	&g_mechViewTransition,
	NULL,
	NULL,
	&g_mechViewTransition,
	&g_mechViewTransition,
	&g_mechViewTransition,
	NULL,
	NULL
};

// A word nothing refers to.
// GLOBAL: MW2PREMERCS 0x100b2620
undefined4 g_unk0x100b2620 = 0;
#elif defined(MW2_FOURTEEN_WEAPON_SLOTS)
RectTransition* g_cockpitPanelTransitions[c_panelCount] = {
	NULL, NULL, &g_mechViewTransition, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, &g_targetTransition,   NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
};
#else
// GLOBAL: MW2 0x100ae310
// GLOBAL: MW2GBL 0x1009b550
// GLOBAL: MW2MATROX 0x100b1830
// GLOBAL: MW23DFX 0x1024cc70
// GLOBAL: MW2ATI 0x10180ff0
// GLOBAL: MW2S3 0x100769c0
// GLOBAL: MW2POWERVR 0x101abf20
RectTransition* g_cockpitPanelTransitions[c_panelCount] = {
	NULL,
	NULL,
	&g_mechViewTransition,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	&g_targetTransition,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL
};
#endif

// Set when UpdateCockpit should run PunchInAutoHeading on its next frame.
// GLOBAL: MW2 0x100ae37c
// GLOBAL: MW2GBL 0x1009b5cc
// GLOBAL: MW2PREMERCS 0x100b2624
// GLOBAL: MW2MATROX 0x100b189c
// GLOBAL: MW23DFX 0x1024ccdc
// GLOBAL: MW2ATI 0x1018105c
// GLOBAL: MW2S3 0x10076a2c
// GLOBAL: MW2POWERVR 0x101abf8c
MechS32 g_punchInAutoHeadingRequested = 0;

// GLOBAL: MW2 0x100ae380
// GLOBAL: MW2GBL 0x1009b5d0
// GLOBAL: MW2PREMERCS 0x100b2628
// GLOBAL: MW2MATROX 0x100b18a0
// GLOBAL: MW23DFX 0x1024cce0
// GLOBAL: MW2ATI 0x10181060
// GLOBAL: MW2S3 0x10076a30
// GLOBAL: MW2POWERVR 0x101abf90
MechS32 g_hitFadePending = 0;

// The clock times the panels light up at on startup (CockpitPanel::m_lightUpTime): the weapon panels in turn.
#if defined(MW2_THIRTY_FOUR_PANELS)
// GLOBAL: MW2PREMERCS 0x100b2630
undefined4 g_cockpitPanelLightUpTimes[c_panelCount] = {0x16a, 0xb5,  0xb5,  0x21f, 0x23d, 0x25b, 0x279, 0x297, 0x2b5,
													   0x2d3, 0x32e, 0x310, 0x2f2, 0x2d4, 0x2b5, 0x2d3, 0x2f1, 0xb5,
													   0xb5,  0xb5,  0xb5,  0xb5,  0xb5,  0xb5,  0xb5,  0xb5,  0xb5,
													   0xb5,  0xb5,  0xb5,  0xb5,  0xb5,  0xb5,  0x0};
#elif defined(MW2_FOURTEEN_WEAPON_SLOTS)
undefined4 g_cockpitPanelLightUpTimes[c_panelCount] = {0x16a, 0xb5,  0xb5,  0x21f, 0x23d, 0x25b, 0x279, 0x297,
													   0x2b5, 0x2d3, 0x32e, 0x310, 0x2f2, 0x2d4, 0x2b5, 0x2d3,
													   0x2f1, 0xb5,  0xb5,  0xb5,  0xb5,  0xb5,  0xb5,  0xb5,
													   0xb5,  0xb5,  0xb5,  0xb5,  0xb5,  0xb5};
#else
// GLOBAL: MW2 0x100ae388
// GLOBAL: MW2GBL 0x1009b5d8
// GLOBAL: MW2MATROX 0x100b18a8
// GLOBAL: MW23DFX 0x1024cce8
// GLOBAL: MW2ATI 0x10181068
// GLOBAL: MW2S3 0x10076a38
// GLOBAL: MW2POWERVR 0x101abf98
undefined4 g_cockpitPanelLightUpTimes[c_panelCount] = {0x16a, 0xb5,  0xb5,  0x21f, 0x23d, 0x25b, 0x279, 0x297, 0x32e,
													   0x310, 0x2f2, 0x2d4, 0x2b5, 0xb5,  0xb5,  0xb5,  0xb5,  0xb5,
													   0xb5,  0xb5,  0xb5,  0xb5,  0xb5,  0x0,   0x0,   0x0};
#endif

// The local mech's state (Mech::m_powerState) when PlayCockpitWarnings last ran.
// GLOBAL: MW2 0x100ae3f0
// GLOBAL: MW2GBL 0x1009b650
// GLOBAL: MW2PREMERCS 0x100b26b8
// GLOBAL: MW2MATROX 0x100b1910
// GLOBAL: MW23DFX 0x1024cd50
// GLOBAL: MW2ATI 0x101810d0
// GLOBAL: MW2S3 0x10076aa0
// GLOBAL: MW2POWERVR 0x101ac000
MechS32 g_lastWarningPowerState = 0;

// GLOBAL: MW2 0x100ae3f4
// GLOBAL: MW2GBL 0x1009b654
// GLOBAL: MW2PREMERCS 0x100b26bc
// GLOBAL: MW2MATROX 0x100b1914
// GLOBAL: MW23DFX 0x1024cd54
// GLOBAL: MW2ATI 0x101810d4
// GLOBAL: MW2S3 0x10076aa4
// GLOBAL: MW2POWERVR 0x101ac004
MechS32 g_lockedTonePlayed = 0;

// GLOBAL: MW2 0x100ae3f8
// GLOBAL: MW2GBL 0x1009b658
// GLOBAL: MW2PREMERCS 0x100b26c0
// GLOBAL: MW2MATROX 0x100b1918
// GLOBAL: MW23DFX 0x1024cd58
// GLOBAL: MW2ATI 0x101810d8
// GLOBAL: MW2S3 0x10076aa8
// GLOBAL: MW2POWERVR 0x101ac008
MechS32 g_lockingTonePlayed = 0;

// GLOBAL: MW2 0x100ae3fc
// GLOBAL: MW2GBL 0x1009b65c
// GLOBAL: MW2PREMERCS 0x100b26c4
// GLOBAL: MW2MATROX 0x100b191c
// GLOBAL: MW23DFX 0x1024cd5c
// GLOBAL: MW2ATI 0x101810dc
// GLOBAL: MW2S3 0x10076aac
// GLOBAL: MW2POWERVR 0x101ac00c
MechS32 g_hitFadeCount = 0;

// The local player's heading and torso twist, in whole degrees (UpdateCockpit).

// GLOBAL: MW2 0x100c326c
// GLOBAL: MW2GBL 0x1015defc
// GLOBAL: MW2PREMERCS 0x101ac150
// GLOBAL: MW2MATROX 0x1012f964
// GLOBAL: MW23DFX 0x101de7fc
// GLOBAL: MW2ATI 0x101124bc
// GLOBAL: MW2S3 0x10084290
// GLOBAL: MW2POWERVR 0x1013d17c
MechScalar g_torsoTwistDegrees;

// GLOBAL: MW2 0x100c3270
// GLOBAL: MW2GBL 0x1015df00
// GLOBAL: MW2PREMERCS 0x101ac154
// GLOBAL: MW2MATROX 0x1012f960
// GLOBAL: MW23DFX 0x101de7f8
// GLOBAL: MW2ATI 0x101124b8
// GLOBAL: MW2S3 0x10084294
// GLOBAL: MW2POWERVR 0x1013d178
MechScalar g_headingDegrees;

// The cockpit panels InitCockpitPanels allocates (c_panelCount: 26, GBL's 30, the early Mercenaries build's 34).
// GLOBAL: MW2 0x100c3280
// GLOBAL: MW2GBL 0x1015df10
// GLOBAL: MW2PREMERCS 0x101ac160
// GLOBAL: MW2MATROX 0x1012f970
// GLOBAL: MW23DFX 0x101de800
// GLOBAL: MW2ATI 0x101124c0
// GLOBAL: MW2S3 0x100842a0
// GLOBAL: MW2POWERVR 0x1013d180
CockpitPanel* g_cockpitPanels[c_panelCount];

// Which of the panels are enabled when they are set up.
// GLOBAL: MW2 0x100c32f0
// GLOBAL: MW2GBL 0x1015df90
// GLOBAL: MW2PREMERCS 0x101ac1f0
// GLOBAL: MW2MATROX 0x1012f9e0
// GLOBAL: MW23DFX 0x101de870
// GLOBAL: MW2ATI 0x10112530
// GLOBAL: MW2S3 0x10084310
// GLOBAL: MW2POWERVR 0x1013d1f0
MechS32 g_cockpitPanelEnabled[c_panelCount];

// GLOBAL: MW2 0x100c3358
// GLOBAL: MW2GBL 0x1015e008
// GLOBAL: MW2PREMERCS 0x101ac278
// GLOBAL: MW2MATROX 0x1012f9d8
// GLOBAL: MW23DFX 0x101de868
// GLOBAL: MW2ATI 0x10112528
// GLOBAL: MW2S3 0x10084378
// GLOBAL: MW2POWERVR 0x1013d1e8
MechS32 g_cockpitPowerState;

// Loads eight sounds ahead of their use.
// FUNCTION: MW2 0x1006f480
// FUNCTION: MW2GBL 0x10003d30
// FUNCTION: MW2PREMERCS 0x10049f30
// FUNCTION: MW2MATROX 0x100794d0
// FUNCTION: MW23DFX 0x1001dc50
// FUNCTION: MW2ATI 0x1001df20
// FUNCTION: MW2S3 0x10040670
// FUNCTION: MW2POWERVR 0x1001cd10
void PreloadCockpitSounds(void)
{
	MechS32 ids[8];
	MechU32 i;

	ids[0] = 0xbd;
	ids[1] = 0xf7;
	ids[2] = 0xdb;
	ids[3] = 0xf0;
	ids[4] = 0xf6;
	ids[5] = 0xcf;
	ids[6] = 0xce;
	ids[7] = 0xfe;
	for (i = 0; i < 8; i++) {
		PreloadResource(ids[i], g_resTagSnds);
	}
}

// The weapon panels' two columns: the left from c_panelFirstWeapon (3 to 7, GBL's 3 to 9), the
// right from FIRST_RIGHT_WEAPON_PANEL to LAST_WEAPON_PANEL (8 to 12, GBL's 10 to 16).
#define FIRST_RIGHT_WEAPON_PANEL (c_panelFirstWeapon + WEAPON_SLOT_COUNT / 2)
#define LAST_WEAPON_PANEL (c_panelFirstWeapon + WEAPON_SLOT_COUNT - 1)

// Lays out p_mech's weapons on the weapon panels: the left panels take the weapons on
// hardpoints 5, 3 and 7, the right ones those on 4, 1 and 6, and the weapons on 2 and 0
// fill the rest, alternating. Then reorders the weapons to match, left at even indices and right
// at odd ones, renumbering their bins, and clears the slots left empty.
// FUNCTION: MW2 0x1006f4fa
// FUNCTION: MW2GBL 0x10003daa
// FUNCTION: MW2PREMERCS 0x10049faa
// FUNCTION: MW2MATROX 0x1007954a
// FUNCTION: MW23DFX 0x1001dcc0
// FUNCTION: MW2ATI 0x1001df90
// FUNCTION: MW2S3 0x100406e0
// FUNCTION: MW2POWERVR 0x1001cd80
void LayoutWeaponPanels(Mech* p_mech)
{
	MechS32 rightStart;
	WeaponSlot* slot;
	MechS32 panel;
	MechS32 i;
	WeaponSlot* dst;
	WeaponSlot* weapons;
	MechS32 left;
	MechS32 j;
	MechS32 index;
	MechS32 alternate;
	AmmoBin* bin;
	MechS32 right;

	alternate = TRUE;
	for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
		p_mech->m_weapons[i].m_index = i;
	}

	slot = p_mech->m_weapons;
	rightStart = FIRST_RIGHT_WEAPON_PANEL;
	for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
		if (slot->m_hardpoint == 4 || slot->m_hardpoint == 1 || slot->m_hardpoint == 6) {
			rightStart++;
		}

		if (i != WEAPON_SLOT_COUNT) {
			slot++;
		}
	}

	slot = p_mech->m_weapons;
	left = 3;
	for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
		if (slot->m_hardpoint == 5 || slot->m_hardpoint == 3 || slot->m_hardpoint == 7) {
			g_cockpitPanels[left]->m_setName(g_cockpitPanels[left], g_weaponDefs[slot->m_type].m_name);
			g_cockpitPanels[left]->m_setWeapon(g_cockpitPanels[left], i);
			g_cockpitPanels[left]->m_drawStartup = DrawWeaponPanelStartup;
			g_cockpitPanels[left]->m_draw = DrawWeaponPanel;
			left++;
		}

		if (left == FIRST_RIGHT_WEAPON_PANEL) {
			left = rightStart;
		}

		if (i != WEAPON_SLOT_COUNT) {
			slot++;
		}
	}

	slot = p_mech->m_weapons;
	right = FIRST_RIGHT_WEAPON_PANEL;
	for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
		if (slot->m_hardpoint == 4 || slot->m_hardpoint == 1 || slot->m_hardpoint == 6) {
			g_cockpitPanels[right]->m_setName(g_cockpitPanels[right], g_weaponDefs[slot->m_type].m_name);
			g_cockpitPanels[right]->m_setWeapon(g_cockpitPanels[right], i);
			g_cockpitPanels[right]->m_drawStartup = DrawWeaponPanelStartup;
			g_cockpitPanels[right]->m_draw = DrawWeaponPanel;
			right++;
		}

		if (right > LAST_WEAPON_PANEL) {
			right = left;
		}

		if (i != WEAPON_SLOT_COUNT) {
			slot++;
		}
	}

	slot = p_mech->m_weapons;
	panel = left;
	for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
		if (slot->m_hardpoint == 2 || slot->m_hardpoint == 0) {
			if (alternate && right > left) {
				panel = right;
				if (panel == c_panelTarget) {
					panel = left;
					left++;
				}
				else {
					right++;
				}

				alternate = FALSE;
			}
			else {
				panel = left;
				if (panel == FIRST_RIGHT_WEAPON_PANEL) {
					panel = right;
					right++;
				}
				else {
					left++;
				}

				alternate = TRUE;
			}

			g_cockpitPanels[panel]->m_setName(g_cockpitPanels[panel], g_weaponDefs[slot->m_type].m_name);
			g_cockpitPanels[panel]->m_setWeapon(g_cockpitPanels[panel], i);
			g_cockpitPanels[panel]->m_drawStartup = DrawWeaponPanelStartup;
			g_cockpitPanels[panel]->m_draw = DrawWeaponPanel;
			panel++;
		}

		if (i != WEAPON_SLOT_COUNT) {
			slot++;
		}
	}

	weapons = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE | HEAP_ZERO_MEMORY, WEAPON_SLOT_COUNT * sizeof(WeaponSlot));
	dst = weapons;
	for (i = c_panelFirstWeapon; i <= FIRST_RIGHT_WEAPON_PANEL - 1; i++) {
		if (g_cockpitPanels[i]->m_weapon != -1) {
			slot = &p_mech->m_weapons[g_cockpitPanels[i]->m_weapon];
#ifdef MW2_STRUCT_COPY_MEMCPY
			memcpy(dst, slot, sizeof(WeaponSlot));
#else
			*dst = *slot;
#endif
			if (i != FIRST_RIGHT_WEAPON_PANEL - 1) {
				dst += 2;
			}
		}
	}

	dst = weapons + 1;
	for (i = FIRST_RIGHT_WEAPON_PANEL; i <= LAST_WEAPON_PANEL; i++) {
		if (g_cockpitPanels[i]->m_weapon != -1) {
			slot = &p_mech->m_weapons[g_cockpitPanels[i]->m_weapon];
#ifdef MW2_STRUCT_COPY_MEMCPY
			memcpy(dst, slot, sizeof(WeaponSlot));
#else
			*dst = *slot;
#endif
			if (i != LAST_WEAPON_PANEL) {
				dst += 2;
			}
		}
	}

	index = 0;
	for (i = c_panelFirstWeapon; i <= FIRST_RIGHT_WEAPON_PANEL - 1; i++) {
		if (g_cockpitPanels[i]->m_weapon != -1) {
			slot = &p_mech->m_weapons[g_cockpitPanels[i]->m_weapon];
			for (j = 0; j < slot->m_binCount; j++) {
				bin = &((AmmoBin*) p_mech->m_ammoBins)[slot->m_bins[j]];
				bin->m_weapon = index;
			}
		}

		g_cockpitPanels[i]->m_weapon = index;
		index += 2;
	}

	index = 1;
	for (i = FIRST_RIGHT_WEAPON_PANEL; i <= LAST_WEAPON_PANEL; i++) {
		if (g_cockpitPanels[i]->m_weapon != -1) {
			slot = &p_mech->m_weapons[g_cockpitPanels[i]->m_weapon];
			for (j = 0; j < slot->m_binCount; j++) {
				bin = &((AmmoBin*) p_mech->m_ammoBins)[slot->m_bins[j]];
				bin->m_weapon = index;
			}

			g_cockpitPanels[i]->m_weapon = index;
			index += 2;
		}
	}

	memcpy(p_mech->m_weapons, weapons, WEAPON_SLOT_COUNT * sizeof(WeaponSlot));
	HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, weapons);
	for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
		slot = &p_mech->m_weapons[i];
		if (!slot->m_type && !slot->m_ammo) {
			slot->m_type = -1;
		}
	}
}

// Scales the panels' rectangles, text positions and transition rectangles to the screen.
// FUNCTION: MW2 0x1006fba3
// FUNCTION: MW2GBL 0x10004465
// FUNCTION: MW2PREMERCS 0x1004a69d
// FUNCTION: MW2MATROX 0x10079bfb
// FUNCTION: MW23DFX 0x1001e060
// FUNCTION: MW2ATI 0x1001e330
// FUNCTION: MW2S3 0x10040a80
// FUNCTION: MW2POWERVR 0x1001d130
void ScaleCockpitLayout(void)
{
	PANE* rect;
	RectTransition* transition;
	MechS32 i;
	PANE* target;

	for (i = 0; i < c_panelCount; i++) {
		target = &g_cockpitPanelPanes[i];
		ScaleRectFromLowRes(target, target);
		ScaleRectToScreen(&g_mainPixelBuffer, target, target);
		ScalePointToFrame(target, &g_cockpitPanelTextOrigins[i], &g_cockpitPanelTextOrigins[i]);
		transition = g_cockpitPanelTransitions[i];
		if (transition) {
			rect = transition->m_def->m_first;
			rect->m_window = &g_mainPixelBuffer;
			ScaleRectToFrame(target, rect, rect);
			rect = transition->m_def->m_second;
			rect->m_window = &g_mainPixelBuffer;
			ScaleRectToFrame(target, rect, rect);
			rect = transition->m_def->m_out;
			rect->m_window = &g_mainPixelBuffer;
		}
	}
}

#ifdef MW2_MFD_PANELS
// The early Mercenaries build's InitCockpitPanels: panels 1, 24 and 25 start disabled, and panel 17
// (the target) too in a network game without the radar. The seven MFDs (2, 17, 22, 26, 31, 32
// and 33) get the mech view's handlers, their panes and their first modes (as ResetMfdModes gives
// them), and the cockpit takes MERCS.HUD's (LoadMfdModes).
// FUNCTION: MW2PREMERCS 0x1004a79f
void InitCockpitPanels(void)
{
	Mech* mech;
	MechS32 i;

	for (i = 0; i < c_panelCount; i++) {
		g_cockpitPanelEnabled[i] = TRUE;
	}

	g_cockpitPanelEnabled[1] = FALSE;
	g_cockpitPanelEnabled[24] = FALSE;
	g_cockpitPanelEnabled[25] = FALSE;
	if (!g_difficulty->m_radar && g_isNetworkGame) {
		g_cockpitPanelEnabled[c_panelTarget] = FALSE;
	}

	mech = g_players[g_localPlayerId]->m_mech;
	for (i = 0; i < c_panelCount; i++) {
		g_cockpitPanels[i] = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, sizeof(CockpitPanel));
		InitCockpitPanel(g_cockpitPanels[i]);
		g_cockpitPanels[i]->m_setLightUpTime(g_cockpitPanels[i], g_cockpitPanelLightUpTimes[i]);
		g_cockpitPanels[i]->m_setTarget(g_cockpitPanels[i], &g_cockpitPanelPanes[i]);
		g_cockpitPanels[i]->m_setTextOrigin(g_cockpitPanels[i], &g_cockpitPanelTextOrigins[i]);
		g_cockpitPanels[i]->m_setTransition(g_cockpitPanels[i], g_cockpitPanelTransitions[i]);
		g_cockpitPanels[i]->m_setMfdMode(g_cockpitPanels[i], 0);
		if (g_cockpitPanelEnabled[i]) {
			g_cockpitPanels[i]->m_enable(g_cockpitPanels[i]);
		}
		else {
			g_cockpitPanels[i]->m_disable(g_cockpitPanels[i]);
		}
	}

	LayoutWeaponPanels(mech);
	g_cockpitPanels[2]->m_draw = DrawMechViewPanel;
	g_cockpitPanels[2]->m_drawStatic = DrawMechViewStatic;
	g_cockpitPanels[2]->m_drawStartup = DrawMechViewStartup;
	g_cockpitPanels[2]->m_drawShutdown = DrawMechViewShutdown;
	g_cockpitPanels[2]->m_weapon = 5;
	g_cockpitPanels[2]->m_setMfdMode(g_cockpitPanels[2], 1);
	g_cockpitPanels[22]->m_draw = DrawMechViewPanel;
	g_cockpitPanels[22]->m_drawStatic = DrawMechViewStatic;
	g_cockpitPanels[22]->m_drawStartup = DrawMechViewStartup;
	g_cockpitPanels[22]->m_drawShutdown = DrawMechViewShutdown;
	g_cockpitPanels[22]->m_weapon = 6;
	g_cockpitPanels[22]->m_setMfdMode(g_cockpitPanels[22], 9);
	g_cockpitPanels[26]->m_draw = DrawMechViewPanel;
	g_cockpitPanels[26]->m_drawStatic = DrawMechViewStatic;
	g_cockpitPanels[26]->m_drawStartup = DrawMechViewStartup;
	g_cockpitPanels[26]->m_drawShutdown = DrawMechViewShutdown;
	g_cockpitPanels[26]->m_weapon = 4;
	g_cockpitPanels[26]->m_setMfdMode(g_cockpitPanels[26], 10);
	g_cockpitPanels[31]->m_draw = DrawMechViewPanel;
	g_cockpitPanels[31]->m_drawStatic = DrawMechViewStatic;
	g_cockpitPanels[31]->m_drawStartup = DrawMechViewStartup;
	g_cockpitPanels[31]->m_drawShutdown = DrawMechViewShutdown;
	g_cockpitPanels[31]->m_weapon = 3;
	g_cockpitPanels[31]->m_setMfdMode(g_cockpitPanels[31], 0);
	g_cockpitPanels[32]->m_draw = DrawMechViewPanel;
	g_cockpitPanels[32]->m_drawStatic = DrawMechViewStatic;
	g_cockpitPanels[32]->m_drawStartup = DrawMechViewStartup;
	g_cockpitPanels[32]->m_drawShutdown = DrawMechViewShutdown;
	g_cockpitPanels[32]->m_weapon = 2;
	g_cockpitPanels[32]->m_setMfdMode(g_cockpitPanels[32], 11);
	g_cockpitPanels[33]->m_draw = DrawMechViewPanel;
	g_cockpitPanels[33]->m_drawStatic = DrawMechViewStatic;
	g_cockpitPanels[33]->m_drawStartup = DrawMechViewStartup;
	g_cockpitPanels[33]->m_drawShutdown = DrawMechViewShutdown;
	g_cockpitPanels[33]->m_weapon = 1;
	g_cockpitPanels[33]->m_setMfdMode(g_cockpitPanels[33], 12);
	g_cockpitPanels[c_panelTarget]->m_draw = DrawTargetPanel;
	g_cockpitPanels[c_panelTarget]->m_draw = DrawMechViewPanel;
	g_cockpitPanels[c_panelTarget]->m_drawStatic = DrawTargetStatic;
	g_cockpitPanels[c_panelTargetText]->m_draw = DrawTargetPanelText;
	g_cockpitPanels[c_panelTarget]->m_drawStartup = DrawTargetPanelStartup;
	g_cockpitPanels[c_panelTarget]->m_drawShutdown = DrawTargetPanelShutdown;
	g_cockpitPanels[c_panelTarget]->m_weapon = 7;
	g_cockpitPanels[c_panelTarget]->m_setMfdMode(g_cockpitPanels[c_panelTarget], 8);
	g_cockpitPanels[c_panelObjectives]->m_draw = DrawObjectivesPanel;
	g_cockpitPanels[c_panelNetwork]->m_draw = DrawNetworkPanel;
	g_cockpitPanels[c_panelAutopilot]->m_draw = DrawAutopilotPanel;
	g_cockpitPanels[c_panelMasc]->m_draw = DrawMascPanel;
	g_cockpitPanels[c_panelHeat]->m_draw = DrawHeatPanel;
	g_cockpitPanels[c_panelHeatRate]->m_draw = DrawHeatRatePanel;
	g_cockpitPanels[c_panelKills]->m_draw = DrawKillsPanel;
	ScaleBarGauges();
	InitDamagePanel();
	g_eyeHeightOffset = &mech->m_cockpitHeight;
	g_eyeTwist = &mech->m_torsoTwist.m_value;
	LoadMfdModes();
	InitHudGauges();
	if (g_difficulty->m_radar || !g_isNetworkGame) {
		InitCockpitViews();
	}
}
#else
// Creates the cockpit panels (c_panelCount), all enabled but the second and (in network games) the
// fourteenth, lays out the local mech's weapon panels (LayoutWeaponPanels) and installs the panels'
// handlers.
// FUNCTION: MW2 0x1006fca5
// FUNCTION: MW2GBL 0x10004567
// FUNCTION: MW2MATROX 0x10079cfd
// FUNCTION: MW23DFX 0x1001e0f0
// FUNCTION: MW2ATI 0x1001e3c0
// FUNCTION: MW2S3 0x10040b10
// FUNCTION: MW2POWERVR 0x1001d1c0
void InitCockpitPanels(void)
{
	Mech* mech;
	MechS32 i;

	for (i = 0; i < c_panelCount; i++) {
		g_cockpitPanelEnabled[i] = TRUE;
	}

	g_cockpitPanelEnabled[1] = FALSE;
	if (!g_difficulty->m_radar) {
		g_cockpitPanelEnabled[c_panelTarget] = FALSE;
	}

	mech = g_players[g_localPlayerId]->m_mech;
	for (i = 0; i < c_panelCount; i++) {
		g_cockpitPanels[i] = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, sizeof(CockpitPanel));
		InitCockpitPanel(g_cockpitPanels[i]);
		g_cockpitPanels[i]->m_setLightUpTime(g_cockpitPanels[i], g_cockpitPanelLightUpTimes[i]);
		g_cockpitPanels[i]->m_setTarget(g_cockpitPanels[i], &g_cockpitPanelPanes[i]);
		g_cockpitPanels[i]->m_setTextOrigin(g_cockpitPanels[i], &g_cockpitPanelTextOrigins[i]);
		g_cockpitPanels[i]->m_setTransition(g_cockpitPanels[i], g_cockpitPanelTransitions[i]);
		if (g_cockpitPanelEnabled[i]) {
			g_cockpitPanels[i]->m_enable(g_cockpitPanels[i]);
		}
		else {
			g_cockpitPanels[i]->m_disable(g_cockpitPanels[i]);
		}
	}

	LayoutWeaponPanels(mech);
	g_cockpitPanels[c_panelMechView]->m_draw = DrawMechViewPanel;
	g_cockpitPanels[c_panelMechView]->m_drawStatic = DrawMechViewStatic;
	g_cockpitPanels[c_panelMechView]->m_drawStartup = DrawMechViewStartup;
	g_cockpitPanels[c_panelMechView]->m_drawShutdown = DrawMechViewShutdown;
#ifdef MW2_POWERVR
	g_cockpitPanels[c_panelMechView]->m_unk0x90 = FUN_10010b10;
	g_cockpitPanels[c_panelMechView]->m_unk0x94 = FUN_10010d50;
#endif
	g_cockpitPanels[c_panelTarget]->m_draw = DrawTargetPanel;
	g_cockpitPanels[c_panelTarget]->m_drawStatic = DrawTargetStatic;
	g_cockpitPanels[c_panelTargetText]->m_draw = DrawTargetPanelText;
	g_cockpitPanels[c_panelTarget]->m_drawStartup = DrawTargetPanelStartup;
	g_cockpitPanels[c_panelTarget]->m_drawShutdown = DrawTargetPanelShutdown;
#ifdef MW2_POWERVR
	g_cockpitPanels[c_panelTarget]->m_unk0x90 = FUN_10020450;
	g_cockpitPanels[c_panelTarget]->m_unk0x94 = FUN_100206e0;
#endif
	g_cockpitPanels[c_panelObjectives]->m_draw = DrawObjectivesPanel;
	g_cockpitPanels[c_panelNetwork]->m_draw = DrawNetworkPanel;
	g_cockpitPanels[c_panelAutopilot]->m_draw = DrawAutopilotPanel;
	g_cockpitPanels[c_panelSpeed]->m_draw = DrawSpeedPanel;
	g_cockpitPanels[c_panelMasc]->m_draw = DrawMascPanel;
	g_cockpitPanels[c_panelHeat]->m_draw = DrawHeatPanel;
	g_cockpitPanels[c_panelHeatRate]->m_draw = DrawHeatRatePanel;
	g_cockpitPanels[c_panelJets]->m_draw = DrawJetsPanel;
	g_cockpitPanels[c_panelKills]->m_draw = DrawKillsPanel;
	ScaleBarGauges();
	InitDamagePanel();
	g_eyeHeightOffset = &mech->m_cockpitHeight;
	g_eyeTwist = &mech->m_torsoTwist.m_value;
	InitHudGauges();
	if (g_difficulty->m_radar) {
		InitCockpitViews();
	}
}
#endif

#ifdef MW2_MFD_PANELS
// Shows or hides the 14 weapon panels, 3 to 16. Nothing calls it.
// FUNCTION: MW2PREMERCS 0x1004ad0f
void ToggleWeaponPanels(void)
{
	MechS32 i;

	g_showWeapons = !g_showWeapons;
	for (i = 3; i <= 16; i++) {
		g_cockpitPanels[i]->m_enabled = g_showWeapons;
	}
}
#endif

// Lays out the local mech's weapon panels again and resets every panel to its settings.
// FUNCTION: MW2 0x1006ff7b
// FUNCTION: MW2GBL 0x1000483d
// FUNCTION: MW2PREMERCS 0x1004ad74
// FUNCTION: MW2MATROX 0x10079fd3
// FUNCTION: MW23DFX 0x1001e2d0
// FUNCTION: MW2ATI 0x1001e5a0
// FUNCTION: MW2S3 0x10040cf0
// FUNCTION: MW2POWERVR 0x1001d3f0
void ResetCockpitPanels(void)
{
	Mech* mech;
	MechS32 i;

	mech = g_players[g_localPlayerId]->m_mech;
	LayoutWeaponPanels(mech);
	for (i = 0; i < c_panelCount; i++) {
		g_cockpitPanels[i]->m_setLightUpTime(g_cockpitPanels[i], g_cockpitPanelLightUpTimes[i]);
		g_cockpitPanels[i]->m_setTransition(g_cockpitPanels[i], g_cockpitPanelTransitions[i]);
		g_cockpitPanels[i]->m_setDamage(g_cockpitPanels[i], 0);
		if (g_cockpitPanelEnabled[i]) {
			g_cockpitPanels[i]->m_enable(g_cockpitPanels[i]);
		}
	}
}

// Updates the cockpit for the local mech's frame: the heading and the torso twist the panels show,
// the target's bearing relative to both and its distance, a one-time warning sound, and the
// panels' handlers for the view mode (Mech::m_powerState: 1, 2 or the rest).
// FUNCTION: MW2 0x1007005a
// FUNCTION: MW2GBL 0x1000491c
// FUNCTION: MW2PREMERCS 0x1004ae5f
// FUNCTION: MW2MATROX 0x1007a0b2
// FUNCTION: MW23DFX 0x1001e340
// FUNCTION: MW2ATI 0x1001e610
// FUNCTION: MW2S3 0x10040d60
// FUNCTION: MW2POWERVR 0x1001d460
void UpdateCockpit(Mech* p_mech)
{
	MechScalar pitch;
	MechScalar twistBearing;
	MechS32 i;
	MechScalar distance;
	MechScalar bearing;

#ifdef MW2_HIDDEN_HUD_HIDES_NETWORK_PANEL
	if (p_mech->m_player->m_index != g_localPlayerId || !g_showHud) {
#else
	if (p_mech->m_player->m_index != g_localPlayerId) {
#endif
		return;
	}

	g_cockpitPowerState = p_mech->m_powerState;
	if (g_cockpitPowerState != 2 && g_cockpitPanels[c_panelNetwork]->m_draw) {
		g_cockpitPanels[c_panelNetwork]->m_draw(g_cockpitPanels[c_panelNetwork]);
	}

	// The early Mercenaries build tests the states the other way round.
#ifdef MW2_PREMERCS
	if (g_cockpitPowerState == 5 || g_cockpitPowerState == 4) {
#else
	if (g_cockpitPowerState == 4 || g_cockpitPowerState == 5) {
#endif
		return;
	}

	if (!g_showHud) {
		return;
	}

#ifdef MW2_FLOAT_SCALARS
	g_headingDegrees = fmod(fmod(p_mech->m_player->m_heading, 360.0) + 360.0, 360.0);
	g_torsoTwistDegrees = fmod(p_mech->m_torsoTwist.m_value, 360.0);
	pitch = FIXED_MOD360(p_mech->m_player->m_targetInfo.m_pitch + p_mech->m_torsoPitch.m_value);
	if ((bearing = p_mech->m_player->m_targetInfo.m_heading - g_headingDegrees) > 180) {
		bearing -= 360;
	}
	else if (bearing < -180) {
		bearing += 360;
	}

	if ((twistBearing = bearing - g_torsoTwistDegrees) > 180) {
		twistBearing -= 360;
	}
	else if (twistBearing < -180) {
		twistBearing += 360;
	}
#else
	g_headingDegrees = (FIXED_TO_INT(p_mech->m_player->m_heading) % 360 % 360 + 360) % 360;
	g_torsoTwistDegrees = FIXED_TO_INT(p_mech->m_torsoTwist.m_value) % 360 % 360;
	pitch = FIXED_MOD360(p_mech->m_player->m_targetInfo.m_pitch + p_mech->m_torsoPitch.m_value);
	bearing = FIXED_TO_INT(p_mech->m_player->m_targetInfo.m_heading) % 360 - g_headingDegrees;
	if (bearing > 180) {
		bearing -= 360;
	}
	else if (bearing < -180) {
		bearing += 360;
	}

	twistBearing = bearing - g_torsoTwistDegrees;
	if (twistBearing > 180) {
		twistBearing -= 360;
	}
	else if (twistBearing < -180) {
		twistBearing += 360;
	}
#endif

	distance = ApproximateVectorLength(
		p_mech->m_player->m_targetInfo.m_position.m_x - p_mech->m_player->m_position.m_x,
		p_mech->m_player->m_targetInfo.m_position.m_y - p_mech->m_player->m_position.m_y,
		p_mech->m_player->m_targetInfo.m_position.m_z - p_mech->m_player->m_position.m_z
	);
	if (g_punchInAutoHeadingRequested) {
		if (g_cockpitPowerState == 2) {
			PunchInAutoHeading(p_mech);
		}

		g_punchInAutoHeadingRequested = 0;
	}

	if (g_overrideShutdown && g_cockpitPowerState != 3 && (p_mech->m_flags & 4) && !(p_mech->m_flags & 8)) {
		PlaySoundEffect(0xcd, 100, 0x40, 5, 0x32);
		PlayCockpitSound(2, -1);
		p_mech->m_flags |= 8;
		g_overrideShutdown = 0;
	}
	else {
		g_overrideShutdown = 0;
	}

	PlayCockpitWarnings(p_mech);
	switch (g_cockpitPowerState) {
	case 2:
#ifdef MW2_MAP_VIEW_WITHOUT_RADAR
		if (g_difficulty->m_radar || !g_isNetworkGame) {
#else
		if (g_difficulty->m_radar) {
#endif
			RunMapView();
		}

		for (i = 0; i < c_panelCount; i++) {
			if (g_cockpitPanels[i]->m_draw) {
				g_cockpitPanels[i]->m_draw(g_cockpitPanels[i]);
			}
		}

		DrawHud(
			p_mech,
			g_headingDegrees,
			g_torsoTwistDegrees,
			bearing,
			twistBearing,
			pitch,
			distance,
			g_cockpitEyeSteady
		);
		UpdateEngineNote(p_mech->m_throttle.m_value);
		break;
	case 1:
#ifdef MW2_MAP_VIEW_WITHOUT_RADAR
		if (g_difficulty->m_radar || !g_isNetworkGame) {
#else
		if (g_difficulty->m_radar) {
#endif
			PowerUpMapView();
		}

		for (i = 0; i < c_panelCount; i++) {
			if (g_cockpitPanels[i]->m_drawStartup) {
				g_cockpitPanels[i]->m_drawStartup(g_cockpitPanels[i]);
			}
		}

		StartEngineNote();
		break;
	default:
#ifdef MW2_MAP_VIEW_WITHOUT_RADAR
		if (g_difficulty->m_radar || !g_isNetworkGame) {
#else
		if (g_difficulty->m_radar) {
#endif
			PowerDownMapView();
		}

		for (i = 0; i < c_panelCount; i++) {
			if (g_cockpitPanels[i]->m_drawShutdown) {
				g_cockpitPanels[i]->m_drawShutdown(g_cockpitPanels[i]);
			}
		}

		StopEngineNote();
		break;
	}

	if (!g_inCockpitView) {
		MuteEngineNote();
	}
}

// Shuts the cockpit panels down: ResetMapView with the radar on (DifficultyCfg::m_radar; in the
// early Mercenaries build, or outside network games), each panel's m_shutdown hook, then every 2D
// animation.
// FUNCTION: MW2 0x100704c1
// FUNCTION: MW2GBL 0x10004d83
// FUNCTION: MW2PREMERCS 0x1004b30c
// FUNCTION: MW2MATROX 0x1007a53c
// FUNCTION: MW23DFX 0x1001e630
// FUNCTION: MW2ATI 0x1001e900
// FUNCTION: MW2S3 0x10041050
// FUNCTION: MW2POWERVR 0x1001d750
void ShutdownCockpitPanels(void)
{
	MechS32 i;

#ifdef MW2_MAP_VIEW_WITHOUT_RADAR
	if (g_difficulty->m_radar || !g_isNetworkGame) {
#else
	if (g_difficulty->m_radar) {
#endif
		ResetMapView();
	}

	for (i = 0; i < c_panelCount; i++) {
		if (g_cockpitPanels[i]->m_shutdown) {
			g_cockpitPanels[i]->m_shutdown(g_cockpitPanels[i]);
		}
	}

	FreeAnim2ds(-1);
}

// Knocks the cockpit panels about when the local player's mech is hit: each panel has a two
// (p_heavy: five) in ten chance of stepping its damage.
// FUNCTION: MW2 0x1007053d
// FUNCTION: MW2GBL 0x10004dff
// FUNCTION: MW2PREMERCS 0x1004b39b
// FUNCTION: MW2MATROX 0x1007a5b8
// FUNCTION: MW23DFX 0x1001e670
// FUNCTION: MW2ATI 0x1001e940
// FUNCTION: MW2S3 0x10041090
// FUNCTION: MW2POWERVR 0x1001d790
void DamageCockpitPanels(Mech* p_mech, MechS32 p_heavy)
{
	MechS32 chance;
	MechS32 i;

	if (p_mech->m_player->m_index != g_localPlayerId) {
		return;
	}

	if (p_heavy) {
		chance = 5;
	}
	else {
		chance = 2;
	}

	for (i = 0; i < c_panelCount; i++) {
		if (RandomIntBelow(10) < chance) {
			g_cockpitPanels[i]->m_setDamage(g_cockpitPanels[i], g_cockpitPanels[i]->m_damage + 1);
		}
	}
}

// Plays the cockpit's warning sounds for the local mech as its state and flags change.
// Matches but for the registers, which VC++ 2.2 allocates differently.
// FUNCTION: MW2 0x100705dd
// FUNCTION: MW2GBL 0x10004e9f
// FUNCTION: MW2PREMERCS 0x1004b43e
// FUNCTION: MW2MATROX 0x1007a658
// FUNCTION: MW23DFX 0x1001e6c0
// FUNCTION: MW2ATI 0x1001e990
// FUNCTION: MW2S3 0x100410e0
// FUNCTION: MW2POWERVR 0x1001d7e0
void PlayCockpitWarnings(Mech* p_mech)
{
	if (g_hitFadePending) {
		g_hitFadeCount++;
		FlashZappedPaletteLevel(g_hitFadeCount * 3);
		g_hitFadePending = 0;
	}

	if (g_inCockpitView) {
		if (p_mech->m_flags & 0x80) {
			if (!g_lockedTonePlayed && p_mech->m_weapons[p_mech->m_selectedWeapon].m_state == 1 &&
				p_mech->m_powerState == 2) {
				g_lockedTonePlayed = 1;
				PlaySoundEffect(0xfe, 100, 0x5f, 5, 0x32);
			}
		}
		else {
			g_lockedTonePlayed = 0;
			if (p_mech->m_flags & 0x40) {
				if (!g_lockingTonePlayed && p_mech->m_powerState == 2) {
					g_lockingTonePlayed = 1;
					PlaySoundEffect(0xcf, 100, 0x1f, 5, 0x32);
				}
			}
			else {
				g_lockingTonePlayed = 0;
			}
		}

		if (p_mech->m_powerState != g_lastWarningPowerState) {
			switch (p_mech->m_powerState) {
			case 2:
				PlaySoundEffect(0xce, 100, 0x2f, 5, 0x32);
				break;
			case 0:
			case 4:
				PlaySoundEffect(0xf6, 100, 0x40, 5, 0x32);
				break;
			default:
				break;
			}
		}
	}

	g_lastWarningPowerState = p_mech->m_powerState;
}

// FUNCTION: MW2 0x1007079d
// FUNCTION: MW2GBL 0x1000505f
// FUNCTION: MW2PREMERCS 0x1004b600
// FUNCTION: MW2MATROX 0x1007a818
// FUNCTION: MW23DFX 0x1001e800
// FUNCTION: MW2ATI 0x1001ead0
// FUNCTION: MW2S3 0x10041220
// FUNCTION: MW2POWERVR 0x1001d920
void DrawPanelAnim(PANE* p_target, MechS32 p_index, MechS32 p_x, MechS32 p_y)
{
	DrawAnim2d(p_target, p_index, p_x, p_y);
#ifdef MW2_KEY_COLOR
	FUN_10088280(p_target);
#endif
}
