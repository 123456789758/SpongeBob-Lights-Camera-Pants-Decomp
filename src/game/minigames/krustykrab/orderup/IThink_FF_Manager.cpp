// Order Up: One team's manager: it makes up the customers' orders, hands the cook trays, keeps the
// three tables and the trays on the counter, and keeps the score, telling its object's script.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions; the other names are made up.
#include "game/minigames/krustykrab/orderup/IThink_FF_Manager.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/krustykrab/orderup/IThink_FF_Customer.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <new>
#include "gmArrayLib.h"

// 0x80161FC4
int FF_Tray::Compare(const FF_Order* a_order) const {
    if (a_order == 0) {
        return -1;
    }
    if (m_table != a_order->m_table) {
        return -2;
    }
    for (int i = 0; i < ARRAY_SIZE(m_counts); i++) {
        if ((*this)[i] != (*a_order)[i]) {
            return -3;
        }
    }
    return 0;
}

// 0x8016203C
void FF_Tray::Destroy() {
    GameObject* object = GetObject(m_object);
    if (object != 0) {
        object->Destroy();
    }
    m_items.Clear();
}

// 0x801620D0
// The tray object's child objects mark where food goes; without a free one the food is destroyed
void FF_Tray::AddFood(GameObject* a_food, int a_kind) {
    int count = m_items.m_size;
    if (a_food != 0) {
        GameObject* tray = GetObject(m_object);
        if (tray != 0) {
            IHierarchy* tree = tray->GetOrCreateHierarchy();
            int i = 0;
            for (IHierarchy* child = tree->GetFirstChild(); child != 0; child = child->GetNextSibling(), i++) {
                if (i == count) {
                    Matrix matrix = child->GetOwner()->m_frame->modelling;
                    tree->AddChild(a_food->GetOrCreateHierarchy(), "");
                    matrix.flags &= ~MATRIX_IDENTITY;
                    RwFrameTransform(a_food->m_frame, &matrix, 0);
                    FF_TrayItem item;
                    item.m_object = a_food->m_handle;
                    item.m_kind = a_kind;
                    m_counts[a_kind]++;
                    m_items.Add(item);
                    return;
                }
            }
        }
        a_food->Destroy();
    }
}

// 0x801622DC
GameObjectHandle FF_Tray::RemoveFood(int* a_kind) {
    FF_TrayItem item = m_items.m_data[m_items.m_size - 1];
    GameObject* food = GetObject(item.m_object);
    if (food != 0) {
        food->m_hierarchy->RemoveChild();
    }
    m_counts[item.m_kind]--;
    m_items.m_size--;
    *a_kind = item.m_kind;
    return item.m_object;
}

// 0x801623B0
void FF_TrayStack::DestroyAll() {
    for (unsigned int i = 0; i < m_trays.m_size; i++) {
        FF_Tray* tray = m_trays.m_data[i];
        tray->Destroy();
        delete tray;
    }
    m_trays.Clear();
    delete m_place;
}

static inline Vector3 GetPosition(const RenderMatrix& a_matrix) {
    return a_matrix.m_matrix.pos;
}

static inline void SetMatrixPosition(RenderMatrix& a_matrix, Vector3 a_position) {
    a_matrix.SetPosition(a_position);
}

// 0x801624C4
// Puts the tray on the stack's place, raised by the trays under it
void FF_TrayStack::Push(FF_Tray* a_tray) {
    if (a_tray != 0) {
        GameObject* object = GetObject(a_tray->m_object);
        if (object != 0) {
            int count = m_trays.m_size;
            if (count >= m_maxShown) {
                object->SetRenderEnabled(false);
            } else {
                RenderMatrix matrix(1.0f);
                if (m_place != 0) {
                    matrix = m_place->m_transform;
                }
                Vector3 position = GetPosition(matrix);
                position.y += (float)count * m_spacing;
                SetMatrixPosition(matrix, position);
                RwFrameTransform(object->m_frame, &matrix.m_matrix, 0);
            }
        }
        m_trays.Add(a_tray);
    }
}

