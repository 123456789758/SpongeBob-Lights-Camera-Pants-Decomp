// The file name is real (from an error message).
// Loading of resources (files, by name) on a thread of their own, keeping them while something has
// them, and the scripts' Resource. SysLoadResource and Resource's script functions' names are real
// (scripts), the other names made up; the functions not named yet keep their address names.
#include "engine/files/ResourceSystem.h"
#include "engine/files/Streams.h"
#include "engine/objects/parts/Module.h"
#include "engine/util/Clock.h"
#include "game/system/ResetAndDisc.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "dolphin/os.h"
#include <new>
#include "dolphin/vi.h"
#include "engine/files/RwStreamTypes.h"
#include "engine/macros.h"
#include <string.h>

extern "C" {
void fn_8030A9F0(int on);
}

enum {
    MAX_TYPES = 12,
    PIECE_SIZE = 0x40000  // files read in pieces are read this much at a time
};

struct ResourceLoader {
    ResourceLoader() : m_typeCount(0), m_resources(0x100) {
        memset(m_typesById, 0, sizeof(m_typesById));
        m_request = 0;
        m_reading = 0;
        m_loading = 0;
        m_load = 0;
        m_mainThread = 0;
        m_oldRetraceCallback = 0;
        m_isBusy = false;
        m_sortBarrier = 0;
        m_onLoaded = 0;
        m_isPriority = false;
        m_bufferLentCount = 0;
    }
    ~ResourceLoader();
    // Frees the unused resources of the types with higher ids
    void FreeLaterTypes(ResourceType* a_type);

    /* 0x00 */ unsigned int m_typeCount;
    /* 0x04 */ ResourceType m_types[MAX_TYPES];
    /* 0x334 */ ResourceType* m_typesById[MAX_TYPES];
    /* 0x364 */ ResourceTable<ResourceFile> m_resources;
    /* 0x370 */ ResourceFile* m_reading;  // being read from the disc
    // The resources to load, and those to load first
    /* 0x374 */ LinkList m_queue;
    /* 0x37C */ LinkList m_priorityQueue;
    /* 0x384 */ bool m_isPriority;  // new loads go in m_priorityQueue
    /* 0x388 */ ArchiveFile m_file;
    /* 0x3A4 */ unsigned int m_request;  // the disc read going on (0 if none)
    /* 0x3A8 */ ReadPiece m_pieces[4];
    /* 0x418 */ unsigned int m_nextPieceOrder;
    // The resource the loader thread is loading, and its loader
    /* 0x41C */ ResourceFile* m_loading;
    /* 0x420 */ ResourceLoadFunc m_load;
    /* 0x424 */ OSThread* m_mainThread;
    /* 0x428 */ OSThread m_thread;
    /* 0x740 */ OSThreadQueue m_threadQueue;
    /* 0x748 */ VIRetraceCallback m_oldRetraceCallback;
    /* 0x74C */ bool m_isBusy;  // there's something to load
    /* 0x750 */ ResourceFile* m_sortBarrier;  // later loads are queued behind this one
    /* 0x754 */ void (*m_onLoaded)(ResourceFile* a_resource);  // never set
    /* 0x758 */ int m_bufferLentCount;  // the read buffer is lent out, so nothing is loaded
};

ResourceLoader* g_resourceLoader;
// Between the main thread and the loader thread
volatile bool g_loaderWaiting;  // the loader thread can't go on for now
volatile bool g_loaderRun;      // the loader thread may run
volatile bool g_frameOver;      // set at the retrace
volatile bool g_loaderPaused;   // the loader thread stopped for the new frame

// The loader thread's stack, and the buffer for the pieces (the disc reads to multiples of 32)
unsigned char g_loaderStack[0x4000] ATTRIBUTE_ALIGN(32);
char g_readBufferMemory[4 * PIECE_SIZE] ATTRIBUTE_ALIGN(32);
// The stream the loaders read through
RwStreamCustom g_resourceStream;

extern gmMachine* g_scriptMachine;
extern int g_frameInterval;

int UpdateResourceLoading();

// 0x80065254
// The loader thread: turns what has been read into the resource's data
static void* LoaderThread(void* a_unused) {
    while (true) {
        while (!g_loaderRun) {
            OSWakeupThread(&g_resourceLoader->m_threadQueue);
            OSSleepThread(&g_resourceLoader->m_threadQueue);
        }
        if (g_resourceLoader->m_load != 0) {
            ResourceFile* resource = g_resourceLoader->m_loading;
            if (resource->m_type->m_isStreamed) {
                if (!resource->m_isCancelled) {
                    g_resourceLoader->m_loading->m_data = g_resourceLoader->m_load(
                        (void*)1, g_resourceLoader->m_pieces[resource->m_pieceSlot].m_buffer, resource->m_fileSize,
                        resource->m_name.m_chars, &resource->m_size);
                } else {
                    resource->m_data = 0;
                    g_resourceLoader->m_loading->m_size = 0;
                }
            } else {
                g_resourceLoader->m_loading->m_data =
                    resource->m_type->m_load(0, resource->m_fileData, resource->m_fileDataSize,
                                             (const char*)resource->m_loaderArg, &resource->m_size);
            }
            g_resourceLoader->m_load = 0;
        }
        g_loaderWaiting = true;
        OSWakeupThread(&g_resourceLoader->m_threadQueue);
        OSSleepThread(&g_resourceLoader->m_threadQueue);
    }
}

