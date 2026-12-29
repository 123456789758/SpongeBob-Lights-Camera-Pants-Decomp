// The file name is real (from an error message).
// The movie player: reads an HVQM4 movie, decodes its frames into a ring of buffers and hands them
// out in order. The names are made up except decv_open, buff and bufv (real); unknown ones keep
// their addresses.
#include "game/movies/HVQM4PlayerEx.h"
#include "engine/animation/AnimControllerEntry.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include <stdlib.h>
#include <string.h>

extern "C" char HVQM4Version[];

// A video field's length in microseconds (NTSC or PAL); nothing reads it
int g_fieldTime = 16683;

// Makes every movie stop; nothing ever sets it
int g_abortMovie;

// 0x800B3784
// Makes a ring of frame buffers of the given size in one allocation: the ring, the buffers' headers,
// then their memory, each on a 0x40-byte boundary (NULL if there's no memory)
VideoBufferRing* CreateVideoBuffers(unsigned int a_size) {
    unsigned int step = (a_size + 0x3F) & ~0x3F;
    char* memory = (char*)malloc(step * VIDEO_BUFFER_COUNT + 0xC0);
    if (memory == 0) {
        OSReport("HVQM4 bufv alloc error !\n");
        return 0;
    }
    VideoBuffer* buffers = (VideoBuffer*)(memory + 0x20);
    unsigned char* data =
        (unsigned char*)(((uintptr_t)buffers + VIDEO_BUFFER_COUNT * sizeof(VideoBuffer) + 0x3F) & ~0x3F);
    for (int i = 0; i < VIDEO_BUFFER_COUNT; i++) {
        if (i == 0) {
            buffers[i].m_prev = &buffers[VIDEO_BUFFER_COUNT - 1];
            buffers[i].m_next = &buffers[i + 1];
        } else if (i == VIDEO_BUFFER_COUNT - 1) {
            buffers[i].m_prev = &buffers[i - 1];
            buffers[i].m_next = &buffers[0];
        } else {
            buffers[i].m_prev = &buffers[i - 1];
            buffers[i].m_next = &buffers[i + 1];
        }
        buffers[i].m_nextQueued = 0;
        buffers[i].unk14 = 0;
        buffers[i].m_size = a_size;
        buffers[i].m_data = data;
        data += a_size;
        data = (unsigned char*)(((uintptr_t)data + 0x3F) & ~0x3F);
    }
    VideoBufferRing* ring = (VideoBufferRing*)memory;
    ring->m_free = buffers;
    ring->m_queueHead = 0;
    ring->m_queueTail = 0;
    return ring;
}

// 0x800B3894
// Makes the ring and gives each of the decoder's three frames a buffer from it
int HVQM4PlayerEx::decv_open(int* a_error) {
    unsigned int samples = m_seqObj.h_samp * m_seqObj.v_samp;
    unsigned int pixels = m_seqObj.frame_width * m_seqObj.frame_height;
    m_bufferSize = pixels * (samples + 2) / samples;
    m_buffers = CreateVideoBuffers(m_bufferSize);
    if (m_buffers == 0) {
        *a_error = 9;
        return 0;
    }
    if ((buff[0].bufv = m_buffers->TakeFree()) == 0) {
        OSPanic("HVQM4PlayerEx.cpp", 312, "decv_open(), buff[0].bufv set error !\n");
        *a_error = 9;
        return 0;
    }
    if ((buff[1].bufv = m_buffers->TakeFree()) == 0) {
        OSPanic("HVQM4PlayerEx.cpp", 317, "decv_open(), buff[1].bufv set error !\n");
        *a_error = 9;
        return 0;
    }
    if ((buff[2].bufv = m_buffers->TakeFree()) == 0) {
        OSPanic("HVQM4PlayerEx.cpp", 322, "decv_open(), buff[2].bufv set error !\n");
        *a_error = 9;
        return 0;
    }
    buff[0].m_isDecoded = 0;
    buff[0].m_isWaiting = -1;
    buff[1].m_isDecoded = 0;
    buff[1].m_isWaiting = -1;
    buff[2].m_isDecoded = 0;
    buff[2].m_isWaiting = -1;
    buff[0].m_pixels = buff[0].bufv->m_data;
    buff[1].m_pixels = buff[1].bufv->m_data;
    buff[2].m_pixels = buff[2].bufv->m_data;
    m_past = &buff[0];
    m_work = &buff[1];
    m_future = &buff[2];
    return 1;
}

