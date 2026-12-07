#include "debugout.h"

#include "decomp.h"
#include "types.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

// Where DebugPrintInternal sends messages: 1 the monochrome display (text memory at 0xb0000),
// 2 OutputDebugString, 3 a message box, 4 the log file; anything else drops them.
// GLOBAL: MW2SHELL 0x10064b70
// GLOBAL: MW2SHELLGBL 0x1006e3f8
MechS32 g_debugOutputMode = 0;

// GLOBAL: MW2SHELL 0x10064b74
// GLOBAL: MW2SHELLGBL 0x1006e3fc
HWND g_debugWindow = NULL;

// GLOBAL: MW2SHELL 0x10064b78
// GLOBAL: MW2SHELLGBL 0x1006e400
UINT g_debugMessageBoxType = MB_ICONASTERISK;

// GLOBAL: MW2SHELL 0x10064b7c
// GLOBAL: MW2SHELLGBL 0x1006e404
FILE* g_debugLogFile = NULL;

// GLOBAL: MW2SHELL 0x10064b80
// GLOBAL: MW2SHELLGBL 0x1006e408
MechChar g_debugLogName[0x100] = "debug.log";

// GLOBAL: MW2SHELL 0x10064c80
// GLOBAL: MW2SHELLGBL 0x1006e508
MechChar g_debugMessageTitle[0x50] = "DEBUG Message";

// FUNCTION: MW2SHELL 0x10017710
// FUNCTION: MW2SHELLGBL 0x10034c20
void ScrollMonoDisplay(void)
{
	// The ranges overlap (dst 0xb0000 < src 0xb00a0), so this is memmove: /Oi would expand
	// memcpy inline even at this constant size.
	memmove((void*) 0xb0000, (void*) 0xb00a0, 0xf00);
}

// FUNCTION: MW2SHELL 0x10017732
// FUNCTION: MW2SHELLGBL 0x10034c42
void ClearMonoLastLine(void)
{
	MechS32 pixelAddress = 0xb0f00;

	while (pixelAddress < 0xb0fa0) {
		*(MechS32*) pixelAddress = *(MechS32*) pixelAddress & 0xff00ff00;
		pixelAddress += 4;
	}
}

// FUNCTION: MW2SHELL 0x1001776c
// FUNCTION: MW2SHELLGBL 0x10034c7c
void PrintMonoLine(MechChar* p_message)
{
	MechChar* source = p_message;
	MechChar* destination = (MechChar*) 0xb0f00;
	MechS32 length = strlen(p_message);
	MechS32 index;

	if (length > 0x50) {
		length = 0x50;
	}

	ScrollMonoDisplay();
	ClearMonoLastLine();
	for (index = 0; index < length; index++) {
		*destination = *source;
		source++;
		destination++;
		destination++;
	}
}

// FUNCTION: MW2SHELL 0x100177e9
// FUNCTION: MW2SHELLGBL 0x10034cf4
void PrintMono(MechChar* p_message)
{
	MechS32 length = strlen(p_message);
	MechS32 offset = 0;

	while (offset < length) {
		PrintMonoLine(p_message + offset);
		offset += 0x50;
	}
}

// FUNCTION: MW2SHELL 0x10017836
// FUNCTION: MW2SHELLGBL 0x10034d3c
void CreateDebugLog(void)
{
	g_debugLogFile = fopen(g_debugLogName, "wt");
}

// FUNCTION: MW2SHELL 0x10017858
// FUNCTION: MW2SHELLGBL 0x10034d5e
void AppendDebugLog(MechChar* p_message)
{
	if (g_debugLogFile == NULL) {
		g_debugLogFile = fopen(g_debugLogName, "at");
	}
	if (g_debugLogFile != NULL) {
		fputs(p_message, g_debugLogFile);
		fflush(g_debugLogFile);
		fclose(g_debugLogFile);
		g_debugLogFile = NULL;
	}
}

// FUNCTION: MW2SHELL 0x100178cc
// FUNCTION: MW2SHELLGBL 0x10034dd2
MechS32 SetDebugOutputMode(MechS32 p_mode)
{
	if (p_mode >= 0 && p_mode <= 4) {
		g_debugOutputMode = p_mode;

		return 0;
	}
	else {
		return 2;
	}
}

// FUNCTION: MW2SHELL 0x10017909
// FUNCTION: MW2SHELLGBL 0x10034e0f
void SetDebugWindow(HWND p_hWnd)
{
	g_debugWindow = p_hWnd;
}

// FUNCTION: MW2SHELL 0x1001791c
// FUNCTION: MW2SHELLGBL 0x10034e22
void SetDebugMessageBoxType(UINT p_type)
{
	g_debugMessageBoxType = p_type;
}

// FUNCTION: MW2SHELL 0x1001792f
// FUNCTION: MW2SHELLGBL 0x10034e35
void SetDebugMessageTitle(MechChar* p_format, ...)
{
	va_list args;

	va_start(args, p_format);
	_vsnprintf(g_debugMessageTitle, 0x50, p_format, args);
	va_end(args);
}

// FUNCTION: MW2SHELL 0x10017961
// FUNCTION: MW2SHELLGBL 0x10034e67
void SetDebugLogName(MechChar* p_fileName)
{
	strncpy(g_debugLogName, p_fileName, 0x100);
}

// FUNCTION: MW2SHELL 0x10017982
// FUNCTION: MW2SHELLGBL 0x10034e88
void DebugPrintInternal(MechChar* p_message, ...)
{
	MechChar message[0x100];
	va_list args;

	va_start(args, p_message);
	_vsnprintf(message, sizeof(message), p_message, args);
	va_end(args);

	switch (g_debugOutputMode) {
	case 1:
		PrintMono(message);
		break;
	case 2:
		OutputDebugString(message);
		break;
	case 4:
		AppendDebugLog(message);
		break;
	case 3:
		if (g_debugWindow != NULL) {
			MessageBox(g_debugWindow, message, g_debugMessageTitle, g_debugMessageBoxType);
		}
		break;
	default:
		break;
	}
}
