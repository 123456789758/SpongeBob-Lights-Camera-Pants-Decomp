// The file name is made up (the original's isn't known).
// Wind and IRenderWind: a wind that shifts and gusts, the streaks (lines) and drops (quads facing
// the camera) of rain it blows, and the SetWind and GetWind script functions.
// SetWind, GetWind and their table's "dir" and "vel" are real; the other names are made up.
// A leftover: no level places a Wind, and no script calls SetWind or GetWind.
#include "game/objects/Wind.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/objects/WindFollower.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/PrimitivePasses.h"
#include "engine/objects/parts/Module.h"
#include "engine/camera/Camera.h"
#include "engine/world/World.h"
#include "game/rendering/Viewport.h"
#include "engine/files/ResourceSystem.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <new>

// Milliseconds the game has run
extern unsigned int g_timeMs;

extern "C" {
RwMatrixTag* RwMatrixOrthoNormalize(RwMatrixTag* out, const RwMatrixTag* in);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* m, const RwV3d* axis, float angle, int combine);
RwV3d* RwV3dTransformVector(RwV3d* out, const RwV3d* in, const RwMatrixTag* m);
}

inline Vector3::Vector3() {}

// Limits
#pragma explicit_zero_data on
float g_minStreakInterval = 0.0f;
float g_minStreakLife = 0.0f;
#pragma explicit_zero_data off
unsigned int g_minStreakPoints = 2;
#pragma explicit_zero_data on
unsigned int g_minStreakRed = 0;
#pragma explicit_zero_data off
unsigned int g_maxStreakRed = 255;
#pragma explicit_zero_data on
unsigned int g_minStreakGreen = 0;
#pragma explicit_zero_data off
unsigned int g_maxStreakGreen = 255;
#pragma explicit_zero_data on
unsigned int g_minStreakBlue = 0;
#pragma explicit_zero_data off
unsigned int g_maxStreakBlue = 255;
#pragma explicit_zero_data on
unsigned int g_minStreakAlpha = 0;
#pragma explicit_zero_data off
unsigned int g_maxStreakAlpha = 255;
#pragma explicit_zero_data on
float g_minDropLife = 0.0f;
#pragma explicit_zero_data off

static inline unsigned int ClampChannel(const unsigned int& a_value, const unsigned int& a_min,
                                        const unsigned int& a_max) {
    if (a_value < a_min) {
        return a_min;
    }
    if (a_value > a_max) {
        return a_max;
    }
    return a_value;
}

// Returns the old length; zero stays zero
static inline float NormalizeGetLength(RwV3d* a_vector) {
    float length = sqrtf(a_vector->x * a_vector->x + a_vector->y * a_vector->y + a_vector->z * a_vector->z);
    if (length == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
    } else {
        float scale = 1.0f / length;
        a_vector->x *= scale;
        a_vector->y *= scale;
        a_vector->z *= scale;
    }
    return length;
}

static inline float NormalizeGetLength(Vector3& a_vector) {
    float length = sqrtf(a_vector.x * a_vector.x + a_vector.y * a_vector.y + a_vector.z * a_vector.z);
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        float scale = 1.0f / length;
        a_vector.x *= scale;
        a_vector.y *= scale;
        a_vector.z *= scale;
    }
    return length;
}

// For primitives in the world
static inline WorldPrimitivePass* GetWorldPass() {
    return static_cast<WorldPrimitivePass*>(GetWorldRenderer()->m_passes.m_data[6]);
}

// 0x800BA4D4
Wind::Wind(const GameObjectHandle& a_handle) : GameObject(a_handle, 0) {
}

// 0x800BA51C
Wind::~Wind() {
}

// 0x800BA584
bool Wind::Init(World* a_world, ObjectData* a_data) {
    WindData* windData = static_cast<WindData*>(a_data);
    GameObject::Init(a_world, a_data);
    memcpy(&m_settings, &windData->m_settings, sizeof(m_settings));
    m_localWind = m_settings.m_direction;
    RwV3dTransformVector((RwV3d*)&m_wind, (RwV3d*)&m_localWind, RwFrameGetLTM(m_frame));
    m_settings.m_streakColor.alpha = m_settings.m_streakAlpha;
    m_settings.m_streakColorVariance.alpha = m_settings.m_streakAlphaVariance;
    ReleaseRender();
    m_render = CreateIRenderWind(this, 0);
    UpdateWind();
    return true;
}

