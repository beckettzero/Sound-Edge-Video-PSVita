#pragma once
// Musica fuera de la app: la cola pasa a un reproductor minimo dentro del menu de la consola (plugin/) y la app se cierra.
typedef struct { int id; const char*path; double dur; } BgTrack;
int bg_plays(const char*path);                                        // formatos que entiende la consola
int bg_hand(const BgTrack*t,int n,int start,double pos,int repeat,int vol); // vol: cambiar de cancion con + + / - -; 0 = entregada; hay que cerrar la app
int bg_take(int*id,double*pos);                                        // 1 = habia una cola sonando fuera
