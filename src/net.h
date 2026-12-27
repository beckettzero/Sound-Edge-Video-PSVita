#pragma once
// Red: cliente FTP (rutas "ftp://nombre/carpeta/archivo") y servidor FTP para pasar musica a la Vita.
#include "plat.h"
#define MAXSRV 12
typedef struct { char n[256],host[256],user[256],pass[256],port[256]; } FtpSrv;
extern FtpSrv srvs[MAXSRV]; extern int nsrv;
void net_load(void); void net_save(void);                 // ftp.txt en la carpeta de datos
int  net_find(const char*name,int len);
int  is_ftp(const char*p);
int  net_up(char*ip,int n);                               // 1 si hay wifi; deja la IP
extern volatile int net_cancel;                           // corta lo que haga el hilo de listados
const char* net_err(void);                                // ultimo motivo de fallo
PF*  pf_open_ab(const char*p,volatile int*ab);            // abrir para leer, cancelable
void ftp_forget(void);                                    // olvida la conexion y los listados guardados
// Servidor
int  ftpd_start(const char*dir,const char*pass); void ftpd_stop(void);
int  ftpd_on(void); int ftpd_port(void); int ftpd_clients(void);
void ftpd_note(char*o,int n);                             // ultimo movimiento
int  ftpd_changed(void);                                  // 1 si llego, cambio o se borro algo
