#include "ainames.h"

#include "ai.h"
#include "decomp.h"
#include "players.h"
#include "types.h"

// The AI log's names and the page it shows: data alone, an object of its own ahead of ai.c (its
// strings follow g_invalidTargetLogCount in the originals, where ai.c's globals come after them).

DECOMP_SIZE_ASSERT(AiName, 0x08)

// GLOBAL: MW2 0x100a88f0
// GLOBAL: MW2GBL 0x100b5d38
// GLOBAL: MW2PREMERCS 0x100b0dc0
// GLOBAL: MW2MATROX 0x100bb008
// GLOBAL: MW23DFX 0x1024b448
// GLOBAL: MW2ATI 0x1017f7c8
// GLOBAL: MW2S3 0x100641b0
// GLOBAL: MW2POWERVR 0x101aa598
MechS32 g_debugStar = -1;

// GLOBAL: MW2 0x100a88f4
// GLOBAL: MW2GBL 0x100b5d3c
// GLOBAL: MW2PREMERCS 0x100b0dc4
// GLOBAL: MW2MATROX 0x100bb00c
// GLOBAL: MW23DFX 0x1024b44c
// GLOBAL: MW2ATI 0x1017f7cc
// GLOBAL: MW2S3 0x100641b4
// GLOBAL: MW2POWERVR 0x101aa59c
MechS32 g_debugObjective = 0;

// GLOBAL: MW2 0x100a88f8
// GLOBAL: MW2GBL 0x100b5d40
// GLOBAL: MW2PREMERCS 0x100b0dc8
// GLOBAL: MW2MATROX 0x100bb010
// GLOBAL: MW23DFX 0x1024b450
// GLOBAL: MW2ATI 0x1017f7d0
// GLOBAL: MW2S3 0x100641b8
// GLOBAL: MW2POWERVR 0x101aa5a0
MechS32 g_debugLastLine = -1;

// GLOBAL: MW2 0x100a88fc
// GLOBAL: MW2GBL 0x100b5d44
// GLOBAL: MW2PREMERCS 0x100b0dcc
// GLOBAL: MW2MATROX 0x100bb014
// GLOBAL: MW23DFX 0x1024b454
// GLOBAL: MW2ATI 0x1017f7d4
// GLOBAL: MW2S3 0x100641bc
// GLOBAL: MW2POWERVR 0x101aa5a4
MechS32 g_debugFirstLine = -1;

// GLOBAL: MW2 0x100a8900
// GLOBAL: MW2GBL 0x100b5d48
// GLOBAL: MW2PREMERCS 0x100b0dd0
// GLOBAL: MW2MATROX 0x100bb018
// GLOBAL: MW23DFX 0x1024b458
// GLOBAL: MW2ATI 0x1017f7d8
// GLOBAL: MW2S3 0x100641c0
// GLOBAL: MW2POWERVR 0x101aa5a8
MechS32 g_debugListedStar = -1;

// GLOBAL: MW2 0x100a8908
// GLOBAL: MW2GBL 0x100b5d50
// GLOBAL: MW2PREMERCS 0x100b0dd8
// GLOBAL: MW2MATROX 0x100bb020
// GLOBAL: MW23DFX 0x1024b4a8
// GLOBAL: MW2ATI 0x1017f828
// GLOBAL: MW2S3 0x100641c8
// GLOBAL: MW2POWERVR 0x101aa5f8
AiName g_aiMessageNames[8] = {
	{"NO_MESSAGE", c_aiMessageNone},
	{"M_PROX", c_aiMessageProx},
	{"M_DIST", c_aiMessageDist},
	{"M_REACH", c_aiMessageReach},
	{"M_TRUE", c_aiMessageTrue},
	{"M_FALSE", c_aiMessageFalse},
	{"M_DESTROY", c_aiMessageDestroy},
	{"M_TGTABLE", c_aiMessageTargetable},
};

// GLOBAL: MW2 0x100a8948
// GLOBAL: MW2GBL 0x100b5d90
// GLOBAL: MW2PREMERCS 0x100b0e18
// GLOBAL: MW2MATROX 0x100bb060
// GLOBAL: MW23DFX 0x1024b528
// GLOBAL: MW2ATI 0x1017f8a8
// GLOBAL: MW2S3 0x10064208
// GLOBAL: MW2POWERVR 0x101aa678
AiName g_aiTransitionNames[6] = {
	{"T_NULL", c_aiTransitionNull},
	{"T_CLEAR_STACK", c_aiTransitionClearStack},
	{"T_PUSH", c_aiTransitionPush},
	{"T_POP", c_aiTransitionPop},
	{"T_NOTIFY", c_aiTransitionNotify},
	{"T_EVALUATE", c_aiTransitionEvaluate},
};

