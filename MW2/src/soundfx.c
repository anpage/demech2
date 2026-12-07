/* The digital sound effects (AudioEngine): Miles samples streamed from the sound resources,
   positioned sounds panned by their bearing from the eyepoint, and the looping ambient sounds. */
#define FIXEDTRIG_FLOAT_SINE /* the accelerated editions' float sine, where they have it (fixedtrig.h) */
#include "soundfx.h"

#include "ambientsound.h"
#include "audio.h"
#include "audioengine.h"
#include "clock.h"
#include "decomp.h"
#include "environment.h"
#include "fixedfloat.h"
#include "fixedmul.h"
#include "fixedtrig.h"
#include "loadres.h"
#include "midi.h"
#include "mss.h"
#include "mw2prj.h"
#include "object.h"
#include "polydraw.h"
#include "random.h"
#include "simmain.h"
#include "sndunpack.h"
#include "soundinfo.h"
#include "speech.h"
#include "targeting.h"
#include "types.h"

#include <string.h>

// GLOBAL: MW2 0x100ba628
// GLOBAL: MW2GBL 0x100adbf8
// GLOBAL: MW2PREMERCS 0x100b52a8
// GLOBAL: MW2MATROX 0x100bbbd0
// GLOBAL: MW23DFX 0x1024f738
// GLOBAL: MW2ATI 0x10183a48
// GLOBAL: MW2S3 0x10073278
// GLOBAL: MW2POWERVR 0x101aeab0
MechS32 g_sampleRates[10] = {9922, 10143, 10364, 10584, 10804, 11025, 11246, 11466, 11686, 11907};

// GLOBAL: MW2 0x100ba650
// GLOBAL: MW2GBL 0x100adc20
// GLOBAL: MW2PREMERCS 0x100b52d0
// GLOBAL: MW2MATROX 0x100bbbf8
// GLOBAL: MW23DFX 0x1024f760
// GLOBAL: MW2ATI 0x10183a70
// GLOBAL: MW2S3 0x100732a0
// GLOBAL: MW2POWERVR 0x101aead8
AudioEngine* g_audioEngine = NULL;

#if defined(MW2_3DFX) || defined(MW2_ATI) || defined(MW2_S3) || defined(MW2_POWERVR)
// GLOBAL: MW23DFX 0x1024f768
// GLOBAL: MW2ATI 0x10183a78
// GLOBAL: MW2S3 0x100732a8
// GLOBAL: MW2POWERVR 0x101aeae0
MechChar g_sampleTag[] = "SFLX";
#else
// The unoptimized builds have the tag 4-aligned with a word after it, where 4.1 would align a
// five-byte array to 8: four characters without a terminator, and a word nothing refers to.
// GLOBAL: MW2 0x100ba654
// GLOBAL: MW2GBL 0x100adc24
// GLOBAL: MW2PREMERCS 0x100b52d4
// GLOBAL: MW2MATROX 0x100bbbfc
MechChar g_sampleTag[4] = "SFLX";

// GLOBAL: MW2 0x100ba658
// GLOBAL: MW2GBL 0x100adc28
// GLOBAL: MW2PREMERCS 0x100b52d8
// GLOBAL: MW2MATROX 0x100bbc00
undefined4 g_unk0x100ba658 = 0;
#endif

// GLOBAL: MW2 0x10174930
// GLOBAL: MW2GBL 0x100bcaa0
// GLOBAL: MW2PREMERCS 0x10157520
// GLOBAL: MW2MATROX 0x10215d20
// GLOBAL: MW23DFX 0x1015a060
// GLOBAL: MW2ATI 0x1008e050
// GLOBAL: MW2S3 0x10081d10
// GLOBAL: MW2POWERVR 0x10084590
SoundInfo g_soundInfo[1200];

