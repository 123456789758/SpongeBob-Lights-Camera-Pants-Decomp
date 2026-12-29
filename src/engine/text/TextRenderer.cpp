// The file name is made up (the original's isn't known).
// The text drawing: the fonts in use (each holds its font file and finds its pages' textures), and
// the text queued on each page as glyph quads, on the screen or in the world (flat, or with the
// letters wobbling), drawn all at once at the end of a frame. Also measures and word wraps text. The
// names are made up; the functions not named yet keep their address names.
#include "engine/text/TextRenderer.h"
#include "game/rendering/GamePlugins.h"
#include "engine/memory/EngineHeap.h"
#include "engine/util/SharedString.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/math/RwMatrix.h"
#include "engine/rendering/RwRaster.h"
#include "engine/rendering/RwTexture.h"
#include "engine/camera/RwCameraView.h"
#include "engine/macros.h"
#include "engine/math/VectorSet.h"

inline Vector3::Vector3() {}

extern "C" {
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* p, const RwMatrixTag* m);
void* RwIm3DTransform(void* vertices, unsigned int count, RwMatrixTag* ltm, int flags);
bool RwIm3DRenderIndexedPrimitive(int type, unsigned short* indices, int count);
bool RwIm3DEnd();
struct RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict, const char* name);
}

// The length of a wide string
int WideStringLength(const unsigned short* a_text);

// RenderWare's engine: the screen's nearest z, the device's render state setter and its 2D indexed
// drawing
struct RenderEngine {
    /* 0x00 */ int unk0[6];  // part of RenderWare's struct, not used here
    /* 0x18 */ float m_nearScreenZ;
    /* 0x1C */ int unk1C;    // part of RenderWare's struct, not used here
    /* 0x20 */ bool (*m_setRenderState)(int state, int value);
    /* 0x24 */ int unk24[4];  // part of RenderWare's struct, not used here
    /* 0x34 */ bool (*m_draw2D)(int type, TextVertex2D* vertices, int count, unsigned short* indices,
                                int indexCount);
};
extern "C" RenderEngine* RwEngineInstance;

// The time the last frame took
extern float g_frameTime;

static RwCamera* s_camera;  // for the next text
// The text color
unsigned char g_textRed;
unsigned char g_textGreen;
unsigned char g_textBlue;
unsigned char g_textAlpha;
static Font* s_font;  // drawn with
static float s_bobPhase;
static float s_tiltPhase;
static float s_wobbleSpeed;
static int s_letterSpacing;
static float s_textScale = 1.0f;  // set, never used
static int s_fontIndex = -1;  // of s_font in s_fonts
static Array<TextFont*> s_fonts;
static int lbl_804C0F8C[4];  // set to -1, never read

// Forgets the font and camera, and resets the color and scale
static inline void ResetState() {
    s_fontIndex = -1;
    s_font = 0;
    s_camera = 0;
    lbl_804C0F8C[0] = -1;
    lbl_804C0F8C[1] = -1;
    lbl_804C0F8C[2] = -1;
    lbl_804C0F8C[3] = -1;
    s_textScale = 1.0f;
    g_textRed = 0xFF;
    g_textGreen = 0xFF;
    g_textBlue = 0xFF;
    g_textAlpha = 0xFF;
}

// 0x800A14C0
void InitText() {
    ResetState();
    s_wobbleSpeed = 4.0f;
    s_bobPhase = 0.0f;
    s_tiltPhase = 180.0f;
    s_letterSpacing = 0;
}

// 0x800A1524
void ShutdownText() {
    for (unsigned int i = 0; i < s_fonts.m_size; i++) {
        delete s_fonts.m_data[i];
    }
    s_fonts.Clear();
    ResetState();
}

// 0x800A1608
void SetTextCamera(RwCamera* a_camera) {
    s_camera = a_camera;
}

// 0x800A1610
void DrawText(bool a_update) {
    if (s_camera != 0) {
        bool empty = true;
        for (unsigned int i = 0; i < s_fonts.m_size; i++) {
            if (!s_fonts.m_data[i]->IsEmpty()) {
                empty = false;
                break;
            }
        }
        if (!empty) {
            if (a_update) {
                RwCameraBeginUpdate(s_camera);
            }
            RwEngineInstance->m_setRenderState(29, 8);
            RwEngineInstance->m_setRenderState(8, 0);
            RwEngineInstance->m_setRenderState(6, 0);
            RwEngineInstance->m_setRenderState(9, 1);
            RwEngineInstance->m_setRenderState(10, 5);
            RwEngineInstance->m_setRenderState(11, 6);
            RwEngineInstance->m_setRenderState(20, 1);
            for (unsigned int i = 0; i < s_fonts.m_size; i++) {
                s_fonts.m_data[i]->Draw();
                s_fonts.m_data[i]->Clear();
            }
            s_bobPhase += (float)sin(g_frameTime * s_wobbleSpeed);
            s_tiltPhase += (float)sin(g_frameTime * (2.0f * s_wobbleSpeed));
            if (a_update) {
                RwCameraEndUpdate(s_camera);
            }
            s_camera = 0;
        }
    }
}

