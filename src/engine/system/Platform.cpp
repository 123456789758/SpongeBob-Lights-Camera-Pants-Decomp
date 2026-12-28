// The file name is made up (the original's isn't known).
// The platform hooks: the file system, a few checks that are always true here, and debug drawing
// that does nothing in this build. The names are made up; unknown things keep their address names.
#include "engine/EngineTypes.h"

extern "C" {
void InitDiscFiles();
void ShutdownDiscFiles();

// 0x800A144C
void InitFileSystem() {
    InitDiscFiles();
}

// 0x800A146C
void ShutdownFileSystem() {
    ShutdownDiscFiles();
}
}

// 0x800A148C
bool fn_800A148C() {
    return true;
}

// 0x800A1494
bool fn_800A1494() {
    return true;
}

extern "C" {
// 0x800A149C
bool fn_800A149C() {
    return true;
}

// 0x800A14A4
bool fn_800A14A4() {
    return true;
}
}

// 0x800A14AC
// Debug drawing: set the color, then draw a sphere, a box, an oriented box or a line
void DebugSetColor(unsigned int a_color) {}

// 0x800A14B0
void DebugDrawSphere(const Vector3* a_center, int a_color, float a_radius) {}

// 0x800A14B4
void DebugDrawBox(const Vector3* a_center, const Vector3* a_extent) {}

// 0x800A14B8
void DebugDrawOrientedBox(const Vector3* a_center, const Vector3* a_axes, const Vector3* a_extent) {}

// 0x800A14BC
void DebugDrawLine(const Vector3* a_from, const Vector3* a_to) {}
