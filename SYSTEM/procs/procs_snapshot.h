/* Regular and alternate tables over the shared Q9 process snapshot API. */
#include "abi.h"
static char *procs_digits(char *out, uint64_t value, unsigned int width)
{
    char reverse[24]; unsigned int n = 0;
    do { reverse[n++] = (char)('0' + value % 10); value /= 10; } while (value);
    while (width > n) { *out++ = '0'; width--; }
    while (n) *out++ = reverse[--n];
    *out = 0; return out;
}
static void procs_memory(char *out, uint64_t bytes)
{
    uint64_t hundredths = (bytes * 100 + 512) / 1024;
    out = procs_digits(out, hundredths / 100, 1); *out++ = '.';
    out = procs_digits(out, hundredths % 100, 2); *out++ = 'k'; *out = 0;
}
static void procs_time(char *out, uint64_t ticks, int cpu)
{
    uint64_t seconds = ticks / 100;
    if (seconds >= 3600) {
        out = procs_digits(out, seconds / 3600, 1); *out++ = ':';
        out = procs_digits(out, seconds / 60 % 60, 2); *out++ = ':';
        out = procs_digits(out, seconds % 60, 2);
    } else if (seconds >= 60 || !cpu) {
        out = procs_digits(out, seconds / 60, 2); *out++ = ':';
        out = procs_digits(out, seconds % 60, 2);
    } else out = procs_digits(out, seconds, 1);
    if (cpu) { *out++ = '.'; procs_digits(out, ticks % 100, 2); }
}
static char procs_state(u_int32 state)
{
    switch (state) {
    case Q9A_RUNNING: return '*';
    case Q9A_READY: return 'a';
    case Q9A_READING: case Q9A_WAITING: return 'w';
    case Q9A_SLEEPING: return 's';
    case Q9A_ZOMBIE: return 'z';
    case Q9A_SUSPENDED: return 'h';
    default: return '?';
    }
}
static const char *procs_last(uint64_t service)
{
    switch (service) {
    case UINT64_MAX: return "-";
    case Q9A_EXIT: return "Exit";
    case Q9A_MEMORY: case Q9A_MEMMAP: return "GBlkMp";
    case Q9A_MODULE: return "GModDr";
    case Q9A_MODULE_READ: return "CpyMem";
    case Q9A_PROCESS: return "GPrDsc";
    case Q9A_YIELD: return "Yield";
    case Q9A_FORK: return "Fork";
    case Q9A_ID: return "ID";
    case Q9A_SPRIOR: return "SPrior";
    case Q9A_SUSER: return "SUser";
    case Q9A_CHAIN: return "Chain";
    case Q9A_SRQMEM: return "SRqMem";
    case Q9A_SRTMEM: return "SRtMem";
    case Q9A_SSPD: return "SSpd";
    case Q9A_APROC: return "AProc";
    case Q9A_GETSYS: return "GetSys";
    case Q9A_SETSYS: return "SetSys";
    case Q9A_SEND: return "Send";
    case Q9A_SLEEP: return "Sleep";
    case Q9A_WAIT: return "Wait";
    case Q9A_WRITE: return "Write";
    case Q9A_READ: return "Read";
    case Q9A_TICKS: return "Ticks";
    case Q9A_POWER: return "Power";
    default: return "Unknown";
    }
}
static void procs_regular(const struct q9_process_snapshot *p)
{
    char memory[32], cpu[48], age[48], owner[16];
    char *end=procs_digits(owner,p->p_owner>>16,1); *end++='.';
    procs_digits(end,p->p_owner&65535U,1);
    procs_memory(memory, p->p_datasz);
    procs_time(cpu, p->p_uticks + p->p_sticks, 1); if(p->p_age_ticks==UINT64_MAX) strcpy(age,"-"); else procs_time(age, p->p_age_ticks, 0);
    printf("%5u %5u %11s %5u %8s %3u %c %11s %8s %s\015", p->p_id, p->p_pid,
           owner, p->p_prior, memory, p->p_state == Q9A_ZOMBIE ? p->p_status : 0,
           procs_state(p->p_state), cpu, age, p->p_name);
}
static void procs_alternate(const struct q9_process_snapshot *p)
{
    char read_bytes[24],written_bytes[24];
    if(p->p_rbytes==UINT64_MAX) strcpy(read_bytes,"-"); else procs_digits(read_bytes,p->p_rbytes,1);
    if(p->p_wbytes==UINT64_MAX) strcpy(written_bytes,"-"); else procs_digits(written_bytes,p->p_wbytes,1);
    printf("%5u %5u %5u %8lu %8lu %-7s %8s %8s %s\015", p->p_id, p->p_pid,
           p->p_age, (unsigned long)p->p_fcalls, (unsigned long)p->p_icalls, procs_last(p->p_last),
           read_bytes, written_bytes, p->p_name);
}
int main(int argc, char **argv)
{
    struct options options; memset(&options, 0, sizeof(options));
    for (int i = 1; i < argc; i++) {
        const char *text = argv[i];
        if (*text == '-') {
            if (!text[1]) { fputs("empty option\015", stderr); return 1; }
            while (*++text) {
                if (*text == '?') { usage(); return 0; }
                if (*text == 'a') options.alternate = 1;
                else if (*text == 'b') options.both = 1;
                else if (*text == 'e') options.every = 1;
                else if (*text == 'x') options.extended = 1;
                else { fprintf(stderr, "unrecognized option '%c'\015", *text); return 1; }
            }
        } else {
            char *end;
            unsigned long id = strtoul(text, &end, 10);
            if (!*text || *end || *text < '0' || *text > '9' || !id || id > UINT32_MAX) {
                fprintf(stderr, "invalid process id \"%s\"\015", text); return 1;
            }
            if (options.pid_count == 16) { fputs("too many process ids\015", stderr); return 1; }
            options.pids[options.pid_count++] = (process_id)id;
        }
    }
    enum { snapshot_capacity = 32 };
    u_int32 table[snapshot_capacity + 1], size = sizeof(table);
    if (_os_get_prtbl(table, &size) || size < 4 || table[0] > snapshot_capacity || table[0] > (size - 4) / 4) {
        fputs("can't get process table\015", stderr); return 1;
    }
    struct q9_process_snapshot *snapshots = table[0] ? malloc(table[0] * sizeof(*snapshots)) : NULL;
    if (table[0] && !snapshots) {
        fputs("cannot allocate process snapshots\015", stderr);
        return 1;
    }
    unsigned int count = 0;
    for (unsigned int i = 1; i <= table[0]; i++) {
        int selected = !options.pid_count;
        for (int j = 0; j < options.pid_count; j++) if (options.pids[j] == table[i]) selected = 1;
        if (!selected) continue;
        size = sizeof(snapshots[count]);
        struct q9_process_snapshot *snapshot = &snapshots[count];
        if (_os_gprdsc(table[i], snapshot, &size) || size != sizeof(*snapshot)) continue;
        if (!options.every && !options.pid_count && snapshot->p_kernel) continue;
        count++;
    }
    if (!options.alternate || options.both) {
        printf("%5s %5s %11s %5s %8s %3s %s %11s %8s %s\015", "Id", "PId", "Grp.Usr", "Prior",
               "MemSiz", "Sig", "S", "CPU Time", "Age", "Module & I/O");
        for (unsigned int i = 0; i < count; i++) procs_regular(&snapshots[i]);
    }
    if (options.alternate || options.both) {
        if (options.both) putchar('\015');
        printf("%5s %5s %5s %8s %8s %-7s %8s %8s %s\015", "Id", "PId", "Aging", "F$calls", "I$calls",
               "Last", "Read", "Written", "Module & I/O");
        for (unsigned int i = 0; i < count; i++) procs_alternate(&snapshots[i]);
    }
    if (options.extended) {
        fputs("\015Extended process accounting:\015", stdout);
        for (unsigned int i = 0; i < count; i++) {
            struct q9_process_snapshot *p = &snapshots[i];
            char preemptions[24];
            if(p->p_preemptions==UINT64_MAX) strcpy(preemptions,"-"); else procs_digits(preemptions,p->p_preemptions,1);
            printf("Id %u User ticks %lu System ticks %lu Preemptions %s\015", p->p_id,
                   (unsigned long)p->p_uticks, (unsigned long)p->p_sticks, preemptions);
        }
    }
    free(snapshots);
    if (!count) { fputs("no readable process descriptors.\015", stderr); return 1; }
    return 0;
}
