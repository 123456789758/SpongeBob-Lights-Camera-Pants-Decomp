#ifndef ENGINE_CONSTRUCT_H
#define ENGINE_CONSTRUCT_H

// The file name is made up (the original's isn't known).
// The helper that constructs one object in place. The names are made up.

#include <new>

// 0x800A61E8
// Default-constructs a T in a_memory
template <class T>
inline T* ConstructAt(T* a_memory) {
    return new (a_memory) T;
}

#endif
