// Rock Bottom: The manager's think part: it reads a song (its sections, the instruments with their
// notes and animations, and timed script calls) from an XML file, waits for the music and the players'
// instruments, then plays: it makes the calls and scrolls each player's notes along a stave.
// The file name is made up (the original's isn't known). The RS_ names are real (scripts), the other
// names are made up.
#include "engine/util/ObjectArray.h"
#include "game/system/SBLevel.h"
#include "game/minigames/sandstadium/rockbottom/IThink_RS_Manager.h"
#include "game/minigames/sandstadium/rockbottom/IThink_RS_Player.h"
#include "game/ui/DisplayLayout.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/ui/SBHUDisplayModule.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/Streams.h"
#include "engine/files/XmlDocument.h"
#include "engine/files/CodeModule.h"
#include "engine/sound/SoundSystem.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

static inline GameObject* GetHandleObject(GameObjectHandle a_handle)
{
    return GetObject(a_handle);
}

static inline IScript* GetScript(GameObject* a_object)
{
    return a_object->m_script;
}

// a_value, but not below a_min. Not MaxFloat: this code needs a_value by value.
static float AtLeast(float a_value, const float& a_min)
{
    if (a_value > a_min) {
        return a_value;
    }
    return a_min;
}

// 0x80195A7C
IThink_RS_Manager::~IThink_RS_Manager()
{
    if (m_musicInstance != 0) {
        m_musicInstance->SetCallback(0, 0);
        m_musicInstance->Stop(0.0f, false);
        m_musicInstance = 0;
    }
}

// 0x80195B74
IThink_RS_Manager* CreateIThink_RS_Manager(GameObject* a_object, IThink_RS_ManagerData* a_data)
{
    IThink_RS_Manager* part = (IThink_RS_Manager*)MemAlloc(sizeof(IThink_RS_Manager), 0);
    new (part) IThink_RS_Manager;
    part->SetUp(a_object, a_data);
    return part;
}

// 0x80195D04
void IThink_RS_Manager::SetUp(GameObject* a_object, IThink_RS_ManagerData* a_data)
{
    SetOwner(a_object);
    LoadSong(a_data->m_songPath);
    m_scrollSpeed = 1.0f / AtLeast(a_data->m_noteCrossTime, 1.0f);
    m_noteFadeTime = AtLeast(a_data->m_noteFadeTime, 0.0f);
    float alpha = Clamp(a_data->m_upcomingAlpha, 0.0f, 1.0f);
    m_noteColors[RS_NOTE_COMING].m_red = 1.0f;
    m_noteColors[RS_NOTE_COMING].m_green = 1.0f;
    m_noteColors[RS_NOTE_COMING].m_blue = 1.0f;
    m_noteColors[RS_NOTE_COMING].m_alpha = alpha;
    alpha = Clamp(a_data->m_missedAlpha, 0.0f, 1.0f);
    m_noteColors[RS_NOTE_MISSED].m_red = 0.906f;
    m_noteColors[RS_NOTE_MISSED].m_green = 0.067f;
    m_noteColors[RS_NOTE_MISSED].m_blue = 0.184f;
    m_noteColors[RS_NOTE_MISSED].m_alpha = alpha;
    alpha = Clamp(a_data->m_heldAlpha, 0.0f, 1.0f);
    m_noteColors[RS_NOTE_HELD].m_red = 0.078f;
    m_noteColors[RS_NOTE_HELD].m_green = 0.82f;
    m_noteColors[RS_NOTE_HELD].m_blue = 0.078f;
    m_noteColors[RS_NOTE_HELD].m_alpha = alpha;
    alpha = Clamp(a_data->m_playedAlpha, 0.0f, 1.0f);
    m_noteColors[RS_NOTE_PLAYED].m_red = 0.906f;
    m_noteColors[RS_NOTE_PLAYED].m_green = 0.067f;
    m_noteColors[RS_NOTE_PLAYED].m_blue = 0.184f;
    m_noteColors[RS_NOTE_PLAYED].m_alpha = alpha;
    if (IComponent::m_owner->m_world->m_data != 0) {
        if (a_data->m_pressAllowanceCurveName != 0) {
            m_pressAllowanceCurve = static_cast<Curve*>(FindSymbolAddress(a_data->m_pressAllowanceCurveName));
        }
        if (a_data->m_releaseAllowanceCurveName != 0) {
            m_releaseAllowanceCurve = static_cast<Curve*>(FindSymbolAddress(a_data->m_releaseAllowanceCurveName));
        }
    }
    BindRSLib(g_scriptMachine);
}

