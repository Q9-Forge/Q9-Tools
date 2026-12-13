/* Per-process global variables of a tool, for every Q9 target.
 *
 * Q9/x86 and Q9/ESP32 modules have no writable data section of their own; their globals live in
 * the per-process tool storage that q9e_tool_storage() returns. Other targets use an ordinary
 * static variable. A tool collects all of its globals in one structure and reaches them through
 * Q9G, so the same source builds everywhere:
 *
 *     #include "../../include/q9_globals.h"
 *
 *     struct q9_globals {
 *         int field_number;
 *         int separator;
 *     };
 *     Q9_GLOBALS_DEFINE;
 *
 *     Q9G.separator = ' ';
 *
 * The tool storage is not cleared or initialised: main() sets every field before using it.
 * Pointer-valued initialisers (tables of strings) are not possible in tool storage either.
 * The structure must fit in Q9_TOOL_STORAGE_SIZE bytes (512 bytes of module data minus the
 * 256 bytes the shared runtime keeps); a larger one stops the build. */
#ifndef Q9_GLOBALS_H
#define Q9_GLOBALS_H

#ifndef Q9_TOOL_STORAGE_SIZE
#define Q9_TOOL_STORAGE_SIZE 256
#endif

#if defined(__Q9_XTENSA__) || defined(__Q9_X86__)
extern void *q9e_tool_storage(void);
#define Q9G (*(struct q9_globals *)q9e_tool_storage())
#define Q9_GLOBALS_DEFINE \
    typedef char q9_globals_fit_tool_storage[sizeof(struct q9_globals) <= Q9_TOOL_STORAGE_SIZE ? 1 : -1]
#else
#define Q9G q9_globals_data
#define Q9_GLOBALS_DEFINE static struct q9_globals q9_globals_data
#endif

#endif
