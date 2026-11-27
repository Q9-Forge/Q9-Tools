//-------------------------------------------------------------------------------------------------
// File:        qid_formats.c
//
// Description: Host test of qid module and ROF header decoding with in-memory fixtures.
// Owner:       afoe / cla
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-11-18| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
//---------+-----+--------------------------------------------------------------------------+------

// Include the qid tool itself (QID_SOURCE is set by check_qid_formats.py) with its main
// renamed; the Q9 system calls it uses are replaced by the stand-ins below.
#define main qid_command_main
#include QID_SOURCE
#undef main
static unsigned char image[256];
static unsigned int cursor;

//-------------------------------------------------------------------------------------------------
// Function:    _os_seek
// Description: Stand-in: set the read position in the fixture image.
// Parameter:   path_id fd                              unused
//              u_int32 pos                             new position
// Return:      error_code                              always 0
//-------------------------------------------------------------------------------------------------
error_code _os_seek(path_id fd,u_int32 pos) { (void)fd;cursor=pos;return 0; }

//-------------------------------------------------------------------------------------------------
// Function:    _os_read
// Description: Stand-in: read from the fixture image.
// Parameter:   path_id fd                              unused
//              void *buf                               receives the data
//              u_int32 *count                          number of bytes
// Return:      error_code                              0, or 211 (E$EOF) past the end
//-------------------------------------------------------------------------------------------------
error_code _os_read(path_id fd,void *buf,u_int32 *count) { (void)fd;if(cursor+*count>sizeof image)return 211;memcpy(buf,image+cursor,*count);cursor+=*count;return 0; }

//-------------------------------------------------------------------------------------------------
// Function:    _qid_cpymem
// Description: Stand-in for the memory copy of qid: plain memcpy.
// Parameter:   u_int32 pid                             unused
//              u_int32 count                           number of bytes
//              void *src                               source
//              void *dst                               destination
// Return:      error_code                              always 0
//-------------------------------------------------------------------------------------------------
error_code _qid_cpymem(u_int32 pid,u_int32 count,void *src,void *dst) { (void)pid;memcpy(dst,src,count);return 0; }

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Decode a big-endian (68k) and a little-endian (x86) module header and one
//              ROF header.
// Parameter:   void                                    no parameter
// Return:      int                                     0 on success, otherwise the failed check
//-------------------------------------------------------------------------------------------------
int main(void) {
 qid_src src; struct options opt; int little;
 memset(&opt,0,sizeof opt);memset(&src,0,sizeof src);
 for(little=0;little<2;++little) {
  memset(image,0,sizeof image);q9_mput16(image,0x4afc,little);q9_mput32(image+4,256,little);
  q9_mput32(image+12,160,little);q9_mput16(image+18,0x101,little);q9_mput16(image+22,7,little);
  q9_mput32(image+(little?36:48),0x12345678,little);q9_mput32(image+(little?44:56),0x23456789,little);
  strcpy((char *)image+160,little?"fixture-x86":"fixture-68k");
  if(identify_module(&src,"fixture","fixture",&opt))return 1;
 }
 memset(image,0,sizeof image);image[0]=0xde;image[1]=0xad;image[2]=0xfa;image[3]=0xce;
 q9_mput16(image+4,0x101,0);q9_mput16(image+10,999,0);q9_mput32(image+28,0x3456789a,0);strcpy((char *)image+56,"fixture-rof");
 return identify_rof(&src,"fixture","fixture",&opt);
}
