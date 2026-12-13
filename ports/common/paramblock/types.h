/* The 32-bit ports use unsigned int for the Q9 API even on ILP32
 * compilers that use unsigned long for uint32_t. */
#ifndef Q9_TOOLS_PARAMBLOCK_TYPES_H
#define Q9_TOOLS_PARAMBLOCK_TYPES_H
#include <stdint.h>
#include <stddef.h>
typedef unsigned int u_int32;
typedef unsigned short u_int16;
typedef unsigned char u_int8;
typedef u_int32 error_code;
typedef u_int32 process_id;
_Static_assert(sizeof(u_int32)==4,"32-bit Q9 tool API");
#endif
