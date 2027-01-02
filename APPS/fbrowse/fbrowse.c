/* A graphical directory browser for native WINMAN window paths. */
#include <dir.h>
#include <modes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <UNIX/stat.h>
#include <programs/user.h>
#include <q9device_info.h>
#include <q9path_info.h>

enum { WIDTH = 320, LIST_TOP = 44, ROW_HEIGHT = 15, PAGE = 8, PATH_SIZE = 256, DOUBLE_CLICK_TICKS = 40 };
enum { DESKTOP, PANEL, ROW_ALT, SELECTED, INK, MUTED, ACCENT, GOLD, LINE };
enum { UNKNOWN, FOLDER, FILE_ENTRY, INACCESSIBLE };

struct entry {
    char name[Q9_DIR_NAME_MAX];
    unsigned kind;
};

struct listing {
    struct entry *entries;
    size_t count, capacity;
};

static struct listing list;
static size_t selected, first;
static char directory[PATH_SIZE], status[80];
static uint8_t commands[4096];
static unsigned used;
static uint32_t mouse_sequence, mouse_wheel, last_click;
static int pending_click;
static int failed, volumes, show_hidden, quit, canvas, keyboard_escape;
static uint32_t native_text;

static int write_window(const void *data, unsigned n)
{
    return call3(Q9A_I_WRITE, 1, (uintptr_t)data, n).value == n;
}

static void flush(void)
{
    if (used && !failed)
        failed = !write_window(commands, used);
    used = 0;
}

static void command(const uint8_t *data, unsigned n)
{
    if (n > sizeof(commands) - used)
        flush();
    memcpy(commands + used, data, n);
    used += n;
}

static void rect(unsigned x, unsigned y, unsigned w, unsigned h, unsigned color)
{
    unsigned right = x + w - 1;
    const uint8_t code[] = {27, 0x77, x >> 8, x, y, right >> 8, right, y + h - 1, color};
    command(code, sizeof code);
}

static void label(unsigned x, unsigned y, const char *name, unsigned limit, unsigned color)
{
    while (*name && limit--) {
        unsigned ch = (unsigned char)*name++;
        const uint8_t code[] = {27, native_text ? 0x67 : 0x7b, x >> 8, x,
                                native_text ? y - 2 : y, ch >= 32 && ch < 127 ? ch : '?', color};
        command(code, sizeof code);
        x += 8;
    }
}

static void button(unsigned x, unsigned y, unsigned w, const char *title, unsigned active)
{
    rect(x, y, w, 16, active ? ACCENT : PANEL);
    label(x + 5, y + 4, title, (w - 5) / 8, active ? DESKTOP : INK);
}

static int append(struct listing *out, const char *name, unsigned kind)
{
    if (out->count == out->capacity) {
        size_t limit = SIZE_MAX / sizeof(*out->entries);
        if (out->capacity > limit / 2)
            return 0;
        size_t capacity = out->capacity ? out->capacity * 2 : 32;
        struct entry *entries = realloc(out->entries, capacity * sizeof(*entries));
        if (!entries)
            return 0;
        out->entries = entries;
        out->capacity = capacity;
    }
    struct entry *entry = &out->entries[out->count++];
    snprintf(entry->name, sizeof entry->name, "%s", name);
    entry->kind = kind;
    return 1;
}

static int by_name(const void *a, const void *b)
{
    return strcmp(((const struct entry *)a)->name, ((const struct entry *)b)->name);
}

static void display_list(struct listing next, int show_volumes)
{
    if (next.count > 1)
        qsort(next.entries, next.count, sizeof(*next.entries), by_name);
    free(list.entries);
    list = next;
    volumes = show_volumes;
    first = selected = 0;
    status[0] = 0;
}

static int open_directory(const char *path)
{
    DIR *dir = opendir(path);
    if (!dir) {
        strcpy(status, "Could not open folder");
        return 0;
    }
    struct listing next = {0};
    struct direct *record;
    while ((record = readdir(dir))) {
        const char *name = record->d_name;
        if ((!show_hidden && name[0] == '.') || !strcmp(name, ".") || !strcmp(name, "..") ||
            strchr(name, '/'))
            continue;
        if (!append(&next, name, UNKNOWN)) {
            strcpy(status, "Not enough memory for folder");
            closedir(dir);
            free(next.entries);
            return 0;
        }
    }
    closedir(dir);
    struct { char data[PATH_SIZE], execution[PATH_SIZE]; } paths;
    if (_os_chgdir(path, FAM_READ) ||
        call(Q9A_DIRECTORIES, (uintptr_t)&paths, 0).value < 0) {
        strcpy(status, "Could not change folder");
        free(next.entries);
        return 0;
    }
    strcpy(directory, paths.data);
    display_list(next, 0);
    return 1;
}