// FUNCTION: MW2 0x1007d9d0
// FUNCTION: MW2GBL 0x1003cb40
// FUNCTION: MW2PREMERCS 0x10067240
// FUNCTION: MW2MATROX 0x10086090
// FUNCTION: MW23DFX 0x10032530
// FUNCTION: MW2ATI 0x10031330
// FUNCTION: MW2S3 0x100353f0
// FUNCTION: MW2POWERVR 0x1002bdb0
MechS32 InitializeDigitalAudio(MechU32 p_numSamples)
{
	MechU32 i;

	if (g_audioEngine) {
		return -1;
	}

	g_audioEngine = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, sizeof(AudioEngine));
	if (!g_audioEngine) {
		return -3;
	}

	memset(g_audioEngine, 0, sizeof(AudioEngine));
	g_audioEngine->m_driver = OpenDigitalDriver();
	if (!g_audioEngine->m_driver) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_audioEngine);
		g_audioEngine = NULL;
		return -4;
	}

	if (p_numSamples <= 16) {
		g_audioEngine->m_numSamples = p_numSamples;
	}
	else {
		g_audioEngine->m_numSamples = 16;
	}

	for (i = 0; i < g_audioEngine->m_numSamples; i++) {
		g_audioEngine->m_samples[i] = AIL_allocate_sample_handle(g_audioEngine->m_driver);
		if (!g_audioEngine->m_samples[i]) {
			g_audioEngine->m_numSamples = i;
			break;
		}
		else {
			g_audioEngine->m_buffers[i][0] = HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, 0x4000);
			if (!g_audioEngine->m_buffers[i][0]) {
				g_audioEngine->m_numSamples = i;
				break;
			}
		}
	}

	for (i = 0; i < g_audioEngine->m_numSamples; i++) {
		g_audioEngine->m_playing[i] = 0;
		g_audioEngine->m_startTimes[i] = -1;
		g_audioEngine->m_bearings[i] = 0;
		g_audioEngine->m_pans[i] = 64;
	}

	return 1;
}

// FUNCTION: MW2 0x1007dbce
// FUNCTION: MW2GBL 0x1003cd44
// FUNCTION: MW2PREMERCS 0x10067444
// FUNCTION: MW2MATROX 0x1008628e
// FUNCTION: MW23DFX 0x10032670
// FUNCTION: MW2ATI 0x10031470
// FUNCTION: MW2S3 0x10035530
// FUNCTION: MW2POWERVR 0x1002bef0
void ShutdownDigitalAudio(void)
{
	MechU32 i;

	if (!g_audioEngine) {
		return;
	}

	for (i = 0; i < g_audioEngine->m_numSamples; i++) {
		if (g_audioEngine->m_playing[i]) {
			AIL_end_sample(g_audioEngine->m_samples[i]);
			g_audioEngine->m_playing[i] = 0;
		}

		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_audioEngine->m_buffers[i][0]);
	}

	HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, g_audioEngine);
	g_audioEngine = NULL;
}

// Loads the next part of each playing sample into whichever half of its buffer Miles has
// finished with.
// FUNCTION: MW2 0x1007dc89
// FUNCTION: MW2GBL 0x1003cdff
// FUNCTION: MW2PREMERCS 0x100674ff
// FUNCTION: MW2MATROX 0x10086349
// FUNCTION: MW23DFX 0x10032700
// FUNCTION: MW2ATI 0x10031500
// FUNCTION: MW2S3 0x100355c0
// FUNCTION: MW2POWERVR 0x1002bf80
void ServeSamples(void)
{
	MechU32 i;
	MechU32 size;
	MechS32 buffer;

	if (!g_audioEngine) {
		return;
	}

	for (i = 0; i < g_audioEngine->m_numSamples; i++) {
		if (!g_audioEngine->m_playing[i] || !g_audioEngine->m_data[i]) {
			continue;
		}

		if (g_audioEngine->m_startTimes[i] > g_currentClock) {
			continue;
		}

		buffer = AIL_sample_buffer_ready(g_audioEngine->m_samples[i]);
		if (buffer == -1) {
			continue;
		}

		if (g_audioEngine->m_pans[i] == -1) {
			AIL_set_sample_pan(g_audioEngine->m_samples[i], CalculateSamplePan(g_audioEngine->m_bearings[i]));
		}
		else {
			AIL_set_sample_pan(g_audioEngine->m_samples[i], g_audioEngine->m_pans[i]);
		}

		AIL_set_sample_volume(g_audioEngine->m_samples[i], g_audioEngine->m_volumes[i]);

		if (!g_audioEngine->m_remaining[i]) {
			AIL_load_sample_buffer(g_audioEngine->m_samples[i], buffer, g_audioEngine->m_buffers[i][buffer], 0);
			continue;
		}

		if (g_audioEngine->m_remaining[i] <= g_audioEngine->m_chunkFrames[i]) {
			g_audioEngine->m_data[i] = DecodeSoundFrames(
				g_audioEngine->m_data[i],
				g_audioEngine->m_buffers[i][buffer],
				g_audioEngine->m_remaining[i],
				g_audioEngine->m_frameSizes[i],
				&g_audioEngine->m_decodeStates[i]
			);
			size = g_audioEngine->m_frameSizes[i] * g_audioEngine->m_remaining[i];
			g_audioEngine->m_remaining[i] = 0;
		}
		else {
			g_audioEngine->m_data[i] = DecodeSoundFrames(
				g_audioEngine->m_data[i],
				g_audioEngine->m_buffers[i][buffer],
				g_audioEngine->m_chunkFrames[i],
				g_audioEngine->m_frameSizes[i],
				&g_audioEngine->m_decodeStates[i]
			);
			size = g_audioEngine->m_bufferSizes[i];
			g_audioEngine->m_remaining[i] -= g_audioEngine->m_chunkFrames[i];
		}

		AIL_load_sample_buffer(g_audioEngine->m_samples[i], buffer, g_audioEngine->m_buffers[i][buffer], size);
	}
}

