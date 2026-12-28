#ifndef GAME_WIND_H
#define GAME_WIND_H

// The file name is made up (the original's isn't known).
// Wind, an object holding a wind, and IRenderWind, which draws its streaks and drops of rain. The
// script functions' names are real; the other names are made up or address names.
// A leftover: no level places a Wind, and no script calls SetWind or GetWind.

#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/memory/EngineHeap.h"
#include "engine/text/TextRenderer.h"
#include "engine/EngineTypes.h"
#include "game/system/GameObjectType.h"

class gmThread;
class gmMachine;
struct RpAtomic;

// A streak of rain
struct WindStreak {
    /* 0x00 */ float m_age;
    /* 0x04 */ float m_life;
    /* 0x08 */ float m_invLife;  // 1 / m_life
    /* 0x0C */ unsigned int m_pointCount;
    /* 0x10 */ Vector3* m_points;  // newest first
    /* 0x14 */ RwRGBA m_color;
    /* 0x18 */ int unk18;  // never used
};

// A drop of rain
struct WindDrop {
    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ Vector3 m_velocity;
    /* 0x18 */ float m_age;
    /* 0x1C */ float m_life;
    /* 0x20 */ float m_invLife;
    /* 0x24 */ float m_size;
    /* 0x28 */ float m_angle;
    /* 0x2C */ float m_spin;  // added to the angle each frame
};

// A doubly linked list on the engine's heap; the links come after the entry
template <class T>
struct WindList {
    struct Node : public T {
        /* +0x00 */ Node* m_prev;
        /* +0x04 */ Node* m_next;
    };

    WindList() {
        m_last = 0;
        m_first = 0;
    }
    ~WindList() {
        Clear();
    }

    // Stays on NULL once past an end
    struct Iterator {
        Iterator(Node* a_node) : m_node(a_node) {}

        void Next() {
            if (m_node != 0) {
                m_node = m_node->m_next;
            }
        }
        void Prev() {
            if (m_node != 0) {
                m_node = m_node->m_prev;
            }
        }
        Node* operator->() const { return m_node; }

        /* 0x00 */ Node* m_node;
    };

    unsigned int GetCount() const {
        unsigned int count = 0;
        for (Node* node = m_first; node != 0; node = node->m_next) {
            count++;
        }
        return count;
    }
    // Appends an entry for the caller to fill in
    Node* Add() {
        Node* node = new (MemAlloc(sizeof(Node), 0)) Node;
        if (m_last == 0) {
            m_last = node;
            m_first = node;
            node->m_next = 0;
            node->m_prev = 0;
        } else {
            m_last->m_next = node;
            node->m_prev = m_last;
            node->m_next = 0;
            m_last = node;
        }
        return node;
    }
    // Frees the entry and moves the iterator to the next one
    void Erase(Iterator& a_it) {
        Node* node = a_it.m_node;
        if (node != 0) {
            a_it.Next();
            if (node->m_prev != 0) {
                node->m_prev->m_next = node->m_next;
            }
            if (node->m_next != 0) {
                node->m_next->m_prev = node->m_prev;
            }
            if (m_first == node) {
                m_first = node->m_next;
            }
            if (m_last == node) {
                m_last = node->m_prev;
            }
            MemFree(node);
        }
    }
    void Clear() {
        for (Node* node = m_first; node != 0;) {
            Node* next = node->m_next;
            MemFree(node);
            node = next;
        }
        m_last = 0;
        m_first = 0;
    }

    /* 0x00 */ Node* m_first;
    /* 0x04 */ Node* m_last;
};

// From the object's data
struct WindSettings {
    // The space the rain falls in
    /* 0x00 */ float m_width;
    /* 0x04 */ float m_height;
    /* 0x08 */ float m_length;
    /* 0x0C */ Vector3 m_direction;
    /* 0x18 */ float m_followerBackOffset;
    /* 0x1C */ float m_minSpeed;
    /* 0x20 */ float m_maxSpeed;
    /* 0x24 */ bool m_isShifting;
    /* 0x25 */ bool m_isGusting;
    // Streaks: times in seconds; the points are Min plus less than Range; the alphas are apart
    // in the data
    /* 0x28 */ float m_streakLife;
    /* 0x2C */ float m_streakLifeVariance;
    /* 0x30 */ float m_streakInterval;
    /* 0x34 */ float m_streakIntervalVariance;
    /* 0x38 */ int m_streakPointsMin;
    /* 0x3C */ int m_streakPointsRange;
    /* 0x40 */ RwRGBA m_streakColor;
    /* 0x44 */ int m_streakAlpha;
    /* 0x48 */ RwRGBA m_streakColorVariance;
    /* 0x4C */ int m_streakAlphaVariance;
    // Drops
    /* 0x50 */ const char* m_dropTextureName;
    /* 0x54 */ float m_dropLife;
    /* 0x58 */ float m_dropLifeVariance;
    /* 0x5C */ float m_dropSize;
    /* 0x60 */ float m_dropSizeVariance;
    /* 0x64 */ float m_dropFrequency;  // 0 (none) to 1
    /* 0x68 */ float m_dropAmount;     // tenths of a lot's drops
    /* 0x6C */ float m_dropHeight;
    /* 0x70 */ RwRGBA m_dropColor;
    /* 0x74 */ int m_dropAlpha;
    /* 0x78 */ int m_dropSrcBlend;
    /* 0x7C */ int m_dropDestBlend;
};

struct WindData : public ObjectData {
    /* 0x60 */ WindSettings m_settings;
};

// Object type 0x29: a wind that shifts and gusts, with its rain's settings
class Wind : public GameObject {
public:
    Wind(const GameObjectHandle& a_handle);
    virtual ~Wind();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x800BCC50
    virtual unsigned int GetType() {
        return GOT_WIND;
    }

    // Shifts and gusts the wind, and updates m_wind
    void UpdateWind();
    // A random point around the camera for a streak or drop to start at
    void GetRandomStart(Vector3* a_out, float a_across, float a_up, float a_forward);

    /* 0x70 */ Vector3 m_localWind;  // in the object's space
    /* 0x7C */ Vector3 m_wind;       // in the world's
    /* 0x88 */ WindSettings m_settings;
};

// Wind's render part: makes, moves and draws the streaks and drops
class IRenderWind : public IRender {
public:
    IRenderWind() : IRender(0, UPDATE_BY_OWNER) {
    }
    virtual ~IRenderWind();
    virtual void Release();
    // Updates and draws everything
    virtual bool PrepareDraw();

    void UpdateStreaks();
    void DrawStreaks();
    void UpdateDrops();
    void DrawDrops();

    /* 0x3C */ Wind* m_windObject;
    /* 0x40 */ WindList<WindStreak> m_streaks;
    /* 0x48 */ float m_streakTimer;  // until the next one
    /* 0x4C */ int* m_dropTexture;
    /* 0x50 */ WindList<WindDrop> m_drops;
    /* 0x58 */ float m_dropTimer;  // until the next lot
    /* 0x5C */ int m_dropCount;
};

// a_unused isn't read
IRenderWind* CreateIRenderWind(Wind* a_windObject, int a_unused);

void BindWindLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfWindSetWind(gmThread* a_thread);
int gmfWindGetWind(gmThread* a_thread);

#endif
