#include "net.h"
#include "media.h"
#include "lang.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
// ---------- sockets: todos sin bloqueo, para poder cancelar y poner limites de tiempo
#ifdef __vita__
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>
typedef SceNetSockaddrIn Sin;
static int again(int r){ return r==(int)SCE_NET_ERROR_EAGAIN||r==(int)SCE_NET_ERROR_EINPROGRESS||r==(int)SCE_NET_ERROR_EALREADY||r==(int)SCE_NET_ERROR_EWOULDBLOCK; }
static int net_init(void){ static int ok; if(ok)return 1; sceSysmoduleLoadModule(SCE_SYSMODULE_NET); static char mem[1024*1024]; SceNetInitParam p={mem,sizeof mem,0}; int r=sceNetInit(&p); if(r<0&&r!=(int)SCE_NET_ERROR_EEXIST&&sceNetShowNetstat()==(int)SCE_NET_ERROR_ENOTINIT)return 0; sceNetCtlInit(); return ok=1; }
int net_up(char*ip,int n){ if(ip&&n)ip[0]=0; if(!net_init())return 0; int st=0; if(sceNetCtlInetGetState(&st)<0||st!=SCE_NETCTL_STATE_CONNECTED)return 0; SceNetCtlInfo i; memset(&i,0,sizeof i); if(sceNetCtlInetGetInfo(SCE_NETCTL_INFO_GET_IP_ADDRESS,&i)<0)return 0; if(ip)snprintf(ip,n,"%s",i.ip_address); return i.ip_address[0]!=0; }
static int s_new(void){ int s=sceNetSocket("soundedge",SCE_NET_AF_INET,SCE_NET_SOCK_STREAM,0); if(s<0)return -1; int v=1; sceNetSetsockopt(s,SCE_NET_SOL_SOCKET,SCE_NET_SO_NBIO,&v,sizeof v); sceNetSetsockopt(s,SCE_NET_IPPROTO_TCP,SCE_NET_TCP_NODELAY,&v,sizeof v); return s; }
static void s_buf(int s){ int v=128*1024; sceNetSetsockopt(s,SCE_NET_SOL_SOCKET,SCE_NET_SO_RCVBUF,&v,sizeof v); }
static void s_close(int s){ if(s>=0)sceNetSocketClose(s); }
static int s_conn1(int s,Sin*a){ int r=sceNetConnect(s,(SceNetSockaddr*)a,sizeof*a); return r>=0||r==(int)SCE_NET_ERROR_EISCONN?1:again(r)?0:-1; }
static int s_recv1(int s,void*b,int n){ int r=sceNetRecv(s,b,n,0); return r>=0?r:again(r)?-2:-1; }
static int s_send1(int s,const void*b,int n){ int r=sceNetSend(s,b,n,0); return r>=0?r:again(r)?-2:-1; }
static int s_listen(int port){ int s=s_new(); if(s<0)return -1; int v=1; sceNetSetsockopt(s,SCE_NET_SOL_SOCKET,SCE_NET_SO_REUSEADDR,&v,sizeof v); Sin a; memset(&a,0,sizeof a); a.sin_family=SCE_NET_AF_INET; a.sin_port=sceNetHtons(port); a.sin_addr.s_addr=0; if(sceNetBind(s,(SceNetSockaddr*)&a,sizeof a)<0||sceNetListen(s,4)<0){ s_close(s); return -1; } return s; }
static int s_accept1(int s,uint32_t*ip){ Sin a; unsigned l=sizeof a; int r=sceNetAccept(s,(SceNetSockaddr*)&a,&l); if(r<0)return -1; if(ip)*ip=a.sin_addr.s_addr; int v=1; sceNetSetsockopt(r,SCE_NET_SOL_SOCKET,SCE_NET_SO_NBIO,&v,sizeof v); return r; }
static int s_name(int s,uint32_t*ip){ Sin a; unsigned l=sizeof a; memset(&a,0,sizeof a); sceNetGetsockname(s,(SceNetSockaddr*)&a,&l); if(ip)*ip=a.sin_addr.s_addr; return sceNetNtohs(a.sin_port); }
static int resolve(const char*h,uint32_t*ip){ SceNetInAddr a; if(sceNetInetPton(SCE_NET_AF_INET,h,&a)>0){*ip=a.s_addr;return 1;} int r=sceNetResolverCreate("soundedge",NULL,0); if(r<0)return 0; int k=sceNetResolverStartNtoa(r,h,&a,2000000,2,0); sceNetResolverDestroy(r); if(k<0)return 0; *ip=a.s_addr; return 1; }
static void s_addr(Sin*a,uint32_t ip,int port){ memset(a,0,sizeof*a); a->sin_family=SCE_NET_AF_INET; a->sin_port=sceNetHtons(port); a->sin_addr.s_addr=ip; }
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
typedef struct sockaddr_in Sin;
static int again(void){ return errno==EAGAIN||errno==EWOULDBLOCK||errno==EINPROGRESS||errno==EALREADY; }
int net_up(char*ip,int n){ if(getenv("NW_NOWIFI"))return 0; if(ip)snprintf(ip,n,"%s",getenv("NW_IP")?getenv("NW_IP"):"127.0.0.1"); return 1; }
static int s_new(void){ int s=socket(AF_INET,SOCK_STREAM,0); if(s<0)return -1; fcntl(s,F_SETFL,O_NONBLOCK); int v=1; setsockopt(s,IPPROTO_TCP,TCP_NODELAY,&v,sizeof v); return s; }
static void s_buf(int s){} static void s_close(int s){ if(s>=0)close(s); }
static int s_conn1(int s,Sin*a){ int r=connect(s,(struct sockaddr*)a,sizeof*a); return !r||errno==EISCONN?1:again()?0:-1; }
static int s_recv1(int s,void*b,int n){ int r=recv(s,b,n,0); return r>=0?r:again()?-2:-1; }
static int s_send1(int s,const void*b,int n){ int r=send(s,b,n,MSG_NOSIGNAL); return r>=0?r:again()?-2:-1; }
static int s_listen(int port){ int s=s_new(),v=1; setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&v,sizeof v); Sin a; memset(&a,0,sizeof a); a.sin_family=AF_INET; a.sin_port=htons(port); if(bind(s,(struct sockaddr*)&a,sizeof a)<0||listen(s,4)<0){ s_close(s); return -1; } return s; }
static int s_accept1(int s,uint32_t*ip){ Sin a; socklen_t l=sizeof a; int r=accept(s,(struct sockaddr*)&a,&l); if(r<0)return -1; if(ip)*ip=a.sin_addr.s_addr; fcntl(r,F_SETFL,O_NONBLOCK); return r; }
static int s_name(int s,uint32_t*ip){ Sin a; socklen_t l=sizeof a; memset(&a,0,sizeof a); getsockname(s,(struct sockaddr*)&a,&l); if(ip)*ip=a.sin_addr.s_addr; return ntohs(a.sin_port); }
static int resolve(const char*h,uint32_t*ip){ struct addrinfo q={0},*r=NULL; q.ai_family=AF_INET; if(getaddrinfo(h,NULL,&q,&r)||!r)return 0; *ip=((Sin*)r->ai_addr)->sin_addr.s_addr; freeaddrinfo(r); return 1; }
static void s_addr(Sin*a,uint32_t ip,int port){ memset(a,0,sizeof*a); a->sin_family=AF_INET; a->sin_port=htons(port); a->sin_addr.s_addr=ip; }
#endif
#define T_NET 8000000
static int stopped(volatile int*ab){ return ab&&*ab; }
static int s_connect(uint32_t ip,int port,volatile int*ab){ int s=s_new(); if(s<0)return -1; s_buf(s); Sin a; s_addr(&a,ip,port); int64_t t=plat_us(); int r; while(!(r=s_conn1(s,&a))&&!stopped(ab)&&plat_us()-t<6000000)plat_sleep_us(10000); if(r!=1){ s_close(s); return -1; } return s; }
static int s_recv(int s,void*b,int n,volatile int*ab,int64_t lim){ int64_t t=plat_us(); for(;;){ int r=s_recv1(s,b,n); if(r!=-2)return r; if(stopped(ab)||plat_us()-t>lim)return -1; plat_sleep_us(2000); } }
static int s_send(int s,const void*b,int n,volatile int*ab){ int k=0; int64_t t=plat_us(); while(k<n){ int r=s_send1(s,(const char*)b+k,n-k); if(r>0){ k+=r; t=plat_us(); continue; } if(r!=-2||stopped(ab)||plat_us()-t>T_NET*2)return -1; plat_sleep_us(2000); } return n; }
// Conexion de control: lectura por lineas
typedef struct { int s; char b[2048]; int h,n; volatile int*ab; } Ctl;
static int c_line(Ctl*c,char*o,int m,int64_t lim){ int k=0; int64_t t0=plat_us(); for(;;){ if(c->h>=c->n){ int64_t left=lim-(plat_us()-t0); if(left<=0)return -1; int r=s_recv(c->s,c->b,sizeof c->b,c->ab,left); if(r<=0)return -1; c->h=0;c->n=r; } char q=c->b[c->h++]; if(q=='\n'){ if(k&&o[k-1]=='\r')k--; o[k]=0; return k; } if(k<m-1)o[k++]=q; } }

