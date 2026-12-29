// The file name is made up (the original's isn't known).
// The clock in ticks, a timer, the date and time (formatting it like strftime, and counting its
// days) and the rebalancing of AVL tree nodes. The names are made up.
#include "engine/util/Clock.h"
#include "dolphin/os.h"
#include <stdio.h>
#include <string.h>

// 0x8009C08C
long long GetTicks() {
    return OSGetTime();
}

// 0x8009C0AC
Stopwatch::Stopwatch() {
    float ticksPerSecond = (long long)OS_TIMER_CLOCK;
    if (ticksPerSecond > 0.0f) {
        m_secondsPerTick = 1.0f / ticksPerSecond;
        Restart();
        return;
    }
}

// 0x8009C120
bool GetDateTime(DateTime* a_date) {
    OSCalendarTime calendar;
    OSTicksToCalendarTime(GetTicks(), &calendar);
    DateTime now;
    now.m_year = calendar.year;
    now.m_month = calendar.mon;
    now.m_day = calendar.mday;
    now.m_hour = calendar.hour;
    now.m_minute = calendar.min;
    now.m_second = calendar.sec;
    *a_date = now;
    return true;
}

// Counted from 1
static inline int DayOfYear(const DateTime* a_date) {
    DateTime newYear(a_date->m_year, 0, 1, 0, 0, 0);
    return CountDays(a_date) - CountDays(&newYear) + 1;
}

// Monday is 0
static inline int WeekDay(const DateTime* a_date) {
    int order[7] = {6, 0, 1, 2, 3, 4, 5};
    return order[(CountDays(a_date) % 7 + 5) % 7];
}

// Without the leap day
static const int s_daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

