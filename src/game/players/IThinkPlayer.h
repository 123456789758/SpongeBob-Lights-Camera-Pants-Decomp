#ifndef GAME_ITHINKPLAYER_H
#define GAME_ITHINKPLAYER_H

// The file name is made up (the original's isn't known).
// IThinkPlayer, the base of the player-like characters' behaviour parts: their animation
// controller, invincibility, toon effects, difficulty curves and the probes that look for walls.
// The names are made up; unknown things keep their address names.

#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/EngineTypes.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/objects/parts/IMove.h"
#include "engine/sound/StringArray.h"
#include "engine/memory/EngineHeap.h"
#include "engine/util/SharedString.h"
#include "game/players/IThinkPlayerProbe.h"
#include "game/system/Inventory.h"
#include <math.h>
#include <new>

class gmMachine;
class gmThread;
class Curve;
class CollisionWorld;
class ObjectData;

// The player object, as the part sees it (dead once its health is 0)
struct IThinkPlayerObject : public GameObject {
    /* 0x70 */ int m_isInvulnerable;
    /* 0x74 */ float m_health;
};

// The object type's data the part is set up from (only what's read is named)
struct IThinkPlayerData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;  // the animation set name
    /* 0x7C */ float m_highlightRange;
    /* 0x80 */ float m_interactRange;
    /* 0x84 */ int m_padIndex;
    /* 0x88 */ int m_viewIndex;
    /* 0x8C */ float m_difficulty;
    // The names of the difficulty curves
    /* 0x90 */ const char* m_curveNames[5];
    /* 0xA4 */ float m_probeRange;
    /* 0xA8 */ float m_probeRadius;
    /* 0xAC */ float m_invincibleTimeMin;
    /* 0xB0 */ float m_invincibleTimeMax;
    /* 0xB4 */ float m_blinkPeriod;
    /* 0xB8 */ const char* m_soundPrefix;
    /* 0xBC */ const char* m_textureSuffix;
    /* 0xC0 */ bool m_appendSuffixInitial;
};

// A texture alias in a list: the two names, and the neighbours
struct TextureAliasPair {
    TextureAliasPair() {}
    /* 0x00 */ String m_alias;
    /* 0x04 */ String m_texture;
    /* 0x08 */ TextureAliasPair* m_prev;
    /* 0x0C */ TextureAliasPair* m_next;
};

// The list of texture aliases
struct TextureAliasList {
    /* 0x00 */ TextureAliasPair* m_first;
    /* 0x04 */ TextureAliasPair* m_last;
};

// One of the toon effects an event can start
struct ToonEffectChoice {
    ToonEffectChoice() : m_towardCamera(0.0f), m_weight(1.0f) {}
    /* 0x00 */ String m_name;
    /* 0x04 */ String m_bone;
    /* 0x08 */ float m_towardCamera;  // how far it's moved from its bone to the camera
    /* 0x0C */ float m_weight;        // how likely it is
};

struct ToonEffectNode : public ToonEffectChoice {
    /* 0x10 */ ToonEffectNode* m_prev;
    /* 0x14 */ ToonEffectNode* m_next;
};

// A list of effects; a copy has its own nodes
struct ToonEffectList {
    ToonEffectList() { m_first = m_last = 0; }
    ~ToonEffectList() { Clear(); }
    ToonEffectList& operator=(const ToonEffectList& a_list) {
        Clear();
        for (ToonEffectNode* node = a_list.m_first; node != 0; node = GetNext(node)) {
            *Add() = *node;
        }
        return *this;
    }
    static ToonEffectNode* GetNext(ToonEffectNode* a_node) {
        if (a_node != 0) {
            a_node = a_node->m_next;
        }
        return a_node;
    }
    unsigned int GetCount() const {
        unsigned int count = 0;
        for (ToonEffectNode* node = m_first; node != 0; node = node->m_next) {
            count++;
        }
        return count;
    }
    float GetTotalWeight() const {
        float total = 0.0f;
        for (ToonEffectNode* node = m_first; node != 0; node = GetNext(node)) {
            total += node->m_weight;
        }
        return total;
    }
    void Link(ToonEffectNode* a_node) {
        if (m_last == 0) {
            m_first = m_last = a_node;
            a_node->m_prev = a_node->m_next = 0;
        } else {
            m_last->m_next = a_node;
            a_node->m_prev = m_last;
            a_node->m_next = 0;
            m_last = a_node;
        }
    }
    // Appends a new node
    ToonEffectChoice* Add() {
        ToonEffectNode* node = new (AllocObject<ToonEffectNode>()) ToonEffectNode;
        ToonEffectChoice* choice = node;
        Link(node);
        return choice;
    }
    void Add(const ToonEffectChoice& a_choice) {
        ToonEffectNode* node = new (AllocObject<ToonEffectNode>()) ToonEffectNode;
        *static_cast<ToonEffectChoice*>(node) = a_choice;
        Link(node);
    }
    void Clear() {
        ToonEffectNode* node = m_first;
        while (node != 0) {
            ToonEffectNode* next = node->m_next;
            node->~ToonEffectNode();
            MemFree(node);
            node = next;
        }
        m_first = m_last = 0;
    }
    /* 0x00 */ ToonEffectNode* m_first;
    /* 0x04 */ ToonEffectNode* m_last;
};

