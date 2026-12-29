// The file name is made up (the original's isn't known).
// The engine's string: copies share a counted buffer until one changes it. The names are made up.
#include "engine/util/SharedString.h"
#include "engine/sound/StringArray.h"
#include "engine/memory/EngineHeap.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

extern "C" {
// Both empty; called at start-up and shut-down
// 0x8009A140
void StringStartup() {}

// 0x8009A144
void StringShutdown() {}
}

// 0x8009A148
String::String(const String& a_other) {
    m_chars = a_other.m_chars;
    GetHeader()->m_refCount++;
}

// 0x8009A164
String::String(char a_ch, int a_count) {
    AllocBuffer(a_count);
    if (a_count > 0) {
        memset(m_chars, a_ch, a_count);
    }
}

// 0x8009A1C8
String::String(const char* a_string) {
    int length = a_string == 0 ? 0 : strlen(a_string);
    AllocBuffer(length);
    if (length > 0) {
        memcpy(m_chars, a_string, length);
    }
}

// 0x8009A244
String::String(const char* a_string, int a_length) {
    AllocBuffer(a_length);
    if (a_length > 0) {
        memcpy(m_chars, a_string, a_length);
    }
}

// 0x8009A2A8
String::~String() {
    Release(0);
}

// 0x8009A2FC
void String::Empty() {
    if (GetHeader()->m_length != 0) {
        if (GetHeader()->m_refCount > 1) {
            Release(0);
            m_chars = s_emptyChars;
            GetHeader()->m_refCount++;
        } else {
            m_chars[0] = '\0';
            GetHeader()->m_length = 0;
        }
    }
}

// 0x8009A374
void String::Split(StringArray* a_parts, char a_separator, bool a_trim) const {
    a_parts->Resize(0);
    int start = 0;
    int found = FindFirst(a_separator);
    while (found >= 0) {
        String part(MidCount(start, found - start));
        if (a_trim) {
            part.Trim();
        }
        a_parts->Add(part);
        start = found + 1;
        found = Find(a_separator, start);
    }
    String part(Mid(start));
    if (a_trim) {
        part.Trim();
    }
    a_parts->Add(part);
}

// 0x8009A540
String& String::operator=(const String& a_other) {
    if (m_chars != a_other.m_chars) {
        Release(0);
        m_chars = a_other.m_chars;
        GetHeader()->m_refCount++;
    }
    return *this;
}

// 0x8009A5A8
String& String::operator=(char a_ch) {
    AllocBeforeWrite(1);
    memcpy(m_chars, &a_ch, 1);
    return *this;
}

// 0x8009A5F0
String& String::operator=(const char* a_string) {
    int length = a_string == 0 ? 0 : strlen(a_string);
    AllocBeforeWrite(length);
    if (length > 0) {
        memcpy(m_chars, a_string, length);
    }
    return *this;
}

static inline void Concat(String& a_result, const char* a_first, unsigned int a_firstLength,
                          const char* a_second, unsigned int a_secondLength) {
    int length = a_firstLength + a_secondLength;
    if (length > 0) {
        a_result.Release(0);
        a_result.AllocBuffer(length);
        memcpy(a_result.m_chars, a_first, a_firstLength);
        memcpy(a_result.m_chars + a_firstLength, a_second, a_secondLength);
    }
}

// 0x8009A66C
String operator+(const String& a_left, const String& a_right) {
    String result;
    Concat(result, a_left.m_chars, a_left.Length(), a_right.m_chars, a_right.Length());
    return result;
}

// 0x8009A720
String operator+(const String& a_left, const char* a_right) {
    String result;
    Concat(result, a_left.m_chars, a_left.Length(), a_right,
           a_right == 0 ? 0 : strlen(a_right));
    return result;
}

// 0x8009A7EC
String operator+(const char* a_left, const String& a_right) {
    String result;
    Concat(result, a_left, a_left == 0 ? 0 : strlen(a_left), a_right.m_chars, a_right.Length());
    return result;
}

// 0x8009A8B4
String& String::operator+=(const String& a_other) {
    Append(a_other.m_chars, a_other.Length());
    return *this;
}

