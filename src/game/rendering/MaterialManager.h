#ifndef GAME_MATERIALMANAGER_H
#define GAME_MATERIALMANAGER_H

// The file name is made up (the original's isn't known).
// The manager of the atomics' materials: it shares materials between atomics and plays their UV
// animations (MaterialManager.cpp, MaterialTables.cpp). The names are made up; unknown things keep
// their address names.

#include "engine/EngineTypes.h"
#include "engine/util/SharedString.h"
#include "game/rendering/MaterialTables.h"

struct RpMaterial;
struct RpAtomic;
struct RpClump;

// A link in a circular list
struct MaterialLink : public ListLink {
    MaterialLink() { m_next = m_prev = 0; }
    void InsertBefore(ListLink* a_link) {
        m_next = a_link;
        m_prev = a_link->m_prev;
        m_prev->m_next = this;
        m_next->m_prev = this;
    }
    void Unlink() {
        m_next->m_prev = m_prev;
        m_prev->m_next = m_next;
        m_next = m_prev = 0;
    }
};

// One material the manager keeps
struct MaterialEntry {
    ~MaterialEntry() {
        if (m_link.m_next != 0) {
            m_link.m_next->m_prev = m_link.m_prev;
            m_link.m_prev->m_next = m_link.m_next;
        }
    }
    /* 0x00 */ MaterialLink m_link;
    /* 0x08 */ RpMaterial* m_material;
    /* 0x0C */ int m_useCount; // atomics using it
    /* 0x10 */ int m_index;    // its place in the list
    /* 0x14 */ float m_speed;  // of its UV animation
};

// The list of entries (empty while it points at itself)
struct MaterialList : public ListLink {
    MaterialList() {
        m_next = this;
        m_prev = this;
    }
    // Takes out the first entry (NULL if there is none)
    MaterialEntry* PopFront() {
        ListLink* link = m_next;
        if (link == this) {
            return 0;
        }
        MaterialEntry* entry = reinterpret_cast<MaterialEntry*>(link);
        entry->m_link.Unlink();
        return entry;
    }
};

class MaterialManager {
public:
    MaterialManager();
    ~MaterialManager();
    void Clear();
    void AddClump(RpClump* a_clump);
    // Gives an atomic a shared entry for its material: a_entry, a matching one or a new one
    MaterialEntry* AddAtomic(RpAtomic* a_atomic, MaterialEntry* a_entry);
    void RemoveAtomic(RpAtomic* a_atomic);
    void Update(float a_dt); // plays the animations on by a_dt (-1 for the frame time)
    // The name a material is filed under (its texture's)
    String GetName(RpMaterial* a_material);
    // The entry of an identical material (NULL if none)
    MaterialEntry* FindMatching(RpMaterial* a_material);
    // The entry of the animated material with a name (NULL if none)
    MaterialEntry* FindByName(const char* a_name);
    MaterialEntry* AddEntry(RpMaterial* a_material);
    void DeleteEntry(MaterialEntry* a_entry);
    void SetAnimTime(const char* a_name, float a_time);  // sets an animation's time
    float GetAnimDuration(const char* a_name);               // an animation's duration
    void SetAnimSpeed(const char* a_name, float a_speed); // sets an animation's speed

    /* 0x00 */ int m_canRenumber;  // 0 while renumbering
    /* 0x04 */ int m_deletedCount; // entries deleted since the last renumbering
    /* 0x08 */ int m_indexCount;
    /* 0x0C */ MaterialList m_entries; // similar materials next to each other
    /* 0x14 */ MaterialPointerTable m_byMaterial;
    /* 0x20 */ MaterialNameTable m_byName; // the first entry with each name
    /* 0x2C */ Array<MaterialEntry*> m_animated; // the ones whose animations play
};

// The frame time in seconds (engine/system/GameLoop.cpp)
extern float g_frameTime;
// The offset of the game's data in a clump (a RenderWare plugin offset)
extern int g_clumpDataOffset;

// The UV animations of a clump's own materials with a name (NULL for all of them). Animation events
// and scripts reach these.
void PauseUVAnim(void* a_clump, const char* a_name);                // pause
void ResumeUVAnim(void* a_clump, const char* a_name);                // resume
void PlayUVAnim(void* a_clump, const char* a_name, bool a_isLooped); // play from the start
void StopUVAnim(void* a_clump, const char* a_name);                // stop and rewind
// Sets the animations' time: the name is wrong, team colours are just one use
void SetUVAnimTime(void* a_clump, const char* a_name, float a_time);
float GetUVAnimTime(void* a_clump, const char* a_name);               // the time (-1 if none)
float GetUVAnimDuration(void* a_clump, const char* a_name);               // the duration (0 if none)
void SetUVAnimSpeed(float a_speed, void* a_clump, const char* a_name); // sets the speed

#endif
