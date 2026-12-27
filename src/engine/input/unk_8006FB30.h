#ifndef ENGINE_UNK_8006FB30_H
#define ENGINE_UNK_8006FB30_H

class Struct_80029550;

// The controller pads' interface (the pads are Struct_8006F8C0, unk_8006F8C0.cpp): it keeps a stack
// of masks saying which pads can be read (pushed and popped in unk_80041FE8.cpp)
class Struct_8006FB30 {
public:
    Struct_8006FB30() {
        unk4 = 0;
        fn_80041FE8(-1);
    }
    // 0x80021518
    virtual void fn_vt08() { delete this; }
    // The pad on chan, if it's connected and the mask on top lets it be read (0 if not)
    virtual Struct_80029550* fn_vt0C(int chan, unsigned int mask) = 0;
    virtual void fn_vt10(int chan, bool on) = 0;
    // The status of the pad on chan
    virtual int fn_vt14(int chan) = 0;
    virtual bool fn_vt18(int chan, const unsigned char* a, int b) = 0;
    virtual int fn_vt1C() = 0;
    virtual int fn_vt20() = 0;
    // Moves it on a frame
    virtual void fn_vt24(float dt) = 0;
    // 0x80021598
    virtual int fn_vt28() { return 0; }
    // 0x800215A0
    virtual int fn_vt2C() { return 0; }
    // 0x80021550
    virtual ~Struct_8006FB30() {}

    // Pushes a mask, and pops it (the mask given isn't looked at)
    void fn_80041FE8(unsigned int mask);
    void fn_80042004(unsigned int mask);

    /* 0x04 */ int unk4;
    /* 0x08 */ unsigned int unk8[16];
};

// Makes the pads
Struct_8006FB30* fn_8006FB30();

#endif
