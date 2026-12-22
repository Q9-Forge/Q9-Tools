/* Runs against the same freestanding runtime on each native target. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "-?")) {
        puts("Usage: runtimecheck");
        return 0;
    }
    char text[128]; (void)argc; (void)argv;
    sprintf(text,"%llu,%u,%lld,%llx",4294967298ULL,7U,
            (-9223372036854775807LL-1),18446744073709551615ULL);
    if(strcmp(text,"4294967298,7,-9223372036854775808,ffffffffffffffff"))return 1;
    sprintf(text,"a\rb"); if(strcmp(text,"a\rb"))return 2;
    void *memory=malloc(1024); if(!memory)return 3;
    memset(memory,0xa5,1024); free(memory);
    FILE *file=fopen("/dd/runtime-check","w"); if(!file)return 4;
    if(fwrite("one\r\ntwo\r\n",1,10,file)!=10 || fclose(file))return 5;
    file=fopen("/dd/runtime-check","r"); if(!file)return 6;
    if(!fgets(text,sizeof(text),file) || strcmp(text,"one\r") ||
       !fgets(text,sizeof(text),file) || strcmp(text,"two\r") ||
       fgets(text,sizeof(text),file) || !feof(file) || fclose(file))return 7;
    file=fopen("/dd/runtime-check","w"); if(!file)return 8;
    if(fwrite("x",1,1,file)!=1 || fclose(file))return 9;
    file=fopen("/dd/runtime-check","r"); if(!file)return 10;
    if(fread(text,1,sizeof(text),file)!=1 || text[0]!='x' || fclose(file))return 11;
    file=fopen("/dd/runtime-check","w"); if(!file)return 12;
    if(fputc('\r',file)!='\r' || fputc(255,file)!=255 || fclose(file))return 13;
    file=fopen("/dd/runtime-check","r"); if(!file)return 14;
    if(fread(text,1,sizeof(text),file)!=2 || text[0]!='\r' ||
       (unsigned char)text[1]!=255 || fclose(file))return 15;
    printf("RUNTIME_OK %llu %u\r",4294967298ULL,7U);
    return 0;
}
