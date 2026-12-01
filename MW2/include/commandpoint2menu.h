#ifndef COMMANDPOINT2MENU_H
#define COMMANDPOINT2MENU_H

#include "menu.h"
#include "menupage.h"

// The globals of commandpoint2menu.c that other units use, and its page stack, which its menu points
// to before it is defined.
#ifdef __cplusplus
extern "C"
{
#endif

	extern MenuDefinition g_commandPoint2Menu;
	extern MenuPage* g_commandPoint2MenuPageStack[8];

#ifdef __cplusplus
}
#endif

#endif // COMMANDPOINT2MENU_H
