#ifndef Q9_MEMORY_MAP_H
#define Q9_MEMORY_MAP_H
/* The parameter-block and legacy assembler wrappers return 32-bit pairs. */
#ifdef __Q9_NATIVE64__
typedef uint64_t q9_map_word;
#else
typedef u_int32 q9_map_word;
#endif
struct q9_gblkmp_info {
    u_int32 minimum_block, fragments;
    q9_map_word total_ram, total_free;
};
#endif
