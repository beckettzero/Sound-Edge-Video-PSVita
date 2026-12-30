// Puente: se carga dentro de la app y le entrega las funciones de btnucleo.skprx
#include <psp2/kernel/modulemgr.h>
#include "btayuda.h"
int seBtCfg(void); int seBtState(uint32_t,uint32_t); int seBtReg(void*,int); int seBtConn(uint32_t,uint32_t); int seBtDrop(uint32_t,uint32_t);
static volatile int keep=1;
int module_start(SceSize n,const void*a){ if(n!=sizeof(BtAyuda*)||!keep)return SCE_KERNEL_START_FAILED; BtAyuda*h=*(BtAyuda*const*)a; h->state=seBtState; h->reg=seBtReg; h->conn=seBtConn; h->drop=seBtDrop; h->cfg=seBtCfg; return SCE_KERNEL_START_SUCCESS; }
int module_stop(SceSize n,const void*a){ return SCE_KERNEL_STOP_SUCCESS; }
