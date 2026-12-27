/* Binary SCF transport shared by parameter-block systems. */
static int emit(const char *s) { q9_puts(1,s); return 0; }
static int file_size(int fd,unsigned *size) { return q9_getstat(fd,Q9A_SS_SIZE,size); }
static int rename_entry(int fd,struct q9a_rename *r) { return q9_setstat(fd,Q9A_SS_RENAME,r); }
static int receive(uint8_t *p,unsigned n)
{
    unsigned idle=0,got=0;
    while(got<n) {
        unsigned avail=0;
        if(q9_getstat(0,1,&avail)<0 || !avail) {
            if(++idle>300) return -1;
            q9_sleep(2); /* One tick only yields in user state. */
            continue;
        }
        int k=q9_read(0,p+got,n-got);
        if(k<=0) return -1;
        got+=k;
        idle=0;
    }
    return 0;
}
static int commit(void) { return 0; }
int32_t q9_main(void *state,const Q9X_ForkParam *fp)
{
    if (fp && q9_help_requested(fp->params, fp->param_size)) {
        q9_putln(1, "Usage: ddsync\rPurpose: Receive a host-initiated file update.");
        return 0;
    }
    struct workspace *w=state;
    if(!fp || fp->owner || fp->mem_size<sizeof(*w)) return 203;
    /* Raw Read bypasses line editing. Disable signal keys on this path
     * for the duration of the binary transfer, even across a failed sync. */
    char saved[32], raw[32];
    if(q9_getopt(0,saved)<0) return 225;
    memcpy(raw,saved,sizeof(raw));
    raw[1]=raw[4]=raw[5]=raw[6]=raw[7]=raw[16]=raw[17]=0;
    if(q9_setopt(0,raw)<0) return 225;
    int rc=session(w);
    return q9_setopt(0,saved)<0 ? 225 : rc;
}