// 0x801626C4
// Takes the top tray off (NULL if there's none)
FF_Tray* FF_TrayStack::Pop() {
    FF_Tray* tray = 0;
    int count = m_trays.m_size;
    if (count > 0) {
        count--;
        tray = m_trays.m_data[count];
        m_trays.m_size = count;
        if (tray != 0) {
            GameObject* object = GetObject(tray->m_object);
            if (object != 0) {
                object->SetRenderEnabled(true);
            }
        }
    }
    return tray;
}

// 0x8016275C
IThink_FF_Manager::~IThink_FF_Manager() {
}

// 0x80162800
IThink_FF_Manager* CreateIThink_FF_Manager(GameObject* a_object, IThink_FF_ManagerData* a_data) {
    IThink_FF_Manager* manager = (IThink_FF_Manager*)MemAlloc(sizeof(IThink_FF_Manager), 0);
    new (manager) IThink_FF_Manager;
    manager->SetOwner(a_object);
    manager->m_counter->m_place = new FF_Place(a_data->m_counterPointName);
    manager->m_counter->m_spacing = a_data->m_counterSpacing;
    manager->m_counter->m_maxShown = a_data->m_counterMaxTrays;
    for (int i = 0; i < ARRAY_SIZE(manager->m_tables); i++) {
        manager->m_tables[i]->m_trayPlace = new FF_Place(a_data->m_tablePointNames[i]);
        manager->m_trayTemplates[i] = a_data->m_trayTemplateNames[i];
    }
    manager->m_maxFood[FF_BURGER] = a_data->m_maxBurgers;
    manager->m_maxFood[FF_FRIES] = a_data->m_maxFries;
    manager->m_maxFood[FF_DRINK] = a_data->m_maxDrinks;
    manager->m_maxOrderSize = a_data->m_maxOrderSize;
    manager->unk34 = a_data->unk98;
    manager->unk38 = a_data->unk9C;
    manager->unk3C = 0.017453292f * a_data->unkA0;
    manager->m_orderPoints = a_data->m_orderPoints;
    manager->m_counterPoints = a_data->m_counterPoints;
    manager->m_servePoints = a_data->m_servePoints;
    BindFFManagerLib(g_scriptMachine);
    return manager;
}

// 0x80162ACC
void IThink_FF_Manager::Release() {
    if (m_counter != 0) {
        m_counter->DestroyAll();
        delete m_counter;
    }
    for (int i = 0; i < ARRAY_SIZE(m_tables); i++) {
        if (m_tables[i] != 0) {
            if (m_tables[i]->m_tray != 0) {
                m_tables[i]->m_tray->Destroy();
            }
            delete m_tables[i]->m_tray;
            m_tables[i]->m_tray = 0;
            delete m_tables[i]->m_trayPlace;
            delete m_tables[i]->m_order;
            m_tables[i]->m_order = 0;
            delete m_tables[i];
            m_tables[i] = 0;
        }
    }
    while (m_orders.GetCount() != 0) {
        delete m_orders.m_first->m_order;
        m_orders.RemoveFirst();
    }
    this->~IThink_FF_Manager();
    MemFree(this);
}

// 0x80162DC4
// Finds the places and numbers the tables
bool IThink_FF_Manager::Activate() {
    FF_FindPlace(m_counter->m_place);
    for (int i = 0; i < ARRAY_SIZE(m_tables); i++) {
        FF_FindPlace(m_tables[i]->m_trayPlace);
        m_tables[i]->m_number = i;
    }
    m_isActive = true;
    return true;
}

// 0x80163068
void IThink_FF_Manager::Deactivate() {
}

// 0x8016306C
void IThink_FF_Manager::Update(float a_dt) {
}

// 0x80163070
void IThink_FF_Manager::SetKitchenHand(const GameObjectHandle* a_handle) {
    GameObject* object = GetObject(*a_handle);
    if (object != 0 && object->GetType() == GOT_FF_KITCHEN_HAND) {
        m_players[KITCHEN_HAND] = *a_handle;
    }
}

// 0x80163100
void IThink_FF_Manager::SetWaiter(const GameObjectHandle* a_handle) {
    GameObject* object = GetObject(*a_handle);
    if (object != 0 && object->GetType() == GOT_FF_WAITER) {
        m_players[WAITER] = *a_handle;
    }
}

// 0x80163190
// Empty if there's none
String IThink_FF_Manager::GetKitchenHandName() {
    GameObject* object = GetObject(m_players[KITCHEN_HAND]);
    if (object != 0) {
        return object->m_name;
    }
    return String("");
}

