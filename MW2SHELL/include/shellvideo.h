#ifndef SHELLVIDEO_H
#define SHELLVIDEO_H

#include "decomp.h"
#include "types.h"

// SIZE 0x10
// A video a Ghost Bear's Legacy screen plays: its name and where, as PlayVideo takes them.
struct ShellVideo {
	MechChar* m_name;     // 0x00
	MechS32 m_x;          // 0x04
	MechS32 m_y;          // 0x08
	undefined4 m_unk0x0c; // 0x0c
};

#endif // SHELLVIDEO_H
