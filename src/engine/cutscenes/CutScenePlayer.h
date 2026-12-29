#ifndef ENGINE_CUTSCENEPLAYER_H
#define ENGINE_CUTSCENEPLAYER_H

#include "engine/util/ObjectArray.h"
#include "engine/objects/GameObject.h"
#include "engine/files/Streams.h"
#include "engine/util/SharedString.h"
#include "engine/animation/AnimClip.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/util/HeapList.h"
#if FASTER_LOADING
#include "engine/sound/StringArray.h"

class ResourceFile;
#endif

// The file name is made up (the original's isn't known).
// The cut scenes (CutScenePlayer.cpp): a cut scene object's player, streaming the scene's file in
// shot by shot, and the actors it moves. The names are made up; unknown things keep their address
// names.

struct RpClump;
struct RpAtomic;
class ResourceSet;
class SoundInstance;
class CutScenePlayer;
class CutSceneObject;

// A key on an actor's path: when, where it is and where it faces
struct ActorPathKey {
    /* 0x00 */ float m_time;
    /* 0x04 */ Vector3 m_position;
    /* 0x10 */ Vector3 m_target;
};

// An actor's animation for a shot
struct ShotActorAnim {
    // Whether the shot moves the actor, and whether it has a skeletal animation
    /* 0x00 */ bool m_moves;
    /* 0x01 */ bool m_hasAnim;
    // The skeletal animation (its key frames are in the shot's data)
    /* 0x04 */ RtAnimAnimation m_rtAnim;
    // The morph animations
    /* 0x1C */ void* m_morphAnims;
    // The path
    /* 0x20 */ int m_pathKeyCount;
    /* 0x24 */ ActorPathKey* m_pathKeys;

    ActorPathKey* GetPathKey(int a_index) { return &m_pathKeys[a_index]; }
};

// A link from an actor's bone to an object
struct ActorLink {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ int m_bone;
    /* 0x08 */ String m_name;
};

// The links of an actor, first to last (freed with it)
typedef HeapList<ActorLink> CutSceneActorLinks;

// An actor in the cut scene
struct CutSceneActor {
    CutSceneActor(CutScenePlayer* a_player);
    ~CutSceneActor();

    // Steps it on by a_dt, or sets it to a_time (with the camera key's flags)
    bool Step(float a_dt, unsigned int a_flags);
    bool SetTime(float a_time, bool a_step, unsigned int a_flags);
    // Where it is on its path at a_time and where it faces (false if it has no path)
    bool GetPathPosition(float a_time, Vector3* a_position, Vector3* a_target) const;
    // Takes a_link out of its list and frees it, if it isn't NULL
    void RemoveLink(CutSceneActorLinks::Node* a_link) {
        if (a_link != 0) {
            m_links.Remove(a_link);
        }
    }

    // Its time in the shot, its model and the model's hierarchy
    /* 0x00 */ float m_time;
    /* 0x04 */ RpClump* m_clump;
    /* 0x08 */ void* m_skin;
    /* 0x0C */ RpHAnimHierarchy* m_hierarchy;
    // Its animation in the shot
    /* 0x10 */ ShotActorAnim* m_anim;
    // Its resources' name, its name, and which of it
    /* 0x14 */ String m_resourceName;
    /* 0x18 */ String m_name;
    /* 0x1C */ String m_variant;
    /* 0x20 */ ResourceUser* m_resources;
    /* 0x24 */ CutScenePlayer* m_player;
    // The objects linked to its bones
    /* 0x28 */ CutSceneActorLinks m_links;
    // Where it is and where it faces on its path, and its bounding sphere
    /* 0x30 */ Vector3 m_position;
    /* 0x3C */ Vector3 m_target;
    /* 0x48 */ RwSphere m_sphere;
    /* 0x58 */ bool m_onPath;
    // Whether it's hidden, whether a morph animation is playing on it, and whether its hierarchy
    // still needs updating
    /* 0x59 */ bool m_hidden;
    /* 0x5A */ bool m_morphing;
    /* 0x5B */ bool m_needsUpdate;
    /* 0x5C */ float unk5C;  // only set (from the file's unk8), never read
    /* 0x60 */ Zone* m_zone;
    // Told when it's stepped (1) and when it goes (0)
    /* 0x64 */ void (*m_callback)(CutSceneActor* a_actor, int a_event);
    /* 0x68 */ int unk68;  // set to 0, never read
};

