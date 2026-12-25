#ifndef GAME_UNK_8010BC20_H
#define GAME_UNK_8010BC20_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/files/unk_80063AFC.h"

// The viewports (unk_8010BC20.cpp): what draws the world for the cameras on the screen, split up
// between them, fading over them, and the script functions of the viewports and of the cameras
// they use. Also the script functions of the characters' scores. Placeholder names throughout.
// The screen they're on and RenderWare's camera are in unk_80062F18.h.

class gmMachine;
class gmThread;

// RenderWare (only the parts used)
struct RwRaster {
    /* 0x00 */ int unk0[3];
    // Its size and its depth
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
};
struct RwRect {
    /* 0x00 */ int x;
    /* 0x04 */ int y;
    /* 0x08 */ int w;
    /* 0x0C */ int h;
};
// The fade over a viewport: the colour it starts from and the one it goes to, how fast it goes,
// how far it has gone and how deep it is
class Struct_8010BFDC_Fade : public Struct_8006C9A0 {
public:
    // The colour it has now
    void fn_colour(RwRGBAReal* out) const {
        float t = unk34;
        out->red = t * (unk20.red - unk10.red) + unk10.red;
        out->green = t * (unk20.green - unk10.green) + unk10.green;
        out->blue = t * (unk20.blue - unk10.blue) + unk10.blue;
        out->alpha = t * (unk20.alpha - unk10.alpha) + unk10.alpha;
    }

    /* 0x10 */ RwRGBAReal unk10;
    /* 0x20 */ RwRGBAReal unk20;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ int unk38;
};

// A part of the screen: where, and its two sizes (all as parts of the screen)
struct Struct_8010BFDC_Rect {
    Struct_8010BFDC_Rect() { unk0 = unk4 = unk8 = unkC = 0.0f; }
    void fn_setPos(float x, float y) {
        unk0 = x;
        unk4 = y;
    }
    void fn_setSize(float a, float b) {
        unk8 = a;
        unkC = b;
    }
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
};

// A transform that starts as the identity
struct Struct_8010BFDC_Matrix : public Struct_80007BC8 {
    Struct_8010BFDC_Matrix() { fn_reset(); }
    // Makes it the identity
    void fn_reset() {
        fn_set(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
        fn_setFlags(0);
    }
    // Sets it: the x of each row, then the y, then the z
    void fn_set(float rx, float ux, float ax, float px, float ry, float uy, float ay, float py, float rz, float uz,
                float az, float pz) {
        unk0.x = rx;
        unk10.x = ux;
        unk20.x = ax;
        unk30.x = px;
        unk0.y = ry;
        unk10.y = uy;
        unk20.y = ay;
        unk30.y = py;
        unk0.z = rz;
        unk10.z = uz;
        unk20.z = az;
        unk30.z = pz;
    }
    // Sets the word after each row
    void fn_setFlags(int flags) {
        unkC = flags;
        unk1C = flags;
        unk2C = flags;
        unk3C = flags;
    }
};

// What draws the world for the cameras on one part of the screen (and for the sky, which has no
// part of its own)
class Struct_8010BFDC {
public:
    Struct_8010BFDC(Struct_800633E8* screen, int index);
    virtual ~Struct_8010BFDC();

    // Whether the camera sees it
    bool fn_8010BFDC(RwCamera* camera);
    // Draws it
    void fn_8010C0BC();
    // The game camera it draws for (0 if none), lets go of it, and takes it on
    Struct_80023FF8* fn_8010C1A0();
    void fn_8010C218(Struct_80023FF8* camera);
    bool fn_8010C3A8(Struct_80023FF8* camera, bool replace, float t);
    // Switches to drawing for camera over t
    bool fn_8010C6DC(Struct_80021F3C* camera, float t);
    // Moves it on a frame
    void fn_8010BE7C(float dt);
    // Lets go of all the cameras
    void fn_8010C2F0();
    // Goes back to the camera before the last one over t
    void fn_8010C9A0(float t);
    // Moves the fade on a frame
    void fn_8010D2AC(float dt);

    // Whether index is that of the one for the sky
    static bool fn_isSky(int index) { return index < 0; }
    // Sets the part of the camera's view window
    void fn_setWindow(float x, float y) {
        unk54 = y;
        unk50 = x;
    }
    // Whether the fade has finished
    bool fn_fadeDone() { return unk4 == 0 || unk4->unk30 < 0.01f; }
    // Whether it is on, whether it shows, and whether it draws (it's on and it shows)
    bool fn_active() const { return unk24_7 != 0; }
    bool fn_visible() const { return unk24_6 != 0; }
    bool fn_shown() const { return unk24_6 && unk24_7; }
    // Sets whether it is on (it draws only when it's on) and whether it shows
    void fn_setActive(bool on) {
        if (on != fn_active()) {
            unk24_7 = on;
            if (fn_shown()) {
                Struct_80023FF8* camera = fn_8010C1A0();
                if (camera != 0) {
                    camera->fn_80024F5C(false);
                }
            }
        }
    }
    void fn_setVisible(bool on) {
        if (on != fn_visible()) {
            unk24_6 = on;
            if (fn_shown()) {
                Struct_80023FF8* camera = fn_8010C1A0();
                if (camera != 0) {
                    camera->fn_80024F5C(false);
                }
            }
        }
    }
    // Puts it at x, y, w wide and h tall (as parts of the screen), and makes the rasters it draws
    // into (a part of the screen's own unless it's all of it)
    void fn_setRect(float x, float y, float w, float h);

