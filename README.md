<div align="center">

# [][SOUND EDGE VIDEO][]

**BY [][BECKETT][][ELL][]**

Reproductor, conversor y editor de música y video para PS Vita.

![Portada](docs/portada.png)

</div>

| Reproductor | Editor de video |
|---|---|
| ![Reproductor](docs/sonando.png) | ![Editor de video](docs/editor-video.png) |
| **Solo fondo: ondas** | **Solo fondo: horizonte** |
| ![Ondas](docs/ondas.png) | ![Horizonte](docs/horizonte.png) |
| **Solo fondo: anillo** | **Colores a tu gusto** |
| ![Anillo](docs/anillo.png) | ![Colores](docs/colores.png) |

## Qué hace

- **Reproduce** MP3, FLAC, OGG, Opus, AAC, WMA, APE, WavPack, módulos (MOD, XM, IT, S3M), música de consolas (NSF, SPC, VGM, GBS) y muchos más.
- **Video** MP4, MKV, AVI, WEBM, MOV y otros, con subtítulos. El H.264 usa el decodificador de la consola y, si falla, pasa a software.
- **Video como música:** quita la imagen y deja el audio.
- **Convierte** a 23 opciones de audio y 12 de video, nunca arriba de 960x544.
- **Edita audio:** recorta sobre la onda, inserta silencio, fundidos y volumen.
- **Edita video:** corta, alarga con negro o imagen congelada, une otro video y reemplaza o mezcla el audio.
- **Portadas y etiquetas**, listas M3U8, favoritos, ecualizador de 10 bandas y temporizador.
- **Cinco fondos** que reaccionan a la música y un modo para ver solo el fondo.
- **Ocho temas de sonido** para los menús, y puedes elegir un sonido distinto para cada acción.
- **Diez paletas de color** y un editor para crear las tuyas y guardarlas con nombre.
- Sigue sonando con la pantalla apagada, y L / R cambian de pista sin encenderla.

## Instalar

1. Descarga `SOUNDEDGEVIDEO.vpk` de la sección **Releases**.
2. Activa "Habilitar homebrews no seguros" en Ajustes de HENkaku; hace falta para leer `ux0:music` y `ux0:video`.
3. Pasa el archivo a la Vita e instálalo con VitaShell.
4. Copia tu música a `ux0:music` y tus videos a `ux0:video`.

Se instala encima de las versiones anteriores (NEONWAVE y CYBERSOUND) y conserva listas y ajustes.

## Controles
| Dónde | Botón | Acción |
|---|---|---|
| Todo | L / R | Cambiar de pestaña |
| Todo | START | Pausa |
| Explorar | X, O | Abrir, atrás |
| Explorar | Triángulo | Opciones: convertir, recortar, portada, listas, renombrar, borrar |
| Explorar | Cuadrado | Marcar varios archivos |
| Sonando | Izq / Der | Moverse entre los botones; en la barra, -10 s / +10 s |
| Sonando | X | Activar el botón resaltado |
| Sonando | Arriba / Abajo | Pasar entre los botones y la barra de tiempo |
| Sonando | Palanca derecha | Retroceder / adelantar 5 s |
| Sonando | Cuadrado | Cambiar el fondo; en un video, pasar a solo música |
| Sonando | SELECT | Apagar la pantalla y seguir sonando |
| Solo fondo | X, Cuadrado, Izq / Der | Pausa, cambiar fondo, cambiar pista |
| Solo fondo | O | Volver a los controles |
| Pantalla apagada | L / R o Izq / Der | Pista anterior / siguiente |
| Pantalla apagada | Cualquier otro botón | Encender la pantalla |
| Formularios | Izq / Der, L / R | Cambio fino, cambio grande |

También funciona con la pantalla táctil.

## Carpetas de la app

- `ux0:data/SOUNDEDGE/convertidos`: resultados
- `ux0:data/SOUNDEDGE/listas`: listas de reproducción
- `ux0:data/SOUNDEDGE/paletas.txt`: tus paletas, una por línea: `nombre=principal,acento,alerta,texto,fondo`
- Subtítulos: un `.srt` con el mismo nombre que el video, o los de texto incluidos en el archivo.

## Limitaciones

- El botón de encendido suspende la consola y detiene la música. Para seguir oyendo, usa la opción de apagar pantalla.
- Convertir o editar video tarda; "MP4 MPEG-4" y una resolución baja van más rápido.
- Guardar etiquetas o portada reemplaza el archivo original. Los editores siempre guardan una copia.

## Cambios

**1.5**
- La intro espera a que todo esté cargado; sonido y animación arrancan juntos.
- Pantalla apagada: L / R cambian de pista a oscuras y la pantalla vuelve sin quedarse congelada.
- Si la música termina con la pantalla apagada, el sistema ya puede suspender la consola.

**1.4**
- Ocho temas de sonido, sonido por acción, paletas con nombre y editor de video.

## Compilar

Necesitas Linux y [VitaSDK](https://vitasdk.org).

```bash
scripts/build_ffmpeg.sh   # x264, GME y FFmpeg para Vita (una sola vez)
scripts/build_vita.sh     # build/vita/SOUNDEDGEVIDEO.vpk
```

`art.py` genera el arte de LiveArea y `sfx.py` los sonidos. `scripts/build_host.sh` crea una versión de prueba para Linux.

## Licencia y créditos

GPL v3 (ver `LICENSE`), porque incluye x264 y FFmpeg en modo GPL.

Usa FFmpeg, x264, LAME, Opus, Vorbis, libopenmpt, game-music-emu, FreeType y vita2d. El soporte de FFmpeg para Vita viene del parche de [wiliwili](https://github.com/xfangfang/wiliwili). Tipografías: Chakra Petch, Orbitron, Share Tech Mono, Droid Sans Fallback y DejaVu; sus licencias están en `licencias/`.
