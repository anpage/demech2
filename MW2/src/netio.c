#include "netio.h"

#include "clock.h"
#include "debugprint.h"
#include "decomp.h"
#include "network.h"
#include "types.h"

#include <windows.h>

// The consecutive failed sends and receives: each one after the first waits before the next.

// GLOBAL: MW2 0x100a0030
// GLOBAL: MW2GBL 0x100ae7c4
// GLOBAL: MW2PREMERCS 0x100be6e4
// GLOBAL: MW2MATROX 0x100bbde0
// GLOBAL: MW23DFX 0x102590b4
// GLOBAL: MW2ATI 0x1018d3c4
// GLOBAL: MW2S3 0x100732bc
// GLOBAL: MW2POWERVR 0x101b862c
MechS32 g_sendRetries = 0;

// GLOBAL: MW2 0x100a0034
// GLOBAL: MW2GBL 0x100ae7c8
// GLOBAL: MW2PREMERCS 0x100be6e8
// GLOBAL: MW2MATROX 0x100bbde4
// GLOBAL: MW23DFX 0x102590b8
// GLOBAL: MW2ATI 0x1018d3c8
// GLOBAL: MW2S3 0x100732c0
// GLOBAL: MW2POWERVR 0x101b8630
MechS32 g_recvRetries = 0;

// The result of the last broadcast, or 5 after a failed one: a send after a failure goes out
// guaranteed.
// GLOBAL: MW2 0x100bcd18
// GLOBAL: MW2GBL 0x100b9d7c
// GLOBAL: MW2PREMERCS 0x100cc0ec
// GLOBAL: MW2MATROX 0x101252e8
// GLOBAL: MW23DFX 0x1007d410
// GLOBAL: MW2ATI 0x10072410
// GLOBAL: MW2S3 0x1007d824
// GLOBAL: MW2POWERVR 0x10070458
static HRESULT g_sendResult;

// Sends a message to every player of the session. The 3Dfx edition logs nothing here.
// FUNCTION: MW2 0x10001000
// FUNCTION: MW2GBL 0x100404d0
// FUNCTION: MW2PREMERCS 0x10071350
// FUNCTION: MW2MATROX 0x10089b00
// FUNCTION: MW23DFX 0x1003a4f0
// FUNCTION: MW2ATI 0x100390b0
// FUNCTION: MW2S3 0x10036690
// FUNCTION: MW2POWERVR 0x10033db0
void NetSend(MechU8* p_msg, MechU32 p_size)
{
	DWORD flags;

	if (g_sendResult >= 5) {
		flags = DPSEND_GUARANTEE;
	}
	else {
		flags = DPSEND_TRYONCE;
	}

	g_sendResult = g_directPlay->lpVtbl->Send(g_directPlay, g_localDpid, 0, flags, p_msg, p_size);
	if (g_sendResult == DPERR_BUSY) {
#ifndef MW2_NO_NET_DEBUG_PRINTS
		DebugPrint("Send '%c%c' --- Busy=%d\n", p_msg[0], p_msg[1], g_sendResult);
#endif
		switch (g_sendRetries++) {
		case 0:
		case 1:
			break;
		case 2:
			Sleep(100);
			break;
		case 3:
			Sleep(200);
			break;
		default:
			g_sendRetries = 0;
			break;
		}

		g_sendResult = 5;
	}
	else if (g_sendResult) {
#ifndef MW2_NO_NET_DEBUG_PRINTS
		if (g_sendResult < 0) {
			DebugPrint("Send '%c%c' --- Error %d\n", g_sendResult & 0xff);
		}
		else {
			DebugPrint("Send '%c%c' --- %d outgoing messages\n", p_msg[0], p_msg[1], g_sendResult);
		}
#endif

		if (g_sendRetries++) {
			Sleep(100);
		}

		g_sendResult = 5;
	}
	else {
		g_sendRetries = 0;
	}
}

// Sends a message to one player.
// FUNCTION: MW2 0x1000119a
// FUNCTION: MW2GBL 0x1004066a
// FUNCTION: MW2PREMERCS 0x100714ea
// FUNCTION: MW2MATROX 0x10089c9a
// FUNCTION: MW23DFX 0x1003a5c0
// FUNCTION: MW2ATI 0x10039180
// FUNCTION: MW2S3 0x10036760
// FUNCTION: MW2POWERVR 0x10033e80
void NetSendTo(DPID p_to, void* p_msg, MechU32 p_size)
{
	g_directPlay->lpVtbl->Send(g_directPlay, g_localDpid, p_to, DPSEND_TRYONCE, p_msg, p_size);
}

// Receives the next message into g_netRecvBuffer. Returns the sender, or -1 when there is none.
// The 3Dfx edition logs only the bad packets.
// FUNCTION: MW2 0x100011c9
// FUNCTION: MW2GBL 0x10040699
// FUNCTION: MW2PREMERCS 0x10071519
// FUNCTION: MW2MATROX 0x10089cc9
// FUNCTION: MW23DFX 0x1003a5e0
// FUNCTION: MW2ATI 0x100391a0
// FUNCTION: MW2S3 0x10036780
// FUNCTION: MW2POWERVR 0x10033ea0
DPID NetReceive(void)
{
	DPID from;
	HRESULT result;
	DWORD size;
	DPID to;

	size = 0x100;
	result = g_directPlay->lpVtbl->Receive(g_directPlay, &from, &to, DPRECEIVE_ALL, g_netRecvBuffer, &size);
	if (result == DP_OK) {
		g_recvRetries = 0;
#ifndef MW2_NO_NET_DEBUG_PRINTS
		DebugPrint("Recv '%c%c' from %d (%i)\n", g_netRecvBuffer[0], g_netRecvBuffer[1], from, g_currentClock);
#endif
		return from;
	}
	else if (result == DPERR_NOMESSAGES) {
	}
	else {
		DebugPrint("Recv Bad Packet\n");
		switch (g_recvRetries++) {
		case 0:
			break;
		case 1:
			Sleep(100);
			break;
		default:
			Sleep(100);
			break;
		}
	}

	return -1;
}
