// The file name is made up (the original's isn't known).
// SBDisplayModule: makes layouts (also from layout files), shows one at a time, updates and draws it,
// and is the view it's drawn in. SBDisplayModule is real (a script comment); the other names are
// made up.
#include "game/ui/SBDisplayModule.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/PrimitivePasses.h"
#include "engine/system/GameLoop.h"
#include "gmThread.h"
#include <string.h>

// the debug level select module (nothing makes one: see ShowDebugLevelSelect)
struct DebugLevelSelectModule {
    /* 0x00 */ char unk0[0x9C];  // never used (nothing makes the module)
    /* 0x9C */ bool m_isShown;
};

// SBDisplayModuleLib.cpp
extern gmType s_displayModuleType;

// Whether messages are on
bool g_messagesOn;

// 0x801E47AC
SBDisplayModule::SBDisplayModule()
    : m_layouts(0x20), m_scriptObject(0), m_activeLayout(0), m_nextLayout(0), m_exitLayoutName("__ExitDisplay__")
{
    m_matrix.right.x = 0.0f;
    m_matrix.up.x = 0.0f;
    m_matrix.at.x = 0.0f;
    m_matrix.pos.x = 0.0f;
    m_matrix.right.y = 0.0f;
    m_matrix.up.y = 0.0f;
    m_matrix.at.y = 0.0f;
    m_matrix.pos.y = 0.0f;
    m_matrix.right.z = 0.0f;
    m_matrix.up.z = 0.0f;
    m_matrix.at.z = 0.0f;
    m_matrix.pos.z = 0.0f;
    m_matrix.flags = 0;
    m_matrix.pad1 = 0;
    m_matrix.pad2 = 0;
    m_matrix.pad3 = 0;
    m_isLoaded = false;
    m_resolution.x = 640.0f;
    m_resolution.y = 480.0f;
    m_isDebugLevelSelectShown = false;
}

// 0x801E4910
SBDisplayModule::~SBDisplayModule()
{
    for (unsigned int i = 0; i < m_destroyCallbacks.m_size; i++) {
        if (m_destroyCallbacks.m_data[i] != 0) {
            m_destroyCallbacks.m_data[i]();
        }
    }
}

// 0x801E4A28
// Once the shown layout's transition is done, goes to the next one
bool SBDisplayModule::Update(float a_dt)
{
    if (!m_isLoaded) {
        CheckLoaded();
    } else if (m_activeLayout != 0) {
        if (m_activeLayout->m_state == LAYOUT_TRANSITION_DONE) {
            m_activeLayout->EndTransition();
            if (m_nextLayout != 0) {
                m_activeLayout = m_nextLayout;
                m_nextLayout = 0;
                m_activeLayout->StartTransition(m_activeLayout->m_enterTransition);
            } else {
                Send("layoutactive");
            }
        }
        return m_activeLayout->Update(a_dt);
    }
    return true;
}

// 0x801E4B0C
bool SBDisplayModule::Draw(float a_dt)
{
    WorldPrimitivePass* renderer =
        static_cast<WorldPrimitivePass*>(GetWorldRenderer()->m_passes.m_data[PASS_FX]);
    renderer->QueueRenderState(10, 5);
    renderer->QueueRenderState(11, 6);
    renderer->QueueRenderState(12, 1);
    renderer->QueueRenderState(20, 1);
    renderer->QueueRenderState(8, 0);
    renderer->QueueRenderState(6, 1);
    if (m_activeLayout != 0) {
        return m_activeLayout->Draw(&m_matrix);
    }
    return true;
}

// 0x801E4BD0
bool SBDisplayModule::Start()
{
    return ModuleList::Start();
}

// 0x801E4BF4
bool SBDisplayModule::Stop()
{
    bool ok = true;
    for (StringKeyTableIter<DisplayLayout*> it(m_layouts); it.m_node != 0; it.Next()) {
        ok = ok && it.m_node->m_value->Release();
    }
    ok = ok && RemoveAllLayouts();
    m_isLoaded = false;
    ClearScriptObject();
    return ok && ModuleList::Stop();
}

// 0x801E4D40
bool SBDisplayModule::InitLayouts()
{
    bool ok = true;
    for (StringKeyTableIter<DisplayLayout*> it(m_layouts); it.m_node != 0; it.Next()) {
        ok = ok && it.m_node->m_value->Init();
    }
    return true;  // even if a layout failed
}

// 0x801E4E30
// Turns up over and moves the origin to the corner
void SBDisplayModule::SetMatrix(const RwMatrixTag* a_matrix)
{
    m_matrix = *a_matrix;
    Vector3 up(m_matrix.up.x, m_matrix.up.y, m_matrix.up.z);
    m_matrix.up.x = -up.x;
    m_matrix.up.y = -up.y;
    m_matrix.up.z = -up.z;
    Vector3 pos(m_matrix.pos.x, m_matrix.pos.y, m_matrix.pos.z);
    float left = -0.5f;
    float half = 0.5f;
    pos.x += m_matrix.right.x * left;
    pos.y += m_matrix.right.y * left;
    pos.z += m_matrix.right.z * left;
    pos.x += up.x * half;
    pos.y += up.y * half;
    pos.z += up.z * half;
    m_matrix.pos.x = pos.x;
    m_matrix.pos.y = pos.y;
    m_matrix.pos.z = pos.z;
}

