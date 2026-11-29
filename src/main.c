/* SPDX-License-Identifier: MIT */
#include "store.h"
#include "ui.h"
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <direct.h>
typedef SOCKET Socket;
#define BAD_SOCKET INVALID_SOCKET
#define close_socket closesocket
#define make_dir(path) _mkdir(path)
int store_replace(const char *from,const char *to) { return MoveFileExA(from,to,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH) ? 0 : -1; }
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
typedef int Socket;
#define BAD_SOCKET (-1)
#define close_socket close
#define make_dir(path) mkdir(path,0700)
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
#define LOCK_PORT 47995
static volatile sig_atomic_t stopping;
static FILE *logfile;
static void stop_signal(int sig) { (void)sig; stopping=1; }
static void log_line(const char *fmt,...) {
    char msg[2048]; va_list args; va_start(args,fmt); vsnprintf(msg,sizeof msg,fmt,args); va_end(args);
    time_t now=time(NULL); fprintf(stderr,"[%lld] %s\n",(long long)now,msg);
    if (logfile) { fprintf(logfile,"[%lld] %s\n",(long long)now,msg); fflush(logfile); }
}
static int path_join(char *out,size_t cap,const char *root,const char *leaf) {
    int n=snprintf(out,cap,"%s/%s",root,leaf); return n < 0 || (size_t)n >= cap ? -1 : 0;
}
static int exists(const char *path) { struct stat st; return !stat(path,&st); }
static int send_all(Socket sock,const char *data,size_t length) {
    while (length) { int n=send(sock,data,(int)length,MSG_NOSIGNAL); if (n <= 0) return -1; data+=n; length-=(size_t)n; }
    return 0;
}
static void response(Socket sock,int code,const char *type,const char *data,size_t size) {
    char header[1200]; const char *status=code==200?"OK":code==404?"Not Found":code==405?"Method Not Allowed":code==503?"Service Unavailable":"Bad Request";
    int n=snprintf(header,sizeof header,
        "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nConnection: close\r\nCache-Control: no-store\r\n"
        "X-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\nReferrer-Policy: no-referrer\r\n"
        "Content-Security-Policy: default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'\r\n\r\n",code,status,type,size);
    if (n>0 && n<(int)sizeof header && !send_all(sock,header,(size_t)n)) (void)send_all(sock,data,size);
}
static Socket listener(int port,int lan,int listening) {
    Socket s=socket(AF_INET,SOCK_STREAM,0); if (s==BAD_SOCKET) return s;
#ifdef _WIN32
    BOOL exclusive=TRUE; setsockopt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(const char *)&exclusive,sizeof exclusive);
#endif
    struct sockaddr_in addr; memset(&addr,0,sizeof addr);
    addr.sin_family=AF_INET;
#ifndef _WIN32
#if defined(__FreeBSD__) || defined(STORE_PS5)
    addr.sin_len=sizeof addr;
#endif
#endif
    addr.sin_port=htons((unsigned short)port); addr.sin_addr.s_addr=htonl(lan?INADDR_ANY:INADDR_LOOPBACK);
    if (bind(s,(struct sockaddr *)&addr,sizeof addr) || (listening && listen(s,4))) { close_socket(s); return BAD_SOCKET; }
    return s;
}
static void status_json(char *out,size_t cap,const Config *c) {
    Diagnostic d; platform_probe(&d);
    /* Diagnostic strings are generated locally; title/version from disk may contain JSON controls.
       Publish only exact expected identifiers or fixed incompatible markers. */
    const char *title=!strcmp(d.title,TARGET_TITLE)?TARGET_TITLE:(d.title[0]?"other":"unknown");
    const char *version=!strcmp(d.version,TARGET_VERSION)?TARGET_VERSION:(d.version[0]?"incompatible":"unknown");
    snprintf(out,cap,"{\"project_version\":\"%s\",\"mode\":\"reference_catalog\",\"demo\":%s,\"pid\":%d,\"process_scan_ok\":%s,\"title_id\":\"%s\",\"game_version\":\"%s\",\"target_metadata_match\":%s,\"firmware_raw\":%u,\"firmware_target_match\":%s,\"game_integration\":false,\"entitlements\":\"not_queried\",\"physical_ps5_verified\":false,\"reason\":\"%s\"}\n",
        STORE_VERSION,c->demo?"true":"false",d.pid,d.process_scan_ok?"true":"false",title,version,d.target_match?"true":"false",d.firmware,(d.firmware&0xffff0000u)==0x13600000u?"true":"false",d.reason);
}
static void handle_client(Socket client,const char *root,const Config *c) {
#ifdef _WIN32
    DWORD timeout=1500; setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,(const char *)&timeout,sizeof timeout); setsockopt(client,SOL_SOCKET,SO_SNDTIMEO,(const char *)&timeout,sizeof timeout);
