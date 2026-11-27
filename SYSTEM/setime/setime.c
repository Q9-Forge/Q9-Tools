//-------------------------------------------------------------------------------------------------
// File:        setime.c
//
// Description: Set and display the system date and time.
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
#include <time.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){fputs("Usage:   setime [<opt>] [yy mm dd hh mm ss]\015Purpose: set or display the system clock\015     -d    suppress time display after setting\015     -s    update battery-backed real-time clock\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Set the time from yy mm dd hh mm ss with _os_setime (yy < 70 means 20yy),
//              then print it unless -d is given. -s is accepted but has no effect.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){time_t now;struct tm *t;int display=1;int v[6];int n=0;while(--argc>0){++argv;if(!strcmp(*argv,"-?")){usage();return 0;}else if(!strcmp(*argv,"-d"))display=0;else if(!strcmp(*argv,"-s"))continue;else if(**argv=='-'){fprintf(stderr,"unrecognized option '%c'\015",(*argv)[1]);return 1;}else if(n<6)v[n++]=atoi(*argv);else{fputs("too many time arguments\015",stderr);return 1;}}if(n==6){t=(struct tm *)0;now=time((time_t *)0);t=localtime(&now);if(!t)return 1;t->tm_year=v[0]+(v[0]<70?100:0);t->tm_mon=v[1]-1;t->tm_mday=v[2];t->tm_hour=v[3];t->tm_min=v[4];t->tm_sec=v[5];now=mktime(t);if(_os_setime(now)!=0){fputs("can't set system time\015",stderr);return 1;}}else if(n!=0){fputs("six time fields required\015",stderr);return 1;}if(display){now=time((time_t *)0);t=localtime(&now);if(t)printf("%02d/%02d/%02d %02d:%02d:%02d\015",t->tm_year%100,t->tm_mon+1,t->tm_mday,t->tm_hour,t->tm_min,t->tm_sec);}return 0;}
