// Jig on the Brig: Squilliam's think part, the manager: reads the dance file, builds each set's
// timeline of button presses for the four dancers, scrolls the icons along the staves and counts the
// combos.
// The file name is made up (the original's isn't known). The SD_ function names are real
// (scripts), the rest made up.

#include "game/minigames/sandstadium/jigonthebrig/IThink_SD_Manager.h"
#include "game/minigames/bonus/motherofpearl/IThink_MOP_Player.h"
#include "game/minigames/sandstadium/jigonthebrig/IThink_SD_Player.h"
#include "engine/objects/GameObject.h"
#include "engine/sound/SoundManager.h"
#include "engine/files/Streams.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/XmlDocument.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/system/CallScriptFunction.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "gmArrayLib.h"
#include "gmMachine.h"
#include "engine/macros.h"

IThink_SD_Manager* SD_GetThisManager(gmThread* a_thread);

// 0x80253B00
int SD_PickMove(int a_min, int a_max, int a_avoid) {
    //! @bug: RandRange can give its upper end (when rand() is 32767), so this can give a_max + 1:
    //! a dance of the next size, or, for a large one, 13, the "Wrong" animation.
    int move = (int)RandRange((float)a_min, (float)(a_max + 1));
#if FIX_BUGS
    if (move > a_max) {
        move = a_max;
    }
#endif
    if (move == a_avoid) {
        if (move == a_min) {
            move++;
        } else {
            move--;
        }
    }
    return move;
}

// 0x80253BD4
SD_Stave::SD_Stave() {
}

// (inlined into CreateIThink_SD_Manager)
IThink_SD_Manager::IThink_SD_Manager() {
    m_isSetRunning = false;
    m_isMusicReady = false;
    m_music = 0;
    m_anim = SD_MANAGER_ANIM_IDLE;
    for (int i = 0; i < ARRAY_SIZE(m_combos); i++) {
        m_combos[i] = 0;
    }
    m_movePoints = 0;
    m_notificationTime = 1.0f;
    m_buttonTime = 1.0f;
    m_numButtons = 1;
    m_lastMove = -1;
    // an icon without a widget, and a place without a dancer, are read but never set
#if AVOID_UB
    for (int i = 0; i < ARRAY_SIZE(m_icons); i++) {
        m_icons[i].m_widget = 0;
    }
    for (int i = 0; i < ARRAY_SIZE(m_dancers); i++) {
        m_dancers[i].m_difficulty = 0.0f;
        m_dancers[i].m_isComputer = false;
    }
#endif
}

// 0x80253BD8
IThink_SD_Manager::~IThink_SD_Manager() {
    if (m_music != 0) {
        m_music->SetCallback(0, 0);
        m_music->Stop(0.0f, false);
        m_music = 0;
    }
}

// m_signalFraction is kept between these
#pragma explicit_zero_data on
float g_sdMinSignalFraction = 0.0f;
#pragma explicit_zero_data off
float g_sdMaxSignalFraction = 1.0f;

// 0x80253CE8
IThink_SD_Manager* CreateIThink_SD_Manager(GameObject* a_object, ObjectData* a_data) {
    IThink_SD_Manager* manager = (IThink_SD_Manager*)MemAlloc(sizeof(IThink_SD_Manager), 0);
    new (manager) IThink_SD_Manager;
    SD_ManagerData* data = (SD_ManagerData*)a_data;
    manager->SetOwner(a_object);
    manager->SetUp(data, false);
    manager->m_danceFile = data->m_danceFile;
#if JIG_TEST_DANCE
    // the developers' animation test, which nothing else loads
    manager->m_danceFile = "sp_debug.xml";
#endif
    manager->m_iconName = data->m_iconName;
    for (int i = 0; i < ARRAY_SIZE(manager->m_staves); i++) {
        manager->m_staves[i] = data->m_staves[i];
    }
    manager->m_smallPoints = data->m_smallPoints;
    manager->m_mediumPoints = data->m_mediumPoints;
    manager->m_largePoints = data->m_largePoints;
    for (int i = 0; i < ARRAY_SIZE(manager->m_comboBonuses); i++) {
        manager->m_comboBonuses[i] = data->m_comboBonuses[i];
    }
    manager->m_turnTime = data->m_turnTime;
    manager->m_pressTolerance = data->m_pressTolerance;
    manager->m_signalFraction =
        Clamp(data->m_signalFraction, g_sdMinSignalFraction, g_sdMaxSignalFraction);
    manager->SetState(SD_MANAGER_WAIT);
    BindSDManagerLib(g_scriptMachine);
    return manager;
}