// 0x80163200
String IThink_FF_Manager::GetWaiterName() {
    GameObject* object = GetObject(m_players[WAITER]);
    if (object != 0) {
        return object->m_name;
    }
    return String("");
}

// 0x80163270
bool IThink_FF_Manager::ReceiveTray(FF_Tray* a_tray) {
    if (a_tray != 0 && GetObject(a_tray->m_object) != 0) {
        if (a_tray->Compare(m_orders.m_first->m_order) == 0) {
            AddScore(m_counterPoints);
            m_counter->Push(a_tray);
            GameObject* owner = IComponent::m_owner;
            IScript* script = owner->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnAddTrayToStack", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)owner;
                GameObject* tray = GetObject(a_tray->m_object);
                if (tray != 0) {
                    gmCallScript::AddParamString(tray->m_name.m_chars);
                } else {
                    gmCallScript::AddParamString("");
                }
                gmCallScript::End();
            }
            RemoveFirstOrder();
            return true;
        }
        DropWrongTray(a_tray);
    }
    return false;
}

// 0x80163668
// The script is shown the next order, or told there's none left (OnSpindleEmpty)
void IThink_FF_Manager::RemoveFirstOrder() {
    if (m_orders.GetCount() != 0) {
        delete m_orders.m_first->m_order;
        m_orders.RemoveFirst();
    }
    GameObject* owner = IComponent::m_owner;
    IScript* script = owner->m_script;
    if (script != 0) {
        if (m_orders.GetCount() != 0) {
            FF_Order* order = m_orders.m_first->m_order;
            if (gmCallScript::BeginObject("OnDisplayNewOrder", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)owner;
                gmCallScript::AddParamInt(order->m_table);
                gmCallScript::AddParamInt(order->m_counts[FF_BURGER]);
                gmCallScript::AddParamInt(order->m_counts[FF_FRIES]);
                gmCallScript::AddParamInt(order->m_counts[FF_DRINK]);
                gmCallScript::End();
            }
        } else {
            if (gmCallScript::BeginObject("OnSpindleEmpty", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)owner;
                gmCallScript::End();
            }
        }
    }
}

// 0x80163C08
bool IThink_FF_Manager::HasOrder() {
    return m_orders.GetCount() != 0;
}

// 0x80163C34
// A wrong tray makes the customer shake their head
bool IThink_FF_Manager::CanServeTable(int a_table, FF_Tray* a_tray) {
    if (a_table < 0 || a_table >= FF_TABLE_COUNT) {
        return false;
    }
    if (m_tables[a_table]->m_state == FF_Table::SEATED && m_tables[a_table]->m_tray == 0) {
        if (a_tray == 0) {
            if (!m_tables[a_table]->m_isOrderAdded) {
                return true;
            }
        } else {
            if (a_tray->Compare(GetOrder(a_table, false)) == 0) {
                return true;
            }
            GameObject* object = GetObject(m_tables[a_table]->m_customer);
            if (object != 0 && object->m_think != 0) {
                static_cast<IThink_FF_Customer*>(object->m_think)->RefuseTray();
            }
        }
    }
    return false;
}

// 0x80163D98
// The index of the table with this number (0 if none)
int IThink_FF_Manager::FindTable(int a_number) {
    for (int i = 0; i < ARRAY_SIZE(m_tables); i++) {
        if (m_tables[i]->m_number == a_number) {
            return i;
        }
    }
    return 0;
}

// 0x80163DE8
int IThink_FF_Manager::FindTableToOrder() {
    int start = (int)RandRange(0.0f, (float)FF_TABLE_COUNT);
    for (int i = 0; i < ARRAY_SIZE(m_tables); i++) {
        int table = (start + i) % FF_TABLE_COUNT;
        if (m_tables[table]->m_state == FF_Table::SEATED && !m_tables[table]->m_isOrderAdded) {
            return table;
        }
    }
    return -1;
}