// 0x800A17EC
bool AddFont(Font* a_file) {
    for (unsigned int i = 0; i < s_fonts.m_size; i++) {
        if (s_fonts.m_data[i]->m_file == a_file) {
            s_fonts.m_data[i]->m_refCount++;
            return true;
        }
    }
    TextFont* font = new TextFont;
    if (!font->Init(a_file)) {
        delete font;
        return false;
    }
    s_fonts.Add(font);
    return true;
}

// 0x800A1908
bool RemoveFont(Font* a_file) {
    for (unsigned int i = 0; i < s_fonts.m_size; i++) {
        if (s_fonts.m_data[i]->m_file == a_file) {
            if (--s_fonts.m_data[i]->m_refCount == 0) {
                if (s_font == a_file) {
                    s_font = 0;
                    s_fontIndex = -1;
                }
                delete s_fonts.m_data[i];
                // The last font takes this one's place; s_fontIndex isn't moved with it, but
                // drawing selects its font again first
                s_fonts.RemoveAt(i);
            }
            return true;
        }
    }
    return false;
}

// 0x800A1A08
Font* FindFont(const char* a_name) {
    for (unsigned int i = 0; i < s_fonts.m_size; i++) {
        if (stricmp(s_fonts.m_data[i]->m_file->m_name, a_name) == 0) {
            return s_fonts.m_data[i]->m_file;
        }
    }
    return 0;
}

// 0x800A1AB0
bool SetTextFont(const char* a_name) {
    for (unsigned int i = 0; i < s_fonts.m_size; i++) {
        if (stricmp(s_fonts.m_data[i]->m_file->m_name, a_name) == 0) {
            s_fontIndex = i;
            s_font = s_fonts.m_data[i]->m_file;
            return true;
        }
    }
    return false;
}

// 0x800A1B60
void SetTextScale(float a_scale) {
    s_textScale = a_scale;
}

// Empties the queue, leaving one empty batch with no blending
static inline void AddEmptyBatch(Array<TextBatch>& a_batches) {
    TextBatch& batch = a_batches.AddNew();
    batch.m_blend = false;
    batch.m_twoPass = false;
    batch.m_vertexCount = 0;
}

// 0x800A1B68
void SetTextBlend(bool a_blend, bool a_twoPass) {
    if (s_font == 0) {
        return;
    }
    TextFont* font = s_fonts.m_data[s_fontIndex];
    for (unsigned int i = 0; i < font->m_pages.m_size; i++) {
        TextPage& page = font->Page(i);
        unsigned int last = page.m_batches.m_size - 1;
        if (page.m_batches.m_data[last].IsOther(a_blend, a_twoPass)) {
            if (page.m_batches.m_data[last].m_vertexCount == 0) {
                if (last != 0 && page.m_batches.m_data[last - 1].IsSame(a_blend, a_twoPass)) {
                    page.m_batches.m_size--;
                } else {
                    page.m_batches.m_data[last].m_blend = a_blend;
                    page.m_batches.m_data[last].m_twoPass = a_twoPass;
                }
            } else {
                TextBatch& batch = page.m_batches.AddNew();
                batch.m_blend = a_blend;
                batch.m_twoPass = a_twoPass;
                batch.m_vertexCount = 0;
            }
        }
        last = page.m_worldBatches.m_size - 1;
        if (page.m_worldBatches.m_data[last].IsOther(a_blend, a_twoPass)) {
            if (page.m_worldBatches.m_data[last].m_vertexCount == 0) {
                if (last != 0 && page.m_worldBatches.m_data[last - 1].IsSame(a_blend, a_twoPass)) {
                    page.m_worldBatches.m_size--;
                } else {
                    page.m_worldBatches.m_data[last].m_blend = a_blend;
                    page.m_worldBatches.m_data[last].m_twoPass = a_twoPass;
                }
            } else {
                TextBatch& batch = page.m_worldBatches.AddNew();
                batch.m_blend = a_blend;
                batch.m_twoPass = a_twoPass;
                batch.m_vertexCount = 0;
            }
        }
    }
}

// 0x800A1DD4
void QueueString(const char* a_text, int a_align, float a_posX, float a_posY) {
    unsigned short* wide = (unsigned short*)__alloca((strlen(a_text) + 1) * sizeof(unsigned short));
    unsigned short* cursor = wide;
    while (*a_text != 0) {
        *cursor++ = *a_text++;
    }
    *cursor = 0;
    QueueText(wide, a_align, a_posX, a_posY);
}

// Adds an index (Add, but index isn't cut to 16 bits first)
static inline void AddIndex(Array<unsigned short>& a_indices, const int& a_index) {
    if (a_indices.m_size >= a_indices.m_capacity) {
        a_indices.Reserve(a_indices.m_size + 1, false);
    }
    a_indices.m_data[a_indices.m_size++] = a_index;
}

// Adds a quad's six indices (two triangles: 0 and the five given), for the four vertices just added
// to the last batch
static inline void AddQuad(Array<unsigned short>& a_indices, Array<TextBatch>& a_batches,
                           int a_first, int a_second, int a_third, int a_fourth, int a_fifth) {
    TextBatch& batch = a_batches[a_batches.m_size - 1];
    AddIndex(a_indices, batch.m_vertexCount);
    AddIndex(a_indices, batch.m_vertexCount + a_first);
    AddIndex(a_indices, batch.m_vertexCount + a_second);
    AddIndex(a_indices, batch.m_vertexCount + a_third);
    AddIndex(a_indices, batch.m_vertexCount + a_fourth);
    AddIndex(a_indices, batch.m_vertexCount + a_fifth);
    batch.m_vertexCount += 4;
}