    // The fade over it (0 if none)
    /* 0x04 */ Struct_8010BFDC_Fade* unk4;
    // The part of the screen: where, how tall and how wide
    /* 0x08 */ Struct_8010BFDC_Rect unk8;
    // How much it stretches the camera's view, up and across
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    // Which viewport it is (-1 for the sky)
    /* 0x20 */ int unk20;
    // Whether it is on, whether it shows, whether it is all of the screen, whether it owns the
    // rasters it draws into and whether the fade is over it (bits 7 to 3)
    /* 0x24:0 */ signed char unk24_7 : 1;
    /* 0x24:1 */ signed char unk24_6 : 1;
    /* 0x24:2 */ signed char unk24_5 : 1;
    /* 0x24:3 */ signed char unk24_4 : 1;
    /* 0x24:4 */ signed char unk24_3 : 1;
    /* 0x28 */ Struct_800633E8* unk28;
    /* 0x2C */ RwRaster* unk2C;
    /* 0x30 */ RwRaster* unk30;
    // The cameras it draws for (the last one is the one in use)
    /* 0x34 */ Struct_80009A94<Struct_80026CAC> unk34;
    /* 0x44 */ int unk44[3];
    // The part of the camera's view window, and its view
    /* 0x50 */ float unk50;
    /* 0x54 */ float unk54;
    /* 0x60 */ Struct_8010BFDC_Matrix unk60;
    // The corners of its view
    /* 0xA0 */ Struct_80007C74 unkA0[8];
    /* 0x100 */ bool unk100;
};

// The viewports: up to four, the sky and which one is the current one
class Struct_8010D524 {
public:
    Struct_8010D524(Struct_800633E8* screen);
    ~Struct_8010D524();
    // Moves them on a frame
    void fn_8010D524(float dt);
    // Adds a viewport (0 if there are already 4); the first one added becomes the current one
    Struct_8010BFDC* fn_8010D5BC();
    // Lets go of the viewports
    void fn_8010D7FC();
    // Makes the one at i the whole screen (false if it isn't on)
    bool fn_8010D894(int i);
    // Puts the viewports back where they were
    void fn_8010DE64();
    // Splits the screen between a first group of viewports and a second one
    bool fn_8010E20C(bool across, unsigned int first, unsigned int second, float split);
    // Splits the part of the screen that's safe to draw on between n of them
    bool fn_8010F608(bool across, unsigned int n, bool offset);
    // The one at i (0 if none)
    Struct_8010BFDC* fn_get(int i) {
        bool valid = false;
        if (i >= 0 && i < (int)unk0) {
            valid = true;
        }
        if (valid) {
            return unk8[i];
        }
        return 0;
    }

    // The first one (0 if none)
    Struct_8010BFDC* fn_first() const { return (int)unk0 > 0 ? unk8[0] : 0; }

    /* 0x00 */ unsigned int unk0;
    // The sky
    /* 0x04 */ Struct_8010BFDC* unk4;
    /* 0x08 */ Struct_8010BFDC* unk8[4];
    // The current one, and where it was, how wide and how tall, before it was made the whole screen
    /* 0x18 */ Struct_8010BFDC* unk18;
    /* 0x1C */ Struct_8010BFDC_Rect unk1C;
    /* 0x2C */ Struct_800633E8* unk2C;
};

// The script functions of the characters' scores, the viewports and the cameras
int fn_8010B834(gmThread* a_thread);
int fn_8010B914(gmThread* a_thread);
int fn_8010B9EC(gmThread* a_thread);
int fn_801102DC(gmThread* a_thread);
int fn_801103E8(gmThread* a_thread);
int fn_8011054C(gmThread* a_thread);
int fn_80110654(gmThread* a_thread);
int fn_801106CC(gmThread* a_thread);
int fn_80110704(gmThread* a_thread);
int fn_8011087C(gmThread* a_thread);
int fn_80110B0C(gmThread* a_thread);
int fn_80110DA4(gmThread* a_thread);
int fn_80110EB4(gmThread* a_thread);
int fn_80110FF0(gmThread* a_thread);
int fn_80111174(gmThread* a_thread);

// The fade over the viewport: its colour now (false if it has none)
extern "C" bool fn_8010D39C(Struct_8010BFDC* view, RwRGBAReal* colour);
// Fades the viewport to the colour over t (if it isn't already fading deeper)
extern "C" void fn_8010CC1C(Struct_8010BFDC* view, float t, const RwRGBAReal* colour, int depth);
// Whether the fade has finished
extern "C" bool fn_8010CE40(Struct_8010BFDC* view);
// Takes the camera's view for the viewport to draw
extern "C" void fn_8010D110(Struct_8010BFDC* view, RwCamera* camera);

// Where p is on the screen (and how far the view window is moved); false if it can't be said
bool fn_8010CE68(const Struct_8010BFDC* d, const Struct_80007C74* p, float* out, float* scale);
// Where the viewport is: x, y, width and height
void fn_8010C17C(const Struct_8010BFDC* d, float* x, float* y, float* w, float* h);
// The plane through the viewport's corners
Struct_8000DCDC fn_8010CF2C(const Struct_8010BFDC* d);
// Starts the fade in over the viewport
void fn_80111494(Struct_8010BFDC* view, int depth, float t);

// Adds the script functions of the viewports and the cameras
void fn_80111438(gmMachine* a_machine);
// Adds the script functions of the characters' scores
void fn_8010BBC8(gmMachine* a_machine);

// What draws the game's camera, whether the cameras' modes move, and what the viewports are on the
// screen
extern Struct_8010BFDC* lbl_804E6A18;
extern bool lbl_804E6A1C;
extern Struct_8010D524* lbl_804E6A20;

#endif
