#include "menu.h"

#include "commandmenu.h"
#include "commandpoint2menu.h"
#include "commandpointmenu.h"
#include "decomp.h"
#include "dorcs.h"
#include "fixeddiv.h"
#ifdef MW2_RES_800X600
#include "fixedmul.h"
#endif
#include "inputmap.h"
#include "loadres.h"
#include "mainmenu.h"
#include "menucontrol.h"
#include "menupage.h"
#include "mw2prj.h"
#include "palette.h"
#include "render.h"
#include "screenscale.h"
#include "setres.h"
#include "settings.h"
#include "simmain.h"
#include "soundfx.h"
#include "targeting.h"
#include "ticks.h"
#include "types.h"
#include "vfxa.h"

#include <stddef.h>
#include <stdlib.h>
#include <windows.h>

#ifdef MW2_VFX16
#include "accel/vfx16.h"
#endif

// GLOBAL: MW2 0x100a59e0
// GLOBAL: MW2GBL 0x100b5ce0
// GLOBAL: MW2PREMERCS 0x100c6d40
// GLOBAL: MW2MATROX 0x100bf0a0
// GLOBAL: MW23DFX 0x102653e8
// GLOBAL: MW2ATI 0x101996e0
// GLOBAL: MW2S3 0x10065c60
// GLOBAL: MW2POWERVR 0x101c4a58
MechS32 g_menuRepeatTimer = -1;

// The in-mission menus by ID (RegisterMenu): 4 the main menu, 5 the systems status, 1 the lance
// command computer, 7 and 8 command points 2 and 3, 3 the programmers' page.
// GLOBAL: MW2 0x100a59e8
// GLOBAL: MW2GBL 0x100b5ce8
// GLOBAL: MW2PREMERCS 0x100c6d48
// GLOBAL: MW2MATROX 0x100bf0a8
// GLOBAL: MW23DFX 0x102653f0
// GLOBAL: MW2ATI 0x101996e8
// GLOBAL: MW2S3 0x10065c68
// GLOBAL: MW2POWERVR 0x101c4a60
MenuDefinition* g_menuDefinitions[11] = {
	NULL,
	&g_commandMenu,
	NULL,
	&g_dorcsMenu,
	&g_mainMenu,
	&g_systemsMenu,
	NULL,
	&g_commandPoint2Menu,
	&g_commandPoint3Menu,
	NULL,
	NULL,
};

#ifdef MW2_VFX16
// GLOBAL: MW2MATROX 0x1012c950
// GLOBAL: MW23DFX 0x10245700
// GLOBAL: MW2ATI 0x10179520
// GLOBAL: MW2S3 0x1014da10
// GLOBAL: MW2POWERVR 0x101a40a0
undefined2 g_textColors[0x100];
#else
// GLOBAL: MW2 0x100e9350
// GLOBAL: MW2GBL 0x1015dd40
// GLOBAL: MW2PREMERCS 0x102143f0
undefined g_textColors[0x100];
#endif

// GLOBAL: MW2 0x10109c78
// GLOBAL: MW2GBL 0x100bc1d4
// GLOBAL: MW2PREMERCS 0x1014e538
// GLOBAL: MW2MATROX 0x10125864
// GLOBAL: MW23DFX 0x101534c8
// GLOBAL: MW2ATI 0x100874e4
// GLOBAL: MW2S3 0x100adb80
// GLOBAL: MW2POWERVR 0x1007dac8
MechS32 g_openMenuCount;

#ifdef MW2_S3
// The S3 edition initializes the list's head and tail (in .data).
// GLOBAL: MW2S3 0x10065c58
MenuSlot* g_menuSlots = NULL;

// GLOBAL: MW2S3 0x10065c5c
MenuSlot* g_menuSlotsTail = NULL;
#else
// GLOBAL: MW2 0x10109c7c
// GLOBAL: MW2GBL 0x100bc1d8
// GLOBAL: MW2PREMERCS 0x1014e53c
// GLOBAL: MW2MATROX 0x10125868
// GLOBAL: MW23DFX 0x101534cc
// GLOBAL: MW2ATI 0x100874e8
// GLOBAL: MW2POWERVR 0x1007dacc
MenuSlot* g_menuSlotsTail;

// GLOBAL: MW2 0x10109c80
// GLOBAL: MW2GBL 0x100bc1dc
// GLOBAL: MW2PREMERCS 0x1014e540
// GLOBAL: MW2MATROX 0x1012585c
// GLOBAL: MW23DFX 0x101534c0
// GLOBAL: MW2ATI 0x100874dc
// GLOBAL: MW2POWERVR 0x1007dac0
MenuSlot* g_menuSlots;
#endif

// The key the open menu acts on this frame (0: none).
// GLOBAL: MW2 0x10109c84
// GLOBAL: MW2GBL 0x100bc1e0
// GLOBAL: MW2PREMERCS 0x1014e544
// GLOBAL: MW2MATROX 0x10125860
// GLOBAL: MW23DFX 0x101534c4
// GLOBAL: MW2ATI 0x100874e0
// GLOBAL: MW2S3 0x100adb84
// GLOBAL: MW2POWERVR 0x1007dac4
MechS32 g_menuKey;