// 0x80065364
// Marks each frame's end for the loader (every other retrace if g_frameInterval is 2)
static void TickLoaderThread(u32 a_retraceCount) {
    static bool s_skipTick = true;
    if (g_frameInterval == 2) {
        if (s_skipTick) {
            s_skipTick = false;
            return;
        }
        s_skipTick = true;
    }
    if (g_resourceLoader->m_oldRetraceCallback != 0) {
        g_resourceLoader->m_oldRetraceCallback(a_retraceCount);
    }
    g_frameOver = true;
}

char* g_readBuffer;
gmType GM_RESOURCE;

int UpdateLoading();

// 0x800653E4
// Runs the loading for up to a frame (true while there's more to load)
int UpdateResourceLoading() {
    if (g_resourceLoader->m_bufferLentCount != 0) {
        //! @bug: inverted: with the buffer lent and nothing queued this says there is more to load,
        //! and the loop in ShutdownResourceSystem (shutdown) would never end. Nothing uses this: the
        //! game only shuts down if its first level can't be loaded
#if FIX_BUGS
        if (!g_resourceLoader->m_queue.IsEmpty())
#else
        if (g_resourceLoader->m_queue.IsEmpty())
#endif
        {
            return 1;
        }
        return 0;
    }
    int more = UpdateLoading();
    fn_8030A9F0(0);
    g_frameOver = false;
    g_loaderPaused = false;
    do {
        g_loaderWaiting = false;
        g_loaderRun = true;
        while (!g_loaderPaused && !g_loaderWaiting) {
            OSWakeupThread(&g_resourceLoader->m_threadQueue);
            OSSleepThread(&g_resourceLoader->m_threadQueue);
        }
        g_loaderRun = false;
    } while (!g_frameOver && UpdateLoading());
    fn_8030A9F0(1);
    return more;
}

// 0x800654BC
// Starts the resource loader
void InitResourceSystem() {
    ResourceLoader* loader = new ResourceLoader;
    g_resourceLoader = loader;
#if FASTER_LOADING
    loader->m_file.m_useDiscCache = true;  // unlike the films'
#endif
    OSInitThreadQueue(&loader->m_threadQueue);
    g_resourceLoader->m_mainThread = OSGetCurrentThread();
    OSPriority priority = OSGetThreadPriority(g_resourceLoader->m_mainThread);
    if (!OSCreateThread(&g_resourceLoader->m_thread, LoaderThread, 0, g_loaderStack + sizeof(g_loaderStack),
                        sizeof(g_loaderStack), priority, 1)) {
        OSPanic("ResourceSystem.cpp", 0x2B0, "Could not initialise async loader thread!\n");
    }
    OSResumeThread(&g_resourceLoader->m_thread);
    g_resourceLoader->m_oldRetraceCallback = VISetPostRetraceCallback(TickLoaderThread);
    g_readBuffer = g_readBufferMemory;
    for (int i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
        g_resourceLoader->m_pieces[i].m_buffer = g_readBuffer + i * PIECE_SIZE;
        g_resourceLoader->m_pieces[i].m_resource = 0;
        g_resourceLoader->m_pieces[i].m_isRead = false;
        g_resourceLoader->m_pieces[i].m_number = 0;
    }
    g_resourceLoader->m_nextPieceOrder = 0;
}

// 0x800656C8
ResourceType::~ResourceType() {
    FreeAll();
}

// 0x80065730
ResourceType::ResourceType() {
    m_loadNow = 0;
    m_freeNamed = 0;
    m_load = 0;
    m_free = 0;
    m_usedSize = 0;
    m_totalSize = 0;
    m_maxSize = 0;
}

void FreeResources(ResourceType* a_type);

static inline ResourceFile* FirstResource(const LinkList& a_list) {
    return static_cast<ResourceFile*>(a_list.m_next);
}

// 0x800657A8
// Stops the resource loader, freeing everything
void ShutdownResourceSystem() {
    while (!g_resourceLoader->m_queue.IsEmpty()) {
        ResourceFile* resource = FirstResource(g_resourceLoader->m_queue);
        resource->m_type->StartLoading(resource);
        resource->m_state = 2;
        resource->m_type->FinishLoading(resource);
    }
    while (!g_resourceLoader->m_priorityQueue.IsEmpty()) {
        ResourceFile* resource = FirstResource(g_resourceLoader->m_priorityQueue);
        resource->m_type->StartLoading(resource);
        resource->m_state = 2;
        resource->m_type->FinishLoading(resource);
    }
    Stopwatch timer;
    while (UpdateResourceLoading()) {
        timer.Restart();
        while (timer.Elapsed() < 0.033333335f) {
        }
        WaitForDisc(timer.Elapsed());
    }
    VISetPostRetraceCallback(g_resourceLoader->m_oldRetraceCallback);
    g_resourceLoader->m_oldRetraceCallback = 0;
    OSCancelThread(&g_resourceLoader->m_thread);
    for (unsigned int i = 0; i < g_resourceLoader->m_typeCount; i++) {
        FreeResources(&g_resourceLoader->m_types[i]);
    }
    if (g_resourceLoader != 0) {
        delete g_resourceLoader;
        g_resourceLoader = 0;
    }
}

