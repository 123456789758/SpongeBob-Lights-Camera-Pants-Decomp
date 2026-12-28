#ifndef ENGINE_MACROS_H
#define ENGINE_MACROS_H

// The file name is made up (the original's isn't known).
// The length of an array, signed and unsigned (as in the Twilight Princess decomp).
#define ARRAY_SIZE(array) (int)(sizeof(array) / sizeof(array[0]))
#define ARRAY_SIZEU(array) (sizeof(array) / sizeof(array[0]))

#endif
