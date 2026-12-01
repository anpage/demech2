#include "cdaudio.h"

#include "audio.h"
#include "gamecd.h"
#include "simmain.h"
#include "types.h"

#include <conio.h>
#include <mmsystem.h>
#include <stdlib.h>
#include <windows.h>

// GLOBAL: MW2 0x100aa278
// GLOBAL: MW2GBL 0x100b59b8
// GLOBAL: MW2PREMERCS 0x100b42f0
// GLOBAL: MW2MATROX 0x100a20d0
// GLOBAL: MW23DFX 0x1024eb08
// GLOBAL: MW2ATI 0x10182e18
// GLOBAL: MW2S3 0x100732d8
// GLOBAL: MW2POWERVR 0x101ade80
MCIDEVICEID g_cdAudioDevice = (MCIDEVICEID) -1;

// GLOBAL: MW2 0x100aa27c
// GLOBAL: MW2GBL 0x100b59bc
// GLOBAL: MW2PREMERCS 0x100b42f4
// GLOBAL: MW2MATROX 0x100a20d4
// GLOBAL: MW23DFX 0x1024eb0c
// GLOBAL: MW2ATI 0x10182e1c
// GLOBAL: MW2S3 0x100732dc
// GLOBAL: MW2POWERVR 0x101ade84
MechS32 g_cdAudioAuxDevice = -1;

// GLOBAL: MW2 0x100aa280
// GLOBAL: MW2GBL 0x100b59c0
// GLOBAL: MW2PREMERCS 0x100b42f8
// GLOBAL: MW2MATROX 0x100a20d8
// GLOBAL: MW23DFX 0x1024eb10
// GLOBAL: MW2ATI 0x10182e20
// GLOBAL: MW2S3 0x100732e0
// GLOBAL: MW2POWERVR 0x101ade88
CdAudioTracks g_cdAudioTracks = {0, 0, NULL};

// GLOBAL: MW2 0x100aa28c
// GLOBAL: MW2GBL 0x100b59cc
// GLOBAL: MW2PREMERCS 0x100b4304
// GLOBAL: MW2MATROX 0x100a20e4
// GLOBAL: MW23DFX 0x1024eb1c
// GLOBAL: MW2ATI 0x10182e2c
// GLOBAL: MW2S3 0x100732ec
// GLOBAL: MW2POWERVR 0x101ade94
MechS32 g_cdAudioInitialized = 0;

// GLOBAL: MW2 0x100beca8
// GLOBAL: MW2GBL 0x100bb548
// GLOBAL: MW2PREMERCS 0x100cb550
// GLOBAL: MW2MATROX 0x100c1c4c
// GLOBAL: MW23DFX 0x1007c88c
// GLOBAL: MW2ATI 0x1007188c
// GLOBAL: MW2S3 0x1007d828
// GLOBAL: MW2POWERVR 0x1006f8d4
static undefined4 g_unk0x100beca8;

// GLOBAL: MW2 0x100becac
// GLOBAL: MW2GBL 0x100bb54c
// GLOBAL: MW2PREMERCS 0x100cb554
// GLOBAL: MW2MATROX 0x100c1c48
// GLOBAL: MW23DFX 0x1007c888
// GLOBAL: MW2ATI 0x10071888
// GLOBAL: MW2S3 0x1007d82c
// GLOBAL: MW2POWERVR 0x1006f8d0
static undefined4 g_unk0x100becac;

// GLOBAL: MW2 0x100becb0
// GLOBAL: MW2GBL 0x100bb550
// GLOBAL: MW2PREMERCS 0x100cb558
// GLOBAL: MW2MATROX 0x100c1c38
// GLOBAL: MW23DFX 0x1007c878
// GLOBAL: MW2ATI 0x10071878
// GLOBAL: MW2S3 0x1007d830
// GLOBAL: MW2POWERVR 0x1006f8c0
static CdAudioPosition g_pausedCdAudioPosition;

// GLOBAL: MW2 0x100becc0
// GLOBAL: MW2GBL 0x100bb560
// GLOBAL: MW2PREMERCS 0x100cb568
// GLOBAL: MW2MATROX 0x100c1c30
// GLOBAL: MW23DFX 0x1007c870
// GLOBAL: MW2ATI 0x10071870
// GLOBAL: MW2S3 0x1007d840
// GLOBAL: MW2POWERVR 0x1006f8b8
static MechS32 g_cdStatus;

