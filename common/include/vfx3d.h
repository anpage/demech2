#ifndef VFX3D_H
#define VFX3D_H

#include "compat.h"
#include "decomp.h"
#include "pane.h"
#include "types.h"
#include "window.h"

// VFX3D, Miles Design VFX's polygon fillers (3rdparty/vfx/VFX3D.ASM; its portable C,
// common/src/vfx3d.c, in COMPAT_MODE), which both DLLs link.
#ifdef __cplusplus
extern "C"
{
#endif

	void __cdecl VFX_flat_polygon(PANE* p_pane, MechS32 p_vcnt, MechU32* p_vlist);
	void __cdecl VFX_Gouraud_polygon(PANE* p_pane, MechS32 p_vcnt, MechU32* p_vlist);
	void __cdecl VFX_dithered_Gouraud_polygon(PANE* p_pane, MechS32 p_ditherAmount, MechS32 p_vcnt, MechU32* p_vlist);
	void __cdecl VFX_illuminate_polygon(PANE* p_pane, MechS32 p_ditherAmount, MechS32 p_vcnt, MechU32* p_vlist);
	void __cdecl VFX_translate_polygon(PANE* p_pane, MechS32 p_vcnt, MechU32* p_vlist, MechU8* p_lookaside);
	void __cdecl VFX_map_lookaside(MechU16* p_table);
	void __cdecl VFX_map_polygon(PANE* p_pane, MechS32 p_vcnt, MechU32* p_vlist, WINDOW* p_texture, MechS32 p_flags);

#ifdef __cplusplus
}
#endif

// reccmp reads annotations from C sources only, so VFX3D's are here, by name.

// FUNCTION: MW2SHELL 0x1002a968
// FUNCTION: MW2SHELLGBL 0x10034f80
// FUNCTION: MW2 0x10036918
// FUNCTION: MW2GBL 0x10055d64
// FUNCTION: MW2PREMERCS 0x10001490
// FUNCTION: MW2MATROX 0x10012800
// FUNCTION: MW23DFX 0x1004720c
// FUNCTION: MW2ATI 0x1004493c
// FUNCTION: MW2POWERVR 0x1003f6ac
// VFX_flat_polygon

// FUNCTION: MW2SHELL 0x1002ae41
// FUNCTION: MW2SHELLGBL 0x10035459
// FUNCTION: MW2 0x10036df1
// FUNCTION: MW2GBL 0x1005623d
// FUNCTION: MW2PREMERCS 0x10001969
// FUNCTION: MW2MATROX 0x10012cac
// FUNCTION: MW23DFX 0x100476b8
// FUNCTION: MW2ATI 0x10044e15
// FUNCTION: MW2POWERVR 0x1003fb85
// VFX_Gouraud_polygon

// FUNCTION: MW2SHELL 0x1002b68b
// FUNCTION: MW2SHELLGBL 0x10035ca3
// FUNCTION: MW2 0x1003763b
// FUNCTION: MW2GBL 0x10056a87
// FUNCTION: MW2PREMERCS 0x100021b3
// FUNCTION: MW2MATROX 0x100134f7
// FUNCTION: MW23DFX 0x10047f03
// FUNCTION: MW2ATI 0x1004565f
// FUNCTION: MW2POWERVR 0x100403cf
// VFX_dithered_Gouraud_polygon

// FUNCTION: MW2SHELL 0x1002bf39
// FUNCTION: MW2SHELLGBL 0x10036551
// FUNCTION: MW2 0x10037ee9
// FUNCTION: MW2GBL 0x10057335
// FUNCTION: MW2PREMERCS 0x10002a61
// FUNCTION: MW2MATROX 0x10013da5
// FUNCTION: MW23DFX 0x100487b1
// FUNCTION: MW2ATI 0x10045f0d
// FUNCTION: MW2POWERVR 0x10040c7d
// VFX_translate_polygon

// FUNCTION: MW2SHELL 0x1002c48d
// FUNCTION: MW2SHELLGBL 0x10036aa5
// FUNCTION: MW2 0x1003843d
// FUNCTION: MW2GBL 0x10057889
// FUNCTION: MW2PREMERCS 0x10002fb5
// FUNCTION: MW2MATROX 0x100142f9
// FUNCTION: MW23DFX 0x10048d05
// FUNCTION: MW2ATI 0x10046461
// FUNCTION: MW2POWERVR 0x100411d1
// VFX_illuminate_polygon

// FUNCTION: MW2SHELL 0x1002cd3d
// FUNCTION: MW2SHELLGBL 0x10037355
// FUNCTION: MW2 0x10038ced
// FUNCTION: MW2GBL 0x10058139
// FUNCTION: MW2PREMERCS 0x10003865
// FUNCTION: MW2MATROX 0x10014ba9
// FUNCTION: MW23DFX 0x100495b5
// FUNCTION: MW2ATI 0x10046d11
// FUNCTION: MW2POWERVR 0x10041a81
// VFX_map_lookaside

// About 93%: VFX keeps the table of span routines (__map_logic) and the span routines inside
// the procedure, and reccmp reads them as data from the table on, so their relocated operands
// compare by value. The object is identical to the game's.
// FUNCTION: MW2SHELL 0x1002cd5d
// FUNCTION: MW2SHELLGBL 0x10037375
// FUNCTION: MW2 0x10038d0d
// FUNCTION: MW2GBL 0x10058159
// FUNCTION: MW2PREMERCS 0x10003885
// FUNCTION: MW2MATROX 0x10014bc9
// FUNCTION: MW23DFX 0x100495d5
// FUNCTION: MW2ATI 0x10046d31
// FUNCTION: MW2POWERVR 0x10041aa1
// VFX_map_polygon

#endif // VFX3D_H
