//-------------------------------------------------------------------------------------------------
// File:        pr.c
//
// Description: Print files page by page, each page started by a page number and title.
// Owner:       afoe / cla
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-04| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword usage and diagnostic messages                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Command line options: title = 1 prints no title (-t), formfeed = 1 uses no form feed (-f),
// page_lines = lines per page (-p=, 0 = no paging), heading = title text (-u=) or NULL.
struct options { int title; int formfeed; int page_lines; const char *heading; };

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    pr [<opts>] {<path> [<opts>]}\015", stdout);
    fputs("Purpose:  paginate and print text files with page headers\015", stdout);
    fputs("     -t        omit page header lines\015     -f        omit form feed characters between pages\015", stdout);
    fputs("     -p=num    number of lines per page\015     -u=title   custom page header title\015", stdout);
    fputs("     -z[=path] read file names from stdin or path\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_file
// Description: Print one file; after page_lines lines a form feed (unless -f) and a new
//              page title (unless -t) follow.
// Parameter:   const char *path                        name of the file
//              const struct options *options           command line options
// Return:      int                                     0 on success, 1 if it cannot be opened
//-------------------------------------------------------------------------------------------------
static int print_file(const char *path, const struct options *options)
{
    FILE *input;
    char line[512];
    long line_number = 0;
    int page_line = 0;
    int page = 1;
    input = fopen(path, "r");
    if (input == NULL) { fprintf(stderr, "unable to open '%s'\015", path); return 1; }
    if (!options->title) { printf("Page %d\015", page); if (options->heading) printf("%s\015", options->heading); }
    while (fgets(line, sizeof line, input) != NULL) {
        ++line_number;
        if (options->page_lines > 0 && page_line >= options->page_lines) {
            if (!options->formfeed) putchar('\f');
            ++page; page_line = 0;
            if (!options->title) { printf("Page %d\015", page); if (options->heading) printf("%s\015", options->heading); }
        }
        fputs(line, stdout);
        ++page_line;
    }
    fclose(input);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and print the given files.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
    FILE *list = NULL;
    int names = 0, status = 0;
    options.title = 0; options.formfeed = 0; options.page_lines = 66; options.heading = NULL;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv,"-?")==0) { usage(); return 0; }
        else if (strcmp(*argv,"-t")==0) options.title=1;
        else if (strcmp(*argv,"-f")==0) options.formfeed=1;
        else if (strncmp(*argv,"-p=",3)==0) options.page_lines=atoi(*argv+3);
        else if (strncmp(*argv,"-u=",3)==0) options.heading=*argv+3;
        else if (strcmp(*argv,"-z")==0) list=stdin;
        else if (strncmp(*argv,"-z=",3)==0) list=fopen(*argv+3,"r");
        else if (**argv=='-') { fprintf(stderr,"unrecognized option '%c'\015",(*argv)[1]); return 1; }
        else { ++names; if(print_file(*argv,&options)!=0) status=1; }
    }
    if (list!=NULL) { char line[256]; while(fgets(line,sizeof line,list)!=NULL){char *e=line+strlen(line);while(e>line&&(e[-1]=='\015'||e[-1]=='\012'))--e;*e=0;if(*line!=0){++names;if(print_file(line,&options)!=0)status=1;}} if(list!=stdin)fclose(list); }
    if(names==0){fputs("missing file names or -z list\015",stderr);return 1;}
    return status;
}