// 0x8009A980
String& String::operator+=(char a_ch) {
    Append(&a_ch, 1);
    return *this;
}

// 0x8009AA50
String& String::operator+=(const char* a_string) {
    Append(a_string, a_string == 0 ? 0 : strlen(a_string));
    return *this;
}

// 0x8009AB30
String String::Mid(int a_start) const {
    return MidCount(a_start, Length() - a_start);
}

// 0x8009AB68
String String::MidCount(int a_start, int a_count) const {
    int length = Length();
    if (a_start < 0) {
        a_start = 0;
    }
    if (a_count <= 0) {
        return String();
    }
    if (a_start >= length) {
        return String();
    }
    if (a_start + a_count > length) {
        a_count = length - a_start;
    }
    if (a_start == 0 && a_start + a_count == length) {
        return *this;
    }
    return String(m_chars + a_start, a_count);
}

// 0x8009AC64
String String::Left(int a_count) const {
    if (a_count <= 0) {
        return String();
    }
    if (a_count >= Length()) {
        return *this;
    }
    return String(m_chars, a_count);
}

// 0x8009AD08
String String::Right(int a_count) const {
    if (a_count <= 0) {
        return String();
    }
    int length = Length();
    if (a_count >= length) {
        return *this;
    }
    return String(m_chars + length - a_count, a_count);
}

// 0x8009ADB4
String String::Suffix(int a_start) const {
    if (a_start <= 0) {
        return *this;
    }
    if (a_start >= Length()) {
        //! @bug: the return is missing: a start past the end reads past the string. Nothing uses this:
        //! every caller starts at the end at most
#if AVOID_UB || FIX_BUGS
        return String();
#else
        String();
#endif
    }
    return String(m_chars + a_start);
}

// 0x8009AE88
void String::ToLower() {
    CopyBeforeWrite();
    for (char* cursor = m_chars; *cursor != '\0'; cursor++) {
        *cursor = _tolower(*cursor);
    }
}

// 0x8009AEF0
void String::Trim() {
    TrimRight();
    TrimLeft();
}

// 0x8009AF24
void String::TrimRight() {
    int length = GetHeader()->m_length;
    if (length != 0) {
        CopyBeforeWrite();
        char* end = m_chars + length;
        while (--end >= m_chars && isspace((unsigned char)*end)) {
        }
        end++;
        int newLength = end - m_chars;
        if (newLength < GetHeader()->m_length) {
            *end = '\0';
            GetHeader()->m_length = newLength;
        }
    }
}

// 0x8009AFB8
void String::TrimLeft() {
    if (GetHeader()->m_length == 0 || !isspace((unsigned char)m_chars[0])) {
        return;
    }
    CopyBeforeWrite();
    char* start = m_chars;
    while (isspace((unsigned char)*++start)) {
    }
    GetHeader()->m_length -= start - m_chars;
    memmove(m_chars, start, GetHeader()->m_length + 1);
}

// 0x8009B050
void String::TrimLeftChar(char a_ch) {
    if (GetHeader()->m_length == 0 || a_ch != m_chars[0]) {
        return;
    }
    CopyBeforeWrite();
    char* start = m_chars;
    while (a_ch == *++start) {
    }
    GetHeader()->m_length -= start - m_chars;
    memmove(m_chars, start, GetHeader()->m_length + 1);
}

// 0x8009B0E4
void String::TrimLeftChars(const char* a_chars) {
    int count = a_chars == 0 ? 0 : strlen(a_chars);
    if (count == 0 || GetHeader()->m_length == 0 || strchr(a_chars, (unsigned char)m_chars[0]) == 0) {
        return;
    }
    CopyBeforeWrite();
    char* start = m_chars;
    while (*start != '\0' && strchr(a_chars, (unsigned char)*++start) != 0) {
    }
    GetHeader()->m_length -= start - m_chars;
    memmove(m_chars, start, GetHeader()->m_length + 1);
}

