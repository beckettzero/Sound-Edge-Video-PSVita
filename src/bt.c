#include "bt.h"
#include "plat.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#define NB 16
typedef struct { unsigned char mac[6]; unsigned short u0; uint32_t cls,u1,u2; uint16_t vid,pid; uint32_t u3,u4; char name[128]; unsigned char u5[0x60]; } Reg;   // SceBtRegisteredInfo
_Static_assert(sizeof(Reg)==0x100,"registro de Bluetooth");
#ifdef __vita__
#include <psp2/kernel/modulemgr.h>
#include "../plugin/btayuda.h"
int sceBtGetConfiguration(void); int sceBtGetConnectingInfo(uint32_t,uint32_t); int sceBtGetRegisteredInfo(int,int,void*,SceSize); int sceBtStartConnect(uint32_t,uint32_t); int sceBtStartDisconnect(uint32_t,uint32_t);
SceUID taiLoadStartKernelModuleForUser(const char*path,void*args);
// Primero directo. Si la consola niega el permiso a la app, se carga el ayudante de nucleo (solo pasa las llamadas) hasta reiniciar.
static BtAyuda H; static int help;   // 0 directo, 1 ayudante, -1 no hay forma
static int denied(int r){ return r<0&&((unsigned)r>>16)!=0x802F; }
static int helper(int why){ static const char U[]="app0:module/btapp.suprx",K[]="ux0:app/NWAV00001/module/btnucleo.skprx"; if(help)return help>0; plat_log("bt directo no: %08X",why); int st=0; BtAyuda*p=&H; memset(&H,0,sizeof H);
  SceUID m=sceKernelLoadStartModule(U,sizeof p,&p,0,NULL,&st); if(m<0){ struct{SceSize size;SceUID pid;SceSize args;void*argp;int flags;}a={0}; a.size=sizeof a; int k=taiLoadStartKernelModuleForUser(K,&a); plat_log("bt nucleo %08X",k); if(k>=0)m=sceKernelLoadStartModule(U,sizeof p,&p,0,NULL,&st); }
  help=m>=0&&H.cfg?1:-1; plat_log("bt ayudante %08X %d",m,help); return help>0; }
