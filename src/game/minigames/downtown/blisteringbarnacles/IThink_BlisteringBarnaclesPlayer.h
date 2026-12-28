#ifndef GAME_ITHINK_BLISTERINGBARNACLESPLAYER_H
#define GAME_ITHINK_BLISTERINGBARNACLESPLAYER_H

#include "game/players/IThinkPlayer.h"

// Blistering Barnacles: a player on the plank: walks along it, pulls at the pulley ropes and scrapes
// barnacles off the wall, by its pad or as a bot.
// The file name is made up (the original's isn't known). The BlisteringBarnaclesPlayer_ name is real
// (scripts), the rest made up.

class gmMachine;
class gmThread;
class Gamepad;
class IMoveBiPed;

// The game action it reads
enum { BB_ACTION_SCRAPE = 0x2F };  // A: scrapes, letting go of a rope first

// The player's data in the level
struct IThink_BlisteringBarnaclesPlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_plankName;
    /* 0xC8 */ float m_ropeReach;       // how near a pulley rope it can take hold of it
    /* 0xCC */ float m_gripMultiplier;  // the mover's
    // Where a scrape hits, from the bone, and its radius
    /* 0xD0 */ float m_scrapeOffsetX;
    /* 0xD4 */ float m_scrapeOffsetY;
    /* 0xD8 */ float m_scrapeRadius;
    /* 0xDC */ const char* m_scrapeBone;
    // The bot's: the heights above it that it can scrape between, and how far to the side it stands
    /* 0xE0 */ float m_reachBottom;
    /* 0xE4 */ float m_reachTop;
    /* 0xE8 */ float m_standOffset;
    // How far the stick must point at the rope to take hold, and away from it to let go
    /* 0xEC */ float m_grabStick;
    /* 0xF0 */ float m_letGoStick;
};

// The plank, the rope and the scrape
struct IThink_BlisteringBarnaclesPlayerSettings {
    IThink_BlisteringBarnaclesPlayerSettings();
    /* 0x00 */ const char* m_plankName;
    /* 0x04 */ GameObjectHandle m_plank;
    /* 0x08 */ float m_ropeReach;
    /* 0x0C */ float m_grabStick;
    /* 0x10 */ float m_letGoStick;
    /* 0x14 */ float m_scrapeOffsetX;
    /* 0x18 */ float m_scrapeOffsetY;
    /* 0x1C */ float m_scrapeRadius;
    /* 0x20 */ const char* m_scrapeBone;
    /* 0x24 */ float m_scrapeTimeLeft;  // of the scrape animation
    /* 0x28 */ bool m_isScrapePending;  // the scrape hasn't hit yet
};

// The bot's own state
struct IThink_BlisteringBarnaclesPlayerBot {
    IThink_BlisteringBarnaclesPlayerBot();
    /* 0x00 */ float m_reachBottom;
    /* 0x04 */ float m_reachTop;
    /* 0x08 */ float m_standOffset;
    /* 0x0C */ float m_scrapeWait;       // since its last scrape
    /* 0x10 */ float m_lean;             // where barnacles are out of reach: above if positive
    /* 0x14 */ float m_askDelay;         // until it can ask to go up or down again
    /* 0x18 */ float m_copiedPull;       // the other player's pull, as it last saw it
    /* 0x1C */ float m_reflexTime;       // since it last looked
    /* 0x20 */ float m_wavePhase;        // its pull weakens in waves
    /* 0x24 */ GameObjectHandle m_target;  // the barnacle it's after
    /* 0x28 */ bool m_copiesUp;
    /* 0x29 */ bool m_copiesDown;
};

// A player's think part
class IThink_BlisteringBarnaclesPlayer : public IThinkPlayer {
public:
    // Pulling at a rope is part of walking; scripted is set by the scripts
    enum { STATE_WALKING, STATE_SCRIPTED, STATE_SCRAPING };
    enum {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,
        ANIM_TURN,
        ANIM_JUMP,
        ANIM_PULLEY_LEFT_UP,
        ANIM_PULLEY_LEFT_DOWN,
        ANIM_PULLEY_RIGHT_UP,
        ANIM_PULLEY_RIGHT_DOWN,
        ANIM_SCRAPE,
        ANIM_COUNT
    };
    // The difficulty curves, named after the curve files (crv_0011_...)
    enum { CURVE_SCRAPE_POWER, CURVE_SCRAPE_SPEED, CURVE_PLANK_ANGLE, CURVE_HUMAN_REFLEX, CURVE_PLANK_WOBBLES };

    IThink_BlisteringBarnaclesPlayer();
    virtual ~IThink_BlisteringBarnaclesPlayer();
    virtual void Update(float a_dt);
    // Finds the plank
    virtual bool Activate();
    virtual void Release();
    // 0x800F4EA0
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    // Goes to a state, setting the mover up for it
    void SetState(int a_state);
    void UpdateWalking(float a_dt);
    void UpdateScripted(float a_dt);
    void UpdateScraping(float a_dt);
    // The bot's walking: one way if the other player on the plank has a pad, another if it's a bot
    void UpdateBot(float a_dt);
    void UpdateBotWithBot(float a_dt);
    void UpdateBotWithPlayer(float a_dt);
    // The walk animations by its speed, or the pulley ones
    void UpdateAnimations(IMove* a_mover, IAnimate* a_anim);
    // Moves it along the plank, and finds whether it's at a rope
    void UpdatePosition(float a_dt);

    void SpeedUp(IMoveBiPed* a_mover, const float& a_top, float a_dt);
    void SlowDown(IMoveBiPed* a_mover, float a_dt);
    void MoveBy(const Vector3& a_offset);
    // Stops and turns away from the player at a_otherX
    void FaceAway(GameObject* a_object, IMoveBiPed* a_mover, const Vector3& a_position,
                  float a_otherX, float a_dt, Vector3* a_direction);
    // Leans towards where more barnacles are out of reach
    void UpdateLean(int a_above, int a_below);

    /* 0x39C */ int m_state;
    /* 0x3A0 */ bool m_isAtRope;
    /* 0x3A1 */ bool m_isAtRightRope;
    /* 0x3A2 */ bool m_isPullingUp;
    /* 0x3A3 */ bool m_isPullingDown;
    /* 0x3A4 */ float m_pull;         // how hard, -1 to 1 for the bot
    /* 0x3A8 */ float m_lastPadPull;  // what a bot partner copies
    /* 0x3AC */ float m_gripMultiplier;
    /* 0x3B0 */ float m_walkSpeed;
    /* 0x3B4 */ int m_side;            // of the plank: 0 the -x half, 1 the +x half, -1 not known yet
    /* 0x3B8 */ bool m_isBlocked;      // by the other player or the end of its half
    /* 0x3B9 */ bool m_isMovingPlank;  // pulling an end up or down
    /* 0x3BC */ IThink_BlisteringBarnaclesPlayerSettings m_settings;
    /* 0x3E8 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x5C8 */ IThink_BlisteringBarnaclesPlayerBot m_bot;
    // Where it started
    /* 0x5F4 */ float m_startX;
    /* 0x5F8 */ float m_startY;
    /* 0x5FC */ float m_startZ;
};

IThink_BlisteringBarnaclesPlayer* CreateIThink_BlisteringBarnaclesPlayer(GameObject* a_owner, ObjectData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfBlisteringBarnaclesPlayer_SetScriptedState(gmThread* a_thread);
void BindBlisteringBarnaclesPlayerLib(gmMachine* a_machine);

#endif