// 0x800B3B90
// Decodes a picture into the work frame; an I or P picture then becomes the newer reference
int HVQM4PlayerEx::DecodeFrame(unsigned short a_type, unsigned int* a_data) {
    unsigned int frame = a_data[0];
    if (a_type != FRAME_B) {
        DecodeBuffer* oldPast = m_past;
        m_past = m_future;
        m_future = oldPast;
        m_future->m_isDecoded = 0;
    }
    if ((a_type == FRAME_P && m_past->m_isDecoded == 0) ||
        (a_type == FRAME_B && m_past->m_isDecoded == 0 && m_future->m_isDecoded == 0)) {
        return 0;
    }
    switch (a_type) {
    case FRAME_I:
        HVQM4DecodeIpic(&m_seqObj, a_data + 1, m_work->m_pixels);
        m_work->m_isDecoded = 1;
        m_work->m_isWaiting = 1;
        m_work->m_frameNumber = frame;
        break;
    case FRAME_P:
        HVQM4DecodePpic(&m_seqObj, a_data + 1, m_work->m_pixels, m_past->m_pixels);
        m_work->m_isDecoded = 1;
        m_work->m_isWaiting = 1;
        m_work->m_frameNumber = frame;
        break;
    case FRAME_B:
        HVQM4DecodeBpic(&m_seqObj, a_data + 1, m_work->m_pixels, m_past->m_pixels, m_future->m_pixels);
        m_work->m_isDecoded = 1;
        m_work->m_isWaiting = 1;
        m_work->m_frameNumber = frame;
        break;
    default:
        return 0;
    }
    if (a_type != FRAME_B) {
        DecodeBuffer* decoded = m_work;
        m_work = m_future;
        m_future = decoded;
    }
    return 1;
}

// 0x800B3D4C
// Reads the block's next records: stops at a video frame, decoded and queued; skips the others, and
// waits after every second one while paused
int HVQM4PlayerEx::ReadRecord() {
    if (m_isQuitting != 0) {
        m_isStopping = 1;
    }
    if (m_state == 4) {
        m_isStopping = 1;
    } else if (m_state == 3) {
        m_isStopping = 1;
    } else if (m_state == 2) {
        m_isStopping = 1;
    } else {
        m_isStopping = 0;
    }
    unsigned int* data;
    unsigned int records = m_blockHeader.m_videoRecordCount + m_blockHeader.m_otherRecordCount;
    while ((unsigned int)m_record < records) {
        m_record++;
        if (g_abortMovie != 0) {
            return 0;
        }
        // What starts a record
        struct {
            /* 0x00 */ unsigned short m_kind;
            /* 0x02 */ unsigned short m_frameType;
            /* 0x04 */ unsigned int m_size;
        } record;
        //! @bug: Read returns -1 at the end of the file, which compares as a huge unsigned number, so
        //! a movie cut short isn't noticed here and record is used without having been read. Nothing
        //! uses this: every movie on the disc is whole
#if AVOID_UB || FIX_BUGS
        if (m_reader.Read(&record, sizeof(record)) < (int)sizeof(record))
#else
        if (m_reader.Read(&record, sizeof(record)) < sizeof(record))
#endif
        {
            return 0;
        }
        unsigned int size = record.m_size;
        if (size > m_dataSize) {
            return 0;
        }
        data = m_data;
#if AVOID_UB || FIX_BUGS
        if (m_reader.Read(data, size) < (int)size || size < 1)
#else
        if (m_reader.Read(data, size) < size || size < 1)
#endif
        {
            return 0;
        }
        unsigned short type = record.m_frameType;
        if (record.m_kind == RECORD_VIDEO) {
            // Waits for a free buffer
            VideoBuffer* buffer;
            while ((buffer = m_buffers->TakeFree()) == 0) {
                unk3F8 = 0;
                if (m_isRunning != 0 && m_calledBuffersFull == 0) {
                    m_calledBuffersFull = 1;
                    m_waitForQueue = 1;
                    if (m_onBuffersFull != 0) {
                        m_onBuffersFull(this, m_callbackData);
                    }
                }
            }
            m_buffers->GiveFree(m_work->bufv);
            m_work->bufv = buffer;
            m_work->m_pixels = buffer->m_data;
            if (!DecodeFrame(type, data)) {
                return 0;
            }
            QueueDecoded();
            return 1;
        }
        if (m_record >= 4 && (m_record & 1) == 0 && m_isStopping != 0) {
            return 1;
        }
        if ((m_record & 1) == 0) {
            if (m_isJustPaused == 0 && m_state == PLAYER_PAUSED) {
                m_pauseCount++;
                for (;;) {
                    if (m_pauseCount <= 0) {
                        break;
                    }
                    if (g_abortMovie != 0 || m_isQuitting != 0) {
                        m_pauseCount = 0;
                        break;
                    }
                }
            }
            m_isJustPaused = 0;
        }
    }
    return 1;
}

