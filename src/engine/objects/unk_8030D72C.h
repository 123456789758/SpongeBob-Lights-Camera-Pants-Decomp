#ifndef ENGINE_UNK_8030D72C_H
#define ENGINE_UNK_8030D72C_H

// What RenderWare's objects start with, and its linked lists. An object's parent is the frame it's
// attached to.

struct RwLLLink {
    /* 0x00 */ RwLLLink* next;
    /* 0x04 */ RwLLLink* prev;
};

struct RwLinkList {
    /* 0x00 */ RwLLLink link;
};

struct RwObject {
    /* 0x00 */ unsigned char type;
    /* 0x01 */ unsigned char subType;
    /* 0x02 */ unsigned char flags;
    /* 0x03 */ unsigned char privateFlags;
    /* 0x04 */ void* parent;
};

// An object that can be attached to a frame
struct RwObjectHasFrame {
    /* 0x00 */ RwObject object;
    /* 0x08 */ RwLLLink lFrame;
    /* 0x10 */ RwObjectHasFrame* (*sync)(RwObjectHasFrame* object);
};

#endif