// 0x80253FAC
void IThink_SD_Manager::Release() {
    this->~IThink_SD_Manager();
    MemFree(this);
}

// 0x80253FF0
bool IThink_SD_Manager::Activate() {
    bool result = IThinkPlayer::Activate();
    ReadDanceFile();
    return result;
}

// 0x80254030
void IThink_SD_Manager::ReadDanceFile() {
    XmlDocument doc;
    ArchiveFile file;
    if (file.Open(m_danceFile, ARCHIVE_OPEN_READ) && doc.Load(&file)) {
        XmlElement* const root = doc.m_root;
        const char* version = root->m_attributes.Get("version");
        if (version != 0 && atoi(version) != 4) {
            return;
        }
        m_musicName = root->m_attributes.Get("music");
        XmlElement* events = root->FindChild("Events");
        if (events != 0) {
            if (events->m_attributes.Get("count") != 0) {
                int count = atoi(events->m_attributes.Get("count"));
                m_events.Resize(count);
                int i = 0;
                SD_Event* event;
                for (XmlElement* element = events->FirstChild(); element != 0;
                     element = element->NextSibling()) {
                    event = &m_events.m_data[i++];
                    event->m_time = atof(element->m_attributes.Get("time"));
                    event->m_name = element->m_attributes.Get("data");
                    // "name arguments"
                    int space = event->m_name.FindFirst(' ');
                    if (space >= 0) {
                        event->m_args = event->m_name.Mid(space + 1);
                        event->m_args.TrimLeft();
                        event->m_name.Delete(space, -1);
                    } else {
                        event->m_args = "";
                    }
                }
            }
        }
    }
}

// 0x80254254
void IThink_SD_Manager::SetState(int a_state) {
    m_state = a_state;
}

// 0x8025425C
void IThink_SD_Manager::Update(float a_dt) {
    switch (m_state) {
    case SD_MANAGER_WAIT:
        UpdateWait();
        break;
    case SD_MANAGER_RUN:
        UpdateRun(a_dt);
        break;
    }
    UpdateEffects(a_dt);
}