// Plays a sound resource (p_id), or the sound data at p_data, after p_delay clock ticks.
// Returns the sample slot, or a negative error.
// FUNCTION: MW2 0x1007dfe7
// FUNCTION: MW2GBL 0x1003d15d
// FUNCTION: MW2PREMERCS 0x1006785d
// FUNCTION: MW2MATROX 0x100866b2
// FUNCTION: MW23DFX 0x100328e0
// FUNCTION: MW2ATI 0x100316e0
// FUNCTION: MW2S3 0x100357a0
// FUNCTION: MW2POWERVR 0x1002c160
MechS32 PlaySample(
	MechS32 p_delay,
	MechS32 p_bearing,
	MechS32 p_id,
	void* p_data,
	MechU32 p_volume,
	MechS32 p_volumeScale,
	MechS32 p_pan,
	MechS32 p_rate,
	MechS32* p_userData,
	MechU16 p_flags
)
{
	HSAMPLE sample;
	MechS32 slot;

	if (!g_audioEngine) {
		return -2;
	}

	if (p_volume <= 0) {
		return -11;
	}

	p_flags &= 0xff00;
	if (p_id < 1) {
		if (!p_data) {
			return -6;
		}

		p_flags |= 0x32;
	}
	else if (g_soundInfo[p_id].m_priority != -1) {
		p_flags |= g_soundInfo[p_id].m_priority;
	}
	else {
		p_flags |= 0x32;
	}

	slot = StartSample(p_id, p_data, p_flags, -1, p_userData);
	if (slot < 0) {
		return slot;
	}

	sample = g_audioEngine->m_samples[slot];
	AIL_set_sample_type(sample, 0, 0);

	if (p_id > 0 && g_soundInfo[p_id].m_rate != -1) {
		p_rate = g_soundInfo[p_id].m_rate;
	}
	else {
		p_rate = g_sampleRates[5];
	}

	AIL_set_sample_playback_rate(sample, p_rate);

	g_audioEngine->m_startTimes[slot] = g_currentClock;
	if (p_delay > g_deltaTime) {
		g_audioEngine->m_startTimes[slot] += p_delay;
	}

	g_audioEngine->m_pans[slot] = p_pan;
	g_audioEngine->m_bearings[slot] = p_bearing;
	p_volume = FixedMul16(p_volume, p_volumeScale);
	g_audioEngine->m_volumes[slot] = p_volume;
	g_audioEngine->m_playing[slot] = 1;

	return slot;
}