// 0x800BA630
void Wind::OnLoaded() {
    static_cast<IRenderWind*>(m_render)->m_dropTexture = 0;
    if (m_settings.m_dropTextureName != 0 && *m_settings.m_dropTextureName != 0) {
        ResourceFile* resource = FindResource(m_settings.m_dropTextureName);
        if (resource != 0) {
            static_cast<IRenderWind*>(m_render)->m_dropTexture = static_cast<int*>(resource->GetData());
        }
    }
    UpdateWind();
}

// 0x800BA69C
void Wind::UpdateWind() {
    if (m_settings.m_isShifting || m_settings.m_isGusting || m_settings.m_direction.x ||
        m_settings.m_direction.y || m_settings.m_direction.z) {
        const float phi = 1.618f;
        float time = 0.001f * g_timeMs;
        float slow = 0.1f * sinf(0.01f * time);
        float min = m_settings.m_minSpeed;
        float max = m_settings.m_maxSpeed;
        float phase = 0.1f * (time * slow);
        float wave1 = cosf(0.3f * phase);
        float wave2 = cosf(phi * (0.3f * phase));
        float speed;
        if (m_settings.m_isGusting) {
            float gustCos = cosf(phi * (2.0f * (phase + slow)));
            float gustSin = sinf(2.0f * (phase + slow));
            speed = 0.25f * (max - min) * ((1.0f + gustSin) + (1.0f + gustCos)) + min;
        } else {
            speed = sqrtf(m_localWind.LengthSquared());
        }
        float shiftX = slow * sinf(phase * wave1 + wave2);
        float shiftZ = slow * cosf(phi * (phase * wave2) - wave1);
        Vector3 dir(m_localWind.x, 0.0f, m_localWind.z);
        if (m_settings.m_isShifting) {
            dir.x += shiftX;
            dir.z += shiftZ;
        }
        NormalizeGetLength((RwV3d*)&dir);
        dir = dir * speed;
        m_localWind.x = dir.x;
        m_localWind.z = dir.z;
        RwV3dTransformVector((RwV3d*)&m_wind, (RwV3d*)&m_localWind, RwFrameGetLTM(m_frame));
    }
}

// 0x800BAB28
IRenderWind* CreateIRenderWind(Wind* a_windObject, int a_unused) {
    IRenderWind* part = new (MemAlloc(sizeof(IRenderWind), 0)) IRenderWind;
    part->m_windObject = a_windObject;
    part->m_streakTimer = 0.0f;
    part->m_dropTexture = 0;
    part->m_dropTimer = 0.0f;
    part->m_dropCount = 0;
    return part;
}

// 0x800BABC0
// The list frees the streaks, but not their points
void IRenderWind::Release() {
    for (WindList<WindStreak>::Iterator it(m_streaks.m_last); it.m_node != 0; it.Prev()) {
        MemFree(it->m_points);
    }
    this->~IRenderWind();
    MemFree(this);
}

// 0x800BAC34
IRenderWind::~IRenderWind() {
}

// 0x800BAD24
// Spread across the wind's horizontal direction by a_across, along it from -a_across to a_forward,
// and up to a_up of the height above what the camera follows
void Wind::GetRandomStart(Vector3* a_out, float a_across, float a_up, float a_forward) {
    Vector3 dir(m_wind.x, 0.0f, m_wind.z);
    float length = sqrtf(Dot(dir, dir));
    if (length == 0.0f) {
        dir.x = dir.y = dir.z = 0.0f;
    } else {
        dir *= 1.0f / length;
    }
    Vector3 up(0.0f, 1.0f, 0.0f);
    Vector3 side = Cross(dir, up);
    a_out->x = 0.5f * (-dir.x * m_settings.m_width);
    a_out->y = m_settings.m_height * RandRange(0.0f, a_up);
    a_out->z = 0.5f * (-dir.z * m_settings.m_length);
    *a_out += side * (0.5f * m_settings.m_width * RandRange(-a_across, a_across));
    *a_out += dir * (0.5f * m_settings.m_length * RandRange(-a_across, a_forward));
    Camera* camera = g_drawingViewport != 0 ? g_drawingViewport->GetCamera() : 0;
    const RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
    // What the camera follows gives the height (else 2 below the camera)
    Vector3 target;
    target.y = ltm->pos.y - 2.0f;
    camera->GetTrackedCentre(&target, 0.0f);
    a_out->x += ltm->pos.x;
    a_out->y += target.y;
    a_out->z += ltm->pos.z;
}

