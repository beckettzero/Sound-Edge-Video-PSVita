// Sonidos de interfaz: PCM estereo 48 kHz generados por sfx.py (sintesis original), mezclados en un puerto propio
#include "sfx.h"
#include "plat.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define FR 256
#define NV 6
static const char*const fn[]={"move1","move2","move3","value","back","select","tab","open","ok","error","boot"};
enum{NF=sizeof fn/sizeof*fn}; static const int first[SX_N]={[SX_MOVE]=0,[SX_VALUE]=3,[SX_BACK]=4,[SX_SELECT]=5,[SX_TAB]=6,[SX_OPEN]=7,[SX_OK]=8,[SX_ERROR]=9,[SX_BOOT]=10};
enum{NS=8}; static const char sd[NS]={'b','a','c','d','e','f','g','h'}; volatile int sfx_map[SX_N]; volatile int sfx_level=2,sfx_style=3; static int16_t*buf[NS*NF]; static int len[NS*NF];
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
static int theme(int id){ int m=sfx_map[id]; if(m==9)return -1; m=m>0?m-1:sfx_style; return m<0||m>=NS?0:m; }
static void* loader(void*u){ plat_thread_prio(PR_BG); int s=sfx_style<0||sfx_style>=NS?0:sfx_style; for(int i=0;i<NF;i++)load(s*NF+i); for(int i=0;i<NS*NF;i++)load(i); return NULL; }
void sfx_init(void){ int b=theme(SX_BOOT); if(b>=0)load(b*NF+first[SX_BOOT]); static pthread_t t,l; if(plat_sfx_start(FR)>=0){plat_thread(&t,th,NULL,64*1024);plat_thread(&l,loader,NULL,64*1024);} }
void sfx_play(int id){ if(id<=0||id>=SX_N||!sfx_level)return; static unsigned last,seed=7; int f=first[id];
  if(id==SX_MOVE){ seed=seed*1103515245u+12345u; f=(last+1+(seed>>16)%2)%3; last=f; }   // alterna tres variantes para que no suene a maquina
  int k=f; int tm=theme(id); if(tm<0)return; f+=tm*NF; if(!len[f])return; pthread_mutex_lock(&M); int b=-1; for(int i=0;i<NV;i++){ if(v[i].on&&v[i].f%NF<=3&&k<=3&&!v[i].rel)v[i].rel=1920; if(v[i].on&&v[i].f==f&&!v[i].rel)v[i].rel=1920; if(!v[i].on&&b<0)b=i; }
  if(b<0){b=0;for(int i=1;i<NV;i++)if(v[i].pos>v[b].pos)b=i;} v[b].on=1;v[b].f=f;v[b].pos=0;v[b].rel=0; pthread_cond_signal(&C); pthread_mutex_unlock(&M); }