// Picks the auxiliary audio device the CD volume goes through: the CD audio output, or failing
// that the first auxiliary input.
// FUNCTION: MW2 0x1005a7a0
// FUNCTION: MW2GBL 0x1006c4f0
// FUNCTION: MW2PREMERCS 0x10064880
// FUNCTION: MW2MATROX 0x100025b0
// FUNCTION: MW23DFX 0x10030600
// FUNCTION: MW2ATI 0x1002f660
// FUNCTION: MW2S3 0x10036820
// FUNCTION: MW2POWERVR 0x1002a0e0
MechS32 GetCdAudioAuxDevice(void)
{
	MechS32 numDevs;
	MechS32 device;
	MechS32 i;
	AUXCAPS caps;
	BOOL found;

	found = FALSE;
	device = -1;
	numDevs = auxGetNumDevs();
	if (numDevs > 0) {
		for (i = 0; i < numDevs && !found; i++) {
			if (auxGetDevCaps(i, &caps, sizeof(caps))) {
				return -1;
			}

			if (caps.wTechnology == AUXCAPS_CDAUDIO) {
				found = TRUE;
				device = i;
			}
		}

		if (!found) {
			for (i = 0; i < numDevs && !found; i++) {
				if (auxGetDevCaps(i, &caps, sizeof(caps))) {
					return -1;
				}

				if (caps.wTechnology == AUXCAPS_AUXIN) {
					found = TRUE;
					device = i;
				}
			}
		}
	}

	return device;
}

// Opens the CD audio device of the drive holding the game disc, in TMSF time format.
// FUNCTION: MW2 0x1005a8b5
// FUNCTION: MW2GBL 0x1006c605
// FUNCTION: MW2PREMERCS 0x10064995
// FUNCTION: MW2MATROX 0x100026c5
// FUNCTION: MW23DFX 0x100306b0
// FUNCTION: MW2ATI 0x1002f710
// FUNCTION: MW2S3 0x100368d0
// FUNCTION: MW2POWERVR 0x1002a190
MechS32 InitCdAudio(void)
{
	MechS32 cdNumber;
	MCI_SET_PARMS setParms;
	MCIERROR error;
	DWORD quantity;
	MCI_SYSINFO_PARMS sysinfoParms;
	MCI_OPEN_PARMS openParms;
	char name[32];

	cdNumber = GetGameCdNumber();
	if (cdNumber == 0) {
		return 1;
	}

	sysinfoParms.wDeviceType = MCI_DEVTYPE_CD_AUDIO;
	sysinfoParms.lpstrReturn = (LPSTR) &quantity;
	sysinfoParms.dwRetSize = sizeof(quantity);
	error = mciSendCommand(0, MCI_SYSINFO, MCI_SYSINFO_QUANTITY, (DWORD) &sysinfoParms);
	if (error) {
		return 1;
	}

	if ((MechS32) quantity < cdNumber) {
		return 1;
	}

	sysinfoParms.dwNumber = cdNumber;
	sysinfoParms.lpstrReturn = name;
	sysinfoParms.dwRetSize = sizeof(name);
	error = mciSendCommand(0, MCI_SYSINFO, MCI_SYSINFO_NAME, (DWORD) &sysinfoParms);
	if (error) {
		mciGetErrorString(error, name, sizeof(name));
		return 1;
	}

	openParms.lpstrDeviceType = name;
	error = mciSendCommand(0, MCI_OPEN, MCI_OPEN_TYPE, (DWORD) &openParms);
	if (error) {
		return 1;
	}

	g_cdAudioDevice = openParms.wDeviceID;
	setParms.dwTimeFormat = MCI_FORMAT_TMSF;
	if (mciSendCommand(g_cdAudioDevice, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD) &setParms)) {
		CloseCdAudio();
		return 1;
	}

	g_cdAudioAuxDevice = GetCdAudioAuxDevice();
	return 0;
}

// FUNCTION: MW2 0x1005aa0a
// FUNCTION: MW2GBL 0x1006c75a
// FUNCTION: MW2PREMERCS 0x10064aea
// FUNCTION: MW2MATROX 0x1000281a
// FUNCTION: MW23DFX 0x100307e0
// FUNCTION: MW2ATI 0x1002f840
// FUNCTION: MW2S3 0x10036a00
// FUNCTION: MW2POWERVR 0x1002a2c0
MechS32 CloseCdAudio(void)
{
	MCI_GENERIC_PARMS parms;

	mciSendCommand(g_cdAudioDevice, MCI_CLOSE, 0, (DWORD) &parms);
	g_cdAudioDevice = (MCIDEVICEID) -1;
	return 0;
}

