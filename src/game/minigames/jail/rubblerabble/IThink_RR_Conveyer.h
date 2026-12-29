#ifndef GAME_ITHINK_RR_CONVEYER_H
#define GAME_ITHINK_RR_CONVEYER_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"

class gmMachine;
class gmThread;

// Rubble Rabble: The conveyer's think part (IThink_RR_Conveyer.cpp) and the rocks it moves. On
// screen the game calls the crusher the grinder, the pickaxe a hammer and horse apples green dust
// boulders.
// The file name is made up (the original's isn't known). The script functions' names are real; the
// other names are made up; unknown things keep their address names.

// A rock (or piece of debris) the conveyer moves
struct RR_Rock {
    RR_Rock() {
        m_size = 0.5f;
        m_velocity.x = 0.0f;
        m_velocity.y = 0.0f;
        m_velocity.z = 0.0f;
        m_object = 0;
        m_isHorseApple = false;
        m_hasLanded = false;
        m_offsetZ = 0.0f;
    }
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ Vector3 m_velocity;
    /* 0x10 */ float m_size;         // also the model's scale and half its width along the belt
    /* 0x14 */ float m_offsetZ;      // random offset across the belt
    /* 0x18 */ float m_scoreDelay;   // time left on the lower belt before it scores
    /* 0x1C */ bool m_isHorseApple;
    /* 0x1D */ bool m_hasLanded;     // resting on a belt (set each frame)
};

// The data a conveyer's think part is made from (only what's read)
struct IThink_RR_ConveyerData : public ScriptedObjectData {
    /* 0x78 */ const char* m_leftEndName;
    /* 0x7C */ const char* m_rightEndName;
    /* 0x80 */ const char* m_centerName;
    /* 0x84 */ const char* m_lowerStartName;
    /* 0x88 */ const char* m_lowerEndName;
    /* 0x8C */ float m_beltSpeed;
    /* 0x90 */ float m_lowerBeltSpeed;
    /* 0x94 */ float m_jamSize;        // rocks bigger than this jam the crusher
    /* 0x98 */ float unk98;            // only copied to unk30
    /* 0x9C */ float m_hitReach;
    /* 0xA0 */ float m_shakeX;
    /* 0xA4 */ float m_shakeY;
    /* 0xA8 */ float m_shakeZ;
    /* 0xAC */ float m_maxOffsetZ;
    /* 0xB0 */ float m_scoreDelay;
    /* 0xB4 */ float m_leverRange;     // how near the crusher the lever can be pulled
};

// The conveyer's players and settings
struct IThink_RR_ConveyerSettings {
    IThink_RR_ConveyerSettings() {
        m_playerCount = 0;
        m_players[0] = m_players[1] = 0;
        m_leftEndName = m_rightEndName = m_centerName = m_lowerStartName = m_lowerEndName = 0;
        m_speedMultiplier = m_beltSpeed = m_lowerBeltSpeed = m_jamSize = unk30 = 1.0f;
        m_hitReach = 0.1f;
        m_maxOffsetZ = 0.25f;
    }
    /* 0x00 */ int m_playerCount;
    /* 0x04 */ GameObjectHandle m_players[2];
    /* 0x0C */ const char* m_leftEndName;
    /* 0x10 */ const char* m_rightEndName;
    /* 0x14 */ const char* m_centerName;
    /* 0x18 */ const char* m_lowerStartName;
    /* 0x1C */ const char* m_lowerEndName;
    /* 0x20 */ float m_beltSpeed;
    /* 0x24 */ float m_speedMultiplier;
    /* 0x28 */ float m_lowerBeltSpeed;
    /* 0x2C */ float m_jamSize;
    /* 0x30 */ float unk30;  // loaded from the level, never read
    /* 0x34 */ float m_scoreDelay;
    /* 0x38 */ float m_leverRange;
    /* 0x3C */ float m_hitReach;
    /* 0x40 */ float m_maxOffsetZ;
    /* 0x44 */ float m_shakeX;
    /* 0x48 */ float m_shakeY;
    /* 0x4C */ float m_shakeZ;
};

// A conveyer's think part: the rocks on its belts and flying off them, and the jammed one
class IThink_RR_Conveyer : public IThink {
public:
    IThink_RR_Conveyer() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {}
    virtual ~IThink_RR_Conveyer();
    virtual void Release();
    virtual bool Activate();
    virtual void Update(float a_dt);

    void AddPlayer(GameObject* a_player);
    GameObject* GetOtherPlayer(GameObject* a_player);
    void UpdateBeltRocks(float a_dt);
    void UpdateLowerRocks(float a_dt);
    void UpdateDebris(float a_dt);
    void HitRocks(GameObject* a_player, float a_force);
    bool IsHorseAppleInReach(GameObject* a_player);
    bool CanPullLever(GameObject* a_player);
    void GetLeverPosition(GameObject* a_player, Vector3* a_position);
    void CallOnEjected();
    GameObject* FindBestRock(GameObject* a_player, GameObject* a_otherPlayer, float* a_rockSpeed, float a_sizeWeight);

    /* 0x28 */ IThink_RR_ConveyerSettings m_settings;
    // The marker objects' positions
    /* 0x78 */ float m_leftEndX;
    /* 0x7C */ float m_leftEndY;
    /* 0x80 */ float m_leftEndZ;
    /* 0x84 */ float m_rightEndX;
    /* 0x88 */ float m_rightEndY;
    /* 0x8C */ float m_rightEndZ;
    /* 0x90 */ float m_centerX;
    /* 0x94 */ float m_centerY;
    /* 0x98 */ float m_centerZ;
    /* 0x9C */ float m_lowerStartX;
    /* 0xA0 */ float m_lowerStartY;
    /* 0xA4 */ float m_lowerStartZ;
    /* 0xA8 */ float m_lowerEndX;
    /* 0xAC */ float m_lowerEndY;
    /* 0xB0 */ float m_lowerEndZ;
    /* 0xB4 */ Array<RR_Rock*> m_beltRocks;    // riding to the crusher
    /* 0xC4 */ Array<RR_Rock*> m_lowerRocks;   // through it, on the lower belt
    /* 0xD4 */ Array<RR_Rock*> m_debris;       // flying off
    /* 0xE4 */ RR_Rock* m_jammedRock;
#if FIX_BUGS
    int m_jamThreadId; // the thread running the script's OnJammed for the jammed rock
#endif
};

IThink_RR_Conveyer* CreateIThink_RR_Conveyer(GameObject* a_object, IThink_RR_ConveyerData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfRR_Conveyer_RegisterRock(gmThread* a_thread);
int gmfRR_Conveyer_UnregisterRock(gmThread* a_thread);
int gmfRR_Conveyer_ApplyImpulseToRock(gmThread* a_thread);
int gmfRR_Conveyer_GetRockVelocity(gmThread* a_thread);
int gmfRR_Conveyer_SetBeltSpeedMultiplier(gmThread* a_thread);
int gmfRR_Conveyer_AppleCloud(gmThread* a_thread);
int gmfRR_Conveyer_SetScoreDelayTimer(gmThread* a_thread);

void BindRRConveyerLib(gmMachine* a_machine);

#endif
