#ifndef GAME_SAVESTREAMS_H
#define GAME_SAVESTREAMS_H

#include "engine/files/Streams.h"

// The file name is made up (the original's isn't known).
// The save data's streams (SaveStreams.cpp). The names are made up.

// Two streams of the game data: the current one and a backup of it
class SaveStreams {
public:
    SaveStreams();
    ~SaveStreams();
    bool AllocateStreams(int a_size);
    void FreeStreams();
    // Backs the data up if a_toBackup, else restores it from the backup
    void CopyStreams(bool a_toBackup);

    /* 0x00 */ int m_size;
    /* 0x04 */ char* m_buffer;
    /* 0x08 */ MemoryStream m_current;
    /* 0x28 */ MemoryStream m_backup;
};

// The save's streams
SaveStreams* GetSaveStreams();

// strftime format of a save's date
extern const char* g_saveDateFormat;

// The movie and segment the scripts last asked to play (defined in SBScreenFxModule.cpp)
extern char g_movieName[32];
extern char g_movieSegmentName[32];

#endif