// ---------- servidores guardados
FtpSrv srvs[MAXSRV]; int nsrv; volatile int net_cancel;
static char lasterr[160]; const char* net_err(void){ return lasterr[0]?lasterr:"No se pudo conectar"; }
static void fail(const char*s){ snprintf(lasterr,160,"%s",s); }
int is_ftp(const char*p){ return !strncmp(p,"ftp://",6); }
int net_find(const char*n,int l){ for(int i=0;i<nsrv;i++)if((int)strlen(srvs[i].n)==l&&!strncmp(srvs[i].n,n,l))return i; return -1; }
static void fpath(char*p){ snprintf(p,300,"%s/ftp.txt",plat_root()); }
void net_save(void){ char p[300],b[1400]; fpath(p); PF*f=pf_open(p,1); if(!f)return; for(int i=0;i<nsrv;i++){ FtpSrv*s=&srvs[i]; int n=snprintf(b,sizeof b,"%s\t%s\t%s\t%s\t%s\n",s->n,s->host,s->port,s->user,s->pass); pf_write(f,b,n); } pf_close(f); }
void net_load(void){ char p[300]; fpath(p); PF*f=pf_open(p,0); if(!f)return; int64_t z=pf_size(f); char*b=z>0&&z<65536?malloc(z+1):NULL; if(b){ int n=pf_read(f,b,z); b[n<0?0:n]=0; char*l=b; nsrv=0; while(*l&&nsrv<MAXSRV){ char*e=strchr(l,'\n'); if(e)*e=0; char*c[5]={l,"","","",""}; for(int i=1;i<5;i++){ char*t=strchr(c[i-1],'\t'); if(!t)break; *t=0; c[i]=t+1; } char*r=strchr(c[4],'\r'); if(r)*r=0; if(c[0][0]&&c[1][0]){ FtpSrv*s=&srvs[nsrv++]; snprintf(s->n,256,"%s",c[0]);snprintf(s->host,256,"%s",c[1]);snprintf(s->port,256,"%s",c[2]);snprintf(s->user,256,"%s",c[3]);snprintf(s->pass,256,"%s",c[4]); } if(!e)break; l=e+1; } free(b); } pf_close(f); }