static void open_volumes(void)
{
    struct listing next = {0};
    int ok = append(&next, "/dd", FOLDER);
    struct q9a_device_info device;
    int64_t cursor = 0;
    while (ok && (cursor = call(Q9A_DEVICE, cursor, (uintptr_t)&device).value) > 0) {
        if (device.selector || !strcmp(device.name, "dd"))
            continue;
        if (strcmp(device.manager, "fatfm") && strcmp(device.manager, "rbf") &&
            strcmp(device.manager, "rfm") && strcmp(device.manager, "dhfmgr"))
            continue;
        char name[sizeof device.name + 1];
        snprintf(name, sizeof name, "/%s", device.name);
        ok = append(&next, name, FOLDER);
    }
    if (!ok) {
        free(next.entries);
        strcpy(status, "Not enough memory for volumes");
        return;
    }
    display_list(next, 1);
}

static int entry_path(char path[PATH_SIZE], const struct entry *entry)
{
    if (volumes) {
        strcpy(path, entry->name);
        return 1;
    }
    const char *separator = directory[strlen(directory) - 1] == '/' ? "" : "/";
    int n = snprintf(path, PATH_SIZE, "%s%s%s", directory, separator, entry->name);
    return n >= 0 && n < PATH_SIZE;
}

static unsigned kind(struct entry *entry)
{
    if (entry->kind == UNKNOWN) {
        struct stat info;
        entry->kind = stat(entry->name, &info) ? INACCESSIBLE :
                      (info.st_mode & S_IFDIR) ? FOLDER : FILE_ENTRY;
    }
    return entry->kind;
}

static void draw(void)
{
    if (native_text)
        command((const uint8_t *)"\033\146", 2);
    rect(0, 0, WIDTH, 200, DESKTOP);
    button(8, 6, 28, "Up", 0);
    button(42, 6, 68, "Volumes", volumes);
    button(116, 6, 68, "Refresh", 0);
    if (!volumes)
        button(190, 6, 62, "Hidden", show_hidden);
    label(266, 10, "FILES", 5, ACCENT);
    rect(8, 26, 304, 14, PANEL);
    const char *path = volumes ? "Volumes" : directory;
    size_t n = strlen(path);
    if (n > 36) {
        label(12, 29, "...", 3, MUTED);
        label(36, 29, path + n - 33, 33, INK);
    } else {
        label(12, 29, path, 36, INK);
    }
    rect(8, LIST_TOP, 304, PAGE * ROW_HEIGHT, PANEL);
    if (!list.count)
        label(16, LIST_TOP + 8, "Empty folder", 35, MUTED);
    for (unsigned row = 0; row < PAGE && first + row < list.count; row++) {
        size_t i = first + row;
        struct entry *entry = &list.entries[i];
        unsigned y = LIST_TOP + row * ROW_HEIGHT;
        unsigned type = kind(entry);
        rect(8, y, 304, ROW_HEIGHT, i == selected ? SELECTED : row & 1 ? ROW_ALT : PANEL);
        if (type == FOLDER) {
            rect(14, y + 4, 5, 2, GOLD);
            rect(14, y + 6, 11, 6, GOLD);
        } else {
            rect(16, y + 3, 7, 10, MUTED);
            rect(17, y + 7, 5, 1, LINE);
            rect(17, y + 9, 5, 1, LINE);
        }
        label(31, y + 4, entry->name, 34, type == INACCESSIBLE ? MUTED : INK);
    }
    button(8, 169, 53, "Prev", 0);
    button(67, 169, 53, "Next", 0);
    char count[32];
    snprintf(count, sizeof count, "%lu / %lu", (unsigned long)(list.count ? selected + 1 : 0),
             (unsigned long)list.count);
    label(128, 173, count, 15, MUTED);
    if (list.count)
        button(259, 169, 53, kind(&list.entries[selected]) == FOLDER ? "Open" : "Run", 1);
    label(8, 190, status[0] ? status : "Alt-Tab Switch  |  Q Close", 38, MUTED);
    command((const uint8_t *)"\033\172", 2);
    flush();
}

static void select_entry(size_t i)
{
    if (!list.count)
        return;
    selected = i < list.count ? i : list.count - 1;
    if (selected < first)
        first = selected;
    if (selected - first >= PAGE)
        first = selected - PAGE + 1;
    status[0] = 0;
}

static void parent(void)
{
    const char *slash = strrchr(directory, '/');
    if (volumes || slash == directory)
        open_volumes();
    else
        open_directory("..");
}

