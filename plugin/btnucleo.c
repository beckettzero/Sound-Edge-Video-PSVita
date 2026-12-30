// Ayudante de nucleo para Bluetooth. BY [][BECKETT][][ELL][]
// Solo se carga si la consola no deja que la app llame a SceBt. No modifica nada, no crea hilos: pasa cinco llamadas.
#include <psp2kern/bt.h>
#include <psp2kern/types.h>
#include <psp2kern/kernel/modulemgr.h>
#include <psp2kern/kernel/sysmem.h>
#include <psp2kern/kernel/threadmgr.h>
#define ENTER(s) do{ __asm__ volatile("mrc p15,0,%0,c13,c0,3":"=r"(s)); __asm__ volatile("mcr p15,0,%0,c13,c0,3"::"r"((s)<<16):"memory"); }while(0)
#define LEAVE(s) __asm__ volatile("mcr p15,0,%0,c13,c0,3"::"r"(s):"memory")
int seBtCfg(void){ uint32_t s; ENTER(s); int r=ksceBtGetConfiguration(); LEAVE(s); return r; }
int seBtState(uint32_t a,uint32_t b){ uint32_t s; ENTER(s); int r=ksceBtGetConnectingInfo(a,b); LEAVE(s); return r; }
int seBtConn(uint32_t a,uint32_t b){ uint32_t s; ENTER(s); int r=ksceBtStartConnect(a,b); LEAVE(s); return r; }
int seBtDrop(uint32_t a,uint32_t b){ uint32_t s; ENTER(s); int r=ksceBtStartDisconnect(a,b); LEAVE(s); return r; }
int seBtReg(void*u,int n){ static SceBtRegisteredInfo I[8]; static volatile int busy; static volatile int max_=8; uint32_t s; if(n<1||n>max_)return -1; ENTER(s); int r=-1;
  if(!__sync_lock_test_and_set(&busy,1)){ r=ksceBtGetRegisteredInfo(0,0,I,n); if(r>n)r=n; if(r>0){ int e=ksceKernelCopyToUser(u,I,r*sizeof I[0]); if(e<0)r=e; } __sync_lock_release(&busy); }
  LEAVE(s); return r; }
int module_start(SceSize n,const void*a){ return SCE_KERNEL_START_SUCCESS; }
int module_stop(SceSize n,const void*a){ return SCE_KERNEL_STOP_SUCCESS; }