// 0x800B4184
// Moves the movie on by one frame; at the end it queues what's left, and waits for that to be shown
// if the buffers were ever full
void HVQM4PlayerEx::Update() {
    unsigned int blocks = m_header.m_blockCount;
    m_frameTime = m_header.m_frameTime;
    m_calledBuffersFull = 0;
    unk428 = 0;
    if (m_block >= blocks || m_isQuitting != 0 || g_abortMovie != 0) {
        if (m_isRunning != 0) {
            QueueDecoded();
            int count = 0;
            for (VideoBuffer* buffer = m_buffers->m_queueHead; buffer != 0; buffer = buffer->m_nextQueued) {
                count++;
            }
            m_framesLeft = count;
            unk3F8 = 0;
            if (m_waitForQueue != 0) {
                while (m_buffers->m_queueHead != 0) {
                }
            }
            m_waitForQueue = 0;
            m_isRunning = 0;
        }
    } else {
        if (m_record < 0) {
#if AVOID_UB
            // a header that's only partly there would be used with the rest of it unset
            if (m_reader.Read(&m_blockHeader, sizeof(m_blockHeader)) < (int)sizeof(m_blockHeader))
#else
            if (m_reader.Read(&m_blockHeader, sizeof(m_blockHeader)) <= 0)
#endif
            {
                m_block = blocks;
                return;
            }
            m_record = 0;
        }
        if (!ReadRecord()) {
            m_record = -1;
            m_block = blocks;
            return;
        }
        if ((unsigned int)m_record >= m_blockHeader.m_videoRecordCount + m_blockHeader.m_otherRecordCount) {
            m_record = -1;
            m_block++;
        }
    }
}

// Closes its file and frees it and its frame buffers
static inline void FreePlayer(HVQM4PlayerEx* a_player) {
    if (a_player != 0) {
        a_player->m_reader.Close();
        if (a_player->m_buffers != 0) {
            free(a_player->m_buffers);
            a_player->m_buffers = 0;
        }
        delete a_player;
    }
}

// 0x800B43E0
// The memory given holds the reader's buffers, the decoder's work area and then the records' data.
// a_mode -1 takes unk418 from the movie's flags.
HVQM4PlayerEx* CreateHVQM4Player(const char* a_name, char* a_buffer, unsigned int a_size, int a_mode,
                                 int* a_error) {
    int err;
    if (a_error == 0) {
        a_error = &err;
    }
    g_abortMovie = 0;
    switch (VIGetTvFormat()) {
    case VI_NTSC:
        g_fieldTime = 16683;
        break;
    case VI_MPAL:
        g_fieldTime = 16683;
        break;
    case VI_PAL:
        g_fieldTime = 20000;
        break;
    }
    if (a_buffer == 0 || a_size < 0x100000) {
        *a_error = 0xE;
        return 0;
    }
    HVQM4PlayerEx* player = new HVQM4PlayerEx;
    if (player == 0) {
        *a_error = 1;
        return 0;
    }
    player->m_buffers = 0;
    player->unk3C8 = 0;
    player->m_data = 0;
    player->m_onBuffersFull = 0;
    player->m_callbackData = 0;
    player->m_state = PLAYER_PLAYING;
    player->m_isJustPaused = 0;
    player->m_isStopping = 0;
    player->m_pauseCount = 0;
    player->m_skipToNewest = 0;
    player->m_missedFrames = 0;
    player->m_block = 0;
    player->m_record = -1;
    if (!player->m_reader.Open(a_name, a_buffer, 0x80000)) {
        FreePlayer(player);
        *a_error = 2;
        return 0;
    }
    a_buffer += 0x80000;
    a_size -= 0x80000;
#if AVOID_UB
    // as with the block headers in Update
    if (player->m_reader.Read(&player->m_header, sizeof(player->m_header)) < (int)sizeof(player->m_header))
#else
    if (player->m_reader.Read(&player->m_header, sizeof(player->m_header)) <= 0)
#endif
    {
        FreePlayer(player);
        *a_error = 3;
        return 0;
    }
    if (strncmp(HVQM4Version, player->m_header.m_version, strlen(HVQM4Version)) != 0) {
        FreePlayer(player);
        *a_error = 4;
        return 0;
    }
    player->m_isInterlaced = 0;
    player->unk418 = 1;
    if (player->m_header.m_video.pad[0] & 3) {
        // Only if its frame rate is the TV's (29.97 or 25 frames a second)
        if ((VIGetTvFormat() == VI_NTSC || VIGetTvFormat() == VI_MPAL) &&
            (player->m_header.m_frameTime == 33366 || player->m_header.m_frameTime == 33367)) {
            player->m_isInterlaced = 1;
        }
        if (VIGetTvFormat() == VI_PAL && player->m_header.m_frameTime == 40000) {
            player->m_isInterlaced = 1;
        }
    }
    if (player->m_isInterlaced == 1) {
        if (a_mode == -1) {
            player->unk418 = player->m_header.m_video.pad[0] & 1;
        } else {
            player->unk418 = a_mode;
        }
    }
    fn_80188758();
    HVQM4InitSeqObj(&player->m_seqObj, &player->m_header.m_video);
    player->m_width = player->m_seqObj.frame_width;
    player->m_height = player->m_seqObj.frame_height;
    unsigned int work = (HVQM4BuffSize(&player->m_seqObj) + 0x1F) & ~0x1F;
    if (work > a_size) {
        FreePlayer(player);
        *a_error = 5;
        return 0;
    }
    HVQM4SetBuffer(&player->m_seqObj, a_buffer);
    a_buffer += work;
    a_size -= work;
    if (!player->decv_open(a_error)) {
        FreePlayer(player);
        return 0;
    }
    player->m_data = (unsigned int*)a_buffer;
    player->m_dataSize = a_size;
    if (player->m_header.m_maxFrameSize > a_size) {
        FreePlayer(player);
        *a_error = 7;
        return 0;
    }
    player->m_waitForQueue = 0;
    player->m_isRunning = 1;
    player->unk3F8 = 1;
    player->m_isQuitting = 0;
    return player;
}