#define TRY(d,h) int r=help>0?(h):help<0?-1:(d); if(help==0&&denied(r)&&helper(r))r=(h); return r
static int x_cfg(void){ TRY(sceBtGetConfiguration(),H.cfg()); }
static int x_state(uint32_t a,uint32_t b){ TRY(sceBtGetConnectingInfo(a,b),H.state(a,b)); }
static int x_reg(Reg*o,int n){ TRY(sceBtGetRegisteredInfo(0,0,o,n),H.reg(o,n)); }
static int x_conn(uint32_t a,uint32_t b){ TRY(sceBtStartConnect(a,b),H.conn(a,b)); }
static int x_drop(uint32_t a,uint32_t b){ TRY(sceBtStartDisconnect(a,b),H.drop(a,b)); }
#else
// Simulador: NW_BT=aparatos al alcance por numero ("02"), NW_BTON=segundo en que se enciende el Bluetooth, NW_BTC=ya conectado
static int fs[4]={1,1,1,1}; static int64_t ft[4]; static int64_t t0;
static double el(void){ if(!t0)t0=plat_us(); return (plat_us()-t0)/1e6; }
static int near_(int i){ const char*e=getenv("NW_BT"); return e&&strchr(e,'0'+i); }
static int x_cfg(void){ const char*e=getenv("NW_BTON"); return !getenv("NW_BT")||(e&&el()<atof(e))?0:9; }
static int x_reg(Reg*o,int n){ static const char*nm[]={"Headphones 01","Speaker Mini","Wireless Controller","Buds Edge"}; memset(o,0,sizeof(Reg)*n); static int c; if(!c){ c=1; const char*e=getenv("NW_BTC"); if(e)fs[atoi(e)]=5; } for(int i=0;i<4&&i<n;i++){ o[i].mac[0]=i+1; o[i].cls=i==2?0x2508:0x240404; strcpy(o[i].name,nm[i]); } return 4; }
static int x_state(uint32_t a,uint32_t b){ int i=(a&255)-1; if(fs[i]==2&&plat_us()-ft[i]>1500000)fs[i]=near_(i)?5:1; return fs[i]; }
static int x_conn(uint32_t a,uint32_t b){ int i=(a&255)-1; fs[i]=2; ft[i]=plat_us(); return 0; }
static int x_drop(uint32_t a,uint32_t b){ fs[(a&255)-1]=1; return 0; }
#endif
static pthread_mutex_t M=PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t C=PTHREAD_COND_INITIALIZER;
static BtDev L[NB]; static int nL,loaded; static BtStat S={-1,BT_IDLE,0,-1,0,""}; static volatile int first,opened,cmd,want; static uint32_t c0,c1;
static void fpath(char*p,int n){ snprintf(p,n,"%s/bluetooth.txt",plat_root()); }
static void save_(void){ char p[300]; fpath(p,300); FILE*f=fopen(p,"w"); if(!f)return; for(int i=0;i<nL;i++)fprintf(f,"%08X %04X %d %d %s\n",L[i].m0,L[i].m1,L[i].on,L[i].audio,L[i].name); fclose(f); }
static void load_(void){ if(loaded)return; loaded=1; char p[300],b[200]; fpath(p,300); FILE*f=fopen(p,"r"); if(!f)return; while(nL<NB&&fgets(b,200,f)){ BtDev d; memset(&d,0,sizeof d); int k=0; if(sscanf(b,"%x %x %d %d %n",&d.m0,&d.m1,&d.on,&d.audio,&k)<4||!k)continue; b[strcspn(b,"\r\n")]=0; snprintf(d.name,sizeof d.name,"%s",b+k); d.state=1; L[nL++]=d; } fclose(f); }
static void phase(int p,int cur,int err){ pthread_mutex_lock(&M); S.phase=p; S.cur=cur; S.err=err; if(cur>=0&&cur<nL)snprintf(S.name,sizeof S.name,"%s",L[cur].name); else S.name[0]=0; S.seq++; pthread_mutex_unlock(&M); static const char*const n[]={"quieto","apagado","buscando","conectado","ninguno","error"}; plat_log("bt %s %d %08X",n[p],cur,err); }
static int find_(uint32_t a,uint32_t b){ for(int i=0;i<nL;i++)if(L[i].m0==a&&L[i].m1==b)return i; return -1; }
static void cut8(char*s){ int n=strlen(s); while(n&&((unsigned char)s[n-1]&0xC0)==0x80)n--; if(n){ unsigned char c=s[n-1]; int need=c>=0xF0?4:c>=0xE0?3:c>=0xC0?2:1; if((int)strlen(s)-(n-1)<need)s[n-1]=0; } }
// Junta lo vinculado en la consola con el orden guardado; lo que se desvinculo sale de la lista
static int refresh(void){ static Reg R[8]; memset(R,0,sizeof R); int n=x_reg(R,8); if(n<0)return n; if(n>8)n=8; int st[8]; uint32_t a[8],b[8]; for(int i=0;i<n;i++){ unsigned char*m=R[i].mac; a[i]=(uint32_t)m[3]<<24|m[2]<<16|m[1]<<8|m[0]; b[i]=m[5]<<8|m[4]; st[i]=x_state(a[i],b[i]); }
  pthread_mutex_lock(&M); int ch=0; for(int i=0;i<nL;i++)L[i].here=0;
  for(int i=0;i<n;i++){ int k=find_(a[i],b[i]); if(k<0){ if(nL>=NB)continue; k=nL++; memset(&L[k],0,sizeof L[k]); L[k].m0=a[i]; L[k].m1=b[i]; L[k].audio=L[k].on=!R[i].cls||(R[i].cls>>8&31)==4; ch=1; }
    char nm[72]; snprintf(nm,72,"%.71s",R[i].name); cut8(nm); for(char*c=nm;*c;c++)if((unsigned char)*c<32)*c=' '; if(!nm[0])snprintf(nm,72,"%04X%08X",b[i],a[i]); if(strcmp(nm,L[k].name)){ strcpy(L[k].name,nm); ch=1; } L[k].here=1; L[k].state=st[i]; }
  int j=0; for(int i=0;i<nL;i++)if(L[i].here)L[j++]=L[i]; if(j!=nL){ nL=j; ch=1; } if(ch)save_(); pthread_mutex_unlock(&M); return n; }
static int radio(void){ int r=x_cfg(); int v=r<0?-1:r?1:0; pthread_mutex_lock(&M); S.radio=v; pthread_mutex_unlock(&M); return r; }
static void setst(uint32_t a,uint32_t b,int st){ pthread_mutex_lock(&M); int k=find_(a,b); if(k>=0)L[k].state=st; pthread_mutex_unlock(&M); }
// 1 conectado, 0 no respondio, <0 error, 2 cancelado o Bluetooth apagado
static int join_(uint32_t a,uint32_t b){ int r=0; for(int i=0;i<8;i++){ r=x_conn(a,b); if((unsigned)r!=0x802F0204u)break; for(int j=0;j<5;j++){ if(cmd)return 2; plat_sleep_us(200000); } }
  if((unsigned)r==0x802F020Au){ setst(a,b,5); return 1; } if(r<0)return r;
  int64_t t=plat_us(); setst(a,b,2); for(;;){ plat_sleep_us(200000); int s=x_state(a,b); double e=(plat_us()-t)/1e6; if(BT_ON(s)){ setst(a,b,s); return 1; } if(cmd||x_cfg()==0){ x_drop(a,b); setst(a,b,1); return 2; } if(s==1&&e>1.2){ setst(a,b,1); return 0; } if(e>14){ x_drop(a,b); setst(a,b,1); plat_sleep_us(500000); return 0; } } }
