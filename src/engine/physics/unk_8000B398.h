#ifndef ENGINE_UNK_8000B398_H
#define ENGINE_UNK_8000B398_H

#include "engine/physics/unk_8000AB58.h"
#include "engine/physics/unk_80007BC8.h"

// A moving mesh (kind 5): a mesh that also keeps where it's going (unk140, with its inverse at
// unk180)
class Struct_8000B398 : public Struct_8000AB58 {
public:
    Struct_8000B398();
    virtual ~Struct_8000B398();
    virtual bool fn_80009F0C(const Struct_80007C74* p);
    virtual void fn_80009F64(Struct_80007C74* center, Struct_80007C74* extent);
    virtual void fn_8000A2BC(const Struct_80007C74* p);

    // Moves the mesh to m (only while it has an owner, which is told)
    bool fn_8000B640(const Struct_80007BC8* m);

    bool unk130;
    int unk134;
    int unk138;
    int unk13C;
    Struct_80007BC8 unk140;
    Struct_80007BC8 unk180;
};

#endif
