#ifndef ENGINE_UNK_80021630_H
#define ENGINE_UNK_80021630_H

#include "engine/objects/unk_80021BB0.h"

// What makes the game objects of the type T: unk_80026ADC.cpp is given one for each type, and
// calls it with a new object's handle. Placeholder names throughout.

// 0x80021630 (the first of 9 instances)
template <class T>
class Struct_80021630 : public Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return new T(h, 0); }
};

#endif
