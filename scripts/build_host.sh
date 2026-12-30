#!/bin/bash
# Version de prueba para Linux (dibuja por software; se maneja con un guion en NW_SCRIPT).
# HOST_PREFIX: FFmpeg 6.0 para PC con las opciones de ffconf.sh
set -e
cd "$(dirname "$0")/.."; mkdir -p build; [ -n "$HOST_PREFIX" ] && export PKG_CONFIG_PATH=$HOST_PREFIX/lib/pkgconfig
gcc -g -O2 $SAN -std=gnu11 -w -o build/soundedge_pc src/{ui,gfx,media,player,convert,sfx,lang,bg,net,bt,vcolor,plat_host}.c $(pkg-config --cflags --libs --static libavformat libavcodec libswresample libswscale libavutil freetype2) -lm -lpthread