// 0x800659F0
// Lets go of it: once nobody has it, it's kept with the unused ones (or freed, if it failed)
static void ReleaseResource(ResourceFile* a_resource) {
    if (--a_resource->m_refCount == 0) {
        if (a_resource->m_state != 1) {
            Unlink(a_resource);
            if (a_resource->m_state == 2) {
                a_resource->m_type->Free(a_resource);
                return;
            }
            a_resource->m_type->m_unused.PushFront(a_resource);
            a_resource->m_type->m_usedSize -= a_resource->m_size;
        }
        if (a_resource->m_type->m_totalSize > a_resource->m_type->m_maxSize) {
            g_resourceLoader->FreeLaterTypes(a_resource->m_type);
            while (a_resource->m_type->m_totalSize > a_resource->m_type->m_maxSize &&
                   a_resource->m_type->FreeOldestUnused()) {
            }
        }
    }
}

inline void ResourceType::MakeRoom() {
    if (m_totalSize > m_maxSize) {
        g_resourceLoader->FreeLaterTypes(this);
        while (m_totalSize > m_maxSize && FreeOldestUnused()) {
        }
    }
}

// 0x80065AD8
// Makes the resource with the given name, and queues it to be loaded
ResourceFile* CreateResource(ResourceType* a_type, const char* a_name, ResourceType* a_unused,
                             const void* a_loaderArg) {
    ResourceFile* resource = (ResourceFile*)MemAlloc(sizeof(ResourceFile), 0);
    new (resource) ResourceFile;
    resource->m_prev = 0;
    resource->m_next = 0;
    resource->m_data = 0;
    resource->m_size = 0;
    resource->m_type = a_type;
    resource->m_name = a_name;
    resource->m_refCount = 1;
    resource->m_loaderArg = 0;
    resource->m_fileData = 0;
    resource->m_state = 2;
    resource->m_borrowCount = 0;
    resource->m_isCancelled = false;
    resource->m_isInPieces = false;
    g_resourceLoader->m_isBusy = true;
    a_type->MakeRoom();
    g_resourceLoader->m_resources.Add(resource);
    if (a_type->m_loadNow != 0) {
        // Loaded at once
        resource->m_data = a_type->m_loadNow(a_name, a_loaderArg, &resource->m_size);
        if (resource->m_data == 0) {
            resource->Destroy();
            MemFree(resource);
            return 0;
        }
        resource->m_state = 0;
        a_type->m_usedSize += resource->m_size;
        a_type->m_totalSize += resource->m_size;
        a_type->m_used.PushFront(resource);
        a_type->MakeRoom();
        return resource;
    }
    // Queued by type id, then by place on the disc
    resource->m_state = 1;
    resource->m_loaderArg = a_loaderArg;
    resource->m_archiveOffset = GetFileDiscOrder(resource->m_name.m_chars, &resource->m_discOrder);
    if (!g_resourceLoader->m_isPriority) {
        ListLink* it = g_resourceLoader->m_queue.m_next;
        if (g_resourceLoader->m_queue.m_next == &g_resourceLoader->m_queue) {
            g_resourceLoader->m_queue.PushBack(resource);
        } else {
            if (g_resourceLoader->m_sortBarrier != 0) {
                it = g_resourceLoader->m_sortBarrier->m_next;
            }
            // Goes before the first one that should load later
            for (; it != &g_resourceLoader->m_queue; it = it->m_next) {
                if (resource->m_type->m_id > static_cast<ResourceFile*>(it)->m_type->m_id) {
                    continue;
                }
                while (it != &g_resourceLoader->m_queue &&
                       resource->m_discOrder > static_cast<ResourceFile*>(it)->m_discOrder &&
                       resource->m_type->m_id == static_cast<ResourceFile*>(it)->m_type->m_id) {
                    it = it->m_next;
                }
                if (it != &g_resourceLoader->m_queue) {
                    resource->m_next = it;
                    resource->m_prev = it->m_prev;
                    resource->m_prev->m_next = resource;
                    resource->m_next->m_prev = resource;
                }
                break;
            }
            if (it == &g_resourceLoader->m_queue) {
                g_resourceLoader->m_queue.PushBack(resource);
            }
        }
    } else {
        ListLink* it = g_resourceLoader->m_priorityQueue.m_next;
        if (g_resourceLoader->m_priorityQueue.m_next == &g_resourceLoader->m_priorityQueue) {
            g_resourceLoader->m_priorityQueue.PushBack(resource);
        } else {
            for (; it != &g_resourceLoader->m_priorityQueue; it = it->m_next) {
                if (resource->m_type->m_id > static_cast<ResourceFile*>(it)->m_type->m_id) {
                    continue;
                }
                while (it != &g_resourceLoader->m_priorityQueue &&
                       resource->m_discOrder > static_cast<ResourceFile*>(it)->m_discOrder &&
                       resource->m_type->m_id == static_cast<ResourceFile*>(it)->m_type->m_id) {
                    it = it->m_next;
                }
                if (it != &g_resourceLoader->m_priorityQueue) {
                    resource->m_next = it;
                    resource->m_prev = it->m_prev;
                    resource->m_prev->m_next = resource;
                    resource->m_next->m_prev = resource;
                }
                break;
            }
            if (it == &g_resourceLoader->m_priorityQueue) {
                g_resourceLoader->m_priorityQueue.PushBack(resource);
            }
        }
    }
    return resource;
}

// 0x80065ECC
bool ResourceType::Free(ResourceFile* a_resource) {
    if (a_resource->m_refCount != 0) {
        m_usedSize -= a_resource->m_size;
    }
    m_totalSize -= a_resource->m_size;
    // Forgets the pieces read of it
    for (int i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
        if (g_resourceLoader->m_pieces[i].m_resource == a_resource) {
            g_resourceLoader->m_pieces[i].m_resource = 0;
        }
    }
    Unlink(a_resource);
    g_resourceLoader->m_resources.Remove(a_resource);
    if (m_freeNamed != 0) {
        m_freeNamed(a_resource->m_name.CStr(), a_resource->m_data, a_resource->m_size);
    } else if (m_free != 0) {
        m_free(a_resource->m_data, a_resource->m_size);
    }
    a_resource->Destroy();
    MemFree(a_resource);
    return true;
}

