#ifndef GAME_ITHINK_BB_PLANK_H
#define GAME_ITHINK_BB_PLANK_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/sound/SoundManager.h"
#include "engine/math/MatrixUtil.h"
#include "game/util/RenderMatrix.h"

// Blistering Barnacles: the plank: the think part that moves the plank the two players stand on,
// slides its bucket, and flies and drops the barnacles.
// The file name is made up (the original's isn't known). The BlisteringBarnacles_ names are real
// (scripts), the rest made up.

class gmMachine;

// A barnacle: on the wall, flying to the bucket, or falling
struct BB_Barnacle {
    BB_Barnacle() {
        m_object = 0;
        m_scraper = 0;
        m_velocity.x = 0.0f;
        m_velocity.y = 0.0f;
        m_velocity.z = 0.0f;
        m_time = 0.0f;
        m_angle = 0.0f;
        m_spinSpeed = 1.0f;
        m_reachScale = 1.0f;
        m_points = 1;
        m_endScale = 1.0f;
        m_isCaught = true;
    }

    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ GameObjectHandle m_scraper;  // the player who scraped it off
    /* 0x08 */ Vector3 m_velocity;
    /* 0x14 */ Vector3 m_start;             // of its flight to the bucket
    /* 0x20 */ Vector3 m_target;            // where the flight ends
    /* 0x2C */ Vector3 m_missTarget;        // the same in the plank's space, for one that misses
    /* 0x38 */ float m_time;                // since it came off
    /* 0x3C */ float m_angle;
    /* 0x40 */ float m_spinSpeed;
    /* 0x44 */ float m_reachScale;          // of the plank's barnacle radius
    /* 0x48 */ int m_points;                // what it scores
    /* 0x4C */ float m_endScale;            // its size when it lands
    /* 0x50 */ bool m_isCaught;             // whether it will land in the bucket
};

// What the plank is hung from and carries, and how far each of its ends is lowered
struct BB_PlankRig {
    BB_PlankRig() {
        m_leftPulleyName = m_rightPulleyName = m_leftTopName = m_rightTopName = m_bucketName = 0;
        m_players[0] = m_players[1] = 0;
        m_length = m_leftDrop = m_rightDrop = m_leftMaxDrop = m_rightMaxDrop = 1.0f;
        m_pullSpeed = 1.0f;
        m_dropRange = 1.0f;
        m_maxDropDifference = 100.0f;
        m_swayAmount = 0.0f;
        m_barnacleRadius = 0.1f;
        m_playerCount = 0;
    }
    // The objects' names
    /* 0x00 */ const char* m_leftPulleyName;
    /* 0x04 */ const char* m_rightPulleyName;
    /* 0x08 */ const char* m_leftTopName;
    /* 0x0C */ const char* m_rightTopName;
    /* 0x10 */ const char* m_bucketName;
    /* 0x14 */ const char* m_barnacleName;  // the barnacle that flies or falls by default
    /* 0x18 */ GameObjectHandle m_leftPulley;
    /* 0x1C */ GameObjectHandle m_rightPulley;
    /* 0x20 */ GameObjectHandle m_bucketObject;
    /* 0x24 */ GameObjectHandle m_players[2];  // the players standing on it
    // Where the pulleys, the top points and the bucket start, the top points in the world and the
    // others from the plank
    /* 0x2C */ Vector3 m_leftPulleyOffset;
    /* 0x38 */ Vector3 m_rightPulleyOffset;
    /* 0x44 */ Vector3 m_leftTop;
    /* 0x50 */ Vector3 m_rightTop;
    /* 0x5C */ Vector3 m_bucketOffset;
    /* 0x68 */ float m_length;  // between the pulleys
    // How far each end is below its top point, and the most it can be
    /* 0x6C */ float m_leftDrop;
    /* 0x70 */ float m_rightDrop;
    /* 0x74 */ float m_leftMaxDrop;
    /* 0x78 */ float m_rightMaxDrop;
    /* 0x7C */ float m_pullSpeed;
    /* 0x80 */ float m_dropRange;          // how far below its starting place an end can go
    /* 0x84 */ float m_maxDropDifference;  // between the two ends
    /* 0x88 */ float m_swayAmount;
    /* 0x8C */ float m_barnacleRadius;
    /* 0x90 */ int m_playerCount;
};

