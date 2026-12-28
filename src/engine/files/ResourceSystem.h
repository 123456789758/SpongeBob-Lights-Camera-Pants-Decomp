#ifndef ENGINE_RESOURCESYSTEM_H
#define ENGINE_RESOURCESYSTEM_H

// The file name is made up (the original's isn't known).
// The resources: files loaded by name through the loader of their type (ResourceSystem.cpp), the
// sets of them that objects take (ResourceSet.cpp), and the scripts' Resource and Signal. Resource
// and Signal are real names (script types), the other names are made up; the functions not named
// yet keep their address names.

#include "engine/EngineTypes.h"
#include "engine/util/SharedString.h"
#include "engine/util/LinkList.h"
#include "engine/files/ResourceTable.h"

class gmUserObject;
class gmMachine;
struct ResourceType;

enum ResourceState {
    RESOURCE_LOADED,
    RESOURCE_LOADING,
    RESOURCE_FAILED
};

// One file, loaded once however many take it. Once nobody does, it's kept until its type needs
// the memory.
struct ResourceFile : public ListLink {
    ~ResourceFile() {
        if (m_fileData != 0) {
            delete[] m_fileData;
        }
    }
    // 0x8006902C
    // Destructs it without freeing it
    void Destroy() { this->~ResourceFile(); }

    // Lets go of it
    bool Release();
    // The loaded data
    void* GetData();
    // The ResourceState
    int GetState();
    // Waits until it has loaded
    void WaitForLoad();
    // Takes it (back into use if it was unused)
    void AddRef();

    /* 0x08 */ ResourceFile* m_hashNext;
    /* 0x0C */ ResourceType* m_type;
    /* 0x10 */ unsigned int m_refCount;
    /* 0x14 */ void* m_data;
    /* 0x18 */ int m_size;  // of the data
    /* 0x1C */ String m_name;
    /* 0x20 */ int m_state;  // ResourceState
    // The whole file and its size, when it isn't read in pieces
    /* 0x24 */ char* m_fileData;
    /* 0x28 */ int m_fileDataSize;
    /* 0x2C */ const void* m_loaderArg;  // passed to the loader as the name, if not read in pieces
    // Reading in pieces: the bytes left to read from the disc, the file's size, the pieces read,
    // and how far the loader has got
    /* 0x30 */ unsigned int m_bytesLeft;
    /* 0x34 */ unsigned int m_fileSize;
    /* 0x38 */ int m_pieceCount;
    /* 0x3C */ unsigned int m_readPos;
    /* 0x40 */ int m_pieceSlot;  // the ReadPiece the loader thread starts with
    /* 0x44 */ unsigned int m_borrowCount;  // how many of m_refCount are borrows
    /* 0x48 */ int m_archiveOffset;
    /* 0x4C */ unsigned int m_discOrder;  // loads are queued in this order
    /* 0x50 */ bool m_isCancelled;
    /* 0x51 */ bool m_isInPieces;
};

// A type's loader and freer. The loader is given the file (a_streamed set: its first piece) and
// returns the data, with its size in a_size.
typedef void* (*ResourceLoadFunc)(void* a_streamed, void* a_buffer, int a_fileSize,
                                  const char* a_name, int* a_size);
typedef bool (*ResourceFreeFunc)(void* a_data);

// A type of resource: its files' extension, loaders and memory budget. Past the budget, unused
// ones are freed, oldest first.
struct ResourceType {
    ResourceType();
    ~ResourceType();
    void FreeAll();
    // False once there are no unused ones left
    bool FreeOldestUnused();
    bool Free(ResourceFile* a_resource);
    void StartLoading(ResourceFile* a_resource);
    void FinishLoading(ResourceFile* a_resource);
    // Frees unused ones while over the budget
    void MakeRoom();

    /* 0x00 */ String m_name;
    /* 0x04 */ String m_extension;
    // Loads a file at once, and frees one (no type sets these two)
    /* 0x08 */ void* (*m_loadNow)(const char* a_name, const void* a_loaderArg, int* a_size);
    /* 0x0C */ void (*m_freeNamed)(const char* a_name, void* a_data, int a_size);
    /* 0x10 */ ResourceLoadFunc m_load;
    /* 0x14 */ bool (*m_free)(void* a_data, int a_size);
    /* 0x18 */ int m_id;  // lower ids load first, higher ids are freed first
    /* 0x1C */ unsigned char m_isStreamed;  // files are read in pieces
    // Bytes held by the ones in use, by all of them, and the budget
    /* 0x20 */ unsigned int m_usedSize;
    /* 0x24 */ unsigned int m_totalSize;
    /* 0x28 */ unsigned int m_maxSize;
    /* 0x2C */ LinkList m_used;
    /* 0x34 */ LinkList m_unused;  // newest first
    /* 0x3C */ LinkList m_beingLoaded;
};

// A buffer that a piece of a file is read into
struct ReadPiece {
    /* 0x00 */ ResourceFile* m_resource;  // NULL if free
    /* 0x04 */ unsigned int m_number;  // 0 for the file's first piece
    // Where it starts and ends in the file
    /* 0x08 */ unsigned int m_start;
    /* 0x0C */ unsigned int m_end;
    /* 0x10 */ unsigned int m_order;  // of the first pieces
    /* 0x14 */ char* m_buffer;
    /* 0x18 */ bool m_isRead;
};

