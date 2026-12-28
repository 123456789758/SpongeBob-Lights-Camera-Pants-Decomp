#ifndef GAME_BM_OPTIONAL_H
#define GAME_BM_OPTIONAL_H

// Beats Me: A value that may be unset.
// The file name is made up (the original's isn't known), and so are the names.

template <class T>
struct BM_Optional {
    // 0x8020FA18
    BM_Optional() : m_isSet(false) {}

    void Set(const T& a_value) {
        m_value = a_value;
        m_isSet = true;
    }

    /* 0x00 */ T m_value;
    /* 0x04 */ bool m_isSet;
};

#endif
