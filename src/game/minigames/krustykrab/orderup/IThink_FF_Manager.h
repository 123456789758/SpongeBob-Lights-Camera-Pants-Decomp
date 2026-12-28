#ifndef GAME_ITHINK_FF_MANAGER_H
#define GAME_ITHINK_FF_MANAGER_H

// Order Up: One team's manager: its orders and trays, the three tables, the stack of trays on the
// counter and the score (IThink_FF_Manager.cpp).
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

#include "engine/macros.h"
#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/memory/EngineHeap.h"
#include "engine/util/SharedString.h"
#include "game/minigames/krustykrab/orderup/FFCommon.h"

class gmMachine;

// A meal: how many of each food, for which table and customer
struct FF_Order {
    FF_Order() {
        m_table = 0;
        m_customer = 0;
        m_counts[FF_BURGER] = 0;
        m_counts[FF_FRIES] = 0;
        m_counts[FF_DRINK] = 0;
    }
    FF_Order(const FF_Order& a_order) {
        m_counts[FF_BURGER] = a_order.m_counts[FF_BURGER];
        m_counts[FF_FRIES] = a_order.m_counts[FF_FRIES];
        m_counts[FF_DRINK] = a_order.m_counts[FF_DRINK];
        m_table = a_order.m_table;
        m_customer = a_order.m_customer;
    }
    const int& operator[](unsigned int a_food) const { return m_counts[a_food]; }
    int GetCount(int a_food) const {
        return m_counts[a_food];
    }

    /* 0x00 */ int m_counts[FF_FOOD_COUNT];
    /* 0x0C */ int m_table;  // also the tray's colour
    /* 0x10 */ GameObjectHandle m_customer;
};

// A piece of food on a tray
struct FF_TrayItem {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ int m_kind;  // FF_Food
};

// A tray; its counts are of the food on it
class FF_Tray : public FF_Order {
public:
    FF_Tray() {
        m_counts[FF_BURGER] = 0;
        m_counts[FF_FRIES] = 0;
        m_counts[FF_DRINK] = 0;
        m_object = 0;
    }
    ~FF_Tray() {
    }
    // 0 if the tray matches the order, -1 no order, -2 other table, -3 other food
    int Compare(const FF_Order* a_order) const;
    // Destroys the tray's object and empties the list of food (doesn't free the FF_Tray)
    void Destroy();
    void AddFood(GameObject* a_food, int a_kind);
    // Takes the last food off
    GameObjectHandle RemoveFood(int* a_kind);

    /* 0x14 */ GameObjectHandle m_object;
    /* 0x18 */ Array<FF_TrayItem> m_items;
};

// A table: its customer, their order and the tray served there
struct FF_Table {
    enum State {
        FREE,
        CLAIMED,  // a customer is walking to it
        SEATED
    };

    FF_Table() {
        m_tray = 0;
        m_customer = 0;
        m_trayPlace = 0;
        m_state = FREE;
        m_order = 0;
        m_number = 0;
        m_isOrderTaken = false;
        m_isOrderAdded = false;
    }

    /* 0x00 */ FF_Tray* m_tray;
    /* 0x04 */ GameObjectHandle m_customer;
    /* 0x08 */ FF_Place* m_trayPlace;
    /* 0x0C */ int m_state;
    /* 0x10 */ FF_Order* m_order;
    /* 0x14 */ int m_number;         // 0 to 2
    /* 0x18 */ bool m_isOrderTaken;  // the waiter has been told it
    /* 0x19 */ bool m_isOrderAdded;  // it's on the list for the cook
};

// A stack of trays: the one on the counter, or what a waiter carries
struct FF_TrayStack {
    FF_TrayStack() {
        m_place = 0;
        m_spacing = 0.0f;
        m_maxShown = 0;
    }
    ~FF_TrayStack() {}
    // Destroys the trays and the place
    void DestroyAll();
    void Push(FF_Tray* a_tray);
    FF_Tray* Pop();

    /* 0x00 */ FF_Place* m_place;  // NULL for a waiter's
    /* 0x04 */ float m_spacing;    // height from one tray to the next
    /* 0x08 */ int m_maxShown;     // trays above this many are hidden
    /* 0x0C */ Array<FF_Tray*> m_trays;
};

struct FF_OrderNode {
    /* 0x00 */ FF_Order* m_order;
    /* 0x04 */ FF_OrderNode* m_prev;
    /* 0x08 */ FF_OrderNode* m_next;
};

// The orders waiting for the cook, oldest first
struct FF_OrderList {
    FF_OrderList() {
        m_last = 0;
        m_first = 0;
    }
    ~FF_OrderList() {
        FF_OrderNode* node = m_first;
        while (node != 0) {
            FF_OrderNode* next = node->m_next;
            MemFree(node);
            node = next;
        }
        m_last = 0;
        m_first = 0;
    }
    unsigned int GetCount() const {
        unsigned int count = 0;
        for (FF_OrderNode* node = m_first; node != 0; node = node->m_next) {
            count++;
        }
        return count;
    }
    void Add(FF_Order* a_order) {
        FF_OrderNode* node = (FF_OrderNode*)MemAlloc(sizeof(FF_OrderNode), 0);
        node->m_order = a_order;
        if (m_last == 0) {
            m_last = node;
            m_first = node;
            node->m_next = 0;
            node->m_prev = 0;
        } else {
            m_last->m_next = node;
            node->m_prev = m_last;
            node->m_next = 0;
            m_last = node;
        }
    }
    // Frees the node, not its order
    void RemoveFirst() {
        if (m_last == 0) {
            return;
        }
        if (m_last == m_first) {
            MemFree(m_last);
            m_first = 0;
            m_last = 0;
        } else {
            FF_OrderNode* node = m_first;
            m_first = node->m_next;
            m_first->m_prev = 0;
            MemFree(node);
        }
    }