// Skips the separator at a_cursor and reads the number after it into a_number (which starts at 0)
static inline void ReadNumber(const char*& a_cursor, int& a_number)
{
    while (*++a_cursor != 0 && *a_cursor >= '0' && *a_cursor <= '9') {
        a_number = a_number * 10 + *a_cursor - '0';
    }
}

// NULL if the element hasn't got the attribute
static inline const char* GetAttribute(XmlElement* a_element, const char* a_name)
{
    return a_element->m_attributes.Get(a_name);
}

// 0x80195EE0
// The song is version 4. A note is "buttons:beat" or "buttons:beat:length" (the buttons a hex digit,
// a bit a button), an animation change "animation:beat"; beats count from their section's start
void IThink_RS_Manager::LoadSong(const char* a_path)
{
    XmlDocument doc;
    ArchiveFile file;
    if (file.Open(a_path, ARCHIVE_OPEN_READ) && doc.Load(&file)) {
        XmlElement* const root = doc.m_root;
        const char* version = root->m_attributes.Get("version");
        if (version != 0 && atoi(version) != 4) {
            return;
        }
        m_music = root->m_attributes.Get("music");
        XmlElement* sections = root->FindChild("Sections");
        XmlElement* element;
        for (element = sections->FirstChild(); element != 0; element = element->NextSibling()) {
            RS_Section& section = m_sections.AddNew();
            section.m_startTime = atof(element->m_attributes.Get("startTime"));
            section.m_endTime = atof(element->m_attributes.Get("endTime"));
            section.m_beatLength = atof(element->m_attributes.Get("beatLength"));
        }
        XmlElement* instruments = root->FindChild("Instruments");
        for (XmlElement* source = instruments->FirstChild(); source != 0; source = source->NextSibling()) {
            RS_Instrument* instrument = m_instruments.Add();
            instrument->m_sound = source->m_attributes.Get("sound");
            unsigned int added;
            unsigned int total;
            XmlElement* child;
            XmlElement* buttons = source->FindChild("Buttons");
            if (buttons != 0) {
                int level = 0;
                for (XmlElement* difficulty = buttons->FirstChild(); difficulty != 0;
                     difficulty = difficulty->NextSibling()) {
                    added = total = 0;
                    for (child = difficulty->FirstChild(); child != 0; child = child->NextSibling()) {
                        total += atoi(GetAttribute(child, "count"));
                    }
                    Array<RS_Note>& notes = instrument->m_notes[level];
                    notes.Resize(total);
                    for (child = difficulty->FirstChild(); child != 0; child = child->NextSibling()) {
                        const RS_Section& section =
                            m_sections[atoi(GetAttribute(child, "section"))];
                        float start = section.m_startTime;
                        float beat = section.m_beatLength;
                        const char* cursor = GetAttribute(child, "data");
                        if (cursor == 0) {
                            continue;
                        }
                        do {
                            unsigned int mask = *cursor - '0';
                            if (mask > 9) {
                                mask -= 7;  // 'A' to 'F'
                            }
                            cursor++;
                            int at = 0;
                            ReadNumber(cursor, at);
                            int length = 0;
                            if (*cursor == ':') {
                                ReadNumber(cursor, length);
                            }
                            if (length > 0) {
                                length--;
                            }
                            // The third button isn't used
                            if ((mask & ~(1 << RS_UNUSED_BUTTON)) != 0) {
                                notes[added].m_startTime = at * beat + start;
                                notes[added].m_length = length * beat;
                                notes[added].m_buttons = mask & ~(1 << RS_UNUSED_BUTTON);
                                notes[added].m_state = RS_NOTE_COMING;
                                notes[added].m_alpha = 1.0f;
                                added++;
                            }
                        } while (*cursor++ == ',');
                    }
                    if (added < total) {
                        notes.Resize(added);
                    }
                    level++;
                }
            }
            XmlElement* anims = source->FindChild("Anims");
            if (anims != 0) {
                added = total = 0;
                for (element = anims->FirstChild(); element != 0; element = element->NextSibling()) {
                    total += atoi(GetAttribute(element, "count"));
                }
                Array<RS_AnimChange>& changes = instrument->m_anims;
                changes.Resize(total);
                for (element = anims->FirstChild(); element != 0; element = element->NextSibling()) {
                    const RS_Section& section =
                        m_sections[atoi(GetAttribute(element, "section"))];
                    float start = section.m_startTime;
                    float beat = section.m_beatLength;
                    const char* cursor = GetAttribute(element, "data");
                    if (cursor == 0) {
                        continue;
                    }
                    do {
                        int anim = 0;
                        while (*cursor >= '0' && *cursor <= '9') {
                            anim = anim * 10 + *cursor - '0';
                            cursor++;
                        }
                        changes[added].m_anim = anim;
                        int at = 0;
                        ReadNumber(cursor, at);
                        changes[added].m_time = at * beat + start;
                        added++;
                    } while (*cursor++ == ',');
                }
            }
        }
        XmlElement* events = root->FindChild("Events");
        if (events != 0 && events->m_attributes.Get("count") != 0) {
            m_events.Resize(atoi(events->m_attributes.Get("count")));
            int count = 0;
            for (element = events->FirstChild(); element != 0; element = element->NextSibling()) {
                RS_Event& event = m_events[count++];
                event.m_time = atof(element->m_attributes.Get("time"));
                event.m_call = element->m_attributes.Get("data");
            }
        }
    }
}

