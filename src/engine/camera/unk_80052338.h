#ifndef ENGINE_UNK_80052338_H
#define ENGINE_UNK_80052338_H

#include "engine/camera/unk_8004EB88.h"

// The camera's free mode (unk_80052338.cpp): flown about with the pad's sticks. Placeholder names
// throughout.

class Struct_800523BC : public Struct_8004CF80 {
public:
    Struct_800523BC() {
        unk74 = 0.0f;
        unk78 = 0.0f;
    }
    // 0x80052830
    virtual ~Struct_800523BC() {}
    virtual void fn_vt2C(float dt);

    // Which way it faces, and how far it looks up
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
};

Struct_8004CF80* fn_80052338(Struct_80023FF8* camera, Struct_80024768* data);

#endif