// The effects one event picks from
struct RandomToonEffects : public ToonEffectList {
    RandomToonEffects() : m_totalWeight(0.0f), m_isAttached(false) {}
    RandomToonEffects& operator=(const RandomToonEffects& a_list) {
        ToonEffectList::operator=(a_list);
        m_totalWeight = a_list.m_totalWeight;
        m_isAttached = a_list.m_isAttached;
        return *this;
    }
    /* 0x08 */ float m_totalWeight;
    /* 0x0C */ bool m_isAttached;
};

// An object lit up because the character is near it
struct IThinkPlayerAttached {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ unsigned int m_scan;  // the last scan that found it
    /* 0x08 */ float m_fade;         // 0 to 1
};

// The effect kept on the character
struct IThinkPlayerEffect {
    IThinkPlayerEffect() {
        m_effect = 0;
        m_isActive = false;
        unk8 = true;
        unk9 = false;
        m_bone = -1;
        m_towardCamera = 0.0f;
    }
    /* 0x00 */ GameObjectHandle m_effect;
    /* 0x04 */ int m_bone;
    /* 0x08 */ bool unk8;  // set to true, never read
    /* 0x09 */ bool unk9;  // set to false, never read
    /* 0x0A */ bool m_isActive;  // whether there is one
    /* 0x0C */ float m_towardCamera;
};

// A move of the character from one place to another
struct IThinkPlayerMove {
    IThinkPlayerMove() {
        m_from.x = m_from.y = m_from.z = 0.0f;
        m_to.x = m_to.y = m_to.z = 0.0f;
        m_time = 0.0f;
        m_duration = 1.0f;
        m_ease = 0.0f;
        m_stretch = 1.0f;
    }
    /* 0x00 */ Vector3 m_from;
    /* 0x0C */ Vector3 m_to;
    /* 0x18 */ float m_time;
    /* 0x1C */ float m_duration;
    /* 0x20 */ float m_ease;     // how much of a cosine ease there is, 0 to 1
    /* 0x24 */ float m_stretch;  // how much the object stretches halfway
};

// What it needs to steer round obstacles
struct IThinkPlayerSteer {
    IThinkPlayerSteer() {
        m_probeRange = -1.0f;
        m_probeRadius = 0.0f;
        m_hasSavedTarget = false;
        m_easeTime = -1.0f;
    }
    // The target its mover was given and whether to put it back, the probes' range and radius, the
    // target being eased to and how long the easing goes on
    /* 0x00 */ Vector3 m_savedTarget;
    /* 0x0C */ bool m_hasSavedTarget;
    /* 0x10 */ float m_probeRange;
    /* 0x14 */ float m_probeRadius;
    /* 0x18 */ Vector3 m_easedTarget;
    /* 0x24 */ float m_easeTime;
};

