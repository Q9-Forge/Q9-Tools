#include "q9rt_x86.h"
#define Q9_TOOLS_MAX_PARAMS 1024U
#define Q9_TOOLS_NAME Q9X_TOOL_NAME
#include "../common/start.h"
int32_t q9_main(void *state,const Q9X_ForkParam *startup)
{ (void)state; return q9_tools_main(startup->params,startup->param_size); }
