#ifndef GAME_FSPLAYERCONNECTION_H
#define GAME_FSPLAYERCONNECTION_H

#include "engine/objects/ScriptedObject.h"
#include "engine/sound/StringArray.h"
#include "engine/util/SharedString.h"
#include "game/system/GameObjectType.h"

// Flingin' & Swingin': The player connection object (type 0x45), which joins two players: the
// numbers that set up its swing.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

struct FSPlayerConnectionData : public ScriptedObjectData {
    /* 0x78 */ const char* m_startHoldNames;  // separated by commas
    /* 0x7C */ float unk7C;          // only copied to unk80
    /* 0x80 */ float m_respawnDrop;  // how far below its hold it respawns
    /* 0x84 */ float m_respawnHoldTime;  // how long the button is held to respawn
    /* 0x88 */ float m_gravity;  // the swing's pull (negative)
    /* 0x8C */ float m_pushPower;  // the stick pushing with the swing
    /* 0x90 */ float m_brakePower;  // the stick pushing against it
    /* 0x94 */ float m_dragDelay;  // seconds without a push before the drag
    /* 0x98 */ float m_drag;
    /* 0x9C */ float m_damping;
    /* 0xA0 */ float m_highAngle;  // past this angle the swing is damped more
    /* 0xA4 */ float m_highAngleDamping;
    /* 0xA8 */ float m_deadZoneX;
    /* 0xAC */ float m_deadZoneY;
    /* 0xB0 */ float m_holdAngle;  // a push past this angle can hold the swing still
    /* 0xB4 */ float m_maxSwingSpeed;  // limit when a hold is grabbed
    // Letting one of two holding players go, between these angles and with its stick x at most
    // m_boostStickX, sets the swing's speed from this range
    /* 0xB8 */ float m_boostStickX;
    /* 0xBC */ float m_minBoostSpeed;
    /* 0xC0 */ float m_maxBoostSpeed;
    /* 0xC4 */ float m_minBoostAngle;
    /* 0xC8 */ float m_maxBoostAngle;
    // In freefall the camera stops following after this drop, or outside these limits
    /* 0xCC */ float m_cameraMaxFall;
    /* 0xD0 */ float m_cameraMinY;
    /* 0xD4 */ float m_cameraMinX;
    /* 0xD8 */ float m_cameraMaxX;
    // How long a computer player waits before it flings the pair
    /* 0xDC */ float m_minFlingWait;
    /* 0xE0 */ float m_maxFlingWait;
    /* 0xE4 */ const char* m_cameraName;
    /* 0xE8 */ float m_grabRange;  // from a player's hand to a hold
    /* 0xEC */ float m_handHeight;  // a player's hand above its position
    /* 0xF0 */ float m_hangOffset;  // how far below the hold the swing hangs
    /* 0xF4 */ const char* m_boundsTopLeftName;  // the building the shadows fall on
    /* 0xF8 */ const char* m_boundsBottomRightName;
};

class FSPlayerConnection : public ScriptedObject {
public:
    FSPlayerConnection(const GameObjectHandle& a_handle);
    virtual ~FSPlayerConnection();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x8013A624
    virtual unsigned int GetType() { return GOT_FS_PLAYER_CONNECTION; }

    /* 0x70 */ StringArray m_startHoldNames;
    /* 0x80 */ float unk80;          // loaded from the level, never read
    /* 0x84 */ float m_respawnDrop;  // how far below its hold it respawns
    /* 0x88 */ float m_respawnHoldTime;  // how long the button is held to respawn
    /* 0x8C */ float m_gravity;  // the swing's pull (negative)
    /* 0x90 */ float m_pushPower;  // the stick pushing with the swing
    /* 0x94 */ float m_brakePower;  // the stick pushing against it
    /* 0x98 */ float m_dragDelay;  // seconds without a push before the drag
    /* 0x9C */ float m_drag;
    /* 0xA0 */ float m_damping;
    /* 0xA4 */ float m_highAngle;  // past this angle the swing is damped more
    /* 0xA8 */ float m_highAngleDamping;
    /* 0xAC */ float m_deadZoneX;
    /* 0xB0 */ float m_deadZoneY;
    /* 0xB4 */ float m_holdAngle;  // a push past this angle can hold the swing still
    /* 0xB8 */ float m_maxSwingSpeed;  // limit when a hold is grabbed
    // Letting one of two holding players go, between these angles and with its stick x at most
    // m_boostStickX, sets the swing's speed from this range
    /* 0xBC */ float m_boostStickX;
    /* 0xC0 */ float m_minBoostSpeed;
    /* 0xC4 */ float m_maxBoostSpeed;
    /* 0xC8 */ float m_minBoostAngle;
    /* 0xCC */ float m_maxBoostAngle;
    // In freefall the camera stops following after this drop, or outside these limits
    /* 0xD0 */ float m_cameraMaxFall;
    /* 0xD4 */ float m_cameraMinY;
    /* 0xD8 */ float m_cameraMinX;
    /* 0xDC */ float m_cameraMaxX;
    // How long a computer player waits before it flings the pair
    /* 0xE0 */ float m_minFlingWait;
    /* 0xE4 */ float m_maxFlingWait;
    /* 0xE8 */ String m_cameraName;
    /* 0xEC */ float m_grabRange;  // from a player's hand to a hold
    /* 0xF0 */ float m_handHeight;  // a player's hand above its position
    /* 0xF4 */ float m_hangOffset;  // how far below the hold the swing hangs
    /* 0xF8 */ String m_boundsTopLeftName;  // the building the shadows fall on
    /* 0xFC */ String m_boundsBottomRightName;
    /* 0x100 */ GameObjectHandle m_startHold;  // one of the names, picked at random
};

#endif