// ---------- cliente
typedef struct { Ctl c; uint32_t ip; int srv; } Ftp;
static int f_reply(Ftp*f,char*o,int m,int64_t lim){ char l[600]; if(c_line(&f->c,l,600,lim)<0)return -1; int code=atoi(l); if(l[0]&&l[1]&&l[2]&&l[3]=='-'){ char e[5]; snprintf(e,5,"%.3s ",l); char q[600]; do if(c_line(&f->c,q,600,lim)<0)return -1; while(strncmp(q,e,4)); snprintf(l,600,"%s",q); } if(o)snprintf(o,m,"%s",l); return code; }
static int f_cmd(Ftp*f,char*o,int m,const char*fm,...){ char b[PL+32]; va_list a; va_start(a,fm); int n=vsnprintf(b,sizeof b-2,fm,a); va_end(a); if(n<0||n>(int)sizeof b-3)return -1; for(int i=0;i<n;i++)if(b[i]=='\r'||b[i]=='\n')return -1; b[n++]='\r';b[n++]='\n'; if(s_send(f->c.s,b,n,f->c.ab)<0)return -1; return f_reply(f,o,m,T_NET); }
static void f_close(Ftp*f){ s_close(f->c.s); f->c.s=-1; f->c.h=f->c.n=0; }
static int f_login(Ftp*f,int k,volatile int*ab){
  memset(f,0,sizeof*f); f->c.s=-1; f->c.ab=ab; f->srv=k; if(k<0||k>=nsrv){ fail("Ese servidor ya no está guardado"); return 0; } FtpSrv s=srvs[k];
  if(!net_up(NULL,0)){ fail("Conecta la Vita al wifi"); return 0; }
  if(!resolve(s.host,&f->ip)){ fail("No se encontró esa dirección"); return 0; }
  int port=atoi(s.port); f->c.s=s_connect(f->ip,port>0&&port<65536?port:21,ab); if(f->c.s<0){ fail("El servidor no responde"); return 0; }
  int r=f_reply(f,NULL,0,T_NET); if(r!=220){ fail("El servidor no responde"); f_close(f); return 0; }
  r=f_cmd(f,NULL,0,"USER %s",s.user[0]?s.user:"anonymous"); if(r==331)r=f_cmd(f,NULL,0,"PASS %s",s.user[0]||s.pass[0]?s.pass:"soundedge@vita");
  if(r!=230&&r!=202){ fail(r<0?"El servidor no responde":"Usuario o clave incorrectos"); f_close(f); return 0; }
  f_cmd(f,NULL,0,"OPTS UTF8 ON"); if(f_cmd(f,NULL,0,"TYPE I")<0){ fail("El servidor no responde"); f_close(f); return 0; } return 1; }