static int mouse_position(struct q9a_canvas_mouse *mouse)
{
    return call4(Q9A_I_GETSTT, 1, Q9A_SS_CANVAS_MOUSE, (uintptr_t)mouse, sizeof(*mouse)).value >= 0;
}

static uint32_t read_wheel(void)
{
    struct q9a_mouse_state mouse;
    return call4(Q9A_I_GETSTT, 1, Q9A_SS_MOUSE, (uintptr_t)&mouse, sizeof mouse).value < 0 ?
           mouse_wheel : mouse.wheel;
}

static int begin_canvas(void)
{
    static const uint32_t colors[] = {
        0x121a24, 0x202c39, 0x253342, 0x2b5264, 0xf0f5f9, 0xaebdca, 0x70ddc3, 0xffce73, 0x627181
    };
    if (!write_window("\033\161\001", 3))
        return 0;
    canvas = 1;
    if (!write_window("\033\157Files\0\0\0\0\0\0\0", 14))
        return 0;
    struct q9a_canvas_mouse mouse;
    if (!mouse_position(&mouse))
        return 0;
    mouse_sequence = mouse.sequence;
    mouse_wheel = read_wheel();
    for (unsigned i = 0; i < sizeof colors / sizeof colors[0]; i++) {
        uint32_t rgb = colors[i];
        const uint8_t code[] = {27, 0x72, i, rgb >> 16, rgb >> 8, rgb};
        command(code, sizeof code);
    }
    return 1;
}

static int read_key(void)
{
    int64_t ready = call(Q9A_I_GETSTT, 0, Q9A_SS_READY).value;
    if (ready == -246 || ready == 0)
        return -1;
    uint8_t key;
    if (ready < 0 || call3(Q9A_I_READ, 0, (uintptr_t)&key, 1).value != 1) {
        failed = 1;
        return -1;
    }
    return key;
}

static void launch(const char *path)
{
    if (!write_window("\033\161\000\033\157\0\0\0\0\0\0\0\0\0\0\0\0", 17)) {
        failed = 1;
        return;
    }
    canvas = 0;
    struct result child = fork_program_paths(path, "", 3);
    if (child.value > 0) {
        struct wait_result result;
        do {
            result = wait_for((uint32_t)child.value, 0);
        } while (!result.pid && !quit);
        if (quit)
            return;
        if (result.pid < 0)
            snprintf(status, sizeof status, "Wait failed (%ld)", (long)-result.pid);
        else if (result.status)
            snprintf(status, sizeof status, "Program exited (%lu)", (unsigned long)result.status);
        else
            strcpy(status, "Program finished");
        if (!write_window("\033\161\000", 3)) {
            failed = 1;
            return;
        }
        printf("\r\n%s. Press Enter for Files.\r\n", status);
        while (!quit && !failed) {
            int key = read_key();
            if (key == '\r' || key == '\n')
                break;
            if (key < 0)
                call(Q9A_SLEEP, 2, 0);
        }
    } else {
        snprintf(status, sizeof status, "Could not run program (%ld)", (long)-child.value);
    }
    keyboard_escape = 0;
    if (!quit && !failed)
        failed = !begin_canvas();
}

static void activate(void)
{
    if (!list.count)
        return;
    struct entry *entry = &list.entries[selected];
    unsigned type = kind(entry);
    char path[PATH_SIZE];
    if (type == INACCESSIBLE) {
        strcpy(status, "Entry is unavailable");
    } else if (!entry_path(path, entry)) {
        strcpy(status, "Path is too long");
    } else if (type == FOLDER) {
        open_directory(path);
    } else {
        launch(path);
    }
}

static void refresh(void)
{
    if (volumes) open_volumes();
    else open_directory(".");
}

static void toggle_hidden(void)
{
    if (!volumes) {
        show_hidden = !show_hidden;
        if (!open_directory("."))
            show_hidden = !show_hidden;
    }
}

static void page(int forward)
{
    if (!list.count)
        return;
    size_t row = selected - first;
    if (forward) {
        if (list.count - first <= PAGE)
            return;
        first += PAGE;
    } else {
        first = first > PAGE ? first - PAGE : 0;
    }
    select_entry(first + row);
}

