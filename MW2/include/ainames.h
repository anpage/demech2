#ifndef AINAMES_H
#define AINAMES_H

#include "ai.h"
#include "types.h"

// The AI log's names (ai.c's log pages) and which page it shows. g_debugStar and g_debugObjective,
// which the pause banner's keys change, are declared in ai.h.

// A name for a value, for the AI's log.
// SIZE 0x08
struct AiName {
	const MechChar* m_name; // 0x00
	MechS32 m_value;        // 0x04
};

// The maneuvers' names in the AI log, the first for none.
#ifdef MW2_PONG_MANEUVER
#define AI_BEHAVIOR_NAME_COUNT 15
#else
#define AI_BEHAVIOR_NAME_COUNT 14
#endif

#ifdef __cplusplus
extern "C"
{
#endif

	extern MechS32 g_debugLastLine;
	extern MechS32 g_debugFirstLine;
	extern MechS32 g_debugListedStar;
	extern AiName g_aiMessageNames[];
	extern AiName g_aiTransitionNames[];
	extern AiName g_aiStateNames[];
	extern AiName g_aiStateShortNames[];
	extern AiName g_aiSymbolicTargetNames[];
	extern AiName g_aiTargetTypeNames[];
	extern AiName g_aiTargetTypeLetters[];
	extern AiName g_shapeKindNames[];
	extern AiName g_playerTypeNames[];
	extern AiName g_powerStateNames[];
	extern AiName g_objectiveTypeNames[];
	extern AiName g_aiBehaviorNames[AI_BEHAVIOR_NAME_COUNT];
	extern MechS16 g_invalidTargetLogCount;

#ifdef __cplusplus
}
#endif

#endif // AINAMES_H
