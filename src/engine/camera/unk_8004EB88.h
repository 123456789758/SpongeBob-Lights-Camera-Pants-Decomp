#ifndef ENGINE_UNK_8004EB88_H
#define ENGINE_UNK_8004EB88_H

#include "engine/camera/unk_8004CF80.h"
#include "engine/math/unk_80093884.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/world/unk_8005C3B0.h"

// The camera's modes (unk_8004EC24.cpp and the files after it). Placeholder names throughout.

// What a follow mode is made from
struct Struct_8004EC24 {
    /* 0x00 */ int unk0;
    // How long it takes to switch cameras
    /* 0x04 */ float unk4;
    // Whether it keeps looking ahead (not at the objects it follows)
    /* 0x08 */ bool unk8;
    // How far above the objects it looks
    /* 0x0C */ float unkC;
};

// A mode looking at the objects the camera tracks (switching to the camera of the group that sees
// them best)
class Struct_8004EE0C : public Struct_8004CF80 {
public:
    Struct_8004EE0C() {
        unk74 = 2.0f;
        unk78 = false;
        unk80 = 1.0f;
        unk7C = 0.0f;
    }
    // 0x8004FB18
    virtual ~Struct_8004EE0C() {}
    virtual void fn_vt2C(float dt);
    virtual void fn_vt44(float t, float fov, float roll, const RwV3d* pos, const RwV3d* target);
    // Switches to the camera in the group that sees the objects best
    virtual void fn_vt50();
    // Sets a property ("GroupLerpTime" or "NoTarget") from text
    virtual int fn_vt38(const char* name, const char* value);

    // How long it takes to switch cameras
    /* 0x74 */ float unk74;
    // Whether it keeps looking ahead
    /* 0x78 */ bool unk78;
    // The time since it last looked for a better camera
    /* 0x7C */ float unk7C;
    // How far above the objects it looks
    /* 0x80 */ float unk80;
};

// Moves the camera into the room a move from p0 to p1 ends up in (both in the space of what it's
// attached to)
inline void fn_moveRoom(Struct_80023FF8* camera, const Struct_80007C74& p0,
                        const Struct_80007C74& p1) {
    Struct_8006E550* room = camera->unk60[0];
    Struct_8006E550* now;
    Struct_8002CF54* node = camera->unk3C;
    if (node != 0 && node->fn_parent() != 0) {
        const RwMatrixTag* m = RwFrameGetLTM(node->fn_parent()->fn_80023F9C()->unk6C);
        Struct_80007C74 a;
        Struct_80007C74 b;
        fn_place(&a, p0, m);
        fn_place(&b, p1, m);
        now = camera->unk50->unk58->fn_8001EEA8(room, a, b);
    } else {
        now = camera->unk50->unk58->fn_8001EEA8(room, p0, p1);
    }
    if (now != room) {
        camera->fn_80023250(&now, 1);
    }
}

// The smaller of a and b
inline float fn_lesser(const float& a, const float& b) {
    return a < b ? a : b;
}

// The larger of a and b
inline float fn_greater(const float& a, const float& b) {
    return a > b ? a : b;
}

// m looking from eye to target, upright
inline void fn_lookAt(Struct_80007BC8* m, const Struct_80007C74* eye,
                      const Struct_80007C74* target) {
    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
    fn_800941A4(m, eye, target, &up);
}

// 0x80052200
// The i'th object the camera tracks (0 if it's gone, and then it's taken out)
inline Struct_80021F3C* fn_80052200(Struct_80023FF8* camera, unsigned int i) {
    if (i >= camera->unkAC.unk4) {
        return 0;
    }
    Struct_80021F3C* o = fn_getObject(camera->unkAC.unk0[i].unk0);
    if (o == 0) {
        camera->unkAC.fn_eraseOrdered(i);
    }
    return o;
}

Struct_8004CF80* fn_8004EC24(Struct_80023FF8* camera, Struct_80024768* data);

#endif