static inline void AddVertex(Array<TextVertex2D>& a_vertices, float a_posX, float a_posY, float a_posZ,
                             unsigned char a_red, unsigned char a_green, unsigned char a_blue, unsigned char a_alpha,
                             float a_texU, float a_texV) {
    TextVertex2D& vertex = a_vertices.AddNew();
    vertex.m_color.red = a_red;
    vertex.m_color.green = a_green;
    vertex.m_color.blue = a_blue;
    vertex.m_color.alpha = a_alpha;
    vertex.m_u = a_texU;
    vertex.m_v = a_texV;
    vertex.x = a_posX;
    vertex.y = a_posY;
    vertex.z = a_posZ;
}

static inline void AddVertex(Array<TextVertex3D>& a_vertices, float a_posX, float a_posY, float a_posZ,
                             unsigned char a_red, unsigned char a_green, unsigned char a_blue, unsigned char a_alpha,
                             float a_texU, float a_texV) {
    TextVertex3D& vertex = a_vertices.AddNew();
    vertex.m_color.red = a_red;
    vertex.m_color.green = a_green;
    vertex.m_color.blue = a_blue;
    vertex.m_color.alpha = a_alpha;
    vertex.m_u = a_texU;
    vertex.m_v = a_texV;
    vertex.m_position.x = a_posX;
    vertex.m_position.y = a_posY;
    vertex.m_position.z = a_posZ;
}

// The height of a line of text
static float LineHeight() {
    int descent = s_font->m_descent;
    int ascent = s_font->m_ascent;
    descent = labs(descent);
    return ascent + descent;
}

// 0x800A1E90
void QueueText(const unsigned short* a_text, int a_align, float a_posX, float a_posY) {
    if (s_font == 0 || s_camera == 0) {
        return;
    }
    TextFont* font = s_fonts.m_data[s_fontIndex];
    int length = WideStringLength(a_text);
    float lineHeight = LineHeight();
    float pen;
    float line = a_posY;
    float depth = RwEngineInstance->m_nearScreenZ;
    float width = 0.0f;
    if (a_align > TEXT_LEFT) {
        width = GetLineWidth(a_text);
        if (a_align == TEXT_CENTRED) {
            width *= 0.5f;
        }
    }
    pen = a_posX - width;
    for (int i = 0; i < length; i++) {
        short ch = a_text[i];
        const Glyph* glyph = FindGlyph(s_font, ch);
        if (glyph == 0) {
            continue;
        }
        if (ch == '\v' || ch == '\n' || ch == '\r') {
            width = 0.0f;
            if (a_align > TEXT_LEFT) {
                width = GetLineWidth(&a_text[i + 1]);
                if (a_align == TEXT_CENTRED) {
                    width *= 0.5f;
                }
            }
            pen = a_posX - width;
            line += lineHeight;
            continue;
        }
        if (glyph->m_width != 0 && glyph->m_height != 0) {
            TextPage& page = font->Page(glyph->m_page);
            RwRaster* raster = page.m_raster;
            unsigned char red, green, blue, alpha;
            if (glyph->m_flags & GLYPH_WHITE) {
                red = green = blue = 0xFF;
                alpha = g_textAlpha;
            } else {
                red = g_textRed;
                green = g_textGreen;
                blue = g_textBlue;
                alpha = g_textAlpha;
            }
            float texelWidth = 1.0f / raster->width;
            float texelHeight = 1.0f / raster->height;
            float left = pen + glyph->m_offsetX;
            float top = line - glyph->m_offsetY;
            float glyphWidth = glyph->m_width;
            float glyphHeight = glyph->m_height;
            float texU = glyph->m_u * texelWidth + 0.5f * texelWidth;
            float texV = glyph->m_v * texelHeight + 0.5f * texelHeight;
            float texWidth = glyph->m_width * texelWidth - 0.5f * texelWidth;
            float texHeight = glyph->m_height * texelHeight - 0.5f * texelHeight;
            AddVertex(page.m_vertices, left, top, depth, red, green, blue, alpha, texU, texV);
            AddVertex(page.m_vertices, left, top + glyphHeight, depth, red, green, blue, alpha, texU, texV + texHeight);
            AddVertex(page.m_vertices, left + glyphWidth, top, depth, red, green, blue, alpha, texU + texWidth, texV);
            AddVertex(page.m_vertices, left + glyphWidth, top + glyphHeight, depth, red, green, blue, alpha,
                      texU + texWidth, texV + texHeight);
            AddQuad(page.m_indices, page.m_batches, 1, 2, 2, 1, 3);
        }
        //! @bug: s_letterSpacing isn't added, though the width that places right aligned text
        //! counts it (the boot loading screen draws like this, with 1)
#if FIX_BUGS
        pen += glyph->m_advance + s_letterSpacing;
#else
        pen += glyph->m_advance;
#endif
    }
}

