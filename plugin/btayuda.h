#pragma once
#include <stdint.h>
typedef struct { int(*cfg)(void); int(*state)(uint32_t,uint32_t); int(*reg)(void*,int); int(*conn)(uint32_t,uint32_t); int(*drop)(uint32_t,uint32_t); } BtAyuda;
