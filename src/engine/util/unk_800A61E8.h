#ifndef ENGINE_UNK_800A61E8_H
#define ENGINE_UNK_800A61E8_H

#include <new>

// 0x800A61E8
// Constructs a T at p
template <class T>
inline T* fn_construct(T* p) {
    return new (p) T;
}

#endif
