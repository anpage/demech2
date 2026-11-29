#include "unk1000b400.h"

#include "chatlog.h"
#include "decomp.h"
#include "types.h"
#include "unk10002140.h"
#include "unk10003660.h"
#include "unk10006b20.h"
#include "unk10007c30.h"
#include "unk1000aa90.h"

#include <dplay.h>
#include <mbstring.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

DECOMP_SIZE_ASSERT(SettingsMessage, 0x0d)

// Set by SkipNextSettings when the local player sends a new mech: ApplySettings then ignores the
// next settings it receives.
// GLOBAL: NETMECHW 0x10023620
MechS32 g_skipNextSettings = 0;

// The window that had the focus before ApplySettings captured the mouse.
// GLOBAL: NETMECHW 0x10023624
HWND g_previousFocus = NULL;

// The teams and the player count ApplySettings last applied.
// GLOBAL: NETMECHW 0x10023628
MechU8 g_appliedTeams = 0;

// GLOBAL: NETMECHW 0x1002362c
MechS32 g_appliedPlayerCount = 0;

// A player joined the session: adds them to the player table and announces it in the chat.
// FUNCTION: NETMECHW 0x1000b400
void PlayerJoined(DPID p_id, MechChar* p_name)
{
	MechChar text[80];
	MechS32 index;
	NetPlayer player;

	EnterCriticalSection(&g_settingsLock);
	EnterCriticalSection(&g_playersLock);
	if (FindPlayerSlot(p_id) != -1) {
		LeaveCriticalSection(&g_playersLock);
		LeaveCriticalSection(&g_settingsLock);
		return;
	}

	if (!AddPlayer(p_name, p_id)) {
		LeaveCriticalSection(&g_playersLock);
		LeaveCriticalSection(&g_settingsLock);
		return;
	}

	index = FindPlayerSlot(p_id);
	GetPlayer(p_id, &player);
	FUN_100057fa(player, index);

	if (g_unk0x1001ca90.m_isHost) {
		g_unk0x1001ca90.m_settings.m_unk0x02 = 0;
		g_unk0x1001ca90.m_settings.m_unk0x03 = 0;
	}

	LeaveCriticalSection(&g_playersLock);
	LeaveCriticalSection(&g_settingsLock);

	sprintf(text, "*** %s has joined the game", p_name);
	PostMessage(g_unk0x10023160, 0x419, 0, (LPARAM) _mbsdup((unsigned char*) text));
	if (g_unk0x10023160) {
		PostMessage(g_unk0x10023160, 0x416, 0, 0);
	}
}

// A player left the session: removes them from the player table and announces it in the chat.
// FUNCTION: NETMECHW 0x1000b54e
void PlayerLeft(DPID p_id)
{
	MechChar text[80];
	MechS32 index;
	NetPlayer player;

	EnterCriticalSection(&g_settingsLock);
	EnterCriticalSection(&g_playersLock);
	index = FindPlayerSlot(p_id);
	if (index == -1) {
		LeaveCriticalSection(&g_playersLock);
		LeaveCriticalSection(&g_settingsLock);
		return;
	}

	GetPlayerInSlot(index, &player);
	RemovePlayer(p_id);
	FUN_10005923(index);
	g_unk0x1001ca90.m_settings.m_unk0x02 = 0;
	g_unk0x1001ca90.m_settings.m_unk0x03 = 0;

	if (g_unk0x1001ca90.m_isHost && CountTeamPlayers(player.m_team) == 0 && GetPlayerCount() > 1) {
		g_unk0x1001ca90.m_settings.m_unk0x01 ^= 1 << (GetPlayerCount() - 1);
		SetPlayerTeams(g_unk0x1001ca90.m_settings.m_unk0x01);
	}

	LeaveCriticalSection(&g_playersLock);
	LeaveCriticalSection(&g_settingsLock);

	sprintf(text, "*** %s has left the game", player.m_name);
	PostMessage(g_unk0x10023160, 0x419, 0, (LPARAM) _mbsdup((unsigned char*) text));
	if (g_unk0x10023160) {
		PostMessage(g_unk0x10023160, 0x416, 0, 0);
	}
}