// 0x801966A8
void IThink_RS_Manager::Release()
{
    this->~IThink_RS_Manager();
    MemFree(this);
}

// 0x801966EC
bool IThink_RS_Manager::Activate()
{
    return true;
}

// 0x801966F4
void IThink_RS_Manager::Deactivate()
{
}

// 0x801966F8
void IThink_RS_Manager::Update(float a_dt)
{
    switch (m_state) {
    case RS_GAME_IDLE:
        UpdateIdle(a_dt);
        break;
    case RS_GAME_STARTING:
        UpdateWaiting(a_dt);
        break;
    case RS_GAME_PLAYING:
        UpdatePlaying(a_dt);
        break;
    }
}

// 0x80196774
void IThink_RS_Manager::UpdateIdle(float a_dt)
{
    ScrollStaves(a_dt);
}

// 0x801967D0
// Starts once the music and every player's instrument are ready
void IThink_RS_Manager::UpdateWaiting(float a_dt)
{
    if (!m_isMusicReady) {
        return;
    }
    SBLevel* world = static_cast<SBLevel*>(g_world);
    int count = world->m_playerObjects.m_size;
    for (int i = 0; i < count; i++) {
        GameObject* object = GetHandleObject(world->m_playerObjects[i]);
        if (object->GetType() == GOT_RS_PLAYER && !static_cast<IThink_RS_Player*>(object->m_think)->m_isSoundReady) {
            return;
        }
    }
    StartPlaying();
}

// 0x8019689C
void IThink_RS_Manager::UpdatePlaying(float a_dt)
{
    m_songTime += a_dt;
    SBLevel* world = static_cast<SBLevel*>(g_world);
    int count = world->m_playerObjects.m_size;
    for (int i = 0; i < count; i++) {
        GameObject* object = GetHandleObject(world->m_playerObjects[i]);
        if (object->GetType() == GOT_RS_PLAYER) {
            static_cast<IThink_RS_Player*>(object->m_think)->Play();
        }
    }
    while (m_nextEvent < m_events.m_size && m_events.m_data[m_nextEvent].m_time < m_songTime) {
        IScript* script = GetScript(IComponent::m_owner);
        if (script != 0) {
            String name;
            String arg;
            name = m_events.m_data[m_nextEvent].m_call;
            int space = name.FindFirst(' ');
            if (space >= 0) {
                arg = name.Mid(space + 1);
                arg.TrimLeft();
                name.Delete(space, -1);
            }
            if (gmCallScript::BeginObject(name.CStr(), &script->m_table,
                                          script->GetUserObject(), false)) {
                gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                if (arg.Length() > 0) {
                    gmCallScript::AddParamString(arg.CStr());
                }
                gmCallScript::End();
            }
        }
        m_nextEvent++;
    }
    ScrollStaves(a_dt);
}