// GLOBAL: MW2 0x100a8978
// GLOBAL: MW2GBL 0x100b5dc0
// GLOBAL: MW2PREMERCS 0x100b0e48
// GLOBAL: MW2MATROX 0x100bb090
// GLOBAL: MW23DFX 0x1024b5c8
// GLOBAL: MW2ATI 0x1017f948
// GLOBAL: MW2S3 0x10064238
// GLOBAL: MW2POWERVR 0x101aa718
AiName g_aiStateNames[14] = {
	{"nothing", -1},
	{"idle", c_aiStateIdle},
	{"avoid", c_aiStateAvoid},
	{"target", c_aiStateTarget},
	{"attack", c_aiStateAttack},
	{"flee", c_aiStateFlee},
	{"follow", c_aiStateFollow},
	{"recon", c_aiStateRecon},
	{"patrol", c_aiStatePatrol},
	{"godirect", c_aiStateGoDirect},
	{"rest", c_aiStateRest},
	{"shutdown", c_aiStateShutdown},
	{"dead", c_aiStateDead},
	{NULL, 0},
};

// GLOBAL: MW2 0x100a89e8
// GLOBAL: MW2GBL 0x100b5e30
// GLOBAL: MW2PREMERCS 0x100b0eb8
// GLOBAL: MW2MATROX 0x100bb100
// GLOBAL: MW23DFX 0x1024b670
// GLOBAL: MW2ATI 0x1017f9f0
// GLOBAL: MW2S3 0x100642a8
// GLOBAL: MW2POWERVR 0x101aa7c0
AiName g_aiStateShortNames[14] = {
	{"nil", -1},
	{"idl", c_aiStateIdle},
	{"avd", c_aiStateAvoid},
	{"tgt", c_aiStateTarget},
	{"atk", c_aiStateAttack},
	{"fle", c_aiStateFlee},
	{"fol", c_aiStateFollow},
	{"rec", c_aiStateRecon},
	{"ptl", c_aiStatePatrol},
	{"god", c_aiStateGoDirect},
	{"res", c_aiStateRest},
	{"shu", c_aiStateShutdown},
	{"ded", c_aiStateDead},
	{NULL, 0},
};

// GLOBAL: MW2 0x100a8a58
// GLOBAL: MW2GBL 0x100b5ea0
// GLOBAL: MW2PREMERCS 0x100b0f28
// GLOBAL: MW2MATROX 0x100bb170
// GLOBAL: MW23DFX 0x1024b740
// GLOBAL: MW2ATI 0x1017fac0
// GLOBAL: MW2S3 0x10064318
// GLOBAL: MW2POWERVR 0x101aa890
AiName g_aiSymbolicTargetNames[7] = {
	{"agp_user", c_aiTargetUser},
	{"agp_myleader", c_aiTargetMyLeader},
	{"agp_me", c_aiTargetMe},
	{"agp_home", c_aiTargetHome},
	{"agp_rbanchor", c_aiTargetRbAnchor},
	{"agp_friendly", c_aiTargetFriendly},
	{"agp_enemy", c_aiTargetEnemy},
};

// GLOBAL: MW2 0x100a8a90
// GLOBAL: MW2GBL 0x100b5ed8
// GLOBAL: MW2PREMERCS 0x100b0f60
// GLOBAL: MW2MATROX 0x100bb1a8
// GLOBAL: MW23DFX 0x1024b788
// GLOBAL: MW2ATI 0x1017fb08
// GLOBAL: MW2S3 0x10064350
// GLOBAL: MW2POWERVR 0x101aa8d8
AiName g_aiTargetTypeNames[3] = {
	{"nv", c_aiTargetNav},
	{"gp", c_aiTargetPlayer},
	{"gt", c_aiTargetThing},
};

// GLOBAL: MW2 0x100a8aa8
// GLOBAL: MW2GBL 0x100b5ef0
// GLOBAL: MW2PREMERCS 0x100b0f78
// GLOBAL: MW2MATROX 0x100bb1c0
// GLOBAL: MW23DFX 0x1024b7b0
// GLOBAL: MW2ATI 0x1017fb30
// GLOBAL: MW2S3 0x10064368
// GLOBAL: MW2POWERVR 0x101aa900
AiName g_aiTargetTypeLetters[3] = {
	{"n", c_aiTargetNav},
	{"p", c_aiTargetPlayer},
	{"t", c_aiTargetThing},
};

