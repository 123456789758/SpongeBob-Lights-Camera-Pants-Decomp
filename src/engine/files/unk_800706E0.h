#ifndef ENGINE_UNK_800706E0_H
#define ENGINE_UNK_800706E0_H

// The memory card's interface (the card is Struct_8006FC10, unk_8006FC10.cpp)
class Struct_800706E0 {
public:
    // 0x80021418
    virtual void fn_vt08() { delete this; }
    virtual void fn_vt0C() = 0;
    virtual int fn_vt10(int slot) = 0;
    virtual int fn_vt14(int slot) = 0;
    virtual int fn_vt18() = 0;
    virtual int fn_vt1C() = 0;
    virtual int fn_vt20() = 0;
    virtual int fn_vt24() = 0;
    virtual int fn_vt28() = 0;
    // Moves it on a frame
    virtual int fn_vt2C(float dt) = 0;
    virtual int fn_vt30(int* result) = 0;
    virtual int fn_vt34() = 0;
    virtual int fn_vt38() = 0;
    virtual int fn_vt3C() = 0;
    virtual int fn_vt40() = 0;
    virtual unsigned int fn_vt44() = 0;
    virtual int fn_vt48() = 0;
    // 0x80021450
    virtual ~Struct_800706E0() {}
};

// Makes the memory card
Struct_800706E0* fn_800706E0();

#endif
