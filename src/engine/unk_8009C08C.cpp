// The file name is made up (the original's isn't known).
// The time: the clock in ticks, a timer, the date and time now, formatting a date (like strftime)
// and counting its days, then the rebalancing of a balanced (AVL) tree's nodes. The names are made
// up.
// NON-MATCHING: 8 of 12 functions still differ slightly (fn_8009C188's register choices in the hour and
// day-of-year cases, the four AVL rebalancing functions' registers and blocks: the target keeps the
// parameter in r3 and returns the rotated node through a moved copy, and the deletion's recursion
// unrolls with its registers numbered the other way).
#include "engine/unk_8009C08C.h"
#include "dolphin/os.h"
#include <stdio.h>
#include <string.h>

long long fn_8009C08C() {
    return OSGetTime();
}

Struct_8009C0AC::Struct_8009C0AC() {
    float rate = (long long)OS_TIMER_CLOCK;
    if (rate > 0.0f) {
        unk0 = 1.0f / rate;
        fn_restart();
        return;
    }
}

bool fn_8009C120(Struct_8009C120* d) {
    // NON-MATCHING: register allocation, stack layout
    OSCalendarTime t;
    OSTicksToCalendarTime(fn_8009C08C(), &t);
    *d = Struct_8009C120(t.year, t.mon, t.mday, t.hour, t.min, t.sec);
    return true;
}

// The day of the year of d, counted from 1
static inline int fn_dayOfYear(const Struct_8009C120* d) {
    Struct_8009C120 start(d->unk0, 0, 1, 0, 0, 0);
    return fn_8009C810(d) - fn_8009C810(&start) + 1;
}

// The weekday of d, counted from Monday as 0
static inline int fn_weekday(const Struct_8009C120* d) {
    int order[7] = {6, 0, 1, 2, 3, 4, 5};
    return order[(fn_8009C810(d) % 7 + 5) % 7];
}

