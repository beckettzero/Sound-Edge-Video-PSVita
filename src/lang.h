#pragma once
// Traducciones: la clave es el texto en espanol. tr() devuelve el mismo puntero si no hay traduccion.
#define NLANG 12
extern int lang; extern const char*const lang_name[];
extern const char*lang2,*lang3,*lang3b;           // codigos del idioma actual, para elegir subtitulos
void lang_set(int i); int lang_find(const char*code); const char* lang_code(int i);
const char* tr(const char*es) __attribute__((format_arg(1)));
const char* trk(const char*es);                     // para el teclado de Sony (no tiene los glifos compuestos del hindi)
const char* trl(int l,const char*es);
