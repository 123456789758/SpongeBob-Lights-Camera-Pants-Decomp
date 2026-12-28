#ifndef GAME_COOKIEJAR_H
#define GAME_COOKIEJAR_H

// The file name is made up (the original's isn't known).
// The scripts' cookies (CookieJar.cpp): a number for each name. The names are made up.

class gmMachine;

// A number for each name, kept by a hash that ignores case
class CookieJar {
public:
    CookieJar();
    ~CookieJar();
    void ClearCookies();
    // Adds or changes a cookie; false if there's no room
    bool SetCookie(const char* a_name, int a_value);
    int* GetCookie(const char* a_name);  // NULL if there's none
    int FindCookie(const char* a_name);  // its index, -1 if there's none
    void Remove(const char* a_name);

    struct Cookie {
        /* 0x00 */ int m_hash;
        /* 0x04 */ int m_value;
    };
    /* 0x00 */ Cookie m_cookies[0x80];
    /* 0x400 */ int m_count;
};

CookieJar& GetCookieJar();
void BindCookieLib(gmMachine* a_machine);

#endif
