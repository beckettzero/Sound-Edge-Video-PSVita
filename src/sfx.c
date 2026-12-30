// Sonidos de interfaz: PCM estereo 48 kHz generados por sfx.py (sintesis original), mezclados en un puerto propio
#include "sfx.h"
#include "plat.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
static int plat_sfx_ok=-1;
#define FR 256
#define NV 6
static const char*const fn[]={"move1","move2","move3","value","back","select","tab","open","ok","error","boot"};
enum{NF=sizeof fn/sizeof*fn}; static const int first[SX_N]={[SX_MOVE]=0,[SX_VALUE]=3,[SX_BACK]=4,[SX_SELECT]=5,[SX_TAB]=6,[SX_OPEN]=7,[SX_OK]=8,[SX_ERROR]=9,[SX_BOOT]=10};
enum{NS=13}; static const char sd[NS]={'b','a','c','d','e','f','g','h','i','j','k','l','m'}; volatile int sfx_map[SX_N]; volatile int sfx_level=2,sfx_style=3; static int16_t*buf[NS*NF]; static int len[NS*NF];
static pthread_mutex_t M=PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t C=PTHREAD_COND_INITIALIZER; static struct{int on,f,pos,rel;}v[NV];
static void* th(void*u){ plat_thread_prio(PR_AUDIO); static int16_t o[FR*2]; for(;;){
    pthread_mutex_lock(&M); int on; for(;;){ on=0; for(int i=0;i<NV;i++)on|=v[i].on; if(on)break; pthread_cond_wait(&C,&M); }
    int g=sfx_level==2?256:sfx_level==1?115:0; int32_t m[FR*2]; memset(m,0,sizeof m);
    for(int i=0;i<NV;i++)if(v[i].on){ const int16_t*b=buf[v[i].f]+v[i].pos*2; int n=len[v[i].f]-v[i].pos; if(n>FR)n=FR;
      for(int k=0;k<n;k++){ int a=256; if(v[i].rel>0){a=v[i].rel*256/1920; v[i].rel--; if(!v[i].rel){v[i].on=0;n=k;break;}} m[k*2]+=b[k*2]*a>>8; m[k*2+1]+=b[k*2+1]*a>>8; }
      v[i].pos+=n; if(v[i].pos>=len[v[i].f])v[i].on=0; }
    pthread_mutex_unlock(&M);
    for(int k=0;k<FR*2;k++){ int s=m[k]*g/256; o[k]=s>32767?32767:s<-32768?-32768:s; }
    plat_sfx_out(o); } return NULL; }
static void load(int i){ if(buf[i])return; char n[64],p[300]; snprintf(n,64,"sfx/%c/%s.pcm",sd[i/NF],fn[i%NF]); PF*f=pf_open(plat_asset(n,p,300),0); if(!f)return; int64_t z=pf_size(f); int16_t*b; if(z>0&&z<4*1024*1024&&(b=malloc(z))){ int r=pf_read(f,b,z); buf[i]=b; __sync_synchronize(); len[i]=r>0?r/4:0; } pf_close(f); }
static int theme(int id){ int m=sfx_map[id]; if(m==NS+1)return -1; m=m>0?m-1:sfx_style; return m<0||m>=NS?0:m; }
static volatile int ready,want; static volatile int prog;
static int need(void){ for(int id=1;id<SX_N;id++){ int t=theme(id); if(t<0)continue; int k=t*NF+first[id],m=id==SX_MOVE?3:1; for(int j=0;j<m;j++)if(!buf[k+j])return k+j; } return -1; }
static void* loader(void*u){ plat_thread_prio(PR_BG); static char tried[NS*NF]; for(;;){ int k; while((k=need())>=0&&!tried[k]){ load(k); if(!buf[k])tried[k]=1; prog++; } ready=1; int w=want; if(w){ want=0; sfx_play(w); } plat_sleep_us(k>=0&&!tried[k]?1000:30000); } return NULL; }
void sfx_init(void){ int b=theme(SX_BOOT); if(b>=0)load(b*NF+first[SX_BOOT]); static pthread_t t,l; if((plat_sfx_ok=plat_sfx_start(FR))>=0){plat_thread(&t,th,NULL,64*1024);plat_thread(&l,loader,NULL,64*1024);} }
void sfx_play(int id){ if(id<=0||id>=SX_N||!sfx_level)return; static unsigned last,seed=7; int f=first[id];
  if(id==SX_MOVE){ seed=seed*1103515245u+12345u; f=(last+1+(seed>>16)%2)%3; last=f; }   // alterna tres variantes para que no suene a maquina
  int k=f; int tm=theme(id); if(tm<0)return; f+=tm*NF; if(!len[f]){ if(!buf[f])want=id; return; } pthread_mutex_lock(&M); int b=-1; for(int i=0;i<NV;i++){ if(v[i].on&&v[i].f%NF<=3&&k<=3&&!v[i].rel)v[i].rel=1920; if(v[i].on&&v[i].f==f&&!v[i].rel)v[i].rel=1920; if(!v[i].on&&b<0)b=i; }
  if(b<0){b=0;for(int i=1;i<NV;i++)if(v[i].pos>v[b].pos)b=i;} v[b].on=1;v[b].f=f;v[b].pos=0;v[b].rel=0; pthread_cond_signal(&C); pthread_mutex_unlock(&M); }
// Arranque: la intro espera a sfx_ready y se dibuja con los tiempos del propio sonido
int sfx_ready(void){ return ready||plat_sfx_ok<0; } float sfx_progress(void){ return sfx_ready()?1:prog/12.f>.95f?.95f:prog/12.f; }
static int bootk(void){ int t=theme(SX_BOOT); if(t<0||!sfx_level)return -1; t=t*NF+first[SX_BOOT]; return len[t]?t:-1; }
float sfx_boot_env(float t){ int k=bootk(),p=t*48000; if(k<0||p<0||p+960>len[k])return 0; float s=0; const int16_t*b=buf[k]+p*2; for(int i=0;i<960;i+=8)s+=(float)b[i*2]*b[i*2]+(float)b[i*2+1]*b[i*2+1]; return sqrtf(s/240); }
float sfx_boot_shape(float*peak,float*tail){ int k=bootk(); if(k<0)return 0; float m=0,tp=0,d=len[k]/48000.f; for(float t=0;t<d;t+=.05f){float e=sfx_boot_env(t);if(e>m){m=e;tp=t;}} float te=tp; for(float t=tp;t<d;t+=.05f)if(sfx_boot_env(t)>m*.28f)te=t; *peak=tp;*tail=te; return m; }
