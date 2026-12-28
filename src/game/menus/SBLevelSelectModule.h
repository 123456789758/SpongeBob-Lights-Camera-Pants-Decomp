#ifndef GAME_SBLEVELSELECTMODULE_H
#define GAME_SBLEVELSELECTMODULE_H

// The file name is made up (the original's isn't known).
// The mini-game select screen's module: the carousel of thumbnails, the clapper boards of a
// tournament's games and the talent scout's random pick. SBLevelSelectModule is made up, from the
// module's name in the game's strings; unknown things keep their address names.

#include "game/ui/SBDisplayModule.h"

class Camera;
class TextureWidget;
class TextWidget;
class SBHUDisplayModule;
class SpinnerWidget;
class MenuTreeWidget;
struct MiniGameInfo;

// A thumbnail of the carousel
struct LevelThumbnail {
    LevelThumbnail() : m_picture(0), m_padlock(0), m_border(0), m_goldFill(0) {}

    /* 0x00 */ TextureWidget* m_picture;  // of the game
    /* 0x04 */ TextureWidget* m_padlock;
    /* 0x08 */ TextureWidget* m_border;    // the highlight's
    /* 0x0C */ TextureWidget* m_goldFill;  // for tournaments
    /* 0x10 */ MiniGameInfo* m_game;
};

// A clapper board for a game picked for the tournament
struct ClapperBoard {
    // 0x802765B4
    ClapperBoard() : m_board(0), m_image(0), m_game(0) {}

    /* 0x00 */ TextureWidget* m_board;
    /* 0x04 */ TextureWidget* m_image;  // the game's picture on the board
    /* 0x08 */ MiniGameInfo* m_game;
};

// The magnifier over the middle thumbnail
struct SBLevelSelectModuleMagnifier {
    SBLevelSelectModuleMagnifier()
    {
        m_background = 0;
        m_pictures[0] = 0;
        m_pictures[1] = 0;
        m_padlocks[0] = 0;
        m_padlocks[1] = 0;
        m_shown = 0;
    }

    /* 0x00 */ TextureWidget* m_background;
    /* 0x04 */ TextureWidget* m_pictures[2];  // one shows while the other slides in
    /* 0x0C */ TextureWidget* m_padlocks[2];  // over the pictures
    /* 0x14 */ unsigned char m_shown;         // which of the two is shown
};

// The menu's widgets, and where its carousel is
struct SBLevelSelectModuleMenu {
    SBLevelSelectModuleMenu()
    {
        m_layout = 0;
        m_tree = 0;
        m_frame = 0;
        m_titleSpinner = 0;
        m_description = 0;
        m_firstThumbnail = 0;
        m_middleGame = 3;
        m_direction = 1;
        m_lastTreeState = String::EmptyString();
        m_highScoreLabel = 0;
        m_highScore = 0;
        m_scoutPrompt = 0;
        m_startPrompt = 0;
        m_storyPrompt = 0;
    }

    /* 0x00 */ DisplayLayout* m_layout;
    /* 0x04 */ MenuTreeWidget* m_tree;  // the carousel's menu
    /* 0x08 */ Array<LevelThumbnail*> m_thumbnails;
    /* 0x18 */ TextureWidget* m_frame;  // the highlight's
    /* 0x1C */ SpinnerWidget* m_titleSpinner;
    /* 0x20 */ Array<Widget*> m_titles;
    /* 0x30 */ Array<char*> m_pickedGames;  // for the tournament
    /* 0x40 */ ClapperBoard m_clapperBoards[5];
    /* 0x7C */ SBLevelSelectModuleMagnifier m_magnifier;  // over the middle thumbnail
    /* 0x94 */ TextWidget* m_description;
    /* 0x98 */ TextWidget* m_highScoreLabel;
    /* 0x9C */ TextWidget* m_highScore;
    /* 0xA0 */ TextWidget* m_scoutPrompt;  // for the talent scout's pick
    /* 0xA4 */ TextWidget* m_startPrompt;  // for starting the tournament
    /* 0xA8 */ TextWidget* m_storyPrompt;  // only in story mode
    /* 0xAC */ String m_lastTreeState;     // the menu's current item when last seen
    /* 0xB0 */ int m_firstThumbnail;       // the one at the left end
    /* 0xB4 */ int m_middleGame;           // index in m_games of the game in the middle
    /* 0xB8 */ unsigned char m_direction;  // which way the carousel turned (0 back, 1 on)
};

// The mini-game select's module ("LevelSelectModule")
class SBLevelSelectModule : public Module, public Signal {
public:
    // m_state
    enum {
        STATE_LEAVE,
        STATE_BROWSE,
        STATE_START_TOURNAMENT,
        STATE_SCOUT_PICK,   // turns a random number of times, then picks
        STATE_SCOUT_START,  // the talent scout begins
        STATE_SCOUT_SPIN,   // spins for a random time
        STATE_SCOUT_DONE,
        NUM_STATES,
    };
    // m_nextAction
    enum {
        NEXT_NONE,
        NEXT_IDLE,  // takes input
        NEXT_BUSY,
        NEXT_CHAR_SELECT,
        NEXT_FRONT_END,  // leaves without the characters chosen
        NEXT_PLAY,       // plays g_pickedGame
        NEXT_SLIDE,      // the carousel is turning
        NEXT_DONE,
    };
    // g_input's locks
    enum { PAD_LOCK = 0x80000 };

