#ifndef ENGINE_FRUSTUMSETUP_H
#define ENGINE_FRUSTUMSETUP_H

// The file name is made up (the original's isn't known).
// Color blending and CRC-32 (the frustum set-up of FrustumSetup.cpp is declared in
// Frustum.h). The names are made up; unknown things keep their address names.

#include "engine/math/Frustum.h"

// Blends each channel from a_from to a_to by a_fraction
void BlendColor(PackedColor* a_out, const PackedColor* a_from,
                const PackedColor* a_to, float a_fraction);

// The CRC-32 of a string, and of a_size bytes of data
unsigned int Crc32String(const char* a_name);
unsigned int Crc32(const void* a_data, int a_size);

#endif