// The days in each month (February's without the leap day)
static const int lbl_80385624[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

char* fn_8009C188(const Struct_8009C120* d, const char* format, char* out) {
    // NON-MATCHING: instruction order; register allocation, stack layout
    const char* days[7] = {"Monday", "Tuesday", "Wednesday", "Thursday",
                           "Friday", "Saturday", "Sunday"};
    const char* months[12] = {"January", "February", "March",     "April",   "May",      "June",
                              "July",    "August",   "September", "October", "November", "December"};
    const char* shortMonths[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    char* s = out;
    while (*format != '\0') {
        if (*format == '%') {
            switch (format[1]) {
            case 'a': {
                memcpy(s, days[fn_weekday(d)], 3);
                s += 3;
                break;
            }
            case 'A': {
                const char* name = days[fn_weekday(d)];
                int n = strlen(name);
                memcpy(s, name, n);
                s += n;
                break;
            }
            case 'b': {
                const char* name = shortMonths[d->unk4];
                int n = strlen(name);
                memcpy(s, name, n);
                s += n;
                break;
            }
            case 'B': {
                const char* name = months[d->unk4];
                int n = strlen(name);
                memcpy(s, name, n);
                s += n;
                break;
            }
            case 'd':
                sprintf(s, "%02d", d->unk8);
                while (*s != '\0') {
                    s++;
                }
                break;
            case 'H':
                sprintf(s, "%02d", d->unkC);
                while (*s != '\0') {
                    s++;
                }
                break;
            case 'I': {
                int h = d->unkC;
                bool twelve = false;
                if (h == 0 || h == 12) {
                    twelve = true;
                }
                int hour = twelve ? 12 : h % 12;
                sprintf(s, "%02d", hour);
                while (*s != '\0') {
                    s++;
                }
                break;
            }
            case 'j': {
                sprintf(s, "%03d", fn_dayOfYear(d));
                while (*s != '\0') {
                    s++;
                }
                break;
            }
            case 'm':
                sprintf(s, "%02d", d->unk4 + 1);
                while (*s != '\0') {
                    s++;
                }
                break;
            case 'M':
                sprintf(s, "%02d", d->unk10);
                while (*s != '\0') {
                    s++;
                }
                break;
            case 'p':
                sprintf(s, "%s", d->unkC >= 12 ? "PM" : "AM");
                while (*s != '\0') {
                    s++;
                }
                break;
            case 'S':
                sprintf(s, "%02d", d->unk14);
                while (*s != '\0') {
                    s++;
                }
                break;
            case 'y':
                sprintf(s, "%02d", d->unk0 % 100);
                while (*s != '\0') {
                    s++;
                }
                break;
            case 'Y':
                sprintf(s, "%d", d->unk0);
                while (*s != '\0') {
                    s++;
                }
                break;
            case '%':
                *s++ = '%';
                break;
            }
            format += 2;
        } else {
            *s++ = *format++;
        }
    }
    *s = '\0';
    return out;
}

// Whether year is a leap year (by the Julian calendar before 1582)
static inline bool fn_isLeap(int year) {
    if (year % 4 != 0) {
        return false;
    }
    if (year < 1582) {
        return true;
    }
    if (year % 100 != 0) {
        return true;
    }
    if (year % 400 != 0) {
        return false;
    }
    return true;
}

unsigned int fn_8009C810(const Struct_8009C120* d) {
    int y = d->unk0 - 1;
    unsigned int days = y * 365 + y / 4 - y / 100 + y / 400;
    if (y > 1582) {
        days += 12;
    } else {
        days += y / 100;
        days -= y / 400;
    }
    for (int m = 0; m < d->unk4; m++) {
        int count;
        if (d->unk0 == 1582 && m == 9) {
            // October 1582 lost 10 days
            count = 21;
        } else {
            count = lbl_80385624[m] + (m == 1 && fn_isLeap(d->unk0) ? 1 : 0);
        }
        days += count;
    }
    days += d->unk8;
    if (days > 577737) {
        days -= 10;
    }
    return days;
}

// Single rotations: l (the right child of l's parent p) comes up
static inline Struct_8009C980* fn_rotateLeft(Struct_8009C980* p) {
    Struct_8009C980* n = p->unk8;
    p->unk8 = n->unk4;
    n->unk4 = p;
    return n;
}

static inline Struct_8009C980* fn_rotateRight(Struct_8009C980* p) {
    Struct_8009C980* n = p->unk4;
    p->unk4 = n->unk8;
    n->unk8 = p;
    return n;
}

Struct_8009C980* fn_8009C980(Struct_8009C980* p, int* changed) {
    // NON-MATCHING: branch layout (1 more instruction than the original)
    Struct_8009C980* l = p->unk4;
    switch (l->unk0) {
    case 1:
        return p;
    case 0:
        l->unk0 = 1;
        p->unk0 = 1;
        p = fn_rotateRight(p);
        *changed = 0;
        break;
    case 2: {
        Struct_8009C980* lr = l->unk8;
        switch (lr->unk0) {
        case 0:
            p->unk0 = 2;
            l->unk0 = 1;
            break;
        case 1:
            l->unk0 = 1;
            p->unk0 = 1;
            break;
        case 2:
            p->unk0 = 1;
            l->unk0 = 0;
            break;
        }
        lr->unk0 = 1;
        p->unk4 = fn_rotateLeft(l);
        p = fn_rotateRight(p);
        *changed = 0;
        break;
    }
    }
    return p;
}

Struct_8009C980* fn_8009CA74(Struct_8009C980* p, int* changed) {
    // NON-MATCHING: branch layout (2 more instructions than the original)
    Struct_8009C980* r = p->unk8;
    switch (r->unk0) {
    case 1:
        return p;
    case 2:
        r->unk0 = 1;
        p->unk0 = 1;
        p = fn_rotateLeft(p);
        *changed = 0;
        break;
    case 0: {
        Struct_8009C980* rl = r->unk4;
        switch (rl->unk0) {
        case 2:
            p->unk0 = 0;
            r->unk0 = 1;
            break;
        case 1:
            r->unk0 = 1;
            p->unk0 = 1;
            break;
        case 0:
            p->unk0 = 1;
            r->unk0 = 2;
            break;
        }
        rl->unk0 = 1;
        p->unk8 = fn_rotateRight(r);
        p = fn_rotateLeft(p);
        *changed = 0;
        break;
    }
    }
    return p;
}

Struct_8009C980* fn_8009CB60(Struct_8009C980* p, int* changed) {
    // NON-MATCHING: register moves, loads and stores; register allocation (2 fewer instructions than the original)
    Struct_8009C980* r = p->unk8;
    *changed = 1;
    switch (p->unk0) {
    case 1:
        break;
    case 0:
        p->unk0 = 1;
        return p;
    case 2:
        if (r->unk0 == 2) {
            r->unk0 = 1;
            p->unk0 = 1;
            return fn_rotateLeft(p);
        }
        if (r->unk0 == 1) {
            p->unk0 = 2;
            r->unk0 = 0;
            p = fn_rotateLeft(p);
            *changed = 0;
            return p;
        }
        Struct_8009C980* rl = r->unk4;
        switch (rl->unk0) {
        case 0:
            p->unk0 = 1;
            r->unk0 = 2;
            break;
        case 2:
            p->unk0 = 0;
            r->unk0 = 1;
            break;
        case 1:
            p->unk0 = 1;
            r->unk0 = 1;
            break;
        }
        rl->unk0 = 1;
        p->unk8 = fn_rotateRight(r);
        return fn_rotateLeft(p);
    }
    p->unk0 = 2;
    *changed = 0;
    return p;
}

Struct_8009C980* fn_8009CC9C(Struct_8009C980* p, int* changed) {
    // NON-MATCHING: register moves, loads and stores; register allocation (2 fewer instructions than the original)
    Struct_8009C980* l = p->unk4;
    *changed = 1;
    switch (p->unk0) {
    case 1:
        break;
    case 2:
        p->unk0 = 1;
        return p;
    case 0:
        if (l->unk0 == 0) {
            l->unk0 = 1;
            p->unk0 = 1;
            return fn_rotateRight(p);
        }
        if (l->unk0 == 1) {
            p->unk0 = 0;
            l->unk0 = 2;
            p = fn_rotateRight(p);
            *changed = 0;
            return p;
        }
        Struct_8009C980* lr = l->unk8;
        switch (lr->unk0) {
        case 2:
            p->unk0 = 1;
            l->unk0 = 0;
            break;
        case 0:
            p->unk0 = 2;
            l->unk0 = 1;
            break;
        case 1:
            p->unk0 = 1;
            l->unk0 = 1;
            break;
        }
        lr->unk0 = 1;
        p->unk4 = fn_rotateLeft(l);
        return fn_rotateRight(p);
    }
    p->unk0 = 0;
    *changed = 0;
    return p;
}

int fn_8009CDCC(Struct_8009C980** del, Struct_8009C980** link, int* changed) {
    // NON-MATCHING: instruction order; register allocation
    *changed = 1;
    Struct_8009C980* n = *link;
    if (n == 0) {
        return false;
    }
    if (n->unk8 != 0) {
        if (!fn_8009CDCC(del, &n->unk8, changed)) {
            return false;
        }
        if (*changed == 1) {
            *link = fn_8009CC9C(*link, changed);
        }
        return true;
    }
    *link = n->unk4;
    n->unk4 = (*del)->unk4;
    n->unk8 = (*del)->unk8;
    n->unk0 = (*del)->unk0;
    *del = n;
    return true;
}

int fn_8009D0B0(Struct_8009C980** del, Struct_8009C980** link, int* changed) {
    // NON-MATCHING: instruction order; register allocation
    *changed = 1;
    Struct_8009C980* n = *link;
    if (n == 0) {
        return false;
    }
    if (n->unk4 != 0) {
        if (!fn_8009D0B0(del, &n->unk4, changed)) {
            return false;
        }
        if (*changed == 1) {
            *link = fn_8009CB60(*link, changed);
        }
        return true;
    }
    *link = n->unk8;
    n->unk4 = (*del)->unk4;
    n->unk8 = (*del)->unk8;
    n->unk0 = (*del)->unk0;
    *del = n;
    return true;
}

// A pair of floats, zero to start with
struct Struct_8009D394 {
    Struct_8009D394(float a, float b) {
        unk0 = a;
        unk4 = b;
    }

    float unk0;
    float unk4;
};

Struct_8009D394 lbl_804E68F0(0.0f, 0.0f);
