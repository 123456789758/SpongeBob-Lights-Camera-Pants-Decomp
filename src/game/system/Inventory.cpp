// The file name is made up (the original's isn't known).
// A player's inventory: a table of item names with how many of each, and a count of the changes.
// The names are made up; unknown things keep their address names.
#include "game/system/Inventory.h"

// 0x800CACC4
Inventory::Inventory() : m_items(0x40) {
    m_changeCount = 0;
}

// 0x800CAD10
Inventory::~Inventory() {
}

// 0x800CAD74
void Inventory::InventoryRemoveAll() {
    m_items.Clear();
    m_changeCount++;
}

// 0x800CADB0
bool Inventory::InventoryAdd(const String& a_name) {
    InventoryItem* item = InventoryFind(a_name.m_chars);
    if (item == 0) {
        InventoryItem value;
        value.m_count = 0;
        value.m_name = a_name;
        value.m_isUsed = false;
        value.m_isDisabled = false;
        m_items.Insert(a_name, value);
        item = InventoryFind(a_name.m_chars);
    }
    item->m_count++;
    m_changeCount++;
    return true;
}

// 0x800CAE7C
bool Inventory::InventoryRemove(const char* a_name) {
    InventoryItem* item = InventoryFind(a_name);
    if (item != 0 && item->m_count > 0) {
        item->m_count--;
        m_changeCount++;
        return true;
    }
    return false;
}

// 0x800CAEDC
InventoryItem* Inventory::InventoryFind(const char* a_name) {
    InventoryItem* item = m_items.Find(String(a_name));
    if (item != 0) {
        return item;
    }
    return 0;
}
