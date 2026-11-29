/* SPDX-License-Identifier: MIT. Synthetic memory only; no game fixtures. */
#include "probe.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BASE UINT64_C(0x100000)
#define OBJECT (BASE+0x3000)
typedef struct {
    unsigned char data[0x6000];
    unsigned calls,fail_on,change_on;
} Memory;
static int read_memory(void *ctx,uint64_t address,void *out,size_t size) {
    Memory *m=ctx;m->calls++;
    assert(size && (address&4095)+size<=4096);
    assert(address>=BASE && address-BASE+size<=sizeof m->data);
    if(m->calls==m->fail_on)return -1;
    if(m->calls==m->change_on)m->data[0x100]^=1;
    memcpy(out,m->data+(size_t)(address-BASE),size);return 0;
}
static void put64(Memory *m,size_t offset,uint64_t value){memcpy(m->data+offset,&value,8);}
static ProbeLayout layout={0x100,0x108,0x200,0x758,0x760,0x78c};
static void setup(Memory *m) {
    memset(m,0,sizeof *m);put64(m,0x100,OBJECT);put64(m,0x108,OBJECT);put64(m,0x3000,BASE+0x200);
    uint32_t request=7,secondary=12;
    memcpy(m->data+0x3758,&request,4);memcpy(m->data+0x3760,&secondary,4);m->data[0x378c]=3;
}
static void test_reads(void) {
    Memory m={0};unsigned char to[64];
    for(unsigned i=0;i<sizeof to;i++)m.data[0xffa+i]=(unsigned char)i;
    assert(!probe_read_split(read_memory,&m,BASE+0xffa,to,sizeof to));
    assert(m.calls==2 && !memcmp(to,m.data+0xffa,sizeof to));
    m.calls=0;m.fail_on=2;
    assert(probe_read_split(read_memory,&m,BASE+0xffa,to,sizeof to)==-1 && m.calls==2);
    m.calls=0;
    assert(probe_read_split(read_memory,&m,UINT64_MAX-2,to,8)==-1 && !m.calls);
    assert(probe_read_split(read_memory,&m,0,to,1)==-1 && !m.calls);
    assert(probe_read_split(read_memory,&m,UINT64_C(0x7ffffffffffc),to,8)==-1 && !m.calls);
    assert(probe_read_split(NULL,&m,BASE,to,1)==-1);
    assert(probe_read_split(read_memory,&m,BASE,NULL,1)==-1);
}
static void test_guards(void) {
    Memory m={0};ProbeGuard g={0xfff,3,{0}};
    memcpy(m.data+g.rva,"abc",3);probe_sha256("abc",3,g.sha256);
    assert(probe_verify(read_memory,&m,BASE,&g,1)==0 && m.calls==2);
    m.data[g.rva]^=1;assert(probe_verify(read_memory,&m,BASE,&g,1)==1);
    m.calls=0;m.fail_on=1;assert(probe_verify(read_memory,&m,BASE,&g,1)==-1);
    m.calls=0;g.size=129;assert(probe_verify(read_memory,&m,BASE,&g,1)==-1 && !m.calls);
    g.size=3;g.rva=UINT64_MAX;assert(probe_verify(read_memory,&m,BASE,&g,1)==-1 && !m.calls);
    assert(probe_verify(read_memory,&m,BASE,&g,0)==-1 && !m.calls);
}
static void test_snapshots(void) {
    Memory m;ProbeSnapshot s;setup(&m);
    assert(probe_snapshot(read_memory,&m,BASE,0,&layout,&s)==PROBE_NOT_VERIFIED);
    assert(!m.calls && !s.request_raw && !s.catalog_present);
    assert(probe_snapshot(read_memory,&m,BASE,1,&layout,&s)==PROBE_OK);
    assert(s.catalog_present && s.binding_present && s.binding_matches);
    assert(s.request_raw==7 && s.secondary_raw==12 && s.phase_raw==3);
    setup(&m);put64(&m,0x100,0);
    assert(probe_snapshot(read_memory,&m,BASE,1,&layout,&s)==PROBE_NOT_CREATED && m.calls==2);
    setup(&m);put64(&m,0x100,UINT64_C(0xffff800000001000));
    assert(probe_snapshot(read_memory,&m,BASE,1,&layout,&s)==PROBE_BAD_POINTER && m.calls==2);
    setup(&m);put64(&m,0x3000,BASE+0x208);
    assert(probe_snapshot(read_memory,&m,BASE,1,&layout,&s)==PROBE_WRONG_VTABLE && m.calls==3);
    setup(&m);m.fail_on=5;
    assert(probe_snapshot(read_memory,&m,BASE,1,&layout,&s)==PROBE_READ_ERROR && !s.request_raw);
    setup(&m);m.change_on=7;
    assert(probe_snapshot(read_memory,&m,BASE,1,&layout,&s)==PROBE_UNSTABLE && !s.request_raw);
    setup(&m);put64(&m,0x108,0);
    assert(probe_snapshot(read_memory,&m,BASE,1,&layout,&s)==PROBE_OK && !s.binding_matches);
    assert(!strcmp(probe_result_name(PROBE_UNSTABLE),"object_changed_during_sample"));
}
int main(int argc,char **argv) {
    if(argc==3 && !strcmp(argv[1],"--sha-pattern")) {
        size_t size=(size_t)strtoul(argv[2],NULL,10);if(size>1000000)return 2;
        unsigned char *p=malloc(size?size:1),digest[32];if(!p)return 2;
        for(size_t i=0;i<size;i++)p[i]=(unsigned char)(i*37+11);
        probe_sha256(p,size,digest);free(p);
        for(unsigned i=0;i<32;i++)printf("%02x",digest[i]);puts("");return 0;
    }
    test_reads();test_guards();test_snapshots();puts("probe synthetic tests passed");return 0;
}
