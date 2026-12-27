#ifndef ENGINE_UNK_8000AB58_H
#define ENGINE_UNK_8000AB58_H

#include "engine/physics/unk_8000C478.h"
#include "engine/physics/unk_80007BC8.h"

// A mesh (kind 3): collision mesh data placed by a transform (unkA0, with its inverse at unkE0)
class Struct_8000AB58 : public Struct_80009DAC {
public:
    virtual bool fn_80009F0C(const Struct_80007C74* p);
    virtual bool fn_8000A5BC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             Struct_8000A870* hit);
    virtual bool fn_8000A5C4(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             Struct_8000A870* hit, float radius);
    virtual bool fn_8000A5CC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             const Struct_80007C74* extent, Struct_8000A870* hit);
    virtual bool fn_8000A5D4(int i, Struct_8000DBA0* poly) const;
    // Places the mesh by m
    virtual void fn_8000B1CC(const Struct_80007BC8* m);
    virtual void fn_8000A5DC(void* arg);
    virtual void fn_8000A2BC(const Struct_80007C74* p);
    Struct_8000AB58();
    virtual ~Struct_8000AB58();
    virtual bool fn_8000A59C(const Struct_80007C74* p0, const Struct_80007C74* p1, void* out);
    virtual bool fn_8000A5A4(float* point, void* out, float radius);
    virtual bool fn_8000A5AC(const Struct_80007C74* center, const Struct_80007C74* extent,
                             void* out);

    // Sets the mesh data (only while the mesh has no owner)
    bool fn_8000B118(Struct_8000C478* data);
    // Places the mesh by m (only while it has no owner)
    bool fn_8000B188(const Struct_80007BC8* m);

    /* 0xA0 */ Struct_80007BC8 unkA0;
    /* 0xE0 */ Struct_80007BC8 unkE0;
    /* 0x120 */ Struct_80007C74 unk120; // the mesh's center relative to its position
    /* 0x12C */ Struct_8000C478* unk12C;
};

#endif