static int f_pasv(Ftp*f){ char l[600]; int port=0,r=f_cmd(f,l,600,"PASV"); if(r==227){ char*p=strchr(l,'('); if(!p){ p=l+3; while(*p&&(*p<'0'||*p>'9'))p++; } else p++; int v[6]; if(sscanf(p,"%d,%d,%d,%d,%d,%d",v,v+1,v+2,v+3,v+4,v+5)==6)port=(v[4]&255)<<8|(v[5]&255); }
  else if(r>0){ r=f_cmd(f,l,600,"EPSV"); char*p=strstr(l,"|||"); if(r==229&&p)port=atoi(p+3); } return port?s_connect(f->ip,port,f->c.ab):-1; }
// "ftp://nombre/a/b" -> servidor y ruta "/a/b"
static int split(const char*p,const char**rest){ const char*n=p+6,*e=strchr(n,'/'); *rest=e?e:"/"; return net_find(n,e?(int)(e-n):(int)strlen(n)); }

// Ultimo listado: sirve para saber si hay portada o subtitulos sin volver a preguntar
static pthread_mutex_t LM=PTHREAD_MUTEX_INITIALIZER; static Ftp L={{-1}}; static char ldir[PL]; static char**ln; static int nl,cl;
static pthread_mutex_t NM=PTHREAD_MUTEX_INITIALIZER;
static void names_clear(void){ for(int i=0;i<nl;i++)free(ln[i]); nl=0; ldir[0]=0; }
static void name_add(const char*s){ if(nl==cl){ int c=cl?cl*2:128; char**q=realloc(ln,c*sizeof*q); if(!q)return; ln=q; cl=c; } char*d=strdup(s); if(d)ln[nl++]=d; }
void ftp_forget(void){ pthread_mutex_lock(&LM); f_close(&L); pthread_mutex_unlock(&LM); }
static int parse(char*l,int ml,char**name,int*dir,int64_t*sz){ *sz=0;*dir=0;
  if(ml){ char*sp=strchr(l,' '); if(!sp)return 0; *sp=0; *name=sp+1; for(char*c=l;*c;c++)if(*c>='A'&&*c<='Z')*c+=32; char*t=strstr(l,"type="); if(!t)return 0; if(!strncmp(t+5,"dir",3))*dir=1; else if(strncmp(t+5,"file",4))return 0; char*z=strstr(l,"size="); if(z)*sz=strtoll(z+5,NULL,10); return 1; }
  if(l[0]>='0'&&l[0]<='9'){ char d[24],h[24],s[40]; int n=0; if(sscanf(l,"%23s %23s %39s %n",d,h,s,&n)<3||!n)return 0; *dir=!strcmp(s,"<DIR>"); *sz=*dir?0:strtoll(s,NULL,10); *name=l+n; return 1; }  // estilo Windows
  if(l[0]!='-'&&l[0]!='d'&&l[0]!='l')return 0; char*p=l; for(int i=0;i<8;i++){ if(i==4)*sz=strtoll(p,NULL,10); while(*p&&*p!=' ')p++; while(*p==' ')p++; if(!*p)return 0; } *dir=l[0]=='d'; *name=p; if(l[0]=='l'){ char*a=strstr(p," -> "); if(a)*a=0; const char*e=ext_of(p); *dir=!is_audio(p)&&!is_video(p)&&!*e; } return 1; }
