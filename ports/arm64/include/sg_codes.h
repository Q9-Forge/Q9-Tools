#ifndef Q9_ARM64_SG_CODES_H
#define Q9_ARM64_SG_CODES_H
#include <types.h>
#include <scf.h>
/* Native Q9 status code; do not infer Microware binary compatibility. */
#define SS_PATHOPT 0U
#define SS_Size 2U
#define SS_Attr 0x1cU
#define SS_FD 0x0fU
error_code _os_gs_fd(u_int32, unsigned char *);
#define SS_FDInf 0x20U
error_code _os_gs_fdinf(u_int32, u_int32, unsigned char *);
error_code _os_gs_popt(u_int32, scf_path_opts *);
error_code _os_ss_popt(u_int32, const scf_path_opts *);
#endif
