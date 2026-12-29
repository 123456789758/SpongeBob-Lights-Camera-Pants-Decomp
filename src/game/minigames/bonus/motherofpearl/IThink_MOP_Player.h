#ifndef GAME_ITHINK_MOP_PLAYER_H
#define GAME_ITHINK_MOP_PLAYER_H

#include "engine/objects/GameObject.h"
#include "engine/util/SharedString.h"
#include "game/players/IThinkPlayer.h"

// Mother of Pearl: The player's think part (IThink_MOP_Player.cpp), which moves the player along
// the trench in its quarter of the arena and smacks the pearls back, with the 2D vector it uses and
// its script functions.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up. Unknown things keep their address names.

class MOPPlayer;
class gmMachine;
class gmThread;

// A point or direction in the arena's floor (x and z)
struct FlatVector {
    FlatVector() {}
    FlatVector(float a_value) { x = y = a_value; }
    FlatVector(float a_x, float a_y) : x(a_x), y(a_y) {}
    FlatVector& operator=(const FlatVector& a_other) {
        x = a_other.x;
        y = a_other.y;
        return *this;
    }
    FlatVector operator+(const FlatVector& a_other) const {
        return FlatVector(x + a_other.x, y + a_other.y);
    }
    FlatVector operator-(const FlatVector& a_other) const {
        return FlatVector(x - a_other.x, y - a_other.y);
    }
    FlatVector operator*(float a_scale) const { return FlatVector(x * a_scale, y * a_scale); }
    float LengthSquared() const { return x * x + y * y; }
    float Length() const { return sqrtf(LengthSquared()); }
    void Normalize() {
        float length = Length();
        if (length == 0.0f) {
            y = 0.0f;
            x = 0.0f;
        } else {
            float scale = 1.0f / length;
            x *= scale;
            y *= scale;
        }
    }
    /* 0x00 */ float x;
    /* 0x04 */ float y;
};

// Where a ray from a_start along a_direction (made a unit vector here) leaves a circle, and how far
// along that is
void MOP_IntersectCircle(float a_radius, const FlatVector* a_start, FlatVector* a_direction,
                         const FlatVector* a_centre, FlatVector* a_out, float* a_distance);

// Whether a point is within a player's reach, and the player's handle
struct MOP_Reach {
    MOP_Reach() : m_isInReach(false) {}

    /* 0x00 */ GameObjectHandle m_player;
    /* 0x04 */ bool m_isInReach;
};

class IMoveBiPed;

// What the player's think part is made from, after the base's data
struct MOP_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ float m_moveSpeed;  // with a pad
    /* 0xC8 */ float m_height;     // how far it's raised from where it starts
    /* 0xCC */ float m_collisionRectangleLength;
};

class IThink_MOP_Player : public IThinkPlayer {
public:
    // STATE_SCRIPTED: the scripts have taken it over, and it only idles
    enum { STATE_PLAYING, STATE_SCRIPTED };
    enum { ANIM_IDLE, ANIM_HIT, ANIM_STEP_LEFT, ANIM_STEP_RIGHT, ANIM_COUNT };

