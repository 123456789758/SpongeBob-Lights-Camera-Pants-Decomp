#ifndef ENGINE_RTANIMTYPES_H
#define ENGINE_RTANIMTYPES_H

// The file name is made up (the original's isn't known).
// RenderWare's animations: the description of a kind of key frame, an animation made of them, and an
// interpolator playing one. Registering a kind (RenderWare keeps a copy, found again by its type:
// fn_8037C88C).

struct RwStream;
struct RtAnimAnimation;
struct RtAnimInterpolator;

struct RtAnimInterpolatorInfo {
    /* 0x00 */ int typeID;
    // The sizes of a key frame between two, and of a key frame of the animation
    /* 0x04 */ int interpKeyFrameSize;
    /* 0x08 */ int animKeyFrameSize;
    /* 0x0C */ void (*keyFrameApplyCB)(void*, void*);
    /* 0x10 */ void (*keyFrameBlendCB)(void*, void*, void*, float);
    /* 0x14 */ void (*keyFrameInterpolateCB)(void*, void*, void*, float, void*);
    /* 0x18 */ void (*keyFrameAddCB)(void*, void*, void*);
    /* 0x1C */ void (*keyFrameMulRecipCB)(void*, void*);
    /* 0x20 */ RtAnimAnimation* (*keyFrameStreamReadCB)(RwStream*, RtAnimAnimation*);
    /* 0x24 */ int (*keyFrameStreamWriteCB)(RtAnimAnimation*, RwStream*);
    /* 0x28 */ int (*keyFrameStreamGetSizeCB)(RtAnimAnimation*);
    /* 0x2C */ int customDataSize;
};

// An animation
struct RtAnimAnimation {
    /* 0x00 */ RtAnimInterpolatorInfo* interpInfo;
    /* 0x04 */ int numFrames;
    /* 0x08 */ int flags;
    // How long it lasts
    /* 0x0C */ float duration;
    // The key frames, and the custom data (for compressed key frames, the translations' offset and
    // scale)
    /* 0x10 */ void* pFrames;
    /* 0x14 */ void* customData;
};

// Where playing an animation has got to; the interpolated frames follow it
struct RtAnimInterpolator {
    // Interpolated frame a_index (untyped, since a frame's layout depends on the kind of animation)
    void* GetFrame(int a_index) {
        return (char*)(this + 1) + a_index * currentInterpKeyFrameSize;
    }

    /* 0x00 */ RtAnimAnimation* pCurrentAnim;
    /* 0x04 */ float currentTime;
    /* 0x08 */ void* pNextFrame;
    /* 0x0C */ RtAnimInterpolator* (*pAnimCallBack)(RtAnimInterpolator*, void*);
    /* 0x10 */ void* pAnimCallBackData;
    /* 0x14 */ float animCallBackTime;
    /* 0x18 */ RtAnimInterpolator* (*pAnimLoopCallBack)(RtAnimInterpolator*, void*);
    /* 0x1C */ void* pAnimLoopCallBackData;
    /* 0x20 */ int maxInterpKeyFrameSize;
    /* 0x24 */ int currentInterpKeyFrameSize;
    /* 0x28 */ int currentAnimKeyFrameSize;
    /* 0x2C */ int numNodes;
    /* 0x30 */ int isSubInterpolator;
    /* 0x34 */ int offsetInParent;
    /* 0x38 */ RtAnimInterpolator* parentAnimation;
    // Its copies of the apply, blend, interpolate and add callbacks
    /* 0x3C */ void (*keyFrameApplyCB)(void*, void*);
    /* 0x40 */ void (*keyFrameBlendCB)(void*, void*, void*, float);
    /* 0x44 */ void (*keyFrameInterpolateCB)(void*, void*, void*, float, void*);
    /* 0x48 */ void (*keyFrameAddCB)(void*, void*, void*);
};

extern "C" int RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo* info);

#endif
