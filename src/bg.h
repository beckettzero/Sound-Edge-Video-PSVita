#pragma once
// Musica fuera de la app: la cola pasa a un reproductor minimo dentro del menu de la consola (plugin/) y la app se cierra.
typedef struct { int id; const char*path; double dur; } BgTrack;
int bg_plays(const char*path);                                        // formatos que entiende la consola
int bg_hand(const BgTrack*t,int n,int start,double pos,int repeat,int vol); // vol: cambiar de cancion con O y las flechas; 0 = entregada; hay que cerrar la app
void bg_texts(const char*load,const char*play,const char*fail,const char*hide,const char*name);   // avisos que mostrara fuera
int bg_ready(void);                 // deja cargado el reproductor externo desde antes de salir; <0 si no se pudo
const char*bg_why(void);           // motivo del ultimo fallo
int bg_take(int*id,double*pos);                                        // 1 = habia una cola sonando fuera