// FUNCTION: MW2 0x1005aa40
// FUNCTION: MW2GBL 0x1006c790
// FUNCTION: MW2PREMERCS 0x10064b20
// FUNCTION: MW2MATROX 0x10002850
// FUNCTION: MW23DFX 0x10030810
// FUNCTION: MW2ATI 0x1002f870
// FUNCTION: MW2S3 0x10036a30
// FUNCTION: MW2POWERVR 0x1002a2f0
void PauseCdAudio(void)
{
	MCI_GENERIC_PARMS parms;

	mciSendCommand(g_cdAudioDevice, MCI_PAUSE, 0, (DWORD) &parms);
	return;
}

// FUNCTION: MW2 0x1005aa6a
// FUNCTION: MW2GBL 0x1006c7ba
// FUNCTION: MW2PREMERCS 0x10064b4a
// FUNCTION: MW2MATROX 0x1000287a
// FUNCTION: MW23DFX 0x10030840
// FUNCTION: MW2ATI 0x1002f8a0
// FUNCTION: MW2S3 0x10036a60
// FUNCTION: MW2POWERVR 0x1002a320
void ResumeCdAudio(void)
{
	MCI_GENERIC_PARMS parms;

	mciSendCommand(g_cdAudioDevice, MCI_RESUME, 0, (DWORD) &parms);
	return;
}

// FUNCTION: MW2 0x1005aa94
// FUNCTION: MW2GBL 0x1006c7e4
// FUNCTION: MW2PREMERCS 0x10064b74
// FUNCTION: MW2MATROX 0x100028a4
// FUNCTION: MW23DFX 0x10030870
// FUNCTION: MW2ATI 0x1002f8d0
// FUNCTION: MW2S3 0x10036a90
// FUNCTION: MW2POWERVR 0x1002a350
void StopCdAudio(void)
{
	MCI_GENERIC_PARMS parms;

	mciSendCommand(g_cdAudioDevice, MCI_STOP, 0, (DWORD) &parms);
	return;
}

// Plays from p_from, up to p_to unless it is 0 (TMSF positions).
// FUNCTION: MW2 0x1005aabe
// FUNCTION: MW2GBL 0x1006c80e
// FUNCTION: MW2PREMERCS 0x10064b9e
// FUNCTION: MW2MATROX 0x100028ce
// FUNCTION: MW23DFX 0x100308a0
// FUNCTION: MW2ATI 0x1002f900
// FUNCTION: MW2S3 0x10036ac0
// FUNCTION: MW2POWERVR 0x1002a380
void PlayCdAudio(MechU32 p_from, MechU32 p_to)
{
	MCI_PLAY_PARMS parms;
	DWORD flags;

	flags = MCI_FROM;
	parms.dwFrom = p_from;
	if (p_to) {
		flags |= MCI_TO;
		parms.dwTo = p_to;
	}

	mciSendCommand(g_cdAudioDevice, MCI_PLAY, flags, (DWORD) &parms);
	return;
}

// FUNCTION: MW2 0x1005ab0b
// FUNCTION: MW2GBL 0x1006c85b
// FUNCTION: MW2PREMERCS 0x10064beb
// FUNCTION: MW2MATROX 0x1000291b
// FUNCTION: MW23DFX 0x100308e0
// FUNCTION: MW2ATI 0x1002f940
// FUNCTION: MW2S3 0x10036b00
// FUNCTION: MW2POWERVR 0x1002a3c0
MechS32 StartCdAudio(void)
{
	g_unk0x100beca8 = 0;
	g_unk0x100becac = 0;
	if (InitCdAudio()) {
		return 0;
	}

	g_cdAudioInitialized = 1;
	g_cdStatus = GetCdStatus();
	switch (g_cdStatus) {
	case c_cdStatusOpen:
		g_cdAudioInitialized = 0;
		return 0;
		break;
	case c_cdStatusStopped:
		GetCdAudioTracks(&g_cdAudioTracks);
		break;
	case c_cdStatusPlaying:
		GetCdAudioTracks(&g_cdAudioTracks);
		break;
	case c_cdStatusPaused:
		GetCdAudioTracks(&g_cdAudioTracks);
		GetCdAudioPosition(&g_pausedCdAudioPosition);
		break;
	}

	SetCdAudioVolume(g_soundConfig.m_midiVolume);
	return 1;
}

