// The file name is made up (the original's isn't known).
// The point-to-point effect: lines of points from a start to an end, drawn as textured ribbons with
// the colors faded along them and the texture scrolled; the inner points can be jittered each frame.
// The levels' fx files make ropes, fishing lines, a hook's arm and spotlight beams of it, and
// lightning where it is jittered. The names are made up; unknown ones keep their addresses.
#include "game/effects/FxP2P.h"
#include "engine/rendering/RenderSystem.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/PrimitivePasses.h"
#include "game/rendering/RenderWareUtil.h"
#include "engine/rendering/RwTexture.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "engine/macros.h"
#include "engine/math/VectorSet.h"

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* a_frame);
bool RwTextureDestroy(RwTexture* a_texture);
RwV3d* RwV3dNormalize(RwV3d* a_out, const RwV3d* a_in);
RwStream* RwStreamReadInt32(RwStream* a_stream, int* a_ints, unsigned int a_size);
RwStream* RwStreamReadReal(RwStream* a_stream, float* a_reals, unsigned int a_size);
RwStream* RwStreamRead(RwStream* a_stream, void* a_bytes, unsigned int a_size);
}

// Vector maths on RenderWare's vectors (only what's used)
// (RwV3dAssign takes the destination's address once)
#define RwV3dAssign(out, in) { \
    RwV3d* to = (out);         \
    to->x = (in)->x;           \
    to->y = (in)->y;           \
    to->z = (in)->z;           \
}
#define RwV3dAdd(out, left, right) {    \
    (out)->x = (left)->x + (right)->x;  \
    (out)->y = (left)->y + (right)->y;  \
    (out)->z = (left)->z + (right)->z;  \
}
#define RwV3dSub(out, left, right) {    \
    (out)->x = (left)->x - (right)->x;  \
    (out)->y = (left)->y - (right)->y;  \
    (out)->z = (left)->z - (right)->z;  \
}
#define RwV3dScale(out, in, scale) { \
    (out)->x = (in)->x * (scale);    \
    (out)->y = (in)->y * (scale);    \
    (out)->z = (in)->z * (scale);    \
}
#define RwV3dCrossProduct(out, left, right) {                       \
    (out)->x = (left)->y * (right)->z - (left)->z * (right)->y;     \
    (out)->y = (left)->z * (right)->x - (left)->x * (right)->z;     \
    (out)->z = (left)->x * (right)->y - (left)->y * (right)->x;     \
}
#define RwV3dDotProduct(left, right) \
    ((left)->x * (right)->x + (left)->y * (right)->y + (left)->z * (right)->z)

// The difference of two of RenderWare's vectors, as one of the engine's
inline Vector3 operator-(const RwV3d& a_left, const RwV3d& a_right) {
    return Vector3(a_left.x - a_right.x, a_left.y - a_right.y, a_left.z - a_right.z);
}

// Whether drawing sets the render states: 0 every time, -1 this time only (it becomes 1)
signed char g_p2pStateFlag;

// 0x800A6FC4
FxP2P::FxP2P() {
    m_lineCount = 1;
    m_segmentCount = 1;
    m_startWidth = 0.3f;
    m_endWidth = 0.3f;
    m_textureRepeat = 1.0f;
    m_scrollSpeed = 0.0f;
    m_scrollSpan = 0.0f;
    m_texture = 0;
    // One and zero: opaque
    m_srcBlend = 2;
    m_destBlend = 1;
    m_start.x = m_start.y = m_start.z = 0.0f;
    m_end.x = m_end.y = m_end.z = 0.001f;
    m_startColor.red = 0xFF;
    m_startColor.green = 0xFF;
    m_startColor.blue = 0xFF;
    m_startColor.alpha = 0xFF;
    m_endColor.red = 0xFF;
    m_endColor.green = 0xFF;
    m_endColor.blue = 0xFF;
    m_endColor.alpha = 0xFF;
    m_colorJitter.red = 0;
    m_colorJitter.green = 0;
    m_colorJitter.blue = 0;
    m_colorJitter.alpha = 0;
    m_jitter.x = 0.0f;
    m_jitter.y = 0.0f;
    m_jitter.z = 0.0f;
    m_spread.m_across = m_spread.m_up = 0.0f;
    m_facing = RIBBON_UPRIGHT;
    m_axesDirty = 1;
    m_keepPoints = 0;
    m_textureOffset = 0.0f;
    Allocate();
}