// 0x80066018
void ResourceType::FreeAll() {
    for (ListLink* link = m_unused.m_next; link != &m_unused; link = m_unused.m_next) {
        Free(static_cast<ResourceFile*>(link));
    }
    for (ListLink* link = m_used.m_next; link != &m_used; link = m_used.m_next) {
        Free(static_cast<ResourceFile*>(link));
    }
}

// 0x800662A8
bool ResourceType::FreeOldestUnused() {
    if (m_unused.IsEmpty()) {
        return false;
    }
    ListLink* link = m_unused.PopBack();
    Free(static_cast<ResourceFile*>(link));
    return m_unused.IsEmpty() == false;
}

// 0x80066448
void ResourceType::StartLoading(ResourceFile* a_resource) {
    if (a_resource == g_resourceLoader->m_sortBarrier) {
        g_resourceLoader->m_sortBarrier = 0;
    }
    Unlink(a_resource);
    m_beingLoaded.PushBack(a_resource);
}

// 0x80066498
void ResourceType::FinishLoading(ResourceFile* a_resource) {
    Unlink(a_resource);
    if (a_resource->m_refCount == 0) {
        if (a_resource->m_state == 2) {
            Free(a_resource);
            return;
        }
        m_unused.PushFront(a_resource);
        if (a_resource->m_state == 0) {
            m_totalSize += a_resource->m_size;
        }
    } else {
        m_used.PushFront(a_resource);
        if (a_resource->m_state == 0) {
            m_totalSize += a_resource->m_size;
            m_usedSize += a_resource->m_size;
        }
    }
    MakeRoom();
    if (g_resourceLoader->m_onLoaded != 0) {
        g_resourceLoader->m_onLoaded(a_resource);
    }
}

// 0x80066864
ResourceLoader::~ResourceLoader() {}