// FUNCTION: MW2 0x1005abff
// FUNCTION: MW2GBL 0x1006c94f
// FUNCTION: MW2PREMERCS 0x10064cdf
// FUNCTION: MW2MATROX 0x10002a0f
// FUNCTION: MW23DFX 0x10030980
// FUNCTION: MW2ATI 0x1002f9e0
// FUNCTION: MW2S3 0x10036ba0
// FUNCTION: MW2POWERVR 0x1002a460
void DeInitCdAudio(void)
{
	if (g_cdAudioInitialized) {
		FreeCdAudioTracks(&g_cdAudioTracks);
		CloseCdAudio();
		g_cdAudioInitialized = 0;
	}
}

// FUNCTION: MW2 0x1005ac33
// FUNCTION: MW2GBL 0x1006c983
// FUNCTION: MW2PREMERCS 0x10064d13
// FUNCTION: MW2MATROX 0x10002a43
// FUNCTION: MW23DFX 0x100309b0
// FUNCTION: MW2ATI 0x1002fa10
// FUNCTION: MW2S3 0x10036bd0
// FUNCTION: MW2POWERVR 0x1002a490
MechS32 GetCdStatus(void)
{
	MCI_STATUS_PARMS parms;

	if (g_cdAudioInitialized) {
		parms.dwItem = MCI_STATUS_MODE;
		if (mciSendCommand(g_cdAudioDevice, MCI_STATUS, MCI_STATUS_ITEM, (DWORD) &parms)) {
			DeInitCdAudio();
			return c_cdStatusError;
		}

		switch (parms.dwReturn) {
		case MCI_MODE_PAUSE:
			return c_cdStatusPaused;
		case MCI_MODE_PLAY:
			return c_cdStatusPlaying;
		case MCI_MODE_STOP:
			return c_cdStatusStopped;
		case MCI_MODE_OPEN:
			return c_cdStatusOpen;
		default:
			return c_cdStatusError;
		}
	}
	else {
		return c_cdStatusError;
	}
}

// FUNCTION: MW2 0x1005ad0a
// FUNCTION: MW2GBL 0x1006ca5a
// FUNCTION: MW2PREMERCS 0x10064dea
// FUNCTION: MW2MATROX 0x10002b1a
// FUNCTION: MW23DFX 0x10030a60
// FUNCTION: MW2ATI 0x1002fac0
// FUNCTION: MW2S3 0x10036c80
// FUNCTION: MW2POWERVR 0x1002a540
MechS32 RefreshCdStatus(void)
{
	return g_cdStatus = GetCdStatus();
}

// FUNCTION: MW2 0x1005ad29
// FUNCTION: MW2GBL 0x1006ca79
// FUNCTION: MW2PREMERCS 0x10064e09
// FUNCTION: MW2MATROX 0x10002b39
// FUNCTION: MW23DFX 0x10030a70
void OpenCdDoor(void)
{
	MCI_SET_PARMS parms;

	if (mciSendCommand(g_cdAudioDevice, MCI_SET, MCI_SET_DOOR_OPEN, (DWORD) &parms)) {
		DeInitCdAudio();
	}
}

// FUNCTION: MW2 0x1005ad5e
// FUNCTION: MW2GBL 0x1006caae
// FUNCTION: MW2PREMERCS 0x10064e3e
// FUNCTION: MW2MATROX 0x10002b6e
// FUNCTION: MW23DFX 0x10030aa0
// FUNCTION: MW2ATI 0x1002fad0
// FUNCTION: MW2S3 0x10036c90
// FUNCTION: MW2POWERVR 0x1002a550
void CdAudioTogglePaused(void)
{
	if (g_cdAudioInitialized) {
		switch (GetCdStatus()) {
		case c_cdStatusOpen:
			break;
		case c_cdStatusStopped:
			PlayCdAudio(g_cdAudioTracks.m_trackPositions[0], 0);
			break;
		case c_cdStatusPlaying:
			UpdateCdAudioPosition(&g_pausedCdAudioPosition);
			PauseCdAudio();
			break;
		case c_cdStatusPaused:
			ResumeCdAudio();
			break;
		}
	}
}

// FUNCTION: MW2 0x1005adef
// FUNCTION: MW2GBL 0x1006cb3f
// FUNCTION: MW2PREMERCS 0x10064ecf
// FUNCTION: MW2MATROX 0x10002bff
// FUNCTION: MW23DFX 0x10030af0
void ContinueCdAudio(void)
{
	if (g_cdAudioInitialized) {
		switch (GetCdStatus()) {
		case c_cdStatusOpen:
			break;
		case c_cdStatusStopped:
			PlayCdAudio(g_cdAudioTracks.m_trackPositions[0], 0);
			break;
		case c_cdStatusPlaying:
			UpdateCdAudioPosition(&g_pausedCdAudioPosition);
			break;
		case c_cdStatusPaused:
			ResumeCdAudio();
			break;
		}
	}
}