// An actor in a shot: its track in the shot's data, the actor, and whether the track is streamed in
// by itself
struct ShotActor {
    /* 0x00 */ int m_track;
    /* 0x04 */ unsigned int m_actor;
    /* 0x08 */ bool m_streamed;
};

// An event in a shot: when, and what
struct ShotEvent {
    /* 0x00 */ float m_time;
    /* 0x04 */ String m_text;
};

// The links of the ring of shots
struct CutSceneShotLink {
    /* 0x00 */ CutSceneShotLink* m_next;
    /* 0x04 */ CutSceneShotLink* m_prev;
};

// A shot
struct CutSceneShot : public CutSceneShotLink {
    // The camera and how many there are, the sound and how many there are
    /* 0x08 */ unsigned int m_camera;
    /* 0x0C */ unsigned int m_cameraCount;
    /* 0x10 */ unsigned int m_sound;
    /* 0x14 */ unsigned int m_soundCount;
    // How long it is
    /* 0x18 */ float m_length;
    /* 0x1C */ unsigned int m_trackCount;
    /* 0x20 */ Array<ShotActor> m_actors;
    /* 0x30 */ ObjectArray<ShotEvent> m_events;
};

// The shots read in: a ring through them and the list's own links
struct CutSceneShotList {
    CutSceneShotList() {
        m_ends.m_next = GetEnd();
        m_ends.m_prev = GetEnd();
    }
    CutSceneShot* GetFirst() const { return static_cast<CutSceneShot*>(m_ends.m_next); }
    CutSceneShot* GetLast() const { return static_cast<CutSceneShot*>(m_ends.m_prev); }
    // Stands for the shot past the last (and before the first)
    CutSceneShotLink* GetEnd() { return &m_ends; }
    // Frees the shots
    void Clear() {
        CutSceneShot* dead;
        CutSceneShotLink* shot = m_ends.m_next;
        while (shot != GetEnd()) {
            dead = static_cast<CutSceneShot*>(shot);
            shot = shot->m_next;
            delete dead;
        }
        m_ends.m_next = GetEnd();
        m_ends.m_prev = GetEnd();
    }
    // Its next is the first shot and its previous the last
    /* 0x00 */ CutSceneShotLink m_ends;
};

// A chunk of the file: where it is, how much of it is loaded, where it's loaded to
struct CutSceneChunk {
    /* 0x00 */ int m_offset;
    /* 0x04 */ unsigned int m_size;
    /* 0x08 */ unsigned char* m_data;
    /* 0x0C */ unsigned int m_mainSize;
    /* 0x10 */ unsigned int m_streamedSize;  // room for the streamed actors' tracks
};

// A name the scene's names are swapped for
struct CutSceneNameSwap {
    /* 0x00 */ String m_from;
    /* 0x04 */ String m_to;
};

// A camera key's flags
enum {
    CAMERA_KEY_CUT = 1,   // the actors jump to their times instead of stepping there
    CAMERA_KEY_HOLD = 2   // the camera and the actors' animations don't move
};

// A shot's camera track: how long it lasts and how many keys follow it
struct ShotCameraTrack {
    /* 0x00 */ unsigned int m_magic;  // 'CAM0'
    /* 0x04 */ float m_length;
    /* 0x08 */ int m_keyCount;
};

// A camera key: its flags, field of view, time, position and rotation
struct ShotCameraKey {
    /* 0x00 */ unsigned short m_flags;  // CAMERA_KEY_
    /* 0x02 */ short m_fov;             // 32767 for 360 degrees
    /* 0x04 */ float m_time;
    /* 0x08 */ Vector3 m_position;
    /* 0x14 */ RtQuat m_rotation;
};

// What the player is doing
enum {
    CUTSCENE_IDLE,
    CUTSCENE_OPENING,
    CUTSCENE_READING_SIZE,
    CUTSCENE_READING_HEADER,
    CUTSCENE_LOADING_ACTORS,
    CUTSCENE_GETTING_BUFFER,
    CUTSCENE_BUFFERING,
    CUTSCENE_WAITING_FOR_SOUND,
    CUTSCENE_FADING_OUT,
    CUTSCENE_PLAYING
};

