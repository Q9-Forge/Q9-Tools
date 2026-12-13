/* Manage libraries made of consecutive ROF members. Output files must be new. */
#include <stdio.h>
#include <string.h>
#include "../../include/q9_rof.h"

static int copy_range(FILE *in, FILE *out, long start, long end)
{
    char buffer[512];
    size_t n;
    if (fseek(in, start, SEEK_SET)) return 1;
    while (start < end) {
        n = end - start > (long)sizeof buffer ? sizeof buffer : (size_t)(end - start);
        if (fread(buffer, 1, n, in) != n || fwrite(buffer, 1, n, out) != n) return 1;
        start += (long)n;
    }
    return 0;
}

/* Copy a validated library; optionally omit a member or extract it alone. */
static int process(const char *path, FILE *out, const char *selected, int mode, int *matches,
                   const char *replacement)
{
    FILE *in = fopen(path, "rb");
    struct q9_rof_header header;
    char name[256];
    long end, start, next;
    int match;
    if (!in) { fprintf(stderr, "qlib: cannot open '%s'\015", path); return 1; }
    if (fseek(in, 0, SEEK_END) || (end = ftell(in)) <= 0 || fseek(in, 0, SEEK_SET)) {
        fclose(in); return 1;
    }
    while ((start = ftell(in)) >= 0 && start < end) {
        if (q9_rof_member(in, end, &header, name, sizeof name)) { fclose(in); return 1; }
        next = ftell(in);
        match = selected && strcmp(name, selected) == 0;
        if (match) *matches = *matches + 1;
        if (!out) printf("%s  series %u  %ld bytes\015", name, header.series, next - start);
        else if (match && replacement && process(replacement, out, 0, 0, matches, 0)) {
            fclose(in); return 1;
        }
        else if ((mode == 0 || (mode == 1 && !match) || (mode == 2 && match)) &&
                 copy_range(in, out, start, next)) { fclose(in); return 1; }
        if (fseek(in, next, SEEK_SET)) { fclose(in); return 1; }
    }
    if (start != end) { fclose(in); return 1; }
    return fclose(in) != 0;
}

int main(int argc, char **argv)
{
    FILE *out, *exists;
    const char *operation, *output, *selected = 0;
    int error = 0, matches = 0, i;
    if (argc == 2 && strcmp(argv[1], "-?") == 0) {       /* help: standard output, status 0 */
        fputs("Usage: qlib list library | create output inputs... | add library input output\015"
              "       qlib extract|remove library member output | replace library member input output\015", stdout);
        return 0;
    }
    if (argc < 3) goto usage;
    operation = argv[1];
    if (strcmp(operation, "list") == 0 && argc == 3)
        return process(argv[2], 0, 0, 0, &matches, 0);
    if (strcmp(operation, "create") == 0 && argc >= 4) output = argv[2];
    else if ((strcmp(operation, "extract") == 0 || strcmp(operation, "remove") == 0) && argc == 5) {
        selected = argv[3]; output = argv[4];
    } else if (strcmp(operation, "add") == 0 && argc == 5) output = argv[4];
    else if (strcmp(operation, "replace") == 0 && argc == 6) { selected = argv[3]; output = argv[5]; }
    else goto usage;
    exists = fopen(output, "rb");
    if (exists) { fclose(exists); fprintf(stderr, "qlib: output exists: %s\015", output); return 1; }
    out = fopen(output, "wb");
    if (!out) { fprintf(stderr, "qlib: cannot create '%s'\015", output); return 1; }
    if (strcmp(operation, "create") == 0) {
        for (i = 3; i < argc && !error; ++i) error = process(argv[i], out, 0, 0, &matches, 0);
    } else {
        error = process(argv[2], out, selected,
                        strcmp(operation, "extract") == 0 ? 2 : selected ? 1 : 0, &matches,
                        strcmp(operation, "replace") == 0 ? argv[4] : 0);
        if (selected && matches != 1) error = 1;
        if (!error && strcmp(operation, "add") == 0) error = process(argv[3], out, 0, 0, &matches, 0);
    }
    if (fclose(out)) error = 1;
    if (error) {
        remove(output);
        fputs("qlib: invalid input, member selection or write error\015", stderr);
    }
    return error;
usage:
    fputs("Usage: qlib list library | create output inputs... | add library input output\015"
          "       qlib extract|remove library member output | replace library member input output\015", stderr);
    return 1;
}