// 0x802542D0
void IThink_SD_Manager::UpdateWait() {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    m_anims[SD_MANAGER_ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
    if (m_isMusicReady) {
        m_nextEvent = 0;
        m_time = 0.0f;
        m_music->Resume();
        m_state = SD_MANAGER_RUN;
    }
}

// 0x80254344
void IThink_SD_Manager::UpdateRun(float a_dt) {
    m_time += a_dt;
    if (m_isSetRunning) {
        UpdateIcons();
        while (m_nextTimelineEvent < m_timeline.m_size && m_timeline[m_nextTimelineEvent].m_time < m_time) {
            if (strcmp(m_timeline[m_nextTimelineEvent].m_name.CStr(), "PlayerSignal") == 0) {
                SD_Icon icon = m_icons[m_timeline[m_nextTimelineEvent].m_icon];
                IThink_SD_Player* dancer = GetDancer(icon.m_place);
                if (dancer != 0) {
                    dancer->StartSet();
                    for (unsigned int i = 0; i < m_dancerIcons[icon.m_place].m_size; i++) {
                        dancer->AddButton(m_dancerIcons[icon.m_place].m_data[i]);
                    }
                }
            } else if (strcmp(m_timeline[m_nextTimelineEvent].m_name.CStr(), "StartScrollMove") == 0) {
                CallOnStartIconScroll(m_timeline[m_nextTimelineEvent].m_icon);
            } else if (strcmp(m_timeline[m_nextTimelineEvent].m_name.CStr(), "StartPointAnim") == 0) {
                if (m_anim == SD_MANAGER_ANIM_POINT && m_anims[SD_MANAGER_ANIM_POINT].m_blend != 0) {
                    m_anims[SD_MANAGER_ANIM_POINT].m_blend->SetPhase(0.0f);
                }
                m_anim = SD_MANAGER_ANIM_POINT;
            } else if (strcmp(m_timeline[m_nextTimelineEvent].m_name.CStr(), "PressStart") == 0) {
                SD_Icon icon = m_icons[m_timeline[m_nextTimelineEvent].m_icon];
                SD_CallScript(GetPlayerObject(), "OnPressStart", icon.m_widget->m_name);
                IThink_SD_Player* dancer = GetDancer(icon.m_place);
                if (dancer != 0) {
                    dancer->OpenButton(m_timeline[m_nextTimelineEvent].m_button);
                }
            } else if (strcmp(m_timeline[m_nextTimelineEvent].m_name.CStr(), "BotPress") == 0) {
                SD_Icon icon = m_icons[m_timeline[m_nextTimelineEvent].m_icon];
                IThink_SD_Player* dancer = GetDancer(icon.m_place);
                if (dancer != 0) {
                    dancer->PressForComputer(m_timeline[m_nextTimelineEvent].m_button);
                }
            } else if (strcmp(m_timeline[m_nextTimelineEvent].m_name.CStr(), "PressEnd") == 0) {
                SD_Icon icon = m_icons[m_timeline[m_nextTimelineEvent].m_icon];
                SD_CallScript(GetPlayerObject(), "OnPressEnd", icon.m_widget->m_name);
                IThink_SD_Player* dancer = GetDancer(icon.m_place);
                if (dancer != 0) {
                    dancer->CloseButton();
                }
            }
            m_nextTimelineEvent++;
        }
    }
    while (m_nextEvent < m_events.m_size && m_events[m_nextEvent].m_time < m_time) {
        if (strcmp(m_events[m_nextEvent].m_name.CStr(), "Display") == 0) {
            BuildTimeline(m_nextEvent);
            // the script gets the buttons numbered from 1
            GameObject* object = GetPlayerObject();
            IScript* script = object->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnDisplaySet", &script->m_table,
                                                         script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmUserArray* buttons =
                    gmUserArray_Create(gmCallScript::Thread()->GetMachine(), m_numButtons);
                // m_buttons is empty if BuildTimeline gave up early
#if AVOID_UB
                for (int i = 0; i < m_numButtons && i < (int)m_buttons.m_size; i++)
#else
                for (int i = 0; i < m_numButtons; i++)
#endif
                {
                    gmVariable button;
                    button.SetInt(m_buttons[i] + 1);
                    buttons->SetAt(i, button);
                }
                gmCallScript::AddParamUser(buttons, GM_ARRAY);
                gmCallScript::End();
            }
            m_anim = SD_MANAGER_ANIM_DISPLAY;
        } else if (strcmp(m_events[m_nextEvent].m_name.CStr(), "StartSet") == 0) {
            m_isSetRunning = true;
            CallScriptFunction(GetPlayerObject(), "OnStartSet");
            m_anim = SD_MANAGER_ANIM_IDLE;
        } else if (strcmp(m_events[m_nextEvent].m_name.CStr(), "Move") == 0) {
            const char size = m_events[m_nextEvent].m_args.CStr()[0];
            if (size == 'S') {
                m_movePoints = m_smallPoints;
            } else if (size == 'M') {
                m_movePoints = m_mediumPoints;
            } else {
                m_movePoints = m_largePoints;
            }
            SD_CallScript(GetPlayerObject(), "OnMoveEvent", m_events[m_nextEvent].m_args);
            for (int place = 0; place < SD_NUM_PLACES; place++) {
                IThink_SD_Player* dancer = GetDancer(place);
                if (dancer != 0) {
                    dancer->StartDance(m_events[m_nextEvent].m_move);
                }
            }
        } else if (strcmp(m_events[m_nextEvent].m_name.CStr(), "EndSet") == 0) {
            m_isSetRunning = false;
            HideIcons();
            CallScriptFunction(GetPlayerObject(), "OnEndSet");
        } else if (strcmp(m_events[m_nextEvent].m_name.CStr(), "SpeedChange") == 0) {
            float speed = atof(m_events[m_nextEvent].m_args.CStr());
            for (int place = 0; place < SD_NUM_PLACES; place++) {
                IThink_SD_Player* dancer = GetDancer(place);
                if (dancer != 0) {
                    dancer->m_animController.SetPlaySpeed(speed);
                }
            }
            SD_CallScript(GetPlayerObject(), "OnSpeedChange", speed);
        } else if (strcmp(m_events[m_nextEvent].m_name.CStr(), "TimeChangeAnim") == 0) {
            m_anim = SD_MANAGER_ANIM_BASH;
            CallScriptFunction(GetPlayerObject(), "OnTimeChangeAnim");
        } else {
            // any other event is a function of Squilliam's script
            SD_CallScript(GetPlayerObject(), m_events[m_nextEvent].m_name.CStr(),
                          m_events[m_nextEvent].m_args);
        }
        m_nextEvent++;
    }
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    if (m_anim != SD_MANAGER_ANIM_IDLE) {
        AnimInstance* blend = m_anims[m_anim].GetBlend();
        float phase = blend != 0 ? blend->GetPhase() : 0.0f;
        if (phase > 0.95f) {
            m_anim = SD_MANAGER_ANIM_IDLE;
        }
    }
    m_anims[m_anim].SetWeight(1.0f);
    m_animController.EndUpdate();
}

