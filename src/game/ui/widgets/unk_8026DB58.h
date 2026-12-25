#ifndef GAME_UNK_8026DB58_H
#define GAME_UNK_8026DB58_H

#include "game/ui/widgets/unk_801F4F98.h"

// The flip book widget, a sprite that animates through the cells of its texture
// (unk_8026DB58.cpp). The names are made up.

// A frame of a flip book: its texture coordinates
struct Struct_8026DE68 {
    // NON-MATCHING: first draft
    Struct_8026DE68() : unk0(0.0f), unk4(0.0f), unk8(0.0f), unkC(0.0f) {}

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
};

// A step of a flip book's sequence: the frame and how long it shows
struct Struct_8026DDA0 {
    // NON-MATCHING: first draft
    Struct_8026DDA0() : unk0(0), unk4(0.0f) {}

    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
};

// A sprite that plays the frames of a square-celled texture, in order or in a given sequence
class Struct_8026DB58 : public Struct_801F4F98 {
public:
    Struct_8026DB58(const Struct_8009A2A8& name);
    virtual ~Struct_8026DB58();
    virtual bool fn_vt10();
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18(RwMatrix* m, unsigned int depth);
    virtual bool fn_vt1C();
    virtual int fn_vt2C();

    // Adds a step to the sequence, and takes out the one showing a frame
    void fn_8026DCF0(int frame, float time);
    void fn_8026DDA0(int frame);
    // Pauses it, restarts it, sets its scale and shows a step or frame
    void fn_8026E47C(bool paused);
    void fn_8026E4A4();
    void fn_8026E564(const Struct_801F_Size* scale);
    void fn_8026E588(int index);

    bool fn_hasSteps() const
    {
        // NON-MATCHING: first draft
        return unkD0.unk4 != 0 ? true : false;
    }
    // Shows a frame of the texture
    void fn_showFrame(int i)
    {
        // NON-MATCHING: first draft
        Struct_8026DE68* f = unkA8.unk0[i];
        fn_801F5DC8(f->unk0, f->unk4, f->unk8, f->unkC, 0.0f, 3);
    }

    /* 0xA4 */ float unkA4;
    /* 0xA8 */ Struct_80009A94<Struct_8026DE68*> unkA8;  // the frames
    /* 0xB8 */ float unkB8;                              // the size of a cell of the texture
    /* 0xBC */ int unkBC;                                // how many frames there are
    /* 0xC0 */ bool unkC0;                               // whether the frames need working out
    /* 0xC4 */ float unkC4;                              // how long the frame has shown
    /* 0xC8 */ int unkC8;                                // the frame shown
    /* 0xCC */ float unkCC;                              // how long a frame shows
    /* 0xD0 */ Struct_80009A94<Struct_8026DDA0*> unkD0;  // the sequence
    /* 0xE0 */ int unkE0;                                // the step shown
    /* 0xE4 */ int unkE4;                                // whether it's a flip book (0: a sprite)
    /* 0xE8 */ bool unkE8;                               // paused
    /* 0xEC */ Struct_801F_Size unkEC;                   // the scale
    /* 0xF4 */ bool unkF4;                               // draws as a plain sprite
};

#endif
