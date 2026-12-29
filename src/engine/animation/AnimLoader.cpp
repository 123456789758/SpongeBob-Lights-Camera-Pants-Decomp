// The file name is made up (the original's isn't known).
// The animations' loader: an animation file has the RenderWare animation, the morph animation that
// goes with it, and the game's own chunk (the animation's settings and its timed events). The
// bounding sphere is made relative to where the first key frame puts the root. Then freeing an
// animation, registering the loader for them, and the growable array the events are kept in. The
// names are made up.
#include "engine/files/ResourceSystem.h"
#include "engine/animation/AnimClip.h"
#include "engine/util/SharedString.h"
#include "engine/files/RwStreamTypes.h"
#include <new>
#include <string.h>

// RenderWare (only the parts used)
struct RwStream;

// A standard key frame and a compressed one (only the translations are read)
struct KeyFrame {
    /* 0x00 */ void* m_prevFrame;
    /* 0x04 */ float m_time;
    /* 0x08 */ float m_rotation[4];
    /* 0x18 */ float m_translationX;
    /* 0x1C */ float m_translationY;
    /* 0x20 */ float m_translationZ;
};

struct CompressedKeyFrame {
    /* 0x00 */ void* m_prevFrame;
    /* 0x04 */ float m_time;
    /* 0x08 */ unsigned short m_rotation[4];
    /* 0x10 */ unsigned short m_translationX;
    /* 0x12 */ unsigned short m_translationY;
    /* 0x14 */ unsigned short m_translationZ;
};

// A compressed animation's custom data: the translations' offset and scale
struct CompressedAnimRange {
    /* 0x00 */ Vector3 m_offset;
    /* 0x0C */ Vector3 m_scale;
};

// The game's chunk in an animation file
struct AnimFileInfo {
    /* 0x00 */ int m_boneMask;
    /* 0x04 */ int unk4;  // never read (1 in six animations, else 0)
    /* 0x08 */ int m_numNodes;
    /* 0x0C */ float m_motionDistance;
    // How many events follow it
    /* 0x10 */ int m_eventCount;
    // A box round the animation, z up (never read)
    /* 0x14 */ RwV3d m_boxMin;
    /* 0x20 */ RwV3d m_boxMax;
    /* 0x2C */ RwV3d m_center;
    /* 0x38 */ float m_radius;
};

extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
RwStream* RwStreamReadChunkHeaderInfo(RwStream* stream, RwChunkHeaderInfo* info);
RwStream* RwStreamReadInt32(RwStream* stream, void* ints, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* reals, unsigned int size);
RwStream* RwStreamRead(RwStream* stream, void* bytes, unsigned int size);
RwStream* RwStreamSkip(RwStream* stream, unsigned int size);
RtAnimAnimation* fn_8037CA78(RwStream* stream);
void* RpDMorphAnimationStreamRead(RwStream* stream);
}

// The stream the resources are read through (ResourceSystem.cpp)
extern RwStreamCustom g_resourceStream;

// A compressed key frame's number
static inline float UncompressFloat(unsigned short a_value) {
    union {
        /* 0x00 */ unsigned int word;
        /* 0x00 */ float value;
    } bits;
    bits.word = (a_value & 0x8000) << 16;
    if (a_value & 0x7FFF) {
        bits.word |= ((a_value & 0x7800) << 12) + 0x38000000;
        bits.word |= (a_value & 0x7FF) << 12;
    }
    return bits.value;
}