static int key_action(int key)
{
    if (keyboard_escape == 2) {
        keyboard_escape = 0;
        if (key == 'A') select_entry(selected ? selected - 1 : 0);
        else if (key == 'B') select_entry(selected + 1);
        else if (key == 'C') activate();
        else if (key == 'D') parent();
        else return 0;
        return 1;
    }
    if (keyboard_escape == 1 && key == '[') {
        keyboard_escape = 2;
        return 0;
    }
    keyboard_escape = key == 27;
    switch (key) {
    case 'q': case 'Q': case 17: quit = 1; break;
    case '\r': case '\n': activate(); break;
    case 8: case 127: parent(); break;
    case 'v': case 'V': open_volumes(); break;
    case 'r': case 'R': refresh(); break;
    case 'h': case 'H': toggle_hidden(); break;
    case '-': page(0); break;
    case '+': page(1); break;
    default: return 0;
    }
    return 1;
}

static int click(unsigned x, unsigned y)
{
    int was_pending = pending_click;
    pending_click = 0;
    if (y >= 6 && y < 22) {
        if (x >= 8 && x < 36) parent();
        else if (x >= 42 && x < 110) open_volumes();
        else if (x >= 116 && x < 184) refresh();
        else if (!volumes && x >= 190 && x < 252) toggle_hidden();
        else return 0;
    } else if (y >= LIST_TOP && y < LIST_TOP + PAGE * ROW_HEIGHT && x >= 8 && x < 312) {
        size_t row = first + (y - LIST_TOP) / ROW_HEIGHT;
        if (row >= list.count)
            return 0;
        uint32_t now = (uint32_t)call(Q9A_TICKS, 0, 0).value;
        if (was_pending && row == selected && now - last_click <= DOUBLE_CLICK_TICKS) {
            activate();
        } else {
            select_entry(row);
            last_click = now;
            pending_click = 1;
        }
    } else if (y >= 169 && y < 185) {
        if (x >= 8 && x < 61) page(0);
        else if (x >= 67 && x < 120) page(1);
        else if (x >= 259 && x < 312) activate();
        else return 0;
    } else {
        return 0;
    }
    return 1;
}

static void signal_handler(uint32_t signal, uint32_t data)
{
    (void)data;
    if (signal == Q9A_S_INT || signal == Q9A_S_QUIT)
        quit = 1;
}

int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && argv[1][0] == '-')) {
        puts("Usage: fbrowse [volume-or-folder] <>>>/w &");
        return argc != 2 || strcmp(argv[1], "--help");
    }

    struct q9a_path_info paths[3];
    for (unsigned i = 0; i < 3; i++) {
        if (call4(Q9A_PATH_REPORT, i, (uintptr_t)&paths[i], Q9A_PATH_LOCAL, 0).value <= 0 ||
            strcmp(paths[i].device, paths[0].device)) {
            fputs("fbrowse: use fbrowse [folder] <>>>/w &\r\n", stderr);
            return 1;
        }
    }
    struct q9a_canvas_mouse mouse;
    if (!mouse_position(&mouse)) {
        fputs("fbrowse: needs a WINMAN window\r\n", stderr);
        return 1;
    }
    native_text = 0;
    (void)call4(Q9A_I_GETSTT, 1, Q9A_SS_CANVAS_TEXT, (uintptr_t)&native_text, sizeof native_text);
    if (intercept(signal_handler).value < 0)
        return 1;
    if (!open_directory(argc == 2 ? argv[1] : ".")) {
        char error[sizeof status];
        strcpy(error, status);
        strcpy(directory, "/dd");
        open_volumes();
        strcpy(status, error);
    }
    failed = !begin_canvas() || !write_window("\033\041", 2);
    int dirty = 1;
    while (!quit && !failed) {
        if (dirty)
            draw();
        dirty = 0;
        if (!mouse_position(&mouse)) {
            failed = 1;
            break;
        }
        uint32_t wheel = read_wheel();
        int32_t scroll = (int32_t)(wheel - mouse_wheel);
        mouse_wheel = wheel;
        if (scroll && mouse.inside && mouse.y >= LIST_TOP && mouse.y < LIST_TOP + PAGE * ROW_HEIGHT) {
            pending_click = 0;
            size_t step = scroll > 0 ? (uint32_t)scroll : 0u - (uint32_t)scroll;
            select_entry(scroll < 0 ? selected + step : selected > step ? selected - step : 0);
            dirty = 1;
        }
        if (mouse.sequence != mouse_sequence) {
            mouse_sequence = mouse.sequence;
            dirty |= click(mouse.press_x, mouse.press_y);
        }
        for (unsigned i = 0; i < 16 && !quit && !failed; i++) {
            int key = read_key();
            if (key < 0)
                break;
            pending_click = 0;
            dirty |= key_action(key);
        }
        if (!dirty && !quit && !failed)
            call(Q9A_SLEEP, 3, 0);
    }
    if (canvas)
        write_window("\033\161\000\033\157\0\0\0\0\0\0\0\0\0\0\0\0", 17);
    free(list.entries);
    return failed;
}
