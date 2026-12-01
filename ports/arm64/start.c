/* C startup adapter for Q9-Tools main(argc, argv), using the ARM64 module ABI. */
#include <stdio.h>
#include <stddef.h>
#include "abi.h"
extern int main(int, char **);
int q9a_program(const char *parameters, const struct q9a_fork_params *startup)
{
    char text[Q9A_MAX_PARAMS+1]; char *argv[34];
    if (startup->param_size > Q9A_MAX_PARAMS) return 2;
    unsigned int n = 0;
    while (parameters[n] && n < sizeof(text) - 1) { text[n] = parameters[n]; n++; }
    text[n] = 0;
    int argc = 1; argv[0] = Q9A_TOOL_NAME;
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