// The same for a quad in the world (triangles 0 1 2, 2 3 0)
static inline void AddWorldQuad(Array<unsigned short>& a_indices,
                                Array<TextBatch>& a_batches) {
    TextBatch& batch = a_batches[a_batches.m_size - 1];
    AddIndex(a_indices, batch.m_vertexCount);
    AddIndex(a_indices, batch.m_vertexCount + 1);
    AddIndex(a_indices, batch.m_vertexCount + 2);
    AddIndex(a_indices, batch.m_vertexCount + 2);
    AddIndex(a_indices, batch.m_vertexCount + 3);
    AddIndex(a_indices, batch.m_vertexCount);
    batch.m_vertexCount += 4;
}

// The point moved a distance along a direction
static inline Vector3 Scaled(const Vector3& a_point, const Vector3& a_direction, float a_distance) {
    return Vector3(a_direction.x * a_distance + a_point.x, a_direction.y * a_distance + a_point.y,
                   a_direction.z * a_distance + a_point.z);
}

// 0x800A25A0
void QueueTextInWorld(float a_scaleX, float a_scaleY, const unsigned short* a_text, const Vector3* a_origin,
                      const Vector3* a_right, const Vector3* a_up, int a_align) {
    if (s_font == 0 || s_camera == 0) {
        return;
    }
    TextFont* font = s_fonts.m_data[s_fontIndex];
    int length = WideStringLength(a_text);
    float lineHeight = a_scaleY * LineHeight();
    float lineX = a_origin->x;
    float lineY = a_origin->y;
    float lineZ = a_origin->z;
    Vector3 along(*a_right);
    Vector3 upAxis(*a_up);
    float width = 0.0f;
    if (a_align > TEXT_LEFT) {
        width = a_scaleX * GetLineWidth(a_text);
        if (a_align == TEXT_CENTRED) {
            width *= 0.5f;
        }
    }
    float pen = 0.0f;
    Vector3 start(along.x * -width + lineX, along.y * -width + lineY, along.z * -width + lineZ);
    float downX = upAxis.x * -lineHeight;
    float downY = upAxis.y * -lineHeight;
    float downZ = upAxis.z * -lineHeight;
    for (int i = 0; i < length; i++) {
        unsigned short ch = a_text[i];
        if (ch == '\v' || ch == '\n' || ch == '\r') {
            width = 0.0f;
            if (a_align > TEXT_LEFT) {
                width = a_scaleX * GetLineWidth(&a_text[i + 1]);
                if (a_align == TEXT_CENTRED) {
                    width *= 0.5f;
                }
            }
            pen = 0.0f;
            lineX += downX;
            lineY += downY;
            lineZ += downZ;
            start.x = along.x * -width + lineX;
            start.y = along.y * -width + lineY;
            start.z = along.z * -width + lineZ;
            continue;
        }
        const Glyph* glyph = FindGlyph(s_font, ch);
        if (glyph == 0) {
            continue;
        }
        if (glyph->m_width != 0 && glyph->m_height != 0) {
            TextPage& page = font->Page(glyph->m_page);
            Array<TextVertex3D>& vertices = page.m_worldVertices;
            Array<unsigned short>& indices = page.m_worldIndices;
            RwRaster* raster = page.m_raster;
            unsigned char red, green, blue, alpha;
            if (glyph->m_flags & GLYPH_WHITE) {
                red = green = blue = 0xFF;
                alpha = g_textAlpha;
            } else {
                red = g_textRed;
                green = g_textGreen;
                blue = g_textBlue;
                alpha = g_textAlpha;
            }
            float texelWidth = 1.0f / raster->width;
            float texelHeight = 1.0f / raster->height;
            Vector3 topLeft = start;
            AddScaled(topLeft, along, glyph->m_offsetX * a_scaleX + pen);
            AddScaled(topLeft, upAxis, glyph->m_offsetY * a_scaleY);
            Vector3 bottomLeft = Scaled(topLeft, upAxis, -glyph->m_height * a_scaleY);
            Vector3 bottomRight = Scaled(bottomLeft, along, glyph->m_width * a_scaleX);
            Vector3 topRight = Scaled(bottomRight, upAxis, glyph->m_height * a_scaleY);
            float texLeft = glyph->m_u * texelWidth + 0.5f * texelWidth;
            float texTop = glyph->m_v * texelHeight + 0.5f * texelHeight;
            float texRight = texelWidth * (glyph->m_u + glyph->m_width) - 0.5f * texelWidth;
            float texBottom = texelHeight * (glyph->m_v + glyph->m_height) - 0.5f * texelHeight;
            AddVertex(vertices, topLeft.x, topLeft.y, topLeft.z, red, green, blue, alpha, texLeft, texTop);
            AddVertex(vertices, bottomLeft.x, bottomLeft.y, bottomLeft.z, red, green, blue, alpha, texLeft, texBottom);
            AddVertex(vertices, bottomRight.x, bottomRight.y, bottomRight.z, red, green, blue, alpha, texRight,
                      texBottom);
            AddVertex(vertices, topRight.x, topRight.y, topRight.z, red, green, blue, alpha, texRight, texTop);
            AddWorldQuad(indices, page.m_worldBatches);
        }
        pen = a_scaleX * (glyph->m_advance + s_letterSpacing) + pen;
    }
}