// Stops the disc, retrying until the drive reports it stopped.
// FUNCTION: MW2 0x1005ae7b
// FUNCTION: MW2GBL 0x1006cbcb
// FUNCTION: MW2PREMERCS 0x10064f5b
// FUNCTION: MW2MATROX 0x10002c8b
// FUNCTION: MW23DFX 0x10030b30
// FUNCTION: MW2ATI 0x1002fb20
// FUNCTION: MW2S3 0x10036ce0
// FUNCTION: MW2POWERVR 0x1002a5a0
void StopCdAudioAndWait(void)
{
	MechS32 status;

	if (g_cdAudioInitialized) {
		status = c_cdStatusError;
		while (status != c_cdStatusStopped) {
			StopCdAudio();
			status = GetCdStatus();
		}
	}
}

// FUNCTION: MW2 0x1005aeb9
// FUNCTION: MW2GBL 0x1006cc09
// FUNCTION: MW2PREMERCS 0x10064f99
// FUNCTION: MW2MATROX 0x10002cc9
// FUNCTION: MW23DFX 0x10030b50
void PreviousCdTrack(void)
{
	if (g_cdAudioInitialized) {
		SkipCdTracks(&g_cdAudioTracks, -1);
	}
}

// FUNCTION: MW2 0x1005aee0
// FUNCTION: MW2GBL 0x1006cc30
// FUNCTION: MW2PREMERCS 0x10064fc0
// FUNCTION: MW2MATROX 0x10002cf0
// FUNCTION: MW23DFX 0x10030b70
void NextCdTrack(void)
{
	if (g_cdAudioInitialized) {
		SkipCdTracks(&g_cdAudioTracks, 1);
	}
}

// FUNCTION: MW2 0x1005af07
// FUNCTION: MW2GBL 0x1006cc57
// FUNCTION: MW2PREMERCS 0x10064fe7
// FUNCTION: MW2MATROX 0x10002d17
// FUNCTION: MW23DFX 0x10030b90
// FUNCTION: MW2ATI 0x1002fb40
// FUNCTION: MW2S3 0x10036d00
// FUNCTION: MW2POWERVR 0x1002a5c0
void UpdateCdAudioPosition(CdAudioPosition* p_position)
{
	if (g_cdAudioInitialized) {
		switch (GetCdStatus()) {
		case c_cdStatusOpen:
		case c_cdStatusStopped:
			p_position->m_track = 0;
			p_position->m_minute = 0;
			p_position->m_second = 0;
			p_position->m_frame = 0;
			break;
		case c_cdStatusPlaying:
			GetCdAudioPosition(p_position);
			break;
		case c_cdStatusPaused:
			*p_position = g_pausedCdAudioPosition;
			break;
		}
	}
}

// FUNCTION: MW2 0x1005afbb
// FUNCTION: MW2GBL 0x1006cd0b
// FUNCTION: MW2PREMERCS 0x1006509b
// FUNCTION: MW2MATROX 0x10002dcb
// FUNCTION: MW23DFX 0x10030c00
undefined4 FUN_1005afbb(void)
{
	return g_unk0x100becac;
}

// FUNCTION: MW2 0x1005afd0
// FUNCTION: MW2GBL 0x1006cd20
// FUNCTION: MW2PREMERCS 0x100650b0
// FUNCTION: MW2MATROX 0x10002de0
// FUNCTION: MW23DFX 0x10030c10
void FUN_1005afd0(undefined4 p_unk0x00)
{
	g_unk0x100becac = p_unk0x00;
}

// FUNCTION: MW2 0x1005afe3
// FUNCTION: MW2GBL 0x1006cd33
// FUNCTION: MW2PREMERCS 0x100650c3
// FUNCTION: MW2MATROX 0x10002df3
// FUNCTION: MW23DFX 0x10030c20
undefined4 FUN_1005afe3(void)
{
	return g_unk0x100beca8;
}

// FUNCTION: MW2 0x1005aff8
// FUNCTION: MW2GBL 0x1006cd48
// FUNCTION: MW2PREMERCS 0x100650d8
// FUNCTION: MW2MATROX 0x10002e08
// FUNCTION: MW23DFX 0x10030c30
void FUN_1005aff8(undefined4 p_unk0x00)
{
	g_unk0x100beca8 = p_unk0x00;
}

