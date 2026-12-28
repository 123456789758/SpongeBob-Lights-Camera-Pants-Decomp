#ifndef GAME_ANIMATEDTEXTUREWIDGET_H
#define GAME_ANIMATEDTEXTUREWIDGET_H

// The file name is made up (the original's isn't known).
// AnimatedTextureWidget, a flip book: a texture widget that animates through the cells of its
// texture (AnimatedTextureWidget.cpp). The names are made up (methods are named after the script
// function that calls them, where there is one), and unknown things keep their address names.

#include "game/ui/widgets/TextureWidget.h"

// A frame of a flip book: its texture coordinates
struct FlipBookFrame {
    FlipBookFrame() : m_u0(0.0f), m_v0(0.0f), m_u1(0.0f), m_v1(0.0f) {}

    /* 0x00 */ float m_u0;
    /* 0x04 */ float m_v0;
    /* 0x08 */ float m_u1;
    /* 0x0C */ float m_v1;
};

// A step of a flip book's sequence: the frame and how long it shows
struct FlipBookStep {
    FlipBookStep() : m_frame(0), m_time(0.0f) {}

    /* 0x00 */ int m_frame;
    /* 0x04 */ float m_time;
};

// Plays the frames of a square-celled texture, in order or in a given sequence
class AnimatedTextureWidget : public TextureWidget {
public:
    AnimatedTextureWidget(const String& a_name);
    virtual ~AnimatedTextureWidget();
    virtual bool Init();
    virtual bool Update(float a_dt);
    virtual bool Draw(RwMatrixTag* a_matrix, unsigned int a_depth);
    virtual bool Release();
    // 0x8026E81C
    virtual int GetType() {
        return WT_ANIMATED_TEXTURE;
    }

    void AddRenderListElement(int a_frame, float a_time);
    // Takes out the first step showing a_frame
    void RemoveRenderListElement(int a_frame);
    void SetPausedState(bool a_paused);
    void ResetCycle();
    void ScaleCellSize(const Vector2* a_scale);
    // Shows a step of the sequence, or a frame if there's no sequence
    void ShowStep(int a_index);

    bool HasSequence() const
    {
        return m_sequence.m_size != 0 ? true : false;
    }
    // Shows a frame of the texture
    void ShowFrame(int a_index)
    {
#if AVOID_UB
        // a bad number, or no frames, would read past the frames
        if (a_index < 0 || a_index >= (int)m_frames.m_size) {
            return;
        }
#endif
        FlipBookFrame* frame = m_frames.m_data[a_index];
        SetTextureUV(frame->m_u0, frame->m_v0, frame->m_u1, frame->m_v1, 0.0f, EASE_LINEAR);
    }

    /* 0xA4 */ float unkA4;  // set to 0, never read
    /* 0xA8 */ Array<FlipBookFrame*> m_frames;
    /* 0xB8 */ float m_cellSize;     // width and height of a frame, in the dimensions' pixels
    /* 0xBC */ int m_frameCount;
    /* 0xC0 */ bool m_needsFrames;   // the frames are still to be worked out
    /* 0xC4 */ float m_frameTime;    // how long the frame has shown
    /* 0xC8 */ int m_frame;            // without a sequence: the frame to show next
    /* 0xCC */ float m_defaultCycleTime;  // how long a frame shows without a sequence
    /* 0xD0 */ Array<FlipBookStep*> m_sequence;
    /* 0xE0 */ int m_step;           // the step of the sequence to show
    /* 0xE4 */ int m_enabledState;   // 0: neither updated nor drawn
    /* 0xE8 */ bool m_isPaused;
    /* 0xEC */ Vector2 m_cellScale;
    /* 0xF4 */ bool m_isPlainSprite;  // acts as a TextureWidget when updated; never set to true
};

#endif