// 0x8009B1B8
int String::Replace(char a_from, char a_to) {
    if (a_from == a_to || m_chars[0] == '\0') {
        return 0;
    }
    CopyBeforeWrite();
    char* cursor = m_chars;
    int count = 0;
    do {
        if (*cursor == a_from) {
            *cursor = a_to;
            count++;
        }
        cursor++;
    } while (*cursor != '\0');
    return count;
}

// 0x8009B250
int String::Delete(int a_start, int a_count) {
    if (a_start < 0) {
        a_start = 0;
    }
    if (a_count < 0 || a_start + a_count > GetHeader()->m_length) {
        a_count = GetHeader()->m_length - a_start;
    }
    if (a_count > 0 && a_start < GetHeader()->m_length) {
        CopyBeforeWrite();
        char* cursor = m_chars + a_start;
        memmove(cursor, cursor + a_count, GetHeader()->m_length - (a_start + a_count) + 1);
        GetHeader()->m_length -= a_count;
    }
    return GetHeader()->m_length;
}

// 0x8009B318
int String::FindFirst(char a_ch) const {
    return Find(a_ch, 0);
}

// 0x8009B33C
int String::Find(char a_ch, int a_start) const {
    if (a_start >= Length()) {
        return -1;
    }
    const char* found = strchr(m_chars + a_start, a_ch);
    return found == 0 ? -1 : found - m_chars;
}

// 0x8009B3A0
int String::FindOneOf(const char* a_chars, int a_start) const {
    if (a_start < 0 || a_start >= Length()) {
        return -1;
    }
    const char* found = strpbrk(m_chars + a_start, a_chars);
    return found == 0 ? -1 : found - m_chars;
}

// 0x8009B408
int String::FindFirst(const char* a_substring) const {
    return Find(a_substring, 0);
}

// 0x8009B42C
int String::Find(const char* a_substring, int a_start) const {
    int length = a_substring == 0 ? 0 : strlen(a_substring);
    if (length == 0 || length > Length()) {
        return -1;
    }
    if (a_start > Length() - length) {
        return -1;
    }
    const char* found = strstr(m_chars + a_start, a_substring);
    return found == 0 ? -1 : found - m_chars;
}

// Stand-in for stripped code that used an empty string here; what it did is a guess
bool String::Equals(const char* a_string) const {
    return strcmp(m_chars, a_string != 0 ? a_string : "") == 0;
}

// 0x8009B4D8
void String::Format(const char* a_format, ...) {
    va_list args;
    va_start(args, a_format);
    FormatV(a_format, args);
}

// Shared by all formatting
static char s_formatBuffer[0x1000];

// 0x8009B564
void String::FormatV(const char* a_format, va_list a_args) {
    vsnprintf(s_formatBuffer, sizeof(s_formatBuffer), a_format, a_args);
    int length = strlen(s_formatBuffer);
    AllocBeforeWrite(length);
    memcpy(m_chars, s_formatBuffer, length);
}

// 0x8009B5E0
void String::FixSlashes(bool a_lower) {
    CopyBeforeWrite();
    if (m_chars[0] != '\0') {
        CopyBeforeWrite();
        char* cursor = m_chars;
        do {
            if (*cursor == '/') {
                *cursor = '\\';
            }
            cursor++;
        } while (*cursor != '\0');
    }
    if (a_lower) {
        ToLower();
    }
}

// 0x8009B6A0
String String::GetFilename() const {
    String path(*this);
    int length = path.GetHeader()->m_length;
    if (length != 0) {
        path.CopyBeforeWrite();
        char* end = path.m_chars + length;
        while (--end >= path.m_chars && strchr("/\\", (unsigned char)*end) != 0) {
        }
        end++;
        int newLength = end - path.m_chars;
        if (newLength < path.GetHeader()->m_length) {
            *end = '\0';
            path.GetHeader()->m_length = newLength;
        }
    }
    char* separator = path.m_chars + path.GetHeader()->m_length - 1;
    while (separator >= path.m_chars && strchr("/\\", (unsigned char)*separator) == 0) {
        separator--;
    }
    int index = separator < path.m_chars ? -1 : separator - path.m_chars;
    if (index >= 0) {
        return path.Suffix(index + 1);
    }
    return path;
}

