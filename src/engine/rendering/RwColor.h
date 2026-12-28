#ifndef ENGINE_RWCOLOR_H
#define ENGINE_RWCOLOR_H

// The file name is made up (the original's isn't known).
// RenderWare's color, in bytes and in floats. The names are RenderWare's.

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

inline void SetColor(RwRGBAReal* a_color, float a_red, float a_green, float a_blue, float a_alpha) {
    a_color->red = a_red;
    a_color->green = a_green;
    a_color->blue = a_blue;
    a_color->alpha = a_alpha;
}

#endif
