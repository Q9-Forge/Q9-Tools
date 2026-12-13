/* Manage the system-wide Q9 path aliases. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <modes.h>
#include "../../include/q9_error.h"

static error_code list_aliases(void)
{
    for (u_int32 capacity=512;capacity<=65536;capacity*=2) {
        char *pairs=malloc(capacity);
        if (!pairs) return 207;
        u_int32 bytes=capacity;
        error_code error=_os_rdalst(pairs,&bytes);
        if (!error && bytes<capacity) {
            for (char *p=pairs;p<pairs+bytes;) {
                char *target=p+strlen(p)+1;
                printf("/%s  %s\015",p,target);
                p=target+strlen(target)+1;
            }
            free(pairs);
            return 0;
        }
        free(pairs);
        if (error) return error;
    }
    return 207;
}

int main(int argc,char **argv)
{
    error_code error;
    if (argc==1) error=list_aliases();
    else if (argc==3 && !strcmp(argv[1],"-d")) error=_os_alias(argv[2],0);
    else if (argc==3 && argv[1][0]!='-') error=_os_alias(argv[1],argv[2]);
    else {
        fputs("Usage: alias | alias <name> <absolute-path> | alias -d <name>\015",stdout);
        return argc==2 && !strcmp(argv[1],"-?") ? 0 : 1;
    }
    if (error) fprintf(stderr,"alias: error " Q9_ERROR_FORMAT "\015",Q9_ERROR_ARGS(error));
    return error ? 1 : 0;
}
