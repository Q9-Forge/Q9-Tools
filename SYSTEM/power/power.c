/* The platform implements power operations. The kernel checks access. */
#include "q9help.h"
#include "q9rt.h"

int32_t q9_main_native(const char *args, uint32_t size)
{
    if (q9_help_requested(args, size)) {
#if Q9_POWER_OPERATION == 0
        q9_putln(1, "Usage: halt\rPurpose: Halt the system.");
#elif Q9_POWER_OPERATION == 1
        q9_putln(1, "Usage: reboot\rPurpose: Restart the system.");
#elif Q9_POWER_OPERATION == 2
        q9_putln(1, "Usage: update\rPurpose: Enter the update receiver.");
#elif Q9_POWER_OPERATION == 3
        q9_putln(1, "Usage: usbstat\rPurpose: Show USB controller status.");
#elif Q9_POWER_OPERATION == 4
        q9_putln(1, "Usage: sdinfo\rPurpose: Show SD controller status.");
#endif
        return 0;
    }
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
