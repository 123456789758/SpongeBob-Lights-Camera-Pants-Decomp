#ifndef GAME_UNK_8018C3A0_H
#define GAME_UNK_8018C3A0_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/objects/parts/unk_80042014.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801AB774.h"

// Jellyfish Jamboree: The end of the net catcher and the jellyfish extractor's object
// (unk_8018C3A0.cpp). Placeholder names throughout.

class Struct_8017C9BC;

// What the extractor's object is made from
struct Struct_8018C3A0_Data : public Struct_80027AC4 {
    // The animation it plays
    /* 0x78 */ const char* unk78;
};

// The jellyfish extractor's object (type 0x53): a machine whose arm swivels up, with a jar the
// jelly fills and a gauge
class Struct_8018C3A0 : public Struct_80027A14 {
public:
    Struct_8018C3A0(const Struct_80026CAC& h);
    virtual ~Struct_8018C3A0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual void fn_vt10();
    // Its object type (0x8018CA40)
    virtual unsigned int fn_vt44();

    // Swivels the arm (once a frame it's drawn)
    void fn_8018C8B0();

    // The animation it plays
    /* 0x70 */ const char* unk70;
    // The bones: the hands, where the jam's level goes, and the first and last of the arm
    /* 0x74 */ int unk74;
    /* 0x78 */ int unk78;
    /* 0x7C */ int unk7C;
    /* 0x80 */ int unk80;
    /* 0x84 */ int unk84;
    // The jar's full height, and the gauge needle's ends
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    // The way it faces, and where the jam's level is
    /* 0x94 */ Struct_80007C74 unk94;
    /* 0xA0 */ Struct_80007C74 unkA0;
    // The arm's angle
    /* 0xAC */ float unkAC;
    // Whether the arm's been swivelled this frame
    /* 0xB0 */ bool unkB0;
};

// The mode part of o
Struct_8017C9BC* fn_8018C87C(Struct_80021F3C* o);
// Swivels the arm before the extractor's model is drawn
void fn_8018C884(Struct_80042090* p);

#endif