MechS32 ActivateMenu(MenuSlot* p_slot);
void DeactivateMenu(MenuSlot* p_slot);
MechS32 DrawAndRunMenu(MenuDefinition* p_menu);
void RunMenuItems(MenuDefinition* p_menu);
MenuSlot* FindMenuSlot(MechS32 p_id);
MenuPage* PeekMenuPage(MenuDefinition* p_menu);
MechS32 PushMenuPage(MenuDefinition* p_menu, MenuPage* p_page);
MenuPage* PopMenuPage(MenuDefinition* p_menu);
void ClearMenuPages(MenuDefinition* p_menu);
MechS32 IsMenuPageStackEmpty(MenuDefinition* p_menu);

// Adds a slot for a menu ID at the end of g_menuSlots. Returns whether it could.
// FUNCTION: MW2 0x1003c3e0
// FUNCTION: MW2GBL 0x100740a0
// FUNCTION: MW2PREMERCS 0x10083f90
// FUNCTION: MW2MATROX 0x100915b0
// FUNCTION: MW23DFX 0x100653e0
// FUNCTION: MW2ATI 0x10062a50
// FUNCTION: MW2S3 0x10023990
// FUNCTION: MW2POWERVR 0x1005d7c0
MechS32 RegisterMenu(MechS32 p_id)
{
	MechS32 result;
	MenuSlot* slot;

	result = 0;
	slot = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, sizeof(MenuSlot));
	if (slot == NULL) {
		return result;
	}

	memset(slot, 0, sizeof(MenuSlot));
	slot->m_id = p_id;
	if (g_menuSlots == NULL) {
		g_menuSlots = slot;
	}
	else {
		g_menuSlotsTail->m_next = slot;
	}
	g_menuSlotsTail = slot;
	result = 1;

	return result;
}

// Asks for an in-mission menu to open (4 is the mission menu), if no menu is open already.
// Returns whether it will.
// FUNCTION: MW2 0x1003c46b
// FUNCTION: MW2GBL 0x1007412f
// FUNCTION: MW2PREMERCS 0x1008401f
// FUNCTION: MW2MATROX 0x1009163b
// FUNCTION: MW23DFX 0x10065440
// FUNCTION: MW2ATI 0x10062ab0
// FUNCTION: MW2S3 0x100239f0
// FUNCTION: MW2POWERVR 0x1005d820
MechS32 RequestMenu(MechS32 p_id)
{
	MenuSlot* slot;
	MechS32 result;

	result = 0;
	if (g_openMenuCount == 0) {
		slot = FindMenuSlot(p_id);
		if (slot) {
			slot->m_requested = 1;
			result = 1;
		}
	}

	return result;
}

// Asks for a closed menu to open or an open one to close. Returns whether it asked to open it.
// FUNCTION: MW2 0x1003c4bf
// FUNCTION: MW2GBL 0x10074183
// FUNCTION: MW2PREMERCS 0x10084073
// FUNCTION: MW2MATROX 0x1009168f
// FUNCTION: MW23DFX 0x10065470
// FUNCTION: MW2ATI 0x10062ae0
// FUNCTION: MW2S3 0x10023a20
// FUNCTION: MW2POWERVR 0x1005d850
MechS32 ToggleMenu(MechS32 p_id)
{
	MechS32 result;

	result = 0;
	switch (GetMenuSlotState(p_id)) {
	case 1:
		RequestMenuClose(p_id);
		break;
	case 0:
		RequestMenu(p_id);
		result = 1;
		break;
	default:
		break;
	}

	return result;
}

// FUNCTION: MW2 0x1003c53c
// FUNCTION: MW2GBL 0x10074200
// FUNCTION: MW2PREMERCS 0x100840f0
// FUNCTION: MW2MATROX 0x1009170c
// FUNCTION: MW23DFX 0x100654b0
// FUNCTION: MW2ATI 0x10062b20
// FUNCTION: MW2S3 0x10023a60
// FUNCTION: MW2POWERVR 0x1005d890
void FreeMenus(void)
{
	MenuSlot* slot;
	MenuSlot* freed;

	slot = g_menuSlots;
	while (slot) {
		DeactivateMenu(slot);
		freed = slot;
		slot = slot->m_next;
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, freed);
	}

	g_menuSlots = NULL;
	g_menuSlotsTail = NULL;
}

#ifdef MW2_RES_800X600
// ScalePointToFrame for the menus: at 800x600 they keep the size they have at 640x480, eight
// tenths of the frame.
// FUNCTION: MW23DFX 0x100654f0
Point* ScaleMenuPointToFrame(PANE* p_frame, Point* p_src, Point* p_dst)
{
	MechS32 width;
	MechS32 height;

	width = p_frame->m_x1 - p_frame->m_x0;
	height = p_frame->m_y1 - p_frame->m_y0;
	if (g_screenWidthMinus1 > 700) {
		width = width * 8 / 10;
		height = height * 8 / 10;
	}

	p_dst->m_x = FixedMul16(width, p_src->m_x);
	p_dst->m_y = FixedMul16(height, p_src->m_y);
	return p_dst;
}
#endif

