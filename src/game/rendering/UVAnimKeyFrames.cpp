// The file name is made up (the original's isn't known).
// The key frame scheme of the stepped UV animations: it makes a matrix from the current key frame.
// The names are made up.
#include "game/rendering/GamePlugins.h"
#include "engine/math/RwMatrix.h"

// RenderWare (only the parts used)
struct RwStream;
extern "C" {
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* m);
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* m, const RwV3d* v, int combine);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* m, const RwV3d* axis, float angle, int combine);
RtAnimAnimation* RpUVAnimKeyFrameStreamRead(RwStream* stream, RtAnimAnimation* anim);
int RpUVAnimKeyFrameStreamWrite(RtAnimAnimation* anim, RwStream* stream);
int RpUVAnimKeyFrameStreamGetSize(RtAnimAnimation* anim);
}

extern const RwV3d lbl_80392D44;
extern const RwV3d lbl_80392D50;

// Scale and skew, then a turn about the texture's middle, then the offset
static inline void MakeKeyMatrix(RwMatrixTag* a_matrix, const UVKeyFrame* a_key) {
    const RwV3d axis = {0.0f, 0.0f, 1.0f};
    a_matrix->right.x = a_key->m_scaleU;
    a_matrix->right.y = a_key->m_skew;
    a_matrix->right.z = 0.0f;
    a_matrix->up.x = 0.0f;
    a_matrix->up.y = a_key->m_scaleV;
    a_matrix->up.z = 0.0f;
    a_matrix->at.x = 0.0f;
    a_matrix->at.y = 0.0f;
    a_matrix->at.z = 0.0f;
    a_matrix->pos.x = a_key->m_offsetU;
    a_matrix->pos.y = a_key->m_offsetV;
    a_matrix->pos.z = 0.0f;
    RwMatrixUpdate(a_matrix);
    RwMatrixTranslate(a_matrix, &lbl_80392D44, 2);
    RwMatrixRotate(a_matrix, &axis, 180.0f * (a_key->m_angle / 3.1415927f), 2);
    RwMatrixTranslate(a_matrix, &lbl_80392D50, 2);
}

// 0x800B02FC
void ApplyUVKeyFrame(void* a_matrix, void* a_keyFrame) {
    MakeKeyMatrix((RwMatrixTag*)a_matrix, (const UVKeyFrame*)a_keyFrame);
}

// 0x800B03E8
// The scheme's interpolation: a plain copy of the first key frame, so the animation steps
void StepUVKeyFrame(void* a_result, void* a_from) {
    UVKeyFrame* out = (UVKeyFrame*)a_result;
    UVKeyFrame* in = (UVKeyFrame*)a_from;
    out->m_angle = in->m_angle;
    out->m_scaleU = in->m_scaleU;
    out->m_scaleV = in->m_scaleV;
    out->m_skew = in->m_skew;
    out->m_offsetU = in->m_offsetU;
    out->m_offsetV = in->m_offsetV;
}

// 0x800B041C
// Turns the short way round
void BlendUVKeyFrames(void* a_result, void* a_from, void* a_to, float a_fraction) {
    UVKeyFrame* out = (UVKeyFrame*)a_result;
    UVKeyFrame* from = (UVKeyFrame*)a_from;
    UVKeyFrame* to = (UVKeyFrame*)a_to;
    float turn = to->m_angle - from->m_angle;
    if (turn < -3.1415927f) {
        turn += 6.2831855f;
    } else if (turn > 3.1415927f) {
        turn -= 6.2831855f;
    }
    out->m_angle = a_fraction * turn + from->m_angle;
    out->m_scaleU = a_fraction * (to->m_scaleU - from->m_scaleU) + from->m_scaleU;
    out->m_scaleV = a_fraction * (to->m_scaleV - from->m_scaleV) + from->m_scaleV;
    out->m_skew = a_fraction * (to->m_skew - from->m_skew) + from->m_skew;
    out->m_offsetU = a_fraction * (to->m_offsetU - from->m_offsetU) + from->m_offsetU;
    out->m_offsetV = a_fraction * (to->m_offsetV - from->m_offsetV) + from->m_offsetV;
}

// 0x800B04C4
void MulRecipUVKeyFrame() {
}

// 0x800B04C8
void AddUVKeyFrames() {
}

// Type id, key frame sizes, callbacks
RtAnimInterpolatorInfo g_steppedUVAnimScheme = {
    0xCAFE71,
    0x20,
    0x20,
    ApplyUVKeyFrame,
    BlendUVKeyFrames,
    (void (*)(void*, void*, void*, float, void*))StepUVKeyFrame,
    (void (*)(void*, void*, void*))AddUVKeyFrames,
    (void (*)(void*, void*))MulRecipUVKeyFrame,
    RpUVAnimKeyFrameStreamRead,
    RpUVAnimKeyFrameStreamWrite,
    RpUVAnimKeyFrameStreamGetSize,
    0x44,
};