// a_out: the vector scaled to length 1 (0 if it has no length)
static inline void Unit(Vector3& a_out, const Vector3& a_vector) {
    a_out = a_vector;
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_out.x = a_out.y = a_out.z = 0.0f;
    } else {
        float scale = 1.0f / length;
        a_out.x *= scale;
        a_out.y *= scale;
        a_out.z *= scale;
    }
}

// a_out: a coordinate of (a_posX, a_posY) turned by the angle
static inline void TurnedX(float& a_out, float a_posX, float a_posY, float a_angle) {
    float sine = sin(a_angle);
    float cosine = cos(a_angle);
    a_out = a_posX * cosine - a_posY * sine;
}

static inline void TurnedY(float& a_out, float a_posX, float a_posY, float a_angle) {
    float sine = sin(a_angle);
    float cosine = cos(a_angle);
    a_out = a_posY * cosine + a_posX * sine;
}

// 0x800A2E78
void QueueWobblingText(float a_scaleX, float a_scaleY, const unsigned short* a_text, const Vector3* a_origin,
                       const Vector3* a_right, const Vector3* a_up, int a_align, float a_wobble,
                       float a_tilt) {
    if (s_font == 0 || s_camera == 0) {
        return;
    }
    TextFont* font = s_fonts.m_data[s_fontIndex];
    int length = WideStringLength(a_text);
    float lineHeight = a_scaleY * LineHeight();
    Vector3 linePos(*a_origin);
    Vector3 start(linePos);
    Vector3 along(*a_right);
    Vector3 upAxis(*a_up);
    Vector3 normal;
    normal.x = a_right->y * a_up->z - a_right->z * a_up->y;
    normal.y = a_right->z * a_up->x - a_right->x * a_up->z;
    normal.z = a_right->x * a_up->y - a_right->y * a_up->x;
    Normalize(normal);
    float width = 0.0f;
    if (a_align > TEXT_LEFT) {
        width = a_scaleX * GetLineWidth(a_text);
        if (a_align == TEXT_CENTRED) {
            width *= 0.5f;
        }
    }
    float pen = 0.0f;
    AddScaled(start, along, -width);
    for (int i = 0; i < length; i++) {
        unsigned short ch = a_text[i];
        if (ch == '\v' || ch == '\n' || ch == '\r') {
            width = 0.0f;
            if (a_align > TEXT_LEFT) {
                width = a_scaleX * GetLineWidth(&a_text[i + 1]);
                if (a_align == TEXT_CENTRED) {
                    width *= 0.5f;
                }
            }
            pen = 0.0f;
            AddScaled(linePos, upAxis, -lineHeight);
            start = linePos;
            AddScaled(start, along, -width);
            continue;
        }
        const Glyph* glyph = FindGlyph(s_font, ch);
        if (glyph == 0) {
            continue;
        }
        if (glyph->m_width != 0 && glyph->m_height != 0) {
            TextPage& page = font->Page(glyph->m_page);
            Array<TextVertex3D>& vertices = page.m_worldVertices;
            Array<unsigned short>& indices = page.m_worldIndices;
            RwRaster* raster = page.m_raster;
            unsigned char red, green, blue, alpha;
            if (glyph->m_flags & GLYPH_WHITE) {
                red = green = blue = 0xFF;
                alpha = g_textAlpha;
            } else {
                red = g_textRed;
                green = g_textGreen;
                blue = g_textBlue;
                alpha = g_textAlpha;
            }
            float texelWidth = 1.0f / raster->width;
            float texelHeight = 1.0f / raster->height;
            Vector3 topLeft = start;
            // Each letter bobs up and down and tilts, out of step with the last
            float bobWave = sinf(s_bobPhase + 180.0f * i);
            float tiltWave = sinf(s_tiltPhase + 180.0f * i);
            float bob = bobWave * a_wobble;
            float angle = tiltWave * a_tilt;
            Vector3 direction;
            Unit(direction, along);
            Vector3 tilted;
            //! @bug: takes right's own y, not that of its unit vector. Nothing uses this: no text in the game
            //! is drawn with the jiggle styles
#if FIX_BUGS
            TurnedX(tilted.x, direction.x, direction.y, angle);
#else
            TurnedX(tilted.x, direction.x, along.y, angle);
#endif
            TurnedY(tilted.y, direction.x, direction.y, angle);
            direction.x = tilted.x;
            direction.y = tilted.y;
            Normalize(direction);
            Vector3 rise;
            SetCross(rise, normal, direction);
            AddScaled(topLeft, along, glyph->m_offsetX * a_scaleX + pen);
            AddScaled(topLeft, rise, glyph->m_offsetY * a_scaleY);
            Vector3 bottomLeft = topLeft;
            AddScaled(bottomLeft, rise, -glyph->m_height * a_scaleY);
            Vector3 bottomRight = bottomLeft;
            AddScaled(bottomRight, direction, glyph->m_width * a_scaleX);
            Vector3 topRight = bottomRight;
            AddScaled(topRight, rise, glyph->m_height * a_scaleY);
            topLeft.y += bob;
            bottomLeft.y += bob;
            bottomRight.y += bob;
            topRight.y += bob;
            float texLeft = glyph->m_u * texelWidth + 0.5f * texelWidth;
            float texTop = glyph->m_v * texelHeight + 0.5f * texelHeight;
            float texRight = texelWidth * (glyph->m_u + glyph->m_width) - 0.5f * texelWidth;
            float texBottom = texelHeight * (glyph->m_v + glyph->m_height) - 0.5f * texelHeight;
            AddVertex(vertices, topLeft.x, topLeft.y, topLeft.z, red, green, blue, alpha, texLeft, texTop);
            AddVertex(vertices, bottomLeft.x, bottomLeft.y, bottomLeft.z, red, green, blue, alpha, texLeft, texBottom);
            AddVertex(vertices, bottomRight.x, bottomRight.y, bottomRight.z, red, green, blue, alpha, texRight,
                      texBottom);
            AddVertex(vertices, topRight.x, topRight.y, topRight.z, red, green, blue, alpha, texRight, texTop);
            AddWorldQuad(indices, page.m_worldBatches);
        }
        pen = a_scaleX * (glyph->m_advance + s_letterSpacing) + pen;
    }
}