// 0x800668E0
// Moves the disc reads on (true while there's more to do)
int UpdateLoading() {
    g_resourceLoader->m_isBusy = true;
    if (g_resourceLoader->m_load == 0) {
        if (g_resourceLoader->m_loading != 0) {
            ResourceFile* resource = g_resourceLoader->m_loading;
            if (resource->m_data == 0) {
                resource->m_state = 2;
                g_resourceLoader->m_loading->m_size = 0;
                if (g_resourceLoader->m_reading == g_resourceLoader->m_loading) {
                    g_resourceLoader->m_reading = 0;
                }
            } else {
                resource->m_state = 0;
            }
            for (int i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
                if (g_resourceLoader->m_pieces[i].m_resource == g_resourceLoader->m_loading) {
                    g_resourceLoader->m_pieces[i].m_resource = 0;
                }
            }
            g_resourceLoader->m_loading->m_type->FinishLoading(g_resourceLoader->m_loading);
            g_resourceLoader->m_loading = 0;
        } else {
            // The oldest resource whose first piece has been read goes to the loader thread next
            int best = -1;
            unsigned int order = g_resourceLoader->m_nextPieceOrder + 1;
            for (int i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
                ReadPiece* piece = &g_resourceLoader->m_pieces[i];
                if (piece->m_resource != 0 && piece->m_isRead && piece->m_number == 0 && piece->m_order < order) {
                    best = i;
                    order = piece->m_order;
                }
            }
            if (best >= 0) {
                g_resourceLoader->m_load = g_resourceLoader->m_pieces[best].m_resource->m_type->m_load;
                g_resourceLoader->m_loading = g_resourceLoader->m_pieces[best].m_resource;
                g_resourceLoader->m_loading->m_pieceSlot = best;
            }
        }
    }
    bool reading = false;
    for (int i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
        if (g_resourceLoader->m_pieces[i].m_resource != 0) {
            reading = true;
        }
    }
    ResourceFile* resource = g_resourceLoader->m_reading;
    if (resource == 0 && g_resourceLoader->m_queue.IsEmpty() && g_resourceLoader->m_priorityQueue.IsEmpty()) {
        // Still busy if the loader thread is, or pieces are being read
        int more = 0;
        if (g_resourceLoader->m_load != 0) {
            more = 1;
        } else if (reading) {
            more = 1;
        }
        if (!more) {
            g_resourceLoader->m_isBusy = false;
        }
        return more;
    }
    if (g_resourceLoader->m_request != 0) {
        char status[16];
        int state = g_resourceLoader->m_file.CheckRead(g_resourceLoader->m_request, status);
        if (state == 1) {
            return 1;
        }
        if (state == 2 || state == 3) {
            g_resourceLoader->m_file.Close();
            g_resourceLoader->m_request = 0;
            if (resource != 0) {
                if (resource->m_type->m_isStreamed) {
                    for (int i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
                        ReadPiece* piece = &g_resourceLoader->m_pieces[i];
                        if (piece->m_resource == resource && !piece->m_isRead) {
                            piece->m_isRead = true;
                            break;
                        }
                    }
                } else {
                    //! @bug: m_reading stays set and m_bytesLeft was never set, so it can go on to
                    //! read the file in pieces (nothing uses this: every type reads in pieces)
                    resource->m_data = resource->m_type->m_load(0, resource->m_fileData, resource->m_fileDataSize,
                                                                (const char*)resource->m_loaderArg, &resource->m_size);
                    resource->m_type->FinishLoading(resource);
#if AVOID_UB || FIX_BUGS
                    // it's all read, but m_bytesLeft was never set, and it may have been freed
                    g_resourceLoader->m_reading = 0;
                    resource = 0;
                    reading = true;
#endif
                }
            }
        } else {
            g_resourceLoader->m_file.Close();
            g_resourceLoader->m_request = 0;
            if (g_resourceLoader->m_reading != 0) {
                g_resourceLoader->m_reading->m_state = 2;
                g_resourceLoader->m_reading->m_bytesLeft = 0;
                if (g_resourceLoader->m_reading->m_fileData != 0) {
                    delete[] g_resourceLoader->m_reading->m_fileData;
                    g_resourceLoader->m_reading->m_fileData = 0;
                }
                g_resourceLoader->m_reading->m_type->FinishLoading(g_resourceLoader->m_reading);
#if AVOID_UB || FIX_BUGS
                // nothing is left to read, and it may have been freed
                g_resourceLoader->m_reading = 0;
                resource = 0;
                reading = true;
#endif
            }
        }
        //! @bug: after a failed read of a resource nobody holds, FinishLoading has freed it, and
        //! the next line still reads it. Only after a failed read of the disc
        if (g_resourceLoader->m_reading != 0 && g_resourceLoader->m_reading->m_bytesLeft < 1) {
            // It's all been read
            reading = true;
            g_resourceLoader->m_reading = 0;
        } else if (resource != 0) {
            // A free piece to read the next part into
            int i;
            ReadPiece* piece;
            for (i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
                piece = &g_resourceLoader->m_pieces[i];
                if (piece->m_resource == 0) {
                    break;
                }
            }
            if (i == ARRAY_SIZE(g_resourceLoader->m_pieces)) {
                return 1;
            }
            if (g_resourceLoader->m_file.Open(resource->m_name.m_chars, ARCHIVE_OPEN_ASYNC)) {
                unsigned int count = PIECE_SIZE;
                if (resource->m_bytesLeft < PIECE_SIZE) {
                    count = resource->m_bytesLeft;
                }
                piece->m_resource = resource;
                piece->m_isRead = false;
                piece->m_start = resource->m_fileSize - resource->m_bytesLeft;
                resource->m_bytesLeft -= count;
                piece->m_end = resource->m_fileSize - resource->m_bytesLeft;
                piece->m_number = resource->m_pieceCount;
                resource->m_pieceCount++;
                g_resourceLoader->m_request = g_resourceLoader->m_file.ReadAsync(
                    g_resourceLoader->m_pieces[i].m_buffer, g_resourceLoader->m_pieces[i].m_start, PIECE_SIZE);
            }
            return 1;
        }
    }
    if (g_resourceLoader->m_request == 0) {
        // A free piece to read into
        int i;
        ReadPiece* piece;
        for (i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
            piece = &g_resourceLoader->m_pieces[i];
            if (piece->m_resource == 0) {
                break;
            }
        }
        if (i == ARRAY_SIZE(g_resourceLoader->m_pieces)) {
            return 1;
        }
        if (g_resourceLoader->m_reading == 0) {
            if (!g_resourceLoader->m_queue.IsEmpty() || !g_resourceLoader->m_priorityQueue.IsEmpty()) {
                ListLink* link = g_resourceLoader->m_priorityQueue.m_next;
                if (link == &g_resourceLoader->m_priorityQueue) {
                    link = g_resourceLoader->m_queue.m_next;
                }
                resource = static_cast<ResourceFile*>(link);
                if (resource->m_refCount < 1) {
                    resource->m_state = 2;
                    resource->m_type->StartLoading(resource);
                    resource->m_type->FinishLoading(resource);
                } else if (g_resourceLoader->m_file.Open(resource->m_name.m_chars, ARCHIVE_OPEN_ASYNC)) {
                    unsigned int size = g_resourceLoader->m_file.GetSize();
                    if (size < 1) {
                        g_resourceLoader->m_file.Close();
                        resource->m_state = 2;
                        resource->m_type->StartLoading(resource);
                        resource->m_type->FinishLoading(resource);
                    } else {
                        if (resource->m_type->m_isStreamed) {
                            resource->m_fileSize = size;
                            resource->m_bytesLeft = size;
                            resource->m_pieceCount = 1;
                            resource->m_readPos = 0;
                            resource->m_isInPieces = true;
                            unsigned int count = PIECE_SIZE;
                            if (resource->m_bytesLeft < PIECE_SIZE) {
                                count = resource->m_bytesLeft;
                            }
                            resource->m_bytesLeft -= count;
                            piece->m_resource = resource;
                            piece->m_isRead = false;
                            piece->m_start = 0;
                            piece->m_end = count;
                            piece->m_number = 0;
                            piece->m_order = g_resourceLoader->m_nextPieceOrder;
                            g_resourceLoader->m_nextPieceOrder++;
                            g_resourceLoader->m_request = g_resourceLoader->m_file.ReadAsync(
                                g_resourceLoader->m_pieces[i].m_buffer, 0, PIECE_SIZE);
                        } else {
                            resource->m_fileData = new char[size];
                            if (resource->m_fileData == 0) {
                                FreeUnusedResources(1);
                                resource->m_fileData = new char[size];
                            }
                            resource->m_fileDataSize = size;
                            g_resourceLoader->m_request =
                                g_resourceLoader->m_file.ReadAsync(resource->m_fileData, 0, size);
                        }
                        g_resourceLoader->m_reading = resource;
                        resource->m_type->StartLoading(resource);
                    }
                } else {
                    resource->m_state = 2;
                    resource->m_type->StartLoading(resource);
                    resource->m_type->FinishLoading(resource);
                }
            }
        } else {
            if (g_resourceLoader->m_file.Open(resource->m_name.m_chars, ARCHIVE_OPEN_ASYNC)) {
                unsigned int count = PIECE_SIZE;
                if (resource->m_bytesLeft < PIECE_SIZE) {
                    count = resource->m_bytesLeft;
                }
                piece->m_resource = resource;
                piece->m_isRead = false;
                piece->m_start = resource->m_fileSize - resource->m_bytesLeft;
                resource->m_bytesLeft -= count;
                piece->m_end = resource->m_fileSize - resource->m_bytesLeft;
                piece->m_number = resource->m_pieceCount;
                resource->m_pieceCount++;
                g_resourceLoader->m_request = g_resourceLoader->m_file.ReadAsync(
                    g_resourceLoader->m_pieces[i].m_buffer, g_resourceLoader->m_pieces[i].m_start, PIECE_SIZE);
            } else {
                resource->m_state = 2;
                resource->m_type->StartLoading(resource);
                resource->m_type->FinishLoading(resource);
                g_resourceLoader->m_reading = 0;
            }
            return 1;
        }
    }
    int more = !g_resourceLoader->m_queue.IsEmpty();
    if (!more) {
        if (!g_resourceLoader->m_priorityQueue.IsEmpty()) {
            more = 1;
        } else if (g_resourceLoader->m_reading != 0) {
            more = 1;
        } else if (g_resourceLoader->m_load != 0) {
            more = 1;
        } else if (reading) {
            more = 1;
        }
        if (!more) {
            g_resourceLoader->m_isBusy = false;
        }
    }
    return more;
}