// The bucket, which slides along the plank
struct BB_Bucket {
    BB_Bucket() {
        m_speed = 0.0f;
        m_slideForce = 0.0f;
        m_friction = 0.0f;
        m_offset = 0.0f;
        m_maxOffset = 0.0f;
        m_bounce = 0.0f;
        m_turn = 0.0f;
        m_wobble = 0.0f;
        m_wobblePhase = 0.0f;
        m_spillPerSpeed = 1.0f;
        m_maxCatchSpeed = 1.0f;
        m_barnacleCount = 0;
    }
    /* 0x00 */ float m_speed;
    /* 0x04 */ float m_slideForce;     // how hard a slope pushes it
    /* 0x08 */ float m_friction;
    /* 0x0C */ float m_offset;         // along the plank, from where it starts
    /* 0x10 */ float m_maxOffset;
    /* 0x14 */ float m_bounce;         // the part of its speed it keeps at an end
    /* 0x18 */ float m_turn;           // it turns as it slides
    /* 0x1C */ float m_wobble;         // how far it rocks after hitting an end
    /* 0x20 */ float m_wobblePhase;
    /* 0x24 */ float m_spillPerSpeed;  // barnacles thrown out per unit of speed at an end
    /* 0x28 */ float m_maxCatchSpeed;  // sliding faster than this, it misses barnacles
    /* 0x2C */ int m_barnacleCount;    // in it
};

// The sounds of the pulleys and the bucket, and how hard each end is being pulled
struct BB_PlankSounds {
    BB_PlankSounds() {
        m_leftPulley = m_rightPulley = m_slide = m_leftUp = m_leftDown = m_rightUp = m_rightDown = 0;
        m_leftLevel = m_rightLevel = m_leftPull = m_rightPull = 0.0f;
        m_leftPrefix = m_rightPrefix = "";
    }
    /* 0x00 */ SoundInstance* m_leftPulley;
    /* 0x04 */ SoundInstance* m_rightPulley;
    /* 0x08 */ SoundInstance* m_slide;
    /* 0x0C */ SoundInstance* m_leftUp;
    /* 0x10 */ SoundInstance* m_leftDown;
    /* 0x14 */ SoundInstance* m_rightUp;
    /* 0x18 */ SoundInstance* m_rightDown;
    /* 0x1C */ float m_leftLevel;  // the pull, smoothed: the sounds' volume
    /* 0x20 */ float m_rightLevel;
    /* 0x24 */ float m_leftPull;   // this step's pull
    /* 0x28 */ float m_rightPull;
    // The start of the pulling player's pulley sound, "<start>pulley"
    /* 0x2C */ String m_leftPrefix;
    /* 0x30 */ String m_rightPrefix;
};

// The plank, hung from two pulleys. The players pull its ends up and down, and its bucket slides to
// the low end. Barnacles they scrape off the wall fly to the bucket.
class IThink_BB_Plank : public IThink {
public:
    // How CreateBarnacle's barnacle moves
    enum { BARNACLE_FLYING, BARNACLE_FALLING };

    IThink_BB_Plank();
    virtual ~IThink_BB_Plank();
    virtual void Release();
    // Finds the pulleys, the top points and the bucket
    virtual bool Activate();
    virtual void Update(float a_dt);

