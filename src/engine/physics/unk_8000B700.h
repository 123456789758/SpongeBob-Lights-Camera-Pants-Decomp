#ifndef ENGINE_UNK_8000B700_H
#define ENGINE_UNK_8000B700_H

#include "engine/physics/unk_8000C478.h"

// A mesh in world space (kind 2): collision mesh data used as it is
class Struct_8000B700 : public Struct_80009DAC {
public:
    Struct_8000B700();
    virtual ~Struct_8000B700();
    virtual bool fn_80009F0C(const Struct_80007C74* p);
    virtual bool fn_8000A59C(const Struct_80007C74* p0, const Struct_80007C74* p1, void* out);
    virtual bool fn_8000A5A4(float* point, void* out, float radius);
    virtual bool fn_8000A5AC(const Struct_80007C74* center, const Struct_80007C74* extent,
                             void* out);
    virtual bool fn_8000A5BC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             Struct_8000A870* hit);
    virtual bool fn_8000A5C4(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             Struct_8000A870* hit, float radius);
    virtual bool fn_8000A5CC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             const Struct_80007C74* extent, Struct_8000A870* hit);
    virtual bool fn_8000A5D4(int i, Struct_8000DBA0* poly) const;
    virtual void fn_8000A5DC(void* arg);

    // Sets the mesh data, and the box from it (only while the object has no owner)
    bool fn_8000B7C0(Struct_8000C478* data);

    /* 0xA0 */ Struct_8000C478* unkA0;
};

#endif