// Lays out a menu on the screen: scales its background target to the background shape, spaces
// its m_lineCount lines evenly down the target, and converts its points to pixels. With flag 0x10
// the background moves to the target's left edge.
// FUNCTION: MW2 0x1003c5a2
// FUNCTION: MW2GBL 0x10074266
// FUNCTION: MW2PREMERCS 0x10084156
// FUNCTION: MW2MATROX 0x10091772
// FUNCTION: MW23DFX 0x10065580
// FUNCTION: MW2ATI 0x10062b60
// FUNCTION: MW2S3 0x10023aa0
// FUNCTION: MW2POWERVR 0x1005d8d0
void LayoutMenu(MenuDefinition* p_menu)
{
	Point scale;
	void* shape;
	MechS32 dx;
	MechS32 size;
	PANE* target;
	Point origin;
	PANE* background;

	target = p_menu->m_target;
	if (!target) {
		return;
	}

	background = p_menu->m_backgroundTarget;
	if (!background) {
		return;
	}

	if (!target->m_window) {
		return;
	}

	if (!background->m_window) {
		return;
	}

	if (p_menu->m_backgroundId != -1) {
		shape = LoadCachedResource(g_mw2PrjHandle, p_menu->m_backgroundId + g_artResolution, g_resTagShp, 0);
		if (shape) {
			size = VFX_shape_bounds(shape, 0);
			UnlockCachedResource(p_menu->m_backgroundId + g_artResolution, g_resTagShp);
			scale.m_x = size >> 16;
			scale.m_y = size & 0xffff;
			scale.m_x = FixedDiv16(scale.m_x, g_screenWidthMinus1 + 1);
			scale.m_y = FixedDiv16(scale.m_y, g_screenHeightMinus1 + 1);
			scale.m_x = FixedDiv16(scale.m_x, background->m_x1 - background->m_x0 + 1);
			scale.m_y = FixedDiv16(scale.m_y, background->m_y1 - background->m_y0 + 1);
			ScaleRectAboutCenter(background, background, scale);
		}
	}

	origin.m_x = 0;
	origin.m_y = FixedDiv16(1, p_menu->m_lineCount + 2);
	p_menu->m_titleOrigin.m_y = FixedDiv16(origin.m_y, 0x20000);
	p_menu->m_cursorOrigin.m_y = p_menu->m_itemOrigin.m_y = p_menu->m_controlOrigin.m_y = origin.m_y + origin.m_y;
	ScaleRectToScreen(target->m_window, target, target);
	ScaleRectToScreen(background->m_window, background, background);
#ifdef MW2_RES_800X600
	ScaleMenuPointToFrame(target, &origin, &origin);
	ScaleMenuPointToFrame(target, &p_menu->m_titleOrigin, &p_menu->m_titleOrigin);
	ScaleMenuPointToFrame(target, &p_menu->m_cursorOrigin, &p_menu->m_cursorOrigin);
	ScaleMenuPointToFrame(target, &p_menu->m_itemOrigin, &p_menu->m_itemOrigin);
	ScaleMenuPointToFrame(target, &p_menu->m_controlOrigin, &p_menu->m_controlOrigin);
#else
	ScalePointToFrame(target, &origin, &origin);
	ScalePointToFrame(target, &p_menu->m_titleOrigin, &p_menu->m_titleOrigin);
	ScalePointToFrame(target, &p_menu->m_cursorOrigin, &p_menu->m_cursorOrigin);
	ScalePointToFrame(target, &p_menu->m_itemOrigin, &p_menu->m_itemOrigin);
	ScalePointToFrame(target, &p_menu->m_controlOrigin, &p_menu->m_controlOrigin);
#endif
	if (p_menu->m_flags & 0x10) {
		dx = background->m_x0 - target->m_x0;
		background->m_x0 -= dx;
		background->m_x1 -= dx;
	}

	p_menu->m_textOrigin = origin;
#ifdef MW2_RES_800X600
	// At 800x600, the menus keep their 640x480 size: their lines move down by 30 pixels.
	if (g_screenWidthMinus1 > 700) {
		p_menu->m_titleOrigin.m_y += 0x1e;
		p_menu->m_cursorOrigin.m_y += 0x1e;
		p_menu->m_itemOrigin.m_y += 0x1e;
		p_menu->m_controlOrigin.m_y += 0x1e;
	}
#endif
}

// Loads a menu's background shapes and font.
// FUNCTION: MW2 0x1003c844
// FUNCTION: MW2GBL 0x10074508
// FUNCTION: MW2PREMERCS 0x100843f8
// FUNCTION: MW2MATROX 0x10091a14
// FUNCTION: MW23DFX 0x100657f0
// FUNCTION: MW2ATI 0x10062da0
// FUNCTION: MW2S3 0x10023cd0
// FUNCTION: MW2POWERVR 0x1005db10
void LoadMenuResources(MenuDefinition* p_menu)
{
	if (p_menu->m_backgroundId != -1) {
		p_menu->m_background =
			LoadCachedResource(g_mw2PrjHandle, p_menu->m_backgroundId + g_artResolution, g_resTagShp, 0);
	}
	else {
		p_menu->m_background = NULL;
	}

	if (p_menu->m_cursorShapeId != -1) {
		p_menu->m_cursorShape =
			LoadCachedResource(g_mw2PrjHandle, p_menu->m_cursorShapeId + g_artResolution, g_resTagShp, 0);
	}
	else {
		p_menu->m_cursorShape = NULL;
	}

	p_menu->m_font = LoadCachedResource(g_mw2PrjHandle, p_menu->m_fontId + g_artResolution, g_resTagFont, 0);
}