// 0x80067424
ResourceType* RegisterResourceType(const char* a_type, const char* a_extension, int a_isStreamed, int a_id,
                                   ResourceLoadFunc a_load, ResourceFreeFunc a_free, int a_maxSize) {
    ResourceLoader* loader = g_resourceLoader;
    unsigned int count = loader->m_typeCount;
    if (count >= ARRAY_SIZE(loader->m_types)) {
        return 0;
    }
    loader->m_typeCount = count + 1;
    ResourceType* type = &loader->m_types[count];
    loader->m_typesById[a_id] = type;
    type->m_name = a_type;
    type->m_extension = a_extension;
    type->m_load = a_load;
    type->m_free = (bool (*)(void*, int))a_free;
    type->m_isStreamed = a_isStreamed;
    type->m_id = a_id;
    type->m_maxSize = a_maxSize;
    return type;
}

// 0x800674C8
ResourceType* FindResourceType(const char* a_type) {
    for (unsigned int i = 0; i < g_resourceLoader->m_typeCount; i++) {
        if (strcmp(g_resourceLoader->m_types[i].m_name.m_chars, a_type) == 0) {
            return &g_resourceLoader->m_types[i];
        }
    }
    return 0;
}

// 0x80067554
ResourceType* GetResourceType(int a_id) {
    return g_resourceLoader->m_typesById[a_id];
}

// 0x80067568
void FreeResources(ResourceType* a_type) {
    a_type->FreeAll();
}

inline void ResourceFile::AddRef() {
    if (m_refCount++ == 0 && m_state != 1) {
        Unlink(this);
        m_type->m_used.PushFront(this);
        m_type->m_usedSize += m_size;
    }
}

// 0x80067588
ResourceFile* LoadResource(const char* a_name, const void* a_loaderArg) {
    ResourceFile* resource = g_resourceLoader->m_resources.Find(String(a_name));
    if (resource != 0) {
        resource->AddRef();
        return resource;
    }
    // The type is the one with the name's extension
    String name(a_name);
    String extension(name.GetExtension());
    for (unsigned int i = 0; i < g_resourceLoader->m_typeCount; i++) {
        if (g_resourceLoader->m_types[i].m_extension.FindFirst(extension.m_chars) != -1) {
            return CreateResource(&g_resourceLoader->m_types[i], a_name, &g_resourceLoader->m_types[i],
                                  a_loaderArg);
        }
    }
    return 0;
}

// 0x80067744
ResourceFile* LoadResourceOfType(const char* a_name, ResourceType* a_type, const void* a_loaderArg) {
    ResourceFile* resource = g_resourceLoader->m_resources.Find(String(a_name));
    if (resource != 0) {
        resource->AddRef();
        return resource;
    }
    return CreateResource(a_type, a_name, a_type, a_loaderArg);
}

// 0x8006784C
ResourceFile* FindResource(const char* a_name) {
    ResourceFile* resource = g_resourceLoader->m_resources.Find(String(a_name));
    if (resource != 0 && resource->m_refCount < 1) {
        resource = 0;
    }
    return resource;
}

// 0x800678BC
ResourceFile* BorrowResource(const char* a_name) {
    ResourceFile* resource = g_resourceLoader->m_resources.Find(String(a_name));
    if (resource != 0) {
        if (resource->m_refCount != 0) {
            resource->m_borrowCount++;
            resource->AddRef();
        } else {
            resource = 0;
        }
    }
    return resource;
}

// 0x800679A8
void ReturnResource(ResourceFile* a_resource) {
    if (a_resource->m_borrowCount != 0) {
        a_resource->m_borrowCount--;
        ReleaseResource(a_resource);
    }
}