// Tracks the drive's state: frees the table of contents when the tray opens, and rereads it when
// a disc goes in (beeping on each failed attempt, and exiting after three). Returns whether the
// state changed.
// FUNCTION: MW2 0x1005b00b
// FUNCTION: MW2GBL 0x1006cd5b
// FUNCTION: MW2PREMERCS 0x100650eb
// FUNCTION: MW2MATROX 0x10002e1b
// FUNCTION: MW23DFX 0x10030c40
// FUNCTION: MW2ATI 0x1002fbb0
// FUNCTION: MW2S3 0x10036d70
// FUNCTION: MW2POWERVR 0x1002a630
MechS32 PollCdDrive(void)
{
	MechS32 status;
	MechS32 i;

	if (g_cdAudioInitialized && (status = GetCdStatus()) != g_cdStatus) {
		switch (status) {
		case c_cdStatusOpen:
			FreeCdAudioTracks(&g_cdAudioTracks);
			break;
		case c_cdStatusStopped:
			if (g_cdStatus == c_cdStatusOpen) {
				for (i = 0; i < 3 && GetCdAudioTracks(&g_cdAudioTracks); i++) {
					_putch(7);
				}

				if (i == 3) {
					exit(0);
				}
			}
			break;
		case c_cdStatusPlaying:
			break;
		case c_cdStatusPaused:
			break;
		}

		g_cdStatus = status;
		return 1;
	}

	return 0;
}

// Skips p_step tracks from the current one.
// FUNCTION: MW2 0x1005b10b
// FUNCTION: MW2GBL 0x1006ce5b
// FUNCTION: MW2PREMERCS 0x100651eb
// FUNCTION: MW2MATROX 0x10002f1b
// FUNCTION: MW23DFX 0x10030cc0
void SkipCdTracks(CdAudioTracks* p_tracks, MechS32 p_step)
{
	MechS32 status;
	MechS32 track;
	CdAudioPosition position;

	if (g_cdAudioInitialized) {
		status = GetCdStatus();
		switch (status) {
		case c_cdStatusOpen:
		case c_cdStatusStopped:
			break;
		case c_cdStatusPlaying:
		case c_cdStatusPaused:
			UpdateCdAudioPosition(&position);
			track = position.m_track + p_step;
			if (track >= p_tracks->m_firstTrack && track <= p_tracks->m_numberOfTracks) {
				switch (status) {
				case c_cdStatusPlaying:
					StopCdAudio();
					PlayCdAudio(g_cdAudioTracks.m_trackPositions[track - g_cdAudioTracks.m_firstTrack], 0);
					break;
				case c_cdStatusPaused:
					PlayCdAudio(g_cdAudioTracks.m_trackPositions[track - g_cdAudioTracks.m_firstTrack], 0);
					StopCdAudio();
					g_pausedCdAudioPosition.m_track = track;
					g_pausedCdAudioPosition.m_minute = 0;
					g_pausedCdAudioPosition.m_second = 0;
					break;
				}
			}
		}
	}
}

// Plays track p_track to its end.
// FUNCTION: MW2 0x1005b22f
// FUNCTION: MW2GBL 0x1006cf7f
// FUNCTION: MW2PREMERCS 0x1006530f
// FUNCTION: MW2MATROX 0x1000303f
// FUNCTION: MW23DFX 0x10030d80
// FUNCTION: MW2ATI 0x1002fc30
// FUNCTION: MW2S3 0x10036df0
// FUNCTION: MW2POWERVR 0x1002a6b0
void PlayCdTrack(MechS32 p_track)
{
	CdAudioPosition position;
	CdAudioTracks* tracks;
	MechS32 status;

	if (g_cdAudioInitialized) {
		tracks = &g_cdAudioTracks;
		status = GetCdStatus();
		switch (status) {
		case c_cdStatusOpen:
			break;
		case c_cdStatusStopped:
		case c_cdStatusPlaying:
		case c_cdStatusPaused:
			UpdateCdAudioPosition(&position);
			if (p_track >= tracks->m_firstTrack && p_track <= tracks->m_numberOfTracks) {
				switch (status) {
				case c_cdStatusPlaying:
					StopCdAudio();
					PlayCdAudio(
						g_cdAudioTracks.m_trackPositions[p_track - g_cdAudioTracks.m_firstTrack],
						g_cdAudioTracks.m_trackPositions[p_track + 1 - g_cdAudioTracks.m_firstTrack]
					);
					break;
				case c_cdStatusPaused:
					PlayCdAudio(
						g_cdAudioTracks.m_trackPositions[p_track - g_cdAudioTracks.m_firstTrack],
						g_cdAudioTracks.m_trackPositions[p_track + 1 - g_cdAudioTracks.m_firstTrack]
					);
					g_pausedCdAudioPosition.m_track = p_track;
					g_pausedCdAudioPosition.m_minute = 0;
					g_pausedCdAudioPosition.m_second = 0;
					break;
				default:
					PlayCdAudio(
						g_cdAudioTracks.m_trackPositions[p_track - g_cdAudioTracks.m_firstTrack],
						g_cdAudioTracks.m_trackPositions[p_track + 1 - g_cdAudioTracks.m_firstTrack]
					);
					break;
				}
			}
		}
	}
}

