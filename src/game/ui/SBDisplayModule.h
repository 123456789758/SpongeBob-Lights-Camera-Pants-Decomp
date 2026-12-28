#ifndef GAME_SBDISPLAYMODULE_H
#define GAME_SBDISPLAYMODULE_H

// The file name is made up (the original's isn't known).
// SBDisplayModule (SBDisplayModule.cpp, its script functions in SBDisplayModuleLib.cpp): the module
// that keeps the layouts by name, shows one at a time and is the view they're drawn in.
// SBDisplayModule is real (a script comment); the other names are made up. Unknown things keep their
// address names.

#include "engine/objects/GameObject.h"
#include "engine/world/LevelModule.h"
#include "engine/files/ResourceSystem.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/ui/DisplayLayout.h"
#include "gmVariable.h"

class gmMachine;
class gmUserObject;

class SBDisplayModule : public Module, public ModuleList, public Signal {  // real (script comment)
public:
    SBDisplayModule();
    virtual ~SBDisplayModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    virtual bool IsHUD();
    // Sets every layout's widgets up
    virtual bool InitLayouts();
    // Makes a layout and adds it
    virtual DisplayLayout* AddLayout(const String& a_name, const String& a_back);
    virtual bool InsertLayout(DisplayLayout* a_layout, const String& a_back);
    // Deletes the layout of that name
    virtual bool RemoveLayout(const String& a_name);
    virtual bool RemoveAllLayouts();
    // Makes the layouts of a file
    virtual bool LoadXML(const char* a_file);
    // The layout with that name
    virtual DisplayLayout* GetLayout(const String& a_name);  // real (script comment)
    // Shows the layout with that name
    virtual bool SetActiveLayout(const String& a_name);
    // The back layout of layouts made from files
    virtual void SetExitLayout(const String& a_name);
    // Sets the view's size
    virtual void SetResolution(const Vector2* a_size);
    // 0x80198F68
    virtual void GetResolution(Vector2* a_size) const { *a_size = m_resolution; }
    // 0x80198F34
    // The view's width (GetHeight and the two aspect ratios follow)
    virtual float GetWidth() {
        Vector2 size;
        GetResolution(&size);
        return size.x;
    }
    virtual float GetHeight();
    virtual float GetAspectRatio();
    virtual float GetScreenAspect();
    // Whether widgets are drawn at depths
    virtual bool UsesWidgetDepth();
    // Whether every layout has loaded
    virtual bool CheckLoaded();

    // Its script object, made the first time
    gmUserObject* GetScriptObject();
    void ClearScriptObject();
    // Sets the matrix the layouts are drawn with
    void SetMatrix(const RwMatrixTag* a_matrix);
    // Moves a layout to another display module
    bool MoveLayout(const String& a_name, SBDisplayModule* a_other);
    // 0x801E82D4
    // The name a layout gets when none's given
    String GetDefaultLayoutName() { return String("Layout01"); }
    bool ShowDebugLevelSelect(bool a_on);
    void DeleteLayout(DisplayLayout* a_layout) {
        if (m_nextLayout == a_layout) {
            m_nextLayout = 0;
        }
        if (m_activeLayout == a_layout) {
            m_activeLayout = 0;
            if (m_nextLayout != 0) {
                m_activeLayout = m_nextLayout;
                m_nextLayout = 0;
            }
        }
        if (a_layout != 0) {
            delete a_layout;
        }
    }
    bool TryDeleteLayout(DisplayLayout* a_layout) {
        if (a_layout != 0) {
            DeleteLayout(a_layout);
            return true;
        }
        return false;
    }

    /* 0x34 */ StringKeyTable<DisplayLayout*> m_layouts;
    /* 0x40 */ Array<void (*)()> m_destroyCallbacks;  // called when it's destroyed
    /* 0x50 */ gmUserObject* m_scriptObject;
    /* 0x54 */ DisplayLayout* m_activeLayout;  // the one shown
    /* 0x58 */ DisplayLayout* m_nextLayout;  // the one to show next
    /* 0x5C */ String m_exitLayoutName;  // the back layout of layouts made from files
    /* 0x60 */ bool m_isLoaded;
    /* 0x70 */ Matrix m_matrix;
    /* 0xB0 */ Vector2 m_resolution;  // the view's size
    /* 0xB8 */ bool m_isDebugLevelSelectShown;
};

#endif