// 0x800A3BB8
extern "C" void QueueTextAtPoint(const unsigned short* a_text, const Vector3* a_pos, int a_align) {
    for (int i = 0; i < ARRAY_SIZE(s_camera->frustumPlanes); i++) {
        const RwPlane& plane = s_camera->frustumPlanes[i].plane;
        const Vector3 inward(-plane.normal.x, -plane.normal.y, -plane.normal.z);
        if (plane.distance + Dot(inward, *a_pos) < 0.0f) {
            return;
        }
    }
    RwV3d point;
    point.x = a_pos->x;
    point.y = a_pos->y;
    point.z = a_pos->z;
    RwRaster* raster = s_camera->frameBuffer;
    RwV3dTransformPoint(&point, &point, &s_camera->viewMatrix);
    float screenX;
    float screenY;
    if (s_camera->projectionType == 1) {
        screenX = raster->width * (point.x / point.z);
        screenY = raster->height * (point.y / point.z);
    } else {
        screenX = point.x * raster->width;
        screenY = point.y * raster->height;
    }
    QueueText(a_text, a_align, screenX, screenY);
}

// 0x800A3DA8
void SetTextColorRGBA(unsigned int a_rgba) {
    g_textRed = a_rgba >> 24;
    g_textGreen = a_rgba >> 16;
    g_textBlue = a_rgba >> 8;
    g_textAlpha = a_rgba;
}

// 0x800A3DC8
void SetTextColor(int a_red, int a_green, int a_blue, int a_alpha) {
    g_textRed = a_red;
    g_textGreen = a_green;
    g_textBlue = a_blue;
    g_textAlpha = a_alpha;
}

// 0x800A3DDC
bool MeasureText(const unsigned short* a_text, int* a_width, int* a_top, int* a_bottom) {
    *a_width = 0;
    *a_top = 0;
    *a_bottom = 0;
    if (s_font == 0) {
        return false;
    }
    for (; *a_text != 0; a_text++) {
        const Glyph* glyph = FindGlyph(s_font, *a_text);
        if (glyph != 0) {
            *a_width += glyph->m_advance + s_letterSpacing;
            if (glyph->m_offsetY > *a_top) {
                *a_top = glyph->m_offsetY;
            }
            int low = glyph->m_offsetY - glyph->m_height;
            if (low < *a_bottom) {
                *a_bottom = low;
            }
        }
    }
    *a_width -= s_letterSpacing;
    return true;
}

// 0x800A3ED0
int GetLineWidth(const unsigned short* a_text) {
    if (s_font == 0) {
        return 0;
    }
    int width = 0;
    for (; *a_text != 0 && *a_text != '\r' && *a_text != '\n' && *a_text != '\v'; a_text++) {
        const Glyph* glyph = FindGlyph(s_font, *a_text);
        if (glyph != 0) {
            width += glyph->m_advance + s_letterSpacing;
        }
    }
    width -= s_letterSpacing;
    return width;
}

