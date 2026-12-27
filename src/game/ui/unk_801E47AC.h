#ifndef GAME_UNK_801E47AC_H
#define GAME_UNK_801E47AC_H

// The screen manager (unk_801E47AC.cpp, with its script functions in unk_801E5EB4.cpp): the game
// system that keeps the screens by name, shows one at a time and is the view they're drawn in.
// Placeholder names throughout.

#include "engine/objects/unk_80021BB0.h"
#include "engine/world/unk_80061BC0.h"
#include "engine/files/unk_80063AFC.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/ui/unk_801E1008.h"
#include "gmVariable.h"

class gmMachine;
class gmUserObject;

// The screen manager
class Struct_801E47AC : public Struct_8002A6E8, public Struct_80061FC8, public Struct_8006C9A0 {
public:
    Struct_801E47AC();
    virtual ~Struct_801E47AC();
    // Starts it, steps it on, draws it and stops it
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual bool fn_vt50();
    // Sets every screen's widgets up
    virtual bool fn_vt54();
    // Makes a screen and adds it, adds one, and deletes one or all of them
    virtual Struct_801E1A2C* fn_vt58(const Struct_8009A2A8& name, const Struct_8009A2A8& back);
    virtual bool fn_vt5C(Struct_801E1A2C* screen, const Struct_8009A2A8& back);
    virtual bool fn_vt60(const Struct_8009A2A8& name);
    virtual bool fn_vt64();
    // Makes the screens of a file
    virtual bool fn_vt68(const char* file);
    // The screen with that name, and shows it
    virtual Struct_801E1A2C* fn_vt6C(const Struct_8009A2A8& name);
    virtual bool fn_vt70(const Struct_8009A2A8& name);
    // Sets the name scripts get for leaving, and the size of the view
    virtual void fn_vt74(const Struct_8009A2A8& name);
    virtual void fn_vt78(const Struct_801F_Size* size);
    // 0x80198F68
    virtual void fn_vt7C(Struct_801F_Size* size) const { *size = unkB0; }
    // 0x80198F34
    // The view's width, height and aspect ratio
    virtual float fn_vt80() {
        Struct_801F_Size size;
        fn_vt7C(&size);
        return size.unk0;
    }
    virtual float fn_vt84();
    virtual float fn_vt88();
    virtual float fn_vt8C();
    // Whether widgets are drawn at depths
    virtual bool fn_vt90();
    // Whether every screen has loaded
    virtual bool fn_vt94();

    // Its script object (made the first time), and forgetting it (in unk_801E5EB4.cpp)
    gmUserObject* fn_801E59C4();
    void fn_801E5A14();
    // Sets the matrix the screens are drawn with
    void fn_801E4E30(const RwMatrixTag* m);
    // Moves a screen to another manager
    bool fn_801E5770(const Struct_8009A2A8& name, Struct_801E47AC* other);
    // 0x801E82D4
    // The name a layout gets when none's given
    Struct_8009A2A8 fn_801E82D4() { return Struct_8009A2A8("Layout01"); }
    // Shows or hides the debug level select
    bool fn_801E5920(bool on);
    // Forgets the screen and deletes it
    void fn_delete(Struct_801E1A2C* s) {
        if (unk58 == s) {
            unk58 = 0;
        }
        if (unk54 == s) {
            unk54 = 0;
            if (unk58 != 0) {
                unk54 = unk58;
                unk58 = 0;
            }
        }
        if (s != 0) {
            delete s;
        }
    }
    bool fn_release(Struct_801E1A2C* s) {
        if (s != 0) {
            fn_delete(s);
            return true;
        }
        return false;
    }

    /* 0x34 */ Struct_80126020<Struct_801E1A2C*> unk34;  // the screens
    /* 0x40 */ Struct_80009A94<void (*)()> unk40;  // called when it's destroyed
    /* 0x50 */ gmUserObject* unk50;
    /* 0x54 */ Struct_801E1A2C* unk54;  // the screen shown
    /* 0x58 */ Struct_801E1A2C* unk58;  // the one to show next
    /* 0x5C */ Struct_8009A2A8 unk5C;  // the back layout of screens from files
    /* 0x60 */ bool unk60;  // whether everything has loaded
    /* 0x70 */ Struct_80031DC8_Matrix unk70;
    /* 0xB0 */ Struct_801F_Size unkB0;  // the view's size
    /* 0xB8 */ bool unkB8;  // whether the debug level select is shown
};

#endif
