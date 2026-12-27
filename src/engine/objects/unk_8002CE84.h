#ifndef ENGINE_UNK_8002CE84_H
#define ENGINE_UNK_8002CE84_H

#include "engine/objects/unk_80023F8C.h"

// A part of an object that's updated while it's in a room (it's on one of the world's lists then)
class Struct_8002CE84_Base {
public:
    Struct_8002CE84_Base() {
        unk0 = -1;
        unk4 = 0;
    }
    /* 0x00 */ unsigned int unk0;
    // When it was put on the list
    /* 0x04 */ int unk4;
};

class Struct_8002CE84 : public Struct_8002CE84_Base,
                        public Struct_80023F8C,
                        public Struct_80008A8C {
public:
    Struct_8002CE84(Struct_80021F3C* o, unsigned int rooms, int x);
    virtual ~Struct_8002CE84();
    // Steps it on by dt
    virtual void fn_vt2C(float dt) = 0;
    // 0x80023FA4
    // Switches it on
    virtual bool fn_vt14() { return true; }
    // 0x8002CE94
    virtual void fn_vt34() {}
    // 0x8002CE98
    // Sets a property from text (false if it has no such property)
    virtual int fn_vt38(const char* name, const char* value) { return 0; }

    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ int unk20;
    // Which rooms it's updated in: the ones the object's camera is in (4), its other rooms (2),
    // or any (1)
    /* 0x24 */ unsigned int unk24;
};

#endif
