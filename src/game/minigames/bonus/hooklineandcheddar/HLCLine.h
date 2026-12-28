#ifndef GAME_HLCLINE_H
#define GAME_HLCLINE_H

#include "engine/objects/ScriptedObject.h"
#include "engine/util/SharedString.h"
#include "game/system/GameObjectType.h"

// Hook, Line & Cheddar: The fishing line object (type 0x87, HLCLine.cpp) and its settings. Its
// think part is IThinkHLCLine.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

class FxP2P;

// The kinds of line (the data's m_kind)
enum HLCLineKind {
    HLC_LINE_CHEESE,  // with cheese for bait
    HLC_LINE_SAFETY,  // comes for players who are off a line
    HLC_LINE_GOLD     // rises past; its rider can't be hurt
};

// The settings are arrays, indexed by the constants above each: the game copies them as words,
// which structs of floats wouldn't be.

// The smallest and largest of a random choice, or the two ends of a scale
enum {
    HLC_RANGE_MIN,
    HLC_RANGE_MAX,
};
struct HLCLineRange {
    /* 0x00 */ float m_values[2];
};

// How a line speeds up
enum {
    HLC_SPEEDUP_ACCEL,
    HLC_SPEEDUP_MAX_SPEED,
};
struct HLCLineSpeedUp {
    /* 0x00 */ float m_values[2];
};

// How a line rises into view and stops
enum {
    HLC_RISE_ACCEL,
    HLC_RISE_MAX_SPEED,
    HLC_RISE_DRAG,
};
struct HLCLineRise {
    /* 0x00 */ float m_values[3];
};

// How a line moves while the player loads it
enum {
    HLC_LOAD_SPEED,  // at the start
    HLC_LOAD_ACCEL,
    HLC_LOAD_DRAG,
};
struct HLCLineLoadMotion {
    /* 0x00 */ float m_values[3];
};

// A value for each of the eight stick directions, clockwise from up
struct HLCLineDirs {
    /* 0x00 */ float m_values[8];
};

// How a line drops and swings back up when a player lands on it
enum {
    HLC_FALL_DROP_SPEED,
    HLC_FALL_MIN_DROP_SPEED,
    HLC_FALL_BRAKE_ACCEL,
    HLC_FALL_SWING_HEIGHT,    // from the lowest point
    HLC_FALL_SWING_ACCEL,
    HLC_FALL_TOP_DRAG,
};
struct HLCLineFall {
    /* 0x00 */ float m_values[6];
};

// How a line sways: a sine wave in x and one in y
enum {
    HLC_SWAY_SPEED_X,
    HLC_SWAY_SPEED_Y,
    HLC_SWAY_DISTANCE_X,
    HLC_SWAY_DISTANCE_Y,
};
struct HLCLineWobble {
    /* 0x00 */ float m_values[4];
};

// What the line object is made from
struct HLCLineData : public ScriptedObjectData {
    /* 0x78 */ const char* m_managerName;
    /* 0x7C */ const char* m_lineEffectName;  // the effect it's drawn with
    /* 0x80 */ int m_kind;                   // HLCLineKind
    /* 0x84 */ float unk84;                  // only copied to unk7C
    /* 0x88 */ float unk88;                  // only copied to unk80
    /* 0x8C */ HLCLineSpeedUp m_releaseMin;  // released with no charge
    /* 0x94 */ HLCLineSpeedUp m_releaseMax;  // released fully charged
    /* 0x9C */ HLCLineSpeedUp m_detachedRise;
    /* 0xA4 */ HLCLineRise m_respawnRise;
    /* 0xB0 */ HLCLineRise m_safetyRise;
    /* 0xBC */ HLCLineSpeedUp m_safetyLeave;
    /* 0xC4 */ HLCLineSpeedUp m_goldRise;
    /* 0xCC */ float m_steerAccel;
    /* 0xD0 */ float m_steerDrag;
    /* 0xD4 */ HLCLineDirs m_steerSpeeds;
    /* 0xF4 */ HLCLineDirs m_reelPitches;  // the reeling sound's
    /* 0x114 */ HLCLineFall m_gentleFall;  // the player was treading water
    /* 0x12C */ HLCLineFall m_fastFall;    // the player was falling
    /* 0x144 */ HLCLineWobble m_freeSway;
    /* 0x154 */ HLCLineWobble m_riddenSway;
    /* 0x164 */ float m_attachRadius;
    /* 0x168 */ float m_hookRadius;
    /* 0x16C */ float m_warnRadius;
    /* 0x170 */ HLCLineRange m_chargeRange;  // charge times for no launch power and full power
    /* 0x178 */ float m_hookCharge;          // the least charge time that hooks other players
    /* 0x17C */ HLCLineLoadMotion m_loadUp;
    /* 0x188 */ HLCLineLoadMotion m_loadDown;
};

// A fishing line (type 0x87)
class HLCLine : public ScriptedObject {
public:
    HLCLine(const GameObjectHandle& a_handle);
    virtual ~HLCLine();
    virtual bool Init(World* world, ObjectData* data);
    virtual void OnLoaded();
    // 0x80276988
    virtual unsigned int GetType() {
        return GOT_HLC_LINE;
    }

    /* 0x70 */ String m_managerName;
    // The effect it's drawn with (its resource index until it's loaded)
    /* 0x74 */ FxP2P* m_lineEffect;
    /* 0x78 */ int m_kind;  // HLCLineKind
    /* 0x7C */ float unk7C;                  // loaded from the level, never read
    /* 0x80 */ float unk80;                  // loaded from the level, never read
    /* 0x84 */ HLCLineSpeedUp m_releaseMin;  // released with no charge
    /* 0x8C */ HLCLineSpeedUp m_releaseMax;  // released fully charged
    /* 0x94 */ HLCLineSpeedUp m_detachedRise;
    /* 0x9C */ HLCLineRise m_respawnRise;
    /* 0xA8 */ HLCLineRise m_safetyRise;
    /* 0xB4 */ HLCLineSpeedUp m_safetyLeave;
    /* 0xBC */ HLCLineSpeedUp m_goldRise;
    /* 0xC4 */ float m_steerAccel;
    /* 0xC8 */ float m_steerDrag;
    /* 0xCC */ HLCLineDirs m_steerSpeeds;
    /* 0xEC */ HLCLineDirs m_reelPitches;  // the reeling sound's
    /* 0x10C */ HLCLineFall m_gentleFall;  // the player was treading water
    /* 0x124 */ HLCLineFall m_fastFall;    // the player was falling
    /* 0x13C */ HLCLineWobble m_freeSway;
    /* 0x14C */ HLCLineWobble m_riddenSway;
    /* 0x15C */ float m_attachRadius;  // how near a player must be to get on,
    /* 0x160 */ float m_hookRadius;    // to be hooked
    /* 0x164 */ float m_warnRadius;    // and to be warned
    /* 0x168 */ HLCLineRange m_chargeRange;  // charge times for no launch power and full power
    /* 0x170 */ float m_hookCharge;          // the least charge time that hooks other players
    /* 0x174 */ HLCLineLoadMotion m_loadUp;
    /* 0x180 */ HLCLineLoadMotion m_loadDown;
};

#endif
