*--------------------------------------------------------------------------------------------------
* File:        media_defs.d
*
* Description: Names of the Q9-System services, module attributes, access modes and status codes
*              used by the media tools in assembler. The values are binary compatible with the
*              Q9-System; only the names are defined here, so the tools need no other include
*              file and no library at link time.
* Owner:       afoe / ada
* Version:     0.10
*
* This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
*
* Edition History
*---------+-----+--------------------------------------------------------------------------+------
* Date    | Ver.| Description                                                              | By
*---------+-----+--------------------------------------------------------------------------+------
* 26-12-01| 0.10| Initial version                                                          | ada
*---------+-----+--------------------------------------------------------------------------+------

*--------------------------------------------------------------------------------------------------
* Service call: Q9CALL <code> traps into the Q9-System with the service code in the next word.
* On return the carry flag is set on error and d1.w holds the error number.
*--------------------------------------------------------------------------------------------------
Q9CALL macro
 trap #0
 dc.w \1
 endm

* System services (Q$Name in text)
Q9_SVC_EXIT equ $0006 Q$Exit: end the process, d1.w = exit status
Q9_SVC_ICPT equ $0009 Q$Icpt: install the signal intercept handler (a0) with data (a6)
Q9_SVC_SLEEP equ $000A Q$Sleep: sleep d0.l ticks, 0 = until a signal arrives
Q9_SVC_RTE equ $001E Q$RTE: return from the signal intercept handler
Q9_SVC_SRQMEM equ $0028 Q$SRqMem: request d0.l bytes of system memory, a2 = address

* Input/output services
Q9_IO_OPEN equ $0084 Q$Open: open the path (a0) with mode d0.b, d0.w = path number
Q9_IO_READ equ $0089 Q$Read: read d1.l bytes from path d0.w to (a0)
Q9_IO_WRITE equ $008A Q$Write: write d1.l bytes from (a0) to path d0.w
Q9_IO_WRITLN equ $008C Q$WritLn: write one line of at most d1.l bytes from (a0)
Q9_IO_GETSTT equ $008D Q$GetStt: get status d1.w of path d0.w
Q9_IO_SETSTT equ $008E Q$SetStt: set status d1.w of path d0.w
Q9_IO_CLOSE equ $008F Q$Close: close path d0.w

* Module header
Q9_MT_PROGRAM equ 1 module type: program
Q9_ML_OBJECT equ 1 module language: 68k object code
Q9_MA_REENT equ $80 module attribute: re-entrant (shareable)

* Access modes for Q$Open
Q9_AM_READ equ 1 read
Q9_AM_WRITE equ 2 write
Q9_AM_UPDATE equ Q9_AM_READ+Q9_AM_WRITE read and write

* Characters
Q9_CHR_LF equ $0A line feed
Q9_CHR_CR equ $0D carriage return, ends a line on the Q9-System

* Standard paths
Q9_PATH_STDOUT equ 1 standard output
Q9_PATH_STDERR equ 2 standard error output

* Status codes and error numbers of the Q9-System
Q9_SS_SIZE equ $0002 GetStt: size of the file in d2.l
Q9_ERR_EOF equ 211 QErr$EOF: end of file

* Status codes of the sound drivers (Q9-Port SCF: ym2151, vs1053, gf1, lmc1992). The register
* layout of Q9_SS_REGRD/Q9_SS_REGWR depends on the chip; see the header of each tool.
Q9_SS_REGRD equ $0100 GetStt: read one chip register into (d4.l)
Q9_SS_REGWR equ $0101 SetStt: write one chip register
Q9_SS_REGBLK equ $1100 SetStt: write d2.w register entries starting at (d4.l)
Q9_SS_TMRSIG equ $1101 SetStt: send signal d2.w on every chip timer interrupt, 0 = off
Q9_SS_DATBLK equ $1102 SetStt: write d2.w bytes from (d4.l) into the decoder data stream
Q9_SS_DRAMWR equ $1103 SetStt: write d2.w bytes from (d4.l) to sample memory address d3.l
