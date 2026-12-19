/* Unified single-TU entry point for QCC (68k/ARM64) and native Q9 ports (ARM64/RV64/ARM32/x86/ESP32). */
#include "../../include/q9_tool_abi.h"
#if !Q9_TOOL_RUNTIME
#define Q9_OS9 1
#endif
#include "terminal.c"
#include "syntax.c"
#include "config.c"
#include "editor.c"