#else
    struct timeval timeout={1,500000}; setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout); setsockopt(client,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof timeout);
#endif
    char request[4097]; size_t used=0; time_t deadline=time(NULL)+3;
    while (used<sizeof request-1) {
        if (time(NULL)>deadline) return;
        int n=recv(client,request+used,(int)(sizeof request-1-used),0);
        if (n<=0) return;
        if (memchr(request+used,0,(size_t)n)) { response(client,400,"text/plain","NUL in request\n",15); return; }
        used+=(size_t)n; request[used]=0;
        if (strstr(request,"\r\n\r\n")) break;
    }
    if (!strstr(request,"\r\n\r\n")) { response(client,400,"text/plain","header too large\n",17); return; }
    char method[16],path[256],version[16],extra; char *lineend=strstr(request,"\r\n");
    if (!lineend) return; *lineend=0;
    if (sscanf(request,"%15s %255s %15s %c",method,path,version,&extra)!=3 ||
        (strcmp(version,"HTTP/1.1") && strcmp(version,"HTTP/1.0"))) { response(client,400,"text/plain","invalid request\n",16); return; }
    if (strcmp(method,"GET")) { response(client,405,"text/plain","read only\n",10); return; }
    if (!strcmp(path,"/")) { response(client,200,"text/html; charset=utf-8",(const char *)ui_html,ui_html_size); return; }
    if (!strcmp(path,"/api/status")) { char status[1200]; status_json(status,sizeof status,c); response(client,200,"application/json",status,strlen(status)); return; }
    if (!strcmp(path,"/api/catalog")) {
        char file[1100],error[200]; size_t size=0;
        if (path_join(file,sizeof file,root,"catalog.json")) return;
        char *data=read_file(file,&size);
        if (!data || catalog_validate(data,size,error,sizeof error)) {
            log_line("catalog rejected: %s",data?error:"file missing, unreadable or oversized");
            response(client,503,"application/json","{\"error\":\"catalog unavailable\"}\n",32); free(data); return;
        }
        response(client,200,"application/json; charset=utf-8",data,size); free(data); return;
    }
    response(client,404,"text/plain","not found\n",10);
}
int main(int argc,char **argv) {
    const char *root=
#ifdef STORE_PS5
        "/data/gta-vi-offline-store";
#else
        ".";
#endif
    int check=0,diagnostic=0,set_demo=-1;
    for (int i=1;i<argc;i++) {
        if (!strcmp(argv[i],"--root") && i+1<argc) root=argv[++i];
        else if (!strcmp(argv[i],"--check-catalog")) check=1;
        else if (!strcmp(argv[i],"--diagnostic")) diagnostic=1;
        else if (!strcmp(argv[i],"--set-demo") && i+1<argc && (!strcmp(argv[i+1],"0") || !strcmp(argv[i+1],"1"))) set_demo=atoi(argv[++i]);
        else { fprintf(stderr,"usage: offline-store [--root DIR] [--check-catalog | --diagnostic | --set-demo 0|1]\n"); return 2; }
    }
    char config_path[1100],catalog_path[1100],disable_path[1100],stop_path[1100],log_path[1100];
    if (strlen(root)>900 || path_join(config_path,sizeof config_path,root,"config.ini") || path_join(catalog_path,sizeof catalog_path,root,"catalog.json") || path_join(disable_path,sizeof disable_path,root,"DISABLE") || path_join(stop_path,sizeof stop_path,root,"STOP") || path_join(log_path,sizeof log_path,root,"payload.log")) return 2;
    if (check) { char err[200]; size_t size; char *data=read_file(catalog_path,&size); int rc=data?catalog_validate(data,size,err,sizeof err):-1; printf("%s\n",!rc?"catalog OK":data?err:"catalog unreadable"); free(data); return rc?1:0; }
    if (!exists(root) && make_dir(root)) { fprintf(stderr,"cannot create state directory\n"); return 1; }
#ifdef _WIN32
    WSADATA ws; if (WSAStartup(MAKEWORD(2,2),&ws)) return 1;
#endif
#ifndef _WIN32
    signal(SIGPIPE,SIG_IGN);
#endif
    signal(SIGINT,stop_signal); signal(SIGTERM,stop_signal);
    Config c={1,1,1,47996};
    if (diagnostic) { char out[1200]; status_json(out,sizeof out,&c); fputs(out,stdout); return 0; }
    /* Fixed port across all roots/configurations. Kernel releases the lock on exit/crash. */
    Socket lock=listener(LOCK_PORT,0,0);
    if (lock==BAD_SOCKET) { fprintf(stderr,"instance guard unavailable on 127.0.0.1:%d; duplicate or port conflict\n",LOCK_PORT); return 3; }
    if (!exists(config_path) && config_save(config_path,&c)) { close_socket(lock); return 1; }
    size_t cfgsize; char *text=read_file(config_path,&cfgsize);
    if (!text || strlen(text)!=cfgsize || config_parse(text,&c)) { fprintf(stderr,"invalid config; stopped\n"); free(text); close_socket(lock); return 1; }
    free(text);
    if (set_demo>=0) { c.demo=set_demo; int rc=config_save(config_path,&c); close_socket(lock); return rc?1:0; }
    if (!c.enabled || exists(disable_path) || exists(stop_path)) { fprintf(stderr,"disabled or STOP present\n"); close_socket(lock); return 0; }
    /* Bound log growth across starts; only our own log is rotated. */
    struct stat logstat;
    if (!stat(log_path,&logstat) && logstat.st_size>1024*1024) {
        char old[1200]; snprintf(old,sizeof old,"%s.1",log_path); remove(old); rename(log_path,old);
    }
    logfile=fopen(log_path,"a");
    if (!logfile) { fprintf(stderr,"cannot open payload.log; stopped\n"); close_socket(lock); return 1; }
    Socket server=listener(c.port,c.allow_lan,1);
    if (server==BAD_SOCKET) { log_line("HTTP bind failed (port %d)",c.port); fclose(logfile); close_socket(lock); return 1; }
    log_line("%s listening on %s:%d; reference catalogue; no game hooks",STORE_VERSION,c.allow_lan?"0.0.0.0":"127.0.0.1",c.port);
    char diag[1200]; status_json(diag,sizeof diag,&c); log_line("%s",diag);
    time_t lastlog=time(NULL); int exitcode=0;
    while (!stopping && !exists(disable_path) && !exists(stop_path)) {
        text=read_file(config_path,&cfgsize); Config fresh;
        if (!text || strlen(text)!=cfgsize || config_parse(text,&fresh)) { free(text); log_line("config invalid during reload; stopped"); exitcode=1; break; }
        free(text);
        if (!fresh.enabled) break;
        if (fresh.port!=c.port || fresh.allow_lan!=c.allow_lan) { log_line("network config changed; restart payload to apply"); break; }
        c=fresh;
        if (time(NULL)-lastlog>=30) { status_json(diag,sizeof diag,&c); log_line("%s",diag); lastlog=time(NULL); }
        fd_set ready; FD_ZERO(&ready); FD_SET(server,&ready); struct timeval delay={1,0};
        int count=select((int)(server+1),&ready,NULL,NULL,&delay);
        if (count<0) { if (stopping) break; log_line("select failed; stopped"); exitcode=1; break; }
        if (count>0) { Socket client=accept(server,NULL,NULL); if (client!=BAD_SOCKET) { handle_client(client,root,&c); close_socket(client); } }
    }
    log_line("stopped; no game mutations to restore"); close_socket(server); close_socket(lock); fclose(logfile);
#ifdef _WIN32
    WSACleanup();
#endif
    return exitcode;
}
