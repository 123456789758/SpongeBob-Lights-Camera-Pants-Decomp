#ifndef GAME_TEXTOBJECT_H
#define GAME_TEXTOBJECT_H

// The file name is made up (the original's isn't known).
// TextObject, a text drawn in the world that scrolls up a line at a time, and IThink_Text, which
// scrolls it. The script functions' names are real; the other names are made up.

#include "engine/objects/GameObject.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IRenderPart.h"
#include "game/system/GameObjectType.h"

class gmMachine;

struct TextObjectData : public ObjectData {
    /* 0x60 */ const char* m_fontName;
    /* 0x64 */ const char* m_fileName;
    /* 0x68 */ int m_visibleLines;
    /* 0x6C */ int m_skipLines;  // empty lines before the text
    /* 0x70 */ int m_alignment;  // TextObject::ALIGN_*
    /* 0x74 */ float m_scrollSpeed;
    /* 0x78 */ float m_textSize;
    /* 0x7C */ bool m_isOneShot;  // hidden once through, with a signal; else it loops
    /* 0x7D */ bool m_isShown;
};

// Object type 0x24
class TextObject : public GameObject {
public:
    enum { ALIGN_LEFT, ALIGN_CENTRE, ALIGN_RIGHT };

    TextObject(const GameObjectHandle& a_handle);
    virtual ~TextObject();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x800B9624
    virtual unsigned int GetType() {
        return GOT_TEXT_OBJECT;
    }

    // Keeps a copy of the line
    void AddLine(const unsigned short* a_line);

    /* 0x70 */ Array<unsigned short*> m_lines;
    /* 0x80 */ float m_scroll;  // through a line, 0 to 1
    /* 0x84 */ int m_firstLine;
    /* 0x88 */ int m_fontBottom;
    /* 0x8C */ int m_fontTop;
    /* 0x90 */ int m_lineHeight;
    /* 0x94 */ Vector3 m_position;
    /* 0xA0 */ Vector3 m_right;
    /* 0xAC */ Vector3 m_up;
    /* 0xB8 */ Vector3 m_scrollOffset;
    /* 0xC4 */ Vector3 m_lineStep;
    /* 0xD0 */ float m_scaleX;
    /* 0xD4 */ float m_scaleY;
    /* 0xD8 */ const char* m_fontName;
    /* 0xDC */ const char* m_fileName;
    /* 0xE0 */ int m_visibleLines;
    /* 0xE4 */ int m_skipLines;
    /* 0xE8 */ int m_alignment;
    /* 0xEC */ float m_scrollSpeed;
    /* 0xF0 */ float m_textSize;
    /* 0xF4 */ bool m_isOneShot;
    /* 0xF5 */ bool m_isShown;
    /* 0xF8 */ float m_red;
    /* 0xFC */ float m_green;
    /* 0x100 */ float m_blue;
    /* 0x104 */ bool m_shadowEnable;
};

class IThink_Text : public IThink {
public:
    IThink_Text(GameObject* a_object) : IThink(a_object, UPDATE_IN_SHOWN_ZONE, 0) {}
    virtual ~IThink_Text();
    virtual void Update(float a_dt);
    virtual void Release();
};

// Callback of the word wrapping
void AddWrappedTextLine(void* a_user, const unsigned short* a_line, int, int, int, bool a_end);
// The render part's pre-draw callback
void DrawTextObject(IRender* a_render);
void BindTextLib(gmMachine* a_machine);

#endif