// 0x800B4878
// False, with an error code, if g_abortMovie was set
bool DestroyHVQM4Player(HVQM4PlayerEx* a_player, int* a_error) {
    bool ok = true;
    FreePlayer(a_player);
    if (g_abortMovie != 0) {
        if (a_error != 0) {
            *a_error = 0xD;
        }
        ok = false;
    }
    return ok;
}

// 0x800B4918
// Does nothing, and returns true
bool fn_800B4918(HVQM4PlayerEx* a_player) {
    return true;
}

// 0x800B4920
int HVQM4PlayerEx::IsRunning() {
    return m_isRunning;
}

// 0x800B4928
int HVQM4PlayerEx::GetWidth() {
    return m_width;
}

// 0x800B4930
int HVQM4PlayerEx::GetHeight() {
    return m_height;
}

// 0x800B4938
unsigned char* VideoBuffer::GetData() {
    return m_data;
}

// 0x800B4940
// The next decoded frame to show (NULL if there's none yet); with m_skipToNewest, the newest one
VideoBuffer* HVQM4PlayerEx::GetFrame() {
    VideoBuffer* frame;
    if (g_abortMovie != 0) {
        while ((frame = m_buffers->Dequeue()) != 0) {
        }
    } else {
        frame = m_buffers->Dequeue();
        if (frame != 0 && m_skipToNewest != 0) {
            VideoBuffer* newer;
            while ((newer = m_buffers->Dequeue()) != 0) {
                frame = newer;
            }
        }
        if (frame == 0) {
            m_missedFrames++;
        }
    }
    return frame;
}

// 0x800B4A40
int HVQM4PlayerEx::IsPlaying() {
    return m_state != PLAYER_PLAYING ? 0 : 1;
}

// 0x800B4A50
// Carries on after a pause, dropping the frames already queued
bool HVQM4PlayerEx::Resume() {
    if (m_state != PLAYER_PLAYING) {
        while (m_buffers->Dequeue() != 0) {
        }
        unk3F8 = 1;
    }
    m_state = PLAYER_PLAYING;
    m_skipToNewest = 0;
    if (m_pauseCount > 0) {
        m_pauseCount--;
    }
    return true;
}

// 0x800B4AC8
bool HVQM4PlayerEx::Pause() {
    m_state = PLAYER_PAUSED;
    m_isJustPaused = 1;
    m_skipToNewest = 0;
    if (m_pauseCount > 0) {
        m_pauseCount--;
    }
    return true;
}

// 0x800B4AF8
// Makes it end at the next update
bool HVQM4PlayerEx::Quit() {
    m_isQuitting = 1;
    m_isStopping = 1;
    return true;
}