// 0x800636CC
void* LoadAnimation(void* a_unused, void* a_data, int a_fileSize, const char* a_name, int* a_size) {
    *a_size = 0;
    RtAnimAnimation* anim = 0;
    void* morphAnim = 0;
    AnimClip* result = 0;
    RwStream* stream = RwStreamOpen(4, 1, &g_resourceStream);
    AnimFileInfo header;
    memset(&header, 0, sizeof(header));
    AnimEventList events;
    if (stream != 0) {
        RwChunkHeaderInfo info;
        while (RwStreamReadChunkHeaderInfo(stream, &info) != 0) {
            switch (info.type) {
            case 0x1B:
                *a_size += info.length;
                anim = fn_8037CA78(stream);
                break;
            case 0x1E:
                *a_size += info.length;
                morphAnim = RpDMorphAnimationStreamRead(stream);
                break;
            case 0xCAFE50:
                *a_size += info.length;
                RwStreamReadInt32(stream, &header, sizeof(header));
                for (int i = 0; i < header.m_eventCount; i++) {
                    if (events.m_size >= events.m_capacity) {
                        events.Reserve(events.m_size + 1, false);
                    }
                    AnimEvent* event = new (&events.m_data[events.m_size++]) AnimEvent;
                    RwStreamReadReal(stream, &event->m_time, sizeof(float));
                    int length;
                    RwStreamReadInt32(stream, &length, sizeof(int));
                    char* text = event->m_name.GetBuffer(length);
                    RwStreamRead(stream, text, length);
                    event->m_name.ReleaseBuffer(-1);
                }
                //! @bug: should be +=: the sizes counted so far are lost. Nothing uses this: the game's
                //! files have the events before the animation
#if !FIX_BUGS
                *a_size = info.length;
#endif
                break;
            default:
                RwStreamSkip(stream, info.length);
                break;
            }
        }
        RwStreamClose(stream, &g_resourceStream);

        if (anim != 0) {
            float startX;
            float startY;
            float startZ;
            const void* frames = anim->pFrames;
            int type = anim->interpInfo->typeID;
            if (type == 1 || type == 0x101) {
                const KeyFrame* key = (const KeyFrame*)frames;
                startX = key->m_translationX;
                startY = key->m_translationY;
                startZ = key->m_translationZ;
            } else if (type == 2) {
                const CompressedKeyFrame* key = (const CompressedKeyFrame*)frames;
                float translationX = UncompressFloat(key->m_translationX);
                float translationY = UncompressFloat(key->m_translationY);
                float translationZ = UncompressFloat(key->m_translationZ);
                const CompressedAnimRange* range = (const CompressedAnimRange*)anim->customData;
                Vector3 offset = range->m_offset;
                Vector3 start = Vector3(translationX * range->m_scale.x, translationY * range->m_scale.y,
                                        translationZ * range->m_scale.z) +
                                offset;
                startX = start.x;
                startY = start.y;
                startZ = start.z;
            } else {
                startX = startY = startZ = 0.0f;
            }

            result = CreateAnimClip(anim);
            result->m_boneMask = header.m_boneMask;
            result->m_motionDistance = header.m_motionDistance;
            result->m_numNodes = header.m_numNodes;
            result->m_duration = anim->duration;
            result->m_invDuration = 1.0f / result->m_duration;
            result->m_center.x = header.m_center.x;
            result->m_center.y = header.m_center.y;
            result->m_center.z = header.m_center.z;
            result->m_center.x -= startX;
            result->m_center.y -= startY;
            result->m_center.z -= startZ;
            result->m_radius = header.m_radius;
            if (result->m_duration > 0.0f) {
                result->m_motionSpeed = result->m_motionDistance / result->m_duration;
            }
            result->m_events = events;
            result->m_morphAnim = morphAnim;
            events.Clear();
        }
        return result;
    }
    return 0;
}

// 0x80063AFC
// Frees an animation
static bool FreeAnimation(void* a_data) {
    if (a_data != 0) {
        ReleaseAnimClip((AnimClip*)a_data);
        return true;
    }
    return false;
}

// 0x80063B30
// Registers the animations' loader
void RegisterAnimationLoader() {
    RegisterResourceType("animation", "anm", 1, 7, LoadAnimation, FreeAnimation, 0);
}

unsigned int AnimEventList::s_minCapacity = 2;

// 0x80063B78
void AnimEventList::Reserve(unsigned int a_count, bool) {
    if (m_capacity < a_count) {
        unsigned int capacity;
        if (m_growBy != 0) {
            capacity = m_growBy * (a_count / m_growBy + 1);
        } else {
            unsigned int size = a_count + 1;
            if (s_minCapacity > size) {
                size = s_minCapacity;
            }
            size--;
            size |= size >> 16;
            size |= size >> 8;
            size |= size >> 4;
            size |= size >> 2;
            size |= size >> 1;
            capacity = size + 1;
        }
        AnimEvent* entries =
            (AnimEvent*)operator new[](capacity * sizeof(AnimEvent));
        if (m_data != 0) {
            for (unsigned int i = 0; i < m_size; i++) {
                new (&entries[i]) AnimEvent(m_data[i]);
                m_data[i].~AnimEvent();
            }
            operator delete[](m_data);
        }
        m_data = entries;
        m_capacity = capacity;
    }
}

// 0x80063C98
AnimEventList& AnimEventList::operator=(const AnimEventList& a_other) {
    for (unsigned int i = 0; i < m_size; i++) {
        m_data[i].~AnimEvent();
    }
    if (m_capacity >= a_other.m_size) {
        m_size = a_other.m_size;
        for (unsigned int i = 0; i < m_size; i++) {
            new (&m_data[i]) AnimEvent(a_other.m_data[i]);
        }
        return *this;
    }
    if (m_data != 0) {
        operator delete[](m_data);
        m_data = 0;
    }
    m_size = a_other.m_size;
    m_capacity = a_other.m_size;
    if (m_capacity != 0) {
        m_data = (AnimEvent*)operator new[](m_capacity * sizeof(AnimEvent));
        for (unsigned int i = 0; i < m_size; i++) {
            new (&m_data[i]) AnimEvent(a_other.m_data[i]);
        }
    }
    return *this;
}