// 0x800BB0F0
void IRenderWind::UpdateStreaks() {
    if (0.0f != m_windObject->m_settings.m_streakLife) {
        float dt = g_frameTime;
        m_streakTimer -= dt;
        if (m_streakTimer <= 0.0f) {
            m_streakTimer = RandRange(
                m_windObject->m_settings.m_streakInterval - 0.5f * m_windObject->m_settings.m_streakIntervalVariance,
                m_windObject->m_settings.m_streakInterval + 0.5f * m_windObject->m_settings.m_streakIntervalVariance);
            m_streakTimer = Max(m_streakTimer, g_minStreakInterval);
            WindList<WindStreak>::Node* streak = m_streaks.Add();
            streak->m_age = 0.0f;
            streak->m_life = RandRange(
                m_windObject->m_settings.m_streakLife - 0.5f * m_windObject->m_settings.m_streakLifeVariance,
                m_windObject->m_settings.m_streakLife + 0.5f * m_windObject->m_settings.m_streakLifeVariance);
            streak->m_life = Max(streak->m_life, g_minStreakLife);
            streak->m_invLife = 1.0f / streak->m_life;
            Vector3 start;
            m_windObject->GetRandomStart(&start, 1.0f, 1.0f, 0.3f);
#if AVOID_UB
            // a range of 0 would be a remainder by zero
            streak->m_pointCount = m_windObject->m_settings.m_streakPointsMin;
            if (m_windObject->m_settings.m_streakPointsRange != 0) {
                streak->m_pointCount += rand() % m_windObject->m_settings.m_streakPointsRange;
            }
#else
            streak->m_pointCount = m_windObject->m_settings.m_streakPointsMin +
                                   rand() % m_windObject->m_settings.m_streakPointsRange;
#endif
            streak->m_pointCount = Max(streak->m_pointCount, g_minStreakPoints);
            streak->m_points = (Vector3*)MemAlloc(streak->m_pointCount * sizeof(Vector3), 0);
            for (unsigned int i = 0; i < streak->m_pointCount; i++) {
                streak->m_points[i] = start;
            }
            unsigned int red = m_windObject->m_settings.m_streakColor.red;
            unsigned int green = m_windObject->m_settings.m_streakColor.green;
            unsigned int blue = m_windObject->m_settings.m_streakColor.blue;
            unsigned int alpha = m_windObject->m_settings.m_streakColor.alpha;
            //! @bug: a variance of 1 passes the test, then 1 >> 1 is 0: a modulo by zero (the
            //! channel gets all of rand(), so it ends up at 255). Same for green, blue and alpha.
            //! Nothing in the game does this: no level places a Wind.
#if AVOID_UB || FIX_BUGS
            if (m_windObject->m_settings.m_streakColorVariance.red > 1)
#else
            if (m_windObject->m_settings.m_streakColorVariance.red != 0)
#endif
            {
                red += rand() % (m_windObject->m_settings.m_streakColorVariance.red >> 1);
            }
#if AVOID_UB || FIX_BUGS
            if (m_windObject->m_settings.m_streakColorVariance.green > 1)
#else
            if (m_windObject->m_settings.m_streakColorVariance.green != 0)
#endif
            {
                green += rand() % (m_windObject->m_settings.m_streakColorVariance.green >> 1);
            }
#if AVOID_UB || FIX_BUGS
            if (m_windObject->m_settings.m_streakColorVariance.blue > 1)
#else
            if (m_windObject->m_settings.m_streakColorVariance.blue != 0)
#endif
            {
                blue += rand() % (m_windObject->m_settings.m_streakColorVariance.blue >> 1);
            }
#if AVOID_UB || FIX_BUGS
            if (m_windObject->m_settings.m_streakColorVariance.alpha > 1)
#else
            if (m_windObject->m_settings.m_streakColorVariance.alpha != 0)
#endif
            {
                alpha += rand() % (m_windObject->m_settings.m_streakColorVariance.alpha >> 1);
            }
            streak->m_color.red = ClampChannel(red, g_minStreakRed, g_maxStreakRed);
            streak->m_color.green = ClampChannel(green, g_minStreakGreen, g_maxStreakGreen);
            streak->m_color.blue = ClampChannel(blue, g_minStreakBlue, g_maxStreakBlue);
            streak->m_color.alpha = ClampChannel(alpha, g_minStreakAlpha, g_maxStreakAlpha);
        }
#if FIX_BUGS
        // the older entry is noted first, as Erase moves the iterator to the newer one
        WindList<WindStreak>::Node* older;
        for (WindList<WindStreak>::Iterator it(m_streaks.m_last); it.m_node != 0; it.m_node = older)
#else
        for (WindList<WindStreak>::Iterator it(m_streaks.m_last); it.m_node != 0; it.Prev())
#endif
        {
#if FIX_BUGS
            older = it->m_prev;
#endif
            it->m_age += dt;
            if (it->m_age >= it->m_life) {
                MemFree(it->m_points);
                //! @bug: Erase moves it to the newer entry: if this was the newest, it's now NULL and the
                //! older streaks aren't updated this frame. Nothing uses this: no level places a Wind.
                m_streaks.Erase(it);
            } else {
                // Each point follows the one before it; the first moves with the wind
                for (unsigned int i = it->m_pointCount; --i != 0;) {
                    it->m_points[i] = it->m_points[i - 1];
                }
                it->m_points[0].x += m_windObject->m_wind.x * dt;
                it->m_points[0].y += m_windObject->m_wind.y * dt;
                it->m_points[0].z += m_windObject->m_wind.z * dt;
            }
        }
    }
}

