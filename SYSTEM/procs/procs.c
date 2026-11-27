//-------------------------------------------------------------------------------------------------
// File:        procs.c
//
// Description: Display the process table: IDs, owner, priority, state and module of each process.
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
#include <process.h>

struct options {
    int alternate;
    int every;
    int both;
    int pid_count;
    process_id pids[16];
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the command syntax and options.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   procs [<opts>] [<pids>]\015", stdout);
    fputs("Purpose: list active processes and their state\015", stdout);
    fputs("     -a    show system call and I/O counters\015", stdout);
    fputs("     -e    include all active processes\015", stdout);
    fputs("     -b    show standard fields together with counters\015", stdout);
}

#ifdef __Q9_X86__

//-------------------------------------------------------------------------------------------------
// Function:    print_process
// Description: Print one Q9/x86 process descriptor, with alternate data for -a/-b.
// Parameter:   struct q9_x86_process *process          copy of the process descriptor
//              struct options *options                 command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_process(struct q9_x86_process *process, struct options *options)
{
    printf("%5lu %5lu %04lx.%04lx %5u %8lu %08lx $%08lx\015",
        (unsigned long)process->p_id,(unsigned long)process->p_pid,
        (unsigned long)(process->p_owner>>16),(unsigned long)(process->p_owner&65535U),
        process->p_prior,(unsigned long)process->p_datasz,(unsigned long)process->p_state,
        (unsigned long)process->p_pmodul);
    if (options->alternate || options->both)
        printf("       Age %u  F$calls %lu  I$calls %lu  User ticks %lu  System ticks %lu\015",
            process->p_age,(unsigned long)process->p_fcalls,(unsigned long)process->p_icalls,
            (unsigned long)process->p_uticks,(unsigned long)process->p_sticks);
}
#else

//-------------------------------------------------------------------------------------------------
// Function:    print_process
// Description: Print one Q9/68k process descriptor, with alternate data for -a/-b.
// Parameter:   Pr_desc process                         copy of the process descriptor
//              struct options *options                 command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_process(Pr_desc process, struct options *options)
{
    if (process == NULL || process->_id == 0)
        return;
    printf("%3u %3u %3u %5u %5u %04x %3u %3u $%08lx\015",
           process->_id, process->_pid, process->_group, process->_user,
           process->_prior, process->_state, process->_pagcnt,
           process->_age, (unsigned long)process->_pmodul);
    if (options->alternate || options->both)
        printf("       Aging %5u  F$calls %8u  I$calls %8u  Read %8u Written %8u\015",
               process->_age, process->_fcalls, process->_icalls,
               process->_rbytes, process->_wbytes);
}

#endif

//-------------------------------------------------------------------------------------------------
// Function:    selected_pid
// Description: Check whether a process ID was selected on the command line.
// Parameter:   struct options *options                 command line options
//              process_id pid                          process ID
// Return:      int                                     1 if selected or no IDs given, else 0
//-------------------------------------------------------------------------------------------------
static int selected_pid(struct options *options, process_id pid)
{
    int index;

    if (options->pid_count == 0)
        return 1;
    for (index = 0; index < options->pid_count; ++index)
        if (options->pids[index] == pid)
            return 1;
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options, read the process table and print the selected processes.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
#ifdef __Q9_X86__
    struct q9_x86_process process;
    unsigned int limit;
    unsigned char table_copy[4096];
#else
    pr_desc process;
    unsigned char table_copy[1024];
#endif
    u_int32 table_size;
    error_code error;
    process_id pid;
    unsigned int index;
    unsigned int shown;

    options.alternate = 0;
    options.every = 0;
    options.both = 0;
    options.pid_count = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        } else if (strcmp(*argv, "-a") == 0) {
            options.alternate = 1;
        } else if (strcmp(*argv, "-e") == 0) {
            options.every = 1;
        } else if (strcmp(*argv, "-b") == 0) {
            options.both = 1;
        } else if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        } else {
            if (options.pid_count >= 16) {
                fputs("too many process ids\015", stderr);
                return 1;
            }
            index = (unsigned int)atoi(*argv);
            if (index == 0 || index > 255) {
                fprintf(stderr, "invalid process id \"%s\"\015", *argv);
                return 1;
            }
            options.pids[options.pid_count++] = (process_id)index;
        }
    }

    /* F$GPrDBT copies the process descriptor base table into user memory.
       Its entries are kernel pointers, so they are intentionally not
       followed here.  F$GPrDsc is then used to copy each descriptor. */
    table_size = sizeof table_copy;
    error = _os_get_prtbl(table_copy, &table_size);
    if (error != 0) {
        fprintf(stderr, "can't get process DBT (error %u).\015",
                (unsigned int)error);
        return 1;
    }
#ifdef __Q9_X86__
    fputs("  PID  PPID Group.User Prior MemBytes State Module\015",stdout);
#else
    fputs(" PID  PPID Grp.Usr Prior  MemSiz Sig S Module\015", stdout);
#endif
    fputs("---- ---- ------- ----- ------ --- - ------------\015", stdout);
    shown = 0;
#ifdef __Q9_X86__
    if (table_size < 4) return 1;
    limit=*(u_int32 *)table_copy;
    if (limit > (table_size-4)/4) { fputs("process table exceeds buffer capacity\015",stderr); return 1; }
    for (index = 1; index <= limit; ++index) {
#else
    for (index = 1; index < 256; ++index) {
#endif
        pid = (process_id)index;
        table_size = sizeof process;
        error = _os_gprdsc(pid, &process, &table_size);
        if (error != 0 || table_size < 16 ||
#ifdef __Q9_X86__
            process.p_id == 0 ||
#else
            process._id == 0 ||
#endif
            !selected_pid(&options, pid))
            continue;
        print_process(&process, &options);
        ++shown;
    }
    if (shown == 0)
        fputs("no readable process descriptors.\015", stderr);
    return 0;
}