// Sets up a sample slot for a sound: p_slot, or a free one, or one playing a sound of lower
// priority. The m_flags bits: 0x100 keeps the slot, 0x200 restarts the same sound, 0x400
// plays it only once, 0x1000 loops.
// FUNCTION: MW2 0x1007e1cf
// FUNCTION: MW2GBL 0x1003d345
// FUNCTION: MW2PREMERCS 0x10067a45
// FUNCTION: MW2MATROX 0x1008689b
// FUNCTION: MW2S3 0x100358f0
MechS32 StartSample(MechS32 p_id, void* p_data, MechU16 p_flags, MechS16 p_slot, MechS32* p_userData)
{
	HSAMPLE sample;
	MechS32 victim;
	MechU32 i;
	MechS32 slot;
	MechU16 flags;

	if (p_data) {
		p_id = -1;
	}

	if (p_id > 0) {
		if (g_soundInfo[p_id].m_count != -1 && g_soundInfo[p_id].m_maxCount != -1 &&
			g_soundInfo[p_id].m_maxCount <= g_soundInfo[p_id].m_count) {
			return -10;
		}
	}
	else if (!p_data) {
		return -6;
	}

	slot = victim = -1;
	if (p_slot != -1) {
		if (g_audioEngine->m_playing[p_slot]) {
			return -8;
		}
		else {
			slot = p_slot;
		}
	}

	flags = p_flags;
	if (slot == -1) {
		for (i = 0; i < g_audioEngine->m_numSamples && slot == -1; i++) {
			// The flag bits, the high byte (the 3Dfx edition reads it as a byte).
			if (((MechU8*) &g_audioEngine->m_flags[i])[1]) {
				if (g_audioEngine->m_flags[i] & 0x100) {
					if (flags & 0x100) {
						return -9;
					}
					else {
						continue;
					}
				}

				if ((g_audioEngine->m_flags[i] & 0x400) && (flags & 0x400) && g_audioEngine->m_ids[i] == p_id) {
					return -10;
				}

				if ((g_audioEngine->m_flags[i] & 0x200) && (flags & 0x200) && g_audioEngine->m_ids[i] == p_id) {
					AIL_end_sample(g_audioEngine->m_samples[i]);
					g_audioEngine->m_playing[i] = 0;
					g_audioEngine->m_flags[i] = 0;
				}
			}

			if (!g_audioEngine->m_playing[i]) {
				slot = i;
			}
			else if ((MechS8) g_audioEngine->m_flags[i] < p_flags) {
				victim = i;
			}
		}

		if (slot == -1) {
			if (victim == -1) {
				return -8;
			}

			slot = victim;
			AIL_end_sample(g_audioEngine->m_samples[slot]);
			g_audioEngine->m_playing[slot] = 0;
		}
	}

	if (p_data) {
		g_audioEngine->m_data[slot] = p_data;
	}
	else {
		g_audioEngine->m_data[slot] = LoadCachedResource(0, p_id, g_resTagSnds, 0);
		if (!g_audioEngine->m_data[slot]) {
			return -6;
		}
	}

#ifdef MW2_STRUCT_COPY_MEMCPY
	memcpy(&g_audioEngine->m_headers[slot], g_audioEngine->m_data[slot], sizeof(SampleHeader));
#else
	g_audioEngine->m_headers[slot] = *(SampleHeader*) g_audioEngine->m_data[slot];
#endif
	g_audioEngine->m_data[slot] += sizeof(SampleHeader);

	if (strncmp(g_audioEngine->m_headers[slot].m_tag, g_sampleTag, 4)) {
		if (p_data) {
			HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, p_data);
		}
		else {
			UnlockCachedResource(p_id, g_resTagSnds);
		}

		g_audioEngine->m_data[slot] = NULL;
		return -7;
	}

	g_audioEngine->m_flags[slot] = flags;
	g_audioEngine->m_ids[slot] = p_id;
	g_audioEngine->m_remaining[slot] = g_audioEngine->m_headers[slot].m_length;
	g_audioEngine->m_frameSizes[slot] = g_audioEngine->m_headers[slot].m_frameSize;
	g_audioEngine->m_bufferFrames[slot] = 0x2000 / g_audioEngine->m_frameSizes[slot];
	g_audioEngine->m_bufferSizes[slot] = g_audioEngine->m_bufferFrames[slot] * g_audioEngine->m_frameSizes[slot];
	g_audioEngine->m_buffers[slot][1] = g_audioEngine->m_buffers[slot][0] + g_audioEngine->m_bufferSizes[slot];
	g_audioEngine->m_chunkFrames[slot] = g_audioEngine->m_bufferFrames[slot];
	if (g_audioEngine->m_chunkFrames[slot] > g_audioEngine->m_remaining[slot]) {
		g_audioEngine->m_chunkFrames[slot] = g_audioEngine->m_remaining[slot];
	}

	g_audioEngine->m_decodeStates[slot] = 0;

	sample = g_audioEngine->m_samples[slot];
	AIL_init_sample(sample);

	if (p_userData == (MechS32*) -1) {
		p_userData = &g_audioEngine->m_playing[slot];
	}

	if (p_userData) {
		AIL_set_sample_user_data(sample, 0, (MECH_INTPTR) p_userData);
	}

	AIL_set_sample_user_data(sample, 1, p_id);
	AIL_set_sample_user_data(sample, 2, slot);
	AIL_set_sample_user_data(sample, 3, 0);
	AIL_set_sample_user_data(sample, 4, (MECH_INTPTR) p_data);
	AIL_register_EOS_callback(sample, SampleEosCallback);

	if (p_id > 0 && g_soundInfo[p_id].m_count != -1) {
		g_soundInfo[p_id].m_count++;
	}

	return slot;
}

