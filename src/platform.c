/* SPDX-License-Identifier: MIT */
#include "store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef STORE_PS5
#include <dirent.h>
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <ps5/kernel.h>
/* Public community ABI, see docs/RESEARCH.md. No memory patches/offsets. */
typedef struct { unsigned app_id; unsigned long long reserved; char title_id[14]; char tail[0x100]; } AppInfo;
extern int sceKernelGetAppInfo(int pid, AppInfo *info);
static int process_probe(Diagnostic *d) {
    int mib[] = {CTL_KERN,KERN_PROC,KERN_PROC_PROC,0}; size_t bytes=0;
    if (sysctl(mib,4,NULL,&bytes,NULL,0) || !bytes || bytes > 16*1024*1024) return -1;
    unsigned char *list=malloc(bytes); if (!list) return -1;
    if (sysctl(mib,4,list,&bytes,NULL,0)) { free(list); return -1; }
    size_t offset=0; int matches=0;
    while (offset < bytes) {
        if (bytes-offset < sizeof(int)) { free(list); return -1; }
        struct kinfo_proc *p=(struct kinfo_proc *)(list+offset);
        if (p->ki_structsize < (int)sizeof *p || (size_t)p->ki_structsize > bytes-offset) { free(list); return -1; }
        AppInfo info; memset(&info,0,sizeof info);
        if (p->ki_pid > 0 && !sceKernelGetAppInfo(p->ki_pid,&info) &&
            !memcmp(info.title_id,TARGET_TITLE,9) && info.title_id[9] == 0) { d->pid=p->ki_pid; matches++; }
        offset += (size_t)p->ki_structsize;
    }
    free(list);
    if (matches > 1) { d->pid=0; return -1; }
    return 0;
}
void platform_probe(Diagnostic *d) {
    memset(d,0,sizeof *d); d->firmware=kernel_get_fw_version();
    d->process_scan_ok = !process_probe(d);
    if (!d->process_scan_ok) { strcpy(d->reason,"process enumeration or application ABI unavailable"); return; }
    if (!d->pid) { strcpy(d->reason,"target process not observed"); return; }
    /* Mounted app0 metadata only. Never infer the running build from installed appmeta. */
    DIR *dir=opendir("/mnt/sandbox");
    if (!dir) { strcpy(d->reason,"running title observed; mounted metadata inaccessible"); return; }
    struct dirent *entry; int found=0; Diagnostic observed={0};
    while ((entry=readdir(dir))) {
        if (strncmp(entry->d_name,TARGET_TITLE "_",10)) continue;
        char path[1024];
        int n=snprintf(path,sizeof path,"/mnt/sandbox/%s/app0/sce_sys/param.json",entry->d_name);
        if (n < 0 || n >= (int)sizeof path) continue;
        size_t size; char *data=read_file(path,&size); if (!data) continue;
        Diagnostic parsed={0}; int rc=metadata_parse(data,size,&parsed); free(data);
        if (!rc) { observed=parsed; found++; }
    }
    closedir(dir);
    if (found != 1) { strcpy(d->reason,"mounted metadata missing or ambiguous; version unverified"); return; }
    strcpy(d->title,observed.title); strcpy(d->version,observed.version);
    d->metadata_ok=observed.metadata_ok; d->target_match=observed.target_match;
    if ((d->firmware & 0xffff0000u) != 0x13600000u) strcpy(d->reason,"firmware differs from 13.60; diagnostics only");
    else if (!d->target_match) strcpy(d->reason,"title/version incompatible; game integration disabled");
    else strcpy(d->reason,"target metadata observed; runtime integration remains unverified");
}
#else
void platform_probe(Diagnostic *d) {
    memset(d,0,sizeof *d); strcpy(d->reason,"host preview; no PS5 process or firmware observation");
}
#endif
