// The file name is made up (the original's isn't known).
// The flip book widget, a sprite that animates through the cells of its texture. The names are made
// up.
// NON-MATCHING: 2 functions
#include "game/ui/widgets/unk_8026DB58.h"
#include "engine/objects/unk_8002780C.h"

// 0x8026DB58
// A sprite with no frames worked out yet
Struct_8026DB58::Struct_8026DB58(const Struct_8009A2A8& name)
    : Struct_801F4F98(name)
{
    unkA4 = 0.0f;
    unkB8 = 0.0f;
    unkBC = 0;
    unkC0 = true;
    unkC4 = 0.0f;
    unkC8 = 0;
    unkCC = 0.0f;
    unkE0 = 0;
    fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
    unkE4 = 0;
    unkE8 = false;
    unkEC.unk0 = 1.0f;
    unkEC.unk4 = 1.0f;
    unkF4 = false;
}

// 0x8026DC18
// Lets go of everything
Struct_8026DB58::~Struct_8026DB58()
{
    fn_vt1C();
}

// 0x8026DCBC
// Whether it's set up
bool Struct_8026DB58::fn_vt10()
{
    if (unk70) {
        return true;
    }
    return Struct_801F4F98::fn_vt10();
}

// 0x8026DCF0
// Adds a step to the sequence
void Struct_8026DB58::fn_8026DCF0(int frame, float time)
{
    Struct_8026DDA0* step = new Struct_8026DDA0;
    step->unk0 = frame;
    step->unk4 = time;
    unkD0.fn_80009A94(step);
}

// 0x8026DDA0
// Takes the step showing a frame out of the sequence
void Struct_8026DB58::fn_8026DDA0(int frame)
{
    // NON-MATCHING: first draft
    if (fn_hasSteps() && frame < unkBC) {
        for (unsigned int i = 0; i < unkD0.unk4; i++) {
            Struct_8026DDA0* step = unkD0.unk0[i];
            if (step != 0 && frame == step->unk0) {
                unkD0.fn_eraseOrdered(i);
                unkE0--;
                break;
            }
        }
    }
}

// 0x8026DE68
// Works out the frames the first time, then steps the animation on
bool Struct_8026DB58::fn_vt14(float dt)
{
    // NON-MATCHING: first draft
    if (unkF4) {
        return Struct_801F4F98::fn_vt14(dt);
    }
    if (unkE4 != 0) {
        if (unkC0) {
            float width = unk90.unk0;
            float cell = unkB8;
            float height = unk90.unk4;
            if (cell < width && cell < height) {
                int columns = width / cell;
                int rows = height / cell;
                float du = cell / width;
                float dv = cell / height;
                unkBC = columns * rows;
                for (int y = 0; y < rows; y++) {
                    for (int x = 0; x < columns; x++) {
                        Struct_8026DE68* f = new Struct_8026DE68;
                        f->unk0 = (float)x * du;
                        f->unk4 = (float)y * dv;
                        f->unk8 = (float)(x + 1) * du;
                        f->unkC = (float)(y + 1) * dv;
                        unkA8.fn_80009A94(f);
                    }
                }
            }
            if (unkCC == 0.0f) {
                unkCC = 1.0f;
            }
            if (unkD0.unk4 != 0) {
                fn_showFrame(unkD0.unk0[unkE0]->unk0);
                unkC4 = unkD0.unk0[unkE0]->unk4;
            } else {
                fn_showFrame(unkC8);
                unkC4 = unkCC;
            }
            unkC0 = false;
            return true;
        }
        if (fn_hasSteps()) {
            if (!unkE8) {
                if (unkC4 > unkD0.unk0[unkE0]->unk4) {
                    if (unkE0 >= (int)(unkD0.unk4 - 1)) {
                        unkE0 = 0;
                        unkC4 = 0.0f;
                    }
                    fn_showFrame(unkD0.unk0[unkE0]->unk0);
                    unkC4 = 0.0f;
                    unkE0++;
                } else {
                    unkC4 += dt;
                }
            }
        } else if (!unkE8) {
            if (unkC4 > unkCC) {
                fn_showFrame(unkC8);
                unkC8++;
                unkC4 = 0.0f;
                if (unkC8 == unkBC) {
                    unkC8 = 0;
                }
            } else {
                unkC4 += dt;
            }
        }
        return Struct_801F4F98::fn_vt14(dt);
    }
    return true;
}

// 0x8026E27C
// Draws it at its scale once the frames are worked out
bool Struct_8026DB58::fn_vt18(RwMatrix* m, unsigned int depth)
{
    if (unkE4 != 0 && !unkC0) {
        float cell = unkB8;
        Struct_801F_Size size(0.5f * (unkEC.unk0 * (cell / unk90.unk0)),
                              0.5f * (unkEC.unk4 * (cell / unk90.unk4)));
        fn_vt24(&size);
        return Struct_801F4F98::fn_vt18(m, depth);
    }
    return true;
}

// 0x8026E338
// Lets go of its texture, frees the frames and the sequence, and leaves
bool Struct_8026DB58::fn_vt1C()
{
    if (unk7C != 0) {
        unk7C->fn_80067BCC();
        unk7C = 0;
    }
    if (unk78 != 0) {
        unk78 = 0;
    }
    for (unsigned int i = 0; i < unkA8.unk4; i++) {
        if (unkA8.unk0[i] != 0) {
            delete unkA8.unk0[i];
            unkA8.fn_eraseOrdered(i);
            i--;
        }
    }
    for (unsigned int j = 0; j < unkD0.unk4; j++) {
        if (unkD0.unk0[j] != 0) {
            delete unkD0.unk0[j];
            unkD0.fn_eraseOrdered(j);
            j--;
        }
    }
    return Struct_801E8300::fn_vt1C();
}

// 0x8026E47C
// Pauses it or lets it go on
void Struct_8026DB58::fn_8026E47C(bool paused)
{
    if (unkE8 != paused) {
        unkE8 = paused;
        if (paused == true) {
            unkC4 = 0.0f;
        }
    }
}

// 0x8026E4A4
// Goes back to the start
void Struct_8026DB58::fn_8026E4A4()
{
    if (unkD0.unk4 != 0) {
        unkE0 = 0;
        fn_showFrame(unkD0.unk0[unkE0]->unk0);
    } else {
        unkC8 = 0;
        fn_showFrame(unkC8);
    }
    unkC4 = 0.0f;
    unkC0 = true;
}

// 0x8026E564
// Sets its scale
void Struct_8026DB58::fn_8026E564(const Struct_801F_Size* scale)
{
    unkEC = *scale;
    fn_scaleTo(unkEC.unk0, unkEC.unk4);
}

// 0x8026E588
// Shows a step of the sequence, or a frame if there's no sequence
void Struct_8026DB58::fn_8026E588(int index)
{
    if (fn_hasSteps()) {
        if (index < (int)unkD0.unk4) {
            unkE0 = index;
            fn_showFrame(unkD0.unk0[unkE0]->unk0);
            unkC4 = unkD0.unk0[unkE0]->unk4;
        }
    } else if (index < unkBC) {
        unkC8 = index;
        fn_showFrame(unkC8);
        unkC4 = unkCC;
    }
}

// 0x8026E81C
// The flip book's type
int Struct_8026DB58::fn_vt2C()
{
    return 8;
}
