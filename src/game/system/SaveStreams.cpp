// The file name is made up (the original's isn't known).
// The save data: two streams (the current data and a backup), copying between them, and the date
// format. The names are made up.
#include "game/system/SaveStreams.h"
#include <stdlib.h>

// The format of the date a save was made
const char* g_saveDateFormat = "%d %b %y, %I:%M%p";

// 0x800D4714
// a_size bytes for each stream, in one buffer
bool SaveStreams::AllocateStreams(int a_size) {
    m_buffer = static_cast<char*>(malloc(a_size * 2));
    m_size = a_size;
    m_current.SetBuffer(m_buffer, 0, a_size);
    m_backup.SetBuffer(m_buffer + a_size, 0, a_size);
    return true;
}

// 0x800D4788
void SaveStreams::FreeStreams() {
    free(m_buffer);
    m_buffer = 0;
    m_current.SetBuffer(0, 0, 0);
    m_backup.SetBuffer(0, 0, 0);
    m_size = 0;
}

// 0x800D47F0
SaveStreams* GetSaveStreams() {
    static SaveStreams s_save;
    return &s_save;
}

// 0x800D4848
SaveStreams::~SaveStreams() {}

// 0x800D48AC
// Copies the data to the backup (or back), and rewinds both
void SaveStreams::CopyStreams(bool a_toBackup) {
    if (a_toBackup) {
        m_current.Seek(0, 0);
        m_backup.m_pos = 0;
        m_backup.m_size = 0;
        const char* data = m_current.m_data;
        m_backup.Write(data, m_current.GetSize());
        m_backup.Seek(0, 0);
    } else {
        m_backup.Seek(0, 0);
        m_current.m_pos = 0;
        m_current.m_size = 0;
        const char* data = m_backup.m_data;
        m_current.Write(data, m_backup.GetSize());
        m_current.Seek(0, 0);
    }
}

// 0x800D49D8
SaveStreams::SaveStreams() {
    m_buffer = 0;
    m_size = 0;
}