    SBLevelSelectModule();
    virtual ~SBLevelSelectModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    virtual void OnSetUpdateEnabled(bool a_isEnabled);
    virtual void OnSetDrawEnabled(bool a_show);

    // Takes the HUD to draw on
    void ShowLevelSelectModule(SBHUDisplayModule* a_hud);
    // Takes the last picked game back
    void UnpickGame();
    // Picks a game for the tournament
    void PickGame(MiniGameInfo* a_game);
    // Shows the "start the tournament" prompt if a game has been picked
    void UpdateStartPrompt();
    void SetState(int a_state);
    bool LoadResources();
    bool CreateWidgets();
    bool DeleteWidgets();
    // Lists the games that can be picked
    void BuildGameList();
    // The game at the index in m_games (NULL if the list is empty)
    MiniGameInfo* GetGame(int a_index);
    int GetGameCount() const { return m_games.m_size; }
    void SetupSprite(TextureWidget* a_sprite, const char* a_texture, float a_positionX,
                     float a_positionY, float* a_uv, float a_width, float a_height, int a_justify,
                     bool a_useLayout, int a_addressMode);
    // Plays a sound event of the level
    void PlaySound(const char* a_name, float a_time, bool a_restore, bool a_pauseMusic);
    void ShowCarousel();
    // Moves a thumbnail to the middle
    void CenterThumbnail(int a_index);
    // How long the pictures take to slide
    float GetSlideTime();
    // After a turn: moves the thumbnail that fell off one end to the other
    void LayoutCarousel(float a_dt);
    void SetNextGame(LevelThumbnail* a_item, int a_neighbour);
    void CreateThumbnail(LevelThumbnail* a_item, int a_index, const char* a_texture,
                         float a_positionX);
    bool CreateClapperBoards();
    void ShowClapperBoards(bool a_show);
    bool CreateClapperBoard(ClapperBoard* a_clapper, int a_index, float a_positionX,
                            float a_positionY);
    void StartTournament();
    // Turns the carousel back and on
    void TurnBack(float a_dt);
    void TurnForward(float a_dt);
    // Makes a game's title and adds it to the title spinner
    void AddTitle(int a_index, int a_game, const char* a_titleTextId);
    // Runs the states that take time (true if one is running)
    bool UpdateTimedStates(float a_dt);
    // Moves the level's camera to the talent scout and back
    bool LookAtTalentScout();
    bool RestoreCamera();
    // Plays the talent scout's orb animations
    void StartScoutOrb();
    void EndScoutOrb();
    // Slides the magnified pictures
    bool SlideMagnifier(int a_from, int a_to, int a_direction);
    // Locks the other players' pads out, or lets them back in
    void LockOtherPads(bool a_lock);
    bool IsInputHeld();

    int GetState() const { return m_state; }
    int GetNextAction() const { return m_nextAction; }

    /* 0x028 */ SBLevelSelectModuleMenu m_menu;
    /* 0x0E4 */ SBHUDisplayModule* m_hud;
    /* 0x0E8 */ String unkE8;              // set to "", never read
    /* 0x0EC */ Array<int> m_games;        // the games that can be picked
    /* 0x0FC */ GameObjectHandle m_cameraHandle;    // the level's camera
    /* 0x100 */ Camera* m_previousCamera;  // what the camera was looking through
    /* 0x104 */ int m_savedPadLock;        // the pads' lock to put back (-1 if none)
    /* 0x108 */ int m_randomTurns;         // how many turns the scout's pick makes
    /* 0x10C */ int m_turnCount;           // turns made so far
    /* 0x110 */ int m_choosingPad;         // the pad choosing (-1 if any)
    /* 0x114 */ float m_confirmTimer;
    /* 0x118 */ float m_stepTimer;
    /* 0x11C */ float m_stateTimer;
    /* 0x120 */ float m_spinDuration;  // how long the scout's spin lasts
    /* 0x124 */ bool unk124;           // set to true, never read
    /* 0x125 */ bool m_isEnabled;      // follows OnSetUpdateEnabled, never read
    /* 0x126 */ bool m_isShown;
    /* 0x127 */ bool m_isStarted;
    /* 0x128 */ bool m_takesInput;
    /* 0x129 */ bool m_isSpinningBack;          // the scout's spin direction
    /* 0x12A */ bool m_isCameraMoved;
    /* 0x12B */ bool m_hasFewEnoughPlayers;     // for the game in the middle
    /* 0x12C */ bool m_arePadsLocked;
    /* 0x12D */ unsigned char m_savedOverlayStyle;  // the HUD overlay's style to put back
    /* 0x12E */ char m_nextAction;
    /* 0x12F */ char m_state;
};

#endif
