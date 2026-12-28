#ifndef ENGINE_RWVIDEOMODE_H
#define ENGINE_RWVIDEOMODE_H

// This header is the project's own, not one of RenderWare's, and its file name is made up.
// It declares a video mode, as RenderWare's device describes it. The names are RenderWare's.

enum RwVideoModeFlag {
    rwVIDEOMODEEXCLUSIVE = 1,
    rwVIDEOMODEINTERLACE = 2,
    rwVIDEOMODEFFINTERLACE = 4,
    rwVIDEOMODE_PS2_FSAASHRINKBLIT = 256,
    rwVIDEOMODE_PS2_FSAAREADCIRCUIT = 512,
    rwVIDEOMODE_XBOX_WIDESCREEN = 256,
    rwVIDEOMODE_XBOX_PROGRESSIVE = 512,
    rwVIDEOMODE_XBOX_FIELD = 1024,
    rwVIDEOMODE_XBOX_10X11PIXELASPECT = 2048,
    rwVIDEOMODEFLAGFORCEENUMSIZEINT = 0x7FFFFFFF
};

struct RwVideoMode {
    /* 0x00 */ int width;
    /* 0x04 */ int height;
    /* 0x08 */ int depth;
    /* 0x0C */ RwVideoModeFlag flags;
    /* 0x10 */ int refRate;
    /* 0x14 */ int format;
};

#endif
