<div align="center">

# [][SOUND EDGE VIDEO][]

**BY [][BECKETT][][ELL][]**

Reproductor, conversor y editor de música y video para PS Vita.

**Español** · [English](README.en.md)

![Portada](docs/portada.png)

</div>

| Reproductor | Editor de video |
|---|---|
| ![Reproductor](docs/sonando.png) | ![Editor de video](docs/editor-video.png) |
| **Solo fondo: ondas** | **Solo fondo: horizonte** |
| ![Ondas](docs/ondas.png) | ![Horizonte](docs/horizonte.png) |
| **Solo fondo: anillo** | **Colores a tu gusto** |
| ![Anillo](docs/anillo.png) | ![Colores](docs/colores.png) |

![Elegir idioma](docs/idiomas.png)

| Color del video | Portada para toda una carpeta |
|---|---|
| ![Color del video](docs/color-video.png) | ![Portadas](docs/portadas.png) |
| **La Vita como servidor FTP** | **Ecualizador por canción** |
| ![FTP](docs/ftp.png) | ![Ecualizador](docs/ecualizador.png) |

## Qué hace

- **Reproduce** MP3, FLAC, OGG, Opus, AAC, WMA, APE, WavPack, módulos (MOD, XM, IT, S3M), música de consolas (NSF, SPC, VGM, GBS) y muchos más.
- **Video** MP4, MKV, AVI, WEBM, MOV y otros, con subtítulos. El H.264 usa el decodificador de la consola y, si falla, pasa a software.
- **Video como música:** quita la imagen y deja el audio.
- **Convierte** a 23 opciones de audio y 12 de video, nunca arriba de 960x544.
- **Edita audio:** recorta sobre la onda, inserta silencio, fundidos y volumen.
- **Edita video:** corta, alarga con negro o imagen congelada, une otro video y reemplaza o mezcla el audio.
- **Música por wifi:** cliente y servidor FTP.
- **Filtros de color** para el video.
- **Portadas y etiquetas**, también para carpetas completas, listas M3U8, favoritos, ecualizador de 10 bandas y temporizador.
- **Cinco fondos** que reaccionan a la música y un modo para ver solo el fondo.
- **Bluetooth:** reconecta tus audífonos o bocina al abrir la app, en el orden que elijas.
- **Trece temas de sonido** para los menús, y puedes elegir un sonido distinto para cada acción.
- **Diez paletas de color** y un editor para crear las tuyas y guardarlas con nombre.
- **12 idiomas:** English, 中文, हिन्दी, Español, العربية, Français, Português, Русский, Bahasa Indonesia, Deutsch, 日本語 y 한국어. Se elige al abrir la app por primera vez y se cambia en AJUSTES.
- **Música fuera de la app:** la lista sigue en LiveArea o con un juego abierto.
- Sigue sonando con la pantalla apagada, y L / R cambian de pista sin encenderla. Puede apagarse sola después del tiempo que elijas.

## Instalar

1. Descarga `SOUNDEDGEVIDEO.vpk` de la sección **Releases**.
2. Activa "Habilitar homebrews no seguros" en Ajustes de HENkaku; hace falta para leer `ux0:music` y `ux0:video`.
3. Pasa el archivo a la Vita e instálalo con VitaShell.
4. Copia tu música a `ux0:music` y tus videos a `ux0:video`.

Se instala encima de las versiones anteriores (NEONWAVE y CYBERSOUND) y conserva listas y ajustes.

## Controles

El instructivo completo está en el librito de LiveArea.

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
| Pantalla apagada | L / R, o Izq / Der si lo eliges en AJUSTES | Pista anterior / siguiente |
| Pantalla apagada | Arriba / Abajo (opcional) | Lista anterior / siguiente |
| Fuera de la app | O + Der / Izq | Pista siguiente / anterior |
| Pantalla apagada | SELECT o START | Encender la pantalla |
| Formularios | Izq / Der, L / R | Cambio fino, cambio grande |

También funciona con la pantalla táctil.

## Carpetas de la app

