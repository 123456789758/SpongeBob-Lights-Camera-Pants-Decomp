#ifndef ENGINE_UNK_80310BE0_H
#define ENGINE_UNK_80310BE0_H

// RenderWare's raster: the pixels of an image as the hardware takes them (its size, depth and
// format).

struct RwRaster {
    /* 0x00 */ RwRaster* parent;
    /* 0x04 */ unsigned char* cpPixels;
    /* 0x08 */ unsigned char* palette;
    /* 0x0C */ int width;
    /* 0x10 */ int height;
    /* 0x14 */ int depth;
    /* 0x18 */ int stride;
    /* 0x1C */ short nOffsetX;
    /* 0x1E */ short nOffsetY;
    /* 0x20 */ unsigned char cType;
    /* 0x21 */ unsigned char cFlags;
    /* 0x22 */ unsigned char privateFlags;
    /* 0x23 */ unsigned char cFormat;
    /* 0x24 */ unsigned char* originalPixels;
    /* 0x28 */ int originalWidth;
    /* 0x2C */ int originalHeight;
    /* 0x30 */ int originalStride;
};

#endif