// The sample's user data: 0 the flag to clear, 1 the sound, 2 the slot, 3 the sound to play
// next (-1 for none), 4 heap data to free.
// FUNCTION: MW2 0x1007e80e
// FUNCTION: MW2GBL 0x1003d977
// FUNCTION: MW2PREMERCS 0x10068077
// FUNCTION: MW2MATROX 0x10086eda
// FUNCTION: MW2S3 0x10035d00
void AILCALLBACK SampleEosCallback(HSAMPLE p_sample)
{
	MechS32 id;
	void* data;
	MechS32 next;
	MechS32 slot;
	MechS32* done;

	id = AIL_sample_user_data(p_sample, 1);
	slot = AIL_sample_user_data(p_sample, 2);
	next = AIL_sample_user_data(p_sample, 3);

	g_audioEngine->m_playing[slot] = 0;
	if (g_soundInfo[id].m_count > 0) {
		g_soundInfo[id].m_count--;
	}

	if (id && id > 0) {
		UnlockCachedResource(id, g_resTagSnds);
	}

	data = (void*) AIL_sample_user_data(p_sample, 4);
	if (data) {
		HeapFree(g_primaryHeap, HEAP_NO_SERIALIZE, data);
	}

	if (next) {
		if (next != -1) {
			if (StartSample(next, NULL, g_audioEngine->m_flags[slot], slot, NULL) < 0) {
				UnlockCachedResource(next, g_resTagSnds);
				next = 0;
			}
			else {
				AIL_set_sample_user_data(p_sample, 1, next);
				if (g_audioEngine->m_flags[slot] & 0x1000) {
					AIL_set_sample_user_data(p_sample, 3, next);
				}
				else {
					AIL_set_sample_user_data(p_sample, 3, -1);
				}

				g_audioEngine->m_playing[slot] = 1;
			}
		}
		else {
			next = 0;
		}
	}

	if (!next) {
		g_audioEngine->m_ids[slot] = 0;
		g_audioEngine->m_flags[slot] = 0;
		done = (MechS32*) AIL_sample_user_data(p_sample, 0);
		*done = 0;
	}
}

// FUNCTION: MW2 0x1007e9dc
// FUNCTION: MW2GBL 0x1003db45
// FUNCTION: MW2PREMERCS 0x10068245
// FUNCTION: MW2MATROX 0x100870a8
// FUNCTION: MW23DFX 0x10032a30
// FUNCTION: MW2ATI 0x10031830
// FUNCTION: MW2S3 0x10035e20
// FUNCTION: MW2POWERVR 0x1002c2b0
void PlayEffectsVolumeTest(void)
{
	PlaySample(0, 0, 0xd2, NULL, 100, g_soundConfig.m_effectsVolume, 0x40, RandomSampleRate(), (MechS32*) -1, 0x250);
}

// FUNCTION: MW2 0x1007ea11
// FUNCTION: MW2GBL 0x1003db7a
// FUNCTION: MW2PREMERCS 0x1006827a
// FUNCTION: MW2MATROX 0x100870dd
// FUNCTION: MW23DFX 0x10032a60
// FUNCTION: MW2ATI 0x10031860
// FUNCTION: MW2S3 0x10035e50
// FUNCTION: MW2POWERVR 0x1002c2e0
MechS32 PlaySoundOnce(MechS32 p_id, MechU32 p_volume, MechS32 p_pan, MechS32 p_rate)
{
	return PlaySample(0, 0, p_id, NULL, p_volume, g_soundConfig.m_effectsVolume, p_pan, p_rate, (MechS32*) -1, 0x450);
}

// FUNCTION: MW2 0x1007ea4c
// FUNCTION: MW2GBL 0x1003dbb5
// FUNCTION: MW2PREMERCS 0x100682b5
// FUNCTION: MW2MATROX 0x10087118
// FUNCTION: MW23DFX 0x10032a90
// FUNCTION: MW2ATI 0x10031890
// FUNCTION: MW2S3 0x10035e80
// FUNCTION: MW2POWERVR 0x1002c310
MechS32 PlaySoundRandomRate(
	MechS32 p_delay,
	MechS32 p_bearing,
	MechS32 p_id,
	MechU32 p_volume,
	MechS32 p_pan,
	MechU16 p_flags
)
{
	return PlaySample(
		p_delay,
		p_bearing,
		p_id,
		NULL,
		p_volume,
		g_soundConfig.m_effectsVolume,
		p_pan,
		RandomSampleRate(),
		(MechS32*) -1,
		p_flags
	);
}

#ifdef MW2_POSITIONAL_SOUND_FLAGS
// FUNCTION: MW2GBL 0x1003dbf5
// FUNCTION: MW2PREMERCS 0x100682f5
MechS32 PlayPositionalSound(MechScalar p_dx, MechScalar p_dy, MechScalar p_dz, MechS32 p_sound, MechS32 p_half)
{
	return PlayPositionalSoundEx(p_dx, p_dy, p_dz, p_sound, p_half, 0x32);
}

