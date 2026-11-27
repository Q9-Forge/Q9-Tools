//-------------------------------------------------------------------------------------------------
// File:        chown.c
//
// Description: Change the owner (group.user) of files.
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
#include <string.h>
#include <modes.h>
extern int chown(const char *,int);

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   chown [<opts>] <grp>.<usr> {<path>}\015",stdout);
    fputs("Purpose: set file owner (group.user)\015     -s        suppress output\015     -z[=]file read path names from file or stdin\015",stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    parse_owner
// Description: Parse a group.user owner and pack it into one owner word for chown.
// Parameter:   const char *text                        owner as group.user, decimal
//              int *owner                              receives the packed owner
// Return:      int                                     1 if valid, 0 otherwise
//-------------------------------------------------------------------------------------------------
static int parse_owner(const char *text,int *owner)
{
    unsigned int group=0,user=0,limit;
    int digits=0,digit;
    /* Q9/x86: 16 bit group and user (group in the upper half of 32 bits);
       Q9/68k: 8 bit each (group in the upper byte of 16 bits). */
#ifdef __Q9_X86__
    limit=65535;
#else
    limit=255;
#endif
    while (*text>='0' && *text<='9') {
        digit=*text-'0';
        if (group>(limit-digit)/10) return 0;
        group=group*10+digit;++text;++digits;
    }
    if (!digits || *text!='.') return 0;
    ++text;digits=0;
    while (*text>='0' && *text<='9') {
        digit=*text-'0';
        if (user>(limit-digit)/10) return 0;
        user=user*10+digit;++text;++digits;
    }
    if (!digits || *text) return 0;
#ifdef __Q9_X86__
    *owner=(group<<16)|user;
#else
    *owner=(group<<8)|user;
#endif
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    one
// Description: Change the owner of one file and print its name unless silent.
// Parameter:   const char *name                        name of the file
//              int owner                               packed owner from parse_owner
//              int silent                              1: no output
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int one(const char *name,int owner,int silent)
{
    if (chown(name,owner)!=0) {
        if (!silent) fprintf(stderr,"can't change owner of '%s'\015",name);
        return 1;
    }
    if (!silent) printf("%s\015",name);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and change the owner of the given files; the first
//              non-option argument is the new owner.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv)
{
    FILE *list=NULL;
    int owner=0,have_owner=0,silent=0,status=0,names=0;
    char line[256];char *end;
    while (--argc>0) {
        ++argv;
        if (!strcmp(*argv,"-?")) { usage();return 0; }
        else if (!strcmp(*argv,"-s")) silent=1;
        else if (!strcmp(*argv,"-z")) list=stdin;
        else if (!strncmp(*argv,"-z=",3)) {
            if (list && list!=stdin) fclose(list);
            list=fopen(*argv+3,"r");
            if (!list) { fprintf(stderr,"unable to open '%s'\015",*argv+3);return 1; }
        } else if (**argv=='-') {
            fprintf(stderr,"unrecognized option '%c'\015",(*argv)[1]);return 1;
        } else if (!have_owner) {
            if (!parse_owner(*argv,&owner)) {
                fputs("invalid group.user owner\015",stderr);return 1;
            }
            have_owner=1;
        } else { ++names;if (one(*argv,owner,silent)) status=1; }
    }
    if (!have_owner) { fputs("missing group.user owner argument\015",stderr);return 1; }
    if (list) {
        while (fgets(line,sizeof line,list)) {
            end=line+strlen(line);
            while (end>line && (end[-1]=='\015' || end[-1]=='\012')) --end;
            *end=0;
            if (*line) { ++names;if (one(line,owner,silent)) status=1; }
        }
        if (ferror(list)) status=1;
        if (list!=stdin) fclose(list);
    }
    if (!names) { fputs("you must specify files\015",stderr);return 1; }
    return status;
}