// A chat message ("CP").
// FUNCTION: NETMECHW 0x1000b6a6
void ReceiveChat(DPID p_from, void* p_data)
{
	g_chatLog.AddLine(p_from, ((ChatLog::Message*) p_data)->m_text);
}

// New settings from the host ("ST"), or from the local host itself (ApplySettingsChange).
// FUNCTION: NETMECHW 0x1000b6cb
void ApplySettings(void* p_settings)
{
	MechS32 ready;
	MechS32 i;

	ready = TRUE;
	FUN_10005e36();

	if (g_skipNextSettings) {
		g_skipNextSettings = 0;
		return;
	}

	EnterCriticalSection(&g_settingsLock);
	g_unk0x1001ca90.m_settings = *(CopperField0x4d*) p_settings;
	EnterCriticalSection(&g_playersLock);

	for (i = 0; i < GetPlayerCount(); i++) {
		if (FindPlayerSlot(g_unk0x1001ca90.m_playerId) != i &&
			!_strnicmp(g_unk0x1001ca90.m_settings.m_mechs[i] + 5, "PLR", 3) &&
			RequestPlayerMech(i, g_unk0x1001ca90.m_settings.m_mechs[i])) {
			ready = FALSE;
		}
	}

	if (g_unk0x1001ca90.m_settings.m_unk0x01 != g_appliedTeams || GetPlayerCount() != g_appliedPlayerCount) {
		SetPlayerTeams(g_unk0x1001ca90.m_settings.m_unk0x01);
	}

	g_appliedTeams = g_unk0x1001ca90.m_settings.m_unk0x01;
	g_appliedPlayerCount = GetPlayerCount();

	if (_strnicmp(
			g_unk0x1001ca90.m_mechFile,
			g_unk0x1001ca90.m_settings.m_mechs[FindPlayerSlot(g_unk0x1001ca90.m_playerId)],
			8
		)) {
		if (!g_unk0x1001ca90.m_isHost) {
			SendSettingsChange(SettingsMessage::c_typeMech, g_unk0x1001ca90.m_mechFile, 8, TRUE);
			SkipNextSettings();
		}

		strncpy(
			g_unk0x1001ca90.m_settings.m_mechs[FindPlayerSlot(g_unk0x1001ca90.m_playerId)],
			g_unk0x1001ca90.m_mechFile,
			8
		);
		ready = FALSE;
	}

	if ((1 << GetPlayerCount()) - 1 == g_unk0x1001ca90.m_settings.m_unk0x02) {
		if (!g_previousFocus) {
			g_previousFocus = SetFocus(g_unk0x10023110);
			SetCapture(g_unk0x10023110);
		}

		if (g_unk0x1001ca90.m_isHost) {
			FUN_10005a9a();
		}

		if (ready) {
			if (!g_unk0x1001ca90.m_isHost) {
				SendSettingsChange(SettingsMessage::c_typeAccept, NULL, 0, FALSE);
			}
			else {
				i = FindPlayerSlot(g_unk0x1001ca90.m_playerId);
				g_unk0x1001ca90.m_settings.m_unk0x03 |= 1 << i;
			}
		}
	}
	else {
		if (g_previousFocus) {
			SetFocus(g_previousFocus);
			ReleaseCapture();
			g_previousFocus = NULL;
		}

		if (g_unk0x1001ca90.m_isHost) {
			FUN_10005a55();
		}
	}

	if (!g_unk0x1001ca90.m_isHost && (1 << GetPlayerCount()) - 1 == g_unk0x1001ca90.m_settings.m_unk0x03) {
		SendSettingsChange(SettingsMessage::c_typeLaunch, NULL, 0, FALSE);
		g_unk0x1001ca90.m_unk0x158 = 1;
		FUN_100042ab();
	}
	else if ((1 << GetPlayerCount()) - 1 == g_unk0x1001ca90.m_settings.m_unk0x02 && GetPlayerCount() == 1) {
		g_unk0x1001ca90.m_unk0x158 = 1;
		FUN_100042ab();
	}

	LeaveCriticalSection(&g_playersLock);
	LeaveCriticalSection(&g_settingsLock);

	if (g_unk0x10023160) {
		PostMessage(g_unk0x10023160, 0x416, 0, 0);
	}
}

