#pragma once
// Lo que comparten la app y el plugin "fuera" (reproductor minimo dentro de SceShell)
#include <stdint.h>
#define FU_PIPE "SoundEdgeFuera2"
#define FU_DIR "ux0:data/SOUNDEDGE"
#define FU_QUEUE FU_DIR "/fuera.cola"
#define FU_STATE FU_DIR "/fuera.estado"
#define FU_LOG FU_DIR "/fuera-log.txt"
#define FU_TITLE "NWAV00001"
#define FU_MAGIC 0x31465545
enum { FU_PLAY=1, FU_STOP=2 };
typedef struct { uint32_t magic,count,start,posMs,repeat,res[3]; } FuHead;            // 32 bytes; res[0]=1: cambiar de cancion con el volumen
typedef struct { int32_t id; uint32_t durMs; char path[184]; } FuTrack;               // 192 bytes
typedef struct { uint32_t magic; int32_t id; uint32_t posMs,playing,serial; int32_t rc; uint32_t freeKB,res; } FuState;