// 0x801E4F1C
// NULL if it can't
DisplayLayout* SBDisplayModule::AddLayout(const String& a_name, const String& a_back)
{
    DisplayLayout* layout = new DisplayLayout(a_name);
    if (layout != 0 && InsertLayout(layout, a_back)) {
        return layout;
    }
    if (layout != 0) {
        delete layout;
    }
    return 0;
}

// 0x801E4FDC
bool SBDisplayModule::InsertLayout(DisplayLayout* a_layout, const String& a_back)
{
    a_layout->m_backLayoutName = a_back;
    a_layout->m_displayModule = this;
    m_layouts.Add(a_layout->m_name, a_layout);
    return true;
}

// 0x801E5034
bool SBDisplayModule::RemoveLayout(const String& a_name)
{
    DisplayLayout** entry = m_layouts.Find(a_name);
    if (entry != 0) {
        DisplayLayout* layout = *entry;
        if (layout != 0) {
            if (m_layouts.Find(layout->m_name) != 0) {
                m_layouts.Remove(layout->m_name);
            }
            DeleteLayout(layout);
            return true;
        }
        return false;
    }
    return false;
}

// 0x801E5114
bool SBDisplayModule::RemoveAllLayouts()
{
    bool ok = true;
    for (StringKeyTableIter<DisplayLayout*> it(m_layouts); it.m_node != 0; it.Next()) {
        ok = ok && TryDeleteLayout(it.m_node->m_value);
    }
    m_layouts.Clear();
    return ok;
}

// 0x801E5260
// Its Layout elements make layouts, its Texture, String and Slider elements widgets in the last one.
// Also true if the file doesn't parse.
bool SBDisplayModule::LoadXML(const char* a_file)
{
    ArchiveFile file;
    if (!file.Open(a_file, ARCHIVE_OPEN_READ)) {
        return false;
    }
    XmlDocument doc;
    if (doc.Load(&file)) {
        XmlElement* root = doc.m_root;
        if (strcmp(root->m_name.m_chars, "Hud") != 0) {
            return false;
        }
        DisplayLayout* layout = 0;
        for (XmlElement* element = root->FirstChild(); element != 0; element = element->NextSibling()) {
            if (strcmp(element->m_name.m_chars, "Layout") == 0) {
                layout = AddLayout(element->m_attributes.Get("name"), m_exitLayoutName);
                if (layout == 0) {
                    return false;
                }
            } else if (strcmp(element->m_name.m_chars, "Texture") == 0 ||
                       strcmp(element->m_name.m_chars, "String") == 0 ||
                       strcmp(element->m_name.m_chars, "Slider") == 0) {
                if (layout == 0) {
                    layout = GetLayout("Layout01");
                    if (layout == 0) {
                        layout = AddLayout("Layout01", m_exitLayoutName);
                    }
                    if (layout == 0) {
                        return false;
                    }
                    SetActiveLayout(layout->m_name);
                    layout->m_visible = false;
                }
                Widget* widget = 0;
                if (strcmp(element->m_name.m_chars, "Texture") == 0) {
                    widget = layout->AddWidget(element->m_attributes.Get("name"), WT_TEXTURE, -1);
                } else if (strcmp(element->m_name.m_chars, "String") == 0) {
                    widget = layout->AddWidget(element->m_attributes.Get("name"), WT_TEXT, -1);
                } else if (strcmp(element->m_name.m_chars, "Slider") == 0) {
                    widget = layout->AddWidget(element->m_attributes.Get("name"), WT_SLIDER, -1);
                }
                if (widget != 0) {
                    widget->m_useLayout = false;
                    widget->Load(reinterpret_cast<LayoutElement*>(element));
                } else {
                    return false;
                }
            }
        }
    }
    m_isLoaded = false;
    return true;
}

// 0x801E56BC
// NULL if there's none
DisplayLayout* SBDisplayModule::GetLayout(const String& a_name)
{
    DisplayLayout** entry = m_layouts.Find(a_name);
    return entry != 0 ? *entry : 0;
}

// 0x801E56F4
// After the shown layout's exit transition
bool SBDisplayModule::SetActiveLayout(const String& a_name)
{
    DisplayLayout** entry = m_layouts.Find(a_name);
    if (entry != 0) {
        if (m_activeLayout != 0) {
            m_nextLayout = *entry;
            m_activeLayout->StartTransition(m_activeLayout->m_exitTransition);
        } else {
            m_activeLayout = *entry;
        }
        return true;
    }
    return false;
}

// 0x801E5770
bool SBDisplayModule::MoveLayout(const String& a_name, SBDisplayModule* a_other)
{
    if (a_name.CStr() != 0 && a_other != 0) {
        DisplayLayout** entry = m_layouts.Find(a_name);
        if (entry != 0) {
            (*entry)->m_displayModule = a_other;
            a_other->InsertLayout(*entry, (*entry)->m_backLayoutName);
            m_layouts.Remove(a_name);
            return true;
        }
    }
    return false;
}