// 0x80163F18
// The tray's template goes by the table's colour (NULL if there's no order)
FF_Tray* IThink_FF_Manager::CreateTray() {
    if (HasOrder()) {
        FF_Order* order = m_orders.m_first->m_order;
        if (order != 0) {
            int table = order->m_table;
            GameObject* object = g_world->CreateObject(m_trayTemplates[table], 0,
                                                       IComponent::m_owner->m_zones[0]->m_data->m_name, true);
            if (object != 0) {
                FF_Tray* tray = new FF_Tray;
                tray->m_object = object->m_handle;
                tray->m_table = table;
                tray->m_customer = order->m_customer;
                return tray;
            }
        }
    }
    return 0;
}

// 0x80164054
// Also tells the script which tray is now on top (NULL if none)
FF_Tray* IThink_FF_Manager::TakeCounterTray() {
    FF_Tray* tray = m_counter->Pop();
    GameObject* owner = IComponent::m_owner;
    IScript* script = owner->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject("OnRemoveTrayFromStack", &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)owner;
        GameObject* object = GetObject(tray->m_object);
        if (object != 0) {
            gmCallScript::AddParamString(object->m_name.m_chars);
        } else {
            gmCallScript::AddParamString("");
        }
        unsigned int count = m_counter->m_trays.m_size;
        if (count != 0) {
            count--;
            GameObject* next = GetObject(m_counter->m_trays.m_data[count]->m_object);
            if (next != 0) {
                gmCallScript::AddParamString(next->m_name.m_chars);
            } else {
                gmCallScript::AddParamNull();
            }
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::End();
    }
    return tray;
}

// 0x801644F4
// NULL if there's none
FF_Tray* IThink_FF_Manager::TakeTableTray(int a_table) {
    FF_Tray* tray = 0;
    if (a_table >= 0 && a_table < FF_TABLE_COUNT) {
        if (m_tables[a_table]->m_tray != 0) {
            tray = m_tables[a_table]->m_tray;
            m_tables[a_table]->m_tray = 0;
        }
    }
    return tray;
}

// 0x80164534
// The customer starts eating; if a tray is there already, the new one is thrown away
void IThink_FF_Manager::PutTrayOnTable(FF_Tray* a_tray, int a_table) {
    if (a_table < 0 || a_table >= FF_TABLE_COUNT) {
        return;
    }
    if (a_tray == 0) {
        return;
    }
    GameObject* object = GetObject(a_tray->m_object);
    if (object == 0) {
        return;
    }
    if (m_tables[a_table]->m_tray != 0) {
        a_tray->Destroy();
        delete a_tray;
        return;
    }
    AddScore(m_servePoints);
    GameObject* customer = GetObject(m_tables[a_table]->m_customer);
    if (customer != 0 && customer->m_think != 0) {
        static_cast<IThink_FF_Customer*>(customer->m_think)->StartEating(a_tray);
    }
    m_tables[a_table]->m_tray = a_tray;
    RwMatrixTag* matrix = &m_tables[a_table]->m_trayPlace->m_transform.m_matrix;
    matrix->flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, matrix, 0);
}

// 0x801646E0
int IThink_FF_Manager::ClaimFreeTable() {
    int start = (int)RandRange(0.0f, (float)FF_TABLE_COUNT);
    for (int i = 0; i < ARRAY_SIZE(m_tables); i++) {
        int table = (start + i) % FF_TABLE_COUNT;
        if (m_tables[table]->m_state == FF_Table::FREE && m_tables[table]->m_tray == 0) {
            m_tables[table]->m_state = FF_Table::CLAIMED;
            return table;
        }
    }
    return -1;
}

// 0x80164840
void IThink_FF_Manager::SeatCustomer(int a_table, const GameObjectHandle* a_handle) {
    m_tables[a_table]->m_state = FF_Table::SEATED;
    m_tables[a_table]->m_customer = *a_handle;
    m_tables[a_table]->m_order = new FF_Order;
    m_tables[a_table]->m_order->m_table = m_tables[a_table]->m_number;
    m_tables[a_table]->m_order->m_customer = *a_handle;
    RandomizeOrder(m_tables[a_table]->m_order);
}

// Destroys the food on the tray
static inline void EmptyTray(FF_Tray* a_tray) {
    a_tray->m_counts[FF_BURGER] = 0;
    a_tray->m_counts[FF_FRIES] = 0;
    a_tray->m_counts[FF_DRINK] = 0;
    int count = a_tray->m_items.m_size;
    for (int i = 0; i < count; i++) {
        FF_TrayItem item = a_tray->m_items[i];
        GameObject* food = GetObject(item.m_object);
        if (food != 0) {
            food->m_hierarchy->RemoveChild();
            food->Destroy();
        }
    }
    a_tray->m_items.Clear();
}