// Registers a resource type (NULL if there are too many)
ResourceType* RegisterResourceType(const char* a_type, const char* a_extension, int a_isStreamed, int a_id,
                                   ResourceLoadFunc a_load, ResourceFreeFunc a_free, int a_maxSize);
// The type with the given name, and with the given id
ResourceType* FindResourceType(const char* a_type);
ResourceType* GetResourceType(int a_id);
// Takes the resource with the given name, starting to load it if it's new (NULL if it can't)
ResourceFile* LoadResource(const char* a_name, const void* a_loaderArg);
ResourceFile* LoadResourceOfType(const char* a_name, ResourceType* a_type, const void* a_loaderArg);
// Frees the unused resources
void FreeUnusedResources(int a_unused);
// Reads the next a_size bytes of the file being loaded, returning how many were
unsigned int ReadLoadData(int a_size, void* a_dest);
// While set, new loads go ahead of the queued ones
void SetPriorityLoading(bool a_first);
// The resource with the given name, if something has it (else NULL)
ResourceFile* FindResource(const char* a_name);
// Borrows a resource that something has (NULL if none does), and returns it
ResourceFile* BorrowResource(const char* a_name);
void ReturnResource(ResourceFile* a_resource);

// What a set of resources is made of: its name, and its files' names and type ids
struct ResourceSetItem {
    /* 0x00 */ const char* m_name;
    /* 0x04 */ int m_typeId;
};
struct ResourceSetDesc {
    /* 0x00 */ const char* m_name;
    /* 0x04 */ unsigned int m_count;  // how many items
    /* 0x08 */ ResourceSetItem* m_items;
};

// One resource of a set
struct ResourceSetEntry {
    /* 0x00 */ ResourceFile* m_resource;
    /* 0x04 */ bool m_isDone;  // loaded or failed
};

class ResourceUser;

// A set of resources, loaded while any of its users wants it
struct ResourceSet : public ListLink {
    ResourceSet();
    ResourceSet(ResourceSetDesc* a_desc);
    ~ResourceSet();
    // Sets what it's made of (false if it has users)
    bool SetDesc(void* a_desc);
    // Returns 1 while it's loading
    int Update();
    bool Unload();
    // A user takes the set, drops it, wants it loaded, and no longer does
    bool AddUser(ResourceUser* a_user);
    void RemoveUser(ResourceUser* a_user);
    void StartUser(ResourceUser* a_user);
    void StopUser(ResourceUser* a_user);
    // Starts loading the resources
    void Load();
    // The data of the i'th resource (NULL if none)
    void* GetData(int a_index);

    /* 0x08 */ LinkList* m_loadingList;  // the list the set is on while loading
    // The users: idle, waiting for it to load, and having it
    /* 0x0C */ LinkList m_idleUsers;
    /* 0x14 */ LinkList m_waitingUsers;
    /* 0x1C */ LinkList m_loadedUsers;
    /* 0x24 */ Array<ResourceSetEntry> m_entries;
    /* 0x34 */ ResourceSetDesc* m_desc;
    /* 0x38 */ bool m_isStarted;
    /* 0x39 */ bool m_isLoaded;
};

// Base of what takes a set of resources (game objects, the animation controller)
class ResourceUser : public ListLink {
public:
    ResourceUser();
    virtual ~ResourceUser();
    // Called once the resources have loaded
    virtual void OnLoaded();
    // 0x8001E370
    virtual void OnPostLoaded() {}
    // Takes a set, and drops it
    void TakeResources(ResourceSet* a_set);
    void DropResources();
    // Starts wanting the set loaded, and stops
    bool LoadResources();
    bool UnloadResources();
    // Makes the calls that m_deferOnLoaded held back
    void RunDeferredOnLoaded();
    // The index of the resource with the given name (-1 if none), and the name of the i'th
    int FindResourceIndex(const char* a_name);
    const char* GetResourceName(int a_index);
    // The data of the i'th resource, and of the one with the given name
    void* GetResourceData(int a_index);
    void* FindResourceData(const char* a_name);

    /* 0x0C */ ResourceSet* m_resourceSet;  // the set
    /* 0x10 */ bool m_isLoaded;  // it has loaded
    /* 0x11 */ bool m_deferOnLoaded;  // hold back the calls above
};

// The scripts' handle on a resource
class Resource {  // real (script)
public:
    void operator delete(void* a_memory);
    Resource() {
        m_userObject = 0;
        m_name = "";
    }
    ~Resource() {}
    // Destructs and frees it
    virtual void Destroy();

    /* 0x04 */ String m_name;
    /* 0x08 */ gmUserObject* m_userObject;
};

// What scripts can wait on
class Signal {  // real (script)
public:
    Signal() {
        m_userObject = 0;
        m_reason = "unknown";
    }
    ~Signal();
    // 0x8001E374
    // The last signal sent; named after the script's Reason()
    virtual const char* Reason() { return m_reason.m_chars; }
    // The user object, made when first needed
    gmUserObject* GetUserObject();
    // Sends a signal to the waiting scripts
    void Send(const char* a_signal);
    // Forgets the user object
    void ClearUserObject();

    /* 0x04 */ gmUserObject* m_userObject;
    /* 0x08 */ int unk8;  // never used
    /* 0x0C */ String m_reason;
};

// Makes the script machine with every binding, and frees it
gmMachine* BindEngineLib(int a_debug, int a_memoryUsage);
void FreeScriptMachine(gmMachine* a_machine);
// Registers the scripts' loader
void RegisterScriptLoader();

#endif
