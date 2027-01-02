/* Command source compatibility with the shared Q9 utility runtime. */
#ifndef Q9_TOOL_ABI_H
#define Q9_TOOL_ABI_H
#if defined(__Q9_X86__) || defined(__Q9_XTENSA__) || defined(__Q9_ARM32__)
#define Q9_TOOL_PARAMBLOCK 1
#else
#define Q9_TOOL_PARAMBLOCK 0
#endif
#if defined(__Q9_NATIVE64__) || Q9_TOOL_PARAMBLOCK
#define Q9_TOOL_RUNTIME 1
#else
#define Q9_TOOL_RUNTIME 0
#endif
#if Q9_TOOL_RUNTIME
/* Character columns on the inherited standard output path. */
unsigned q9_output_columns(void);
#endif
#endif