// Opens a menu on its root page. Menus with flag 1 take the controls, so this calls
// DisableGameplayInput; DeactivateMenu calls EnableGameplayInput again. Returns whether the menu
// has a definition (the original reads the definition uninitialized for a menu ID outside 1-10).
// FUNCTION: MW2 0x1003c902
// FUNCTION: MW2GBL 0x100745c6
// FUNCTION: MW2PREMERCS 0x100844b6
// FUNCTION: MW2MATROX 0x10091ad2
// FUNCTION: MW23DFX 0x10065880
// FUNCTION: MW2ATI 0x10062e30
// FUNCTION: MW2S3 0x10023d60
// FUNCTION: MW2POWERVR 0x1005dba0
MechS32 ActivateMenu(MenuSlot* p_slot)
{
	MechS32 result;
	MenuDefinition* menu;

	result = 0;
	if (g_menuRepeatTimer == -1) {
		g_menuRepeatTimer = AllocTicks(0x100);
	}

	ResetTicks(g_menuRepeatTimer);
	if (p_slot->m_id >= 1 && p_slot->m_id <= 10) {
		p_slot->m_definition = g_menuDefinitions[p_slot->m_id];
		menu = p_slot->m_definition;
	}

	if (!menu) {
		return result;
	}

	ClearMenuPages(menu);
	PushMenuPage(menu, menu->m_rootPage);
	g_openMenuCount++;
	if (menu->m_flags & 1) {
		DisableGameplayInput();
	}

	result = 1;
	return result;
}

// Closes a menu and frees its resources.
// FUNCTION: MW2 0x1003c9d2
// FUNCTION: MW2GBL 0x10074696
// FUNCTION: MW2PREMERCS 0x10084586
// FUNCTION: MW2MATROX 0x10091ba2
// FUNCTION: MW23DFX 0x10065910
// FUNCTION: MW2ATI 0x10062ec0
// FUNCTION: MW2S3 0x10023df0
// FUNCTION: MW2POWERVR 0x1005dc30
void DeactivateMenu(MenuSlot* p_slot)
{
	MenuDefinition* menu;

	menu = p_slot->m_definition;
	if (menu) {
		if (menu->m_background) {
			UnlockCachedResource(menu->m_backgroundId + g_artResolution, g_resTagShp);
			menu->m_background = NULL;
		}

		if (menu->m_cursorShape) {
			UnlockCachedResource(menu->m_cursorShapeId + g_artResolution, g_resTagShp);
			menu->m_cursorShape = NULL;
		}

		if (menu->m_font) {
			UnlockCachedResource(menu->m_fontId + g_artResolution, g_resTagFont);
			menu->m_font = NULL;
		}

		if (menu->m_flags & 1) {
			EnableGameplayInput();
		}
	}

	p_slot->m_definition = NULL;
	g_openMenuCount--;
}

// Asks for a menu to close.
// FUNCTION: MW2 0x1003caab
// FUNCTION: MW2GBL 0x1007476f
// FUNCTION: MW2PREMERCS 0x1008465f
// FUNCTION: MW2MATROX 0x10091c7b
// FUNCTION: MW23DFX 0x100659a0
// FUNCTION: MW2ATI 0x10062f50
// FUNCTION: MW2S3 0x10023e80
// FUNCTION: MW2POWERVR 0x1005dcc0
void RequestMenuClose(MechS32 p_id)
{
	MenuSlot* slot;

	slot = FindMenuSlot(p_id);
	if (slot) {
		slot->m_requested = 0;
	}
}

// First draws the menus' panes to the main pixel buffer and loads their layout; drops
// the definitions whose root page or its subpages fail their init callbacks.
// FUNCTION: MW2 0x1003cadc
// FUNCTION: MW2GBL 0x100747a0
// FUNCTION: MW2PREMERCS 0x10084690
// FUNCTION: MW2MATROX 0x10091cac
// FUNCTION: MW23DFX 0x100659c0
// FUNCTION: MW2ATI 0x10062f70
// FUNCTION: MW2S3 0x10023ea0
// FUNCTION: MW2POWERVR 0x1005dce0
void FirstMenu(void)
{
	MechS32 ok;
	MenuDefinition* menu;
	MenuPage* subpage;
	MechS32 i;
	MechS32 j;
	MechS32 count;
	MenuPage* page;

	for (i = 0; i <= 10; i++) {
		menu = g_menuDefinitions[i];
		if (menu) {
			ok = 0;
			if (menu->m_target && menu->m_backgroundTarget) {
				menu->m_backgroundTarget->m_window = &g_mainPixelBuffer;
				menu->m_target->m_window = menu->m_backgroundTarget->m_window;
				LayoutMenu(menu);
				page = menu->m_rootPage;
				if (page) {
					ok = 1;
					if (page->m_init) {
						ok &= page->m_init(menu, page);
					}

					count = page->m_itemCount;
					for (j = 0; j < count; j++) {
						subpage = page->m_items[j].m_subpage;
						if (subpage && subpage->m_init) {
							ok &= subpage->m_init(menu, subpage);
						}
					}
				}
			}

			if (ok != 1) {
				g_menuDefinitions[i] = NULL;
			}
		}
	}
}

