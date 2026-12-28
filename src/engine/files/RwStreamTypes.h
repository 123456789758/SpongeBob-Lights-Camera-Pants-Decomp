#ifndef ENGINE_RWSTREAMTYPES_H
#define ENGINE_RWSTREAMTYPES_H

// The file name is made up (the original's isn't known).
// What RenderWare's streams take and give: the functions of a custom stream, and what a chunk's
// header tells. The type and field names are RenderWare's.

struct RwStreamCustom {
    /* 0x00 */ int (*sfnclose)(void* data);
    /* 0x04 */ unsigned int (*sfnread)(void* data, void* buffer, unsigned int length);
    /* 0x08 */ int (*sfnwrite)(void* data, const void* buffer, unsigned int length);
    /* 0x0C */ int (*sfnskip)(void* data, unsigned int offset);
    /* 0x10 */ void* data;
};

struct RwChunkHeaderInfo {
    /* 0x00 */ unsigned int type;
    /* 0x04 */ unsigned int length;
    /* 0x08 */ unsigned int version;
    /* 0x0C */ unsigned int buildNum;
    /* 0x10 */ int isComplex;
};

#endif
