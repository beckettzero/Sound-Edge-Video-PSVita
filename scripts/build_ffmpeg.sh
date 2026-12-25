#!/bin/bash
# Compila x264, GME y FFmpeg para PS Vita. Requiere VitaSDK con estos paquetes de vdpm:
# zlib lame libvorbis libogg opus libopenmpt mpg123 freetype libpng libjpeg-turbo bzip2 libvita2d
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd); DEPS=${DEPS:-$HERE/deps}; export FFMPEG_VITA=${FFMPEG_VITA:-$DEPS/vlib}
export VITASDK=${VITASDK:-/usr/local/vitasdk}; export PATH=$VITASDK/bin:$PATH; T=$VITASDK/arm-vita-eabi
mkdir -p "$DEPS"; cd "$DEPS"
[ -d x264 ] || { git clone --depth 1 https://github.com/mirror/x264 x264; git -C x264 apply "$HERE/patches/x264-vita.patch"; }
[ -d gme ] || git clone --depth 1 https://github.com/libgme/game-music-emu gme
[ -d ffmpeg ] || { git clone --depth 1 -b n6.0 https://github.com/FFmpeg/FFmpeg ffmpeg; git -C ffmpeg apply --exclude=.github/README.md "$HERE/patches/ffmpeg-vita-wiliwili.patch"; }
(cd x264 && ./configure --host=arm-vita-eabi --cross-prefix=arm-vita-eabi- --prefix=$T --enable-static --disable-cli --disable-opencl --bit-depth=8 --chroma-format=420 --extra-cflags="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -D_GNU_SOURCE -Wno-incompatible-pointer-types -Wl,-q" && make -j"$(nproc)" install)
cmake -S gme -B gme/bv -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -DGME_BUILD_SHARED=OFF -DGME_BUILD_STATIC=ON -DGME_BUILD_TESTING=OFF -DGME_BUILD_EXAMPLES=OFF -DCMAKE_INSTALL_PREFIX=$T -DCMAKE_POLICY_VERSION_MINIMUM=3.5
make -C gme/bv -j"$(nproc)" install
. "$HERE/scripts/ffconf.sh"; mkdir -p ffv; cd ffv
PKG_CONFIG_LIBDIR=$T/lib/pkgconfig ../ffmpeg/configure --prefix="$FFMPEG_VITA" --enable-vita --target-os=vita --enable-cross-compile --disable-runtime-cpudetect --disable-armv5te --cross-prefix=$VITASDK/bin/arm-vita-eabi- --pkg-config=arm-vita-eabi-pkg-config --pkg-config-flags=--static --extra-ldflags="-L$VITASDK/lib" --extra-cflags="-Wno-incompatible-pointer-types -Wno-int-conversion -Wno-implicit-function-declaration" --extra-libs="-lmpg123 -lvorbisfile -lvorbis -logg -lstdc++ -lz -lm -lpthread" $(echo $COMMON)
sed -i 's/#define HAVE_GETADDRINFO 1/#define HAVE_GETADDRINFO 0/' config.h
make -j"$(nproc)" install
