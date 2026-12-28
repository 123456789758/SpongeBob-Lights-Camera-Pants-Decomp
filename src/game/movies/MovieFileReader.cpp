// The file name is made up (the original's isn't known).
// The movie file's reader: opens a movie on the disc and reads it half a buffer at a time, the next
// half while the first is used. The names are made up.
#include "game/movies/MovieFileReader.h"
#include <string.h>

// 0x800B314C
MovieFileReader::MovieFileReader() {
    m_isOpen = false;
}

// 0x800B3194
MovieFileReader::~MovieFileReader() {
    Close();
}

// 0x800B31FC
// Reads the first half straight away, then reopens the file for reading in the background
bool MovieFileReader::Open(const char* a_name, char* a_buffer, unsigned int a_size) {
    Close();
    if (a_buffer == 0 || (a_size & 0x7FFF) != 0) {
        return false;
    }
    if (!m_file.Open(a_name, ARCHIVE_OPEN_READ)) {
        return false;
    }
    m_current = 0;
    m_halfSize = a_size >> 1;
    m_buffers[0] = a_buffer;
    m_buffers[1] = m_buffers[0] + m_halfSize;
    m_left[0] = m_file.Read(m_buffers[0], m_halfSize);
    m_left[1] = -1;
    m_filled[0] = m_left[0];
    m_filled[1] = 0;
    m_fileSize = m_file.GetSize();
    m_filePos = m_left[0];
    m_file.Close();
    if (!m_file.Open(a_name, ARCHIVE_OPEN_ASYNC)) {
        return false;
    }
    m_isOpen = true;
    m_request = 0;
    return true;
}

// 0x800B333C
// Waits for the read in progress first
void MovieFileReader::Close() {
    if (m_isOpen) {
        if (m_request != 0) {
            int status;
            while (m_file.CheckRead(m_request, &status) == 1) {
            }
            m_request = 0;
        }
        m_file.Close();
    }
    m_isOpen = false;
}

// 0x800B33B8
// Copies from the half being used, then the other one, and starts filling a used up half again
int MovieFileReader::Read(void* a_dst, unsigned int a_size) {
    if (!m_isOpen) {
        return 0;
    }
    unsigned int got = 0;
    if (m_request != 0) {
        PollRead();
    }
    if (a_size <= m_left[m_current]) {
        memcpy(a_dst, m_buffers[m_current] + (m_filled[m_current] - m_left[m_current]), a_size);
        got = a_size;
        m_left[m_current] -= a_size;
    } else {
        if (m_request != 0) {
            while (PollRead() == 1) {
            }
        }
        if (m_left[0] + m_left[1] < 1) {
            return -1;
        }
        if (m_left[m_current] != 0) {
            got = m_left[m_current];
            memcpy(a_dst, m_buffers[m_current] + (m_filled[m_current] - m_left[m_current]), m_left[m_current]);
        }
        a_size -= m_left[m_current];
        if (a_size > m_left[m_current ^ 1]) {
            a_size = m_left[m_current ^ 1];
        }
        if (a_size != 0) {
            memcpy((char*)a_dst + m_left[m_current], m_buffers[m_current ^ 1], a_size);
            got += a_size;
            m_left[m_current ^ 1] -= a_size;
        }
        m_left[m_current] = -1;
        m_current ^= 1;
    }
    // Starts the other half filling
    if (m_request == 0 && m_left[m_current ^ 1] < 0) {
        int length = m_fileSize - m_filePos;
        int amount = m_halfSize;
        bool whole = length > m_halfSize;
        if (whole) {
            length = m_halfSize;
        }
        if (!whole) {
            amount = length;
        }
        // The disc is read 32 bytes at a time
        if (length % 32 != 0) {
            length /= 32;
            length++;
            length *= 32;
        }
        if (length > 0) {
            m_request = m_file.ReadAsync(m_buffers[m_current ^ 1], m_filePos, length);
            if (m_request == 0) {
                m_left[m_current ^ 1] = 0;
            } else {
                m_left[m_current ^ 1] = amount;
                m_filled[m_current ^ 1] = amount;
                m_filePos += amount;
            }
        } else {
            m_left[m_current ^ 1] = 0;
        }
    }
    return got;
}
