#ifndef Q9_COMMON_PROCESS_H
#define Q9_COMMON_PROCESS_H
#include <types.h>
#include <stdint.h>
struct q9_process_snapshot {
    process_id p_id, p_pid;
    u_int32 p_state, p_status;
    uint64_t p_datasz, p_pmodul, p_fcalls, p_icalls, p_uticks, p_sticks, p_preemptions, p_age_ticks, p_last, p_rbytes, p_wbytes;
    char p_name[32];
    u_int32 p_owner;
    u_int16 p_prior, p_age;
    u_int32 p_kernel; /* kernel context or worker */
};
error_code _os_get_prtbl(void *, u_int32 *);
error_code _os_gprdsc(process_id, struct q9_process_snapshot *, u_int32 *);
#endif