// 0x801E5810
void SBDisplayModule::SetExitLayout(const String& a_name)
{
    m_exitLayoutName = a_name;
}

// 0x801E5834
bool SBDisplayModule::CheckLoaded()
{
    for (StringKeyTableIter<DisplayLayout*> it(m_layouts); it.m_node != 0; it.Next()) {
        if (!it.m_node->m_value->m_isLoaded && !it.m_node->m_value->CheckLoaded()) {
            return false;
        }
    }
    m_isLoaded = true;
    return true;
}

// 0x801E5920
// Left over from development, it always returns false: nothing makes a "DebugLevelSelectModule",
// and the main menu script's "Levels" screen, which calls this, is never opened. The game's level
// select is "LevelSelectModule" (SBLevelSelectModule.cpp).
bool SBDisplayModule::ShowDebugLevelSelect(bool a_on)
{
    ModuleList* game = GetScreen(g_activeScreen);
    if (game != 0) {
        DebugLevelSelectModule* module =
            reinterpret_cast<DebugLevelSelectModule*>(game->GetModule("DebugLevelSelectModule"));
        if (a_on && !m_isDebugLevelSelectShown) {
            if (module != 0) {
                module->m_isShown = true;
                m_isDebugLevelSelectShown = true;
                return true;
            }
        } else if (module != 0) {
            module->m_isShown = false;
            m_isDebugLevelSelectShown = false;
            return true;
        }
    }
    return false;
}

// 0x801E59C4
gmUserObject* SBDisplayModule::GetScriptObject()
{
    if (m_scriptObject != 0) {
        return m_scriptObject;
    }
    m_scriptObject = g_scriptMachine->AllocUserObject(this, s_displayModuleType);
    return m_scriptObject;
}

// 0x801E5A14
void SBDisplayModule::ClearScriptObject()
{
    if (m_scriptObject != 0) {
        m_scriptObject->m_user = 0;
        m_scriptObject = 0;
    }
}

// 0x801E5A30
bool SBDisplayModule::IsHUD()
{
    return false;
}

// 0x801E5A38
void SBDisplayModule::SetResolution(const Vector2* a_size)
{
    m_resolution = *a_size;
}

// 0x801E5A4C
// The view's height
float SBDisplayModule::GetHeight()
{
    Vector2 size;
    GetResolution(&size);
    return size.y;
}

// StringKeyTable's code, last so the calls above aren't inlined

// 0x801E5A80
template <class Value>
StringKeyTable<Value>::StringKeyTable(unsigned int a_buckets)
{
    m_bucketCount = a_buckets;
    m_buckets = new Node*[a_buckets];
    for (int i = m_bucketCount; i-- != 0;) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x801E5AF0
template <class Value>
StringKeyTable<Value>::~StringKeyTable()
{
    Clear();
    delete[] m_buckets;
}

// 0x801E5B48
template <class Value>
Value* StringKeyTable<Value>::Find(const String& a_key)
{
    Node** link = &m_buckets[(m_bucketCount - 1) & Hash(a_key.CStr())];
    while (*link != 0) {
        int order = strcmp((*link)->m_key.CStr(), a_key.CStr());
        if (order == 0) {
            return &(*link)->m_value;
        }
        if (order > 0) {
            return 0;
        }
        link = &(*link)->m_next;
    }
    return 0;
}

// 0x801E5C00
template <class Value>
bool StringKeyTable<Value>::Remove(const String& a_key)
{
    Node** link = &m_buckets[(m_bucketCount - 1) & Hash(a_key.CStr())];
    while (*link != 0) {
        int order = strcmp((*link)->m_key.CStr(), a_key.CStr());
        if (order == 0) {
            m_count--;
            Node* node = *link;
            *link = node->m_next;
            node->~Node();
            MemFree(node);
            return true;
        }
        if (order > 0) {
            return false;
        }
        link = &(*link)->m_next;
    }
    return false;
}

// 0x801E5CF4
template <class Value>
bool StringKeyTable<Value>::Add(const String& a_key, const Value& a_value)
{
    Node** link = &m_buckets[(m_bucketCount - 1) & Hash(a_key.CStr())];
    while (*link != 0) {
        int order = strcmp(a_key.CStr(), (*link)->m_key.CStr());
        if (order == 0) {
            return false;
        }
        if (order < 0) {
            break;
        }
        link = &(*link)->m_next;
    }
    Node* node = new (MemAlloc(sizeof(Node), 0)) Node;
    node->m_key = a_key;
    node->m_value = a_value;
    node->m_next = *link;
    *link = node;
    m_count++;
    return true;
}

// 0x801E5DF8
template <class Value>
void StringKeyTable<Value>::Clear()
{
    for (int i = m_bucketCount; i-- != 0;) {
        Node* node = m_buckets[i];
        while (node != 0) {
            Node* next = node->m_next;
            node->~Node();
            MemFree(node);
            node = next;
        }
        m_buckets[i] = 0;
    }
    m_count = 0;
}
