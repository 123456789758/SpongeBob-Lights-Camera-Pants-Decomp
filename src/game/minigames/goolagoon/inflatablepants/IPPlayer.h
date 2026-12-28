#ifndef GAME_IPPLAYER_H
#define GAME_IPPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/goolagoon/inflatablepants/IP_InflateMorph.h"
#include "engine/objects/IRender.h"
#include "game/system/GameObjectType.h"

class IThink_IP_Player;
struct AnimControllerEntry;

// Inflatable Pants: The player's character object (type 0x61, IPPlayer.cpp): its pants swell as they
// fill with air.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

// The character's settings, after the think part's data
struct IPPlayerSettings {
    /* 0x00 */ float m_boneSlideX;  // how far the two sides' bones slide apart when full
    /* 0x04 */ float m_boneSlideY;
    /* 0x08 */ float m_boneSlideZ;
    /* 0x0C */ float m_releaseEffectRunOn;  // how long the effect stays on after air stops coming out
    /* 0x10 */ float m_emptyRadius;
    /* 0x14 */ float m_fullRadius;
    /* 0x18 */ const char* m_releaseEffectName;  // the particle effect shown while air is let out
    /* 0x1C */ const char* m_leftBoneName;       // the bone each side's slide starts at
    /* 0x20 */ const char* m_rightBoneName;
};

struct IPPlayerData : public IThinkPlayerData {
    /* 0xC4 */ IPPlayerSettings m_settings;
};

class IPPlayer : public GenericPlayer {
public:
    IPPlayer(const GameObjectHandle& a_handle);
    virtual ~IPPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void AddToUpdateLists();
    virtual bool Load();
    virtual bool Unload();
    virtual void OnLoaded();
    // Finds its bones, and makes the release effect and hangs it on itself
    virtual void OnPostLoaded();
    // 0x801B9974
    virtual unsigned int GetType() {
        return GOT_IP_PLAYER;
    }

    // Once its animations have loaded, notes its bounding sphere
    void TakeBounds();
    float GetRadius() const;
    Vector3 GetCenter() const;
    IThink_IP_Player* GetThink() const;
    // How full its pants are shown (0 to 1)
    void SetFill(float a_fill);
    // Slides the two sides' bones apart and morphs the pants
    void SlideBones();
    void StepReleaseEffect(float a_dt);
    // How far it moved last step
    Vector3 GetMovement() const;
    void StopReleaseEffect();
    // Keeps the effect emitting while it's wanted and for a while after
    void UpdateReleaseEffect(float a_dt);
    // Switches the effect on and turns it to suit the way the air goes (a_direction)
    void PointReleaseEffect(const Vector3* a_direction, Vector3 a_up);

    /* 0x80 */ float m_fill;  // 0 to 1
    /* 0x84 */ bool m_areBonesSlid;
    /* 0x85 */ bool unk85;      // set to false, never read
    /* 0x88 */ float m_lastDt;  // nothing reads it
    /* 0x8C */ bool m_isReleaseEffectWanted;
    /* 0x90 */ float m_releaseEffectTime;  // left
    /* 0x94 */ GameObjectHandle m_releaseEffect;
    /* 0x98 */ int m_leftFirstBone;
    /* 0x9C */ int m_leftLastBone;
    /* 0xA0 */ int m_rightFirstBone;
    /* 0xA4 */ int m_rightLastBone;
    /* 0xA8 */ Vector3 m_gravity;  // its mover's, as loaded
    /* 0xB4 */ Vector3 m_startPos;
    /* 0xC0 */ Vector3 m_movement;  // last step's
    /* 0xCC */ Vector3 m_lastPos;
    /* 0xD8 */ bool m_hasLastPos;
    /* 0xDC */ IRenderSphere m_bounds;
    /* 0xEC */ bool m_hasBounds;
    /* 0xF0 */ IPPlayerSettings m_settings;
    /* 0x114 */ IP_InflateMorph m_morph;
};

#endif