- `ux0:data/SOUNDEDGE/convertidos`: resultados
- `ux0:data/SOUNDEDGE/listas`: listas de reproducción
- `ux0:data/SOUNDEDGE/paletas.txt`: tus paletas, una por línea: `nombre=principal,acento,alerta,texto,fondo`
- Subtítulos: un `.srt` con el mismo nombre que el video, o los de texto incluidos en el archivo.

## Limitaciones

- Fuera de la app, el juego también recibe O y las flechas. El cambio de canción se puede apagar en AJUSTES > SISTEMA.
- El FTP no cifra: la clave viaja y se guarda como texto. Úsalo en tu red de casa.
- Un dispositivo Bluetooth nuevo se vincula en Ajustes de la consola; la app muestra los pasos. Algunos audífonos solo aceptan conectarse desde ellos mismos.
- Si la consola no deja que la app use el Bluetooth, se carga un módulo de kernel mínimo (`plugin/btnucleo.c`) que desaparece al reiniciar y no toca `config.txt`.
- En videos, WAV y WMA la portada queda como una imagen junto al archivo.
- Para oír con la pantalla apagada, usa la opción de apagar pantalla en vez del botón de encendido.
- Convertir o editar video tarda; "MP4 MPEG-4" y una resolución baja van más rápido.
- Si LiveArea tiene muy poca memoria libre, la música suena fuera de la app sin mostrar el aviso de carga.
- Guardar etiquetas o portada reemplaza el archivo original. Los editores siempre guardan una copia.

## Cambios

**2.3**
- **Reconexión Bluetooth al abrir la app:** en AJUSTES > BLUETOOTH elige "Solo el primero" o "En orden de la lista". Viene desactivado.
- **Lista de dispositivos:** L / R cambian el orden, □ decide si se busca y X conecta o desconecta.
- Si el Bluetooth está apagado, la app avisa cómo activarlo en el menú rápido y se conecta sola en cuanto lo enciendes.
- Pasos para agregar un dispositivo nuevo, dentro de la app y en el instructivo.
- **Cinco temas de sonido nuevos:** Táctico, Frecuencia, Radar, Búnker y Sigilo. Ya son trece, todos de síntesis original.

**2.2**
- **Elige cómo cambiar de canción con la pantalla apagada:** gatillos L / R o flechas izquierda / derecha, uno u otro. De inicio son los gatillos. Las palancas ya no cambian de canción.
- **Cambiar de lista sin encender la pantalla (opcional):** arriba pasa a la lista anterior y abajo a la siguiente. Salta las vacías.
- Todo lo de la pantalla apagada está junto en AJUSTES > PANTALLA APAGADA.

**2.1**
- **La pantalla se apaga sola con música:** en AJUSTES > REPRODUCCIÓN elige 15 o 30 segundos, 1, 2 o 5 minutos. La consola no se suspende, y no se apaga en pausa ni con video. Viene desactivado.
- Con la pantalla apagada, solo SELECT o START la encienden, para que no se prenda por accidente.

**2.0.2**
- Corregido: "No se pudo cargar la música" al salir de la app. El reproductor externo se negaba a quedarse cuando LiveArea tenía poca memoria libre; ahora necesita menos y vuelve a intentarlo varios segundos.
- Con poca memoria, la música tiene prioridad y se omite el aviso de carga.
- Con la salida automática activada, el reproductor externo se prepara al abrir la app.
- Si algo falla, el mensaje incluye un código para saber la causa: `A4` es poca memoria en LiveArea (con los KB libres) y `A5`, un recurso que la consola negó.
- Reinicia la consola después de actualizar.

