/* The platform implements power operations. The kernel checks access. */
#include "q9rt.h"

int32_t q9_main_native(const char *args, uint32_t size)
{
    if (size && (!args || (*args && *args != '\r'))) return Q9_ERR_PARAM;
    int32_t rc = q9_power(Q9_POWER_OPERATION);
    return rc < 0 ? -rc : rc;
}

#ifdef Q9_PARAMBLOCK
int32_t q9_main(void *state, const Q9X_ForkParam *fp)
{
    (void)state;
    if (!fp) return Q9_ERR_PARAM;
    return q9_main_native(fp->params, fp->param_size);
}
#endif
