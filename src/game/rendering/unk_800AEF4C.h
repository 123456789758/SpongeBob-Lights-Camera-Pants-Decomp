#ifndef GAME_UNK_800AEF4C_H
#define GAME_UNK_800AEF4C_H

// The game's RenderWare plugins (unk_800AEF4C.cpp): data on every atomic (the animated material and
// lights), clump (collision mesh) and material, the font file, and the key frames of the texture
// animations. Placeholder names throughout.

struct RwStream;
struct RwMatrix;
struct RwTexDictionary;
struct Struct_800AF790;
class Struct_8006784C;

// A glyph in a font file: its size, where it's drawn from the pen, how far it moves the pen, and its
// place on a texture page (unk12 is the next glyph of the same hash)
struct Struct_800B0018 {
    /* 0x00 */ short unk0;
    /* 0x02 */ short unk2;
    /* 0x04 */ short unk4;
    /* 0x06 */ short unk6;
    /* 0x08 */ short unk8;
    /* 0x0A */ short unkA;
    /* 0x0C */ short unkC;
    /* 0x0E */ short unkE;
    /* 0x10 */ short unk10;
    /* 0x12 */ short unk12;
    // Bit 0: drawn in white instead of the text colour
    /* 0x14 */ short unk14;
    /* 0x16 */ short unk16;
};

// A font file (the glyphs are found through a hash of their character)
class Struct_800AFC88 {
public:
    Struct_800AFC88();
    // Gives a reference up (the last one frees it)
    void fn_800AFD50();
    // Reads it from a stream (false if it can't)
    bool fn_800AFDF4(RwStream* stream, bool b);
    // How much memory it takes
    int fn_800AFF94();
    // Frees what it holds
    void fn_800AFCCC();
    // Makes the hash of the glyphs, and finds the glyph for the default character
    void fn_800B00AC();
    // Makes room for count glyphs and bytes of name
    void fn_800B0298(int count, int bytes);

    // The resource it was loaded from (0 if it was made from a file in the cache)
    /* 0x00 */ Struct_8006784C* unk0;
    /* 0x04 */ int unk4;
    // How many texture pages it has
    /* 0x08 */ int unk8;
    // The character drawn for ones it hasn't got
    /* 0x0C */ int unkC;
    // How many glyphs it has
    /* 0x10 */ int unk10;
    // The line height is the ascent plus the descent's size
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    // The glyph drawn for the default character
    /* 0x1C */ int unk1C;
    // The block everything below is in
    /* 0x20 */ char* unk20;
    // Its name (its pages' textures are named after it)
    /* 0x24 */ char* unk24;
    /* 0x28 */ Struct_800B0018* unk28;
    // The hash: the first glyph of each of 127 chains
    /* 0x2C */ short* unk2C;
    // The textures of its pages, and how many hold it
    /* 0x30 */ RwTexDictionary* unk30;
    /* 0x34 */ int unk34;
};

// The glyph for a character (the default one if the font hasn't it, 0 if it has no glyphs)
const Struct_800B0018* fn_800B0018(Struct_800AFC88* font, short c);

// A key frame of a texture animation (it shifts, scales and turns the texture)
struct Struct_800B02FC_Key {
    /* 0x00 */ float unk0;
    /* 0x04 */ int unk4;
    // How far it turns (in radians)
    /* 0x08 */ float unk8;
    // How much it scales
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    // How much it shears
    /* 0x14 */ float unk14;
    // How far it moves
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
};

// Makes a matrix from a key frame, blends two (t is how far between them), and copies one (the frames
// are Struct_800B02FC_Key; the types are what the animations' callbacks take)
void fn_800B02FC(void* result, void* frame);
void fn_800B041C(void* to, void* from1, void* from2, float t);
void fn_800B03E8(void* to, void* from);

// What the texture animations' scheme gives RenderWare: its id, the sizes of its key frames, and what
// it calls
struct Struct_803960A8 {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ void (*unkC)(void*, void*);
    /* 0x10 */ void (*unk10)(void*, void*, void*, float);
    /* 0x14 */ void (*unk14)(void*, void*);
    /* 0x18 */ void (*unk18)();
    /* 0x1C */ void (*unk1C)();
    /* 0x20 */ void (*unk20)();
    /* 0x24 */ void (*unk24)();
    /* 0x28 */ void (*unk28)();
    /* 0x2C */ int unk2C;
};
extern Struct_803960A8 lbl_803960A8;

// Does nothing (what the scheme calls where it has nothing to do)
void fn_800B04C4();
void fn_800B04C8();

// Orders two materials' data (0 if they're the same)
int fn_800AF9C8(const Struct_800AF790* a, const Struct_800AF790* b);

// Starts the plugins named by the ids it's given (ended by 0): the clump's (0xCAFE30), the atomic's
// (0xCAFE40) and the material's (0xCAFE45)
int fn_800AFA74(int id, ...);

// Sets how many pictures across and down the particle textures of a clump's emitters have (it gives how many emitters)
int fn_800AF02C(void* clump, int x, int y);

#endif
