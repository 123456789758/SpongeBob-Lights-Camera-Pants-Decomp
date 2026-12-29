// The file name is made up (the original's isn't known).
// The flip book widget, a texture widget that animates through the cells of its texture. The names
// are made up, and unknown things keep their address names.
#include "game/ui/widgets/AnimatedTextureWidget.h"
#include "engine/objects/ModelObject.h"

// 0x8026DB58
AnimatedTextureWidget::AnimatedTextureWidget(const String& a_name)
    : TextureWidget(a_name)
{
    unkA4 = 0.0f;
    m_cellSize = 0.0f;
    m_frameCount = 0;
    m_needsFrames = true;
    m_frameTime = 0.0f;
    m_frame = 0;
    m_defaultCycleTime = 0.0f;
    m_step = 0;
    SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, EASE_LINEAR);
    m_enabledState = 0;
    m_isPaused = false;
    m_cellScale.x = 1.0f;
    m_cellScale.y = 1.0f;
    m_isPlainSprite = false;
}

// 0x8026DC18
AnimatedTextureWidget::~AnimatedTextureWidget()
{
    Release();
}

// 0x8026DCBC
bool AnimatedTextureWidget::Init()
{
    if (m_isInitialised) {
        return true;
    }
    return TextureWidget::Init();
}

// 0x8026DCF0
void AnimatedTextureWidget::AddRenderListElement(int a_frame, float a_time)
{
    FlipBookStep* step = new FlipBookStep;
    step->m_frame = a_frame;
    step->m_time = a_time;
    m_sequence.Add(step);
}

// 0x8026DDA0
void AnimatedTextureWidget::RemoveRenderListElement(int a_frame)
{
    if (HasSequence() && a_frame < m_frameCount) {
        for (unsigned int i = 0; i < m_sequence.m_size; i++) {
            if (m_sequence[i] != 0 && a_frame == m_sequence[i]->m_frame) {
                m_sequence.EraseOrdered(i);
                //! @bug: from step 0 this gives -1, and the next update reads m_sequence[-1]
                //! (nothing uses sequences)
#if FIX_BUGS
                if (m_step > 0) {
                    m_step--;
                }
#else
                m_step--;
#endif
                break;
            }
        }
    }
}

// 0x8026DE68
// Works out the frames the first time, then steps the animation on
bool AnimatedTextureWidget::Update(float a_dt)
{
    if (m_isPlainSprite) {
        return TextureWidget::Update(a_dt);
    }
    if (m_enabledState != 0) {
#if AVOID_UB
        // removing a step, or a sequence with one step, can leave m_step outside the sequence
        if (m_step < 0 || m_step >= (int)m_sequence.m_size) {
            m_step = 0;
        }
#endif
        if (m_needsFrames) {
            int column, row;
            float height = m_dimensions.y;
            float width = m_dimensions.x;
            float cell = m_cellSize;
            if (cell < width && cell < height) {
                int rows, columns;
                float vStep, uStep;
                columns = width / cell;
                rows = height / cell;
                uStep = cell / width;
                vStep = cell / height;
                m_frameCount = columns * rows;
                for (row = 0; row < rows; row++) {
                    float v0 = row * vStep;
                    float v1 = (row + 1) * vStep;
                    for (column = 0; column < columns; column++) {
                        FlipBookFrame* frame = new FlipBookFrame;
                        frame->m_u0 = column * uStep;
                        frame->m_v0 = v0;
                        frame->m_u1 = (column + 1) * uStep;
                        frame->m_v1 = v1;
                        m_frames.Add(frame);
                    }
                }
            }
            if (m_defaultCycleTime == 0.0f) {
                m_defaultCycleTime = 1.0f;
            }
            if (m_sequence.m_size != 0) {
                ShowFrame(m_sequence.m_data[m_step]->m_frame);
                m_frameTime = m_sequence.m_data[m_step]->m_time;
            } else {
                ShowFrame(m_frame);
                m_frameTime = m_defaultCycleTime;
            }
            m_needsFrames = false;
            return true;
        }
        if (HasSequence()) {
            if (!m_isPaused) {
                if (m_frameTime > m_sequence.m_data[m_step]->m_time) {
                    //! @bug: this goes back to the start before the last step is drawn, so it
                    //! never shows; with a single step the next update reads past the end
                    //! (nothing uses sequences)
#if !FIX_BUGS
                    if (m_step >= (int)(m_sequence.m_size - 1)) {
                        m_step = 0;
                        m_frameTime = 0.0f;
                    }
#endif
                    ShowFrame(m_sequence.m_data[m_step]->m_frame);
                    m_frameTime = 0.0f;
                    m_step++;
#if FIX_BUGS
                    // only after the last step has been shown
                    if (m_step >= (int)m_sequence.m_size) {
                        m_step = 0;
                    }
#endif
                } else {
                    m_frameTime += a_dt;
                }
            }
        } else if (!m_isPaused) {
            if (m_frameTime > m_defaultCycleTime) {
                ShowFrame(m_frame);
                m_frame++;
                m_frameTime = 0.0f;
                if (m_frame == m_frameCount) {
                    m_frame = 0;
                }
            } else {
                m_frameTime += a_dt;
            }
        }
        return TextureWidget::Update(a_dt);
    }
    return true;
}

