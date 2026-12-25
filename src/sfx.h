#pragma once
enum { SX_NONE, SX_MOVE, SX_VALUE, SX_BACK, SX_SELECT, SX_TAB, SX_OPEN, SX_OK, SX_ERROR, SX_BOOT, SX_N };
extern volatile int sfx_style;      // 0..7: Pulso Cristal Aire Distopia Orbita Terminal Holograma Nebula
extern volatile int sfx_map[SX_N];  // por accion: 0 tema base, 1..8 tema fijo, 9 ninguno
extern volatile int sfx_level;      // 0 no, 1 suave, 2 normal
void sfx_init(void);
void sfx_play(int id);
int sfx_ready(void); void sfx_load_rest(void); float sfx_boot_env(float t); float sfx_boot_shape(float*peak,float*tail);
