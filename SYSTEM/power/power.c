/* The target chooses the supported Q9A_POWER operations at build time. */
#include <programs/user.h>

int q9a_program(const char *args, const struct q9a_fork_params *startup)
{
    (void)args;
    (void)startup;
    return call(Q9A_POWER, Q9_POWER_OPERATION, 0).value ? 1 : 0;
}