// Works out g_menuKey for the open menu from the key code, or from the menu bindings in menus
// that take navigation keys (repeating while they are held), and takes the key code it uses.
// FUNCTION: MW2 0x1003cc20
// FUNCTION: MW2GBL 0x100748e4
// FUNCTION: MW2PREMERCS 0x100847d4
// FUNCTION: MW2MATROX 0x10091df0
// FUNCTION: MW23DFX 0x10065a70
// FUNCTION: MW2ATI 0x10063020
// FUNCTION: MW2S3 0x10023f50
// FUNCTION: MW2POWERVR 0x1005dd90
void UpdateMenuKey(void)
{
	MenuDefinition* menu;
	MechU32 flags;

	g_menuKey = 0;
	menu = GetOpenMenu();
	if (menu) {
		flags = menu->m_flags;
		if (g_localSteering.m_keyCode) {
			if (g_localSteering.m_keyCode == 0x1b) {
				g_menuKey = g_localSteering.m_keyCode;
			}
			else if (g_localSteering.m_keyCode >= '0' && g_localSteering.m_keyCode <= '9') {
				g_menuKey = g_localSteering.m_keyCode;
			}
			else if (flags & 1) {
				switch (g_localSteering.m_keyCode) {
				case 0x09:
				case 0x0d:
				case 0x20:
				case 0xc6:
				case 0xc7:
				case 0xc8:
				case 0xc9:
				case 0x209:
					g_menuKey = g_localSteering.m_keyCode;
					break;
				default:
					break;
				}
			}

			if (g_localSteering.m_keyCode == g_menuKey) {
				g_localSteering.m_keyCode = 0;
			}
		}
		else if (flags & 1) {
			if (g_menuSinks.m_enter) {
				g_menuKey = 0x0d;
			}
			else if (g_menuSinks.m_abort) {
				g_menuKey = 0x1b;
			}

			if (g_menuKey == 0 && GetTicks(g_menuRepeatTimer) > 90) {
				if (g_menuSinks.m_item < -0x2000) {
					g_menuKey = 0xc6;
				}
				else if (g_menuSinks.m_item > 0x2000) {
					g_menuKey = 0xc7;
				}
			}

			if (g_menuKey == 0 && GetTicks(g_menuRepeatTimer) > 45) {
				if (g_menuSinks.m_value < -0x2000) {
					g_menuKey = 0xc9;
				}
				else if (g_menuSinks.m_value > 0x2000) {
					g_menuKey = 0x20;
				}
			}
		}

		if (g_menuKey && (flags & 1)) {
			ResetTicks(g_menuRepeatTimer);
			g_menuSinks.m_itemReset = 1;
			g_menuSinks.m_valueReset = 1;
		}
	}
}

// Opens and closes in-mission menus as requested, then draws and runs the open one. Called from
// SimMain after UpdateMenuKey and HandleGameKeys, so a menu closed this frame still counts as open
// (g_openMenuCount) when that frame's game keys run.
// FUNCTION: MW2 0x1003ce91
// FUNCTION: MW2GBL 0x10074b55
// FUNCTION: MW2PREMERCS 0x10084a45
// FUNCTION: MW2MATROX 0x1009207d
// FUNCTION: MW23DFX 0x10065c20
// FUNCTION: MW2ATI 0x100631d0
// FUNCTION: MW2S3 0x10024100
// FUNCTION: MW2POWERVR 0x1005df40
void UpdateMenus(void)
{
	MechS32 state;
	MechS32 requested;
	MenuSlot* slot;
	MechS32 done;

	slot = g_menuSlots;
	done = 0;
	while (slot && !done) {
		state = slot->m_state;
		requested = slot->m_requested;
		if (state != requested) {
			if (requested == 1) {
				if (ActivateMenu(slot)) {
					state = 1;
				}
			}
			else if (requested == 0) {
				DeactivateMenu(slot);
				state = 0;
			}
		}

		slot->m_state = state;
		slot->m_requested = requested;
		if (state == 1) {
			if (!(slot->m_definition->m_flags & 2) || !g_stretchPending) {
				if (!DrawAndRunMenu(slot->m_definition)) {
					slot->m_requested = 0;
				}
			}
			done = 1;
		}

		slot = slot->m_next;
	}
}

// Draws the open in-mission menu and acts on g_menuKey. Returns FALSE when the menu should close.
// FUNCTION: MW2 0x1003cf96
// FUNCTION: MW2GBL 0x10074c5a
// FUNCTION: MW2PREMERCS 0x10084b4a
// FUNCTION: MW2MATROX 0x10092182
// FUNCTION: MW23DFX 0x10065cb0
// FUNCTION: MW2ATI 0x10063260
// FUNCTION: MW2S3 0x10024190
// FUNCTION: MW2POWERVR 0x1005dfd0
MechS32 DrawAndRunMenu(MenuDefinition* p_menu)
{
	MechS32 result;
	PANE* target;
	PANE* backgroundTarget;

	result = FALSE;
	target = p_menu->m_target;
	if (target == NULL) {
		return result;
	}

	backgroundTarget = p_menu->m_backgroundTarget;
	if (backgroundTarget == NULL) {
		return result;
	}

	LoadMenuResources(p_menu);
	if (p_menu->m_flags & 0x20) {
		VFX_pane_wipe(target, PIXEL_COLOR(0));
	}

	if (p_menu->m_background) {
		VFX_shape_draw(backgroundTarget, p_menu->m_background, 0, 0, 0);
#ifdef MW2_KEY_COLOR
		FUN_10088280(backgroundTarget);
#endif
	}

	if (p_menu->m_flags & 4) {
		OutlinePane(target, 1);
	}

	RunMenuItems(p_menu);
#ifdef MW2_KEY_COLOR
	FUN_10088280(target);
#endif
	if (!IsMenuPageStackEmpty(p_menu)) {
		result = TRUE;
	}
	else {
		result = FALSE;
	}

	return result;
}