// Plays p_sound at the offset (p_dx, p_dy, p_dz) from the eyepoint with the sample flags p_flags,
// delayed by its distance and fading with it; p_half halves the volume. Nothing plays beyond
// g_soundCutoffRange hundred units, when that is set. Returns the distance.
// FUNCTION: MW2GBL 0x1003dc23
// FUNCTION: MW2PREMERCS 0x10068323
MechS32 PlayPositionalSoundEx(
	MechScalar p_dx,
	MechScalar p_dy,
	MechScalar p_dz,
	MechS32 p_sound,
	MechS32 p_half,
	MechU16 p_flags
)
{
	MechScalar horizontal;
	MechS32 delay;
	MechScalar pitch;
	MechS32 volume;
	MechScalar bearing;
	MechScalar distance;
	MechS32 range;

	GetBearingAndRange(p_dx, p_dy, p_dz, &bearing, &distance, (BearingDistance*) &horizontal, &pitch);
	range = distance / 100;
	if (range < g_soundCutoffRange || !g_soundCutoffRange) {
		volume = GetDistanceVolume(range);
		if (volume > 0) {
			if (p_half) {
				volume >>= 1;
			}

			delay = FixedMul16(distance, g_soundDelayPerUnit);
			PlayDelayedSound(delay, bearing, p_sound, volume, -1, p_flags);
		}
	}

	return distance;
}
#else
// Plays p_sound at the offset (p_dx, p_dy, p_dz) from the eyepoint, delayed by its distance
// and fading with it; p_half halves the volume. Returns the distance.
// FUNCTION: MW2 0x1007ea8c
// FUNCTION: MW2MATROX 0x10087158
// FUNCTION: MW23DFX 0x10032ad0
// FUNCTION: MW2ATI 0x100318d0
// FUNCTION: MW2S3 0x10035ec0
// FUNCTION: MW2POWERVR 0x1002c350
MechS32 PlayPositionalSound(MechScalar p_dx, MechScalar p_dy, MechScalar p_dz, MechS32 p_sound, MechS32 p_half)
{
	MechScalar horizontal;
	MechS32 delay;
	MechScalar pitch;
	MechS32 volume;
	MechScalar bearing;
	MechScalar distance;
#ifndef MW2_FLOAT_SCALARS
	MechS32 range;
#endif

	GetBearingAndRange(p_dx, p_dy, p_dz, &bearing, &distance, (BearingDistance*) &horizontal, &pitch);
#ifdef MW2_FLOAT_SCALARS
	volume = GetDistanceVolume(distance);
#else
	range = distance;
	volume = GetDistanceVolume(range);
#endif
	if (volume > 0) {
		if (p_half) {
			volume >>= 1;
		}

#ifdef MW2_FLOAT_SCALARS
		delay = distance * g_soundDelayPerUnit;
#else
		delay = FixedMul16(distance, g_soundDelayPerUnit);
#endif
		PlayDelayedSound(delay, bearing, p_sound, volume, -1, 0x32);
	}

	return distance;
}
#endif

// FUNCTION: MW2 0x1007eb23
// FUNCTION: MW2GBL 0x1003dce0
// FUNCTION: MW2PREMERCS 0x100683e0
// FUNCTION: MW2MATROX 0x100871f4
// FUNCTION: MW23DFX 0x10032b60
// FUNCTION: MW2ATI 0x10031960
// FUNCTION: MW2S3 0x10035f50
// FUNCTION: MW2POWERVR 0x1002c3e0
MechS32 PlaySoundEffect(MechS32 p_id, MechU32 p_volume, MechS32 p_pan, MechS32 p_rate, MechU16 p_flags)
{
	return PlaySample(
		0,
		0,
		p_id,
		NULL,
		p_volume,
		g_soundConfig.m_effectsVolume,
		p_pan,
		g_sampleRates[p_rate],
		(MechS32*) -1,
		p_flags
	);
}

// FUNCTION: MW2 0x1007eb64
// FUNCTION: MW2GBL 0x1003dd21
// FUNCTION: MW2PREMERCS 0x10068421
// FUNCTION: MW2MATROX 0x10087235
// FUNCTION: MW23DFX 0x10032ba0
// FUNCTION: MW2ATI 0x100319a0
// FUNCTION: MW2S3 0x10035f90
// FUNCTION: MW2POWERVR 0x1002c420
MechS32 PlayDelayedSound(
	MechS32 p_delay,
	MechS32 p_bearing,
	MechS32 p_id,
	MechU32 p_volume,
	MechS32 p_pan,
	MechU16 p_flags
)
{
	MechS32 result;

	result = FUN_100219f5(p_delay, p_bearing, p_id, p_volume, p_pan, p_flags);
	if (result > 0) {
		return result;
	}

	return PlaySoundRandomRate(p_delay, p_bearing, p_id, p_volume, p_pan, p_flags);
}

