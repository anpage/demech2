#include "random.h"

#include "types.h"

#include <math.h>
#include <stdlib.h>

// Two tables of 127 random numbers, read round-robin: rand() values, and values roughly normally
// distributed around 0 (the sum of 30 rand() calls, scaled to +-sqrt(90) * 1024).

// GLOBAL: MW2 0x100ae74c
// GLOBAL: MW2GBL 0x1009e0cc
// GLOBAL: MW2PREMERCS 0x100bf03c
// GLOBAL: MW2MATROX 0x100a4570
// GLOBAL: MW23DFX 0x10259914
// GLOBAL: MW2ATI 0x1018dc14
// GLOBAL: MW2S3 0x10072eb4
// GLOBAL: MW2POWERVR 0x101b8eb0
MechS32 g_randomIndex = 0;

// GLOBAL: MW2 0x100ae750
// GLOBAL: MW2GBL 0x1009e0d0
// GLOBAL: MW2PREMERCS 0x100bf040
// GLOBAL: MW2MATROX 0x100a4574
// GLOBAL: MW23DFX 0x10259918
// GLOBAL: MW2ATI 0x1018dc18
// GLOBAL: MW2S3 0x10072eb8
// GLOBAL: MW2POWERVR 0x101b8eb4
MechS32 g_normalRandomIndex = 0;

// A second pair of indices, so a second stream of callers doesn't disturb the first.

// GLOBAL: MW2 0x100ae754
// GLOBAL: MW2GBL 0x1009e0d4
// GLOBAL: MW2PREMERCS 0x100bf044
// GLOBAL: MW2MATROX 0x100a4578
// GLOBAL: MW23DFX 0x1025991c
// GLOBAL: MW2ATI 0x1018dc1c
// GLOBAL: MW2S3 0x10072ebc
// GLOBAL: MW2POWERVR 0x101b8eb8
MechS32 g_randomIndex2 = 0;

// GLOBAL: MW2 0x100ae758
// GLOBAL: MW2GBL 0x1009e0d8
// GLOBAL: MW2PREMERCS 0x100bf048
// GLOBAL: MW2MATROX 0x100a457c
// GLOBAL: MW23DFX 0x10259920
// GLOBAL: MW2ATI 0x1018dc20
// GLOBAL: MW2S3 0x10072ec0
// GLOBAL: MW2POWERVR 0x101b8ebc
MechS32 g_normalRandomIndex2 = 0;

// GLOBAL: MW2 0x100c2d20
// GLOBAL: MW2GBL 0x1015d920
// GLOBAL: MW2PREMERCS 0x10156db0
// GLOBAL: MW2MATROX 0x10215920
// GLOBAL: MW23DFX 0x10159850
// GLOBAL: MW2ATI 0x1008d850
// GLOBAL: MW2S3 0x100ab130
// GLOBAL: MW2POWERVR 0x10083e30
MechS32 g_normalRandomInts[127];

// GLOBAL: MW2 0x100c2f20
// GLOBAL: MW2GBL 0x1015db20
// GLOBAL: MW2PREMERCS 0x10156fb0
// GLOBAL: MW2MATROX 0x10215b20
// GLOBAL: MW23DFX 0x10159a50
// GLOBAL: MW2ATI 0x1008da50
// GLOBAL: MW2S3 0x100ab330
// GLOBAL: MW2POWERVR 0x10084030
MechS32 g_randomInts[127];

// FUNCTION: MW2 0x100735e0
// FUNCTION: MW2GBL 0x10015bd0
// FUNCTION: MW2PREMERCS 0x10075ee0
// FUNCTION: MW2MATROX 0x1000bef0
// FUNCTION: MW23DFX 0x1003d880
// FUNCTION: MW2ATI 0x1003b660
// FUNCTION: MW2S3 0x10032630
// FUNCTION: MW2POWERVR 0x100364c0
void InitRandom(MechU32 p_seed)
{
	MechS32 sum;
	MechDouble scale;
	MechS32 i;
	MechS32 j;
	MechDouble range;

	srand(p_seed);
	for (i = 0; i < 127; i++) {
		g_randomInts[i] = rand();
	}

	scale = ((range = sqrt(90.0)) * 2.0) / (30 * RAND_MAX);
	for (i = 0; i < 127; i++) {
		sum = 0;
		for (j = 0; j < 30; j++) {
			sum += rand();
		}

		g_normalRandomInts[i] = (MechS32) ((sum * scale - range) * 1024.0);
	}
}

