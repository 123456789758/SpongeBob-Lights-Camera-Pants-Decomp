#ifndef GAME_LSPLAYER_H
#define GAME_LSPLAYER_H

// Loot Scootin': The player's character (type 0x82, LSPlayer.cpp): an object that poses its arms to
// hold the stack of ingots. The file name is made up (the original's isn't known). The names are
// made up; unknown things keep their address names.

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

class gmMachine;
class IThink_LSPlayer;

class LSPlayer : public GenericPlayer {
public:
    LSPlayer(const GameObjectHandle& a_handle);
    virtual ~LSPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void AddToUpdateLists();
    // Finds the arm bones
    virtual void OnPostLoaded();
    // 0x80269F94
    virtual unsigned int GetType() {
        return GOT_LS_PLAYER;
    }

    IThink_LSPlayer* GetThink() const;
    // Poses the arms
    void PoseArms();
    // Turns an arm so that its end moves a_offset along z (a_angle is set to the angle needed)
    void SpreadArm(const Array<int>* a_arm, float a_offset, float* a_angle);
    // Turns an arm about its first bone, or about a point
    void TurnArm(const Array<int>* a_arm, float a_angle);
    void TurnArmAbout(const Array<int>* a_arm, const Vector3& a_pivot, float a_angle);

    /* 0x80 */ float m_bottomIngotAngle;  // the lean of the bottom ingot
    /* 0x84 */ float m_leftArmAngle;
    /* 0x88 */ float m_rightArmAngle;
    /* 0x8C */ float m_ingotWidth;
    /* 0x90 */ bool m_areArmsPosed;       // whether the arms have been posed this frame
    /* 0x94 */ int m_leftHandBone;
    /* 0x98 */ int m_rightHandBone;
    /* 0x9C */ Array<int> m_armBones[2];  // the bones of the left and the right arm
};

// Registers the script functions (defined in IThink_LSPlayer.cpp)
void BindLSPlayerLib(gmMachine* a_machine);

#endif