// 0x800A710C
FxEffect* FxP2P::Clone() {
    FxP2P* copy = (FxP2P*)FxEffect::Clone();
    copy->m_lines = m_lines;
    copy->m_start = m_start;
    copy->m_end = m_end;
    copy->m_lineStarts.Resize(m_lineStarts.m_size);
    memcpy(copy->m_lineStarts.m_data, m_lineStarts.m_data, copy->m_lineStarts.m_size * sizeof(FxP2PPoint));
    copy->m_lineEnds.Resize(m_lineEnds.m_size);
    memcpy(copy->m_lineEnds.m_data, m_lineEnds.m_data, copy->m_lineEnds.m_size * sizeof(FxP2PPoint));
    copy->m_spread = m_spread;
    copy->m_jitter = m_jitter;
    copy->m_lineCount = m_lineCount;
    copy->m_segmentCount = m_segmentCount;
    copy->m_time = m_time;
    copy->m_startWidth = m_startWidth;
    copy->m_endWidth = m_endWidth;
    copy->m_textureRepeat = m_textureRepeat;
    copy->m_scrollSpeed = m_scrollSpeed;
    copy->m_scrollSpan = m_scrollSpan;
    copy->m_startColor = m_startColor;
    copy->m_endColor = m_endColor;
    copy->m_colorJitter = m_colorJitter;
    copy->m_axes = m_axes;
    copy->m_texture = m_texture;
    if (copy->m_texture != 0) {
        copy->m_texture->refCount++;
    }
    copy->m_srcBlend = m_srcBlend;
    copy->m_destBlend = m_destBlend;
    copy->m_facing = m_facing;
    copy->m_axesDirty = m_axesDirty;
    copy->m_keepPoints = m_keepPoints;
    copy->Allocate();
    return copy;
}

// 0x800A73AC
FxP2P::~FxP2P() {
    SetTexture(0);
}

// 0x800A7460
void FxP2P::Allocate() {
    m_lines.Resize(m_lineCount);
    m_lineStarts.Resize(m_lineCount);
    m_lineEnds.Resize(m_lineCount);
    for (int i = 0; i < m_lineCount; i++) {
        m_lines[i].Resize(m_segmentCount + 1);
    }
}

// 0x800A752C
void FxP2P::SetLineCount(unsigned int a_lineCount) {
    m_lineCount = a_lineCount;
    m_lines.Resize(m_lineCount);
    Allocate();
}

// 0x800A7608
void FxP2P::SetSegmentCount(int a_segmentCount) {
    m_segmentCount = a_segmentCount;
    Allocate();
}

// 0x800A76D8
void FxP2P::SetStart(const RwV3d* a_start) {
    m_start = *a_start;
    m_axesDirty = 1;
}

// 0x800A7704
void FxP2P::SetEnd(const RwV3d* a_end) {
    m_end = *a_end;
    m_axesDirty = 1;
}

// 0x800A7730
void FxP2P::SetColors(const RwRGBA* a_startColor, const RwRGBA* a_endColor,
                      const RwRGBA* a_colorJitter) {
    m_startColor = *a_startColor;
    m_endColor = *a_endColor;
    m_colorJitter = *a_colorJitter;
}

// 0x800A7794
void FxP2P::SetTexture(RwTexture* a_texture) {
    if (a_texture != 0) {
        a_texture->refCount++;
    }
    if (m_texture != 0) {
        RwTextureDestroy(m_texture);
    }
    m_texture = a_texture;
}

// Works out the axes the points are jittered along, from where it starts and ends
static inline void UpdateAxes(FxP2P* a_effect) {
    if (a_effect->m_axesDirty) {
        Vector3 difference = a_effect->m_start - a_effect->m_end;
        if (Dot(difference, difference) > 0.000001f) {
            AimMatrix(&a_effect->m_axes, &a_effect->m_start, &a_effect->m_end, 0);
        } else {
            memset(&a_effect->m_axes, 0, sizeof(RwMatrixTag));
        }
        a_effect->m_axesDirty = 0;
    }
}

