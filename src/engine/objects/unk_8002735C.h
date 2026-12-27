#ifndef ENGINE_UNK_8002735C_H
#define ENGINE_UNK_8002735C_H

#include "engine/objects/unk_80027A14.h"

// An object of type 7
class Struct_8002735C : public Struct_80027A14 {
public:
    Struct_8002735C(const Struct_80026CAC& h, int type);
    virtual ~Struct_8002735C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x80027430
    virtual unsigned int fn_vt44() { return 7; }
};

#endif