// Which notes a player gets, by difficulty (inlined, so these aren't in the game on their own)
static bool IsHardDifficulty(float a_difficulty)
{
    return a_difficulty > 0.8f;
}
static bool IsEasyDifficulty(float a_difficulty)
{
    return a_difficulty < 0.2f;
}

// 0x80196CC0
void IThink_RS_Manager::StartPlaying()
{
    m_state = RS_GAME_PLAYING;
    m_songTime = 0.0f;
    m_nextEvent = 0;
    m_musicInstance->Resume();
    DisplayLayout* screen = GetHUD()->m_activeLayout;
    int instrument;
    int level;
    SBLevel* world = static_cast<SBLevel*>(g_world);
    int count = world->m_playerObjects.m_size;
    for (int i = 0; i < count; i++) {
        GameObject* object = GetHandleObject(world->m_playerObjects[i]);
        if (object->GetType() != GOT_RS_PLAYER) {
            continue;
        }
        IThink_RS_Player* player = static_cast<IThink_RS_Player*>(object->m_think);
        player->StartPlaying();
        instrument = player->m_instrumentIndex;
        if (instrument >= 0 && instrument < (int)m_instruments.m_size) {
            float difficulty = player->m_difficulty;
            if (IsEasyDifficulty(difficulty)) {
                level = RS_LEVEL_EASY;
            } else if (IsHardDifficulty(difficulty)) {
                level = RS_LEVEL_HARD;
            } else {
                level = RS_LEVEL_MEDIUM;
            }
            int place = object->m_script->GetInt("m_posID", 0);
            // the player's script picks the stave: there are only 4
#if AVOID_UB
            if (place > 0 && place <= ARRAY_SIZE(m_staves))
#else
            if (place > 0)
#endif
            {
                String name;
                name.Format("Stave%d", place);
                TextureWidget* widget = static_cast<TextureWidget*>(screen->GetWidget(name));
                if (widget != 0) {
                    m_staves[place - 1].SetUp(this, widget,
                                              &m_instruments.m_data[instrument].m_notes[level], 0.0f);
                }
            }
        }
    }
}

// 0x80196E8C
void IThink_RS_Manager::End()
{
    m_state = RS_GAME_IDLE;
    SBLevel* world = static_cast<SBLevel*>(g_world);
    int count = world->m_playerObjects.m_size;
    for (int i = 0; i < count; i++) {
        GameObject* object = GetHandleObject(world->m_playerObjects[i]);
        if (object->GetType() == GOT_RS_PLAYER) {
            static_cast<IThink_RS_Player*>(object->m_think)->StopPlaying();
        }
    }
    for (int j = 0; j < ARRAY_SIZE(m_staves); j++) {
        m_staves[j].TakeDown();
    }
    IScript* script = GetScript(IComponent::m_owner);
    if (script != 0) {
        if (gmCallScript::BeginObject("OnFinish", &script->m_table, script->GetUserObject(), false)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            gmCallScript::End();
        }
    }
}

// 0x80197158
// The music's callback
static void OnMusicEvent(SoundInstance* a_sound, void* a_data, int a_event)
{
    IThink_RS_Manager* manager = static_cast<IThink_RS_Manager*>(a_data);
    if (a_event == SOUND_STARTED) {
        manager->m_isMusicReady = true;
    } else if (a_event == SOUND_STOPPED) {
        manager->m_isMusicReady = false;
        manager->m_musicInstance = 0;
        manager->End();
    }
}