static inline SD_Dancer& GetPlace(IThink_SD_Manager* a_manager, int a_place) {
    return a_manager->m_dancers[a_place];
}

// 0x80254D30
void IThink_SD_Manager::AddDancer(const GameObjectHandle& a_handle, int a_place, bool a_isComputer,
                                  float a_difficulty) {
    SD_Dancer& place = GetPlace(this, a_place);
    if (GetObject(place.m_object) == 0) {
        place.m_object = a_handle;
        m_dancers[a_place].m_difficulty = a_difficulty;
        m_dancers[a_place].m_isComputer = a_isComputer;
    }
}

// 0x80254D8C
void IThink_SD_Manager::AddTimelineEvent(SD_Event a_event) {
    if (m_timeline.m_size == 0) {
        m_timeline.Add(a_event);
    } else if (a_event.m_time >= m_timeline[m_timeline.m_size - 1].m_time) {
        m_timeline.Add(a_event);
    } else if (a_event.m_time < m_timeline.m_data[0].m_time) {
        m_timeline.Insert(0, a_event);
    } else {
        int i = m_timeline.m_size - 1;
        while (a_event.m_time < m_timeline[i].m_time) {
            i--;
        }
        m_timeline.Insert(i + 1, a_event);
    }
}

// 0x802552AC
void IThink_SD_Manager::BuildTimeline(unsigned int a_index) {
    m_timeline.Clear();
    m_nextTimelineEvent = 0;
    m_buttons.Clear();
    for (int place = 0; place < ARRAY_SIZE(m_dancerIcons); place++) {
        m_dancerIcons[place].Clear();
    }
    unsigned int i = a_index;
    while (i < m_events.m_size && strcmp(m_events.m_data[i].m_name.CStr(), "StartSet") != 0) {
        i++;
    }
    // without a "StartSet" or a "Move" left, i is past the events
#if AVOID_UB
    if (i >= m_events.m_size) {
        return;
    }
#endif
    float start = m_events.m_data[i].m_time;
    while (i < m_events.m_size && strcmp(m_events.m_data[i].m_name.CStr(), "Move") != 0) {
        i++;
    }
#if AVOID_UB
    if (i >= m_events.m_size) {
        return;
    }
#endif
    if (m_events.m_data[i].m_time - start < (m_numButtons - 1) * m_buttonTime + m_notificationTime) {
        return;
    }
    float halfPointAnim = m_anims[SD_MANAGER_ANIM_POINT].m_anim != 0
                              ? m_anims[SD_MANAGER_ANIM_POINT].m_anim->m_duration
                              : 0.0f;
    halfPointAnim *= 0.5f;
    if (atoi(m_events.m_data[i].m_args.CStr()) > 0) {
        // a numbered move, as in the developers' test, sp_debug.xml (leftover: only JIG_TEST_DANCE
        // loads it)
        //! @bug: RandRange can give 8 here too (when rand() is 32767), which is no button.
        int button = (int)RandRange(0.0f, 8.0f);
#if FIX_BUGS
        if (button >= SD_NUM_BUTTON_KINDS) {
            button = SD_NUM_BUTTON_KINDS - 1;
        }
#endif
        m_buttons.Insert(0, button);
        for (int place = 0; place < SD_NUM_PLACES; place++) {
            IThink_SD_Player* dancer = GetDancer(place);
            if (dancer != 0) {
                dancer->m_isDebugDance = true;
            }
            int icon = TakeIcon(place, m_events.m_data[i].m_time - m_notificationTime);
            if (icon == -1) {
                return;
            }
            m_dancerIcons[place].Add(icon);
            SD_Event scroll;
            scroll.m_name = "StartScrollMove";
            scroll.m_time = m_events.m_data[i].m_time - m_notificationTime;
            scroll.m_args = m_events.m_data[i].m_args;
            scroll.m_button = button;
            scroll.m_icon = icon;
            AddTimelineEvent(scroll);
        }
    } else {
        // "S", "M" or "L" (a small, medium or large dance), or "F" and a dance's number
        const char* text = m_events[i].m_args.CStr();
        char size = text[0];
        if (text[0] == 'S') {
            m_events[i].m_move = SD_PickMove(1, 4, m_lastMove);
        } else if (text[0] == 'M') {
            m_events[i].m_move = SD_PickMove(5, 8, m_lastMove);
        } else if (text[0] == 'F') {
            m_events[i].m_args.TrimLeftChar('F');
            int move = atoi(m_events[i].m_args.CStr());
            if (move >= 5 && move <= 8) {
                size = 'M';
            } else if (move >= 9 && move <= 12) {
                size = 'L';
            } else {
                size = 'L';
                move = 12;
            }
            m_events[i].m_args = size;
            m_events[i].m_move = move;
        } else {
            m_events[i].m_move = SD_PickMove(9, 12, m_lastMove);
        }
        m_lastMove = m_events[i].m_move;
        // large dances only use the face buttons
        //! @bug: RandRange can give 8 (when rand() is 32767), a button that can't be pressed and
        //! has no picture in Squilliam's speech bubble.
        for (int j = 0; j < m_numButtons; j++) {
            int button;
            if (size == 'L') {
                button = (int)RandRange(4.0f, 8.0f);
            } else {
                button = (int)RandRange(0.0f, 8.0f);
            }
#if FIX_BUGS
            if (button >= SD_NUM_BUTTON_KINDS) {
                button = SD_NUM_BUTTON_KINDS - 1;
            }
#endif
            m_buttons.Insert(0, button);
        }
        for (int place = 0; place < SD_NUM_PLACES; place++) {
            float window = m_pressTolerance;
            if (!m_dancers[place].m_isComputer) {
                window *= 1.0f + GetCurveValue(0, false, m_dancers[place].m_difficulty);
            }
            if (window < 0.01f) {
                window = 0.01f;
            }
            // the buttons from the last one back
            for (int j = 0; j < m_numButtons; j++) {
                float when = m_events.m_data[i].m_time - j * m_buttonTime;
                int icon = TakeIcon(place, when - m_notificationTime);
                if (icon == -1) {
                    return;
                }
                m_dancerIcons[place].Insert(0, icon);
                SD_Event press;
                // the windows of two buttons don't overlap
                float reach = window;
                if (j != m_numButtons - 1 && m_numButtons > 1 && 2.0f * window > m_buttonTime) {
                    reach = m_buttonTime / 2.0f - 0.01f;
                }
                press.m_time = when - reach;
                press.m_name = "PressStart";
                press.m_args = m_events.m_data[i].m_args;
                press.m_icon = icon;
                press.m_button = m_buttons[m_numButtons - j - 1];
                SD_Event scroll = press;
                scroll.m_name = "StartScrollMove";
                scroll.m_time = when - m_notificationTime;
                SD_Event end = press;
                end.m_name = "PressEnd";
                reach = window;
                if (j != 0 && m_numButtons > 1 && 2.0f * window > m_buttonTime) {
                    reach = m_buttonTime / 2.0f - 0.01f;
                }
                end.m_time = when + reach;
                if (j == m_numButtons - 1) {
                    SD_Event signal = press;
                    signal.m_name = "PlayerSignal";
                    signal.m_time = m_signalFraction * (press.m_time - scroll.m_time) + scroll.m_time;
                    AddTimelineEvent(signal);
                }
                AddTimelineEvent(scroll);
                AddTimelineEvent(press);
                if (m_dancers[place].m_isComputer) {
                    SD_Event computerPress = press;
                    computerPress.m_name = "BotPress";
                    float fraction = RandRange(0.2f, 0.8f);
                    computerPress.m_time = fraction * (end.m_time - press.m_time) + press.m_time;
                    AddTimelineEvent(computerPress);
                }
                AddTimelineEvent(end);
            }
        }
    }
    SD_Event point;
    point.m_name = "StartPointAnim";
    point.m_time = m_events.m_data[i].m_time - halfPointAnim;
    point.m_args = m_events.m_data[i].m_args;
    AddTimelineEvent(point);
    // the dance waits until the last button's window is over, at the easiest difficulty
    float window = m_pressTolerance;
    window *= 1.0f + GetCurveValue(0, false, 0.0f);
    if (window < 0.01f) {
        window = 0.01f;
    }
    m_events.m_data[i].m_time += 0.1f + window;
}

