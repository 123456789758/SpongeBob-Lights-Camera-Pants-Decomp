#ifndef GAME_UNK_801E1008_H
#define GAME_UNK_801E1008_H

// The screen (unk_801E1008.cpp): a list of widgets in drawing order, the resources they use and a
// fade. Placeholder names throughout.

#include "game/ui/widgets/unk_801EB138.h"

class gmMachine;
class gmThread;
class gmUserObject;
struct Struct_8006784C;
class Struct_801E47AC;

// A growable array of the resources a screen holds
struct Struct_801E2D80 {
    Struct_801E2D80() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    ~Struct_801E2D80() {
        if (unk0 != 0) {
            operator delete[](unk0);
        }
    }

    void fn_add(Struct_8006784C* r) {
        if (unk4 >= unk8) {
            fn_801E2D80(unk4 + 1, false);
        }
        unk0[unk4++] = r;
    }
    void fn_free() {
        if (unk0 != 0) {
            operator delete[](unk0);
            unk0 = 0;
        }
        unk8 = 0;
        unk4 = 0;
    }
    // Grows the capacity to at least n
    void fn_801E2D80(unsigned int n, bool);

    /* 0x00 */ Struct_8006784C** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

// A screen: widgets in drawing order
class Struct_801E1A2C {
public:
    Struct_801E1A2C(const Struct_8009A2A8& name);
    virtual ~Struct_801E1A2C();
    // Starts a fade: 1 in, 2 out
    virtual void fn_vt0C(int mode);
    // Ends a finished fade
    virtual bool fn_vt10();
    virtual void fn_vt14(bool b, bool x = false);
    // Sets the widgets up
    virtual bool fn_vt18();
    // Steps it on by dt, draws it and releases it
    virtual bool fn_vt1C(float dt);
    virtual bool fn_vt20(RwMatrixTag* m);
    virtual bool fn_vt24();
    // Whether everything it needs has loaded
    virtual bool fn_vt28();
    // Whether the fade's done
    virtual bool fn_vt2C();
    // Steps the fade on by dt
    virtual void fn_vt30(float dt);

    // Makes a widget of the given type and puts it in at index
    Struct_801E8300* fn_801E155C(const Struct_8009A2A8& name, int type, int index);
    // The same, putting it in where the widget named before is
    Struct_801E8300* fn_801E1774(const Struct_8009A2A8& name, int type,
                                 const Struct_8009A2A8& before);
    // Puts w in where the widget with that name is (at the end if there's none)
    bool fn_801E198C(Struct_801E8300* w, const Struct_8009A2A8& name);
    // Puts w in at index (at the end if it's -1)
    bool fn_801E1A2C(Struct_801E8300* w, int index);
    // Deletes a widget, by name or itself
    bool fn_801E1B80(const Struct_8009A2A8& name);
    bool fn_801E1C90(Struct_801E8300* w);
    // Deletes every widget
    bool fn_801E1DAC();
    // The widget with that name, and its index
    Struct_801E8300* fn_801E1E7C(const Struct_8009A2A8& name) const;
    int fn_801E1EF4(const Struct_8009A2A8& name) const;
    // Changes the alpha over time
    void fn_801E1FD8(float value, float time);
    // Shows or hides every widget
    void fn_801E2030(bool visible);
    // How many widgets are visible
    int fn_801E20B0();
    // Moves w to the back, and to the front, of the drawing order
    void fn_801E20F0(Struct_801E8300* w);
    void fn_801E220C(Struct_801E8300* w);
    // Loads a resource and holds it
    bool fn_801E243C(const char* name, const char* type);
    // Lays the widgets out
    void fn_801E2608();

    void fn_801E2C34(int state);
    gmUserObject* fn_801E2C3C();
    void fn_801E2C8C();

    // 0x801EB130
    // Its alpha
    float fn_801EB130() const {
        return unk50;
    }

    /* 0x04 */ Struct_801EAE78 unk4;  // its widgets
    /* 0x14 */ gmUserObject* unk14;  // its script object
    /* 0x18 */ Struct_8009A2A8 unk18;  // its name
    /* 0x1C */ Struct_801E47AC* unk1C;  // the manager it's in: the view it's drawn in
    /* 0x20 */ Struct_801E2D80 unk20;  // its resources
    /* 0x30 */ Struct_8009A2A8 unk30;
    /* 0x34 */ int unk34;  // the chosen widget (-1 if none)
    /* 0x38 */ int unk38;
    /* 0x3C */ int unk3C;  // state: 0 idle, 1 loading, 2 fading, 3 faded
    /* 0x40 */ int unk40;  // the state to go back to
    /* 0x44 */ int unk44;
    /* 0x48 */ int unk48;  // how the layout is justified
    /* 0x4C */ float unk4C;  // the gap between laid out widgets
    /* 0x50 */ float unk50;  // alpha
    /* 0x54 */ float unk54;  // the alpha it's going to
    /* 0x58 */ float unk58;  // how fast it changes
    /* 0x5C */ int unk5C;
    /* 0x60 */ int unk60;
    /* 0x64 */ int unk64;  // the fade's mode
    /* 0x68 */ bool unk68;  // whether it's drawn
    /* 0x69 */ bool unk69;
    /* 0x6A */ bool unk6A;  // whether it has loaded
};

#endif