**2.0**
- **Música por wifi (FTP):** reproduce lo que está en tu PC o servidor sin copiarlo, o convierte la Vita en servidor FTP para pasarle música. Eliges la carpeta anfitriona; se puede leer, agregar y reemplazar, nunca borrar ni renombrar. Funciona solo dentro de la app y al volver pregunta si se reanuda.
- **Seguir sonando fuera, automático:** opción en AJUSTES > REPRODUCCIÓN para que la música continúe al presionar PS.
- **Aviso en LiveArea** con el logo de la app: "Cargando música..." y luego "Música sonando".
- **O + derecha / izquierda** cambia de canción fuera de la app. Sustituye al gesto con el volumen.
- **Color del video:** nueve filtros (Cine, Vivo, Película oscura, Noche, Sepia...) y ajuste de brillo, contraste, saturación, temperatura y tinte. No modifica el archivo.
- **Portadas para muchos archivos:** pon la misma imagen a una carpeta completa, a los marcados o a uno solo.
- **Pantalla de carga:** la app aparece cuando ya responde fluida. Solo carga los sonidos que usa.
- Letras y números más gruesos y claros.
- Corregido: parpadeos ocasionales al dibujar.

**1.9**
- **Volumen para cambiar de canción** con la música fuera de la app: + + pasa a la siguiente y - - a la anterior. Un toque, tres o más, o dejarlo presionado cambian el volumen como siempre. Se apaga en AJUSTES > SISTEMA.
- **Instructivo en el librito de LiveArea**, en español e inglés.
- **Logo nuevo:** `[][ onda ][]` en el ícono, LiveArea, la portada y dentro de la app.

**1.8**
- **Música fuera de la app:** en SONANDO, △ y "Seguir sonando fuera de la app". La app se cierra y la lista sigue en LiveArea o con un juego abierto. Al abrirla de nuevo continúa en la misma canción y minuto.
- Fuera de la app suenan MP3, M4A, AAC y WAV, sin ecualizador. Algunos juegos pueden silenciar la música.
- Usa un reproductor mínimo (`plugin/`, unos 30 KB en memoria) que solo se carga al pedirlo, no toca `config.txt` y desaparece al reiniciar.
- La app ya no pide memoria extendida a la consola.

**1.7**
- **Ecualizador por canción:** el botón del ecualizador en SONANDO abre su panel. Al cambiar un valor, esa canción guarda el suyo y se aplica solo cada vez que suena; las demás usan el general. Se guardan en `ux0:data/SOUNDEDGE/ecualizador.txt`.
- **Carpetas completas a una lista:** △ sobre una carpeta, o sobre una canción para toda su carpeta. Incluye subcarpetas, sirve para una lista nueva o existente y no repite canciones.
- △ sobre una carpeta también permite reproducirla completa.
- Agregar muchas canciones a una lista es mucho más rápido.

**1.6**
- Doce idiomas, con pantalla de selección en el primer arranque y "Idioma" como primera opción de AJUSTES.
- Los nombres de archivo y etiquetas en árabe y coreano ya se leen bien.
- Los subtítulos se eligen según el idioma de la app (`video.en.srt`, `video.pt.srt`...).
- Al entrar a AJUSTES con L / R ya no cambia el valor resaltado.
- El aviso de archivo borrado ya no sale como error.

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

Los textos están en `i18n/`, un archivo por idioma y la misma línea en todos; la clave es `es.txt`. Para corregir una traducción edita su archivo y ejecuta `i18n.py` con las fuentes Hind Medium y Noto Sans CJK. Las traducciones las hizo una IA: las correcciones de hablantes nativos son bienvenidas.

`art.py` genera el arte de LiveArea, `manual.py` el instructivo y `sfx.py` los sonidos. `scripts/build_host.sh` crea una versión de prueba para Linux.

## Licencia y créditos

GPL v3 (ver `LICENSE`), porque incluye x264 y FFmpeg en modo GPL.

El uso del servicio de música de la consola sigue a [playstation-shell-companion](https://github.com/Breezyslasher/playstation-shell-companion) (GPL v3) y libShellAudio.

La foto de las capturas (taza de café) viene de scikit-image, de dominio público.

Usa FFmpeg, x264, LAME, Opus, Vorbis, libopenmpt, game-music-emu, FreeType y vita2d. El soporte de FFmpeg para Vita viene del parche de [wiliwili](https://github.com/xfangfang/wiliwili). Tipografías: Chakra Petch, Orbitron, Share Tech Mono, Droid Sans Fallback, DejaVu, Hind y Noto Sans CJK; sus licencias están en `licencias/`.