// 0x801971A4
RS_Stave::RS_Stave()
{
    m_stage = 0;
    m_widget = 0;
    m_notes = 0;
    for (int i = 0; i < ARRAY_SIZE(m_headSprites); i++) {
        m_headSprites[i] = 0;
        m_tailSprites[i] = 0;
    }
    for (int j = 0; j < ARRAY_SIZE(m_buttons); j++) {
        m_buttons[j] = 0;
        m_heads[j] = 0;
        m_tails[j] = 0;
    }
    // only SetUp sets these
#if AVOID_UB
    m_time = 0.0f;
    m_firstNote = 0;
#endif
}

// 0x80197280
RS_Stave::~RS_Stave()
{
}

static inline DisplayLayout* GetLayoutOf(Widget* a_widget)
{
    return a_widget->m_layout;
}

// Makes a sprite and puts it on the screen at a_index
static inline TextureWidget* AddSprite(DisplayLayout* a_screen, const String& a_name, int a_index)
{
    TextureWidget* sprite = new TextureWidget(a_name);
    a_screen->InsertWidget(sprite, a_index);
    sprite->Init();
    return sprite;
}

// 0x801972E4
// Finds the stave's button widgets and makes the note sprites
void RS_Stave::SetUp(IThink_RS_Manager* a_stage, TextureWidget* a_widget, Array<RS_Note>* a_notes,
                     float a_time)
{
    m_stage = a_stage;
    m_time = a_time;
    m_widget = a_widget;
    if (m_widget == 0) {
        return;
    }
    // Left staves' notes come from the left of their buttons, right staves' from the right
    m_direction = m_widget->m_x < 0.5f ? -1.0f : 1.0f;
    m_notes = a_notes;
    m_firstNote = 0;
    String name;
    const char* base = a_widget->m_name.CStr();
    for (int i = 0; i < ARRAY_SIZE(m_buttons); i++) {
        unk18[i] = false;
        name.Format("%sb%d", base, i + 1);
        Widget* button = m_widget->GetChildByName(name);
        if (button != 0 && button->GetType() == WT_TEXTURE) {
            m_buttons[i] = static_cast<TextureWidget*>(button);
            m_buttonTextures[i] = m_buttons[i]->m_textureName;
            name.Format("%shead%d", base, i + 1);
            Widget* head = m_buttons[i]->GetChildByName(name);
            if (head != 0 && head->GetType() == WT_TEXTURE) {
                m_heads[i] = static_cast<TextureWidget*>(head);
            } else {
                m_heads[i] = 0;
            }
            name.Format("%stail%d", base, i + 1);
            Widget* tail = m_buttons[i]->GetChildByName(name);
            if (tail != 0 && tail->GetType() == WT_TEXTURE) {
                m_tails[i] = static_cast<TextureWidget*>(tail);
            } else {
                m_tails[i] = 0;
            }
        } else {
            m_buttons[i] = 0;
            m_heads[i] = 0;
            m_tails[i] = 0;
        }
    }
    DisplayLayout* screen = GetLayoutOf(m_widget);
    unsigned int index = screen->m_widgets.Find(m_widget);
    for (int i = 0; i < ARRAY_SIZE(m_tailSprites); i++) {
        TextureWidget* sprite = AddSprite(screen, String("tail"), ++index);
        m_widget->AttachChild(sprite);
        m_tailSprites[i] = sprite;
        sprite->SetAlpha(0.5f, 0.0f);
        sprite->SetVisible(false);
        sprite->m_useLayout = false;
        sprite->m_justify = m_direction < 0.0f ? JT_MIDDLE_RIGHT : JT_MIDDLE_LEFT;
        sprite->SetPosRelativeToParent(true, false);
        sprite->m_addressMode = AM_CLAMP;
    }
    for (int i = 0; i < ARRAY_SIZE(m_headSprites); i++) {
        TextureWidget* sprite = AddSprite(screen, String("head"), ++index);
        m_headSprites[i] = sprite;
        sprite->SetVisible(false);
        sprite->m_useLayout = false;
        sprite->m_justify = JT_MIDDLE_CENTER;
        sprite->SetPosRelativeToParent(true, false);
        sprite->m_addressMode = AM_CLAMP;
    }
    Scroll(0.0f);
}