static inline void SetVertexPosition(TextVertex3D* a_vertex, float a_x, float a_y, float a_z) {
    a_vertex->m_position.x = a_x;
    a_vertex->m_position.y = a_y;
    a_vertex->m_position.z = a_z;
}
static inline void SetVertexColor(TextVertex3D* a_vertex, unsigned char a_red,
                                  unsigned char a_green, unsigned char a_blue, unsigned char a_alpha) {
    a_vertex->m_color.red = a_red;
    a_vertex->m_color.green = a_green;
    a_vertex->m_color.blue = a_blue;
    a_vertex->m_color.alpha = a_alpha;
}
static inline void SetVertexUV(TextVertex3D* a_vertex, float a_tu, float a_tv) {
    a_vertex->m_u = a_tu;
    a_vertex->m_v = a_tv;
}

// 0x800BB60C
// Lines from the newest point to the oldest, clear at the old end, fading with age
void IRenderWind::DrawStreaks() {
    if (0.0f != m_windObject->m_settings.m_streakLife) {
        if (m_streaks.GetCount() != 0) {
            WorldPrimitivePass* pass = static_cast<WorldPrimitivePass*>(GetWorldRenderer()->m_passes.m_data[6]);
            // No texture, both sides, alpha blending
            pass->QueueRenderState(1, 0);
            pass->QueueRenderState(0x14, 1);
            pass->QueueRenderState(0xA, 5);
            pass->QueueRenderState(0xB, 6);
            pass->QueueRenderState(0xC, 1);
            for (WindList<WindStreak>::Iterator it(m_streaks.m_first); it.m_node != 0; it.Next()) {
                TextVertex3D* vertices = pass->AddPrimitive(1, 2, 0x18);
                float fade = cos(1.5707964f * it->m_age * it->m_invLife);
                float scale = fade * (float)exp(1.0f - fade);
                float alpha = it->m_color.alpha;
                const unsigned char faded = alpha * scale;
                Vector3 first = it->m_points[0];
                vertices[0].m_position.x = first.x;
                vertices[0].m_position.y = first.y;
                vertices[0].m_position.z = first.z;
                RwRGBA color;
                color.red = it->m_color.red;
                color.green = it->m_color.green;
                color.blue = it->m_color.blue;
                color.alpha = faded;
                vertices[0].m_color = color;
                Vector3 last = it->m_points[it->m_pointCount - 1];
                vertices[1].m_position.x = last.x;
                vertices[1].m_position.y = last.y;
                vertices[1].m_position.z = last.z;
                RwRGBA end;
                end.red = it->m_color.red;
                end.green = it->m_color.green;
                end.blue = it->m_color.blue;
                end.alpha = 0;
                vertices[1].m_color = end;
            }
        }
    }
}

// 0x800BB834
bool IRenderWind::PrepareDraw() {
    if (m_enabled) {
        m_windObject->UpdateWind();
        UpdateStreaks();
        DrawStreaks();
        UpdateDrops();
        DrawDrops();
    }
    return IRender::PrepareDraw();
}