// 0x8009B800
String String::GetFilenameNoExt() const {
    String name(GetFilename());
    name.SetExtension(0);
    return name;
}

// 0x8009B880
String String::GetExtension() const {
    const char* dot = strrchr(m_chars, '.');
    int index = dot == 0 ? -1 : dot - m_chars;
    if (index >= 0) {
        return Suffix(index + 1);
    }
    return String();
}

// 0x8009B90C
void String::SetExtension(const char* a_extension) {
    const char* dot = strrchr(m_chars, '.');
    int index = dot == 0 ? -1 : dot - m_chars;
    if (index >= 0) {
        *this = Left(index);
    }
    if (a_extension != 0) {
        while (*a_extension == '.') {
            a_extension++;
        }
        if (strlen(a_extension) != 0) {
            Append(".", 1);
            Append(a_extension, strlen(a_extension));
        }
    }
}

// Stand-in for stripped code that used this string
static const char* dummy() {
    return "\\";
}

// 0x8009BB1C
char* String::GetBuffer(int a_length) {
    if (a_length <= 0) {
        return 0;
    }
    if (GetHeader()->m_refCount < 0) {
        return 0;
    }
    GrowBuffer(a_length);
    GetHeader()->m_refCount = -1;
    return m_chars;
}

// 0x8009BB80
char* String::GetBufferSetLength(int a_length) {
    if (GetHeader()->m_refCount < 0) {
        return 0;
    }
    if (a_length <= 0) {
        return 0;
    }
    GetBuffer(a_length);
    GetHeader()->m_length = a_length;
    m_chars[a_length] = '\0';
    return m_chars;
}

// 0x8009BC10
void String::ReleaseBuffer(int a_length) {
    if (a_length == -1) {
        a_length = strlen(m_chars);
    }
    GetHeader()->m_length = a_length;
    m_chars[a_length] = '\0';
    GetHeader()->m_refCount = 1;
}

// 0x8009BC6C
void String::AllocBuffer(int a_length) {
    if (a_length == 0) {
        m_chars = s_emptyChars;
        GetHeader()->m_refCount++;
    } else {
        Header* header = (Header*)MemAlloc(a_length + sizeof(Header) + 1, 0);
        header->m_capacity = a_length;
        header->m_refCount = 1;
        ((char*)(header + 1))[a_length] = '\0';
        header->m_length = a_length;
        m_chars = (char*)(header + 1);
    }
}

// 0x8009BCF0
void String::Release(Header* a_header) {
    if (a_header == 0) {
        a_header = GetHeader();
    }
    a_header->m_refCount--;
    if (a_header->m_refCount <= 0) {
        MemFree(a_header);
    }
}

// 0x8009BD3C
void String::CopyBeforeWrite() {
    Header* header = GetHeader();
    if (header->m_refCount > 1) {
        AllocBuffer(header->m_length);
        memcpy(m_chars, header + 1, header->m_length);
        Release(header);
    }
}

// 0x8009BE20
void String::GrowBuffer(int a_capacity) {
    Header* header = GetHeader();
    if (a_capacity < header->m_length) {
        a_capacity = header->m_length;
    }
    if (header->m_refCount > 1 || a_capacity > header->m_capacity) {
        AllocBuffer(a_capacity);
        memcpy(m_chars, header + 1, header->m_length);
        m_chars[header->m_length] = '\0';
        GetHeader()->m_length = header->m_length;
        Release(header);
    }
}

// 0x8009BF3C
void String::AllocBeforeWrite(int a_length) {
    if (a_length == 0) {
        Empty();
    } else if (GetHeader()->m_refCount > 1 || a_length > GetHeader()->m_capacity) {
        Release(0);
        AllocBuffer(a_length);
    } else {
        GetHeader()->m_length = a_length;
        m_chars[a_length] = '\0';
    }
}

// The empty strings' buffer: a header (never freed, as it starts with one reference) and '\0'
static int s_emptyStringData[4] = {1, 0, 0, 0};
static String::Header* s_emptyStringHeader = (String::Header*)s_emptyStringData;

char* String::s_emptyChars = (char*)(s_emptyStringHeader + 1);
