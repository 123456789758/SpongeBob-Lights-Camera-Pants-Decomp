#ifndef GAME_MOVIEFILEREADER_H
#define GAME_MOVIEFILEREADER_H

#include "engine/files/Streams.h"

// The file name is made up (the original's isn't known).
// The movie file's reader (MovieFileReader.cpp): reads a movie off the disc through two buffers. The
// names are made up.

// Reads a movie off the disc half a buffer at a time, the next half while the first is used
class MovieFileReader {
public:
    MovieFileReader();
    virtual ~MovieFileReader();

    // a_size has to be a multiple of 0x8000
    bool Open(const char* a_name, char* a_buffer, unsigned int a_size);
    void Close();
    // Returns how many bytes it got, -1 at the end
    int Read(void* a_dst, unsigned int a_size);
    // Checks on the read in progress and returns the file's status (1 while it's still going)
    int PollRead() {
        int status;
        int result = m_file.CheckRead(m_request, &status);
        if (result != 1) {
            if (result == 0) {
                m_left[m_current ^ 1] = 0;
            } else {
                m_left[m_current ^ 1] = status;
                m_filled[m_current ^ 1] = status;
            }
            m_request = 0;
        }
        return result;
    }

    /* 0x04 */ bool m_isOpen;
    // How much of the file it's asked for, the file's size and the size of half the buffer
    /* 0x08 */ int m_filePos;
    /* 0x0C */ int m_fileSize;
    /* 0x10 */ int m_halfSize;
    // The two halves, how much of each is left to use (-1 once used up) and how much it got
    /* 0x14 */ char* m_buffers[2];
    /* 0x1C */ int m_left[2];
    /* 0x24 */ int m_filled[2];
    // The half being used
    /* 0x2C */ int m_current;
    /* 0x30 */ ArchiveFile m_file;
    // The read in progress (0 if none)
    /* 0x4C */ unsigned int m_request;
};

#endif