// 0x800A77EC
void FxP2P::SpreadLines(const LineSpread* a_spread) {
    UpdateAxes(this);
    m_spread = *a_spread;
    for (unsigned int i = 0; i < m_lines.m_size; i++) {
        float acrossOffset = RandRange(-m_spread.m_across, m_spread.m_across);
        float upOffset = RandRange(-m_spread.m_up, m_spread.m_up);
        RwV3d across, up;
        RwV3dScale(&across, &m_axes.right, acrossOffset);
        RwV3dScale(&up, &m_axes.up, upOffset);
        RwV3d start, end;
        RwV3dAdd(&start, &m_start, &across);
        RwV3dAdd(&start, &start, &up);
        RwV3dAssign(&m_lineStarts[i], &start);
        RwV3dAdd(&end, &m_end, &across);
        RwV3dAdd(&end, &end, &up);
        RwV3dAssign(&m_lineEnds[i], &end);
    }
}

// 0x800A7A34
void FxP2P::Update(float a_dt) {
    UpdateAxes(this);
    if (!a_dt) {
        return;
    }
    m_time += a_dt;
    if (m_keepPoints) {
        return;
    }
    SpreadLines(&m_spread);
    for (unsigned int i = 0; i < m_lines.m_size; i++) {
        Array<FxP2PPoint>& line = m_lines[i];
        unsigned int count = line.Size();
        for (unsigned int j = 0; j < count; j++) {
            float fraction = (float)j / (float)(count - 1);
            FxP2PPoint& point = line[j];
            RwV3d end, start;
            RwV3dScale(&end, &m_lineEnds[i], fraction);
            RwV3dScale(&start, &m_lineStarts[i], 1.0f - fraction);
            RwV3dAdd(&point, &end, &start);
            if (j != 0 && j != count - 1) {
                float acrossOffset = RandRange(-m_jitter.x, m_jitter.x);
                float upOffset = RandRange(-m_jitter.y, m_jitter.y);
                float alongOffset = RandRange(-m_jitter.z, m_jitter.z);
                RwV3d across, up, along;
                RwV3dScale(&across, &m_axes.right, acrossOffset);
                RwV3dScale(&up, &m_axes.up, upOffset);
                RwV3dScale(&along, &m_axes.at, alongOffset);
                RwV3dAdd(&point, &point, &across);
                RwV3dAdd(&point, &point, &up);
                RwV3dAdd(&point, &point, &along);
            }
        }
    }
}

// 0x800A7DC4
FxP2PPoint* FxP2P::GetPoints(int a_line) {
    return m_lines.m_data[a_line].m_data;
}

// Adds a random amount (up to half of a_range either way) to a color channel, kept within 0-255
static inline void JitterChannel(unsigned char& a_value, unsigned char a_range) {
    if (a_range != 0) {
        int result = rand() % a_range - (a_range >> 1);
        result += a_value;
        a_value = result <= 0 ? 0 : (result < 255 ? result : 255);
    }
}

static inline bool IsAnyChannelSet(const RwRGBA& a_color) {
    return a_color.red != 0 || a_color.green != 0 || a_color.blue != 0 || a_color.alpha != 0;
}

