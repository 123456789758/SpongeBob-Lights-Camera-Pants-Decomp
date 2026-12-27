// The file name is made up (the original's isn't known).
// Loading script files (compiled or source) into the script machine, and letting them go. The
// names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/scripts/unk_8006D004.h"
#include "gmMachine.h"
#include "gmLibHooks.h"
#include "gmStreamBuffer.h"
#include "gmTableObject.h"

extern gmMachine* lbl_804E6770;

// 0x8006D004
gmFunctionObject* fn_8006D004(void*, void*, unsigned int size, const char* name,
                              unsigned int* outSize) {
    gmStreamBufferDynamic stream;
    stream.SetSize(size);
    fn_8006801C(size, stream.GetUnsafeData());
    *outSize = size;
    unsigned int magic;
    stream.Read(&magic, 4);
    stream.Seek(0);
    gmFunctionObject* f;
    if (magic == 'gml0') {
        f = gmLibHooks::BindLib(*lbl_804E6770, stream, name);
    } else {
        int errors = 0;
        f = lbl_804E6770->CompileStringToFunction(stream.GetData(), &errors, name);
    }
    if (f != 0) {
        // Kept in the globals so it isn't collected
        gmVariable v(GM_FUNCTION, (gmptr)f);
        lbl_804E6770->GetGlobals()->Set(lbl_804E6770, v, v);
        *outSize = size;
    }
    return f;
}

// 0x8006D11C
bool fn_8006D11C(gmFunctionObject* f) {
    if (f != 0) {
        gmVariable key(GM_FUNCTION, (gmptr)f);
        gmVariable null(GM_NULL, 0);
        lbl_804E6770->GetGlobals()->Set(lbl_804E6770, key, null);
    }
    return true;
}
