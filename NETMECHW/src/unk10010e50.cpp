#include "unk10010e50.h"

#include "decomp.h"
#include "types.h"
#include "unk10002140.h"
#include "unk10003660.h"
#include "unk10006b20.h"
#include "unk1000aa90.h"
#include "unk1000b400.h"

#include <dplay.h>
#include <string.h>
#include <windows.h>

// Watches the session every 100 ms, until it receives message 0x418: the host pings ("XX") the
// players it hasn't heard from for 20 periods and drops those silent for 50 (CountSilentPeriod), and
// every player adds the remote players missing from the player table (AddMissingPlayer).
// FUNCTION: NETMECHW 0x10010e50
DWORD WINAPI WatchPlayersThread(LPVOID)
{
	MechS32 running;
	HRESULT result;
	MSG msg;
	MechU16 ping;
	NetPlayer player;
	MechS32 status;
	MechS32 i;

	running = TRUE;
	while (running) {
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
			if (msg.message == 0x418) {
				running = FALSE;
			}
		}
		else {
			EnterCriticalSection(&g_playersLock);
			for (i = 0; i < GetPlayerCount(); i++) {
				if (g_unk0x1001ca90.m_isHost) {
					status = CountSilentPeriod(i);
					if (status == -1) {
						GetPlayerInSlot(i, &player);
						ping = NetMessage::c_tagXX;
						g_unk0x1001ca90.m_directPlay
							->Send(g_unk0x1001ca90.m_playerId, player.m_id, DPSEND_GUARANTEE, &ping, sizeof(ping));
					}
					else if (status == -2) {
						GetPlayerInSlot(i, &player);
						PlayerLeft(player.m_id);
						g_unk0x1001ca90.m_directPlay->DestroyPlayer(player.m_id);
					}
				}
			}

			LeaveCriticalSection(&g_playersLock);
			result = g_unk0x1001ca90.m_directPlay->EnumPlayers(0, AddMissingPlayer, NULL, DPENUMPLAYERS_REMOTE);
		}

		Sleep(100);
	}

	return 0;
}

// The EnumPlayers callback of WatchPlayersThread: adds the player to the player table if it
// isn't in it yet.
// FUNCTION: NETMECHW 0x10010fab
BOOL FAR PASCAL AddMissingPlayer(DPID p_id, LPSTR p_friendlyName, LPSTR, DWORD, LPVOID)
{
	MechS32 index;
	MechChar name[DPSHORTNAMELEN + 1];

	EnterCriticalSection(&g_playersLock);
	index = FindPlayerSlot(p_id);
	if (index == -1) {
		strcpy(name, p_friendlyName);
		name[DPSHORTNAMELEN] = '\0';
		PlayerJoined(p_id, name);
	}

	LeaveCriticalSection(&g_playersLock);
	return TRUE;
}
