#ifndef GAME_SBCHARSELECTMODULE_H
#define GAME_SBCHARSELECTMODULE_H

// The file name is made up (the original's isn't known).
// The character select screen: four places pick characters and skills, then the screen goes on to
// the level select. SBCharSelectModule is made up, from the module's name in the game's strings;
// unknown things keep their address names.

#include "engine/macros.h"
#include "game/ui/SBHUDisplayModule.h"
#include "engine/util/SharedString.h"

class TextWidget;
class TextureWidget;
class SpinnerWidget;
class MenuTreeWidget;
class SoundInstance;

// A computer player's or a human player's skill
enum CharSelectSkill { SKILL_EASY, SKILL_MEDIUM, SKILL_HARD };

// One of the four places on the screen
struct CharSelectPlace {
    // m_state
    enum {
        NOT_JOINED,
        CHOOSING_CHARACTER,
        CHOOSING_SKILL,
        DONE,
        WAITING,  // for someone to choose for the computer
        CHOOSING_CPU_CHARACTER,
        CHOOSING_CPU_SKILL,
        CPU_DONE,
    };

    Array<TextureWidget*>& GetPortraits() { return m_portraits; }

    // 0x802988EC
    CharSelectPlace() {
        m_frame = 0;
        m_number = 0;
        m_spinner = 0;
        m_bubble = 0;
        m_cpuBubble = 0;
        m_skillMenu = 0;
        unk18 = 0;
        m_prompt = 0;
        m_pad = -1;
        m_chooser = -1;
        m_cpuPlaces.Clear();
        m_skill = SKILL_MEDIUM;
        m_isSkillChanged = false;
        m_character = String::EmptyString();
        m_state = NOT_JOINED;
    }

    /* 0x00 */ TextureWidget* m_frame;
    /* 0x04 */ TextureWidget* m_number;
    /* 0x08 */ SpinnerWidget* m_spinner;  // of the characters
    /* 0x0C */ TextureWidget* m_bubble;   // the thought bubble
    /* 0x10 */ TextureWidget* m_cpuBubble;  // the computer's thought bubble
    /* 0x14 */ MenuTreeWidget* m_skillMenu;
    /* 0x18 */ int unk18;  // set to 0, never read
    /* 0x1C */ TextWidget* m_prompt;
    /* 0x20 */ String m_character;      // the chosen character's name
    /* 0x24 */ int m_pad;               // the pad that picked it
    /* 0x28 */ int m_chooser;           // the place choosing for it
    /* 0x2C */ Array<int> m_cpuPlaces;  // the places this player chooses for
    /* 0x3C */ int m_skill;             // a CharSelectSkill
    /* 0x40 */ bool m_isSkillChanged;
    /* 0x41 */ unsigned char m_state;
    /* 0x44 */ Array<TextureWidget*> m_portraits;  // of the characters
    /* 0x54 */ Array<Widget*> m_skillTexts;
};

// What each pad did this frame, with the stick's repeat
struct CharSelectInput {
    // m_pressed
    enum {
        UP = 1,
        DOWN = 2,
        LEFT = 4,
        RIGHT = 8,
        CONFIRM = 0x2000,
        START = 0x8000,
        CANCEL = 0x10000,
    };
    // m_stickHeld
    enum { STICK_CENTRE, STICK_UP, STICK_DOWN, STICK_LEFT, STICK_RIGHT };
    // g_input's lock while the screen is up
    enum { PAD_LOCK = 0x40000 };

    CharSelectInput() {
        for (int i = 0; i < ARRAY_SIZE(m_pressed); i++) {
            m_pressed[i] = 0;
            m_stickHeld[i] = STICK_CENTRE;
            m_holdTime[i] = 0.0f;
        }
        m_padMask = PAD_LOCK;
    }

    bool Read(float a_dt, int a_pad);

    /* 0x00 */ unsigned int m_pressed[4];
    /* 0x10 */ float m_holdTime[4];  // how long the stick has been held
    /* 0x20 */ unsigned int m_padMask;
    /* 0x24 */ unsigned char m_stickHeld[4];
};

// The screen
class SBCharSelectModule : public Module, public Signal {
public:
    // m_phase
    enum {
        PHASE_NONE,
        PHASE_IDLE,  // takes input
        PHASE_BUSY,
        PHASE_TO_LEVEL_SELECT,
        PHASE_LEFT,
    };

