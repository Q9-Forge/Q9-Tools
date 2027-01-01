/* Run the browser event loop against a deterministic native-service fixture. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define opendir fixture_opendir
#define readdir fixture_readdir
#define closedir fixture_closedir
#define stat fixture_stat
#include <dir.h>
#include <UNIX/stat.h>
#include "abi.h"
#include "q9path_info.h"
#include "q9device_info.h"

#define Q9A_USER_H
struct result { int64_t value; uint64_t extra; };
struct wait_result { int64_t pid; uint64_t status, ticks; };
static struct result call4(unsigned, uint64_t, uint64_t, uint64_t, uint64_t);
static struct result call3(unsigned, uint64_t, uint64_t, uint64_t);
static struct result call(unsigned, uint64_t, uint64_t);
static struct result intercept(void (*)(uint32_t, uint32_t));
static struct result fork_program_paths(const char *, const char *, unsigned);
static struct wait_result wait_for(uint32_t, uint32_t);

#define main browser_main
#include "../fbrowse.c"
#undef main

struct q9_dir { unsigned item; const char *const *names; };
static struct q9_dir open_dir;
static struct direct record;
static char cwd[PATH_SIZE] = "/dd";
static unsigned presses, output_modes, launches, reads, paints, mouse_capture, active;

DIR *opendir(const char *path)
{
    static const char *const root[] = {".", "..", "._CMDS", "CMDS", "notes", NULL};
    static const char *const cmds[] = {"mdir", NULL};
    static const char *const external[] = {"DATA", NULL};
    const char *resolved = !strcmp(path, ".") ? cwd : path;
    if (!strcmp(resolved, "/dd") || !strcmp(resolved, ".."))
        open_dir.names = root;
    else if (!strcmp(resolved, "/dd/CMDS"))
        open_dir.names = cmds;
    else if (!strcmp(resolved, "/h0"))
        open_dir.names = external;
    else
        return NULL;
    open_dir.item = 0;
    return &open_dir;
}

struct direct *readdir(DIR *dir)
{
    const char *name = dir->names[dir->item];
    if (!name) return NULL;
    strcpy(record.d_name, name);
    dir->item++;
    return &record;
}

int closedir(DIR *dir)
{
    assert(dir == &open_dir);
    return 0;
}

error_code _os_chgdir(const char *path, u_int32 mode)
{
    assert(mode == FAM_READ);
    if (!strcmp(path, ".."))
        path = "/dd";
    if (strcmp(path, "."))
        strcpy(cwd, path);
    return 0;
}

/* Use an alternate symbol for the fixture, avoiding the libc stat ABI. */
int stat(const char *path, struct stat *info)
{
    info->st_mode = !strcmp(path, "CMDS") || !strcmp(path, "DATA") ? S_IFDIR : 0;
    return 0;
}

static struct result ret(int64_t value) { return (struct result){value, 0}; }

static struct result call4(unsigned svc, uint64_t a, uint64_t b, uint64_t c, uint64_t d)
{
    if (svc == Q9A_PATH_REPORT) {
        struct q9a_path_info *info = (void *)(uintptr_t)b;
        strcpy(info->device, "w2");
        return ret(1);
    }
    if (svc == Q9A_DIRECTORIES) {
        strcpy((char *)(uintptr_t)a, cwd);
        return ret(0);
    }
    if (svc == Q9A_DEVICE) {
        if (a) return ret(0);
        struct q9a_device_info *info = (void *)(uintptr_t)b;
        strcpy(info->name, "h0");
        strcpy(info->manager, "fatfm");
        info->selector = 0;
        return ret(1);
    }
    if (svc == Q9A_I_GETSTT && b == Q9A_SS_CANVAS_MOUSE) {
        struct q9a_canvas_mouse *out = (void *)(uintptr_t)c;
        assert(d == sizeof(*out));
        /* Initial and post-launch baseline reads must not dispatch presses. */
        if (mouse_capture) {
            mouse_capture = 0;
            *out = (struct q9a_canvas_mouse){.sequence = presses};
            return ret(0);
        }
        static const unsigned actions[][2] = {
            {28, 48}, {28, 48}, {28, 48}, /* slow selection, then double-click CMDS */
            {28, 48}, {28, 48}, /* double-click mdir */
            {70, 12},           /* volume list */
            {28, 63}, {280, 175} /* select and open /h0 */
        };
        *out = (struct q9a_canvas_mouse){.sequence = presses};
        if (active && presses < sizeof(actions)/sizeof(actions[0])) {
            out->press_x = actions[presses][0];
            out->press_y = actions[presses][1];
            out->sequence = ++presses;
        }
        return ret(0);
    }
    if (svc == Q9A_I_GETSTT && b == Q9A_SS_MOUSE) {
        struct q9a_mouse_state *out = (void *)(uintptr_t)c;
        *out = (struct q9a_mouse_state){0};
        return ret(0);
    }
    if (svc == Q9A_I_GETSTT && b == Q9A_SS_CANVAS_TEXT) {
        assert(d == sizeof(uint32_t));
        *(uint32_t *)(uintptr_t)c = 1;
        return ret(0);
    }
    if (svc == Q9A_I_GETSTT && b == Q9A_SS_READY)
        return ret((launches && !reads) || presses == 8 ? 1 : -246);
    if (svc == Q9A_I_READ) {
        char *key = (void *)(uintptr_t)b;
        *key = reads++ ? 'q' : '\r';
        return ret(1);
    }
    if (svc == Q9A_I_WRITE) {
        const uint8_t *bytes = (void *)(uintptr_t)b;
        if (c >= 3 && bytes[0] == 27 && bytes[1] == 0x71) {
            output_modes++;
            mouse_capture = bytes[2] != 0;
        }
        if (c >= 2 && bytes[0] == 27 && bytes[1] == 0x21)
            active = 1;
        if (c >= 2 && bytes[c - 2] == 27 && bytes[c - 1] == 0x7a) {
            int cleared = 0, labels = 0;
            for (unsigned i = 1; i < c; ++i) {
                cleared |= bytes[i - 1] == 27 && bytes[i] == 0x66;
                labels |= bytes[i - 1] == 27 && bytes[i] == 0x67;
            }
            assert(cleared && labels);
            paints++;
        }
        return ret(c);
    }
    if (svc == Q9A_TICKS)
        return ret(presses == 1 ? 1 : 44 + presses * 8);
    assert(svc == Q9A_SLEEP);
    return ret(0);
}

static struct result call3(unsigned svc, uint64_t a, uint64_t b, uint64_t c)
{ return call4(svc, a, b, c, 0); }
static struct result call(unsigned svc, uint64_t a, uint64_t b)
{ return call4(svc, a, b, 0, 0); }
static struct result intercept(void (*handler)(uint32_t, uint32_t))
{ assert(handler); return ret(0); }

static struct result fork_program_paths(const char *path, const char *args, unsigned count)
{
    assert(!strcmp(path, "/dd/CMDS/mdir") && !strcmp(cwd, "/dd/CMDS"));
    assert(!*args && count == 3 && !canvas);
    launches++;
    return ret(42);
}

static struct wait_result wait_for(uint32_t pid, uint32_t ticks)
{
    assert(pid == 42 && !ticks);
    return (struct wait_result){42, 0, 0};
}

int main(void)
{
    char *argv[] = {"fbrowse", "/dd", NULL};
    assert(!browser_main(2, argv));
    assert(launches == 1 && !strcmp(cwd, "/h0"));
    assert(output_modes >= 4 && paints >= 5);
    puts("PASS graphical selection, folder navigation, program launch and volume switching");
}