static int list1(const char*dir,ListCb cb,void*u){ const char*rest; int k=split(dir,&rest); char l[1200];
  int fresh=0; if(L.c.s<0||L.srv!=k){ f_close(&L); if(!f_login(&L,k,&net_cancel))return -1; fresh=1; } L.c.ab=&net_cancel;
  int r=f_cmd(&L,l,600,"CWD %s",rest); if(r<0&&!fresh){ f_close(&L); if(!f_login(&L,k,&net_cancel))return -1; r=f_cmd(&L,l,600,"CWD %s",rest); }
  if(r<0){ f_close(&L); fail("El servidor no responde"); return -1; } if(r/100!=2){ fail("No se pudo abrir esa carpeta"); return -1; }
  int ml=1; for(;;){ int d=f_pasv(&L); if(d<0){ f_close(&L); fail("El servidor no responde"); return -1; } r=f_cmd(&L,l,600,ml?"MLSD":"LIST"); if(r!=150&&r!=125){ s_close(d); if(r>=500&&ml){ ml=0; continue; } if(r==226||r==450||r==550)return 0; f_close(&L); fail("No se pudo abrir esa carpeta"); return -1; }
    Ctl c; memset(&c,0,sizeof c); c.s=d; c.ab=&net_cancel; pthread_mutex_lock(&NM); names_clear(); snprintf(ldir,PL,"%s",dir); pthread_mutex_unlock(&NM);
    while(c_line(&c,l,sizeof l,T_NET)>=0){ char*n; int dr; int64_t z; if(!parse(l,ml,&n,&dr,&z)||!n[0]||!strcmp(n,".")||!strcmp(n,".."))continue; if(!dr){ pthread_mutex_lock(&NM); name_add(n); pthread_mutex_unlock(&NM); } cb(u,n,dr,z); }
    s_close(d); if(net_cancel){ f_close(&L); fail("Cancelado"); return -1; } if(f_reply(&L,NULL,0,T_NET)<0)f_close(&L); return 0; } }

// ---------- archivos: los locales pasan directo; los "ftp://" se leen por la red, con reconexion
struct PF { FS*f; Ftp*n; int d; int64_t pos,at,sz; char p[PL]; int srv; volatile int*ab; };  // at: posicion de la conexion de datos
static void d_close(PF*p){ if(p->d<0)return; s_close(p->d); p->d=-1; if(p->at<p->sz){ if(f_reply(p->n,NULL,0,2000000)<0)f_close(p->n); } else if(f_reply(p->n,NULL,0,3000000)<0)f_close(p->n); }
static int d_open(PF*p){ for(int t=0;t<3&&!stopped(p->ab);t++){ if(t){ f_close(p->n); for(int i=0;i<20&&!stopped(p->ab);i++)plat_sleep_us(20000*t); }
    if(p->n->c.s<0&&!f_login(p->n,p->srv,p->ab))continue; int d=f_pasv(p->n); if(d<0){ f_close(p->n); continue; }
    if(p->pos>0){ int r=f_cmd(p->n,NULL,0,"REST %lld",(long long)p->pos); if(r!=350){ s_close(d); if(r<0){ f_close(p->n); continue; } fail("El servidor no permite adelantar"); return -1; } }
    int r=f_cmd(p->n,NULL,0,"RETR %s",p->p); if(r==150||r==125){ p->d=d; p->at=p->pos; return 0; } s_close(d); if(r==550||r==553){ fail("No se pudo abrir el archivo"); return -1; } f_close(p->n); } return -1; }
PF* pf_open_ab(const char*path,volatile int*ab){ PF*x=calloc(1,sizeof*x); if(!x)return NULL; x->d=-1;
  if(!is_ftp(path)){ x->f=fs_open(path,0); if(!x->f){ free(x); return NULL; } return x; }
  const char*rest; x->srv=split(path,&rest); snprintf(x->p,PL,"%s",rest); x->ab=ab; x->n=calloc(1,sizeof(Ftp)); if(!x->n||!f_login(x->n,x->srv,ab)){ free(x->n); free(x); return NULL; }
  char l[600]; x->sz=-1; if(f_cmd(x->n,l,600,"SIZE %s",x->p)==213)x->sz=strtoll(l+4,NULL,10); if(d_open(x)<0){ pf_close(x); return NULL; } return x; }
PF* pf_open(const char*p,int w){ if(!w)return pf_open_ab(p,NULL); if(is_ftp(p))return NULL; PF*x=calloc(1,sizeof*x); if(!x)return NULL; x->d=-1; x->f=fs_open(p,1); if(!x->f){ free(x); return NULL; } return x; }
int pf_read(PF*p,void*b,int n){ if(p->f)return fs_read(p->f,b,n); if(p->sz>=0&&p->pos>=p->sz)return 0;
  if(p->d>=0&&p->at!=p->pos){ int64_t g=p->pos-p->at; if(g>0&&g<=192*1024){ char t[8192]; while(g>0){ int r=s_recv(p->d,t,g<(int)sizeof t?g:sizeof t,p->ab,T_NET); if(r<=0)break; g-=r; p->at+=r; } } if(p->at!=p->pos)d_close(p); }
  int k=0; for(int t=0;t<4;t++){ if(p->d<0&&d_open(p)<0)return k?k:-1; while(k<n){ int r=k?s_recv1(p->d,(char*)b+k,n-k):s_recv(p->d,b,n,p->ab,T_NET); if(r==-2)return k; if(r<=0)break; k+=r; p->pos+=r; p->at=p->pos; } if(k)return k; if(stopped(p->ab))return -1; if(p->sz<0)return 0; if(p->pos>=p->sz)return 0; s_close(p->d); p->d=-1; f_close(p->n); } return -1; }
