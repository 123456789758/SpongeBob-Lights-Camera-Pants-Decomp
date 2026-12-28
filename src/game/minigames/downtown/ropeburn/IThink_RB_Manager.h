#ifndef GAME_ITHINK_RB_MANAGER_H
#define GAME_ITHINK_RB_MANAGER_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"

class gmMachine;

// Rope Burn: the manager: the batteries, their terminals and winches, and the players
// who carry them.
// The file name is made up (the original's isn't known). The names are made up; unknown things
// keep their address names.

// One battery
struct RB_Battery {
    // m_state
    enum {
        BATTERY_ON_BELT,
        BATTERY_CARRIED,
        BATTERY_INSTALLED  // in a terminal
    };

    RB_Battery() {
        m_object = 0;
        m_state = BATTERY_ON_BELT;
        m_holder = 0;
        m_bone = "";
        m_returnPosition = Vector3(0.0f, 0.0f, 0.0f);
        m_colour = 0;
    }

    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ int m_state;
    /* 0x08 */ GameObjectHandle m_holder;  // the player carrying it or the terminal it's in
    /* 0x0C */ String m_bone;              // the holder's bone it's on
    /* 0x10 */ Vector3 m_returnPosition;   // on the belt; not set if it starts in a terminal
    /* 0x1C */ int m_colour;               // 0 pink, 1 orange, 2 purple, 3 white
};

// What the manager is made from
struct IThink_RB_ManagerData : public ScriptedObjectData {
    // A terminal (the object OBJ_BatteryHolder<n>) and the winch it drives
    struct Terminal {
        /* 0x00 */ const char* m_winchName;
        /* 0x04 */ const char* m_terminalName;
    };

    /* 0x78 */ float m_carryHeight;
    /* 0x7C */ float m_batteryRadius;
    /* 0x80 */ float m_beltLength;
    /* 0x84 */ Terminal m_terminals[4];
    /* 0xA4 */ float m_pickUpRange;
    /* 0xA8 */ float m_terminalRange;
    /* 0xAC */ float m_safeZoneRadius;
    /* 0xB0 */ const char* m_firstSafeZoneName;
    /* 0xB4 */ const char* m_secondSafeZoneName;
};

// The names and places of the terminals, winches and safe zones, and the sizes
struct IThink_RB_ManagerPlaces {
    IThink_RB_ManagerPlaces();

    /* 0x00 */ float m_carryHeight;  // of a carried battery, above the holder's bone
    /* 0x04 */ float m_batteryRadius;
    /* 0x08 */ const char* m_terminalNames[4];
    /* 0x18 */ GameObjectHandle m_terminals[4];
    /* 0x28 */ const char* m_winchNames[4];
    /* 0x38 */ GameObjectHandle m_winches[4];
    /* 0x48 */ int m_terminalColours[4];  // the battery colour each terminal takes
    /* 0x58 */ float m_pickUpRange;     // for batteries
    /* 0x5C */ float m_terminalRange;
    /* 0x60 */ float m_safeZoneRadius;
    /* 0x64 */ const char* m_safeZoneNames[2];
    /* 0x6C */ Vector3 m_safeZones[2];  // [0] for the side at +x, [1] for the side at -x
    /* 0x84 */ float m_beltLength;      // along x, centred on the manager
};

// The manager
class IThink_RB_Manager : public IThink {
public:
    IThink_RB_Manager();
    virtual ~IThink_RB_Manager();
    // Also destroys the batteries
    virtual void Release();
    // Finds the terminals, winches and safe zones by name
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_dt);

    void AddPlayer(GameObject* a_player);
    GameObject* GetOtherPlayer(GameObject* a_player);
    void UpdateBatteries(float a_dt);
    // The nearest battery on the belt a_player could pick up, of the colour (-1 for any)
    GameObject* FindBatteryToPickUp(GameObject* a_player, int a_colour);
    // Gives a_player the battery; returns its colour, or -1 if it isn't on the belt
    int PickUpBattery(GameObject* a_player, const char* a_bone, GameObject* a_battery);
    void GiveBattery(RB_Battery* a_battery, GameObject* a_holder, const char* a_bone);
    // Puts a_player's battery into the terminal ahead or back on the belt (false if it can't);
    // a_winch gets the winch it powers
    bool PutDownBattery(GameObject* a_player, Vector3& a_position, GameObject** a_winch);
    // Keeps it on the player who carries it
    void UpdateCarriedBattery(float a_dt, RB_Battery* a_battery, GameObject* a_object);
    // Eases it into its terminal
    void UpdateInstalledBattery(float a_dt, RB_Battery* a_battery, GameObject* a_object);
    // Call a_object's script function
    void CallScript(const char* a_name, GameObject* a_object);
    void CallScriptWithTerminal(const char* a_name, GameObject* a_object, int a_terminal);
    // Keeps a_player out of the safe zone on a_position's side
    void PushOutOfSafeZone(GameObject* a_player, Vector3& a_position);
    // The two winches on a_position's side (the other side if not a_isSameSide), and their colours
    void GetSideWinches(Vector3 a_position, GameObject** a_first, GameObject** a_second,
                        bool a_isSameSide, int* a_firstColour, int* a_secondColour);
    // Where the winch's terminal is (false if it isn't one of the four winches)
    bool GetTerminalPosition(GameObject* a_winch, Vector3* a_out);
    // The nearest battery of the colour on the belt
    GameObject* FindNearestBattery(const Vector3* a_position, int a_colour);
    // A free place on the belt to put a battery back (false if none is found)
    bool FindReturnPlace(Vector3* a_out, const Vector3& a_position);

    // The battery a_player is carrying (NULL if none)
    RB_Battery* FindCarriedBattery(GameObject* a_player) {
        RB_Battery* held = 0;
        for (unsigned int i = 0; i < m_batteries.m_size; i++) {
            RB_Battery* entry = m_batteries.m_data[i];
            if (GetObject(entry->m_holder) == a_player) {
                held = entry;
                break;
            }
        }
        return held;
    }

    /* 0x28 */ IThink_RB_ManagerPlaces m_places;
    /* 0xB0 */ GameObjectHandle m_players[2];  // the winchers
    /* 0xB8 */ int m_playerCount;
    /* 0xBC */ Array<RB_Battery*> m_batteries;
};

IThink_RB_Manager* CreateIThink_RB_Manager(GameObject* a_object, IThink_RB_ManagerData* a_data);
void BindRBManagerLib(gmMachine* a_machine);

#endif