// 0x801976FC
void RS_Stave::TakeDown()
{
    if (m_widget == 0) {
        return;
    }
    for (int j = 0; j < ARRAY_SIZE(m_buttons); j++) {
        m_buttons[j] = 0;
        m_heads[j] = 0;
        m_tails[j] = 0;
    }
    DisplayLayout* screen = GetLayoutOf(m_widget);
    for (int i = 0; i < ARRAY_SIZE(m_headSprites); i++) {
        screen->RemoveWidget(m_headSprites[i]);
        screen->RemoveWidget(m_tailSprites[i]);
    }
    m_widget = 0;
}

// Sets a color's bytes from parts from 0 to 1
static inline void SetColorParts(WidgetColor& a_color, float a_red, float a_green, float a_blue, float a_alpha)
{
    a_color.m_red = 255.0f * a_red;
    a_color.m_green = 255.0f * a_green;
    a_color.m_blue = 255.0f * a_blue;
    a_color.m_alpha = 255.0f * a_alpha;
}

static inline void SetSpriteColor(TextureWidget* a_sprite, WidgetColor a_color)
{
    a_sprite->SetRGB(&a_color, 0.0f);
}

static inline unsigned int GetNoteCount(const Array<RS_Note>* a_notes) {
    return a_notes->m_size;
}

static inline const Vector2& GetSpriteSize(const TextureWidget* a_sprite)
{
    return a_sprite->m_extents;
}

static inline float GetSpriteWidth(const TextureWidget* a_sprite)
{
    return GetSpriteSize(a_sprite).x;
}

static inline float GetSpriteHeight(const TextureWidget* a_sprite)
{
    return GetSpriteSize(a_sprite).y;
}

static inline float GetScrollSpeed(const IThink_RS_Manager* a_stage)
{
    return a_stage->m_scrollSpeed;
}

static inline float GetNoteFadeTime(const IThink_RS_Manager* a_stage)
{
    return a_stage->m_noteFadeTime;
}