// 0x80164914
// Frees the table: its order goes and its tray is emptied (and destroyed with a_destroyTray)
void IThink_FF_Manager::ClearTable(int a_table, bool a_destroyTray) {
    // a customer that never had a table passes -1
#if AVOID_UB
    if (a_table < 0 || a_table >= ARRAY_SIZE(m_tables)) {
        return;
    }
#endif
    m_tables[a_table]->m_state = FF_Table::FREE;
    m_tables[a_table]->m_customer = 0;
    delete m_tables[a_table]->m_order;
    m_tables[a_table]->m_order = 0;
    m_tables[a_table]->m_isOrderTaken = false;
    m_tables[a_table]->m_isOrderAdded = false;
    FF_Tray* tray = m_tables[a_table]->m_tray;
    if (tray != 0) {
        EmptyTray(tray);
    }
    if (a_destroyTray) {
        m_tables[a_table]->m_tray->Destroy();
        delete m_tables[a_table]->m_tray;
        m_tables[a_table]->m_tray = 0;
    }
}

// 0x80164B0C
// The tray is moved to the top of the counter's stack; the script gets rid of its object (OnDropTray)
void IThink_FF_Manager::DropWrongTray(FF_Tray* a_tray) {
    if (a_tray != 0) {
        GameObject* object = LookUpHandle(a_tray->m_object);
        if (object != 0) {
            RenderMatrix matrix;
            // without a place for the counter's trays most of the matrix is never set
#if AVOID_UB
            matrix.m_matrix = object->m_frame->modelling;
#endif
            FF_TrayStack* counter = m_counter;
            int count = counter->m_trays.m_size;
            FF_Place* place = counter->m_place;
            if (place != 0) {
                matrix = place->m_transform;
            }
            Vector3 position = GetPosition(matrix);
            position.y += (float)count * counter->m_spacing;
            SetMatrixPosition(matrix, position);
            RwFrameTransform(object->m_frame, &matrix.m_matrix, 0);
        }
        GameObject* owner = IComponent::m_owner;
        IScript* script = owner->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnDropTray", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)owner;
            if (object != 0) {
                gmCallScript::AddParamString(object->m_name.m_chars);
            } else {
                gmCallScript::AddParamString("");
            }
            gmCallScript::AddParamInt(a_tray->m_table);
            gmCallScript::AddParamInt(a_tray->m_counts[FF_BURGER]);
            gmCallScript::AddParamInt(a_tray->m_counts[FF_FRIES]);
            gmCallScript::AddParamInt(a_tray->m_counts[FF_DRINK]);
            gmCallScript::End();
        }
        a_tray->m_items.Clear();
        delete a_tray;
    }
}

// 0x80165060
FF_Order* IThink_FF_Manager::GetOrder(int a_table, bool a_take) {
    if (a_table < 0 || a_table >= FF_TABLE_COUNT) {
        return 0;
    }
    if (a_take) {
        m_tables[a_table]->m_isOrderTaken = true;
        GameObject* object = GetObject(m_tables[a_table]->m_customer);
        if (object != 0 && object->m_think != 0) {
            static_cast<IThink_FF_Customer*>(object->m_think)->TakeOrder();
        }
    }
    return m_tables[a_table]->m_order;
}

// 0x80165120
// The script is shown the order if it's the only one
void IThink_FF_Manager::AddOrder(FF_Order* a_order) {
    if (a_order != 0) {
        int table = FindTable(a_order->m_table);
        m_tables[table]->m_isOrderAdded = true;
        AddScore(m_orderPoints);
        m_orders.Add(a_order);
        if (m_orders.GetCount() == 1) {
            GameObject* owner = IComponent::m_owner;
            IScript* script = owner->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnDisplayNewOrder", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)owner;
                gmCallScript::AddParamInt(a_order->m_table);
                gmCallScript::AddParamInt(a_order->m_counts[FF_BURGER]);
                gmCallScript::AddParamInt(a_order->m_counts[FF_FRIES]);
                gmCallScript::AddParamInt(a_order->m_counts[FF_DRINK]);
                gmCallScript::End();
            }
        }
    }
}

