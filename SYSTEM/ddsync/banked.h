/* Stream an uncompressed bootfile through the same CRC-framed link.
 * Both files own their full extents for life. Never unlink either one. */
#include Q9_SYNC_BOOT_ADAPTER
#define PRIMARY ROOT "/Q9Boot"
#define BACKUP ROOT "/Q9Boot.old"
#define STAGING ROOT "/Q9Boot.new"

struct bank { const uint8_t *data; unsigned size; };
static int inspect_bank(const char *name,struct bank *out)
{
    int fd=q9_open(name,Q9_READ);
    if(fd<0)return fd==-Q9_ERR_PNNF?0:-1;
    out->data=bank_data(fd);
    int error=file_size(fd,&out->size);
    return q9_close(fd)<0 || error || !out->data?-1:1;
}

static int receive_bank(struct workspace *w,const uint8_t *dest,unsigned size,unsigned sum)
{
    int fd=q9_open(STAGING,Q9_UPDATE);
    if(fd<0)return -1;
    unsigned at=0;
    if(bank_data(fd)==dest) {
        while(at<size) {
            unsigned count=size-at;
            if(count>LIMIT)count=LIMIT-(LIMIT%Q9_SYNC_BLOCK);
            unsigned pos=0;
            while(pos<count) {
                unsigned n=count-pos;
                if(n>Q9_SYNC_BLOCK)n=Q9_SYNC_BLOCK;
                if(packet(w->buf,n,"B"))goto fail;
                memcpy(w->data+pos,w->buf,n);
                pos+=n;
            }
            if(q9_write(fd,w->data,count)!=(int)count)goto fail;
            at+=count;
        }
    }
    if(at!=size || q9_setstat(fd,Q9A_SS_SIZE,&size)<0)goto fail;
    if(q9_close(fd)<0)return -1;
    struct bank readback;
    if(inspect_bank(STAGING,&readback)!=1 || readback.data!=dest || readback.size!=size ||
       crc(dest,size)!=sum || !compatible_bank(dest,size))return -1;
    return 0;
fail:
    q9_close(fd);
    return -1;
}

static int sync_bank(struct workspace *w,int dir,unsigned size,unsigned sum)
{
    struct bank primary={0},backup={0},stage={0};
    int p=inspect_bank(PRIMARY,&primary),b=inspect_bank(BACKUP,&backup),s=inspect_bank(STAGING,&stage);
    if(p<0 || b<0 || s<0 || p+b+s!=2)return -1;
    int valid=p && compatible_bank(primary.data,primary.size);
    if(valid && primary.size==size && crc(primary.data,size)==sum)return 0;
    const uint8_t *active=running_bank();
    if(backup.data==active) {
        /* Repair a failed primary or an interrupted rename. A valid new
         * primary must first be booted before we can reuse the old bank. */
        if(valid || !compatible_bank(backup.data,backup.size))return -1;
        if(p) {
            if(move_file(dir,"Q9Boot","Q9Boot.new"))return -1;
            stage=primary;
        }
        if(move_file(dir,"Q9Boot.old","Q9Boot"))return -1;
    } else {
        if(!valid || primary.data!=active)return -1;
        if(b) {
            if(move_file(dir,"Q9Boot.old","Q9Boot.new"))return -1;
            stage=backup;
        }
    }
    if(!stage.data || stage.data==active || receive_bank(w,stage.data,size,sum))return -1;
    if(move_file(dir,"Q9Boot","Q9Boot.old"))return -1;
    if(move_file(dir,"Q9Boot.new","Q9Boot")) {
        move_file(dir,"Q9Boot.old","Q9Boot");
        return -1;
    }
    return 1;
}
