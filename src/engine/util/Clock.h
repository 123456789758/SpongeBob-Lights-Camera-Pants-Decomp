#ifndef ENGINE_CLOCK_H
#define ENGINE_CLOCK_H

// The file name is made up (the original's isn't known).
// The time (ticks, a timer, date and time), AVL tree rebalancing and a pair of floats. The names
// are made up; unknown things keep their address names.

// The time in ticks (OSGetTime)
long long GetTicks();

// A date and time
struct DateTime {
    DateTime() {}
    DateTime(int a_year, int a_month, int a_day, int a_hour, int a_minute, int a_second) {
        m_year = a_year;
        m_month = a_month;
        m_day = a_day;
        m_hour = a_hour;
        m_minute = a_minute;
        m_second = a_second;
    }

    /* 0x00 */ int m_year;
    /* 0x04 */ int m_month;  // from 0
    /* 0x08 */ int m_day;    // of the month
    /* 0x0C */ int m_hour;
    /* 0x10 */ int m_minute;
    /* 0x14 */ int m_second;
};

// The date and time now
bool GetDateTime(DateTime* a_date);
// Formats it (like strftime) into a_out
char* FormatDateTime(DateTime* a_date, const char* a_format, char* a_out);
// Days from the start of the calendar
unsigned int CountDays(const DateTime* a_date);

// The balance of an AVL node
enum { AVL_LEFT_HEAVY, AVL_EVEN, AVL_RIGHT_HEAVY };

// A node of an AVL tree
struct AvlNode {
    /* 0x00 */ int m_balance;
    /* 0x04 */ AvlNode* m_left;
    /* 0x08 */ AvlNode* m_right;
};

// Rebalances a_node after its left or right side grew or shrank, and returns the new root of the
// subtree; a_changed is cleared once the height is unchanged
AvlNode* AvlRebalanceLeftGrown(AvlNode* a_node, int* a_changed);
AvlNode* AvlRebalanceRightGrown(AvlNode* a_node, int* a_changed);
AvlNode* AvlRebalanceLeftShrunk(AvlNode* a_node, int* a_changed);
AvlNode* AvlRebalanceRightShrunk(AvlNode* a_node, int* a_changed);
// Takes the last (first) node under *a_link and puts it in the place of *a_removed
int AvlReplaceWithLast(AvlNode** a_removed, AvlNode** a_link, int* a_changed);
int AvlReplaceWithFirst(AvlNode** a_removed, AvlNode** a_link, int* a_changed);

// A timer
class Stopwatch {
public:
    Stopwatch();
    void Restart();
    // Seconds since it was last read, and since it started
    float Lap();
    float Elapsed() { return m_secondsPerTick * (GetTicks() - m_startTime); }

    /* 0x00 */ float m_secondsPerTick;            // seconds per tick
    /* 0x08 */ long long m_lastTime;  // when it was last read
    /* 0x10 */ long long m_startTime;       // when it started
    /* 0x18 */ int unk18[2];                // never used
};

inline void Stopwatch::Restart() {
    long long now = GetTicks();
    m_lastTime = now;
    m_startTime = now;
}

inline float Stopwatch::Lap() {
    long long now = GetTicks();
    long long ticks = now - m_lastTime;
    if (ticks != 0) {
        m_lastTime = now;
        return m_secondsPerTick * ticks;
    }
    return 0.0f;
}

// A pair of floats (x, y)
struct Vector2f {
    Vector2f() {}
    Vector2f(float a_x, float a_y) {
        x = a_x;
        y = a_y;
    }
    Vector2f(const Vector2f& a_other) : x(a_other.x), y(a_other.y) {}

    /* 0x00 */ float x;  // x
    /* 0x04 */ float y;  // y
};

// The zero pair (Vector2f.cpp)
extern Vector2f g_zeroVector2f;

#endif