// 0x801977BC
void RS_Stave::Scroll(float a_dt)
{
    if (m_widget == 0) {
        return;
    }
    unsigned int i;
    unsigned int button;
    TextureWidget* sprite;
    m_time += a_dt;
    unsigned int count = GetNoteCount(m_notes);
    // Skip the notes that are over
    while (m_firstNote < count && (m_notes->m_data[m_firstNote].GetEndTime() + GetNoteFadeTime(m_stage) <= m_time ||
                                   m_notes->m_data[m_firstNote].m_alpha <= 0.0f)) {
        m_firstNote++;
    }
    if (m_firstNote == count) {
        for (button = 0; button < ARRAY_SIZE(m_headSprites); button++) {
            m_headSprites[button]->SetVisible(false);
            m_tailSprites[button]->SetVisible(false);
        }
        return;
    }
    int heads = 0;
    int tails = 0;
    m_widget->m_layout->m_displayModule->GetWidth();
    bool left = m_widget->m_x < 0.5f;
    for (i = m_firstNote; i < count && heads < ARRAY_SIZE(m_headSprites); i++) {
        RS_Note& note = (*m_notes)[i];
        unsigned int buttons = note.m_buttons;
        if (note.m_state > RS_NOTE_HELD && GetNoteFadeTime(m_stage) > 0.0f) {
            note.m_alpha -= a_dt / GetNoteFadeTime(m_stage);
            if (note.m_alpha <= 0.0f) {
                continue;
            }
        }
        // Where the note starts and ends, in staves from the button
        float headAt = (note.m_startTime - m_time) * GetScrollSpeed(m_stage);
        if (headAt >= 1.0f) {
            break;
        }
        if (note.m_state < RS_NOTE_PLAYED && headAt < 0.0f) {
            headAt = 0.0f;
        }
        float tailAt;
        float tailX;
        float x = headAt * m_direction * GetSpriteWidth(m_widget);
        if (note.m_length > 0.0f) {
            tailAt = (note.m_startTime + note.m_length - m_time) * GetScrollSpeed(m_stage);
            float shown = RS_Min(tailAt, 1.0f);
            tailX = m_direction * shown * GetSpriteWidth(m_widget);
        } else {
            tailAt = headAt;
            tailX = x;
        }
        if (tailAt < headAt) {
            continue;
        }
        for (button = 0; button < ARRAY_SIZE(m_buttons) && heads < ARRAY_SIZE(m_headSprites); button++) {
            if ((~buttons & (1 << button)) || m_buttons[button] == 0) {
                continue;
            }
            if (headAt >= 0.0f || note.m_state == RS_NOTE_MISSED) {
                if (note.m_state != RS_NOTE_HELD) {
                    sprite = m_headSprites[heads++];
                    sprite->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, EASE_LINEAR);
                    if (note.m_state == RS_NOTE_MISSED) {
                        if (button == 3) {
                            sprite->SetTexture(String("tx8_0013_button_4press_red"));
                        } else {
                            sprite->SetTexture(String("tx8_0013_button_miss"));
                        }
                    } else {
                        sprite->SetTexture(m_heads[button]->m_textureName);
                    }
                    sprite->m_justify = JT_MIDDLE_CENTER;
                    SetSpriteColor(sprite, m_heads[button]->m_color);
                    sprite->SetAlpha(note.m_alpha * m_heads[button]->m_alpha, 0.0f);
                    sprite->SetDimensions(m_heads[button]->m_dimensions.x, m_heads[button]->m_dimensions.y);
                    sprite->SetVisible(true);
                    sprite->SetPosition(x, 0.0f, 0.0f, EASE_LINEAR);
                    m_buttons[button]->AttachChild(sprite);
                }
            } else if (note.m_state == RS_NOTE_PLAYED && tailAt > headAt && m_tails[button] != 0) {
                sprite = m_headSprites[heads++];
                if (left) {
                    sprite->m_justify = JT_MIDDLE_LEFT;
                    sprite->SetTextureUV(0.5f, 0.0f, 0.0f, 1.0f, 0.0f, EASE_LINEAR);
                } else {
                    sprite->m_justify = JT_MIDDLE_RIGHT;
                    sprite->SetTextureUV(0.0f, 0.0f, 0.5f, 1.0f, 0.0f, EASE_LINEAR);
                }
                sprite->SetTexture(m_tails[button]->m_textureName);
                RS_NoteColor noteColor = m_stage->m_noteColors[note.m_state];
                WidgetColor color;
                SetColorParts(color, noteColor.m_red, noteColor.m_green, noteColor.m_blue, noteColor.m_alpha);
                sprite->SetRGB(&color, 0.0f);
                sprite->SetAlpha(note.m_alpha * (noteColor.m_alpha * m_tails[button]->m_alpha), 0.0f);
                sprite->SetDimensions(m_tails[button]->m_dimensions.x, m_tails[button]->m_dimensions.y);
                sprite->SetVisible(true);
                sprite->SetPosition(x, 0.0f, 0.0f, EASE_LINEAR);
                m_buttons[button]->AttachChild(sprite);
            }
#if AVOID_UB || FIX_BUGS
            if (tailAt > headAt && m_tails[button] != 0 && tails < ARRAY_SIZE(m_tailSprites))
#else
            if (tailAt > headAt && m_tails[button] != 0)
#endif
            {
                //! @bug: once tails reaches 10, the break only leaves the button loop: a later long
                //! note writes past m_tailSprites. The game's song never shows more than 9 at once
                TextureWidget* tail = m_tailSprites[tails];
                tail->SetTexture(m_tails[button]->m_textureName);
                RS_NoteColor noteColor = m_stage->m_noteColors[note.m_state];
                WidgetColor color;
                SetColorParts(color, noteColor.m_red, noteColor.m_green, noteColor.m_blue, noteColor.m_alpha);
                tail->SetRGB(&color, 0.0f);
                tail->SetAlpha(note.m_alpha * (noteColor.m_alpha * m_tails[button]->m_alpha), 0.0f);
                tail->SetVisible(true);
                tail->SetPosition(x, 0.0f, 0.0f, EASE_LINEAR);
                float height = GetSpriteHeight(m_tails[button]);
                float length = fabsf(tailX - x) + GetSpriteWidth(m_tails[button]);
                if (left) {
                    tail->SetTextureUV(0.0f, 0.0f, 2.0f * length / height, 1.0f, 0.0f, EASE_LINEAR);
                } else {
                    tail->SetTextureUV(2.0f * length / height, 0.0f, 0.0f, 1.0f, 0.0f, EASE_LINEAR);
                }
                Vector2 size;
                size.x = length;
                size.y = height;
                tail->SetExtents(&size);
                m_buttons[button]->AttachChild(tail);
                if (++tails == ARRAY_SIZE(m_tailSprites)) {
                    break;
                }
            }
        }
    }
    // Hide the sprites shown last time that aren't needed now
    for (i = heads; i < ARRAY_SIZE(m_headSprites) && m_headSprites[i]->m_isVisible; i++) {
        m_headSprites[i]->SetVisible(false);
    }
    for (i = tails; i < ARRAY_SIZE(m_tailSprites) && m_tailSprites[i]->m_isVisible; i++) {
        m_tailSprites[i]->SetVisible(false);
    }
}