// Acts on a menu key for the selected item: Enter depends on the item's type (0 opens a submenu,
// action 3; 2 goes back, action 4; 5 and 6 close, action 5); Escape closes (action 5); Down (0xc7)
// and Tab move the selection +1 through *p_move; Up (0xc6) and Shift+Tab (0x209) move it -1.
// FUNCTION: MW2 0x1003d083
// FUNCTION: MW2GBL 0x10074d47
// FUNCTION: MW2PREMERCS 0x10084c37
// FUNCTION: MW2MATROX 0x10092290
// FUNCTION: MW23DFX 0x10065d40
// FUNCTION: MW2ATI 0x100632f0
// FUNCTION: MW2S3 0x10024220
// FUNCTION: MW2POWERVR 0x1005e060
void ApplyMenuKey(MechS32 p_key, MechS32 p_itemType, MechS32* p_action, MechS32* p_move)
{
	switch (p_key) {
	case 0x09:
	case 0xc7:
		*p_move = 1;
		break;
	case 0xc6:
	case 0x209:
		*p_move = -1;
		break;
	case 0x0d:
		switch (p_itemType) {
		case 0:
			*p_action = 3;
			break;
		case 2:
			*p_action = 4;
			break;
		case 5:
		case 6:
			*p_action = 5;
			break;
		default:
			break;
		}
		break;
	case 0x1b:
		*p_action = 5;
		break;
	default:
		break;
	}
}