// 0x80256234
IThink_SD_Player* IThink_SD_Manager::GetDancer(int a_place) {
    GameObject* object = GetObject(m_dancers[a_place].m_object);
    if (object != 0) {
        return static_cast<IThink_SD_Player*>(object->m_think);
    }
    return 0;
}

// 0x80256288
void IThink_SD_Manager::MusicCallback(SoundInstance* a_sound, void* a_data, int a_event) {
    IThink_SD_Manager* manager = (IThink_SD_Manager*)a_data;
    if (a_event == SOUND_STARTED) {
        manager->m_isMusicReady = true;
    } else if (a_event == SOUND_STOPPED) {
        manager->m_isMusicReady = false;
        manager->m_music = 0;
    }
}

// 0x802562B4
const char* IThink_SD_Manager::GetIconName(int a_icon) {
    if (a_icon >= 0 && a_icon < ARRAY_SIZE(m_icons) && m_icons[a_icon].m_widget != 0) {
        return m_icons[a_icon].m_widget->m_name.CStr();
    }
    return "";
}

// (inlined into gmfSD_Start)
void IThink_SD_Manager::FindIconWidgets() {
    DisplayLayout* layout;
    for (int i = 0; i < ARRAY_SIZE(m_icons); i++) {
        m_icons[i].m_isUsed = false;
        m_icons[i].m_startTime = 0.0f;
        m_icons[i].m_place = 0;
        layout = GetHUD()->m_activeLayout;
        String name;
        name.Format("%s%d", m_iconName, i + 1);
        Widget* widget = layout->GetWidget(name);
        if (widget != 0) {
            m_icons[i].m_widget = widget;
            widget->SetVisible(false);
        }
    }
}

