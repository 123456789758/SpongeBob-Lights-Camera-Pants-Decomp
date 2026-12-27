#ifndef ENGINE_UNK_800A14C0_H
#define ENGINE_UNK_800A14C0_H

#include "engine/unk_types.h"
#include "engine/util/unk_8005CC4C.h"
#include "engine/rendering/unk_80304924.h"

// The text drawing (unk_800A14C0.cpp): the fonts in use, and the glyph quads queued up for each of
// their texture pages, drawn on the screen or in the world. Placeholder names throughout.

struct RwCamera;
struct RwRaster;

struct RwTexDictionary;
// A font file and a glyph in one (unk_800AEF4C.h)
class Struct_800AFC88;

// A run of quads drawn the same way: whether it's blended, whether it's drawn in two passes with
// its alpha multiplied in, and how many vertices it has
struct Struct_800A14C0_Batch {
    bool fn_isSame(bool blend, bool twoPass) const { return blend == unk0 && twoPass == unk1; }
    bool fn_isOther(bool blend, bool twoPass) const { return blend != unk0 || twoPass != unk1; }

    /* 0x00 */ bool unk0;
    /* 0x01 */ bool unk1;
    /* 0x04 */ int unk4;
};

// A vertex of text drawn on the screen (as passed to RenderWare's 2D drawing)
struct Struct_800A14C0_Vertex2D {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ RwRGBA unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
};

// A vertex of text drawn in the world (as passed to RenderWare's 3D drawing: position, normal,
// colour, uv)
struct Struct_800A14C0_Vertex3D {
    /* 0x00 */ RwV3d unk0;
    /* 0x0C */ RwV3d unkC;
    /* 0x18 */ RwRGBA unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
};

// A font's texture page and the text queued on it
class Struct_800A4200 {
public:
    Struct_800A4200();
    ~Struct_800A4200() {}
    // Draws the queued text
    void fn_800A42A8();
    // Empties the queues
    void fn_800A4DDC();
    // Whether nothing's queued
    bool fn_isEmpty() const { return unk34.unk0[0].unk4 == 0 && unk64.unk0[0].unk4 == 0; }

    // The page's texture
    /* 0x00 */ RwRaster* unk0;
    // The vertex colours saved while a batch is drawn in two passes
    /* 0x04 */ Struct_80009A94<RwRGBA> unk4;
    // The quads queued to be drawn on the screen: their vertices, their indices (six a quad), and
    // the batches they're drawn in
    /* 0x14 */ Struct_80009A94<Struct_800A14C0_Vertex2D> unk14;
    /* 0x24 */ Struct_80009A94<unsigned short> unk24;
    /* 0x34 */ Struct_80009A94<Struct_800A14C0_Batch> unk34;
    // The same for the quads queued in the world
    /* 0x44 */ Struct_80009A94<Struct_800A14C0_Vertex3D> unk44;
    /* 0x54 */ Struct_80009A94<unsigned short> unk54;
    /* 0x64 */ Struct_80009A94<Struct_800A14C0_Batch> unk64;
};

// A font in use: how many hold it, its file, and its pages
class Struct_800A4F6C {
public:
    Struct_800A4F6C();
    ~Struct_800A4F6C();
    // Sets it up from a font file, finding its pages' textures (false if one is missing)
    bool fn_800A5000(Struct_800AFC88* info);
    // Draws its pages' text
    void fn_800A5100();
    // Whether no text is queued
    bool fn_800A5164();
    // Empties its pages' queues
    void fn_800A51C8();

    // One of its pages
    Struct_800A4200& fn_page(unsigned int i) { return unk8.unk0[i]; }

    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_800AFC88* unk4;
    /* 0x08 */ Struct_8005CC4C<Struct_800A4200> unk8;
};

// Calls back with each line of wrapped text, and whether it ended a paragraph
typedef void (*Struct_800A3F74_Callback)(void* user, const unsigned short* line, int, int, int, bool end);

// Sets up and shuts down the text drawing
void fn_800A14C0();
void fn_800A1524();
// The camera the next text is drawn with
void fn_800A1608(RwCamera* camera);
// Draws the queued text (inside the camera's update if update is set)
void fn_800A1610(bool update);
// Takes on and lets go of a font (false if it can't)
bool fn_800A17EC(Struct_800AFC88* info);
bool fn_800A1908(Struct_800AFC88* info);
// The font file of the font in use with a name (0 if none)
Struct_800AFC88* fn_800A1A08(const char* name);
// Draws with the font in use with a name (false if none)
bool fn_800A1AB0(const char* name);
void fn_800A1B60(float scale);
// How the text that comes next is drawn
void fn_800A1B68(bool blend, bool twoPass);
// Queues text on the screen at x, y: left, centred or right aligned (0-2)
void fn_800A1DD4(const char* text, int align, float x, float y);
void fn_800A1E90(const unsigned short* text, int align, float x, float y);
// Queues text in the world at origin, along right and up, scaled by sx, sy
void fn_800A25A0(float sx, float sy, const unsigned short* text, const Struct_80007C74* origin,
                 const Struct_80007C74* right, const Struct_80007C74* up, int align);
// The same, with each letter wobbling
void fn_800A2E78(float sx, float sy, const unsigned short* text, const Struct_80007C74* origin,
                 const Struct_80007C74* right, const Struct_80007C74* up, int align, float wobble,
                 float tilt);
// Queues text on the screen where a point in the world is (if the camera sees it)
extern "C" void fn_800A3BB8(const unsigned short* text, const Struct_80007C74* pos, int align);
// The text colour, and the one last set, a byte a part
extern unsigned char lbl_804E6914;
extern unsigned char lbl_804E6915;
extern unsigned char lbl_804E6916;
extern unsigned char lbl_804E6917;
void fn_800A3DA8(unsigned int rgba);
void fn_800A3DC8(int red, int green, int blue, int alpha);
// The size of text: its width, and how far it reaches above and below the line (false if no font)
bool fn_800A3DDC(const unsigned short* text, int* width, int* top, int* bottom);
// The width of text's first line
int fn_800A3ED0(const unsigned short* text);
// Wraps text to a width, calling back with each line; how many lines there were
int fn_800A3F74(const unsigned short* text, int width, Struct_800A3F74_Callback callback, void* user);
// The extra space between letters
void fn_800A5398(int spacing);

#endif