// 0x800679DC
void FreeUnusedResources(int a_unused) {
    for (unsigned int i = 0; i < g_resourceLoader->m_typeCount; i++) {
        g_resourceLoader->FreeLaterTypes(&g_resourceLoader->m_types[i]);
        while (g_resourceLoader->m_types[i].FreeOldestUnused()) {
        }
    }
}

// 0x80067BCC
bool ResourceFile::Release() {
    ReleaseResource(this);
    return true;
}

// 0x80067BF0
void* ResourceFile::GetData() {
    return m_data;
}

// 0x80067BF8
int ResourceFile::GetState() {
    return m_state;
}

// 0x80067C00
void ResourceFile::WaitForLoad() {
    Stopwatch timer;
    while (m_state == 1) {
        UpdateResourceLoading();
        timer.Restart();
#if !FASTER_LOADING
        while (timer.Elapsed() < 0.033333335f) {
        }
#endif
        WaitForDisc(timer.Elapsed());
    }
}

// 0x80067D4C
// Whether there's something to load
bool IsLoadingResources() {
    return g_resourceLoader->m_isBusy;
}

// 0x80067D58
// Lends out the read buffer and gives its size (NULL if it's lent already, or if something is loading
// and a_wait isn't set)
char* BorrowReadBuffer(int* a_size, bool a_wait) {
    if (g_resourceLoader->m_bufferLentCount != 0) {
        return 0;
    }
    if (g_resourceLoader->m_isBusy) {
        if (!a_wait) {
            return 0;
        }
        while (g_resourceLoader->m_isBusy) {
            UpdateResourceLoading();
        }
    }
    g_resourceLoader->m_bufferLentCount++;
    *a_size = sizeof(g_readBufferMemory);
    return g_resourceLoader->m_pieces[0].m_buffer;
}

// 0x80067E7C
// Gives the read buffer back
void ReturnReadBuffer() {
    if (g_resourceLoader->m_bufferLentCount != 0) {
        g_resourceLoader->m_bufferLentCount--;
    }
}

// Frees the pieces the loader has read past
static inline void ReleaseReadPieces() {
    for (int i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
        ReadPiece* piece = &g_resourceLoader->m_pieces[i];
        if (piece->m_resource == g_resourceLoader->m_loading &&
            piece->m_end <= g_resourceLoader->m_loading->m_readPos && piece->m_isRead) {
            piece->m_resource = 0;
        }
    }
}

// Lets the main thread have the new frame first
static inline void WaitForNextFrame() {
    while (g_frameOver) {
        g_loaderPaused = true;
        OSWakeupThread(&g_resourceLoader->m_threadQueue);
        OSSleepThread(&g_resourceLoader->m_threadQueue);
    }
}

// 0x80067E98
// Skips a_size bytes of the file being loaded (false at its end)
bool SkipLoadData(unsigned int a_size) {
    WaitForNextFrame();
    g_resourceLoader->m_loading->m_readPos += a_size;
    if (g_resourceLoader->m_loading->m_readPos > g_resourceLoader->m_loading->m_fileSize) {
        g_resourceLoader->m_loading->m_readPos = g_resourceLoader->m_loading->m_fileSize;
    }
    ReleaseReadPieces();
    return g_resourceLoader->m_loading->m_readPos < g_resourceLoader->m_loading->m_fileSize;
}

// 0x8006801C
unsigned int ReadLoadData(int a_size, void* a_dest) {
    WaitForNextFrame();
    unsigned int done = 0;
    unsigned int left = a_size;
    int at = 0;
    if (g_resourceLoader->m_loading->m_readPos + a_size >= g_resourceLoader->m_loading->m_fileSize) {
        left = g_resourceLoader->m_loading->m_fileSize - g_resourceLoader->m_loading->m_readPos;
    }
    while (done < left) {
        ReleaseReadPieces();
        ReadPiece* piece;
        int i;
        for (i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
            piece = &g_resourceLoader->m_pieces[i];
            if (piece->m_resource == g_resourceLoader->m_loading &&
                piece->m_start <= g_resourceLoader->m_loading->m_readPos &&
                piece->m_end > g_resourceLoader->m_loading->m_readPos && piece->m_isRead) {
                break;
            }
        }
        if (i < ARRAY_SIZE(g_resourceLoader->m_pieces)) {
            unsigned int count = left - done;
            unsigned int pos = g_resourceLoader->m_loading->m_readPos;
            if (pos + count >= piece->m_end) {
                count = piece->m_end - pos;
            }
            memcpy((char*)a_dest + at, piece->m_buffer + (pos - piece->m_start), count);
            done += count;
            at += count;
            g_resourceLoader->m_loading->m_readPos += count;
            if (piece->m_end <= g_resourceLoader->m_loading->m_readPos) {
                piece->m_resource = 0;
            }
        } else {
            g_loaderWaiting = true;
            OSWakeupThread(&g_resourceLoader->m_threadQueue);
            OSSleepThread(&g_resourceLoader->m_threadQueue);
        }
    }
    return done;
}

// 0x80068330
void ResourceLoader::FreeLaterTypes(ResourceType* a_type) {
    for (unsigned int i = 0; i < m_typeCount; i++) {
        if (m_types[i].m_id > a_type->m_id) {
            FreeLaterTypes(&m_types[i]);
            while (g_resourceLoader->m_types[i].FreeOldestUnused()) {
            }
        }
    }
}

