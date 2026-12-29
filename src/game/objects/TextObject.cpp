// The file name is made up (the original's isn't known).
// TextObject: a text's lines wrapped to the object's width, scrolled up with the first and last
// faded; IThink_Text signals the script when it's through. Plus its script functions.
// The script functions' names are real (the gmf prefix is made up); the other names are made up.
#include "game/objects/TextObject.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/IMove.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/text/StringTable.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/text/TextRenderer.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/math/VectorSet.h"
#include <math.h>
#include <new>

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
}

// This unit has its own copy
inline Vector3::Vector3() {}

// 0x800B852C
void AddWrappedTextLine(void* a_user, const unsigned short* a_line, int, int, int, bool a_end) {
    static_cast<TextObject*>(a_user)->AddLine(a_line);
}

// 0x800B854C
// White, with a shadow
TextObject::TextObject(const GameObjectHandle& a_handle) : GameObject(a_handle, 0) {
    m_scroll = 0.0f;
    m_firstLine = 0;
    m_red = 255.0f;
    m_green = 255.0f;
    m_blue = 255.0f;
    m_shadowEnable = true;
}

// 0x800B85CC
TextObject::~TextObject() {
    //! @bug: Resize(0) is inside the loop, so only the first line is freed and the others leak
    for (unsigned int i = 0; i < m_lines.m_size; i++) {
        MemFree(m_lines.m_data[i]);
#if !FIX_BUGS
        m_lines.Resize(0);
#endif
    }
#if FIX_BUGS
    m_lines.Resize(0);
#endif
}

// 0x800B8698
// Wraps the text to the object's width and places the first line by the alignment
bool TextObject::Init(World* a_world, ObjectData* a_data) {
    TextObjectData* textData = static_cast<TextObjectData*>(a_data);
    GameObject::Init(a_world, a_data);
    m_fontName = textData->m_fontName;
    m_fileName = textData->m_fileName;
    m_visibleLines = textData->m_visibleLines;
    m_skipLines = textData->m_skipLines;
    m_alignment = textData->m_alignment;
    m_scrollSpeed = textData->m_scrollSpeed;
    m_textSize = textData->m_textSize;
    m_isOneShot = textData->m_isOneShot != 0;
    m_isShown = textData->m_isShown != 0;
    const unsigned short* text;
    if (!GetTableString(m_fileName, &text, 0)) {
        return false;
    }
    for (int i = 0; i < m_skipLines; i++) {
        m_lines.Add(0);
    }
    SetTextFont(m_fontName);
    int width;
    MeasureText(text, &width, &m_fontTop, &m_fontBottom);
    m_lineHeight = m_fontTop - m_fontBottom + 2;
    Matrix matrix = *RwFrameGetLTM(m_frame);
    m_position = matrix.pos;
    m_right = matrix.right;
    m_up = matrix.up;
    Vector3 scale;
    MatrixGetScale(&matrix, &scale);
    Normalize(m_right);
    Normalize(m_up);
    m_scaleX = m_scaleY = scale.y / (float)(m_visibleLines * m_lineHeight);
    m_scaleX *= m_textSize;
    m_scaleY *= m_textSize;
    WrapText(text, (int)(scale.x / m_scaleX), AddWrappedTextLine, this);
    m_lineStep = -m_up * (m_scaleY * (float)m_lineHeight);
    switch (m_alignment) {
    case ALIGN_LEFT:
        m_position -= m_right * (0.5f * scale.x);
        m_position += m_up * (0.5f * scale.y);
        break;
    case ALIGN_CENTRE:
        m_position += m_up * (0.5f * scale.y);
        break;
    case ALIGN_RIGHT:
        m_position += m_right * (0.5f * scale.x);
        m_position += m_up * (0.5f * scale.y);
        break;
    default:
        return false;
    }
    m_position -= m_up * ((float)m_fontTop * m_scaleY);
    m_position += m_lineStep;
    m_render = CreateIRender(this, DrawTextObject);
    m_think = new IThink_Text(this);
    return true;
}

// 0x800B8EBC
void TextObject::AddLine(const unsigned short* a_line) {
    //! @bug: one byte too few: the 16-bit terminator's second byte is written past the block
#if AVOID_UB || FIX_BUGS
    unsigned short* copy = (unsigned short*)MemAlloc((WideStringLength(a_line) + 1) * 2, 0);
#else
    unsigned short* copy = (unsigned short*)MemAlloc(WideStringLength(a_line) * 2 + 1, 0);
#endif
    CopyWideString(copy, a_line);
    m_lines.Add(copy);
}

