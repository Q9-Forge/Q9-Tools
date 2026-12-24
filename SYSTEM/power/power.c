/* The platform implements power operations. The kernel checks access. */
#include "q9help.h"
#include "q9rt.h"
#if Q9_POWER_OPERATION == 4
#include "q9io_abi.h"
extern int q9_is_system_user(void);

static int32_t block_report(void)
{
    if (!q9_is_system_user()) return Q9_ERR_PERMIT;
    int fd = q9_open("/dd", Q9_READ | Q9_DIR);
    if (fd < 0) return -fd;
    struct q9_block_report report;
    int rc = q9_getstat(fd, Q9A_SS_BLOCK_REPORT, &report);
    q9_close(fd);
    if (rc < 0) return -rc;
    if (report.length > sizeof report.text) return 225;
    for (unsigned pos = 0; pos < report.length;) {
        int n = q9_write(1, report.text + pos, report.length - pos);
        if (n <= 0) return n < 0 ? -n : 245;
        pos += n;
    }
    return report.status < 0 ? -report.status : 0;
}
#endif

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
#if Q9_POWER_OPERATION == 4
    return block_report();
#else
    int32_t rc = q9_power(Q9_POWER_OPERATION);
    return rc < 0 ? -rc : rc;
#endif
}

#ifdef Q9_PARAMBLOCK
int32_t q9_main(void *state, const Q9X_ForkParam *fp)
{
    (void)state;
    if (!fp) return Q9_ERR_PARAM;
    return q9_main_native(fp->params, fp->param_size);
}
#endif