// Moves the open page's selection by g_menuKey (digits pick an item and act as Enter; the rest go
// through ApplyMenuKey, which skips headings), then draws the title and the items, numbered from 1
// with the accepting or closing item as 0, calling each item's m_run, which sees g_menuKey too.
// Finally opens the selected item's subpage (state 3) or closes the page (states 4 and 5).
// FUNCTION: MW2 0x1003d1a7
// FUNCTION: MW2GBL 0x10074e6b
// FUNCTION: MW2PREMERCS 0x10084d5b
// FUNCTION: MW2MATROX 0x100923b4
// FUNCTION: MW23DFX 0x10065df0
// FUNCTION: MW2ATI 0x100633a0
// FUNCTION: MW2S3 0x100242d0
// FUNCTION: MW2POWERVR 0x1005e110
void RunMenuItems(MenuDefinition* p_menu)
{
#ifdef MW2_PREMERCS
	MechS32 move;
	MechS32 back;
	MechChar number[40];
	Point cursor;
	MechS32 numberWidth;
	MenuPage* page;
	MechS32 selected;
	Point textPos;
	MechS32 offset;
	MechS32 i;
	PANE* target;
	void* font;
	MechS32 key;
	MechS32 hasHeading;
	MechS32 height;
	MenuItem* item;
	MechS32 heading;
	MechS32 n;
	Point controlPos;
#else
	MechS32 back;
	MechChar number[40];
	Point cursor;
	MechS32 numberWidth;
	MenuPage* page;
	MechS32 selected;
	Point textPos;
	MechS32 offset;
	MechS32 i;
	PANE* target;
	void* font;
	MechS32 move;
	MechS32 key;
	MechS32 hasHeading;
	MechS32 height;
	MenuItem* item;
	MechS32 heading;
	MechS32 n;
	Point controlPos;
#endif

	heading = 0x10;
	hasHeading = 0;
	move = 0;
	if (!p_menu) {
		return;
	}

	font = p_menu->m_font;
	if (!font) {
		return;
	}

	page = PeekMenuPage(p_menu);
	if (!page) {
		return;
	}

	target = p_menu->m_target;
	if (!target) {
		return;
	}

	selected = page->m_selected;
	back = -1;
	for (i = 0; i < page->m_itemCount; i++) {
		if (page->m_items[i].m_type == 2 || page->m_items[i].m_type == 6) {
			back = i;
		}

		if (page->m_items[i].m_type == 3) {
			heading = i;
			hasHeading = 1;
		}
	}

	if (back == -1) {
		hasHeading = 0;
	}

	if (page->m_state == 0) {
		page->m_state = 1;
	}
	else {
		if (page->m_state == 1) {
			page->m_state = 2;
		}

		if (g_menuKey) {
			key = g_menuKey;
			if (g_menuKey >= '0' && g_menuKey <= '9') {
				n = g_menuKey - '0';
				if (n == 0) {
					if (back != -1) {
						selected = back;
						key = '\r';
					}
				}
				else if (n >= 1 && page->m_itemCount - hasHeading > n) {
					if (n <= heading) {
						selected = n - 1;
					}
					else {
						selected = n;
						g_menuKey++;
						if (g_menuKey > '9') {
							g_menuKey = '0';
						}
					}

					key = '\r';
				}
			}

			ApplyMenuKey(key, page->m_items[selected].m_type, &page->m_state, &move);
			if (move) {
				selected = (page->m_itemCount + selected + move) % page->m_itemCount;
			}

			if (page->m_selected != selected && p_menu->m_moveSound != -1) {
				PlaySoundAt(0, 0, 0, p_menu->m_moveSound, 0);
			}
		}
	}

	if (move == 0) {
		move = 1;
	}

	if (page->m_items[selected].m_type == 3) {
		selected = (page->m_itemCount + selected + move) % page->m_itemCount;
		if (g_menuKey >= '0' && g_menuKey <= '9') {
			g_menuKey++;
			if (g_menuKey > '9') {
				g_menuKey = '0';
			}

			ApplyMenuKey(key, page->m_items[selected].m_type, &page->m_state, &move);
			if (move == 0) {
				move = 1;
			}
		}
	}

	page->m_selected = selected;
	g_textColors[0xe] = PIXEL_COLOR(p_menu->m_color);
	if (page->m_title) {
		textPos = p_menu->m_titleOrigin;
		VFX_string_draw(target, textPos.m_x, textPos.m_y, font, page->m_title, g_textColors);
	}

	if (p_menu->m_flags & 4) {
		DrawRuleUnderRow(target, textPos, font, 1);
	}
	else {
		UnderlineText(target, page->m_title, textPos, font, 1);
	}

	height = VFX_font_height(font);
	cursor = p_menu->m_cursorOrigin;
	cursor.m_y += height / 2;
	textPos = p_menu->m_itemOrigin;
	controlPos = p_menu->m_controlOrigin;
	numberWidth = VFX_character_width(font, '0') * 2;
	numberWidth += VFX_character_width(font, '.');
	n = 0;
	offset = 0;
	for (i = 0; i < page->m_itemCount; i++) {
		if (selected == i) {
			g_textColors[0xe] = PIXEL_COLOR(p_menu->m_highlightColor);
		}
		else {
			g_textColors[0xe] = PIXEL_COLOR(p_menu->m_color);
		}

		item = &page->m_items[i];
		if (!(p_menu->m_flags & 8) && back == i) {
			offset += (p_menu->m_lineCount - i - 1) * p_menu->m_textOrigin.m_y;
		}

		textPos.m_y += offset;
		controlPos.m_y += offset;
		cursor.m_y += offset;
		offset = p_menu->m_textOrigin.m_y;
		if (selected == i && p_menu->m_cursorShape) {
			VFX_shape_draw(target, p_menu->m_cursorShape, 0, cursor.m_x, cursor.m_y);
		}

		if (item->m_type != 3) {
			if (back == i) {
				n = 0;
			}
			else {
				n++;
			}

			_itoa(n, number, 10);
			VFX_string_draw(target, textPos.m_x, textPos.m_y, font, number, g_textColors);
		}

		if (item->m_text) {
			VFX_string_draw(target, textPos.m_x + numberWidth, textPos.m_y, font, item->m_text, g_textColors);
		}

		if (item->m_run) {
			item->m_run(p_menu, item->m_control, i, controlPos, page);
		}
	}

	g_textColors[0xe] = PIXEL_COLOR(0xe);
	switch (page->m_state) {
	case 4:
	case 5:
		page->m_state = 0;
		page->m_selected = 0;
		PopMenuPage(p_menu);
		break;
	case 3:
		page->m_state = 2;
		if (page->m_items[selected].m_subpage) {
			PushMenuPage(p_menu, page->m_items[selected].m_subpage);
			if (p_menu->m_openSound != -1) {
				PlaySoundAt(0, 0, 0, p_menu->m_openSound, 0);
			}
		}
		break;
	default:
		break;
	}
}

// Finds the g_menuSlots entry for a menu ID, or NULL.
// FUNCTION: MW2 0x1003d85b
// FUNCTION: MW2GBL 0x1007551f
// FUNCTION: MW2PREMERCS 0x1008540f
// FUNCTION: MW2MATROX 0x10092a8f
// FUNCTION: MW23DFX 0x100662e0
// FUNCTION: MW2ATI 0x10063890
// FUNCTION: MW2S3 0x100247c0
// FUNCTION: MW2POWERVR 0x1005e600
MenuSlot* FindMenuSlot(MechS32 p_id)
{
	MenuSlot* slot;

	slot = g_menuSlots;
	while (slot) {
		if (slot->m_id == p_id) {
			break;
		}
		slot = slot->m_next;
	}

	return slot;
}

// Returns the definition of an open menu, or NULL.
// FUNCTION: MW2 0x1003d8a4
// FUNCTION: MW2GBL 0x10075568
// FUNCTION: MW2PREMERCS 0x10085458
// FUNCTION: MW2MATROX 0x10092ad8
// FUNCTION: MW23DFX 0x10066300
MenuDefinition* FindMenuDefinition(MechS32 p_id)
{
	MenuSlot* slot;
	MenuDefinition* result;

	result = NULL;
	slot = g_menuSlots;
	while (slot) {
		if (slot->m_id == p_id) {
			break;
		}
		slot = slot->m_next;
	}

	if (slot) {
		result = slot->m_definition;
	}

	return result;
}

