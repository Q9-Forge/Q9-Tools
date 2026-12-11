#include "abi.h"
#define Q9_TOOLS_MAX_PARAMS Q9A_MAX_PARAMS
#define Q9_TOOLS_NAME Q9A_TOOL_NAME
#include "../common/start.h"
int q9a_program(const char *parameters, const struct q9a_fork_params *startup)
{
    return q9_tools_main(parameters, startup->param_size);
}