// FUNCTION: MW2 0x100736b3
// FUNCTION: MW2GBL 0x10015ca7
// FUNCTION: MW2PREMERCS 0x10075fb7
// FUNCTION: MW2MATROX 0x1000bfdf
// FUNCTION: MW23DFX 0x1003d910
// FUNCTION: MW2ATI 0x1003b6f0
// FUNCTION: MW2S3 0x100326c0
// FUNCTION: MW2POWERVR 0x10036550
MechS32 RandomIntBelow(MechS32 p_max)
{
	MechS32 value;

	value = g_randomInts[g_randomIndex] % p_max;
	g_randomIndex++;
#ifdef MW2_RANDOM_INDEX_RESET
	if (g_randomIndex == 127) {
		g_randomIndex = 0;
	}
#else
	g_randomIndex %= 127;
#endif
	return value;
}

// FUNCTION: MW2 0x100736f5
// FUNCTION: MW2GBL 0x10015ce9
// FUNCTION: MW2PREMERCS 0x10075ffd
// FUNCTION: MW2MATROX 0x1000c021
// FUNCTION: MW23DFX 0x1003d940
// FUNCTION: MW2ATI 0x1003b720
// FUNCTION: MW2S3 0x100326f0
// FUNCTION: MW2POWERVR 0x10036580
MechS32 RandomNormal(void)
{
	MechS32 value;

	value = g_normalRandomInts[g_normalRandomIndex];
	g_normalRandomIndex++;
#ifdef MW2_RANDOM_INDEX_RESET
	if (g_normalRandomIndex == 127) {
		g_normalRandomIndex = 0;
	}
#else
	g_normalRandomIndex %= 127;
#endif
	return value;
}

// FUNCTION: MW2 0x10073733
// FUNCTION: MW2GBL 0x10015d27
// FUNCTION: MW2PREMERCS 0x1007603f
// FUNCTION: MW2MATROX 0x1000c05f
// FUNCTION: MW23DFX 0x1003d970
MechS32 RandomIntBelow2(MechS32 p_max)
{
	MechS32 value;

	value = g_randomInts[g_randomIndex2] % p_max;
	g_randomIndex2++;
	g_randomIndex2 %= 127;
	return value;
}

// FUNCTION: MW2 0x10073775
// FUNCTION: MW2GBL 0x10015d69
// FUNCTION: MW2PREMERCS 0x10076081
// FUNCTION: MW2MATROX 0x1000c0a1
// FUNCTION: MW23DFX 0x1003d9a0
MechS32 RandomNormal2(void)
{
	MechS32 value;

	value = g_normalRandomInts[g_normalRandomIndex2];
	g_normalRandomIndex2++;
	g_normalRandomIndex2 %= 127;
	return value;
}

// FUNCTION: MW2 0x100737b3
// FUNCTION: MW2GBL 0x10015da7
// FUNCTION: MW2PREMERCS 0x100760bf
// FUNCTION: MW2MATROX 0x1000c0df
// FUNCTION: MW23DFX 0x1003d9d0
MechS32 RandomNormalMean(void)
{
	return 0;
}

// FUNCTION: MW2 0x100737c5
// FUNCTION: MW2GBL 0x10015db9
// FUNCTION: MW2PREMERCS 0x100760d1
// FUNCTION: MW2MATROX 0x1000c0f1
// FUNCTION: MW23DFX 0x1003d9e0
MechS32 RandomNormalDeviation(void)
{
	return 0x400;
}