// FUNCTION: MW2 0x1003d907
// FUNCTION: MW2GBL 0x100755cb
// FUNCTION: MW2PREMERCS 0x100854bb
// FUNCTION: MW2MATROX 0x10092b3b
// FUNCTION: MW23DFX 0x10066330
// FUNCTION: MW2ATI 0x100638b0
// FUNCTION: MW2S3 0x100247e0
// FUNCTION: MW2POWERVR 0x1005e620
MenuPage* PopMenuPage(MenuDefinition* p_menu)
{
	MenuPage* page;

	page = NULL;
	if (p_menu->m_pageDepth > 0) {
		p_menu->m_pageDepth--;
		page = p_menu->m_pageStack[p_menu->m_pageDepth];
	}

	return page;
}

// FUNCTION: MW2 0x1003d949
// FUNCTION: MW2GBL 0x1007560d
// FUNCTION: MW2PREMERCS 0x100854fd
// FUNCTION: MW2MATROX 0x10092b7d
// FUNCTION: MW23DFX 0x10066350
// FUNCTION: MW2ATI 0x100638d0
// FUNCTION: MW2S3 0x10024800
// FUNCTION: MW2POWERVR 0x1005e640
MenuPage* PeekMenuPage(MenuDefinition* p_menu)
{
	MenuPage* page;

	page = NULL;
	if (p_menu->m_pageDepth > 0) {
		page = p_menu->m_pageStack[p_menu->m_pageDepth - 1];
	}

	return page;
}

// FUNCTION: MW2 0x1003d986
// FUNCTION: MW2GBL 0x1007564a
// FUNCTION: MW2PREMERCS 0x1008553a
// FUNCTION: MW2MATROX 0x10092bba
// FUNCTION: MW23DFX 0x10066370
// FUNCTION: MW2ATI 0x100638f0
// FUNCTION: MW2S3 0x10024820
// FUNCTION: MW2POWERVR 0x1005e660
MechS32 PushMenuPage(MenuDefinition* p_menu, MenuPage* p_page)
{
	MechS32 result;

	result = 0;
	if (p_menu->m_pageDepth < 8) {
		p_menu->m_pageStack[p_menu->m_pageDepth] = p_page;
		p_menu->m_pageDepth++;
		result = 1;
	}

	return result;
}

// FUNCTION: MW2 0x1003d9cf
// FUNCTION: MW2GBL 0x10075693
// FUNCTION: MW2PREMERCS 0x10085583
// FUNCTION: MW2MATROX 0x10092c03
// FUNCTION: MW23DFX 0x10066390
// FUNCTION: MW2ATI 0x10063910
// FUNCTION: MW2S3 0x10024840
// FUNCTION: MW2POWERVR 0x1005e680
void ClearMenuPages(MenuDefinition* p_menu)
{
	p_menu->m_pageDepth = 0;
}

// FUNCTION: MW2 0x1003d9e4
// FUNCTION: MW2GBL 0x100756a8
// FUNCTION: MW2PREMERCS 0x10085598
// FUNCTION: MW2MATROX 0x10092c18
// FUNCTION: MW23DFX 0x100663a0
// FUNCTION: MW2ATI 0x10063920
// FUNCTION: MW2S3 0x10024850
// FUNCTION: MW2POWERVR 0x1005e690
MechS32 IsMenuPageStackEmpty(MenuDefinition* p_menu)
{
	return p_menu->m_pageDepth == 0;
}

// Returns the open in-mission menu's definition, or NULL if none is open.
// FUNCTION: MW2 0x1003da0d
// FUNCTION: MW2GBL 0x100756d1
// FUNCTION: MW2PREMERCS 0x100855c1
// FUNCTION: MW2MATROX 0x10092c41
// FUNCTION: MW23DFX 0x100663b0
// FUNCTION: MW2ATI 0x10063930
// FUNCTION: MW2S3 0x10024860
// FUNCTION: MW2POWERVR 0x1005e6a0
MenuDefinition* GetOpenMenu(void)
{
	MenuSlot* slot;
	MenuDefinition* result;

	slot = g_menuSlots;
	result = NULL;
	while (slot) {
		if (slot->m_state == 1) {
			result = slot->m_definition;
			break;
		}
		slot = slot->m_next;
	}

	return result;
}

// Returns a menu's state (1: open), or 0 if it isn't registered.
// FUNCTION: MW2 0x1003da65
// FUNCTION: MW2GBL 0x10075729
// FUNCTION: MW2PREMERCS 0x10085619
// FUNCTION: MW2MATROX 0x10092c99
// FUNCTION: MW23DFX 0x100663e0
// FUNCTION: MW2ATI 0x10063960
// FUNCTION: MW2S3 0x10024890
// FUNCTION: MW2POWERVR 0x1005e6d0
MechS32 GetMenuSlotState(MechS32 p_id)
{
	MenuSlot* slot;
	MechS32 result;

	result = 0;
	slot = FindMenuSlot(p_id);
	if (slot) {
		result = slot->m_state;
	}

	return result;
}