// FUNCTION: MW2 0x1007ebd1
// FUNCTION: MW2GBL 0x1003dd8e
// FUNCTION: MW2PREMERCS 0x1006848e
// FUNCTION: MW2MATROX 0x100872a2
// FUNCTION: MW23DFX 0x10032bf0
// FUNCTION: MW2ATI 0x100319f0
// FUNCTION: MW2S3 0x10035fe0
// FUNCTION: MW2POWERVR 0x1002c470
MechS32 PlaySoundAt(MechScalar p_x, MechScalar p_y, MechScalar p_z, MechS32 p_sound, MechS32 p_half)
{
	return PlayPositionalSound(p_x, p_y, p_z, p_sound, p_half);
}

// MW2MATROX scales the float sine by 64.
// FUNCTION: MW2 0x1007ebfd
// FUNCTION: MW2GBL 0x1003ddba
// FUNCTION: MW2PREMERCS 0x100684ba
// FUNCTION: MW2MATROX 0x100872ce
// FUNCTION: MW23DFX 0x10032c10
// FUNCTION: MW2ATI 0x10031a10
// FUNCTION: MW2S3 0x10036000
// FUNCTION: MW2POWERVR 0x1002c490
MechS32 CalculateSamplePan(MechScalar p_bearing)
{
	MechS32 pan;
	MechScalar angle;

	angle = g_eyepoint->m_heading - p_bearing;
#ifdef MW2_FLOAT_SCALARS
	pan = FixedSin(angle) * 64.0;
#else
	pan = FixedSin(angle) >> 23;
#endif
	pan += 0x40;
	if (pan < 0xf) {
		pan = 0xf;
	}
	else if (pan > 0x6f) {
		pan = 0x6f;
	}

	return pan;
}

// FUNCTION: MW2 0x1007ec5e
// FUNCTION: MW2GBL 0x1003de1b
// FUNCTION: MW2PREMERCS 0x1006851b
// FUNCTION: MW2MATROX 0x10087337
// FUNCTION: MW23DFX 0x10032c50
// FUNCTION: MW2ATI 0x10031a50
// FUNCTION: MW2S3 0x10036040
// FUNCTION: MW2POWERVR 0x1002c4d0
MechS32 RandomSampleRate(void)
{
	return g_sampleRates[RandomIntBelow(10)];
}

// Stops the playing samples; p_all stops the speech sample too.
// FUNCTION: MW2 0x1007ec7f
// FUNCTION: MW2GBL 0x1003de3c
// FUNCTION: MW2PREMERCS 0x1006853c
// FUNCTION: MW2MATROX 0x10087358
// FUNCTION: MW23DFX 0x10032c70
// FUNCTION: MW2ATI 0x10031a70
// FUNCTION: MW2S3 0x10036060
// FUNCTION: MW2POWERVR 0x1002c4f0
void StopSamples(MechS32 p_all)
{
	MechS32 i;

	if (!g_audioEngine) {
		return;
	}

	for (i = 0; i < 16; i++) {
		if (g_audioEngine->m_playing[i]) {
			if (g_audioEngine->m_samples[i] == g_speechSample && !p_all) {
				continue;
			}

			AIL_end_sample(g_audioEngine->m_samples[i]);
			g_audioEngine->m_playing[i] = 0;
		}
	}
}