// What the file's streaming is doing
enum {
    STREAM_IDLE,
    STREAM_CHUNK,  // reading a chunk
    STREAM_TRACKS  // reading its actors' tracks
};

// The screen fades CutScenePlay asks for
enum {
    FADE_BEFORE_START = 1,
    FADE_AT_START = 2,
    FADE_AT_END = 4,
    FADE_AFTER_END = 8
};

// The cut scene player: the cut scene object's thinking part
class CutScenePlayer : public IThink {
public:
    CutScenePlayer(CutSceneObject* a_object);
    virtual ~CutScenePlayer();
    // 0x8005D0E4
    // Releases it
    virtual void Release() { delete this; }
    virtual void Update(float a_dt);

    // Stops it and lets go of everything
    bool Stop();
    // Starts playing the object's scene with the given fades and name swaps
    bool CutScenePlay(unsigned int a_fadeFlags, const char* a_names);
#if FASTER_LOADING
    // Loads the scene and reads its start before CutScenePlay is called, which then needs no names. It
    // has to be updated until then
    void ReadAhead(const char* a_names);
    bool IsReadingAhead() const { return m_isReadingAhead; }
    // Whether it's playing and has read enough for something else to be read
    bool HasReadEnough() const;
    // Whether it can start playing
    bool HasReadStart() const { return m_state == CUTSCENE_BUFFERING && m_isBufferFull; }
#endif
    // Draws the set and the actors
    bool DrawScene();
    // Pauses it or carries on
    void SetPaused(bool a_pause);
    // Brings the effects up to date with their new places
    void UpdateEffects();
    void FadeToStart();
    // Starts the playback
    void StartPlayback();
    // The camera's matrix
    void GetCameraMatrix(RwMatrixTag* a_matrix);
    // Makes the scene's set
    bool CreateSet();
    // Streams the file in
    bool Stream();
#if FASTER_LOADING
    void SetNames(const char* a_names);
    // Makes the scene's lights and runs its script's Begin event
    void BeginScene();
    // Goes on streaming into the cut scenes' own buffer, and gives the loader's back once nothing in it
    // is needed
    void UseCutSceneBuffer();
    void ReturnUnusedReadBuffer();
    bool IsInStreamBuffer(unsigned int a_chunk);
    // Reads all the tracks needed of the chunk read last (false if there are none)
    bool ReadTracks();
    // As ArchiveFile::CheckRead, for the reads of the stream
    int CheckStreamReads();
#endif
    // The name a_name is swapped for
    const String& GetSwapName(const char* a_name);
    // Reads the shot in chunk a_chunk (returning its length), and starts the next shot a_time in
    float ReadShot(int a_chunk);
    bool StartShot(float a_time);
    // Moves the camera on (giving the key's flags)
    bool UpdateCamera(unsigned int* a_flags);
    // Fades the screen (a_fade is one of FADE_)
    bool FadeScreen(int a_fade);
    // Makes the camera, and lets go of it
    bool CreateCamera();
    bool DestroyCamera();
    // Runs the events from a_from to a_to
    bool RunEvents(float a_from, float a_to);
    // The name an effect made by an event gets
    String GetEffectName(const String& a_name);
    // The events (a_args is the text after the event's name)
    void CreateCSEffect(const char* a_args);
    void AttachCSEffect(const char* a_args);
    void DetachCSEffect(const char* a_args);
    void ScreenFade(const char* a_args);
    void SetLightPos(const char* a_args);
    void SetLightRot(const char* a_args);
    bool SetLightColor(const char* a_args);
    bool SetLightRadius(const char* a_args);
    void SetDrawDistance(const char* a_args);
    void EnableFog(const char* a_args);
    bool RunEvent(const char* a_event);
    // The actor with the given name (NULL if none)
    CutSceneActor* FindActor(const char* a_name);
    void BindCutSceneLib();

    // The actors
    const Array<CutSceneActor*>& GetActors() const { return m_actors; }
    CutSceneChunk* GetChunk(unsigned int a_index) { return &m_chunks.m_data[a_index]; }
    // How many shots have been read in
    int GetShotCount() {
        int count = 0;
        for (CutSceneShotLink* shot = m_shots.GetFirst(); shot != m_shots.GetEnd(); shot = shot->m_next) {
            count++;
        }
        return count;
    }

