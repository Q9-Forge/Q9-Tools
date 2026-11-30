/* Native Q9 current-directory query. Changes belong to shell chd/chx builtins. */
#include <stdio.h>
#include "../../include/q9_error.h"
#include <string.h>
#include <modes.h>
int main(int argc,char **argv)
{
    int execution=0;
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"-?")) { fputs("Usage: pwd [-x] (execution directory)\015",stdout);return 0; }
        if(!strcmp(argv[i],"-x")) execution=1;
        else { fprintf(stderr,"pwd: unsupported argument '%s'\015",argv[i]);return 1; }
    }
    struct q9_directory_paths paths;
    error_code error=q9_get_directories(&paths);
    if(error) { fprintf(stderr,"pwd: error " Q9_ERROR_FORMAT "\015",Q9_ERROR_ARGS(error));return 1; }
    printf("%s\015",execution?paths.execution:paths.data);return 0;
}