    GameObject* GetPlankObject() { return IComponent::m_owner; }
    ISound* GetSoundPart() {
        return IComponent::m_owner->GetOrCreateSound();
    }
    // Takes a player standing on it (two at most)
    void AddPlayer(GameObject* a_player);
    // The player on it that isn't a_player
    GameObject* GetOtherPlayer(GameObject* a_player);
    // Tilts it to its ends' heights, with the pulleys, the bucket and the players
    void PlaceParts();
    // Lowers (a_pull above 0) or raises an end; false if it can't go that way
    bool PullLeft(const char* a_soundPrefix, float a_pull, float a_dt);
    bool PullRight(const char* a_soundPrefix, float a_pull, float a_dt);
    // Slides the bucket down the slope and bounces it off the ends
    void UpdateBucket(float a_dt);
    // The bucket hit an end at a_speed: throws barnacles out of it
    void SpillBarnacles(float a_speed);
    // The sine of its tilt
    float GetSlope();
    // A barnacle of the template a_name at a_matrix, flying to the bucket or falling
    BB_Barnacle* CreateBarnacle(RenderMatrix* a_matrix, int a_kind, const char* a_name, GameObject* a_scraper);
    void UpdateFallingBarnacles(float a_dt);
    void UpdateFlyingBarnacles(float a_dt);
    // Sends OnScrape to the barnacles on the wall within a_radius of a_position
    void Scrape(const Vector3* a_position, GameObject* a_scraper, float a_radius, float a_scrapePower);
    // Counts the barnacles on the wall below a_low and above a_high (heights from the plank), and
    // lists those between
    void FindBarnaclesInReach(float a_low, float a_high);
    bool IsBarnacleInReach(GameObject* a_barnacle, float a_low, float a_high);
    // The pulleys' and the bucket's sounds, louder the faster they move
    void UpdateSounds();

    /* 0x28 */ BB_PlankRig m_rig;
    /* 0xC0 */ RenderMatrix m_matrix;
    /* 0x100 */ float m_swayPhase;
    /* 0x104 */ BB_Bucket m_bucket;
    /* 0x134 */ Array<BB_Barnacle*> m_flyingBarnacles;
    /* 0x144 */ Array<BB_Barnacle*> m_fallingBarnacles;
    /* 0x154 */ Array<BB_Barnacle*> m_hullBarnacles;  // those the scripts have registered
    // The bot's: the barnacles in its reach, and how many are above and below
    /* 0x164 */ Array<GameObjectHandle> m_barnaclesInReach;
    /* 0x174 */ int m_barnaclesAbove;
    /* 0x178 */ int m_barnaclesBelow;
    /* 0x17C */ BB_PlankSounds m_sounds;
};

// The plank's data in the level
struct IThink_BB_PlankData : public ScriptedObjectData {
    /* 0x78 */ const char* m_leftPulleyName;
    /* 0x7C */ const char* m_rightPulleyName;
    /* 0x80 */ const char* m_leftTopName;
    /* 0x84 */ const char* m_rightTopName;
    /* 0x88 */ const char* m_bucketName;
    /* 0x8C */ const char* m_barnacleName;
    /* 0x90 */ float m_pullSpeed;
    /* 0x94 */ float m_dropRange;
    /* 0x98 */ float m_maxDropDifference;
    /* 0x9C */ float m_swayAmount;
    /* 0xA0 */ float m_barnacleRadius;
    /* 0xA4 */ float m_slideForce;
    /* 0xA8 */ float m_friction;
    /* 0xAC */ float m_maxOffset;
    /* 0xB0 */ float m_bounce;
    /* 0xB4 */ float m_spillPerSpeed;
    /* 0xB8 */ float m_maxCatchSpeed;
};

IThink_BB_Plank* CreateIThink_BB_Plank(GameObject* a_owner, IThink_BB_PlankData* a_data);

// Registers the scripts' BlisteringBarnacles_ functions
void BindBlisteringBarnaclesLib(gmMachine* a_machine);

// The render part's pre-draw callback; does nothing
void BB_PlankPreDraw(IRender* a_part);

#endif
