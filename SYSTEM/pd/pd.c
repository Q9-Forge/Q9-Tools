//-------------------------------------------------------------------------------------------------
// File:        pd.c
//
// Description: Print the device names of the current paths.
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
#include "../../include/q9_error.h"
#include <string.h>
#include <sg_codes.h>
extern int _gs_devn(int, char *);

#ifdef Q9_HAS_PATH_REPORT
#include <modes.h>
#include "abi.h"

static int detail(unsigned number)
{
    struct q9a_path_info p;
    unsigned after = 0;
    for (;;) {
        int rc = q9_path_report(number, &p, Q9A_PATH_DETAIL, after);
        if (rc < 0) {
            Q9_REPORTF(-rc, "pd: system path %u unavailable - ", number);
            return 1;
        }
        if (!rc) return 0;
        if (!after) {
            printf("System path %u  Device %s  Mode %s  Refs %u\015", (unsigned)p.system,
                   p.device, q9_path_mode(p.mode), (unsigned)p.references);
            if (p.scf) {
                printf("SCF  Echo %u  Auto-LF %u  Case %u  Backspace %u  Delete %u\015",
                       p.echo, p.auto_lf, p.uppercase, p.backspace, p.delete_line);
                printf("     Page %u  Column %u  EOR $%02X  EOF $%02X\015",
                       p.page, (unsigned)p.column, p.eor, p.eof);
            }
            fputs("  PID  Program           Local paths\015", stdout);
        }
        if (!p.pid) return 0;
        printf("%5u  %-16s ", (unsigned)p.pid, p.program[0] ? p.program : "-");
        for (unsigned i=0; i<32; ++i)
            if (p.locals & (UINT32_C(1)<<i)) printf(" %u", i);
        if (p.data_dir) fputs(" data", stdout);
        if (p.exec_dir) fputs(" exec", stdout);
        fputs("\015", stdout);
        after = p.pid;
    }
}

int main(int argc, char **argv)
{
    const char *arg = argc == 2 ? argv[1] : "-d";
    if (argc > 2) goto invalid;
    if (!strcmp(arg, "-?")) {
        fputs("Usage: pd [<system path number> | -d | -x | -a]\015", stdout);
        fputs("Use paths to find a decimal system path number.\015", stdout);
        fputs("-d data directory (default), -x execution directory, -a both\015", stdout);
        return 0;
    }
    if (*arg >= '0' && *arg <= '9') {
        unsigned n = 0;
        while (*arg) {
            if (*arg < '0' || *arg > '9' || n > (UINT32_MAX-(*arg-'0'))/10) goto invalid;
            n = n*10 + (*arg++ - '0');
        }
        if (!n) goto invalid;
        return detail(n);
    }
    int data = !strcmp(arg, "-d") || !strcmp(arg, "-a");
    int exec = !strcmp(arg, "-x") || !strcmp(arg, "-a");
    if (data || exec) {
        struct q9_directory_paths dirs;
        if (q9_get_directories(&dirs)) {
            fputs("pd: can't get current directories\015", stderr);
            return 1;
        }
        if (data) printf("Data: %s\015", dirs.data);
        if (exec) printf("Execution: %s\015", dirs.execution);
        return 0;
    }
invalid:
    fputs("Usage: pd [<system path number> | -d | -x | -a]\015", stderr);
    return 1;
}
#else
//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){fputs("Usage:    pd [<opt>]\015Purpose:  show device names of active paths\015     -a        show all active directory paths\015     -x        show the execution directory path\015     -d        show the current data directory path\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: -x prints the device of path 2; otherwise the devices of paths 0 to 3
//              are listed (read with _gs_devn).
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){int all=0,exec=0,data=1,i;char name[128];while(--argc>0){++argv;if(!strcmp(*argv,"-?")){usage();return 0;}else if(!strcmp(*argv,"-a"))all=1;else if(!strcmp(*argv,"-x"))exec=1;else if(!strcmp(*argv,"-d"))data=1;else if(**argv=='-'){fprintf(stderr,"unrecognized option '%c'\015",(*argv)[1]);return 1;}else{fputs("unknown parameter\015",stderr);return 1;}}if(exec){if(_gs_devn(2,name)==0)printf("Execution: %s\015",name);else fputs("can't get execution path\015",stderr);return 0;}if(all||data){for(i=0;i<4;++i)if(_gs_devn(i,name)==0)printf("Path %d: %s\015",i,name);}return 0;}

#endif