int pf_write(PF*p,const void*b,int n){ return p->f?fs_write(p->f,b,n):-1; }
int64_t pf_seek(PF*p,int64_t o,int w){ if(p->f)return fs_seek(p->f,o,w); if(w==1)o+=p->pos; else if(w==2){ if(p->sz<0)return -1; o+=p->sz; } if(o<0)return -1; return p->pos=o; }
int64_t pf_size(PF*p){ return p->f?fs_size(p->f):p->sz; }
void pf_close(PF*p){ if(!p)return; if(p->f)fs_close(p->f); s_close(p->d); if(p->n){ f_close(p->n); free(p->n); } free(p); }
int plat_list(const char*dir,ListCb cb,void*u){ if(!is_ftp(dir))return fs_list(dir,cb,u); pthread_mutex_lock(&LM); int r=list1(dir,cb,u); pthread_mutex_unlock(&LM); return r; }
int plat_exists(const char*p){ if(!is_ftp(p))return fs_exists(p); char d[PL]; snprintf(d,PL,"%s",p); char*b=strrchr(d,'/'); if(!b||b-d<7)return 0; *b=0; int r=0; pthread_mutex_lock(&NM); if(!strcmp(d,ldir))for(int i=0;i<nl&&!r;i++)r=!strcasecmp(ln[i],b+1); pthread_mutex_unlock(&NM); return r; }