// A player asks for the local player's mech ("MQ"): sends it back to them as "MI", if it is a
// player mech (MEK\<xxx><slot>PLR.MEK).
// FUNCTION: NETMECHW 0x1000ba4d
void SendPlayerMech(DPID p_to)
{
	DWORD read;
	MechChar path[276];
	HANDLE file;
	MechU8 mech[0x2c2];
	MechU8 buffer[0x200];
	NetMessage* message;
	MechChar* data;

	if (strncmp(g_unk0x1001ca90.m_mechFile + 5, "PLR", 3)) {
		return;
	}

	message = (NetMessage*) buffer;
	message->m_tag = NetMessage::c_tagMI;
	data = (MechChar*) message->m_data;

	EnterCriticalSection(&g_settingsLock);
	sprintf(path, "MEK\\%3.3s%02dPLR.MEK", g_unk0x1001ca90.m_mechFile, FindPlayerSlot(g_unk0x1001ca90.m_playerId));

	file = CreateFile(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE) {
		LeaveCriticalSection(&g_settingsLock);
		return;
	}

	strncpy(data, g_unk0x1001ca90.m_mechFile, 9);
	LeaveCriticalSection(&g_settingsLock);

	ReadFile(file, mech, sizeof(mech), &read, NULL);
	CloseHandle(file);
	FUN_100083e3(mech, (PackedMech*) (data + 9));

	g_unk0x1001ca90.m_directPlay->Send(g_unk0x1001ca90.m_playerId, p_to, DPSEND_GUARANTEE, buffer, 0x1cc);
}

