#pragma once
// Bluetooth: aparatos ya vinculados en la consola, orden de busqueda y reconexion. Vincular uno nuevo se hace en Ajustes.
#include <stdint.h>
enum { BT_IDLE, BT_WAIT, BT_SEARCH, BT_OK, BT_NONE, BT_FAIL };   // BT_WAIT: hay que buscar pero el Bluetooth esta apagado
enum { BTC_SEARCH=1, BTC_CONNECT, BTC_DROP, BTC_STOP };
typedef struct { uint32_t m0,m1; int audio,on,state,here; char name[72]; } BtDev;   // state: 1 libre, 2 conectando, 3 o 5 conectado
typedef struct { int radio,phase,seq,cur,err; char name[72]; } BtStat;             // radio: 1 encendido, 0 apagado, -1 sin saber
void bt_mode(int only_first);
void bt_open(int on);              // pantalla de la lista abierta: refresca seguido
void bt_cmd(int c,int i);
void bt_stat(BtStat*s);
int  bt_list(BtDev*o,int max);
void bt_move(int i,int d);         // cambia el lugar en la busqueda
void bt_toggle(int i);             // entra o sale de la busqueda
#define BT_ON(s) ((s)==3||(s)==5)