// 0x800A3F74
int WrapText(const unsigned short* a_text, int a_width, TextLineCallback a_callback, void* a_user) {
    unsigned short* line = (unsigned short*)MemAlloc((WideStringLength(a_text) + 1) * sizeof(unsigned short), 0);
    unsigned short* cursor;
    int lines = 0;
    while (*a_text != 0) {
        line[0] = 0;
        bool noFont = false;
        bool end = false;
        cursor = line;
        while (*a_text != 0 && !noFont) {
            // A word, with the spaces around it
            const unsigned short* wordEnd = a_text;
            while (*wordEnd != 0) {
                if (*wordEnd != ' ' && *wordEnd != '\t') {
                    break;
                }
                wordEnd++;
            }
            while (*wordEnd != 0) {
                if (*wordEnd == ' ' || *wordEnd == '\r' || *wordEnd == '\t' || *wordEnd == '\n') {
                    break;
                }
                wordEnd++;
            }
            //! @bug: end is wrong if this word moves to the next line, or has spaces before its
            //! line break (nothing uses this: both callbacks ignore end)
            end = *wordEnd == '\r' || *wordEnd == '\n';
            while (*wordEnd != 0) {
                if (*wordEnd != ' ' && *wordEnd != '\t') {
                    break;
                }
                wordEnd++;
            }
            int length = wordEnd - a_text;
            memcpy(cursor, a_text, length * 2);
            cursor[length] = 0;
            int lineWidth;
            int top;
            int bottom;
            if (!MeasureText(line, &lineWidth, &top, &bottom)) {
                noFont = true;
                a_text = wordEnd;
                continue;
            }
            // A word that doesn't fit starts the next line (unless it's the line's only word)
            if (lineWidth > a_width && cursor != line) {
                *cursor = 0;
                break;
            }
            cursor += length;
            a_text = wordEnd;
            if (*a_text == 0) {
                continue;
            }
            if (*wordEnd == '\n') {
                a_text = wordEnd + 1;
                break;
            }
            //! @bug: a '\r' without a '\n' after it is never passed, so this loops forever. Nothing uses
            //! this: no text in the game has one
            if (*wordEnd == '\r' && wordEnd[1] == '\n') {
                a_text = wordEnd + 2;
                break;
            }
#if FIX_BUGS
            // A '\r' alone breaks the line too, as it does when drawn
            if (*wordEnd == '\r') {
                a_text = wordEnd + 1;
                break;
            }
#endif
        }
        if (!noFont) {
            WideStringLength(line);
#if FIX_BUGS
            end = a_text[-1] == '\n' || a_text[-1] == '\r';  // whether a line break ended this line
#endif
            a_callback(a_user, line, 0, 0, 0, end);
            lines++;
        }
    }
    MemFree(line);
    return lines;
}

// 0x800A4200
TextPage::TextPage() {
    m_raster = 0;
    Clear();
}

// 0x800A42A8
void TextPage::Draw() {
    bool rasterSet = false;
    if (m_batches[0].m_vertexCount != 0 && m_raster != 0) {
        rasterSet = true;
        RwEngineInstance->m_setRenderState(9, 1);
        RwEngineInstance->m_setRenderState(1, (int)m_raster);
        int first = 0;
        for (int i = 0; i < (int)m_batches.m_size; i++) {
            int count = m_batches[i].m_vertexCount;
            if (count != 0) {
                if (m_batches[i].m_blend) {
                    RwEngineInstance->m_setRenderState(8, 0);
                    RwEngineInstance->m_setRenderState(6, 1);
                } else {
                    RwEngineInstance->m_setRenderState(8, 0);
                    RwEngineInstance->m_setRenderState(6, 0);
                }
                if (m_batches[i].m_twoPass) {
                    // First the shapes, darkened by their alpha, then their color added on with its
                    // alpha multiplied in
                    m_savedColors.Resize(count);
                    for (int j = 0; j < count; j++) {
                        RwRGBA& saved = m_savedColors[j];
                        saved.red = m_vertices[first + j].m_color.red;
                        saved.green = m_vertices[first + j].m_color.green;
                        saved.blue = m_vertices[first + j].m_color.blue;
                        saved.alpha = m_vertices[first + j].m_color.alpha;
                        m_vertices[first + j].m_color.red = 0;
                        m_vertices[first + j].m_color.green = 0;
                        m_vertices[first + j].m_color.blue = 0;
                        m_vertices[first + j].m_color.alpha = saved.alpha;
                    }
                    RwEngineInstance->m_setRenderState(10, 5);
                    RwEngineInstance->m_setRenderState(11, 6);
                    RwEngineInstance->m_draw2D(3, &m_vertices[first], count, &m_indices[(first >> 2) * 6],
                                               (count >> 2) * 6);
                    for (int j = 0; j < count; j++) {
                        RwRGBA& saved = m_savedColors[j];
                        saved.red = saved.red * (saved.alpha / 255.0f);
                        saved.green = saved.green * (saved.alpha / 255.0f);
                        saved.blue = saved.blue * (saved.alpha / 255.0f);
                        saved.alpha = 0xFF;
                        m_vertices[first + j].m_color.red = saved.red;
                        m_vertices[first + j].m_color.green = saved.green;
                        m_vertices[first + j].m_color.blue = saved.blue;
                        m_vertices[first + j].m_color.alpha = saved.alpha;
                    }
                    RwEngineInstance->m_setRenderState(10, 2);
                    RwEngineInstance->m_setRenderState(11, 4);
                    RwEngineInstance->m_draw2D(3, &m_vertices[first], count, &m_indices[(first >> 2) * 6],
                                               (count >> 2) * 6);
                    RwEngineInstance->m_setRenderState(10, 5);
                    RwEngineInstance->m_setRenderState(11, 6);
                } else {
                    RwEngineInstance->m_draw2D(3, &m_vertices[first], count, &m_indices[(first >> 2) * 6],
                                               (count >> 2) * 6);
                }
            }
            first += count;
        }
    }
    if (m_worldBatches[0].m_vertexCount != 0 && m_raster != 0) {
        RwEngineInstance->m_setRenderState(9, 2);
        if (!rasterSet) {
            RwEngineInstance->m_setRenderState(1, (int)m_raster);
        }
        int first = 0;
        for (int i = 0; i < (int)m_worldBatches.m_size; i++) {
            int count = m_worldBatches[i].m_vertexCount;
            if (count != 0) {
                if (m_worldBatches[i].m_blend) {
                    RwEngineInstance->m_setRenderState(8, 0);
                    RwEngineInstance->m_setRenderState(6, 1);
                } else {
                    RwEngineInstance->m_setRenderState(8, 0);
                    RwEngineInstance->m_setRenderState(6, 0);
                }
                if (m_worldBatches[i].m_twoPass) {
                    m_savedColors.Resize(count);
                    for (int j = 0; j < count; j++) {
                        RwRGBA& saved = m_savedColors[j];
                        saved.red = m_worldVertices[first + j].m_color.red;
                        saved.green = m_worldVertices[first + j].m_color.green;
                        saved.blue = m_worldVertices[first + j].m_color.blue;
                        saved.alpha = m_worldVertices[first + j].m_color.alpha;
                        unsigned char alpha = saved.alpha;
                        m_worldVertices[first + j].m_color.red = 0;
                        m_worldVertices[first + j].m_color.green = 0;
                        m_worldVertices[first + j].m_color.blue = 0;
                        m_worldVertices[first + j].m_color.alpha = alpha;
                    }
                    RwEngineInstance->m_setRenderState(10, 5);
                    RwEngineInstance->m_setRenderState(11, 6);
                    if (RwIm3DTransform(&m_worldVertices[first], count, 0, 3) != 0) {
                        RwIm3DRenderIndexedPrimitive(3, &m_worldIndices[(first >> 2) * 6], (count >> 2) * 6);
                        RwIm3DEnd();
                    }
                    for (int j = 0; j < count; j++) {
                        RwRGBA& saved = m_savedColors[j];
                        saved.red = saved.red * (saved.alpha / 255.0f);
                        saved.green = saved.green * (saved.alpha / 255.0f);
                        saved.blue = saved.blue * (saved.alpha / 255.0f);
                        saved.alpha = 0xFF;
                        unsigned char red = saved.red;
                        unsigned char green = saved.green;
                        unsigned char blue = saved.blue;
                        unsigned char alpha = saved.alpha;
                        m_worldVertices[first + j].m_color.red = red;
                        m_worldVertices[first + j].m_color.green = green;
                        m_worldVertices[first + j].m_color.blue = blue;
                        m_worldVertices[first + j].m_color.alpha = alpha;
                    }
                    RwEngineInstance->m_setRenderState(10, 2);
                    RwEngineInstance->m_setRenderState(11, 4);
                    if (RwIm3DTransform(&m_worldVertices[first], count, 0, 3) != 0) {
                        RwIm3DRenderIndexedPrimitive(3, &m_worldIndices[(first >> 2) * 6], (count >> 2) * 6);
                        RwIm3DEnd();
                    }
                    RwEngineInstance->m_setRenderState(10, 5);
                    RwEngineInstance->m_setRenderState(11, 6);
                } else {
                    if (RwIm3DTransform(&m_worldVertices[first], count, 0, 3) != 0) {
                        RwIm3DRenderIndexedPrimitive(3, &m_worldIndices[(first >> 2) * 6], (count >> 2) * 6);
                        RwIm3DEnd();
                    }
                }
            }
            first += count;
        }
    }
}

