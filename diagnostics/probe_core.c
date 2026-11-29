/* SPDX-License-Identifier: MIT */
#include "probe.h"
#include <string.h>
#define USER_END UINT64_C(0x0000800000000000)
static int valid_range(uint64_t address,size_t size) {
    return address>=0x10000 && address<USER_END && (uint64_t)size<=USER_END-address;
}
int probe_read_split(ProbeReader reader,void *context,uint64_t address,void *output,size_t size) {
    if(!reader || (!output && size) || !valid_range(address,size))return -1;
    unsigned char *to=output;
    while(size){
        /* Never let the SDK copy cross a 4 KiB boundary. This is also contained
           within every 16 KiB PS5 base page, including unaligned object fields. */
        size_t n=4096-(size_t)(address&4095);if(n>size)n=size;
        if(reader(context,address,to,n))return -1;
        to+=n;address+=n;size-=n;
    }
    return 0;
}
int probe_verify(ProbeReader reader,void *context,uint64_t base,const ProbeGuard *guards,size_t count) {
    if(!guards || !count || count>16 || !valid_range(base,1))return -1;
    for(size_t i=0;i<count;i++){
        unsigned char bytes[128],digest[32];
        if(!guards[i].size || guards[i].size>sizeof bytes || guards[i].rva>USER_END-base)return -1;
        if(probe_read_split(reader,context,base+guards[i].rva,bytes,guards[i].size))return -1;
        probe_sha256(bytes,guards[i].size,digest);
        if(memcmp(digest,guards[i].sha256,sizeof digest))return 1;
    }
    return 0;
}
static int relative_read(ProbeReader reader,void *context,uint64_t base,uint64_t offset,void *out,size_t n) {
    if(base>=USER_END || offset>USER_END-base)return -1;
    return probe_read_split(reader,context,base+offset,out,n);
}
ProbeResult probe_snapshot(ProbeReader reader,void *context,uint64_t base,int verified,const ProbeLayout *layout,ProbeSnapshot *snapshot) {
    if(!snapshot)return PROBE_NOT_VERIFIED;
    memset(snapshot,0,sizeof *snapshot);
    if(!verified || !layout || !valid_range(base,1))return PROBE_NOT_VERIFIED;
    uint64_t catalog=0,binding=0,vtable=0,rechecked=0,table_again=0;
    if(relative_read(reader,context,base,layout->catalog_rva,&catalog,8) ||
       relative_read(reader,context,base,layout->binding_rva,&binding,8))return PROBE_READ_ERROR;
    snapshot->catalog_present=catalog!=0;snapshot->binding_present=binding!=0;
    snapshot->binding_matches=catalog && catalog==binding;
    if(!catalog)return PROBE_NOT_CREATED;
    if(!valid_range(catalog,8))return PROBE_BAD_POINTER;
    if(probe_read_split(reader,context,catalog,&vtable,8))return PROBE_READ_ERROR;
    if(layout->vtable_rva>USER_END-base || vtable!=base+layout->vtable_rva)return PROBE_WRONG_VTABLE;
    ProbeSnapshot observed=*snapshot;
    if(relative_read(reader,context,catalog,layout->request_offset,&observed.request_raw,4) ||
       relative_read(reader,context,catalog,layout->secondary_offset,&observed.secondary_raw,4) ||
       relative_read(reader,context,catalog,layout->phase_offset,&observed.phase_raw,1) ||
       relative_read(reader,context,base,layout->catalog_rva,&rechecked,8) ||
       probe_read_split(reader,context,catalog,&table_again,8))return PROBE_READ_ERROR;
    if(rechecked!=catalog || table_again!=vtable)return PROBE_UNSTABLE;
    *snapshot=observed;return PROBE_OK;
}
const char *probe_result_name(ProbeResult r) {
    switch(r){
        case PROBE_OK:return "sampled";
        case PROBE_NOT_CREATED:return "catalog_not_created";
        case PROBE_NOT_VERIFIED:return "profile_not_verified";
        case PROBE_READ_ERROR:return "read_failed";
        case PROBE_BAD_POINTER:return "invalid_catalog_pointer";
        case PROBE_WRONG_VTABLE:return "unexpected_catalog_type";
        case PROBE_UNSTABLE:return "object_changed_during_sample";
    }
    return "unknown";
}