    SBCharSelectModule();
    virtual ~SBCharSelectModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    virtual void OnSetUpdateEnabled(bool a_isEnabled);
    virtual void OnSetDrawEnabled(bool a_enter);

    // Back to before anyone joined
    void CancelAll();
    // Pops the computer's thought bubble of a place up
    void ShowThought(int a_place, const char* a_character);
    // Make the widgets of a place
    bool CreateFrame(int a_place);
    bool CreateCpuBubble(int a_place);
    bool CreateSpinner(int a_place);
    bool CreateSkillMenu(int a_place);
    bool CreatePrompt(int a_place);
    void ShowPickedSkill(int a_place);
    // Puts the three skill texts back, those of a player's own place or those of the computer's
    void ResetSkillTexts(int a_place, bool a_isOwn);
    void ShowSkillTexts(int a_place, bool a_show);
    void SetPlaceState(int a_place, int a_state);
    // Set the places nobody has joined waiting for a chooser
    void SetEmptyPlacesWaiting();
    void SetRemainingPlacesWaiting();
    // Picks who chooses for the computer and says so in the waiting places
    void UpdateChooserPrompts();
    void ReadProfile();
    void WriteProfile();
    // Writes the places to the profile and goes on to the level select
    void GoToLevelSelect();
    void SetupImage(TextureWidget* a_widget, const char* a_texture, const float* a_uv,
                    int a_justify, bool a_useLayout, int a_addressMode, float a_positionX,
                    float a_positionY, float a_width, float a_height);
    // A character's portrait's texture (the one going out if a_isOut), by name or number
    void GetPortraitTextureByName(const char* a_name, char* a_texture, bool a_isOut);
    void GetPortraitTexture(int a_character, char* a_texture, bool a_isOut);
    // The sound played when a character is picked
    void GetPromptSound(const char* a_name, char* a_sound);
    void GetCharacterName(int a_character, char* a_name);
    // The next (or previous) character no other place has
    int NextFreeCharacter(int a_place, bool a_isBackward);
    void StartBubbleSound();
    void StopBubbleSound();
    void PlaySound(const char* a_name, bool a_restore, bool a_pauseMusic, float a_time);
    // Backs out of the screen
    void Leave();

    // Has the first player who's joined choose for the computer
    void PickChooser();
    int GetChooser() const { return m_chooser; }

    int GetPhase() const { return m_phase; }

    /* 0x28 */ CharSelectPlace m_places[4];
    /* 0x1B8 */ int unk1B8;  // set to -1, never read
    /* 0x1BC */ int m_joinedCount;
    /* 0x1C0 */ int m_doneCount;
    /* 0x1C4 */ bool m_isEveryoneDone;  // everyone who joined
    /* 0x1C8 */ SoundInstance* m_bubbleSound;
    /* 0x1CC */ DisplayLayout* m_screen;
    /* 0x1D0 */ SBHUDisplayModule* m_hud;
    /* 0x1D4 */ String m_savedHeading;  // the heading text before
    /* 0x1D8 */ CharSelectInput m_input;
    /* 0x200 */ int m_characterSelectNumPlayers;  // how many humans play
    /* 0x204 */ int m_chooser;                    // the place choosing for the computer
    /* 0x208 */ bool m_wasHeadingVisible;
    /* 0x209 */ bool unk209;  // set, never read
    /* 0x20A */ bool m_isEnabled;  // follows OnSetUpdateEnabled, never read
    /* 0x20B */ bool m_isEntered;
    /* 0x20C */ bool m_isLoaded;
    /* 0x20D */ bool m_isSetFromProfile;  // whether to set the places from the profile and go straight on
    /* 0x20E */ bool m_isDone;
    /* 0x20F */ unsigned char m_savedOverlayStyle;
    /* 0x210 */ unsigned char m_phase;
    /* 0x211 */ bool unk211;  // set to false, never read
    /* 0x214 */ int unk214;   // always -1 (the screen takes no input if it isn't)
};

// Gives the screen the HUD it's shown on
void ShowCharSelectModule(SBCharSelectModule* a_select, SBHUDisplayModule* a_hud);
// The callbacks of the skill menu
void OnChooseEasy(void* a_data);
void OnChooseMedium(void* a_data);
void OnChooseHard(void* a_data);

#endif
