#ifndef ENGINE_UNK_80098F50_H
#define ENGINE_UNK_80098F50_H

#include <cstring>

class Struct_8009A2A8;

// The streams: their base and a buffer in front of one (unk_80098734.cpp), a stream on memory
// (unk_80098CF0.cpp), a file on the disc (unk_80098F50.cpp), and the archives and a file that may be
// inside one (unk_800994B4.cpp). Placeholder names throughout.

// A stream of bytes: its last error and what it can do (1 read, 2 write, 4 size,
// 8 seek, 0x10 tell, 0x20 read ahead)
class Struct_80098C90 {
public:
    Struct_80098C90() {
        unk8 = -1;
        unkC = 0;
    }
    virtual ~Struct_80098C90() {}
    // Seeks (whence 0 from the start, 1 from here, 2 from the end)
    virtual int fn_vtC(int offset, int whence) = 0;
    // Where it is, and its size
    virtual int fn_vt10() = 0;
    virtual int fn_vt14() = 0;
    // Reads and writes (how many bytes were)
    virtual int fn_vt18(void* buf, int size) = 0;
    virtual int fn_vt1C(const void* buf, int size) = 0;
    // Starts reading size bytes at offset into buf (returning the request), and checks on a request
    // (1 while it's reading, 2 or 3 once it's done; status gets its state)
    // 0x80098CD8
    virtual int fn_vt20(void* buf, int offset, int size) {
        return 0;
    }
    // 0x80098CE0
    virtual int fn_vt24(int request, void* status) {
        return 0;
    }
    // Flushes it
    // 0x80098CE8
    virtual int fn_vt28() {
        return -1;
    }

    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ unsigned int unkC;
};

// A buffer in front of a stream, for reading or for writing
class Struct_80098734 {
public:
    Struct_80098734(Struct_80098C90* stream, bool write, int size, int a);
    ~Struct_80098734();
    // Gives back what's read ahead (or writes out what's buffered)
    int fn_80098844();
    // Skips (or pads with fill) up to a multiple of n
    void fn_800988D8(unsigned int n, char fill);
    int fn_80098A94(void* buf, unsigned int size);
    int fn_80098BB4(const void* buf, unsigned int size);
    int fn_read(void* buf, unsigned int size);
    int fn_write(const void* buf, unsigned int size);
    // Where it's at, in the stream
    unsigned int fn_tell();

    // The buffer, the end of what's in it, and where it's at
    /* 0x00 */ char* unk0;
    /* 0x04 */ char* unk4;
    /* 0x08 */ char* unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ Struct_80098C90* unk14;
    /* 0x18 */ bool unk18;
};

inline int Struct_80098734::fn_read(void* buf, unsigned int size) {
    if (unk8 + size <= unk4) {
        memcpy(buf, unk8, size);
        unk8 += size;
        return size;
    }
    return fn_80098A94(buf, size);
}

inline int Struct_80098734::fn_write(const void* buf, unsigned int size) {
    if (unk8 + size <= unk4) {
        memcpy(unk8, buf, size);
        unk8 += size;
        return size;
    }
    return fn_80098BB4(buf, size);
}

// A stream on memory
class Struct_80098CF0 : public Struct_80098C90 {
public:
    Struct_80098CF0();
    virtual ~Struct_80098CF0();
    virtual int fn_vtC(int offset, int whence);
    virtual int fn_vt10();
    virtual int fn_vt14();
    virtual int fn_vt18(void* buf, int size);
    virtual int fn_vt1C(const void* buf, int size);
    virtual int fn_vt28();
    // Uses buf (size bytes in it, room for capacity)
    void fn_80098F2C(void* buf, unsigned int size, unsigned int capacity);

    // Where it's at, its size, its room and its memory
    /* 0x10 */ unsigned int unk10;
    /* 0x14 */ unsigned int unk14;
    /* 0x18 */ unsigned int unk18;
    /* 0x1C */ char* unk1C;
};

// A file on the disc (or the host)
class Struct_80098F50 : public Struct_80098C90 {
public:
    Struct_80098F50();
    virtual ~Struct_80098F50();
    virtual int fn_vtC(int offset, int whence);
    virtual int fn_vt10();
    virtual int fn_vt14();
    virtual int fn_vt18(void* buf, int size);
    virtual int fn_vt1C(const void* buf, int size);
    virtual int fn_vt20(void* buf, int offset, int size);
    virtual int fn_vt24(int request, void* status);
    virtual int fn_vt28();
    // Opens it (0xE makes a new file to write)
    bool fn_80098FF4(const char* name, int mode);
    // Closes it
    void fn_8009912C();

    /* 0x10 */ void* unk10;
};

// A file being read, from an archive if one has it
class Struct_80099910 : public Struct_80098C90 {
public:
    Struct_80099910();
    virtual ~Struct_80099910();
    virtual int fn_vtC(int offset, int whence);
    virtual int fn_vt10();
    virtual int fn_vt14();
    virtual int fn_vt18(void* buf, int size);
    virtual int fn_vt1C(const void* buf, int size);
    virtual int fn_vt20(void* buf, int offset, int size);
    virtual int fn_vt24(int request, void* status);
    virtual int fn_vt28();
    bool fn_800999C8(const char* name, unsigned int mode);
    // Closes it
    void fn_80099B60();

    /* 0x10 */ void* unk10;
    // Where it starts in its archive (0 if it isn't in one), and its size
    /* 0x14 */ unsigned int unk14;
    /* 0x18 */ unsigned int unk18;
};

// The archives (unk_800994B4.cpp): frees them all, opens one, closes one, the name of the archive a
// file is in (or the file's own), and where a file is in them
void fn_800994B4();
class Struct_80096234* fn_80099558(const char* name);
bool fn_80099614(class Struct_80096234* archive);
Struct_8009A2A8 fn_800996DC(const char* name);
int fn_800997A8(const char* name, unsigned int* offset);

#endif
