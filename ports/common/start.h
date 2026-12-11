/* Shared argv parsing; the port defines its parameter limit and program name. */
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
extern int main(int,char **);
static int q9_tools_main(const char *parameters,uint32_t param_size)
{
    char text[Q9_TOOLS_MAX_PARAMS+1]; char *argv[34];
    if (param_size > Q9_TOOLS_MAX_PARAMS) return 2;
    unsigned int n = 0;
    while (n < param_size && n < sizeof(text) - 1 && parameters[n]) { text[n] = parameters[n]; n++; }
    text[n] = 0;
    int argc = 1; argv[0] = Q9_TOOLS_NAME;
    char *in = text, *out = text;
    while (*in) {
        while (*in == ' ' || *in == '\t') in++;
        if (!*in) break;
        if (argc == 33) { fputs("Too many arguments\015", stderr); return 2; }
        argv[argc++] = out;
        int quote = 0;
        while (*in && (quote || (*in != ' ' && *in != '\t'))) {
            int c = (unsigned char)*in++;
            if (!quote && (c == '\'' || c == '"')) quote = c;
            else if (quote && c == quote) quote = 0;
            else if (c == '\\' && *in) *out++ = *in++;
            else *out++ = (char)c;
        }
        if (quote) { fputs("Unterminated quote\015", stderr); return 2; }
        /* Advance over separators before the output terminator overwrites one. */
        while (*in == ' ' || *in == '\t') in++;
        *out++ = 0;
    }
    argv[argc] = NULL;
    return main(argc, argv);
}
