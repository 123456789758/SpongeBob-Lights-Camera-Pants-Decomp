#ifndef ENGINE_SCRIPTLOADER_H
#define ENGINE_SCRIPTLOADER_H

// The file name is made up (the original's isn't known).
// Loading script files (ScriptLoader.cpp). The names are made up.

class gmFunctionObject;

// Compiles (or binds, if compiled) a script file of a_size bytes and keeps its main function
// alive; returns it (NULL if it fails)
gmFunctionObject* LoadScript(void*, void*, unsigned int a_size, const char* a_name,
                             unsigned int* a_outSize);
// Lets a function kept by LoadScript be collected
bool FreeScript(gmFunctionObject* a_function);

#endif