static void search_(void){ int n=refresh(); if(n<0){ want=0; phase(BT_FAIL,-1,n); return; } int err=0,any=0;
  BtDev l[NB]; int c=bt_list(l,NB); for(int i=0;i<c;i++)if(l[i].on&&BT_ON(l[i].state)){ want=0; phase(BT_OK,i,0); return; }
  for(int round=0;round<2;round++){ for(int i=0;i<c;i++){ if(!l[i].on)continue; any=1; phase(BT_SEARCH,i,0); int r=join_(l[i].m0,l[i].m1); plat_log("bt intento %d: %d %08X",i,round,r); if(r==1){ want=0; phase(BT_OK,i,0); return; } if(r==2){ if(cmd)want=0; phase(BT_IDLE,-1,0); return; } if(r<0)err=r; if(first)break; }
    if(!any)break; for(int j=0;j<10&&!cmd;j++)plat_sleep_us(200000); if(cmd){ want=0; phase(BT_IDLE,-1,0); return; } }
  want=0; phase(BT_NONE,-1,err); }
static void* th(void*u){ plat_thread_prio(PR_BG); for(;;){ pthread_mutex_lock(&M); while(!cmd&&!want&&!opened)pthread_cond_wait(&C,&M); int c=cmd; cmd=0; uint32_t a=c0,b=c1; pthread_mutex_unlock(&M);
    if(!plat_front()&&!c){ plat_sleep_us(500000); continue; }
    int r=radio();
    if(c==BTC_STOP){ want=0; phase(BT_IDLE,-1,0); } else if(c==BTC_SEARCH)want=1;
    else if(c==BTC_DROP&&r>0){ x_drop(a,b); for(int i=0;i<15&&BT_ON(x_state(a,b));i++)plat_sleep_us(200000); refresh(); phase(BT_IDLE,-1,0); }
    else if(c==BTC_CONNECT&&r>0){ want=0; pthread_mutex_lock(&M); int k=find_(a,b); pthread_mutex_unlock(&M); phase(BT_SEARCH,k,0); int q=join_(a,b); plat_log("bt elegido %08X",q); phase(q==1?BT_OK:q==2?BT_IDLE:q<0?BT_FAIL:BT_NONE,k,q<0?q:0); }
    if(r<0){ if(want||c){ want=0; phase(BT_FAIL,-1,r); } }
    else if(r==0){ if(want&&S.phase!=BT_WAIT)phase(BT_WAIT,-1,0); }
    else if(want)search_(); else if(opened&&!cmd)refresh();
    if(!cmd)plat_sleep_us(want?700000:500000); } return NULL; }
static void go(void){ static int on; if(on)return; on=1; load_(); static pthread_t t; plat_thread(&t,th,NULL,64*1024); }
void bt_mode(int f){ first=f; }
void bt_open(int on){ if(on)go(); pthread_mutex_lock(&M); opened=on; pthread_cond_signal(&C); pthread_mutex_unlock(&M); }
void bt_cmd(int c,int i){ if(c==BTC_STOP&&!loaded)return; go(); pthread_mutex_lock(&M); if(c==BTC_CONNECT||c==BTC_DROP){ if(i<0||i>=nL){ pthread_mutex_unlock(&M); return; } c0=L[i].m0; c1=L[i].m1; } cmd=c; pthread_cond_signal(&C); pthread_mutex_unlock(&M); }
void bt_stat(BtStat*s){ pthread_mutex_lock(&M); *s=S; pthread_mutex_unlock(&M); }
int bt_list(BtDev*o,int max){ pthread_mutex_lock(&M); int n=nL<max?nL:max; memcpy(o,L,n*sizeof*o); pthread_mutex_unlock(&M); return n; }
void bt_move(int i,int d){ pthread_mutex_lock(&M); int j=i+d; if(i>=0&&i<nL&&j>=0&&j<nL){ BtDev t=L[i]; L[i]=L[j]; L[j]=t; save_(); } pthread_mutex_unlock(&M); }
void bt_toggle(int i){ pthread_mutex_lock(&M); if(i>=0&&i<nL){ L[i].on^=1; save_(); } pthread_mutex_unlock(&M); }
