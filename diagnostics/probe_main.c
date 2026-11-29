/* SPDX-License-Identifier: MIT. PS5-only read-only store state observer. */
#include "store.h"
#include "probe.h"
#include "probe_profile.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <ps5/kernel.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#define ROOT "/data/gta-vi-offline-store"
#define LOG ROOT "/store-probe.jsonl"
#define STOP ROOT "/STOP_PROBE"
#define GUARD_PORT 47997
static volatile sig_atomic_t stopping;
static void stop_signal(int sig){(void)sig;stopping=1;}
static int read_process(void *context,uint64_t address,void *output,size_t size) {
    int pid=*(int *)context;
    return kernel_proc_copyout(pid,(intptr_t)address,output,size);
}
static int lock_instance(void) {
    int fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return -1;
    struct sockaddr_in addr;memset(&addr,0,sizeof addr);
    addr.sin_len=sizeof addr;addr.sin_family=AF_INET;addr.sin_port=htons(GUARD_PORT);addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    if(bind(fd,(struct sockaddr *)&addr,sizeof addr)){close(fd);return -1;}
    return fd;
}
int main(void) {
    int guard=lock_instance();if(guard<0)return 3;
    struct stat st;
    if(stat(ROOT,&st) && mkdir(ROOT,0700)){close(guard);return 1;}
    if(!access(STOP,F_OK)){close(guard);return 0;}
    if(!stat(LOG,&st) && st.st_size>2*1024*1024){close(guard);return 1;}
    FILE *log=fopen(LOG,"a");if(!log){close(guard);return 1;}
    signal(SIGTERM,stop_signal);signal(SIGINT,stop_signal);
    fprintf(log,"{\"event\":\"begin\",\"probe_version\":\"0.1.1-diagnostic\",\"epoch\":%lld,\"title_id\":\"%s\",\"version\":\"%s\",\"duration_seconds\":240,\"writes_to_game\":false,\"opens_store\":false}\n",(long long)time(NULL),TARGET_TITLE,TARGET_VERSION);fflush(log);
    int cached_pid=0,verified=0;uint64_t base=0;
    for(unsigned tick=0;tick<120 && !stopping && access(STOP,F_OK);tick++) {
        Diagnostic d;platform_probe(&d);
        const char *gate="ready";
        if((d.firmware&0xffff0000u)!=0x13600000u)gate="firmware_mismatch";
        else if(!d.process_scan_ok)gate="process_scan_unavailable";
        else if(!d.pid)gate="waiting_for_game";
        else if(!d.metadata_ok)gate="mounted_metadata_unavailable";
        else if(!d.target_match)gate="title_or_version_mismatch";
        if(strcmp(gate,"ready")) {
            cached_pid=0;verified=0;base=0;
            fprintf(log,"{\"event\":\"gate\",\"tick\":%u,\"epoch\":%lld,\"reason\":\"%s\",\"pid\":%d,\"firmware_raw\":%u}\n",tick,(long long)time(NULL),gate,d.pid,d.firmware);
        } else {
            if(cached_pid!=d.pid || !base || !verified) {
                cached_pid=d.pid;verified=0;base=0;uint32_t handle=0;
                if(!kernel_dynlib_handle(d.pid,"eboot.bin",&handle)) {
                    intptr_t found=kernel_dynlib_mapbase_addr(d.pid,handle);
                    if(found>0)base=(uint64_t)found;
                }
            }
            if(base) {
                int status=probe_verify(read_process,&d.pid,base,probe_guards,sizeof probe_guards/sizeof *probe_guards);
                verified=status==0;
                fprintf(log,"{\"event\":\"code_profile\",\"tick\":%u,\"pid\":%d,\"result\":\"%s\"}\n",tick,d.pid,status==0?"match":status==1?"mismatch":"read_failed");
            }
            if(!base) {
                fprintf(log,"{\"event\":\"module_unavailable\",\"tick\":%u,\"pid\":%d}\n",tick,d.pid);
            } else if(verified) {
                ProbeSnapshot snap;ProbeResult result=probe_snapshot(read_process,&d.pid,base,verified,&probe_layout,&snap);
                fprintf(log,"{\"event\":\"catalog_snapshot\",\"tick\":%u,\"epoch\":%lld,\"pid\":%d,\"result\":\"%s\",\"catalog_present\":%s,\"binding_present\":%s,\"binding_matches\":%s,\"request_raw\":%u,\"secondary_raw\":%u,\"phase_raw\":%u}\n",tick,(long long)time(NULL),d.pid,probe_result_name(result),snap.catalog_present?"true":"false",snap.binding_present?"true":"false",snap.binding_matches?"true":"false",snap.request_raw,snap.secondary_raw,(unsigned)snap.phase_raw);
            }
        }
        fflush(log);sleep(2);
    }
    fprintf(log,"{\"event\":\"end\",\"epoch\":%lld,\"reason\":\"%s\"}\n",(long long)time(NULL),stopping?"signal":!access(STOP,F_OK)?"stop_file":"time_limit");
    fclose(log);close(guard);return 0;
}