// Gets the players' instruments ready for the song
static inline void ReadyPlayers(IThink_RS_Manager* a_stage)
{
    SBLevel* world = static_cast<SBLevel*>(g_world);
    int count = world->m_playerObjects.m_size;
    for (int i = 0; i < count; i++) {
        GameObject* object = GetHandleObject(world->m_playerObjects[i]);
        if (object->GetType() == GOT_RS_PLAYER) {
            static_cast<IThink_RS_Player*>(object->m_think)->GetReady(a_stage);
        }
    }
}

// The winner celebrates, and the players who haven't won don't
static inline void SetWinner(GameObject* a_winner)
{
    SBLevel* world = static_cast<SBLevel*>(g_world);
    int count = world->m_playerObjects.m_size;
    for (int i = 0; i < count; i++) {
        GameObject* object = GetHandleObject(world->m_playerObjects[i]);
        if (object->GetType() == GOT_RS_PLAYER) {
            IThink_RS_Player* player = static_cast<IThink_RS_Player*>(object->m_think);
            if (object == a_winner) {
                player->PlayAnim(RS_ANIM_WIN);
            } else if (player->m_anim != RS_ANIM_WIN) {
                player->PlayAnim(RS_ANIM_LOSE);
            }
        }
    }
}

// 0x80198028
// RS_Begin(): loads the music and gets the players' instruments ready
int gmfRS_Begin(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_RS_Manager* stage;
    if (object == 0 || object->GetType() != GOT_RS_MANAGER
        || (stage = static_cast<IThink_RS_Manager*>(object->m_think)) == 0) {
        return GM_EXCEPTION;
    }
    stage->m_state = RS_GAME_STARTING;
    stage->m_musicInstance = g_world->m_sounds->PlaySound(stage->m_music, false, 0.0f);
    if (stage->m_musicInstance != 0) {
        stage->m_musicInstance->Pause();
        SoundInstance* music = stage->m_musicInstance;
        music->SetCallback(OnMusicEvent, stage);
    }
    ReadyPlayers(stage);
    return GM_OK;
}

// 0x80198178
// RS_End(): stops the game (the scripts don't call it)
int gmfRS_End(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0 || object->GetType() != GOT_RS_MANAGER || object->m_think == 0) {
        return GM_EXCEPTION;
    }
    static_cast<IThink_RS_Manager*>(object->m_think)->End();
    return GM_OK;
}

// 0x801981F8
// RS_SetWinner(player): the player celebrates; called for each player of a tie
int gmfRS_SetWinner(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0 || object->GetType() != GOT_RS_MANAGER || object->m_think == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, winner, 0);
    if (winner->GetType() != GOT_RS_PLAYER) {
        return GM_EXCEPTION;
    }
    SetWinner(winner);
    return GM_OK;
}

// 0x80198378
void BindRSLib(gmMachine* a_machine)
{
    extern gmFunctionEntry s_RSLib[3];
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_RSLib, ARRAY_SIZE(s_RSLib));
}

gmFunctionEntry s_RSLib[3] = {
    {"RS_Begin", gmfRS_Begin},
    {"RS_End", gmfRS_End},
    {"RS_SetWinner", gmfRS_SetWinner},
};
