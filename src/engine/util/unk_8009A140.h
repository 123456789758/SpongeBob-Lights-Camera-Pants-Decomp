#ifndef ENGINE_UNK_8009A140_H
#define ENGINE_UNK_8009A140_H

#include "engine/unk_types.h"
#include <stdarg.h>

struct Struct_8009A2A8;
template <class T> struct Struct_8005CC4C;
typedef Struct_8005CC4C<Struct_8009A2A8> Struct_8004C728;

// The engine's string (unk_8009A140.cpp): its characters in a shared buffer, after a header that
// counts the strings sharing it (-1 while its buffer is handed out), its length and its room. Empty
// strings share one buffer.
class Struct_8009A2A8 {
public:
    struct Header {
        // One more has it
        void fn_addRef() { unk0++; }

        /* 0x00 */ int unk0;
        /* 0x04 */ int unk4;
        /* 0x08 */ int unk8;
    };

    // 0x80104A80
    Struct_8009A2A8() {
        unk0 = lbl_804E68E8;
        fn_header()->fn_addRef();
    }
    Struct_8009A2A8(const char* s);
    ~Struct_8009A2A8();
    Struct_8009A2A8(const Struct_8009A2A8& s);
    // n copies of c, and the first n characters of s
    Struct_8009A2A8(char c, int n);
    Struct_8009A2A8(const char* s, int n);
    Struct_8009A2A8& operator=(const char* s);
    Struct_8009A2A8& operator=(const Struct_8009A2A8& s);
    Struct_8009A2A8& operator=(char c);
    Struct_8009A2A8& operator+=(const Struct_8009A2A8& s);
    Struct_8009A2A8& operator+=(char c);
    Struct_8009A2A8& operator+=(const char* s);
    // Empties it
    void fn_8009A2FC();
    // Splits it at each c into out (trimming the parts if trim is set)
    void fn_8009A374(Struct_8004C728* out, char c, bool trim) const;
    // From i (to the end, or n characters), its first n and its last n characters, and from i
    // (to the end)
    Struct_8009A2A8 fn_8009AB30(int i) const;
    Struct_8009A2A8 fn_8009AB68(int i, int n) const;
    Struct_8009A2A8 fn_8009AC64(int n) const;
    Struct_8009A2A8 fn_8009AD08(int n) const;
    Struct_8009A2A8 fn_8009ADB4(int i) const;
    // Lower-cases it (in its own buffer)
    void fn_8009AE88();
    // Takes the white space off its ends, off its end, and off its start
    void fn_8009AEF0();
    void fn_8009AF24();
    void fn_8009AFB8();
    // Takes c, or the given characters, off its start
    void fn_8009B050(char c);
    void fn_8009B0E4(const char* chars);
    // Replaces from with to (how many there were)
    int fn_8009B1B8(char from, char to);
    // Takes out count characters from i (-1 for the rest); its new length
    int fn_8009B250(int i, int count);
    // Where c, any of chars, and s first are in it (from start; -1 if they aren't)
    int fn_8009B318(char c) const;
    int fn_8009B33C(char c, int start) const;
    int fn_8009B3A0(const char* chars, int start) const;
    int fn_8009B408(const char* s) const;
    int fn_8009B42C(const char* s, int start) const;
    // Whether it's s (empty if s is 0)
    bool fn_isEqual(const char* s) const;
    // Sets it from a format
    void fn_8009B4D8(const char* format, ...);
    void fn_8009B564(const char* format, va_list args);
    // Turns forward slashes into back slashes (and lower-cases it)
    void fn_8009B5E0(bool lower);
    // A path's file name, the file name without its extension, and the extension
    Struct_8009A2A8 fn_8009B6A0() const;
    Struct_8009A2A8 fn_8009B800() const;
    Struct_8009A2A8 fn_8009B880() const;
    // Changes a path's extension (none if ext is 0)
    void fn_8009B90C(const char* ext);
    // Hands out its buffer (with room for n), with its length set to n, and takes it back (with its
    // length, or measured if -1)
    char* fn_8009BB1C(int n);
    char* fn_8009BB80(int n);
    void fn_8009BC10(int n);

    // 0x80069074
    // Its characters
    const char* fn_80069074() const { return unk0; }
    // 0x800C2C58
    Header* fn_header() { return (Header*)unk0 - 1; }
    int fn_length() { return fn_header()->unk4; }
    int fn_size() const { return ((Header*)unk0 - 1)->unk4; }

    // A new buffer for n characters
    void fn_8009BC6C(int n);
    // Lets go of h (its own buffer if 0)
    void fn_8009BCF0(Header* h);
    // Gets a buffer of its own, keeping its characters
    void fn_8009BD3C();
    // Gets a buffer of its own with room for n, keeping its characters
    void fn_8009BE20(int n);
    // Gets a buffer of its own for n characters (its characters not kept)
    void fn_8009BF3C(int n);
    // Adds the first n characters of s
    void fn_append(const char* s, int n) {
        if (n != 0) {
            int len = n + fn_header()->unk4;
            Header* h = fn_header();
            if (h->unk0 > 1 || len > h->unk8) {
                fn_8009BC6C(len);
                memcpy(unk0, h + 1, h->unk4);
                memcpy(unk0 + h->unk4, s, n);
                fn_8009BCF0(h);
            } else {
                memcpy(unk0 + h->unk4, s, n);
                fn_header()->unk4 = len;
                unk0[len] = '\0';
            }
        }
    }

    // An empty string (lbl_804E68E8 is laid out like one)
    static const Struct_8009A2A8& fn_empty() { return *(const Struct_8009A2A8*)&lbl_804E68E8; }

    // The empty strings' buffer
    static char* lbl_804E68E8;

    /* 0x00 */ char* unk0;
};

// The hash of a name (the hash tables keyed by name use it)
inline unsigned int fn_hash(const char* name) {
    unsigned int h = 0;
    for (const unsigned char* s = (const unsigned char*)name; *s != 0; s++) {
        h += (h << 5) + *s;
    }
    return h;
}

Struct_8009A2A8 operator+(const Struct_8009A2A8& a, const Struct_8009A2A8& b);
Struct_8009A2A8 operator+(const Struct_8009A2A8& a, const char* b);
Struct_8009A2A8 operator+(const char* a, const Struct_8009A2A8& b);

#endif
