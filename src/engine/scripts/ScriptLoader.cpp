// The file name is made up (the original's isn't known).
// Loads script files (compiled or source) into the script machine and lets them go. The names are
// made up.
#include "engine/objects/GameObject.h"
#include "engine/scripts/ScriptLoader.h"
#include "gmMachine.h"
#include "gmLibHooks.h"
#include "gmStreamBuffer.h"
#include "gmTableObject.h"
#if HALF_LENGTH_MINIGAMES
#include "game/system/HalfLengthScripts.h"
#endif

extern gmMachine* g_scriptMachine;

// 0x8006D004
gmFunctionObject* LoadScript(void*, void*, unsigned int a_size, const char* a_name,
                             unsigned int* a_outSize) {
    gmStreamBufferDynamic stream;
    stream.SetSize(a_size);
    ReadLoadData(a_size, stream.GetUnsafeData());
    *a_outSize = a_size;
    unsigned int magic;
    stream.Read(&magic, 4);
    stream.Seek(0);
    gmFunctionObject* function;
    if (magic == 'gml0') {
        // A compiled script
#if HALF_LENGTH_MINIGAMES
        HalveScriptTimes(a_name, stream.GetUnsafeData());
#endif
        function = gmLibHooks::BindLib(*g_scriptMachine, stream, a_name);
    } else {
        int errors = 0;
        function = g_scriptMachine->CompileStringToFunction(stream.GetData(), &errors, a_name);
    }
    if (function != 0) {
        // Kept in the globals so it isn't collected
        gmVariable variable(GM_FUNCTION, (gmptr)function);
        g_scriptMachine->GetGlobals()->Set(g_scriptMachine, variable, variable);
        *a_outSize = a_size;
    }
    return function;
}

// 0x8006D11C
bool FreeScript(gmFunctionObject* a_function) {
    if (a_function != 0) {
        gmVariable key(GM_FUNCTION, (gmptr)a_function);
        gmVariable null(GM_NULL, 0);
        g_scriptMachine->GetGlobals()->Set(g_scriptMachine, key, null);
    }
    return true;
}
