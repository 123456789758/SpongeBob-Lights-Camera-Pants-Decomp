#ifndef _global_h_
#define _global_h_

/* Settings shared by the CodeWarrior runtime, MSL C and MetroTRK sources (PowerPC_EABI_Support
 * and TRK_MINNOW_DOLPHIN). The sources come from the Twilight Princess decomp, which builds them
 * for GameCube, Wii and Shield; this game is a GameCube build. */

#define PLATFORM_GCN    1
#define PLATFORM_WII    0
#define PLATFORM_SHIELD 0

#ifndef DEBUG
#define DEBUG 0
#endif

/* Linkage of the functions MSL's headers define */
#define MSL_INLINE inline

/* Silences unused parameter warnings */
#define UNUSED(x) ((void)(x))

#define _SDA_BASE_(dummy) 0
#define _SDA2_BASE_(dummy) 0

#endif
