#ifndef Q9_TOOLS_SG_CODES_H
#define Q9_TOOLS_SG_CODES_H
#include <types.h>
#include <scf.h>
/* Native Q9 status code; do not infer Microware binary compatibility. */
#define SS_PATHOPT 0U
#include "q9io_abi.h"
#define Q9_HAS_VOLUME_SPACE 1
int q9_report_error(u_int32 path, u_int32 error);
error_code q9_gs_space_step(u_int32, struct q9_volume_space *);
error_code q9_gs_space_cached(u_int32, struct q9_volume_space *);
error_code q9_gs_space(u_int32, struct q9_volume_space *);
#define SS_Size 2U
#define SS_Attr 0x1cU
#define SS_FD 0x0fU
error_code _os_gs_fd(u_int32, unsigned char *);
#define SS_FDInf 0x20U
error_code _os_gs_fdinf(u_int32, u_int32, unsigned char *);
error_code _os_gs_popt(u_int32, scf_path_opts *);
error_code _os_ss_popt(u_int32, const scf_path_opts *);
#define Q9_HAS_PATH_REPORT 1
/* The low two bits encode read/write. Directory and execution paths can
 * have neither bit set. */
static inline const char *q9_path_mode(unsigned mode)
{
    if ((mode & 3U) == 3U) return "rw";
    if (mode & 2U) return "-w";
    if (mode & 1U) return "r-";
    return mode & 4U ? "-x" : "--";
}
struct q9a_path_info;
int q9_path_report(u_int32, struct q9a_path_info *, u_int32, u_int32);
error_code _os_gs_size(u_int32, u_int32 *);
error_code _os_gs_dsize(u_int32, u_int32 *);
#endif
