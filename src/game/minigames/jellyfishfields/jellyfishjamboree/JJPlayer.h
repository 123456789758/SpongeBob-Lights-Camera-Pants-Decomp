#ifndef GAME_JJPLAYER_H
#define GAME_JJPLAYER_H

#include "engine/objects/GameObject.h"
#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Jellyfish Jamboree: The player's object and the functions other units work its net's pole with
// (JJPlayer.cpp). The pole can only reach further with the telescopic pole, a power-up nothing in the
// game gives.
// The file name is made up (the original's isn't known). The names are made up, except the names of
// the values read from the script (real (script)); unknown things keep their address names.

class IThink_JJ_Player;

// The player's object (GOT_JJ_PLAYER). Extending the pole moves the bones at the net's end.
class JJPlayer : public GenericPlayer {
public:
    JJPlayer(const GameObjectHandle& a_handle);
    virtual ~JJPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void AddToUpdateLists();
    virtual bool Unload();
    virtual void OnLoaded();
    virtual void OnPostLoaded();
    // 0x8017C9BC
    virtual unsigned int GetType() {
        return GOT_JJ_PLAYER;
    }

    // Sweeps the net on by a_step and stops the pole before what it would hit
    void SweepNet(float a_step);
    // Whether the net hits something on the way from a_start along a_move (made level);
    // a_fraction gets how far along
    bool CastNet(const Vector3* a_start, const Vector3* a_move, float* a_fraction);
    // Moves the bones at the end of the pole out, before the model is drawn
    void MovePoleBones();
    // How far out the bones have been moved
    float GetBoneOffset();
    float GetNetRadius() const;

    // Lengths are how much longer than its own length the pole is
    /* 0x80 */ float m_poleTarget;  // the extension it's going to
    /* 0x84 */ bool m_isPoleOut;
    /* 0x88 */ float m_boneOffset;  // the extension the bones were last moved by
    /* 0x8C */ bool m_hasBoneOffset;
    /* 0x90 */ float m_laggingLength;  // the extension so far, while on the way
    /* 0x94 */ bool m_isLagging;  // whether it's still on the way
    /* 0x95 */ char unk95[3];  // never used
    /* 0x98 */ bool m_hasMovedBones;
    /* 0x99 */ bool m_reachedTarget;
    // Bone numbers (-1 if not found)
    /* 0x9C */ int m_netPoleBone;  // the pole's head
    /* 0xA0 */ int m_netStretchBone;
    /* 0xA4 */ int m_netCentreBone;
    /* 0xA8 */ float m_poleLength;  // the pole's own length
};

// The think part of a player
IThink_JJ_Player* JJ_GetPlayerThink(GameObject* a_object);

// The player's pole: stops it where it is, reaches for something a_distance away, lets it back in,
// how far it's going, drops it at once, its most, and moves it on (slowing a_speed)
void JJ_StopPole(GameObject* a_player);
void JJ_ReachPole(GameObject* a_player, float a_distance);
void JJ_RetractPole(GameObject* a_player);
float JJ_GetPoleLength(GameObject* a_player);
void JJ_DropPole(GameObject* a_player);
float JJ_GetMaxPoleLength(const GameObject* a_player);
void JJ_ExtendPole(GameObject* a_player, float a_deltaTime, float* a_speed);

#endif