// 0x800BB8A0
// New drops come in lots, scattered round one point
void IRenderWind::UpdateDrops() {
    if (m_dropTexture == 0 || m_windObject->m_settings.m_dropFrequency == 0.0f) {
        return;
    }
    float dt = g_frameTime;
    m_dropTimer -= dt;
    if (m_dropTimer <= 0.0f) {
        float period = 5.0f * (1.0f - m_windObject->m_settings.m_dropFrequency);
        m_dropTimer = RandRange(0.8f * period, 1.2f * period);
        float life = RandRange(
            m_windObject->m_settings.m_dropLife - 0.5f * m_windObject->m_settings.m_dropLifeVariance,
            m_windObject->m_settings.m_dropLife + 0.5f * m_windObject->m_settings.m_dropLifeVariance);
        int count = (int)(10.0f * (m_windObject->m_settings.m_dropAmount + RandRange(0.0f, 0.1f)));
        Vector3 pos;
        m_windObject->GetRandomStart(&pos, 1.0f, m_windObject->m_settings.m_dropHeight, 0.3f);
        pos.y -= 0.5f * m_windObject->m_settings.m_dropSize;
        float spread = RandRange(0.1f * m_windObject->m_settings.m_dropSize,
                                 2.0f * m_windObject->m_settings.m_dropSize);
        for (int i = 0; i < count; i++) {
            WindList<WindDrop>::Node* drop = m_drops.Add();
            drop->m_age = 0.0f;
            drop->m_life = RandRange(life - 0.5f, life + 0.5f);
            drop->m_life = Max(g_minDropLife, drop->m_life);
            drop->m_invLife = 1.0f / drop->m_life;
            drop->m_size = RandRange(
                m_windObject->m_settings.m_dropSize - 0.5f * m_windObject->m_settings.m_dropSizeVariance,
                m_windObject->m_settings.m_dropSize + 0.5f * m_windObject->m_settings.m_dropSizeVariance);
            drop->m_position = pos;
            drop->m_position.x += RandRange(-spread, spread);
            drop->m_position.y += RandRange(-spread, spread);
            drop->m_position.z += RandRange(-spread, spread);
            drop->m_velocity = m_windObject->m_wind * RandRange(0.9f, 1.1f);
            drop->m_angle = RandRange(-3.1415927f, 3.1415927f);
            drop->m_spin = RandRange(-1.5707964f, 1.5707964f);
        }
        m_dropCount += count;
    }
#if FIX_BUGS
    WindList<WindDrop>::Node* older;
    for (WindList<WindDrop>::Iterator it(m_drops.m_last); it.m_node != 0; it.m_node = older)
#else
    for (WindList<WindDrop>::Iterator it(m_drops.m_last); it.m_node != 0; it.Prev())
#endif
    {
#if FIX_BUGS
        older = it->m_prev;
#endif
        it->m_age += dt;
        if (it->m_age >= it->m_life) {
            //! @bug: as in UpdateStreaks: when the newest drop expires, the older ones are skipped
            //! this frame. Nothing uses this: no level places a Wind.
            m_drops.Erase(it);
            m_dropCount--;
        } else {
            it->m_position += it->m_velocity * dt;
            it->m_angle += it->m_spin;
        }
    }
}

static inline void SetVertex(TextVertex3D* a_vertex, const Vector3& a_position,
                             unsigned char a_red, unsigned char a_green, unsigned char a_blue,
                             unsigned char a_alpha, float a_tu, float a_tv) {
    SetVertexPosition(a_vertex, a_position.x, a_position.y, a_position.z);
    SetVertexColor(a_vertex, a_red, a_green, a_blue, a_alpha);
    SetVertexUV(a_vertex, a_tu, a_tv);
}