// ---------- servidor: comparte la carpeta elegida. Se puede leer, agregar y reemplazar; nunca borrar ni renombrar
#define DPORT 2121
#define MAXC 4
static volatile int d_on,d_n,d_chg; static int d_ls=-1; static pthread_t d_t; static char d_pass[64],d_last[200]; static pthread_mutex_t DM=PTHREAD_MUTEX_INITIALIZER;
static char d_dir[PL];
// Une la carpeta actual con lo pedido y quita "." y ".."; nunca sale de la raiz
static int vjoin(const char*cwd,const char*a,char*o){ char t[PL*2]; if(a[0]=='/')snprintf(t,sizeof t,"%s",a); else snprintf(t,sizeof t,"%s/%s",cwd,a); int n=0; o[0]=0; char*sv=NULL; for(char*k=strtok_r(t,"/",&sv);k;k=strtok_r(NULL,"/",&sv)){ if(!strcmp(k,"."))continue; if(!strcmp(k,"..")){ while(n>0&&o[n-1]!='/')n--; if(n>0)n--; o[n]=0; continue; } if(strpbrk(k,":\\*?\"<>|"))return 0; int l=strlen(k); if(n+l+2>=PL-300)return 0; o[n++]='/'; memcpy(o+n,k,l+1); n+=l; } if(!n)strcpy(o,"/"); return 1; }
// Ruta visible -> ruta real. 1 es la carpeta anfitriona, 3 algo dentro
static int vreal(const char*v,char*o){ int r=!strcmp(v,"/"); if(r)snprintf(o,PL,"%s",d_dir); else join(o,PL,d_dir,v+1); return r?1:3; }
typedef struct { Ctl c; int ml,d; char*b; int n; } Out;
static void o_add(Out*o,const char*n,int dir,int64_t z){ if(o->n>30000){ s_send(o->d,o->b,o->n,o->c.ab); o->n=0; } if(o->ml==2)o->n+=snprintf(o->b+o->n,1100,"%s\r\n",n); else if(o->ml)o->n+=snprintf(o->b+o->n,1100,"type=%s;size=%lld; %s\r\n",dir?"dir":"file",(long long)z,n); else o->n+=snprintf(o->b+o->n,1100,"%crw%cr--r-- 1 vita vita %lld Jan  1  2026 %s\r\n",dir?'d':'-',dir?'x':'-',(long long)z,n); }
static void o_cb(void*u,const char*n,int dir,int64_t z){ o_add(u,n,dir,z); }
static void no_cb(void*u,const char*n,int d,int64_t z){}
static void note(const char*f,const char*p){ pthread_mutex_lock(&DM); snprintf(d_last,200,"%s %.150s",tr(f),base_of(p)); pthread_mutex_unlock(&DM); }
static int say(Ctl*c,const char*f,...){ char b[PL+64]; va_list a; va_start(a,f); int n=vsnprintf(b,sizeof b-2,f,a); va_end(a); if(n>(int)sizeof b-3)n=sizeof b-3; b[n++]='\r';b[n++]='\n'; return s_send(c->s,b,n,c->ab); }
static volatile int d_quit;
static void* session(void*u){
  Ctl c; memset(&c,0,sizeof c); c.s=(int)(intptr_t)u; c.ab=&d_quit; plat_thread_prio(PR_BG); char l[PL],cwd[PL]="/",v[PL],r[PL]; int ok=0,usr=0,bad=0,pl=-1; int64_t rest=0; enum{BZ=64*1024}; char*buf=malloc(BZ); uint32_t peer=0,me=0; (void)peer; s_name(c.s,&me);
  if(buf)say(&c,"220 SOUND EDGE VIDEO");
  while(buf&&!d_quit&&c_line(&c,l,PL,300000000LL)>=0){
    char*a=strchr(l,' '); if(a){ *a++=0; while(*a==' ')a++; } else a=l+strlen(l); for(char*q=l;*q;q++)if(*q>='a'&&*q<='z')*q-=32;
#define IS(x) (!strcmp(l,x))
    if(IS("QUIT")){ say(&c,"221 Bye"); break; }
    if(IS("USER")){ usr=!strcasecmp(a,"vita"); ok=0; say(&c,"331 Password"); continue; }
    if(IS("PASS")){ ok=usr&&!strcmp(a,d_pass); if(ok){ say(&c,"230 OK"); continue; } plat_sleep_us(1000000); say(&c,"530 Login incorrect"); if(++bad>=5)break; continue; }
    if(IS("FEAT")){ say(&c,"211-Features:\r\n UTF8\r\n SIZE\r\n EPSV\r\n PASV\r\n REST STREAM\r\n MLST type*;size*;\r\n211 End"); continue; }
    if(IS("SYST")){ say(&c,"215 UNIX Type: L8"); continue; } if(IS("OPTS")||IS("NOOP")||IS("CLNT")){ say(&c,"200 OK"); continue; } if(IS("AUTH")){ say(&c,"502 Not supported"); continue; }
    if(!ok){ say(&c,"530 Log in first"); continue; }
    if(IS("TYPE")||IS("STRU")||IS("MODE")||IS("ALLO")){ say(&c,"200 OK"); continue; }
    if(IS("PWD")||IS("XPWD")){ say(&c,"257 \"%s\"",cwd); continue; }
    if(IS("REST")){ rest=strtoll(a,NULL,10); if(rest<0)rest=0; say(&c,"350 OK"); continue; }
    if(IS("ABOR")){ say(&c,"226 OK"); continue; }
    if(IS("PASV")||IS("EPSV")){ s_close(pl); pl=s_listen(0); if(pl<0){ say(&c,"425 No port"); continue; } int p=s_name(pl,NULL); const uint8_t*i=(const uint8_t*)&me; if(IS("PASV"))say(&c,"227 Passive (%d,%d,%d,%d,%d,%d)",i[0],i[1],i[2],i[3],p>>8,p&255); else say(&c,"229 Passive (|||%d|)",p); continue; }
    if(IS("CDUP")||IS("XCUP")){ a=".."; strcpy(l,"CWD"); }
    int ls=IS("LIST")||IS("NLST")||IS("MLSD"); if(ls&&a[0]=='-'){ while(*a&&*a!=' ')a++; while(*a==' ')a++; }
    if(!vjoin(cwd,a,v)){ say(&c,"553 Bad name"); rest=0; continue; } int k=vreal(v,r);
    if(IS("CWD")||IS("XCWD")){ int g=fs_list(r,no_cb,NULL)>=0; if(g){ strcpy(cwd,v); say(&c,"250 OK"); } else say(&c,"550 Not found"); continue; }
    if(IS("SIZE")){ FS*f=k==3?fs_open(r,0):NULL; int64_t z=f?fs_size(f):-1; if(f)fs_close(f); if(z>=0)say(&c,"213 %lld",(long long)z); else say(&c,"550 Not found"); continue; }
    if(IS("DELE")||IS("RMD")||IS("XRMD")||IS("RNFR")||IS("RNTO")){ say(&c,"550 Not allowed: files can be read, added or replaced, never deleted"); continue; }
    if(IS("MKD")||IS("XMKD")){ int g=k==3&&fs_mkdir(r)>=0; if(g)d_chg=1; if(g)say(&c,"257 \"%s\"",v); else say(&c,"550 Failed"); continue; }
    int get=IS("RETR"),put=IS("STOR"); if(!ls&&!get&&!put){ say(&c,"502 Not supported"); continue; }
    if(pl<0){ say(&c,"425 Use PASV"); continue; } if(put&&rest){ rest=0; say(&c,"504 Resume not supported"); continue; }
    if((!ls&&k!=3)||(ls&&!fs_exists(r))){ say(&c,"550 Not found"); rest=0; continue; }
    char tmp[PL+8]; snprintf(tmp,sizeof tmp,"%s.subiendo",r); if(put&&fs_list(r,no_cb,NULL)>=0){ say(&c,"550 Is a folder"); continue; } FS*f=ls?NULL:fs_open(put?tmp:r,put); if(!ls&&!f){ say(&c,"550 Failed"); rest=0; continue; }
    say(&c,"150 OK"); int d=-1; int64_t t=plat_us(); while((d=s_accept1(pl,NULL))<0&&!d_quit&&plat_us()-t<10000000)plat_sleep_us(5000); s_close(pl); pl=-1; int g=d>=0;
    if(g&&ls){ Out o; memset(&o,0,sizeof o); o.c=c; o.d=d; o.b=buf; o.ml=IS("NLST")?2:IS("MLSD"); fs_list(r,o_cb,&o); if(o.n)g=s_send(d,buf,o.n,c.ab)>=0; }
    else if(g&&get){ note("Enviando:",r); if(rest)fs_seek(f,rest,0); int n; while(g&&(n=fs_read(f,buf,BZ))>0)g=s_send(d,buf,n,c.ab)>=0; }
    else if(g){ note("Recibiendo:",r); int h=0,n; for(;;){ n=s_recv(d,buf+h,BZ-h,c.ab,30000000); if(n>0)h+=n; if(h==BZ||n<=0){ if(h&&fs_write(f,buf,h)!=h){ g=0; break; } h=0; } if(n<=0){ g=n==0; break; } }
      // un corte tambien cierra los datos: si el cliente ya no esta, no llego completo
      for(int i=0;g&&i<15&&c.h>=c.n;i++){ n=s_recv1(c.s,c.b,sizeof c.b); if(n>0){ c.h=0; c.n=n; } else if(n!=-2)g=0; else plat_sleep_us(10000); } }
    if(f)fs_close(f); s_close(d); rest=0; if(put){ if(g){ fs_remove(r); g=fs_rename(tmp,r)>=0; } if(!g)fs_remove(tmp); else note("Listo:",r); d_chg=1; } // el original solo se reemplaza si llego completo
     say(&c,g?"226 Done":"426 Failed"); }
  free(buf); s_close(pl); s_close(c.s); pthread_mutex_lock(&DM); d_n--; pthread_mutex_unlock(&DM); return NULL; }