// GLOBAL: MW2 0x100a8ac0
// GLOBAL: MW2GBL 0x100b5f08
// GLOBAL: MW2PREMERCS 0x100b0f90
// GLOBAL: MW2MATROX 0x100bb1d8
// GLOBAL: MW23DFX 0x1024b7d8
// GLOBAL: MW2ATI 0x1017fb58
// GLOBAL: MW2S3 0x10064380
// GLOBAL: MW2POWERVR 0x101aa928
AiName g_shapeKindNames[3] = {
	{"p", 0x100},
	{"t", 0x200},
	{"r", 0x800},
};

// GLOBAL: MW2 0x100a8ad8
// GLOBAL: MW2GBL 0x100b5f20
// GLOBAL: MW2PREMERCS 0x100b0fa8
// GLOBAL: MW2MATROX 0x100bb1f0
// GLOBAL: MW23DFX 0x1024b860
// GLOBAL: MW2ATI 0x1017fbe0
// GLOBAL: MW2S3 0x10064398
// GLOBAL: MW2POWERVR 0x101aa9b0
AiName g_playerTypeNames[9] = {
	{"GP_NULL", 0},
	{"GP_MW2MECH", 1},
	{"GP_MW2TRUCK", 2},
	{"GP_MW2ARTILLERY", 3},
	{"GP_MW2TANK", 4},
	{"GP_MW2HELICOPTER", 5},
	{"GP_MW2WANDERER", 6},
	{"GP_MW2DOOR", 7},
	{NULL, 0},
};

// GLOBAL: MW2 0x100a8b20
// GLOBAL: MW2GBL 0x100b5f68
// GLOBAL: MW2PREMERCS 0x100b0ff0
// GLOBAL: MW2MATROX 0x100bb238
// GLOBAL: MW23DFX 0x1024b8c8
// GLOBAL: MW2ATI 0x1017fc48
// GLOBAL: MW2S3 0x100643e0
// GLOBAL: MW2POWERVR 0x101aaa18
AiName g_powerStateNames[8] = {
	{"of", 0},
	{"su", 1},
	{"nm", 2},
	{"sd", 3},
	{"dd", 4},
	{"ej", 5},
	{"co", 6},
	{"ds", 7},
};

// GLOBAL: MW2 0x100a8b60
// GLOBAL: MW2GBL 0x100b5fa8
// GLOBAL: MW2PREMERCS 0x100b1030
// GLOBAL: MW2MATROX 0x100bb278
// GLOBAL: MW23DFX 0x1024b948
// GLOBAL: MW2ATI 0x1017fcc8
// GLOBAL: MW2S3 0x10064420
// GLOBAL: MW2POWERVR 0x101aaa98
AiName g_objectiveTypeNames[15] = {
	{"non", 0},
	{"ann", 1},
	{"des", 2},
	{"def", 4},
	{"rec", 8},
	{"beg", 0x10},
	{"ret", 0x20},
	{"sur", 0x40},
	{"end", 0x80},
	{"got", 0x100},
	{"wai", 0x200},
	{"sle", 0x400},
	{"shu", 0x800},
	{"xpl", 0x1000},
	{"lev", 0x2000},
};

// GLOBAL: MW2 0x100a8bd8
// GLOBAL: MW2GBL 0x100b6020
// GLOBAL: MW2PREMERCS 0x100b10a8
// GLOBAL: MW2MATROX 0x100bb2f0
// GLOBAL: MW23DFX 0x1024ba30
// GLOBAL: MW2ATI 0x1017fdb0
// GLOBAL: MW2S3 0x10064498
// GLOBAL: MW2POWERVR 0x101aab80
AiName g_aiBehaviorNames[AI_BEHAVIOR_NAME_COUNT] = {
	{"      ", -1},
	{"stupid", 0},
	{"behind", 1},
	{"achick", 2},
	{"asrp  ", 3},
	{"ajmpin", 4},
	{"adfa  ", 5},
	{"kama  ", 6},
	{"wchick", 7},
	{"wbackp", 8},
	{"wpeek ", 9},
	{"avoid ", 10},
	{"sprint", 11},
	{"circle", 12},
#ifdef MW2_PONG_MANEUVER
	{"pong  ", 13},
#endif
};

// GLOBAL: MW2 0x100a8c48
// GLOBAL: MW2GBL 0x100b6090
// GLOBAL: MW2PREMERCS 0x100b1120
// GLOBAL: MW2MATROX 0x100bb360
// GLOBAL: MW23DFX 0x1024baa0
// GLOBAL: MW2ATI 0x1017fe20
// GLOBAL: MW2S3 0x10064508
// GLOBAL: MW2POWERVR 0x101aabf0
MechS16 g_invalidTargetLogCount = 0;
