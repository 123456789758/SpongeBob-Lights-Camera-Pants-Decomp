#ifndef ENGINE_TEXTRENDERER_H
#define ENGINE_TEXTRENDERER_H

#include "engine/EngineTypes.h"
#include "engine/util/ObjectArray.h"
#include "engine/rendering/RwColor.h"

// The file name is made up (the original's isn't known).
// The text drawing (TextRenderer.cpp): the fonts in use, and the glyph quads queued up for each of
// their texture pages, drawn on the screen or in the world. The names are made up; the functions not
// named yet keep their address names.

struct RwCamera;
struct RwRaster;

struct RwTexDictionary;
// A font file and a glyph in one (GamePlugins.h)
class Font;

// A run of quads drawn the same way: whether it's blended, whether it's drawn in two passes with
// its alpha multiplied in, and how many vertices it has
struct TextBatch {
    bool IsSame(bool a_blend, bool a_twoPass) const { return a_blend == m_blend && a_twoPass == m_twoPass; }
    bool IsOther(bool a_blend, bool a_twoPass) const { return a_blend != m_blend || a_twoPass != m_twoPass; }

    /* 0x00 */ bool m_blend;
    /* 0x01 */ bool m_twoPass;
    /* 0x04 */ int m_vertexCount;
};

// A vertex of text drawn on the screen (as passed to RenderWare's 2D drawing)
struct TextVertex2D {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
    /* 0x0C */ RwRGBA m_color;
    /* 0x10 */ float m_u;
    /* 0x14 */ float m_v;
};

// A vertex of text drawn in the world (as passed to RenderWare's 3D drawing: position, normal,
// color, uv)
struct TextVertex3D {
    /* 0x00 */ RwV3d m_position;
    /* 0x0C */ RwV3d m_normal;
    /* 0x18 */ RwRGBA m_color;
    /* 0x1C */ float m_u;
    /* 0x20 */ float m_v;
};

// A font's texture page and the text queued on it
class TextPage {
public:
    TextPage();
    ~TextPage() {}
    // Draws the queued text
    void Draw();
    // Empties the queues
    void Clear();
    // Whether nothing's queued
    bool IsEmpty() const {
        return m_batches.m_data[0].m_vertexCount == 0 && m_worldBatches.m_data[0].m_vertexCount == 0;
    }

    // The page's texture
    /* 0x00 */ RwRaster* m_raster;
    // The vertex colors saved while a batch is drawn in two passes
    /* 0x04 */ Array<RwRGBA> m_savedColors;
    // The quads queued to be drawn on the screen: their vertices, their indices (six a quad), and
    // the batches they're drawn in
    /* 0x14 */ Array<TextVertex2D> m_vertices;
    /* 0x24 */ Array<unsigned short> m_indices;
    /* 0x34 */ Array<TextBatch> m_batches;
    // The same for the quads queued in the world
    /* 0x44 */ Array<TextVertex3D> m_worldVertices;
    /* 0x54 */ Array<unsigned short> m_worldIndices;
    /* 0x64 */ Array<TextBatch> m_worldBatches;
};

// A font in use: how many hold it, its file, and its pages
class TextFont {
public:
    TextFont();
    ~TextFont();
    // Sets it up from a font file, finding its pages' textures (false if one is missing)
    bool Init(Font* a_file);
    // Draws its pages' text
    void Draw();
    // Whether no text is queued
    bool IsEmpty();
    // Empties its pages' queues
    void Clear();

    // One of its pages
    TextPage& Page(unsigned int a_index) { return m_pages.m_data[a_index]; }

    /* 0x00 */ int m_refCount;
    /* 0x04 */ Font* m_file;
    /* 0x08 */ ObjectArray<TextPage> m_pages;
};

// Calls back with each line of wrapped text, and whether it ended a paragraph
typedef void (*TextLineCallback)(void* a_user, const unsigned short* a_line, int, int, int, bool a_isEnd);

// Where x is in a line of text
enum TextAlign {
    TEXT_LEFT,
    TEXT_CENTRED,
    TEXT_RIGHT
};

// Sets up and shuts down the text drawing
void InitText();
void ShutdownText();
// The camera the next text is drawn with
void SetTextCamera(RwCamera* a_camera);
// Draws the queued text (inside the camera's update if a_update is set)
void DrawText(bool a_update);
// Takes on and lets go of a font (false if it can't)
bool AddFont(Font* a_file);
bool RemoveFont(Font* a_file);
// The font file of the font in use with a name (NULL if none)
Font* FindFont(const char* a_name);
// Draws with the font in use with a name (false if none)
bool SetTextFont(const char* a_name);
// Sets the text scale (which nothing reads)
void SetTextScale(float a_scale);
// How the text that comes next is drawn
void SetTextBlend(bool a_blend, bool a_twoPass);
// Queues text on the screen (a_align: a TextAlign)
void QueueString(const char* a_text, int a_align, float a_posX, float a_posY);
void QueueText(const unsigned short* a_text, int a_align, float a_posX, float a_posY);
// Queues text in the world at a_origin, along a_right and a_up, scaled by a_scaleX and a_scaleY
void QueueTextInWorld(float a_scaleX, float a_scaleY, const unsigned short* a_text, const Vector3* a_origin,
                      const Vector3* a_right, const Vector3* a_up, int a_align);
// The same, with each letter wobbling
void QueueWobblingText(float a_scaleX, float a_scaleY, const unsigned short* a_text, const Vector3* a_origin,
                       const Vector3* a_right, const Vector3* a_up, int a_align, float a_wobble, float a_tilt);
// Queues text on the screen where a point in the world is (if the camera sees it)
extern "C" void QueueTextAtPoint(const unsigned short* a_text, const Vector3* a_pos, int a_align);
// The text color, and the one last set, a byte a part
extern unsigned char g_textRed;
extern unsigned char g_textGreen;
extern unsigned char g_textBlue;
extern unsigned char g_textAlpha;
void SetTextColorRGBA(unsigned int a_rgba);
void SetTextColor(int a_red, int a_green, int a_blue, int a_alpha);
// The size of text: its width, and how far it reaches above and below the line (false if no font)
bool MeasureText(const unsigned short* a_text, int* a_width, int* a_top, int* a_bottom);
// The width of text's first line
int GetLineWidth(const unsigned short* a_text);
// Wraps text to a width, calling back with each line; returns how many lines there were
int WrapText(const unsigned short* a_text, int a_width, TextLineCallback a_callback, void* a_user);
// Sets the extra space between letters
void SetLetterSpacing(int a_spacing);

#endif