static void* d_loop(void*u){ plat_thread_prio(PR_BG); while(!d_quit){ int s=s_accept1(d_ls,NULL); if(s<0){ plat_sleep_us(50000); continue; } pthread_mutex_lock(&DM); int full=d_n>=MAXC; if(!full)d_n++; pthread_mutex_unlock(&DM); pthread_t t; if(full){ s_send(s,"421 Busy\r\n",10,&d_quit); s_close(s); } else if(plat_thread(&t,session,(void*)(intptr_t)s,128*1024)){ s_close(s); pthread_mutex_lock(&DM); d_n--; pthread_mutex_unlock(&DM); } else pthread_detach(t); } return NULL; }
int ftpd_start(const char*dir,const char*pass){ if(d_on)return 1; if(!net_up(NULL,0)){ fail("Conecta la Vita al wifi"); return 0; } if(!fs_exists(dir)){ fail("Esa carpeta ya no existe"); return 0; } snprintf(d_dir,PL,"%s",dir); snprintf(d_pass,64,"%s",pass); d_last[0]=0; d_quit=0; d_ls=s_listen(DPORT); if(d_ls<0){ fail("No se pudo encender el servidor"); return 0; } if(plat_thread(&d_t,d_loop,NULL,64*1024)){ s_close(d_ls); fail("No se pudo encender el servidor"); return 0; } return d_on=1; }
void ftpd_stop(void){ if(!d_on)return; d_quit=1; pthread_join(d_t,NULL); s_close(d_ls); d_ls=-1; for(int i=0;i<300&&d_n>0;i++)plat_sleep_us(10000); d_on=0; }
int ftpd_on(void){return d_on;} int ftpd_port(void){return DPORT;} int ftpd_clients(void){return d_n;}
void ftpd_note(char*o,int n){ pthread_mutex_lock(&DM); snprintf(o,n,"%s",d_last); pthread_mutex_unlock(&DM); }
int ftpd_changed(void){ if(!d_chg)return 0; d_chg=0; return 1; }