    /* 0x00 */ FF_OrderNode* m_first;
    /* 0x04 */ FF_OrderNode* m_last;
};

// The manager's object data
struct IThink_FF_ManagerData : public ObjectData {
    /* 0x60 */ PartData* m_script;
    /* 0x64 */ const char* m_counterPointName;
    /* 0x68 */ float m_counterSpacing;
    /* 0x6C */ int m_counterMaxTrays;
    /* 0x70 */ const char* m_tablePointNames[FF_TABLE_COUNT];  // where the trays go
    /* 0x7C */ int m_maxBurgers;                               // the most of each in an order
    /* 0x80 */ int m_maxFries;
    /* 0x84 */ int m_maxDrinks;
    /* 0x88 */ int m_maxOrderSize;
    /* 0x8C */ const char* m_trayTemplateNames[FF_TABLE_COUNT];
    /* 0x98 */ float unk98;  // only copied to unk34
    /* 0x9C */ float unk9C;  // only copied to unk38
    /* 0xA0 */ float unkA0;  // degrees; only copied to unk3C
    /* 0xA4 */ int m_orderPoints;
    /* 0xA8 */ int m_counterPoints;
    /* 0xAC */ int m_servePoints;
};

class IThink_FF_Manager : public IThink {
public:
    // m_players
    enum {
        KITCHEN_HAND,
        WAITER,
        PLAYER_COUNT
    };

    IThink_FF_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_isActive = false;
        for (int i = 0; i < ARRAY_SIZE(m_tables); i++) {
            m_tables[i] = new FF_Table;
        }
        m_counter = new FF_TrayStack;
        m_score = 0;
    }
    virtual ~IThink_FF_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    void SetKitchenHand(const GameObjectHandle* a_handle);
    void SetWaiter(const GameObjectHandle* a_handle);
    String GetKitchenHandName();
    String GetWaiterName();
    // The cook puts a tray on the counter (false, and the tray is thrown away, if it's wrong)
    bool ReceiveTray(FF_Tray* a_tray);
    void RemoveFirstOrder();
    bool HasOrder();
    // Whether the waiter can deliver a_tray there, or without one take the order
    bool CanServeTable(int a_table, FF_Tray* a_tray);
    int FindTable(int a_number);
    // A random seated table whose order isn't on the list yet (-1 if none)
    int FindTableToOrder();
    // An empty tray for the first order
    FF_Tray* CreateTray();
    // The top tray of the counter's stack
    FF_Tray* TakeCounterTray();
    FF_Tray* TakeTableTray(int a_table);
    void PutTrayOnTable(FF_Tray* a_tray, int a_table);
    // A random free table, now claimed (-1 if none)
    int ClaimFreeTable();
    // Also makes up the table's order
    void SeatCustomer(int a_table, const GameObjectHandle* a_handle);
    void ClearTable(int a_table, bool a_destroyTray);
    void DropWrongTray(FF_Tray* a_tray);
    // With a_take, the customer is told the order has been taken
    FF_Order* GetOrder(int a_table, bool a_take);
    const FF_Order* PeekOrder(int a_table) { return GetOrder(a_table, false); }
    // Puts the order the waiter entered on the list
    void AddOrder(FF_Order* a_order);
    FF_Order* CopyFirstOrder();
    void RandomizeOrder(FF_Order* a_order);
    void AddScore(int a_points);

    /* 0x28 */ FF_Table* m_tables[FF_TABLE_COUNT];
    /* 0x34 */ float unk34;          // loaded from the level, never read
    /* 0x38 */ float unk38;          // loaded from the level, never read
    /* 0x3C */ float unk3C;          // radians; loaded from the level, never read
    /* 0x40 */ FF_OrderList m_orders;
    /* 0x48 */ bool m_isActive;
    /* 0x4C */ const char* m_trayTemplates[FF_TABLE_COUNT];
    /* 0x58 */ GameObjectHandle m_players[PLAYER_COUNT];
    /* 0x60 */ int m_score;
    /* 0x64 */ int m_orderPoints;    // for an order entered
    /* 0x68 */ int m_counterPoints;  // for a right tray on the counter
    /* 0x6C */ int m_servePoints;    // for a tray served
    /* 0x70 */ FF_TrayStack* m_counter;
    /* 0x74 */ int m_maxFood[FF_FOOD_COUNT];
    /* 0x80 */ int m_maxOrderSize;
};

IThink_FF_Manager* CreateIThink_FF_Manager(GameObject* a_object, IThink_FF_ManagerData* a_data);
void BindFFManagerLib(gmMachine* a_machine);

#endif