// FUNCTION: MW2 0x1005b3a0
// FUNCTION: MW2GBL 0x1006d0f0
// FUNCTION: MW2PREMERCS 0x10065480
// FUNCTION: MW2MATROX 0x100031b0
// FUNCTION: MW23DFX 0x10030e60
void PlayNewCdAudio(MechU32 p_from, MechU32 p_to)
{
	CdAudioPosition position;
	MechS32 status;

	if (g_cdAudioInitialized) {
		status = GetCdStatus();
		switch (status) {
		case c_cdStatusOpen:
			break;
		case c_cdStatusStopped:
		case c_cdStatusPlaying:
		case c_cdStatusPaused:
			UpdateCdAudioPosition(&position);
			if (p_to > p_from) {
				switch (status) {
				case c_cdStatusPlaying:
					StopCdAudio();
					PlayCdAudio(p_from, p_to);
					break;
				case c_cdStatusPaused:
					PlayCdAudio(p_from, p_to);
					g_pausedCdAudioPosition.m_track = 0;
					g_pausedCdAudioPosition.m_minute = 0;
					g_pausedCdAudioPosition.m_second = 0;
					break;
				default:
					PlayCdAudio(p_from, p_to);
					break;
				}
			}
		}
	}
}

// Reads the disc's table of contents into p_tracks. Returns 0 on success.
// FUNCTION: MW2 0x1005b49e
// FUNCTION: MW2GBL 0x1006d1ee
// FUNCTION: MW2PREMERCS 0x1006557e
// FUNCTION: MW2MATROX 0x100032ae
// FUNCTION: MW23DFX 0x10030ee0
// FUNCTION: MW2ATI 0x1002fd10
// FUNCTION: MW2S3 0x10036ed0
// FUNCTION: MW2POWERVR 0x1002a790
MechS32 GetCdAudioTracks(CdAudioTracks* p_tracks)
{
	MechS32 count;
	MechS32 track;
	MCI_STATUS_PARMS parms;

	if (g_cdAudioInitialized == 0) {
		return 1;
	}

	parms.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
	if (mciSendCommand(g_cdAudioDevice, MCI_STATUS, MCI_STATUS_ITEM, (DWORD) &parms)) {
		DeInitCdAudio();
		return 0;
	}

	count = parms.dwReturn;
	p_tracks->m_firstTrack = 1;
	p_tracks->m_numberOfTracks = count;
	p_tracks->m_trackPositions = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, (count + 1) * 4);
	if (p_tracks->m_trackPositions == NULL) {
		g_cdAudioInitialized = 0;
		return 1;
	}

	for (track = p_tracks->m_firstTrack; track <= p_tracks->m_numberOfTracks; track++) {
		parms.dwItem = MCI_STATUS_POSITION;
		parms.dwTrack = track;
		if (mciSendCommand(g_cdAudioDevice, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK, (DWORD) &parms)) {
			DeInitCdAudio();
			return 0;
		}

		p_tracks->m_trackPositions[track - p_tracks->m_firstTrack] = parms.dwReturn;
	}

	p_tracks->m_trackPositions[track - p_tracks->m_firstTrack] = MCI_MAKE_TMSF(p_tracks->m_numberOfTracks + 1, 0, 0, 0);
	return 0;
}

// FUNCTION: MW2 0x1005b5e6
// FUNCTION: MW2GBL 0x1006d336
// FUNCTION: MW2PREMERCS 0x100656c6
// FUNCTION: MW2MATROX 0x100033f6
// FUNCTION: MW23DFX 0x10030ff0
// FUNCTION: MW2ATI 0x1002fe20
// FUNCTION: MW2S3 0x10036fe0
// FUNCTION: MW2POWERVR 0x1002a8a0
void FreeCdAudioTracks(CdAudioTracks* p_tracks)
{
	if (p_tracks->m_trackPositions) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, p_tracks->m_trackPositions);
		p_tracks->m_trackPositions = NULL;
	}
}