// 0x800A7DD4
// Builds each line's ribbon as a strip with a pair of vertices at each point
void FxP2P::Draw() {
    bool blend = true;
    if (m_srcBlend == 2 && m_destBlend == 1) {
        blend = false;
    }
    WorldPrimitivePass* renderer = static_cast<WorldPrimitivePass*>(GetWorldRenderer()->m_passes.m_data[6]);
    int flags = 0x19;
    if (m_startColor.alpha == 0xFF && m_endColor.alpha == 0xFF && m_colorJitter.alpha == 0) {
        flags |= 2;
    }
    if (g_p2pStateFlag == 0 || g_p2pStateFlag == -1) {
        if (g_p2pStateFlag != 0) {
            g_p2pStateFlag = 1;
        }
        renderer->QueueRenderState(1, m_texture != 0 ? (int)m_texture->raster : 0);
        renderer->QueueRenderState(2, 1);
        renderer->QueueRenderState(0xA, m_srcBlend);
        renderer->QueueRenderState(0xB, m_destBlend);
        renderer->QueueRenderState(0xC, blend ? 1 : 0);
        renderer->QueueRenderState(8, blend ? 0 : 1);
    }
    const RwMatrixTag* cameraMatrix =
        RwFrameGetLTM(static_cast<RwFrame*>(GetWorldRenderer()->m_camera->object.object.parent));
    for (unsigned int i = 0; i < m_lines.m_size; i++) {
        Array<FxP2PPoint>& line = m_lines[i];
        unsigned int count = line.Size();
        TextVertex3D* vertices = renderer->AddPrimitive(4, count * 2, flags);
        RwRGBA color[2];
        color[0] = m_startColor;
        color[1] = m_endColor;
        if (IsAnyChannelSet(m_colorJitter)) {
            for (int k = 0; k < ARRAY_SIZE(color); k++) {
                JitterChannel(color[k].red, m_colorJitter.red);
                JitterChannel(color[k].green, m_colorJitter.green);
                JitterChannel(color[k].blue, m_colorJitter.blue);
                JitterChannel(color[k].alpha, m_colorJitter.alpha);
            }
        }
        bool fade = memcmp(&color[0], &color[1], sizeof(RwRGBA)) != 0;
        float textureStep = m_textureRepeat / (float)(count - 1);
        float textureU = m_textureOffset;
        if (m_scrollSpeed) {
            float speed = -m_scrollSpeed;
            float span = m_scrollSpan * (1.0f + fabsf(m_textureRepeat));
            textureU = 1.0f + ((float)fmod(speed * m_time, span) - span);
            if (speed < 0.0f) {
                textureU += span;
            }
        }
        float fractionStep = 1.0f / (float)(count - 1);
        for (unsigned int j = 0; j < count; j++) {
            // Half the ribbon's width across it, at its start and its end (end holds the direction to
            // the camera first, and along the start's share later)
            RwV3d start, end, along;
#if AVOID_UB
            // a line with one point has no segment: the one before it would be read. It stays upright
            if (m_facing == RIBBON_FACING_SEGMENTS && count > 1)
#else
            if (m_facing == RIBBON_FACING_SEGMENTS)
#endif
            {
                // Facing the camera, segment by segment
                unsigned int segment = j == count - 1 ? j - 1 : j;
                const RwV3d* next = &line[segment + 1];
                RwV3dSub(&along, next, &line[segment]);
                RwV3dSub(&end, next, &cameraMatrix->pos);
                RwV3d* across = &start;
                RwV3dCrossProduct(across, &end, &along);
                if (RwV3dDotProduct(across, across) > 0.000001f) {
                    RwV3dNormalize(across, across);
                }
                RwV3dScale(&end, &start, 0.5f * m_endWidth);
                RwV3dScale(&start, &start, 0.5f * m_startWidth);
            } else if (m_facing == RIBBON_FACING_LINE) {
                // Facing the camera, the whole line alike
                RwV3dSub(&along, &m_lineEnds[i], &m_lineStarts[i]);
                RwV3dSub(&end, &m_lineEnds[i], &cameraMatrix->pos);
                RwV3d* across = &start;
                RwV3dCrossProduct(across, &end, &along);
                if (RwV3dDotProduct(across, across) > 0.000001f) {
                    RwV3dNormalize(across, across);
                }
                RwV3dScale(&end, &start, 0.5f * m_endWidth);
                RwV3dScale(&start, &start, 0.5f * m_startWidth);
            } else {
                // Upright
                start.x = 0.0f;
                start.y = 0.5f * m_startWidth;
                start.z = 0.0f;
                end.x = 0.0f;
                end.y = 0.5f * m_endWidth;
                end.z = 0.0f;
            }
            float fraction = (float)j * fractionStep;
            unsigned int red, green, blue, alpha;
            if (fade) {
                unsigned int rest = count - j - 1;
                //! @bug: divides by count, not count - 1, so between differing colors every point is scaled by
                //! (count - 1) / count. In the game only Beats Me's spotlight beam, about a tenth too faint
#if FIX_BUGS
                // a line with one point has no steps to divide by
                unsigned int steps = count > 1 ? count - 1 : 1;
                red = (j * color[1].red) / steps + (rest * color[0].red) / steps;
                green = (j * color[1].green) / steps + (rest * color[0].green) / steps;
                blue = (j * color[1].blue) / steps + (rest * color[0].blue) / steps;
                alpha = (j * color[1].alpha) / steps + (rest * color[0].alpha) / steps;
#else
                red = (j * color[1].red) / count + (rest * color[0].red) / count;
                green = (j * color[1].green) / count + (rest * color[0].green) / count;
                blue = (j * color[1].blue) / count + (rest * color[0].blue) / count;
                alpha = (j * color[1].alpha) / count + (rest * color[0].alpha) / count;
#endif
            } else {
                red = color[0].red;
                green = color[0].green;
                blue = color[0].blue;
                alpha = color[0].alpha;
            }
            RwV3d off, side;
            RwV3dScale(&off, &end, fraction);
            RwV3dScale(&along, &start, 1.0f - fraction);
            RwV3dAdd(&off, &off, &along);
            unsigned int vertex = j * 2;
            const RwV3d& point = line[j];
            RwV3dSub(&side, &point, &off);
            CopyToRw(vertices[vertex].m_position, side);
            vertices[vertex].m_color.red = red;
            vertices[vertex].m_color.green = green;
            vertices[vertex].m_color.blue = blue;
            vertices[vertex].m_color.alpha = alpha;
            vertices[vertex].m_u = textureU;
            vertices[vertex].m_v = 0.0f;
            RwV3dAdd(&side, &point, &off);
            CopyToRw(vertices[vertex + 1].m_position, side);
            vertices[vertex + 1].m_color.red = red;
            vertices[vertex + 1].m_color.green = green;
            vertices[vertex + 1].m_color.blue = blue;
            vertices[vertex + 1].m_color.alpha = alpha;
            vertices[vertex + 1].m_u = textureU;
            vertices[vertex + 1].m_v = 1.0f;
            textureU += textureStep;
        }
    }
}

