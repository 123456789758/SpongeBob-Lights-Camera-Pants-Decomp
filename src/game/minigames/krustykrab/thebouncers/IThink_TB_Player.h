#ifndef GAME_ITHINK_TB_PLAYER_H
#define GAME_ITHINK_TB_PLAYER_H

// The Bouncers: A player's think part: stands on a square of its team's row holding a tray, hops two
// squares at a time under the packages, by pad or computer. IThink_TB_Player.cpp.
// IThink_TB_Player is real (its state table's name), as are the script parts of the gmf names; the
// other names are made up.

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/minigames/krustykrab/thebouncers/TBPlayer.h"

class gmThread;
class gmMachine;
class IThink_TB_TeamManager;

enum {
    TB_PLAYER_ANIM_IDLE,
    TB_PLAYER_ANIM_BOUNCE,
    TB_PLAYER_ANIM_FALL,
    TB_PLAYER_ANIM_COUNT
};

// What it's animating (m_action)
enum {
    TB_ACTION_NONE = -1,
    TB_ACTION_IDLE = 1,
    TB_ACTION_BOUNCE,
    TB_ACTION_FALL
};

// Which way it's hopping (m_moveDir)
enum {
    TB_MOVE_NONE = -1,
    TB_MOVE_LOWER,  // two squares down the row's numbering
    TB_MOVE_HIGHER
};

class IThink_TB_Player : public IThinkPlayer, public FSM {  // real (string)
public:
    IThink_TB_Player();
    virtual ~IThink_TB_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // 0x801DFD60
    virtual AnimControllerEntry* GetAnimations(int* a_count)
    {
        *a_count = TB_PLAYER_ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    FSM& GetMachine() { return *this; }
    TBPlayer* GetTBPlayer() const
    {
        return static_cast<TBPlayer*>(IComponent::m_owner);
    }

    // NULL if it's gone
    IThink_TB_TeamManager* GetTeamManager() const;
    void PlaceOnSquare(int a_square);
    void SetPos(const Vector3* a_pos);
    Vector3 GetPos();
    // Changes to the other starting square
    void SwapRole();
    void StartBounce();
    void StartFall();
    void CreateTray();
    // Keeps the tray on its bone
    void UpdateTray();
    void UpdatePad();
    // Calls the player's script, with a number
    void CallScript(const String& a_name, int a_value);
    // With an object and a number
    void CallScript(const String& a_name, GameObject* a_object, int a_value);
    void EnterIdle();
    void StepIdle(float a_dt);
    void EnterMove();
    void StepMove(float a_dt);

    /* 0x3B8 */ AnimControllerEntry m_anims[TB_PLAYER_ANIM_COUNT];
    /* 0x448 */ int m_action;
    /* 0x44C */ GameObjectHandle m_teamManager;
    /* 0x450 */ GameObjectHandle m_tray;
    /* 0x454 */ int m_role;  // 0 or 1: it covers the even squares or the odd ones
    /* 0x458 */ int m_moveDir;
    /* 0x45C */ int m_previousSquare;  // never read
    /* 0x460 */ int m_square;
    /* 0x464 */ int m_targetSquare;  // of a hop (-1 if none)
    /* 0x468 */ bool m_isStickReleased;  // the next hop needs a new push
    /* 0x46C */ GameObjectHandle m_watchedItem;
    /* 0x470 */ bool m_isFrozen;
    // Computer players: before reacting to a package, and after a hop
    /* 0x474 */ float m_reactionTimer;
    /* 0x478 */ float m_restTimer;
};

IThink_TB_Player* CreateIThink_TB_Player(GameObject* a_object, ObjectData* a_data);
// The render part's pre-draw callback: moves the tray along
void TB_PreDrawPlayer(IRender* a_render);
// Named after their script functions (real); the gmf prefix is made up
int gmfTB_Player_Freeze(gmThread* a_thread);
void BindTBPlayerLib(gmMachine* a_machine);

#endif
