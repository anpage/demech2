#ifndef SHELLVIDEOLIST_H
#define SHELLVIDEOLIST_H

#include "shellvideo.h"
#include "types.h"

// SIZE 0x08
// A list of the videos a Ghost Bear's Legacy screen plays.
struct ShellVideoList {
	MechS32 m_count;      // 0x00
	ShellVideo* m_videos; // 0x04
};

#endif // SHELLVIDEOLIST_H
