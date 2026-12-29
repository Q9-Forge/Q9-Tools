//-------------------------------------------------------------------------------------------------
// File:        setkey.c
//
// Description: Show or change the keyboard layout of the console. A layout name selects the
//              file /dd/SYS/KEYMAPS/<name>; "us" selects the layout built into the drivers.
// Owner:       cla / afoe
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-29| 0.10| Initial version                                                          | cla
//---------+-----+--------------------------------------------------------------------------+------
#include "q9help.h"
#include "q9keymap.h"
#include <programs/user.h>

#define CONSOLE         "/term"             // primary console; it owns the keyboard
#define DIRECTORY       "/dd/SYS/KEYMAPS/"  // layout files built from driver/usb/keymaps
#define MODE_READ       1U                  // Q$Open access mode: read
#define MODE_UPDATE     3U                  // Q$Open access mode: read and write
#define ERR_EOF         211U                // QErr$EOF: end of file
#define ERR_UNKSVC      208U                // QErr$UnkSvc: console without layout support
#define ERR_PNNF        216U                // QErr$PNNF: path name not found
#define ERR_PARAM       225U                // QErr$Param: record or name rejected
#define CR              '\r'                // end of a command line

//-------------------------------------------------------------------------------------------------
// Function:     usage
// Description:  Print the usage text.
// Parameter:    -
// Return:       void
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    put("Usage: setkey [name]\r\n"
        "Show or change the keyboard layout of the console.\r\n"
        "  us      layout built into the keyboard drivers\r\n"
        "  name    load /dd/SYS/KEYMAPS/name, e.g. setkey de\r\n");
}

//-------------------------------------------------------------------------------------------------
// Function:     error_text
// Description:  Print an error number as group:code with three digits each, e.g. 000:216.
// Parameter:    uint32_t error                   error number
// Return:       void
//-------------------------------------------------------------------------------------------------
static void error_text(uint32_t error)
{
    uint32_t parts[2] = {error >> 8, error & 0xff};
    char text[] = "000:000";
    for (unsigned i = 0; i < 2; i++) {
        uint32_t value = parts[i] % 1000;
        for (unsigned digit = 0; digit < 3; digit++) {
            text[i * 4 + 2 - digit] = (char)('0' + value % 10);
            value /= 10;
        }
    }
    put(text);
}

//-------------------------------------------------------------------------------------------------
// Function:     fail
// Description:  Print an error line for a failed request.
// Parameter:    const char *name                 layout name or 0
//               int64_t error                    negative error number
// Return:       int                              exit status 1
//-------------------------------------------------------------------------------------------------
static int fail(const char *name, int64_t error)
{
    uint32_t code = (uint32_t)-error;
    put("setkey: ");
    if (code == ERR_UNKSVC) {
        put("this console has no loadable keyboard layouts\r\n");
    } else if (name && code == ERR_PNNF) {
        put("unknown layout '");
        put(name);
        put("'\r\n");
    } else if (name && code == ERR_PARAM) {
        put("'");
        put(name);
        put("' is not a keyboard layout\r\n");
    } else {
        put("Error #");
        error_text(code);
        put("\r\n");
    }
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:     read_layout
// Description:  Read a layout file. The driver validates the contents.
// Parameter:    const char *name                 layout name
//               uint8_t *record                  buffer of Q9A_SS_BUFFER_MAX + 1 bytes
// Return:       int64_t                          bytes read or negative error number
//-------------------------------------------------------------------------------------------------
static int64_t read_layout(const char *name, uint8_t *record)
{
    char path[sizeof(DIRECTORY) + Q9_KEYMAP_NAME];
    size_t n = 0;
    for (const char *p = DIRECTORY; *p; ++p) path[n++] = *p;
    for (const char *p = name; *p; ++p) path[n++] = *p;
    path[n] = 0;
    int64_t file = call(Q9A_I_OPEN, (uintptr_t)path, MODE_READ).value;
    if (file < 0) return file;
    int64_t total = 0;
    while (total <= (int64_t)Q9A_SS_BUFFER_MAX) {
        int64_t got = call3(Q9A_I_READ, (uint64_t)file, (uintptr_t)(record + total),
                            Q9A_SS_BUFFER_MAX + 1 - (uint64_t)total).value;
        if (got == -(int64_t)ERR_EOF || got == 0) break;
        if (got < 0) {
            total = got;
            break;
        }
        total += got;
    }
    call(Q9A_I_CLOSE, (uint64_t)file, 0);
    if (total > (int64_t)Q9A_SS_BUFFER_MAX || total == 0) return -(int64_t)ERR_PARAM;
    return total;
}

//-------------------------------------------------------------------------------------------------
// Function:     q9a_program
// Description:  Program entry: parse the optional layout name and send it to the console.
// Parameter:    const char *args                 command line
// Return:       int                              exit status
//-------------------------------------------------------------------------------------------------
int q9a_program(const char *args)
{
    if (q9_help_requested(args, ~0U)) {
        usage();
        return 0;
    }
    char name[Q9_KEYMAP_NAME + 1];
    unsigned n = 0;
    while (*args == ' ') ++args;
    for (; *args && *args != ' ' && *args != CR; ++args) {
        char c = *args;
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        if (n == Q9_KEYMAP_NAME ||
            !((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) {
            usage();
            return 1;
        }
        name[n++] = c;
    }
    while (*args == ' ') ++args;
    if (*args && *args != CR) {
        usage();
        return 1;
    }
    for (unsigned i = n; i <= Q9_KEYMAP_NAME; i++) name[i] = 0;

    int64_t console = call(Q9A_I_OPEN, (uintptr_t)CONSOLE, MODE_UPDATE).value;
    if (console < 0) return fail(0, console);
    int64_t rc = 0;
    if (n == 2 && name[0] == 'u' && name[1] == 's') {
        rc = call4(Q9A_I_SETSTT, (uint64_t)console, Q9A_SS_KEYMAP, (uintptr_t)name, Q9_KEYMAP_NAME).value;
    } else if (n) {
        uint8_t record[Q9A_SS_BUFFER_MAX + 1];
        rc = read_layout(name, record);
        if (rc > 0)
            rc = call4(Q9A_I_SETSTT, (uint64_t)console, Q9A_SS_KEYMAP, (uintptr_t)record, (uint64_t)rc).value;
    }
    char current[Q9_KEYMAP_NAME + 1] = {0};
    if (rc >= 0)
        rc = call4(Q9A_I_GETSTT, (uint64_t)console, Q9A_SS_KEYMAP, (uintptr_t)current, Q9_KEYMAP_NAME).value;
    call(Q9A_I_CLOSE, (uint64_t)console, 0);
    if (rc < 0) return fail(n ? name : 0, rc);
    put("Keyboard layout: ");
    put(current);
    put("\r\n");
    return 0;
}