// A player's mech ("MI", the answer to RequestPlayerMech's "MQ"): writes it to the player's mech copy,
// MEK\<xxx><slot>PLR.MEK, replacing their earlier copies.
// FUNCTION: NETMECHW 0x1000bbb0
void ReceivePlayerMech(DPID p_from, MechChar* p_data)
{
	MechS32 copy;
	WIN32_FIND_DATA findData;
	HANDLE find;
	DWORD written;
	MechChar path[276];
	HANDLE file;
	MechS32 index;
	MechS32 size;
	MechU8 mech[0x2c4];
	MechS32 more;

	find = FindFirstFile("MEK", &findData);
	if (find == INVALID_HANDLE_VALUE) {
		CreateDirectory("MEK", NULL);
	}
	else {
		FindClose(find);
	}

	EnterCriticalSection(&g_playersLock);
	index = FindPlayerSlot(p_from);

	sprintf(path, "MEK\\???%02dPLR.MEK", index);
	find = FindFirstFile(path, &findData);
	more = TRUE;
	while (more) {
		sprintf(path, "MEK\\%s", findData.cFileName);
		remove(path);
		more = FindNextFile(find, &findData);
	}

	FindClose(find);
	FUN_100086b1((PackedMech*) (p_data + 9), mech, &size);
	sprintf(path, "MEK\\%3.3s%02dPLR.MEK", p_data, index);

	file = CreateFile(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (!file) {
		return;
	}

	WriteFile(file, mech, size, &written, NULL);
	CloseHandle(file);
	sscanf(p_data, "%*c%*c%*c%dPLR", &copy);
	g_unk0x1001ce18[index] = copy;
	LeaveCriticalSection(&g_playersLock);
}

// A settings change ("SD"): the host applies it to a copy of the settings and sends the result
// to everyone through ApplySettings.
// FUNCTION: NETMECHW 0x1000bd99
void ApplySettingsChange(DPID p_from, SettingsMessage* p_message)
{
	MechS32 index;
	CopperField0x4d settings;

	EnterCriticalSection(&g_settingsLock);
	settings = g_unk0x1001ca90.m_settings;
	LeaveCriticalSection(&g_settingsLock);

	switch (p_message->m_type) {
	case SettingsMessage::c_typeTeam:
		EnterCriticalSection(&g_playersLock);
		index = FindPlayerSlot(p_from);
		if (CountTeamPlayers((settings.m_unk0x01 & (1 << index)) != 0) == 1) {
			LeaveCriticalSection(&g_playersLock);
			break;
		}

		settings.m_unk0x01 ^= 1 << index;
		LeaveCriticalSection(&g_playersLock);
		if (!(p_message->m_flag & 1)) {
			settings.m_unk0x02 = 0;
		}
		break;
	case SettingsMessage::c_typeReady:
		EnterCriticalSection(&g_playersLock);
		index = FindPlayerSlot(p_from);
		settings.m_unk0x02 = (settings.m_unk0x02 & ~(1 << index)) | (p_message->m_data.m_value << index);
		LeaveCriticalSection(&g_playersLock);
		break;
	case SettingsMessage::c_typeAccept:
		EnterCriticalSection(&g_playersLock);
		index = FindPlayerSlot(p_from);
		settings.m_unk0x03 |= 1 << index;
		LeaveCriticalSection(&g_playersLock);
		break;
	case SettingsMessage::c_typeMech:
		EnterCriticalSection(&g_playersLock);
		index = FindPlayerSlot(p_from);
		strncpy(settings.m_mechs[index], p_message->m_data.m_text, 8);
		if (!(p_message->m_flag & 1)) {
			settings.m_unk0x02 &= ~(1 << index);
		}
		LeaveCriticalSection(&g_playersLock);
		break;
	case 5:
		strncpy(settings.m_unk0x44, p_message->m_data.m_text, 4);
		if (!(p_message->m_flag & 1)) {
			settings.m_unk0x02 = 0;
		}
		break;
	case 6:
		settings.m_options.m_byte =
			(~p_message->m_data.m_bytes[1] & settings.m_options.m_byte) | p_message->m_data.m_bytes[0];
		if (!(p_message->m_flag & 1)) {
			settings.m_unk0x02 = 0;
		}
		break;
	case 7:
		if (!(p_message->m_flag & 1)) {
			settings.m_unk0x02 = 0;
		}
		break;
	case SettingsMessage::c_typeLaunch:
		g_unk0x1001ca90.m_unk0x154++;
		if (GetPlayerCount() - 1 == g_unk0x1001ca90.m_unk0x154) {
			g_unk0x1001ca90.m_unk0x158 = 1;
			FUN_100042ab();
		}
		return;
	}

	if ((1 << GetPlayerCount()) - 1 != settings.m_unk0x02) {
		settings.m_unk0x03 = 0;
	}

	ApplySettings(&settings);
}

// FUNCTION: NETMECHW 0x1000c072
void SkipNextSettings()
{
	g_skipNextSettings = 1;
}

// Sends a settings change to the host, or applies it directly on the host.
// FUNCTION: NETMECHW 0x1000c08c
void SendSettingsChange(MechU32 p_type, void* p_data, MechU32 p_size, MechU8 p_flag)
{
	MechU8 buffer[0x200];
	NetMessage* message;
	SettingsMessage* change;

	message = (NetMessage*) buffer;
	message->m_tag = NetMessage::c_tagSD;
	change = (SettingsMessage*) message->m_data;
	change->m_type = p_type;
	change->m_flag = p_flag;
	memcpy(&change->m_data, p_data, p_size);

	if (g_unk0x1001ca90.m_isHost) {
		ApplySettingsChange(g_unk0x1001ca90.m_playerId, change);
	}
	else {
		while (g_unk0x1001ca90.m_directPlay
				   ->Send(g_unk0x1001ca90.m_playerId, g_unk0x1001ca90.m_hostId, DPSEND_GUARANTEE, buffer, 0xf) ==
			   DPERR_BUSY) {
		}
	}
}

// Asks the player in slot p_index for their mech ("MQ") if the copy named p_name isn't the one
// the lobby has; returns whether it asked.
// FUNCTION: NETMECHW 0x1000c142
MechS32 RequestPlayerMech(MechS32 p_index, MechChar* p_name)
{
	MechS32 copy;
	MechChar name[12];
	NetPlayer player;
	MechU8 buffer[0x200];
	NetMessage* message;

	strncpy(name, p_name, 8);
	name[8] = '\0';
	sscanf(name, "%*c%*c%*c%dPLR", &copy);

	if (g_unk0x1001ce18[p_index] == copy) {
		return FALSE;
	}

	GetPlayerInSlot(p_index, &player);
	message = (NetMessage*) buffer;
	message->m_tag = NetMessage::c_tagMQ;
	g_unk0x1001ca90.m_directPlay
		->Send(g_unk0x1001ca90.m_playerId, player.m_id, DPSEND_GUARANTEE, message, sizeof(message->m_tag));
	return TRUE;
}