// 0x802562F0
int IThink_SD_Manager::TakeIcon(int a_place, float a_time) {
    int index = -1;
    for (int i = 0; i < ARRAY_SIZE(m_icons); i++) {
        if (!m_icons[i].m_isUsed) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        return -1;
    }
    m_icons[index].m_startTime = a_time;
    m_icons[index].m_place = a_place;
    if (m_icons[index].m_widget != 0) {
        m_icons[index].m_isUsed = true;
        m_icons[index].m_isScrolling = false;
        m_icons[index].m_widget->SetPosition(m_staves[a_place].m_start.x, m_staves[a_place].m_start.y,
                                             0.0f, 3);
    } else {
        return -1;
    }
    return index;
}

// 0x8025648C
void IThink_SD_Manager::CallOnStartIconScroll(int a_icon) {
    if (m_icons[a_icon].m_widget != 0) {
        m_icons[a_icon].m_isScrolling = true;
        m_icons[a_icon].m_widget->SetPosition(m_staves[m_icons[a_icon].m_place].m_start.x,
                                              m_staves[m_icons[a_icon].m_place].m_start.y, 0.0f, 3);
        m_icons[a_icon].m_widget->SetVisible(true);
        SD_CallScript(GetPlayerObject(), "OnStartIconScroll", m_icons[a_icon].m_widget->m_name);
    }
}

// 0x80256530
void IThink_SD_Manager::UpdateIcons() {
    for (int i = 0; i < ARRAY_SIZE(m_icons); i++) {
        if (m_icons[i].m_isUsed && m_icons[i].m_isScrolling) {
            if (m_icons[i].m_widget != 0) {
                // halfway along, at the hit marker, is the button's time
                float along = (m_time - m_icons[i].m_startTime) / (2.0f * m_notificationTime);
                if (along < 0.0f) {
                    along = 0.0f;
                }
                if (along >= 1.0f) {
                    m_icons[i].m_isUsed = false;
                    m_icons[i].m_isScrolling = false;
                    m_icons[i].m_widget->SetVisible(false);
                    SD_CallScript(GetPlayerObject(), "OnStopIconScroll", m_icons[i].m_widget->m_name);
                } else {
                    int place = m_icons[i].m_place;
                    FlatVector from = m_staves[place].m_start;
                    FlatVector at = from + (m_staves[place].m_end - from) * along;
                    m_icons[i].m_widget->SetPosition(at.x, at.y, 0.0f, 3);
                }
            } else {
                m_icons[i].m_isUsed = false;
                m_icons[i].m_isScrolling = false;
            }
        }
    }
}

