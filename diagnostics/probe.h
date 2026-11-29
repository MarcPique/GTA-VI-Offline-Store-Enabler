/* SPDX-License-Identifier: MIT */
#ifndef STORE_PROBE_H
#define STORE_PROBE_H
#include <stddef.h>
#include <stdint.h>
typedef int (*ProbeReader)(void *context,uint64_t address,void *output,size_t size);
typedef struct { uint64_t rva; size_t size; unsigned char sha256[32]; } ProbeGuard;
typedef struct {
    uint64_t catalog_rva,binding_rva,vtable_rva;
    uint32_t request_offset,secondary_offset,phase_offset;
} ProbeLayout;
typedef enum {
    PROBE_OK,PROBE_NOT_CREATED,PROBE_NOT_VERIFIED,PROBE_READ_ERROR,
    PROBE_BAD_POINTER,PROBE_WRONG_VTABLE,PROBE_UNSTABLE
} ProbeResult;
typedef struct {
    int catalog_present,binding_present,binding_matches;
    uint32_t request_raw,secondary_raw;
    unsigned char phase_raw;
} ProbeSnapshot;
void probe_sha256(const void *data,size_t size,unsigned char digest[32]);
int probe_read_split(ProbeReader reader,void *context,uint64_t address,void *output,size_t size);
int probe_verify(ProbeReader reader,void *context,uint64_t base,const ProbeGuard *guards,size_t count);
ProbeResult probe_snapshot(ProbeReader reader,void *context,uint64_t base,int verified,const ProbeLayout *layout,ProbeSnapshot *snapshot);
const char *probe_result_name(ProbeResult result);
#endif