// 0x800A8608
bool FxP2P::Read(RwStream* a_stream, bool a_unused) {
    bool ok = FxEffect::Read(a_stream, a_unused);
    if (ok) {
        int version;
        RwStreamReadInt32(a_stream, &version, sizeof(version));
        RwStreamReadInt32(a_stream, &m_lineCount, sizeof(m_lineCount));
        RwStreamReadInt32(a_stream, &m_segmentCount, sizeof(m_segmentCount));
        RwStreamReadReal(a_stream, &m_startWidth, sizeof(m_startWidth));
        RwStreamReadReal(a_stream, &m_endWidth, sizeof(m_endWidth));
        RwStreamReadReal(a_stream, &m_textureRepeat, sizeof(m_textureRepeat));
        RwStreamReadReal(a_stream, &m_scrollSpeed, sizeof(m_scrollSpeed));
        RwStreamReadReal(a_stream, &m_scrollSpan, sizeof(m_scrollSpan));
        RwStreamReadReal(a_stream, &m_jitter.x, sizeof(m_jitter));
        RwStreamReadReal(a_stream, &m_spread.m_across, sizeof(m_spread));
        RwStreamRead(a_stream, &m_startColor, sizeof(m_startColor));
        RwStreamRead(a_stream, &m_endColor, sizeof(m_endColor));
        RwStreamRead(a_stream, &m_colorJitter, sizeof(m_colorJitter));
        int length;
        RwStreamReadInt32(a_stream, &length, sizeof(length));
        if (length != 0) {
            char* name = new char[length + 1];
            RwStreamRead(a_stream, name, length);
            name[length] = 0;
            if (m_texture != 0) {
                RwTextureDestroy(m_texture);
            }
            ResourceFile* resource = FindResource(name);
            if (resource != 0) {
                m_texture = static_cast<RwTexture*>(resource->GetData());
                if (m_texture != 0) {
                    m_texture->refCount++;
                }
            } else {
                ok = false;
            }
            delete[] name;
        }
        // Older files only say whether it's additive
        unsigned char additive;
        unsigned char facing;
        RwStreamRead(a_stream, &facing, sizeof(facing));
        m_facing = facing;
        if (version >= 3) {
            RwStreamReadInt32(a_stream, &m_srcBlend, sizeof(m_srcBlend));
            RwStreamReadInt32(a_stream, &m_destBlend, sizeof(m_destBlend));
        } else {
            RwStreamRead(a_stream, &additive, sizeof(additive));
            if (additive != 0) {
                m_srcBlend = 5;
                m_destBlend = 2;
            } else {
                m_srcBlend = 2;
                m_destBlend = 1;
            }
        }
        Allocate();
    }
    return ok;
}