class IThinkPlayer : public IThink {
public:
    IThinkPlayer();
    virtual ~IThinkPlayer();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // Whether it's dead, and whether a pad steers it
    // 0x800C26D8
    virtual bool IsDead() {
        return GetPlayerObject()->m_health == 0.0f;
    }
    // 0x800C26F4
    virtual bool IsPadControlled() {
        bool controlled = false;
        if (m_padIndex >= 0 && !IsDead()) {
            controlled = true;
        }
        return controlled;
    }
    // The blend-in and blend-out times
    // 0x800C26D0
    virtual float GetBlendInTime() {
        return 0.1f;
    }
    // 0x800C26C8
    virtual float GetBlendOutTime() {
        return 0.1f;
    }
    // Its animations; sets how many
    // 0x800C26B8
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = 0;
        return 0;
    }
    // Gives the animations their names
    // 0x800C26B4
    virtual void NameAnimations() {}
    // Called with each event an animation passes
    virtual void OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event);
    // 0x800C2748
    virtual void fn_vt60() {}
    // The effect kept on the character
    virtual void AttachEffect(GameObject* a_effect, int a_bone, float a_towardCamera);
    virtual void PlaceEffect(GameObject* a_effect, int a_bone, float a_towardCamera, float a_dt);
    virtual void RemoveEffect();
    // Starts the effects events asked for and moves the kept one
    virtual void UpdateEffects(float a_dt);
    virtual void PlayRandomEffect(RandomToonEffects* a_list);
    virtual void PlayEffect(ToonEffectNode* a_choice, bool a_attach);

    IThinkPlayerObject* GetPlayerObject() const {
        return static_cast<IThinkPlayerObject*>(IComponent::m_owner);
    }

    IMoveBiPed* GetMover() const {
        return static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    }

    void SetUp(IThinkPlayerData* a_data, bool a_attach);
    // Blinks the object while invincible (only its render part unless a_wholeObject)
    void UpdateBlink(bool a_wholeObject, float a_dt);
    // Lights up what's near and picks what it can interact with
    int UpdateInteractTarget(float a_dt);
    void SetUpAnimations();
    // Raises the top speed to the animation's speed
    void UpdateTopSpeed(AnimControllerEntry* a_anim);
    // Difficulty curve a_curve's value (from -1..1 to 0..1 if a_half)
    float GetCurveValue(int a_curve, bool a_half, float a_difficulty);
    // Steers the mover round obstacles
    void SteerAroundWalls(IMoveBiPed* a_mover, bool a_avoidPlayers, float a_dt);
    // Puts back the target that steering replaced
    void RestoreTarget(IMoveBiPed* a_mover);
    // Starts one of the effects an event names
    void StartToonEffects(String a_name, int a_pos, bool a_attach);
    // Adds the character's texture aliases for a_base
    void AddTextureAliases(TextureAliasList* a_list, const String& a_base);
    bool PlayToonEffect(const char* a_name, const char* a_bone, bool a_attach, float a_towardCamera);
    // Starts, steps and finishes a move of the object between two places
    void StartMove(const Vector3* a_from, const Vector3* a_to, float a_duration, float a_stretch,
                   float a_ease);
    bool UpdateMove(float a_dt);
    void FinishMove();
    bool IsInvincibilityOver() const {
        if (unk2C + m_invincibleElapsed >= m_invincibleTime) {
            return true;
        }
        return false;
    }
    float GetInvincibleElapsed() const { return m_invincibleElapsed; }
    float GetInvincibleTimeLeft() const {
        return unk2C + m_invincibleElapsed >= m_invincibleTime ? 0.0f
            : (m_invincibleTime - unk2C) + GetInvincibleElapsed();
    }
    bool IsInvincible() const { return !IsInvincibilityOver(); }
    void SetInvincible(float a_time) {
        m_invincibleElapsed = 0.0f;
        m_invincibleTime = a_time;
    }

    /* 0x28 */ float m_invincibleElapsed;
    /* 0x2C */ float unk2C;  // only set to 0; added to m_invincibleElapsed in the invincibility test
    /* 0x30 */ float m_invincibleTime;
    /* 0x34 */ float m_invincibleTimeMin;
    /* 0x38 */ float m_invincibleTimeMax;
    /* 0x3C */ float m_blinkPeriod;
    /* 0x40 */ String m_soundPrefix;
    /* 0x44 */ Array<IThinkPlayerAttached> m_highlighted;
    // What it can interact with, the number of scans, and the ranges for lighting up and for
    // interacting
    /* 0x54 */ GameObjectHandle m_interactTarget;
    /* 0x58 */ unsigned int m_scanCount;
    /* 0x5C */ float m_highlightRange;
    /* 0x60 */ float m_interactRange;
    /* 0x64 */ bool m_canInteract;
    /* 0x68 */ AnimController m_animController;
    /* 0x140 */ const char* m_animSetName;  // the animation set name
    /* 0x144 */ float m_topSpeed;
    /* 0x148 */ int m_padIndex;
    /* 0x14C */ int m_viewIndex;
    /* 0x150 */ float m_difficulty;
    /* 0x154 */ Curve* m_curves[5];
    /* 0x168 */ float m_curveDifficulty[5];
    /* 0x17C */ float m_curveValues[5];
    /* 0x190 */ IThinkPlayerProbe m_probes[16];
    /* 0x310 */ IThinkPlayerSteer m_steer;
    /* 0x338 */ const char* m_textureSuffix;
    /* 0x33C */ bool m_appendSuffixInitial;
    /* 0x340 */ IThinkPlayerEffect m_toonEffect;
    /* 0x350 */ IThinkPlayerMove m_lerp;
    /* 0x378 */ NameHashTable<RandomToonEffects> m_toonEffectLists;
    /* 0x384 */ StringArray m_placedToonEvents;
    /* 0x394 */ String m_attachedToonEvent;
    /* 0x398 */ bool m_isReadingToonEvents;
    /* 0x399 */ bool m_isInPlayerList;
};

// Reads one effect of an event's text from a_pos on (false if it was the last or isn't one)
bool ReadToonEffectChoice(String& a_text, int* a_pos, ToonEffectChoice* a_out);
void BindPlayerLib(gmMachine* a_machine);

#endif
