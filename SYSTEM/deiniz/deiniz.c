//-------------------------------------------------------------------------------------------------
// File:        deiniz.c
//
// Description: Detach devices given on the command line or read from a file.
// Owner:       afoe / cla
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See
// https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-04| 0.10| Initial version | cla 26-11-25| 0.11| File and function
// headers, comments in English                           | cla 26-11-26| 0.12|
// Reword usage and diagnostic messages                                     |
// gud
//---------+-----+--------------------------------------------------------------------------+------

#include <modes.h>
#include <stdio.h>
#include <string.h>
extern void *attach(const char *, int);
extern int detach(void *);

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void) {
  fputs(
      "Usage:   deiniz [<opts>] {<devname>}\015Purpose: detach attached system "
      "devices\015     -z[=]file  read device names from file or stdin\015",
      stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    one
// Description: Attach the device to get its device table entry, then detach it.
// Parameter:   const char *name                        device name
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int one(const char *name) {
  void *d = attach(name,
#ifdef FAM_ATTACH_LOOKUP
                   FAM_ATTACH_LOOKUP
#else
                   0
#endif
  );
  if (!d) {
    fprintf(stderr, "can't access '%s'\015", name);
    return 1;
  }
  if (detach(d) != 0) {
    fprintf(stderr, "can't detach '%s'\015", name);
    return 1;
  }
  return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Detach all named devices; -z reads names from stdin, -z=file
// from a file. Parameter:   int argc                                number of
// command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 if all devices were
// detached, 1 otherwise
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv) {
  FILE *l = NULL;
  int n = 0, s = 0;
  while (--argc > 0) {
    ++argv;
    if (!strcmp(*argv, "-?")) {
      usage();
      return 0;
    } else if (!strcmp(*argv, "-z"))
      l = stdin;
    else if (!strncmp(*argv, "-z=", 3))
      l = fopen(*argv + 3, "r");
    else if (**argv == '-') {
      fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
      return 1;
    } else {
      ++n;
      if (one(*argv))
        s = 1;
    }
  }
  if (l) {
    char b[128];
    while (fgets(b, sizeof b, l)) {
      char *e = b + strlen(b);
      while (e > b && (e[-1] == '\015' || e[-1] == '\012'))
        --e;
      *e = 0;
      if (*b) {
        ++n;
        if (one(b))
          s = 1;
      }
    }
    if (l != stdin)
      fclose(l);
  }
  if (!n) {
    fputs("missing device names or -z list\015", stderr);
    return 1;
  }
  return s;
}
