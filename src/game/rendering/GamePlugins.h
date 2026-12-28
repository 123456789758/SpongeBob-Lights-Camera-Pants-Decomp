#ifndef GAME_GAMEPLUGINS_H
#define GAME_GAMEPLUGINS_H

// The file name is made up (the original's isn't known).
// The game's RenderWare plugins (data on atomics, clumps and materials), its font files
// (GamePlugins.cpp) and its UV animation key frames (UVAnimKeyFrames.cpp). The names are made up;
// unknown things keep their address names.

#include "engine/animation/RtAnimTypes.h"

struct RwStream;
struct RwMatrixTag;
struct RwTexDictionary;
struct MaterialData;
class ResourceFile;

// Glyph::m_flags
enum {
    GLYPH_WHITE = 1  // drawn in white, not the text color
};

// A glyph in a font file
struct Glyph {
    /* 0x00 */ short m_char;
    /* 0x02 */ short m_width; // width
    /* 0x04 */ short m_height; // height
    /* 0x06 */ short m_offsetX; // x offset from the pen
    /* 0x08 */ short m_offsetY; // y offset
    /* 0x0A */ short m_advance; // how far it moves the pen
    /* 0x0C */ short m_page; // texture page
    /* 0x0E */ short m_u; // place on the page
    /* 0x10 */ short m_v;
    /* 0x12 */ short m_next; // next glyph of the same hash (-1 at the end)
    /* 0x14 */ short m_flags;  // GLYPH_ flags
    /* 0x16 */ short unk16;    // 0 in all the game's fonts, never read
};

// A font file; glyphs are found through a hash of their character
class Font {
public:
    enum {
        HASH_SIZE = 127
    };

    Font();
    void Release(); // releases a reference; the last one frees the font
    // Loads it from a stream, after a font chunk header if a_hasHeader is set
    bool Load(RwStream* a_stream, bool a_hasHeader);
    int GetStreamSize(); // its size in a stream (0 if incomplete)
    void Clear();
    void BuildHash();
    // Makes one block for the glyphs, the hash and the name
    void Allocate(int a_glyphCount, int a_nameBytes);

    /* 0x00 */ ResourceFile* m_resource; // the resource it came from (NULL for a cached file)
    /* 0x04 */ int m_pointSize;    // the size it was made at; first of the six values read together
    /* 0x08 */ int m_pageCount;           // texture page count
    /* 0x0C */ int m_defaultChar;  // drawn for characters it lacks
    /* 0x10 */ int m_glyphCount;
    /* 0x14 */ int m_ascent; // ascent
    /* 0x18 */ int m_descent; // descent
    /* 0x1C */ int m_defaultGlyph;
    /* 0x20 */ char* m_block;
    /* 0x24 */ char* m_name; // name; the page textures are named after it
    /* 0x28 */ Glyph* m_glyphs;
    /* 0x2C */ short* m_hash;          // first glyph of each chain (-1 for none)
    /* 0x30 */ RwTexDictionary* m_textures; // page textures
    /* 0x34 */ int m_refCount;              // reference count
};

// A character's glyph (the default one if it isn't there, NULL if the font has no glyphs)
const Glyph* FindGlyph(const Font* a_font, short a_char);

// A key frame of a UV animation
struct UVKeyFrame {
    /* 0x00 */ void* m_prevFrame;
    /* 0x04 */ float m_time;
    /* 0x08 */ float m_angle; // radians
    /* 0x0C */ float m_scaleU;
    /* 0x10 */ float m_scaleV;
    /* 0x14 */ float m_skew;
    /* 0x18 */ float m_offsetU;
    /* 0x1C */ float m_offsetV;
};

// The callbacks of the stepped UV animation's key frame scheme (the frames are UVKeyFrame)
void ApplyUVKeyFrame(void* a_matrix, void* a_keyFrame);
void BlendUVKeyFrames(void* a_result, void* a_from, void* a_to, float a_fraction);
void StepUVKeyFrame(void* a_result, void* a_from);
void MulRecipUVKeyFrame();
void AddUVKeyFrames();

// The stepped scheme (id 0xCAFE71), used by materials of animation type 2
extern RtAnimInterpolatorInfo g_steppedUVAnimScheme;

// Orders two materials' data (0 if alike)
int CompareMaterialData(const MaterialData* a_first, const MaterialData* a_second);

// Registers the plugins whose ids it's given, ending with 0: 0xCAFE30 (clumps), 0xCAFE40
// (atomics) and 0xCAFE45 (materials)
int AttachGamePlugins(int a_id, ...);

// Sets the particle blend modes of a clump's emitters and returns how many it has
int SetClumpEmitterBlend(void* a_clump, int a_srcBlend, int a_destBlend);

#endif
