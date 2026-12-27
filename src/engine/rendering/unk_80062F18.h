#ifndef ENGINE_UNK_80062F18_H
#define ENGINE_UNK_80062F18_H

#include "engine/camera/unk_80023FF8.h"
#include "engine/math/unk_80309484.h"
#include "engine/camera/unk_8030B280.h"

// The screen and what draws the world on it (unk_800633E8.cpp and the game's renderer). Placeholder
// names throughout.

// RenderWare (only the parts used)
struct RwFrame;
struct RwRaster;
class Struct_80023FF8;

// What draws the world for the cameras, and the list of those (unk_8010BC20.h)
class Struct_8010BFDC;
class Struct_8010D524;

// The screen: the rasters drawn into and the z buffer, the aspect ratios, and what draws the world
class Struct_800633E8 {
public:
    Struct_800633E8();
    virtual ~Struct_800633E8();
    // Makes the rasters (a depth of -1 for none) and what draws the world
    bool fn_80063474(int width, int height, int depth, int zDepth, int type, int zType);
    // Lets go of them
    bool fn_800635B8();
    // A camera drawing into the rasters
    RwCamera* fn_80063630();

    // The aspect ratio things are drawn at
    float fn_aspect() { return unkC * unk10; }
    float fn_ratio() const { return unkC; }
    float fn_pixelRatio() const { return unk10; }
    RwRaster* fn_raster() const { return unk4; }
    RwRaster* fn_depthRaster() const { return unk8; }

    /* 0x04 */ RwRaster* unk4;
    /* 0x08 */ RwRaster* unk8;
    // The screen's aspect ratio and the pixels'
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    // Whether the raster is not a plain camera one (its pixels are then square)
    /* 0x14 */ bool unk14;
    /* 0x18 */ Struct_8010D524* unk18;
};

// The screen
extern Struct_800633E8* lbl_804E676C;

#endif
