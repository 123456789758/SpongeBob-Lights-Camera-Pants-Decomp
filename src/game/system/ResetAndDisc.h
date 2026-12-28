#ifndef GAME_RESETANDDISC_H
#define GAME_RESETANDDISC_H

// The file name is made up (the original's isn't known).
// The reset button, disc errors and the DDS texture reader (ResetAndDisc.cpp). The names are made
// up; unknown things keep their address names.

struct RwStream;
struct RwTexture;

// IsResetting: whether a reset is going on; WaitForDisc waits until the disc is right
void InitConsole();
void ShutdownConsole();
bool IsResetting();
void WaitForDisc(float a_dt);

// Reads a DDS file into a texture (NULL if it can't); adds up its bytes in a_size
RwTexture* ReadDdsTexture(RwStream* a_stream, int* a_size);

#endif