// 0x8009C188
char* FormatDateTime(DateTime* a_date, const char* a_format, char* a_out) {
    const char* days[7] = {"Monday", "Tuesday", "Wednesday", "Thursday",
                           "Friday", "Saturday", "Sunday"};
    const char* months[12] = {"January", "February", "March",     "April",   "May",      "June",
                              "July",    "August",   "September", "October", "November", "December"};
    const char* shortMonths[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    char* cursor = a_out;
    while (*a_format != '\0') {
        if (*a_format == '%') {
            //! @bug: a format ending in '%' skips its terminator and reads on past it. Nothing uses this: the
            //! one format used is "%d %b %y, %I:%M%p"
#if AVOID_UB || FIX_BUGS
            if (a_format[1] == '\0') {
                break;
            }
#endif
            switch (a_format[1]) {
            case 'a': {
                memcpy(cursor, days[WeekDay(a_date)], 3);
                cursor += 3;
                break;
            }
            case 'A': {
                const char* name = days[WeekDay(a_date)];
                int length = strlen(name);
                memcpy(cursor, name, length);
                cursor += length;
                break;
            }
            case 'b': {
                const char* name = shortMonths[a_date->m_month];
                int length = strlen(name);
                memcpy(cursor, name, length);
                cursor += length;
                break;
            }
            case 'B': {
                const char* name = months[a_date->m_month];
                int length = strlen(name);
                memcpy(cursor, name, length);
                cursor += length;
                break;
            }
            case 'd':
                sprintf(cursor, "%02d", a_date->m_day);
                while (*cursor != '\0') {
                    cursor++;
                }
                break;
            case 'H':
                sprintf(cursor, "%02d", a_date->m_hour);
                while (*cursor != '\0') {
                    cursor++;
                }
                break;
            case 'I': {
                // Midnight and noon are 12
                int hour = a_date->m_hour == 0 || a_date->m_hour == 12 ? 12 : a_date->m_hour % 12;
                sprintf(cursor, "%02d", hour);
                while (*cursor != '\0') {
                    cursor++;
                }
                break;
            }
            case 'j': {
                sprintf(cursor, "%03d", DayOfYear(a_date));
                while (*cursor != '\0') {
                    cursor++;
                }
                break;
            }
            case 'm':
                sprintf(cursor, "%02d", a_date->m_month + 1);
                while (*cursor != '\0') {
                    cursor++;
                }
                break;
            case 'M':
                sprintf(cursor, "%02d", a_date->m_minute);
                while (*cursor != '\0') {
                    cursor++;
                }
                break;
            case 'p':
                sprintf(cursor, "%s", a_date->m_hour >= 12 ? "PM" : "AM");
                while (*cursor != '\0') {
                    cursor++;
                }
                break;
            case 'S':
                sprintf(cursor, "%02d", a_date->m_second);
                while (*cursor != '\0') {
                    cursor++;
                }
                break;
            case 'y':
                sprintf(cursor, "%02d", a_date->m_year % 100);
                while (*cursor != '\0') {
                    cursor++;
                }
                break;
            case 'Y':
                sprintf(cursor, "%d", a_date->m_year);
                while (*cursor != '\0') {
                    cursor++;
                }
                break;
            case '%':
                *cursor++ = '%';
                break;
            }
            a_format += 2;
        } else {
            *cursor++ = *a_format++;
        }
    }
    *cursor = '\0';
    return a_out;
}

// By the Julian calendar before 1582
static inline bool IsLeapYear(int a_year) {
    if (a_year % 4 != 0) {
        return false;
    }
    if (a_year < 1582) {
        return true;
    }
    if (a_year % 100 != 0) {
        return true;
    }
    if (a_year % 400 != 0) {
        return false;
    }
    return true;
}

// 0x8009C810
unsigned int CountDays(const DateTime* a_date) {
    int year = a_date->m_year - 1;
    unsigned int days = year * 365 + year / 4 - year / 100 + year / 400;
    if (year > 1582) {
        days += 12;
    } else {
        days += year / 100;
        days -= year / 400;
    }
    for (int month = 0; month < a_date->m_month; month++) {
        int monthDays;
        if (a_date->m_year == 1582 && month == 9) {
            // October 1582 lost 10 days
            monthDays = 21;
        } else {
            monthDays = s_daysInMonth[month] + (month == 1 && IsLeapYear(a_date->m_year) ? 1 : 0);
        }
        days += monthDays;
    }
    days += a_date->m_day;
    if (days > 577737) {
        days -= 10;
    }
    return days;
}

// Single rotations: a child of a_node comes up in its place
static inline AvlNode* RotateLeft(AvlNode* a_node) {
    AvlNode* child = a_node->m_right;
    a_node->m_right = child->m_left;
    child->m_left = a_node;
    return child;
}

static inline AvlNode* RotateRight(AvlNode* a_node) {
    AvlNode* child = a_node->m_left;
    a_node->m_left = child->m_right;
    child->m_right = a_node;
    return child;
}

// 0x8009C980
AvlNode* AvlRebalanceLeftGrown(AvlNode* a_node, int* a_changed) {
    AvlNode* left = a_node->m_left;
    switch (left->m_balance) {
    case AVL_LEFT_HEAVY:
        left->m_balance = AVL_EVEN;
        a_node->m_balance = AVL_EVEN;
        a_node = RotateRight(a_node);
        *a_changed = 0;
        break;
    case AVL_RIGHT_HEAVY: {
        AvlNode* middle = left->m_right;
        switch (middle->m_balance) {
        case AVL_LEFT_HEAVY:
            a_node->m_balance = AVL_RIGHT_HEAVY;
            left->m_balance = AVL_EVEN;
            break;
        case AVL_EVEN:
            left->m_balance = AVL_EVEN;
            a_node->m_balance = AVL_EVEN;
            break;
        case AVL_RIGHT_HEAVY:
            a_node->m_balance = AVL_EVEN;
            left->m_balance = AVL_LEFT_HEAVY;
            break;
        }
        middle->m_balance = AVL_EVEN;
        a_node->m_left = RotateLeft(left);
        a_node = RotateRight(a_node);
        *a_changed = 0;
        break;
    }
    }
    return a_node;
}

// 0x8009CA74
AvlNode* AvlRebalanceRightGrown(AvlNode* a_node, int* a_changed) {
    AvlNode* right = a_node->m_right;
    switch (right->m_balance) {
    case AVL_RIGHT_HEAVY:
        right->m_balance = AVL_EVEN;
        a_node->m_balance = AVL_EVEN;
        a_node = RotateLeft(a_node);
        *a_changed = 0;
        break;
    case AVL_LEFT_HEAVY: {
        AvlNode* middle = right->m_left;
        switch (middle->m_balance) {
        case AVL_RIGHT_HEAVY:
            a_node->m_balance = AVL_LEFT_HEAVY;
            right->m_balance = AVL_EVEN;
            break;
        case AVL_EVEN:
            right->m_balance = AVL_EVEN;
            a_node->m_balance = AVL_EVEN;
            break;
        case AVL_LEFT_HEAVY:
            a_node->m_balance = AVL_EVEN;
            right->m_balance = AVL_RIGHT_HEAVY;
            break;
        }
        middle->m_balance = AVL_EVEN;
        a_node->m_right = RotateRight(right);
        a_node = RotateLeft(a_node);
        *a_changed = 0;
        break;
    }
    }
    return a_node;
}

// 0x8009CB60
AvlNode* AvlRebalanceLeftShrunk(AvlNode* a_node, int* a_changed) {
    AvlNode* right = a_node->m_right;
    *a_changed = 1;
    switch (a_node->m_balance) {
    case AVL_LEFT_HEAVY:
        a_node->m_balance = AVL_EVEN;
        break;
    case AVL_RIGHT_HEAVY:
        if (right->m_balance == AVL_RIGHT_HEAVY) {
            right->m_balance = AVL_EVEN;
            a_node->m_balance = AVL_EVEN;
            a_node = RotateLeft(a_node);
        } else if (right->m_balance == AVL_EVEN) {
            a_node->m_balance = AVL_RIGHT_HEAVY;
            right->m_balance = AVL_LEFT_HEAVY;
            a_node = RotateLeft(a_node);
            *a_changed = 0;
        } else {
            switch (right->m_left->m_balance) {
            case AVL_LEFT_HEAVY:
                a_node->m_balance = AVL_EVEN;
                right->m_balance = AVL_RIGHT_HEAVY;
                break;
            case AVL_RIGHT_HEAVY:
                a_node->m_balance = AVL_LEFT_HEAVY;
                right->m_balance = AVL_EVEN;
                break;
            case AVL_EVEN:
                a_node->m_balance = AVL_EVEN;
                right->m_balance = AVL_EVEN;
                break;
            }
            right->m_left->m_balance = AVL_EVEN;
            a_node->m_right = RotateRight(right);
            a_node = RotateLeft(a_node);
        }
        break;
    default:
        a_node->m_balance = AVL_RIGHT_HEAVY;
        *a_changed = 0;
        break;
    }
    return a_node;
}

// 0x8009CC9C
AvlNode* AvlRebalanceRightShrunk(AvlNode* a_node, int* a_changed) {
    AvlNode* left = a_node->m_left;
    *a_changed = 1;
    switch (a_node->m_balance) {
    case AVL_RIGHT_HEAVY:
        a_node->m_balance = AVL_EVEN;
        break;
    case AVL_LEFT_HEAVY:
        if (left->m_balance == AVL_LEFT_HEAVY) {
            left->m_balance = AVL_EVEN;
            a_node->m_balance = AVL_EVEN;
            a_node = RotateRight(a_node);
        } else if (left->m_balance == AVL_EVEN) {
            a_node->m_balance = AVL_LEFT_HEAVY;
            left->m_balance = AVL_RIGHT_HEAVY;
            a_node = RotateRight(a_node);
            *a_changed = 0;
        } else {
            switch (left->m_right->m_balance) {
            case AVL_RIGHT_HEAVY:
                a_node->m_balance = AVL_EVEN;
                left->m_balance = AVL_LEFT_HEAVY;
                break;
            case AVL_LEFT_HEAVY:
                a_node->m_balance = AVL_RIGHT_HEAVY;
                left->m_balance = AVL_EVEN;
                break;
            case AVL_EVEN:
                a_node->m_balance = AVL_EVEN;
                left->m_balance = AVL_EVEN;
                break;
            }
            left->m_right->m_balance = AVL_EVEN;
            a_node->m_left = RotateLeft(left);
            a_node = RotateRight(a_node);
        }
        break;
    default:
        a_node->m_balance = AVL_LEFT_HEAVY;
        *a_changed = 0;
        break;
    }
    return a_node;
}

// 0x8009CDCC
int AvlReplaceWithLast(AvlNode** a_removed, AvlNode** a_link, int* a_changed) {
    *a_changed = 1;
    if (*a_link == 0) {
        return false;
    }
    if ((*a_link)->m_right != 0) {
        if (!AvlReplaceWithLast(a_removed, &(*a_link)->m_right, a_changed)) {
            return false;
        }
        if (*a_changed == 1) {
            *a_link = AvlRebalanceRightShrunk(*a_link, a_changed);
        }
        return true;
    }
    AvlNode* node = *a_link;
    *a_link = node->m_left;
    node->m_left = (*a_removed)->m_left;
    node->m_right = (*a_removed)->m_right;
    node->m_balance = (*a_removed)->m_balance;
    *a_removed = node;
    return true;
}

// 0x8009D0B0
int AvlReplaceWithFirst(AvlNode** a_removed, AvlNode** a_link, int* a_changed) {
    *a_changed = 1;
    if (*a_link == 0) {
        return false;
    }
    if ((*a_link)->m_left != 0) {
        if (!AvlReplaceWithFirst(a_removed, &(*a_link)->m_left, a_changed)) {
            return false;
        }
        if (*a_changed == 1) {
            *a_link = AvlRebalanceLeftShrunk(*a_link, a_changed);
        }
        return true;
    }
    AvlNode* node = *a_link;
    *a_link = node->m_right;
    node->m_left = (*a_removed)->m_left;
    node->m_right = (*a_removed)->m_right;
    node->m_balance = (*a_removed)->m_balance;
    *a_removed = node;
    return true;
}
