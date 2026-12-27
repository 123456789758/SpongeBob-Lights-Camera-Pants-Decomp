#ifndef ENGINE_UNK_80304924_H
#define ENGINE_UNK_80304924_H

// RenderWare's colour, in bytes and in floats.

struct RwRGBA {
    /* 0x00 */ unsigned char red;
    /* 0x01 */ unsigned char green;
    /* 0x02 */ unsigned char blue;
    /* 0x03 */ unsigned char alpha;
};

struct RwRGBAReal {
    /* 0x00 */ float red;
    /* 0x04 */ float green;
    /* 0x08 */ float blue;
    /* 0x0C */ float alpha;
};

#endif
