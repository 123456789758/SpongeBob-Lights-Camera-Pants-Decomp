#ifndef GAME_SBSCREENFXMODULE_H
#define GAME_SBSCREENFXMODULE_H

#include "engine/objects/parts/Module.h"
#include "engine/files/ResourceSystem.h"
#include "engine/util/SharedString.h"

// The file name is made up (the original's isn't known).
// Flash movies (SBScreenFxModule.cpp): a movie being played and the system that runs them. FlashInstance
// is real (a script type); the other names are made up. Unknown things keep their address names.

class gmMachine;
class gmUserObject;
struct FlashMaestro;

// A flash movie being played
class FlashInstance : public ListLink {  // real (script)
public:
    FlashInstance();
    ~FlashInstance();
    void SendSignal();
    bool CreateMaestro();
    void Play();
    bool Update(float a_dt);
    // RenderWare's player of the movie (NULL until the file has loaded)
    FlashMaestro* GetMaestro() { return static_cast<FlashMaestro*>(m_maestro); }
    Array<ResourceSetItem>& GetFiles() { return m_fileItems; }
    // Loads the file into a resource set of its own
    void LoadFile(const char* a_name) {
        ResourceSetItem item = {0, 10};  // 10: the flash type's id
        item.m_name = a_name;
        GetFiles().Add(item);
        m_fileSetDesc.m_name = "";
        m_fileSetDesc.m_items = m_fileItems.m_data;
        m_fileSetDesc.m_count = m_fileItems.m_size;
        m_fileSet.SetDesc(&m_fileSetDesc);
        m_resources.TakeResources(&m_fileSet);
        m_resources.LoadResources();
    }

    /* 0x08 */ String m_name;
    /* 0x0C */ bool m_drawOnce;    // draw one more frame after it stopped
    /* 0x0D */ bool m_isPlaying;
    /* 0x0E */ bool m_loadFailed;
    /* 0x10 */ void* m_maestro;
    /* 0x14 */ gmUserObject* m_userObject;
    /* 0x18 */ ResourceSet m_fileSet;
    /* 0x54 */ ResourceUser m_resources;
    /* 0x68 */ ResourceSetDesc m_fileSetDesc;
    /* 0x74 */ Array<ResourceSetItem> m_fileItems;
};

// The flash system, which holds the movies
class SBScreenFxModule : public Module {
public:
    SBScreenFxModule();
    virtual ~SBScreenFxModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    FlashInstance* ScreenFxCreate(const char* a_name);
    void DestroyAll();
    // Whether any movie is playing
    bool IsPlaying();

    /* 0x18 */ LinkList m_flashes;
};

// Registers the "flash" resource type
void RegisterFlashFileType();
void BindFlashInstanceLib(gmMachine* a_machine);
void FlashInstanceGCDestruct(gmMachine* a_machine, gmUserObject* a_object, unsigned int a_mark);

#endif