    /* 0x28 */ ArchiveFile m_file;
    /* 0x44 */ unsigned int m_request;
    /* 0x48 */ unsigned int* m_headerData;
    /* 0x4C */ unsigned char* m_headerBuffer;
    /* 0x50 */ void* m_streamBuffer;
    /* 0x54 */ int m_streamBufferSize;
    /* 0x58 */ int m_streamState;  // STREAM_
    /* 0x5C */ int m_state;          // what it's doing (CUTSCENE_)
    /* 0x60 */ bool m_paused;
    /* 0x64 */ int m_loadingTextDelay;
    // The playing chunk's start, the time, the shot's start, the chunk's end, how long a chunk lasts
    // at most, and the shot's end
    /* 0x68 */ float m_chunkStart;
    /* 0x6C */ float m_time;
    /* 0x70 */ float m_shotStart;
    /* 0x74 */ float m_chunkEnd;
    /* 0x78 */ float m_chunkLength;
    /* 0x7C */ float m_shotEnd;
    /* 0x80 */ int m_shot;  // the shot playing
    // Where the streaming is: the chunk, the shot, the shot's last chunk, the actor, and where the
    // next track goes
    /* 0x84 */ unsigned int m_readChunk;
    /* 0x88 */ unsigned int m_readShot;
    /* 0x8C */ unsigned int m_readShotEnd;
    /* 0x90 */ unsigned int m_readActor;
    /* 0x94 */ unsigned char* m_readDest;
    /* 0x98 */ bool m_starting;
    /* 0x99 */ bool m_loadedFont;
    /* 0x9C */ unsigned int m_fadeFlags;  // FADE_
    /* 0xA0 */ int m_lastFade;
    // The camera: where it was and where it is, its rotation and its field of view
    /* 0xA4 */ Vector3 m_lastCameraPos;
    /* 0xB0 */ Vector3 m_cameraPos;
    /* 0xBC */ RtQuat m_cameraRotation;
    /* 0xCC */ float m_cameraFov;
    /* 0xD0 */ Array<CutSceneChunk> m_chunks;
    // The chunk each shot starts in
    /* 0xE0 */ Array<unsigned long> m_shotChunks;
    /* 0xF0 */ Array<CutSceneActor*> m_actors;  // the actors
    /* 0x100 */ RpClump* m_set;             // the set
    /* 0x104 */ String m_setName;
    /* 0x108 */ ShotCameraTrack* m_cameraTrack;
    /* 0x10C */ ShotCameraKey* m_cameraKeys;
    /* 0x110 */ Array<ShotActorAnim> m_actorAnims;
    // The shots read in, first to last
    /* 0x120 */ CutSceneShotList m_shots;
    // The loaded chunks' indices, first to last
    /* 0x128 */ HeapList<unsigned int> m_loadedChunks;
    /* 0x130 */ ObjectArray<CutSceneNameSwap> m_nameSwaps;
    /* 0x140 */ String m_soundName;
    /* 0x144 */ SoundInstance* m_sound;
    /* 0x148 */ bool unk148;  // set to false, never read
    /* 0x14C */ GameObjectHandle m_camera;
    /* 0x150 */ Array<GameObjectHandle> m_lights;
    /* 0x160 */ Array<GameObjectHandle> m_effects;
    /* 0x170 */ Array<ResourceSet*> m_actorPacks;
    /* 0x180 */ Array<ResourceUser*> m_actorResources;
    // How it ended (0 if it ran to the end, 1 or 2 if it was stopped early)
    /* 0x190 */ int m_playbackEndStatus;
    // The fog: whether it's on, how far, and its color (alpha, red, green and blue, which the world
    // takes as one word)
    /* 0x194 */ bool m_fog;
    /* 0x198 */ float m_fogDistance;
    union {
        /* 0x19C */ unsigned int m_fogColor;
        /* 0x19C */ unsigned char m_fogColorBytes[4];
    };
#if FASTER_LOADING
    bool m_isReadingAhead;
    bool m_isBufferFull;   // or as full as it has to be to start
    bool m_hasReadBuffer;  // the resource loader's buffer is lent to it
    ResourceFile* m_font;  // the loading text's, held while reading ahead
    StringArray m_lightNames;
    Array<unsigned int> m_trackRequests;
#endif
};

#endif
