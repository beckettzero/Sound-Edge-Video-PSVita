#pragma once
// Color del video: se aplica sobre los planos YUV al copiarlos a la textura (NEON en la Vita)
#include <stdint.h>
enum { VC_BRI, VC_CON, VC_SAT, VC_TMP, VC_TIN, VC_N };       // brillo, contraste, saturacion, temperatura y tinte: -100..100
#define VC_PRESETS 11                                         // el ultimo es el personal
extern const char*const vc_names[VC_PRESETS]; extern const float vc_pre[VC_PRESETS-1][VC_N];
void vc_set(const float*v);                                   // NULL o todo en cero = sin filtro
void vc_row(uint8_t*d,const uint8_t*s,int n,int plane);       // plano 0 Y, 1 U, 2 V
