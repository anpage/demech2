#ifndef MECHVARIANT_H
#define MECHVARIANT_H

#include "customstar.h"
#include "tmpackdatabase.h"
#include "types.h"

// The functions and globals of mechvariant.cpp that other units use.
void SaveStars();
void RestoreStars();
#ifdef MW2SHELL_STAR_MECH_UNK0X2A
MechS32 SetStarMech(MechS32 p_index, MechChar* p_variant, MechChar* p_name, MechChar* p_unk0x0c = NULL);
#else
MechS32 SetStarMech(MechS32 p_index, MechChar* p_variant, MechChar* p_name);
#endif
MechChar* GetStarMechVariant(MechS32 p_index);
MechS32 GetStarMechChassis(MechS32 p_index);
MechS32 GetStarFormation(MechS32 p_star);
CustomStar* GetStar(MechS32 p_star);
void SelectStar(MechS32 p_star, MechS32 p_formation, MechS32 p_size, MechS32 p_count, MechS32 p_tonnage);
#ifdef MW2SHELL_HANDOFF_MSG
void WriteStarFiles(MechS32 p_msg);
#else
void WriteStarFiles();
#endif
#ifndef MW2SHELL_MISSION_SCREEN
void DrawStarConfig(TMPackDataBase* p_database, MechS32 p_campaign);
#endif

#endif // MECHVARIANT_H