// 0x80165520
// A new copy of the first order (NULL if there's none)
FF_Order* IThink_FF_Manager::CopyFirstOrder() {
    if (!HasOrder()) {
        return 0;
    }
    return new FF_Order(*m_orders.m_first->m_order);
}

// 0x801655BC
// For each food, up to its maximum, a coin toss adds one while the order has room; an empty order
// gets a burger
void IThink_FF_Manager::RandomizeOrder(FF_Order* a_order) {
    a_order->m_counts[FF_BURGER] = 0;
    a_order->m_counts[FF_FRIES] = 0;
    a_order->m_counts[FF_DRINK] = 0;
    for (int i = 0; i < ARRAY_SIZE(m_maxFood); i++) {
        for (int j = 0; j < m_maxFood[i]; j++) {
            if (a_order->m_counts[FF_BURGER] + a_order->m_counts[FF_FRIES] + a_order->m_counts[FF_DRINK] >=
                m_maxOrderSize) {
                break;
            }
            if (RandRange(0.0f, 1.0f) < 0.5f) {
                a_order->m_counts[i]++;
            }
        }
    }
    if (a_order->m_counts[FF_BURGER] + a_order->m_counts[FF_FRIES] + a_order->m_counts[FF_DRINK] == 0) {
        a_order->m_counts[FF_BURGER]++;
    }
}

// 0x8016570C
// The score doesn't go below 0
void IThink_FF_Manager::AddScore(int a_points) {
    if (a_points != 0) {
        m_score += a_points;
        if (m_score < 0) {
            m_score = 0;
        }
        GameObject* owner = IComponent::m_owner;
        IScript* script = owner->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnScoreUpdate", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)owner;
            gmCallScript::AddParamInt(m_score);
            gmCallScript::End();
        }
    }
}

// The think part of a script thread's object (NULL if it isn't a manager)
static inline IThink_FF_Manager* GetManager(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_FF_MANAGER) {
        return 0;
    }
    return static_cast<IThink_FF_Manager*>(object->m_think);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x8016598C
int gmfFF_GetScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_FF_Manager* manager = GetManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(manager->m_score);
    return GM_OK;
}

// 0x80165A6C
// The cook's name, then the waiter's
int gmfFF_GetPlayerNames(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_FF_Manager* manager = GetManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    gmUserArray* names = gmUserArray_Create(a_thread->GetMachine(), IThink_FF_Manager::PLAYER_COUNT);
    a_thread->PushNewUser(names, GM_ARRAY);
    {
        const String& name = manager->GetKitchenHandName();
        gmVariable value;
        value.SetString(a_thread->GetMachine()->AllocStringObject(name.m_chars));
        names->SetAt(IThink_FF_Manager::KITCHEN_HAND, value);
    }
    {
        const String& name = manager->GetWaiterName();
        gmVariable value;
        value.SetString(a_thread->GetMachine()->AllocStringObject(name.m_chars));
        names->SetAt(IThink_FF_Manager::WAITER, value);
    }
    return GM_OK;
}

// 0x80165C04
// FF_SetItemMaximum(food, count): how many of a food an order can have
int gmfFF_SetItemMaximum(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_FF_Manager* manager = GetManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(food, 0);
    GM_CHECK_INT_PARAM(count, 1);
    //! @bug: food 3 passes the check and writes past m_maxFood, into m_maxOrderSize. No script calls
    //! this function
#if AVOID_UB || FIX_BUGS
    if (food >= 0 && food < ARRAY_SIZE(manager->m_maxFood) && count >= 0)
#else
    if (food >= 0 && food < 4 && count >= 0)
#endif
    {
        manager->m_maxFood[food] = count;
    }
    return GM_OK;
}

gmFunctionEntry s_FF_ManagerLib[] = {
    {"FF_GetScore", gmfFF_GetScore},
    {"FF_GetPlayerNames", gmfFF_GetPlayerNames},
    {"FF_SetItemMaximum", gmfFF_SetItemMaximum},
};

// 0x80165D14
void BindFFManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_FF_ManagerLib, ARRAY_SIZE(s_FF_ManagerLib));
}