// The first line shown fades out as it scrolls away, and the last one fades in
static inline void DrawTextLines(TextObject* a_text) {
    if (a_text->m_isShown) {
        SetTextFont(a_text->m_fontName);
        SetTextBlend(true, a_text->m_shadowEnable);
        Vector3 pos = a_text->m_position + a_text->m_scrollOffset;
        for (int i = 0, line = a_text->m_firstLine; i < a_text->m_visibleLines - 1; i++, line++) {
            if (i == 0) {
                SetTextColor((unsigned char)a_text->m_red, (unsigned char)a_text->m_green,
                             (unsigned char)a_text->m_blue,
                             (unsigned char)(255.0f * (1.0f - a_text->m_scroll)));
            } else if (i == a_text->m_visibleLines - 2) {
                SetTextColor((unsigned char)a_text->m_red, (unsigned char)a_text->m_green,
                             (unsigned char)a_text->m_blue,
                             (unsigned char)(255.0f * a_text->m_scroll));
            } else {
                SetTextColor((unsigned char)a_text->m_red, (unsigned char)a_text->m_green,
                             (unsigned char)a_text->m_blue,
                             255);
            }
#if AVOID_UB
            // an empty text has no line to take the remainder by
            if (a_text->m_lines.m_size == 0) {
                break;
            }
#endif
            unsigned short* text = a_text->m_lines.m_data[line % a_text->m_lines.m_size];
            if (text != 0) {
                QueueTextInWorld(a_text->m_scaleX, a_text->m_scaleY, text, &pos, &a_text->m_right, &a_text->m_up,
                                 a_text->m_alignment);
            }
            pos += a_text->m_lineStep;
        }
        SetTextBlend(false, false);
    }
}

// 0x800B8F54
void DrawTextObject(IRender* a_render) {
    TextObject* textObject = static_cast<TextObject*>(a_render->IComponent::m_owner);
    DrawTextLines(textObject);
}

// 0x800B919C
// TextEnable(on = 1)
int gmfTextEnable(gmThread* a_thread) {
    GM_INT_PARAM(on, 0, 1);
    TextObject* textObject = (TextObject*)a_thread->ThisUser_NoChecks();
    if (textObject != 0) {
        textObject->m_isShown = on != 0;
    }
    return GM_OK;
}

// 0x800B9214
// SetColor(color), each of x, y, z from 0 to 255
int gmfTextSetColor(gmThread* a_thread) {
    Vector3* color = (Vector3*)a_thread->ParamUser(0);
    TextObject* textObject = (TextObject*)a_thread->ThisUser_NoChecks();
    if (textObject != 0) {
        textObject->m_red = color->x;
        textObject->m_green = color->y;
        textObject->m_blue = color->z;
    }
    return GM_OK;
}

// 0x800B9298
// SetShadowEnable(on = 1)
int gmfTextSetShadowEnable(gmThread* a_thread) {
    GM_INT_PARAM(on, 0, 1);
    TextObject* textObject = (TextObject*)a_thread->ThisUser_NoChecks();
    if (textObject != 0) {
        textObject->m_shadowEnable = on != 0;
    }
    return GM_OK;
}

gmFunctionEntry s_textLib[] = {
    {"TextEnable", gmfTextEnable},
    {"SetColor", gmfTextSetColor},
    {"SetShadowEnable", gmfTextSetShadowEnable},
};

// 0x800B9310
void BindTextLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_textLib, ARRAY_SIZE(s_textLib));
}

// 0x800B9340
// Past the last line a one-shot text hides and signals the object's script
void IThink_Text::Update(float a_dt) {
    TextObject* textObject = static_cast<TextObject*>(IComponent::m_owner);
    if (textObject->m_isShown) {
        textObject->m_scroll += a_dt * fabsf(textObject->m_scrollSpeed);
        while (textObject->m_scroll >= 1.0f) {
            textObject->m_scroll -= 1.0f;
            textObject->m_firstLine++;
        }
        if (textObject->m_firstLine >= (int)textObject->m_lines.m_size && textObject->m_isOneShot) {
            textObject->m_isShown = false;
            textObject->m_firstLine = 0;
            textObject->m_scroll = 0.0f;
            textObject->m_scrollOffset = Vector3(0.0f, 0.0f, 0.0f);
            if (textObject->m_script != 0 && textObject->m_script->GetUserObject() != 0) {
                gmVariable object;
                object.SetUser(textObject->m_script->GetUserObject());
                g_scriptMachine->Signal(object, 0, 0);
            }
        } else {
#if AVOID_UB
            // as in DrawTextLines
            if (textObject->m_lines.m_size != 0) {
                textObject->m_firstLine %= textObject->m_lines.m_size;
            }
#else
            textObject->m_firstLine %= textObject->m_lines.m_size;
#endif
            textObject->m_scrollOffset =
                LerpedVector(Vector3(0.0f, 0.0f, 0.0f), -textObject->m_lineStep, textObject->m_scroll);
        }
    }
}

// 0x800B9494
void IThink_Text::Release() {
    delete this;
}

// 0x800B94CC
IThink_Text::~IThink_Text() {
}
