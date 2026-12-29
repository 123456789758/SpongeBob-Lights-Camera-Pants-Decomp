// The file name is made up (the original's isn't known).
// The camera tracks: their loader, and where the camera is at a time. The names are made up; unknown
// ones keep their addresses.

#include "game/camera/CameraTrack.h"
#include "engine/EngineTypes.h"
#include "engine/files/ResourceSystem.h"
#include "engine/math/Quaternion.h"
#include "game/players/IThinkPlayer.h"

#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/world/Zone.h"
#include "engine/input/Input.h"
#include "gmCallScript.h"

extern "C" {
RwStream* RwStreamOpen(int a_type, int a_accessType, const void* a_data);
bool RwStreamClose(RwStream* a_stream, void* a_data);
RwStream* RwStreamReadInt32(RwStream* a_stream, int* a_values, unsigned int a_size);
RwStream* RwStreamReadInt16(RwStream* a_stream, short* a_values, unsigned int a_size);
RwStream* RwStreamReadReal(RwStream* a_stream, float* a_values, unsigned int a_size);
}

// The custom stream the loaders read the file being loaded through (GameLoop.cpp)
struct RwStreamCustom;
extern RwStreamCustom g_resourceStream;

static inline void CopyKey(const CameraTrackKey& a_key, Vector3* a_position, RtQuat* a_rotation,
                           float* a_fov)
{
    a_position->x = a_key.m_position.x;
    a_position->y = a_key.m_position.y;
    a_position->z = a_key.m_position.z;
    a_rotation->imag.x = a_key.m_rotation.imag.x;
    a_rotation->imag.y = a_key.m_rotation.imag.y;
    a_rotation->imag.z = a_key.m_rotation.imag.z;
    a_rotation->real = a_key.m_rotation.real;
    *a_fov = a_key.m_fov;
}

// 0x80200FD0
// Finds the keys around the time and blends them
bool CameraTrack::GetAt(float a_time, Vector3* a_position, RtQuat* a_rotation, float* a_fov, bool a_loop)
{
    int last = m_keyCount - 1;
    float time;
    if (!a_loop) {
        if (a_time > m_length) {
            CopyKey(m_keys[last], a_position, a_rotation, a_fov);
            return true;
        }
        time = Clamp(a_time, 0.0f, m_length);
    } else {
        time = fmodf(a_time, m_length);
    }
    int low = 0;
    int high = last;
    if (time < m_keys[0].m_time) {
        return false;
    }
    if (time > m_keys[last].m_time) {
        return false;
    }
#if AVOID_UB || FIX_BUGS
    // a track with one key has no pair of keys to blend
    if (last == 0) {
        CopyKey(m_keys[0], a_position, a_rotation, a_fov);
        return true;
    }
#endif
    int mid;
    while (high >= low) {
        mid = (low + high) >> 1;
        //! @bug: in a track with one key this reads m_keys[1], past the end of the array (as does
        //! the blend below). Nothing uses this: every track in the game has at least 5 keys
        if (m_keys[mid].m_time <= time && time <= m_keys[mid + 1].m_time) {
            break;
        }
        if (time < m_keys[mid].m_time) {
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }
    CameraTrackKey* key = &m_keys[mid];
    if (key[1].m_isCut != 0) {
        CopyKey(*key, a_position, a_rotation, a_fov);
    } else {
        float fraction = Clamp((time - key->m_time) / (key[1].m_time - key->m_time), 0.0f, 1.0f);
        a_position->x = fraction * (key[1].m_position.x - key->m_position.x) + key->m_position.x;
        a_position->y = fraction * (key[1].m_position.y - key->m_position.y) + key->m_position.y;
        a_position->z = fraction * (key[1].m_position.z - key->m_position.z) + key->m_position.z;
        QuatSlerp(a_rotation, &key->m_rotation, &key[1].m_rotation, fraction);
        *a_fov = fraction * (key[1].m_fov - key->m_fov) + key->m_fov;
    }
    return true;
}

// 0x80201244
static void* LoadCamTrackFile(void* a_unused1, void* a_unused2, int a_fileSize, const char* a_name,
                              int* a_size)
{
    CameraTrack* track = 0;
    RwStream* stream = RwStreamOpen(4, 1, &g_resourceStream);
    if (stream != 0) {
        int magic = 0;
        RwStreamReadInt32(stream, &magic, sizeof(magic));
        //! @bug: a file that doesn't start with 'CTX1' leaves the stream open. Nothing uses this:
        //! every track file starts with it
        if (magic != 'CTX1') {
#if FIX_BUGS
            RwStreamClose(stream, &g_resourceStream);
#endif
            return 0;
        }
        unsigned short count;
        unsigned short frameRate;
        float length;
        RwStreamReadInt16(stream, reinterpret_cast<short*>(&count), sizeof(count));
        RwStreamReadInt16(stream, reinterpret_cast<short*>(&frameRate), sizeof(frameRate));
        RwStreamReadReal(stream, &length, sizeof(length));
        track = new CameraTrack(count, frameRate, length);
        for (int i = 0; i < count; i++) {
            RwStreamReadInt32(stream, reinterpret_cast<int*>(&track->m_keys[i].m_isCut),
                              sizeof(track->m_keys[i].m_isCut));
            // The rest of the key is all floats
            RwStreamReadReal(stream, &track->m_keys[i].m_time,
                             sizeof(CameraTrackKey) - sizeof(track->m_keys[i].m_isCut));
        }
        RwStreamClose(stream, &g_resourceStream);
    }
    return track;
}

// 0x802013D0
CameraTrackKey::CameraTrackKey()
{
}

// 0x802013D4
static bool FreeCamTrackFile(void* a_data)
{
    if (a_data != 0) {
        CameraTrack* track = static_cast<CameraTrack*>(a_data);
        if (track->m_keys != 0) {
            delete[] track->m_keys;
        }
        track->m_keys = 0;
        delete track;
    }
    return true;
}

// 0x80201448
// Registers the loader of the "camtrack" resources
void RegisterCamTrackLoader()
{
    RegisterResourceType("camtrack", "ctx", 1, 11, LoadCamTrackFile, FreeCamTrackFile, 0);
}

// 0x80201490
CameraTrack::~CameraTrack()
{
    if (m_keys != 0) {
        delete[] m_keys;
    }
    m_keys = 0;
}