// 0x80256680
void IThink_SD_Manager::HideIcons() {
    for (int i = 0; i < ARRAY_SIZE(m_icons); i++) {
        m_icons[i].m_isUsed = false;
        m_icons[i].m_isScrolling = false;
        m_icons[i].m_startTime = 0.0f;
        m_icons[i].m_widget->SetVisible(false);
    }
}

// 0x80256708
int IThink_SD_Manager::CountMove(int a_place, bool a_isHit, int* a_bonus) {
    if (a_isHit) {
        m_combos[a_place]++;
        for (int i = 0; i < ARRAY_SIZE(m_comboBonuses); i++) {
            if (m_combos[a_place] == m_comboBonuses[i].m_count) {
                *a_bonus = m_comboBonuses[i].m_points;
                SD_CallScript(GetPlayerObject(), "OnConsecutiveScore", i, m_dancers[a_place].m_object);
            }
        }
        // the longer combo starts over
        if (m_combos[a_place] == m_comboBonuses[1].m_count) {
            m_combos[a_place] = 0;
        }
    } else {
        m_combos[a_place] = 0;
    }
    return a_isHit ? m_movePoints : 0;
}

// 0x80256804
void IThink_SD_Manager::NameAnimations() {
    m_anims[SD_MANAGER_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[SD_MANAGER_ANIM_IDLE].m_name = "Idle";
    m_anims[SD_MANAGER_ANIM_DISPLAY].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[SD_MANAGER_ANIM_DISPLAY].m_name = "Display";
    m_anims[SD_MANAGER_ANIM_DISPLAY].m_blendOutTime = 0.1f;
    m_anims[SD_MANAGER_ANIM_POINT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[SD_MANAGER_ANIM_POINT].m_name = "Point";
    m_anims[SD_MANAGER_ANIM_POINT].m_blendOutTime = 0.1f;
    m_anims[SD_MANAGER_ANIM_BASH].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[SD_MANAGER_ANIM_BASH].m_name = "Bash";
    m_anims[SD_MANAGER_ANIM_BASH].m_blendOutTime = 0.1f;
}

// 0x802568B4
void IThink_SD_Manager::OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event) {
    IThinkPlayer::OnAnimationEvent(a_anim, a_event);
    String name(a_event);
    name.ToLower();
    if (strcmp(name.CStr(), "hit") == 0) {
        SD_CallScript(GetPlayerObject(), "OnPlayAnimSound", name);
    }
}

// Named after their script functions (real); the gmf prefix is made up

// 0x80256940
int gmfSD_Start(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_SD_Manager* manager = SD_GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->FindIconWidgets();
    manager->m_music = g_world->m_sounds->PlaySound(manager->m_musicName, false, 0.0f);
    if (manager->m_music != 0) {
        manager->m_music->Pause();
        SoundInstance* sound = manager->m_music;
        sound->SetCallback(IThink_SD_Manager::MusicCallback, manager);
    }
    return GM_OK;
}

// 0x80256A80
int gmfSD_SetNumButtons(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_SD_Manager* manager = SD_GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(numButtons, 0);
    manager->m_numButtons = numButtons;
#if JIG_TEST_DANCE
    // the test's moves are too close together to fit more
    manager->m_numButtons = 1;
#endif
    return GM_OK;
}

// 0x80256B00
int gmfSD_SetNotificationTime(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_SD_Manager* manager = SD_GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    manager->m_notificationTime = time;
    return GM_OK;
}

// 0x80256BB8
int gmfSD_SetButtonTime(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_SD_Manager* manager = SD_GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    manager->m_buttonTime = time;
    return GM_OK;
}

gmFunctionEntry s_SD_ManagerLib[] = {
    {"SD_Start", gmfSD_Start},
    {"SD_SetNumButtons", gmfSD_SetNumButtons},
    {"SD_SetNotificationTime", gmfSD_SetNotificationTime},
    {"SD_SetButtonTime", gmfSD_SetButtonTime},
};

// 0x80256C70
void BindSDManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_SD_ManagerLib, ARRAY_SIZE(s_SD_ManagerLib));
}

// 0x80256CA0
// The manager's think part of the object a script function was called on (NULL if it isn't one)
IThink_SD_Manager* SD_GetThisManager(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_SD_MANAGER) {
        return 0;
    }
    return static_cast<IThink_SD_Manager*>(object->m_think);
}