// 0x800BBEF0
// Quads facing the camera, turned by their angles, fading in and out
void IRenderWind::DrawDrops() {
    if (m_dropCount == 0 || m_dropTexture == 0 || m_windObject->m_settings.m_dropFrequency == 0.0f) {
        return;
    }
    Camera* camera = g_drawingViewport != 0 ? g_drawingViewport->GetCamera() : 0;
    const RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
    RwV3d axis = {0.0f, 0.0f, 1.0f};
    WorldPrimitivePass* pass = GetWorldPass();
    pass->QueueRenderState(0xA, m_windObject->m_settings.m_dropSrcBlend);
    pass->QueueRenderState(0xB, m_windObject->m_settings.m_dropDestBlend);
    pass->QueueRenderState(0xC, 1);
    pass->QueueRenderState(0x14, 1);
    pass->QueueRenderState(1, *m_dropTexture);
    unsigned short index = 0;
    unsigned short* indices;
    TextVertex3D* vertices = pass->AddIndexedPrimitive(3, m_dropCount * 4, m_dropCount * 6, 0x19, &indices);
    unsigned char red = m_windObject->m_settings.m_dropColor.red;
    unsigned char green = m_windObject->m_settings.m_dropColor.green;
    unsigned char blue = m_windObject->m_settings.m_dropColor.blue;
    unsigned char alpha = m_windObject->m_settings.m_dropAlpha;
    for (WindList<WindDrop>::Iterator it(m_drops.m_first); it.m_node != 0; it.Next()) {
        WindDrop& drop = *it.m_node;
        float fade = sin(3.1415927f * (drop.m_age * drop.m_invLife));
        float scale = fade * (float)exp(1.0f - fade);
        unsigned char dropAlpha = alpha * scale;
        RwMatrixTag matrix;
        AimMatrix(&matrix, (RwV3d*)&drop.m_position, &ltm->pos, &ltm->up);
        RwMatrixRotate(&matrix, &axis, drop.m_angle, 1);
        // Out by its size along the matrix's right and up
        Vector3 corner0 = drop.m_position - (Vector3&)matrix.right * drop.m_size + (Vector3&)matrix.up * drop.m_size;
        Vector3 corner1 = drop.m_position - (Vector3&)matrix.right * drop.m_size - (Vector3&)matrix.up * drop.m_size;
        Vector3 corner2 = drop.m_position + (Vector3&)matrix.right * drop.m_size + (Vector3&)matrix.up * drop.m_size;
        Vector3 corner3 = drop.m_position + (Vector3&)matrix.right * drop.m_size - (Vector3&)matrix.up * drop.m_size;
        SetVertex(&vertices[0], corner0, red, green, blue, dropAlpha, 0.0f, 0.0f);
        SetVertex(&vertices[1], corner1, red, green, blue, dropAlpha, 0.0f, 1.0f);
        SetVertex(&vertices[2], corner2, red, green, blue, dropAlpha, 1.0f, 0.0f);
        SetVertex(&vertices[3], corner3, red, green, blue, dropAlpha, 1.0f, 1.0f);
        vertices += 4;
        indices[0] = index;
        indices[1] = index + 1;
        indices[2] = index + 2;
        indices[3] = index + 1;
        indices[4] = index + 3;
        indices[5] = index + 2;
        indices += 6;
        index += 4;
    }
}

// 0x800BC330
// SetWind(direction, speed, minSpeed, maxSpeed)
int gmfWindSetWind(gmThread* a_thread) {
    Wind* windObject = (Wind*)a_thread->ThisUser_NoChecks();
    if (windObject != 0) {
        GM_CHECK_NUM_PARAMS(4);
        GM_CHECK_USER_PARAM(float*, GM_VECTOR3, direction, 0);
        GM_CHECK_FLOAT_PARAM(speed, 1);
        GM_CHECK_FLOAT_PARAM(min, 2);
        GM_CHECK_FLOAT_PARAM(max, 3);
        Vector3 dir;
        WindSettings settings = windObject->m_settings;
        for (int i = 0; i < 3; i++) {
            dir[i] = direction[i];
        }
        NormalizeGetLength(dir);
        const Vector3& wind = dir * speed;
        RwMatrixTag inv;
        windObject->m_wind = wind;
        RwMatrixInvert((Transform*)&inv, (const Transform*)RwFrameGetLTM(windObject->m_frame));
        RwV3dTransformVector((RwV3d*)&windObject->m_localWind, (RwV3d*)&wind, &inv);
        NormalizeGetLength(dir);
        settings.m_direction = dir;
        settings.m_minSpeed = min;
        settings.m_maxSpeed = max;
        windObject->m_settings = settings;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800BC9D0
// GetWind(): a table with "dir" and "vel" (the speed)
int gmfWindGetWind(gmThread* a_thread) {
    Wind* windObject = (Wind*)a_thread->ThisUser_NoChecks();
    if (windObject != 0) {
        Vector3 dir = windObject->m_wind;
        float speed = NormalizeGetLength((RwV3d*)&dir);
        gmTableObject* table = a_thread->PushNewTable();
        table->Set(a_thread->GetMachine(), "dir", gmVariable(gmVector3_Create(a_thread->GetMachine(), &dir.x)));
        table->Set(a_thread->GetMachine(), "vel", gmVariable(speed));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800BCC20
extern gmFunctionEntry s_windLib[2];

void BindWindLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_windLib, ARRAY_SIZE(s_windLib));
}

gmFunctionEntry s_windLib[] = {
    {"SetWind", gmfWindSetWind},
    {"GetWind", gmfWindGetWind},
};
