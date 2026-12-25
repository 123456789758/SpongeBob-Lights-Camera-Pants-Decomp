#ifndef ENGINE_UNK_8000A5E0_H
#define ENGINE_UNK_8000A5E0_H

#include "engine/physics/unk_80009DAC.h"

// A box (kind 1): the base's box, tested directly
class Struct_8000A5E0 : public Struct_80009DAC {
public:
    Struct_8000A5E0();
    virtual ~Struct_8000A5E0();
    virtual bool fn_8000A59C(const Struct_80007C74* p0, const Struct_80007C74* p1, void* out);
    virtual bool fn_8000A5A4(float* point, void* out, float radius);
    virtual bool fn_8000A5AC(const Struct_80007C74* center, const Struct_80007C74* extent,
                             void* out);
    virtual bool fn_8000A5B4(const Struct_80007C78* box, void* out);
    virtual bool fn_8000A5BC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             Struct_8000A870* hit);
    virtual bool fn_8000A5C4(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             Struct_8000A870* hit, float radius);
    virtual bool fn_8000A5CC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             const Struct_80007C74* extent, Struct_8000A870* hit);
    virtual void fn_8000A5DC(void* arg);

    // Sets the half extents (only while the box has no owner)
    bool fn_8000A684(const Struct_80007C74* extent);
};

#endif
