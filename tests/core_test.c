/* SPDX-License-Identifier: MIT */
#include "store.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
int store_replace(const char *from,const char *to) { return MoveFileExA(from,to,MOVEFILE_REPLACE_EXISTING)?0:-1; }
#endif
static void parse_tests(void) {
    Json *j=malloc(sizeof *j); assert(j);
    const char *valid[]={"{}","[]","[0,-1,2.5,6e-2,true,false,null]","{\"x\":{\"z\":[]}}","\"\\u00a3\\ud83d\\ude00\"","\"café\""};
    const char *invalid[]={"","{","[1,]","{\"a\":1,}","01","1.","1e","-","true false","NaN","{\"a\":1,\"a\":2}","{\"a\":1,\"\\u0061\":2}","\"\\u0000\"","\"\\ud800\"","\"\\udc00\"","\"\\x41\"","\"\n\"","\"\xc0\xaf\"","\"\xed\xa0\x80\"","\"\xf4\x90\x80\x80\""};
    for (size_t i=0;i<sizeof valid/sizeof *valid;i++) assert(!json_parse(j,valid[i],strlen(valid[i])));
    for (size_t i=0;i<sizeof invalid/sizeof *invalid;i++) assert(json_parse(j,invalid[i],strlen(invalid[i])));
    assert(!json_parse(j,valid[4],strlen(valid[4]))); char out[32];
    assert(!json_string(j,0,out,sizeof out) && !strcmp(out,"£😀"));
    const char nested[]="{\"a\":{\"x\":[1,2]},\"b\":\"ok\"}";
    assert(!json_parse(j,nested,strlen(nested)) && json_equal(j,json_key(j,0,"b"),"ok"));
    char deep[128]; memset(deep,'[',40); memset(deep+40,']',40); deep[80]=0;
    assert(json_parse(j,deep,80));
    char embedded[]={'"','a',0,'b','"'}; assert(json_parse(j,embedded,sizeof embedded));
    /* Deterministic arbitrary-byte parser exercise, intended to run under ASan/UBSan in CI. */
    unsigned state=23;
    for (int i=0;i<5000;i++) {
        char random[128]; size_t size=(size_t)(i%128);
        for (size_t k=0;k<size;k++) { state=state*1664525u+1013904223u; random[k]=(char)(state>>24); }
        (void)json_parse(j,random,size);
    }
    free(j);
}
int main(void) {
    parse_tests(); Config c;
    assert(!config_parse("enabled=1\ndemo=0\nallow_lan=0\nport=48000\n",&c));
    assert(c.enabled && !c.demo && !c.allow_lan && c.port==48000);
    const char *bad[]={"", "# empty configuration", "demo=1", "enabled=2","demo=-1","port=0","port=65536","port=99999999999999999999999","port=47996garbage","demo=1\ndemo=0","unknown=1","demo=","[section]","enabled=1x"};
    for (size_t i=0;i<sizeof bad/sizeof *bad;i++) assert(config_parse(bad[i],&c));
    assert(version_allowed(TARGET_TITLE,TARGET_VERSION));
    assert(!version_allowed(TARGET_TITLE,"01.002.002"));
    assert(!version_allowed("PPSA00000",TARGET_VERSION));
    assert(!version_allowed(TARGET_TITLE,"1.002.001"));
    Diagnostic d={0}; const char *meta="{\"titleId\":\"PPSA38500\",\"contentVersion\":\"01.002.001\"}";
    assert(!metadata_parse(meta,strlen(meta),&d) && d.target_match);
    meta="{\"titleId\":\"PPSA38500\",\"contentVersion\":\"01.002.002\"}";
    assert(!metadata_parse(meta,strlen(meta),&d) && !d.target_match);
    meta="{\"titleId\":\"PPSA38500\"}"; assert(metadata_parse(meta,strlen(meta),&d));
    puts("core tests OK; JSON, Unicode, limits, config, exact version gate, metadata and 5000 parser probes");
    return 0;
}
