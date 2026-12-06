#include <locale>
#include <cstring>

#pragma options align=native
#pragma warn_padding off

struct lconv __lconv = {
    ".",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    0x7F,
    0x7F,
    0x7F,
    0x7F,
    0x7F,
    0x7F,
    0x7F,
    "",
    0x7F,
    0x7F,
    0x7F,
    0x7F,
    0x7F,
    0x7F,
    0x7F
};
#pragma warn_padding reset
#pragma options align=reset

char* setlocale(int category, const char* locale) {
    if (locale == NULL || !strcmp(locale, "C") || !strcmp(locale, ""))
        return "C";

    return NULL;
}

struct lconv* localeconv(void) {
    return &__lconv;
}