// FUNCTION: MW2 0x1007ed1e
// FUNCTION: MW2GBL 0x1003dedb
// FUNCTION: MW2PREMERCS 0x100685db
// FUNCTION: MW2MATROX 0x100873f7
// FUNCTION: MW23DFX 0x10032cc0
// FUNCTION: MW2ATI 0x10031ac0
// FUNCTION: MW2S3 0x100360b0
// FUNCTION: MW2POWERVR 0x1002c540
void UpdateAmbientSound(AmbientSound* p_sound)
{
	HSAMPLE sample;
	MechS32 i;
	MechS32 volume;
	MechScalar x;
	MechS32 started;
	MechScalar distance;
	MechScalar bearing;
	MechScalar y;
	MechScalar z;
#ifdef MW2_FLOAT_SCALARS
	MechScalar unused;
#endif

	started = 0;
	if (!g_audioEngine) {
		return;
	}

	if (p_sound->m_skip) {
		p_sound->m_skip = 0;
		return;
	}

	GetObjPosition(p_sound->m_obj, &x, &y, &z);
	x = g_eyepoint->m_x - x;
	y = g_eyepoint->m_y - y;
	z = g_eyepoint->m_z - z;
#ifdef MW2_FLOAT_SCALARS
	GetBearingAndRange(x, y, z, &bearing, &distance, &unused, &unused);
#else
	GetBearingAndRange(x, y, z, &bearing, &distance, (BearingDistance*) &i, &i);
#endif

	if (p_sound->m_range < distance) {
		StopAmbientSound(p_sound);
		return;
	}

	if (p_sound->m_slot == -1) {
		for (i = 8; i < 16; i++) {
			if (!g_audioEngine->m_playing[i]) {
				p_sound->m_slot = i;
				break;
			}
		}

		if (p_sound->m_slot == -1) {
			return;
		}

		if (!p_sound->m_data) {
			p_sound->m_data = LoadCachedResource(0, p_sound->m_id, g_resTagSnds, 0);
			if (p_sound->m_data) {
			}
		}

		if (!p_sound->m_data ||
			(sample = AIL_allocate_file_sample(g_audioEngine->m_driver, p_sound->m_data, -1)) == NULL) {
			if (p_sound->m_id != -1) {
				UnlockCachedResource(p_sound->m_id, g_resTagSnds);
			}

			p_sound->m_slot = -1;
			p_sound->m_data = NULL;
			return;
		}

		g_audioEngine->m_samples[p_sound->m_slot] = sample;
		g_audioEngine->m_ids[p_sound->m_slot] = p_sound->m_id;
		g_audioEngine->m_flags[p_sound->m_slot] = 0x1000;
		AIL_set_sample_type(sample, 0, 0);
		AIL_set_sample_loop_count(sample, 0);
		started = 1;
	}

	sample = g_audioEngine->m_samples[p_sound->m_slot];
	volume = GetDistanceVolume(distance);
	if (volume <= 0) {
		StopAmbientSound(p_sound);
		return;
	}

	volume = FixedMul16(volume, g_soundConfig.m_effectsVolume);
	volume >>= 2;
	AIL_set_sample_pan(sample, CalculateSamplePan(bearing));
	AIL_set_sample_volume(sample, volume);
	AIL_set_sample_playback_rate(sample, RandomSampleRate());

	if (started || !g_audioEngine->m_playing[p_sound->m_slot]) {
		AIL_start_sample(sample);
		g_audioEngine->m_playing[p_sound->m_slot] = 1;
	}
}

// FUNCTION: MW2 0x1007f01f
// FUNCTION: MW2GBL 0x1003e1dc
// FUNCTION: MW2PREMERCS 0x100688dc
// FUNCTION: MW2MATROX 0x10087708
// FUNCTION: MW23DFX 0x10032f00
// FUNCTION: MW2ATI 0x10031d00
// FUNCTION: MW2S3 0x100362f0
// FUNCTION: MW2POWERVR 0x1002c780
void StopAmbientSound(AmbientSound* p_sound)
{
	HSAMPLE sample;

	if (!p_sound || !p_sound->m_data) {
		return;
	}

	sample = g_audioEngine->m_samples[p_sound->m_slot];
	g_audioEngine->m_samples[p_sound->m_slot] = NULL;
	g_audioEngine->m_playing[p_sound->m_slot] = 0;
	g_audioEngine->m_ids[p_sound->m_slot] = 0;
	p_sound->m_slot = -1;
	AIL_end_sample(sample);
	AIL_release_sample_handle(sample);
	UnlockCachedResource(p_sound->m_id, g_resTagSnds);
	p_sound->m_data = NULL;
}

// The volume, 0-100, at p_distance: full at 0, silent from 50000.
// FUNCTION: MW2 0x1007f0d9
// FUNCTION: MW2GBL 0x1003e296
// FUNCTION: MW2PREMERCS 0x10068996
// FUNCTION: MW2MATROX 0x100877c2
// FUNCTION: MW23DFX 0x10032f60
// FUNCTION: MW2ATI 0x10031d60
// FUNCTION: MW2S3 0x10036350
// FUNCTION: MW2POWERVR 0x1002c7e0
MechS32 GetDistanceVolume(MechS32 p_distance)
{
	MechS32 volume;

	if (p_distance > 50000) {
		return 0;
	}

	p_distance /= 100;
	p_distance *= p_distance;
	volume = 100 - p_distance * 100 / 250000;
	return volume;
}
