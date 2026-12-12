#ifndef Q9_ARM64_MODULE_H
#define Q9_ARM64_MODULE_H
#include <types.h>
struct q9a_device_info;
int q9_device_next(u_int32, struct q9a_device_info *);
struct mod_dir {
    void *md_mptr;
    uint64_t md_static;
    void *md_group;
    u_int16 md_mchk;
    int32_t md_link;
    uint64_t md_size;
    u_int16 md_type, md_language, md_access, md_attrrev, md_edition;
    u_int32 md_owner;
    char md_name[32];
};
error_code q9_link_resident(const char *);
error_code q9_unload_resident(const char *);
#define Q9_LOAD_STICKY 0x200U
error_code q9_load_resident(const char *, u_int32);
error_code q9_module_open(const char *, uint64_t *, uint64_t *);
error_code q9_module_read(uint64_t, uint64_t, void *, uint64_t);
error_code q9_module_entry(u_int32, struct mod_dir *);
error_code _os_get_moddir(struct mod_dir *, u_int32 *);
#endif