// 0x8026E27C
// Sizes it for a frame and draws it, once the frames are worked out
bool AnimatedTextureWidget::Draw(RwMatrixTag* a_matrix, unsigned int a_depth)
{
    if (m_enabledState != 0 && !m_needsFrames) {
        float cell = m_cellSize;
        Vector2 size(0.5f * (m_cellScale.x * (cell / m_dimensions.x)),
                     0.5f * (m_cellScale.y * (cell / m_dimensions.y)));
        SetExtents(&size);
        return TextureWidget::Draw(a_matrix, a_depth);
    }
    return true;
}

// 0x8026E338
// Releases the texture and frees the frames and the sequence
bool AnimatedTextureWidget::Release()
{
    if (m_textureResource != 0) {
        m_textureResource->Release();
        m_textureResource = 0;
    }
    if (m_texture != 0) {
        m_texture = 0;
    }
    for (unsigned int i = 0; i < m_frames.m_size; i++) {
        if (m_frames.m_data[i] != 0) {
            delete m_frames.m_data[i];
            m_frames.EraseOrdered(i);
            i--;
        }
    }
    for (unsigned int j = 0; j < m_sequence.m_size; j++) {
        if (m_sequence.m_data[j] != 0) {
            delete m_sequence.m_data[j];
            m_sequence.EraseOrdered(j);
            j--;
        }
    }
    return Widget::Release();
}

// 0x8026E47C
void AnimatedTextureWidget::SetPausedState(bool a_paused)
{
    if (m_isPaused != a_paused) {
        m_isPaused = a_paused;
        if (a_paused == true) {
            m_frameTime = 0.0f;
        }
    }
}

// 0x8026E4A4
// Goes back to the start; the next update works the frames out again
void AnimatedTextureWidget::ResetCycle()
{
    if (m_sequence.m_size != 0) {
        m_step = 0;
        ShowFrame(m_sequence.m_data[m_step]->m_frame);
    } else {
        m_frame = 0;
        ShowFrame(m_frame);
    }
    m_frameTime = 0.0f;
    m_needsFrames = true;
}

// 0x8026E564
void AnimatedTextureWidget::ScaleCellSize(const Vector2* a_scale)
{
    m_cellScale = *a_scale;
    ScaleTo(m_cellScale.x, m_cellScale.y);
}

// 0x8026E588
void AnimatedTextureWidget::ShowStep(int a_index)
{
    if (HasSequence()) {
#if AVOID_UB
        // a negative step would read before the sequence
        if (a_index >= 0 && a_index < (int)m_sequence.m_size)
#else
        if (a_index < (int)m_sequence.m_size)
#endif
        {
            m_step = a_index;
            ShowFrame(m_sequence.m_data[m_step]->m_frame);
            m_frameTime = m_sequence.m_data[m_step]->m_time;
        }
    } else if (a_index < m_frameCount) {
        m_frame = a_index;
        ShowFrame(m_frame);
        m_frameTime = m_defaultCycleTime;
    }
}