// FUNCTION: MW2 0x1005b61d
// FUNCTION: MW2GBL 0x1006d36d
// FUNCTION: MW2PREMERCS 0x100656fd
// FUNCTION: MW2MATROX 0x1000342d
// FUNCTION: MW23DFX 0x10031020
// FUNCTION: MW2ATI 0x1002fe50
// FUNCTION: MW2S3 0x10037010
// FUNCTION: MW2POWERVR 0x1002a8d0
void GetCdAudioPosition(CdAudioPosition* p_position)
{
	MCI_STATUS_PARMS parms;

	if (g_cdAudioInitialized) {
		parms.dwItem = MCI_STATUS_POSITION;
		if (mciSendCommand(g_cdAudioDevice, MCI_STATUS, MCI_STATUS_ITEM, (DWORD) &parms) == 0) {
			p_position->m_track = MCI_TMSF_TRACK(parms.dwReturn);
			p_position->m_minute = MCI_TMSF_MINUTE(parms.dwReturn);
			p_position->m_second = MCI_TMSF_SECOND(parms.dwReturn);
			p_position->m_frame = MCI_TMSF_FRAME(parms.dwReturn);
		}
	}
}

// FUNCTION: MW2 0x1005b696
// FUNCTION: MW2GBL 0x1006d3e6
// FUNCTION: MW2PREMERCS 0x10065776
// FUNCTION: MW2MATROX 0x100034a6
// FUNCTION: MW23DFX 0x10031090
// FUNCTION: MW2ATI 0x1002fec0
// FUNCTION: MW2S3 0x10037080
// FUNCTION: MW2POWERVR 0x1002a940
MechS32 IsCdAudioInitialized(void)
{
	return g_cdAudioInitialized;
}

// Returns whether p_track is on the disc.
// FUNCTION: MW2 0x1005b6ab
// FUNCTION: MW2GBL 0x1006d3fb
// FUNCTION: MW2PREMERCS 0x1006578b
// FUNCTION: MW2MATROX 0x100034bb
// FUNCTION: MW23DFX 0x100310a0
// FUNCTION: MW2ATI 0x1002fed0
// FUNCTION: MW2S3 0x10037090
// FUNCTION: MW2POWERVR 0x1002a950
MechS32 IsCdTrackOnDisc(MechS32 p_track)
{
	if (p_track >= g_cdAudioTracks.m_firstTrack && p_track <= g_cdAudioTracks.m_numberOfTracks) {
		return 1;
	}

	return 0;
}

// Returns the left channel's volume of the CD's auxiliary device, or -1.
// FUNCTION: MW2 0x1005b6e5
// FUNCTION: MW2GBL 0x1006d435
// FUNCTION: MW2PREMERCS 0x100657c5
// FUNCTION: MW2MATROX 0x100034f5
// FUNCTION: MW23DFX 0x100310c0
MechS32 GetCdAudioVolume(void)
{
	DWORD volume;

	if (g_cdAudioAuxDevice != -1 && auxGetVolume(g_cdAudioAuxDevice, &volume) == 0) {
		return volume & 0xffff;
	}
	else {
		return -1;
	}
}

// Sets both channels of the CD's auxiliary device to p_volume (at most 0xffff).
// FUNCTION: MW2 0x1005b734
// FUNCTION: MW2GBL 0x1006d484
// FUNCTION: MW2PREMERCS 0x10065814
// FUNCTION: MW2MATROX 0x10003544
// FUNCTION: MW23DFX 0x10031100
// FUNCTION: MW2ATI 0x1002fef0
// FUNCTION: MW2S3 0x100370b0
// FUNCTION: MW2POWERVR 0x1002a970
MechS32 SetCdAudioVolume(MechS32 p_volume)
{
	p_volume = min(p_volume, 0xffff);
	p_volume &= 0xffff;
	p_volume |= p_volume << 16;
	if (g_cdAudioAuxDevice != -1 && auxSetVolume(g_cdAudioAuxDevice, p_volume) == 0) {
		return 1;
	}
	else {
		return 0;
	}
}

// FUNCTION: MW2 0x1005b7a0
// FUNCTION: MW2GBL 0x1006d4f0
// FUNCTION: MW2PREMERCS 0x10065880
// FUNCTION: MW2MATROX 0x100035b0
// FUNCTION: MW23DFX 0x10031140
// FUNCTION: MW2ATI 0x1002ff30
// FUNCTION: MW2S3 0x100370f0
// FUNCTION: MW2POWERVR 0x1002a9b0
void ApplyCdAudioVolume(void)
{
	SetCdAudioVolume(g_soundConfig.m_midiVolume);
}