    IThink_MOP_Player();
    virtual ~IThink_MOP_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x802487B8
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    // 0x802487C8
    // Whether the pad steers it
    virtual bool IsPadControlled() {
        return m_state == STATE_PLAYING && m_padIndex >= 0 && !IsDead();
    }
    virtual void NameAnimations();
    virtual void OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event);

    // Sets the trench's bounds for the quarter of the arena the player is in
    void ResolveTrenchRestrictions();
    // Works out an aim at the middle of the arena; nothing uses the result
    void UpdateAim();
    void fn_80244710();
    void SetScriptedState(int a_state);
    // From its pad, or by the AI
    void UpdatePlaying(float a_dt);
    const Vector3* ClampToTrench(Vector3* a_position);
    bool IsInTrench(const Vector3* a_position);
    MOP_Reach CheckReach(const Vector3* a_position);
    void UpdateAI(float a_dt);
    // Hits back the pearls close by
    void SmackPearl();
    Vector3 GetSmackDirection(Vector3* a_pearlPosition);
    // For a smack the AI made
    void CallOnBotPearlSmack(GameObject* a_pearl);
    int GetPadIndex();  // -1 if none
    void SetCollisionRectangleLength(float a_length);
    void UpdateScripted(float a_dt);
    // Plays the step animation for a move
    void PlayStepAnim(Vector3* a_from, Vector3* a_to);
    void PlayIdleAnim();
    void CallScriptWithObject(const String& a_name, GameObject* a_object);

    /* 0x39C */ float m_moveSpeed;
    /* 0x3A0 */ float m_height;  // the height it's kept at
    // These two, the trench's bounds, m_groundHeight and m_smackStrength are the Clamu's think
    // part's
    /* 0x3A4 */ float m_smackAim;  // how far a pearl is aimed away from the player
    /* 0x3A8 */ float m_arenaRadius;
    /* 0x3AC */ float m_aiSpeed;
    // How near the middle and how far from it the trench reaches, along x and z
    /* 0x3B0 */ float m_trenchMin;
    /* 0x3B4 */ float m_trenchMax;
    // The corners at the two ends of the trench
    /* 0x3B8 */ FlatVector m_trenchFirstEnd;
    /* 0x3C0 */ FlatVector m_trenchSecondEnd;
    /* 0x3C8 */ bool m_isAtNegativeZ;
    /* 0x3C9 */ bool m_isAtPositiveX;
    /* 0x3CC */ float m_collisionRectangleLength;  // half the side of the square it reaches
    /* 0x3D0 */ float m_groundHeight;
    // From the botError curve: a random number (0 to 1) above it makes the AI go for another pearl
    /* 0x3D4 */ float m_botError;
    /* 0x3D8 */ float m_smackStrength;
    /* 0x3DC */ Vector3 m_startposLoc;
    /* 0x3E8 */ float m_trenchEdgeOffset;  // added to the trench's bounds (negative: inside them)
    /* 0x3EC */ float unk3EC;              // never used
    /* 0x3F0 */ float unk3F0;              // set to 0, never read
    /* 0x3F4 */ float unk3F4;              // set to 0, never read
    /* 0x3F8 */ float unk3F8;              // set to 0, never read
    /* 0x3FC */ GameObjectHandle m_targetPearl;  // only set with FIX_BUGS
    /* 0x400 */ float unk400;            // set to 0, never read
    /* 0x404 */ float unk404;            // set to 0, never read
    /* 0x408 */ float m_botSmackChance;  // that the AI aims a pearl it reflects
    /* 0x40C */ float unk40C;            // worked out from m_botError, never read
    /* 0x410 */ bool m_isHeightPending;  // it's raised on the first update
    /* 0x411 */ bool m_movementState;    // whether it's walking
    /* 0x414 */ float m_switchTimer;     // since the AI last went for another pearl
    /* 0x418 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x4D8 */ int m_state;
};

IThink_MOP_Player* CreateIThink_MOP_Player(MOPPlayer* a_object, MOP_PlayerData* a_data);
IThink_MOP_Player* ConstructIThink_MOP_Player(IThink_MOP_Player* a_memory);
void BindMOPPlayerLib(gmMachine* a_machine);

// Named after their script functions (real); the gmf prefix is made up
int gmfMOP_Player_SetScriptedState(gmThread* a_thread);
int gmfMOP_Player_GetPadIndex(gmThread* a_thread);
int gmfMOP_Player_SmackPearl(gmThread* a_thread);
int gmfMOP_Player_SetCollisionRectangleLength(gmThread* a_thread);
int gmfMOP_Player_GetCollisionRectangleLength(gmThread* a_thread);
int gmfMOP_Player_ResolveTrenchRestrictions(gmThread* a_thread);
int gmfMOP_Player_GetMovementState(gmThread* a_thread);
int gmfMOP_Player_SetStartposLoc(gmThread* a_thread);
int gmfMOP_Player_SetTrenchEdgeOffset(gmThread* a_thread);
int gmfMOP_Player_GetTrenchEdgeOffset(gmThread* a_thread);

#endif