// 0x800A4DDC
void TextPage::Clear() {
    m_vertices.Resize(0);
    m_indices.Resize(0);
    m_batches.Resize(0);
    AddEmptyBatch(m_batches);
    m_worldVertices.Resize(0);
    m_worldIndices.Resize(0);
    m_worldBatches.Resize(0);
    AddEmptyBatch(m_worldBatches);
}

// 0x800A4F6C
TextFont::TextFont() {
    m_refCount = 0;
    m_file = 0;
}

// 0x800A4F8C
TextFont::~TextFont() {
    m_pages.Clear();
    if (m_file != 0) {
        m_file->Release();
    }
}

// 0x800A5000
bool TextFont::Init(Font* a_file) {
    m_refCount = 1;
    m_file = a_file;
    m_file->m_refCount++;
    String name;
    for (int i = 0; i < m_file->m_pageCount; i++) {
        name.Format("%s%d", m_file->m_name, i + 1);
        RwTexture* texture = RwTexDictionaryFindNamedTexture(m_file->m_textures, name.CStr());
        if (texture == 0) {
            //! @bug: given up here and again by the destructor (AddFont deletes this), so a missing
            //! page texture also takes away the caller's reference. Nothing uses this: every font on the
            //! disc has all its page textures
            m_file->Release();
#if AVOID_UB || FIX_BUGS
            m_file = 0;  // so the destructor doesn't give it up again
#endif
            return false;
        }
        TextPage* page = m_pages.Add();
        page->m_raster = texture->raster;
    }
    return true;
}

// 0x800A5100
void TextFont::Draw() {
    for (unsigned int i = 0; i < m_pages.m_size; i++) {
        m_pages.m_data[i].Draw();
    }
}

// 0x800A5164
bool TextFont::IsEmpty() {
    for (unsigned int i = 0; i < m_pages.m_size; i++) {
        if (!m_pages.m_data[i].IsEmpty()) {
            return false;
        }
    }
    return true;
}

// 0x800A51C8
void TextFont::Clear() {
    for (unsigned int i = 0; i < m_pages.m_size; i++) {
        m_pages.m_data[i].Clear();
    }
}

// 0x800A5398
void SetLetterSpacing(int a_spacing) {
    s_letterSpacing = a_spacing;
}