// 0x80068798
// Keeps later loads from being sorted in ahead of what's queued now
void SetLoadBarrier() {
    if (g_resourceLoader->m_queue.IsEmpty()) {
        return;
    }
    g_resourceLoader->m_sortBarrier = static_cast<ResourceFile*>(g_resourceLoader->m_queue.Back());
}

// 0x800687B8
// Cancels everything queued and being loaded
void CancelLoading() {
    while (!g_resourceLoader->m_queue.IsEmpty()) {
        ResourceFile* resource = static_cast<ResourceFile*>(g_resourceLoader->m_queue.m_next);
        resource->m_type->StartLoading(resource);
        resource->m_state = 2;
        resource->m_type->FinishLoading(resource);
    }
    while (!g_resourceLoader->m_priorityQueue.IsEmpty()) {
        ResourceFile* resource = static_cast<ResourceFile*>(g_resourceLoader->m_priorityQueue.m_next);
        resource->m_type->StartLoading(resource);
        resource->m_state = 2;
        resource->m_type->FinishLoading(resource);
    }
    for (int i = 0; i < ARRAY_SIZE(g_resourceLoader->m_pieces); i++) {
        if (g_resourceLoader->m_pieces[i].m_resource != 0) {
            g_resourceLoader->m_pieces[i].m_resource->m_isCancelled = true;
        }
    }
}

// 0x80068914
void SetPriorityLoading(bool a_first) {
    g_resourceLoader->m_isPriority = a_first;
}

// The scripts' resources

inline void Resource::operator delete(void* a_memory) {
    MemFree(a_memory);
}

// 0x80068920
void Resource::Destroy() {
    this->~Resource();
    operator delete(this);
}

// 0x8006896C
// Garbage collection of a Resource: lets go of it
static void DestructResource(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    Resource* handle = (Resource*)a_object->m_user;
    if (handle != 0) {
        ResourceFile* resource = FindResource(handle->m_name.m_chars);
        if (resource != 0) {
            resource->Release();
        }
        handle->Destroy();
    }
}

static inline gmUserObject* GetResourceUserObject(Resource* a_handle) {
    if (a_handle->m_userObject != 0) {
        return a_handle->m_userObject;
    }
    a_handle->m_userObject = g_scriptMachine->AllocUserObject(a_handle, GM_RESOURCE);
    return a_handle->m_userObject;
}

static inline Resource* NewResource() {
    Resource* handle = (Resource*)MemAlloc(sizeof(Resource), 0);
    new (handle) Resource;
    return handle;
}

// Named after their script functions (real); the gmf prefix is made up

// 0x80068A0C
// SysLoadResource(name, type): starts loading it, and returns its Resource
static int gmfSysLoadResource(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_STRING_PARAM(typeName, 1);
    Resource* handle = NewResource();
    handle->m_name = name;
    ResourceType* type = FindResourceType(typeName);
    ResourceFile* resource = 0;
    if (type != 0) {
        resource = LoadResourceOfType(name, type, 0);
    }
    if (resource != 0) {
        a_thread->PushUser(GetResourceUserObject(handle));
        return GM_OK;
    }
    handle->Destroy();
    return GM_EXCEPTION;
}

// 0x80068CA4
// Release(): lets go of the resource
static int gmfResourceRelease(gmThread* a_thread) {
    Resource* handle = (Resource*)a_thread->ThisUser_NoChecks();
    if (handle != 0) {
        handle->m_userObject->m_user = 0;
        ResourceFile* resource = FindResource(handle->m_name.m_chars);
        if (resource != 0) {
            resource->Release();
        }
        handle->Destroy();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80068D74
// IsLoaded(): 1 once the loading is over, even if it failed
static int gmfResourceIsLoaded(gmThread* a_thread) {
    Resource* handle = (Resource*)a_thread->ThisUser_NoChecks();
    if (handle != 0) {
        ResourceFile* resource = FindResource(handle->m_name.m_chars);
        if (resource != 0 && resource->m_state != 1) {
            a_thread->PushInt(1);
        }
        return GM_OK;
    }
    return GM_OK;
}

// 0x80068E5C
// IsResourceValid(): 1 if it has loaded
static int gmfResourceIsResourceValid(gmThread* a_thread) {
    Resource* handle = (Resource*)a_thread->ThisUser_NoChecks();
    if (handle != 0) {
        ResourceFile* resource = FindResource(handle->m_name.m_chars);
        if (resource != 0 && resource->m_state == 0) {
            a_thread->PushInt(1);
        }
        return GM_OK;
    }
    return GM_OK;
}

static gmFunctionEntry s_sysLoadLib[] = {
    {"SysLoadResource", gmfSysLoadResource},
};

static gmFunctionEntry s_resourceLib[] = {
    {"Release", gmfResourceRelease},
    {"IsLoaded", gmfResourceIsLoaded},
    {"IsResourceValid", gmfResourceIsResourceValid},
};

// 0x80068F44
// Registers the scripts' Resource type
void BindResourceLib(gmMachine* a_machine) {
    GM_RESOURCE = a_machine->CreateUserType("Resource");
    a_machine->RegisterUserCallbacks(GM_RESOURCE, 0, DestructResource, 0);
    a_machine->RegisterLibrary(s_sysLoadLib, ARRAY_SIZE(s_sysLoadLib), 0);
    a_machine->RegisterTypeLibrary(GM_RESOURCE, s_resourceLib, ARRAY_SIZE(s_resourceLib));
}

// The code of the resources' table by name (the template in ResourceTable.h) comes after this
