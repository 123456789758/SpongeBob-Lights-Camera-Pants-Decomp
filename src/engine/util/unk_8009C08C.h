#ifndef ENGINE_UNK_8009C08C_H
#define ENGINE_UNK_8009C08C_H

// The time, in ticks (OSGetTime)
long long fn_8009C08C();

// A date and time: the year, the month (from 0), the day of the month, and the hour, minute and
// second
struct Struct_8009C120 {
    Struct_8009C120() {}
    Struct_8009C120(int year, int month, int day, int hour, int minute, int second) {
        unk0 = year;
        unk4 = month;
        unk8 = day;
        unkC = hour;
        unk10 = minute;
        unk14 = second;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
};

// The date and time now
bool fn_8009C120(Struct_8009C120* d);
// Formats d (like strftime) into out
char* fn_8009C188(Struct_8009C120* d, const char* format, char* out);
// The days from the start of the calendar to d
unsigned int fn_8009C810(const Struct_8009C120* d);

// A node of a balanced (AVL) tree: its balance (0 left heavy, 1 even, 2 right heavy) and its
// children
struct Struct_8009C980 {
    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_8009C980* unk4;
    /* 0x08 */ Struct_8009C980* unk8;
};

// Rebalances p after its left (right) side grew, or after its left (right) side shrank; changed is
// cleared once p's height is unchanged
Struct_8009C980* fn_8009C980(Struct_8009C980* p, int* changed);
Struct_8009C980* fn_8009CA74(Struct_8009C980* p, int* changed);
Struct_8009C980* fn_8009CB60(Struct_8009C980* p, int* changed);
Struct_8009C980* fn_8009CC9C(Struct_8009C980* p, int* changed);
// Puts the last (first) node under *link in the place of *del
int fn_8009CDCC(Struct_8009C980** del, Struct_8009C980** link, int* changed);
int fn_8009D0B0(Struct_8009C980** del, Struct_8009C980** link, int* changed);

// A timer (unk_8009C08C.cpp)
class Struct_8009C0AC {
public:
    Struct_8009C0AC();
    // Starts it again
    void fn_restart();
    // The seconds since it was last read (0 if none), and since it started
    float fn_lap();
    float fn_elapsed() { return unk0 * (fn_8009C08C() - unk10); }

    // Seconds per tick
    /* 0x00 */ float unk0;
    // When it was last read, and when it started
    /* 0x08 */ long long unk8;
    /* 0x10 */ long long unk10;
    /* 0x18 */ int unk18[2];
};

inline void Struct_8009C0AC::fn_restart() {
    long long now = fn_8009C08C();
    unk8 = now;
    unk10 = now;
}

inline float Struct_8009C0AC::fn_lap() {
    long long now = fn_8009C08C();
    long long t = now - unk8;
    if (t != 0) {
        unk8 = now;
        return unk0 * t;
    }
    return 0.0f;
}

// A pair of floats
struct Struct_8009D394 {
    Struct_8009D394() {}
    Struct_8009D394(float a, float b) {
        unk0 = a;
        unk4 = b;
    }
    Struct_8009D394(const Struct_8009D394& v) : unk0(v.unk0), unk4(v.unk4) {}

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

// The zero pair (unk_8009D394.cpp)
extern Struct_8009D394 lbl_804E68F0;

#endif
