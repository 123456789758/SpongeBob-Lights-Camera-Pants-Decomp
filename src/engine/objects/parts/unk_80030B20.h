#ifndef ENGINE_UNK_80030B20_H
#define ENGINE_UNK_80030B20_H

#include "engine/objects/unk_80021BB0.h"

class Struct_80009DAC;

// A collision part (made by fn_80030538, its code in unk_800304C4.cpp): a collision object kept at
// the object, offset by unk8, and put in the world's collision world while it's in (unk18)
class Struct_80030D80 : public Struct_80023F8C {
public:
    Struct_80030D80() {
        unk14 = 0;
        unk8.x = unk8.y = unk8.z = 0.0f;
        unk18 = true;
        unk19 = true;
    }
    virtual ~Struct_80030D80();
    virtual void fn_vt0C();
    // Switches it on (giving a mesh the collision data of the object's model) and off
    virtual bool fn_vt14();
    virtual void fn_vt18();
    // Puts the collision object in the collision world, or takes it out
    virtual bool fn_vt20(bool in);

    // Places the collision object by m (only while it isn't in the collision world)
    bool fn_80030B20(const RwMatrixTag* m);
    // Moves the object to m. Out of the collision world its frame is set to m; in it, the collision
    // object is moved (unless noMove) and the frame takes m's axes (if axes) but keeps its position
    bool fn_80030BD8(const RwMatrixTag* m, bool axes, bool noMove);
    // Moves the object's frame to where the collision object is
    void fn_80030D80();

    /* 0x08 */ Struct_80007C74 unk8;
    /* 0x14 */ Struct_80009DAC* unk14;
    /* 0x18 */ bool unk18;
    /* 0x19 */ bool unk19;
};

Struct_80030D80* fn_80030538(Struct_80021F3C* o);

#endif
