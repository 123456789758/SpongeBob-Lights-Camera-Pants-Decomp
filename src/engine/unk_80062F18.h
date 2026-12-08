#ifndef ENGINE_UNK_80062F18_H
#define ENGINE_UNK_80062F18_H

#include "engine/unk_80023FF8.h"
// The screen and what draws the world on it (unk_80062F18.cpp and the game's renderer). Placeholder
// names throughout.

// RenderWare (only the parts used)
struct RwFrame;
struct RwRaster;
struct RwV2d {
    float x;
    float y;
};
struct RwCamera {
    int unk0;
    RwFrame* unk4;
    int unk8[(0x60 - 0x8) / 4];
    // The rasters it draws into and its z buffer
    RwRaster* unk60;
    RwRaster* unk64;
    // The view window and offset
    RwV2d unk68;
    int unk70[2];
    RwV2d unk78;
};

class Struct_80023FF8;

// What draws the world for a camera (unk_80062F18.cpp)
class Struct_8010BFDC {
public:
    // Whether camera sees it
    bool fn_8010BFDC(RwCamera* camera);
    // Draws it
    void fn_8010C0BC();
    // The game camera it draws for (0 if none), lets go of it, and takes it on
    Struct_80023FF8* fn_8010C1A0();
    void fn_8010C218(Struct_80023FF8* camera);
    void fn_8010C3A8(Struct_80023FF8* camera, bool b, float t);
    // Switches to drawing for camera over t
    void fn_8010C6DC(Struct_80021F3C* camera, float t);

    int unk0[4];
    // How much it zooms the camera's view, up and across
    float unk10;
    float unk14;
};

class Struct_800633E8;

class Struct_8010D524 {
public:
    Struct_8010D524(Struct_800633E8* screen);
    ~Struct_8010D524();
    // Moves them on a frame
    void fn_8010D524(float dt);
    // Adds a drawer (0 if there are already 4); the first one added becomes the current one
    Struct_8010BFDC* fn_8010D5BC();
    // Lets go of the drawers
    void fn_8010D7FC();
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
    Struct_8010BFDC* fn_first() { return (int)unk0 > 0 ? unk8[0] : 0; }

    unsigned int unk0;
    // The sky
    Struct_8010BFDC* unk4;
    Struct_8010BFDC* unk8[4];
    // The current one
    Struct_8010BFDC* unk18;
    float unk1C;
    float unk20;
    float unk24;
    float unk28;
    Struct_800633E8* unk2C;
};

// The screen: the rasters drawn into and the z buffer, the aspect ratios, and what draws the world
class Struct_800633E8 {
public:
    Struct_800633E8();
    virtual ~Struct_800633E8();
    // Makes the rasters (a depth of -1 for none) and what draws the world
    bool fn_80063474(int width, int height, int depth, int zDepth, int type, int zType);
    // Lets go of them
    bool fn_800635B8();
    // A camera drawing into the rasters (unk_80063630.cpp)
    RwCamera* fn_80063630();

    // The aspect ratio things are drawn at
    float fn_aspect() { return unkC * unk10; }

    RwRaster* unk4;
    RwRaster* unk8;
    // The screen's aspect ratio and the pixels'
    float unkC;
    float unk10;
    // Whether the raster is not a plain camera one (its pixels are then square)
    bool unk14;
    Struct_8010D524* unk18;
};

// The screen
extern Struct_800633E8* lbl_804E676C;

#endif
