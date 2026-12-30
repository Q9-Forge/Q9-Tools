//-------------------------------------------------------------------------------------------------
// File:        hostname_native.c
//
// Description: Show or set the name of this computer, kept in /dd/ETC/hostname, on the 64-bit
//              systems.
// Owner:       afoe / cla
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-30| 0.10| Initial version                                                          | cla
// 26-12-31| 0.11| File moved to /dd/ETC                                                    | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <modes.h>

#define DIRECTORY   "/dd/ETC"
#define NAME_FILE   DIRECTORY "/hostname"
#define FORMER_FILE "/dd/SYS/hostname"  // read when the file above is missing
#define PERMISSIONS 0x557           // only the owner may add files, everybody may read
#define NAME_MAX    63              // longest label of a host name
#define DEFAULT     "q9"            // name of a computer without the file

extern int makdir(const char *, int, int, int);

//-------------------------------------------------------------------------------------------------
// Function:    valid
// Description: Check for letters, digits and inner hyphens.
// Parameter:   const char *name                        host name
// Return:      int                                     1 if valid
//-------------------------------------------------------------------------------------------------
static int valid(const char *name)
{
    size_t size = strlen(name);
    size_t i;

    if (size == 0 || size > NAME_MAX || name[0] == '-' || name[size - 1] == '-') return 0;
    for (i = 0; i < size; ++i)
        if (!((name[i] >= 'a' && name[i] <= 'z') || (name[i] >= 'A' && name[i] <= 'Z') ||
              (name[i] >= '0' && name[i] <= '9') || name[i] == '-')) return 0;
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Print the name, or store a new one.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    char name[NAME_MAX + 3];
    FILE *file;

    if (argc == 2 && !strcmp(argv[1], "-?")) {
        fputs("Usage:   hostname [<name>]\015Purpose: show or set the name of this computer\015", stdout);
        return 0;
    }
    if (argc > 2) { fputs("extra arguments not allowed\015", stderr); return 1; }
    if (argc == 2) {
        if (!valid(argv[1])) { fputs("hostname: letters, digits and inner hyphens only\015", stderr); return 1; }
        makdir(DIRECTORY, FAM_WRITE, PERMISSIONS, 0);   // may exist, fopen reports the rest
        file = fopen(NAME_FILE, "w");
        if (file == NULL) { fputs("hostname: can't write " NAME_FILE "\015", stderr); return 1; }
        fprintf(file, "%s\015", argv[1]);
        if (fclose(file) == 0) return 0;
        fputs("hostname: can't write " NAME_FILE "\015", stderr);
        return 1;
    }
    file = fopen(NAME_FILE, "r");
    if (file == NULL) file = fopen(FORMER_FILE, "r");
    if (file == NULL || fgets(name, sizeof name, file) == NULL) strcpy(name, DEFAULT);
    if (file != NULL) fclose(file);
    for (argc = 0; name[argc] && name[argc] != '\r' && name[argc] != '\n'; ++argc) { }
    name[argc] = 0;
    printf("%s\015", valid(name) ? name : DEFAULT);
    return 0;
}
