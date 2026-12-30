<div align="center">

# [][SOUND EDGE VIDEO][]

**BY [][BECKETT][][ELL][]**

Music and video player, converter and editor for PS Vita.

[Español](README.md) · **English**

![Cover](docs/portada.png)

</div>

![Choose your language](docs/idiomas.png)

## What it does

- **Plays** MP3, FLAC, OGG, Opus, AAC, WMA, APE, WavPack, modules (MOD, XM, IT, S3M), console music (NSF, SPC, VGM, GBS) and many more.
- **Video:** MP4, MKV, AVI, WEBM, MOV and others, with subtitles. H.264 uses the console decoder and falls back to software.
- **Video as music:** drops the picture and keeps the audio.
- **Converts** to 23 audio and 12 video options, never above 960x544.
- **Edits audio:** trim on the waveform, insert silence, fades and volume.
- **Edits video:** cut, extend with black or a frozen picture, join another video, replace or mix the audio.
- **Covers and tags**, M3U8 playlists, favorites, 10-band equalizer and sleep timer.
- **Equalizer per song:** each song can remember its own; the rest use the general one.
- **Whole folders to a playlist**, new or existing, subfolders included and without duplicates.
- **Music outside the app:** △ in PLAYING, then "Keep playing outside the app". The app closes and the list goes on in LiveArea or during games (MP3, M4A, AAC and WAV, no equalizer). It can start by itself when you press PS. O + right / left changes song.
- **Music over Wi-Fi (FTP):** play what is on your PC without copying it, or turn the Vita into an FTP server. Others can read, add and replace files, never delete. Only inside the app.
- **Video color:** nine filters plus brightness, contrast, saturation, temperature and tint.
- **Covers for many files:** one image for a whole folder, the selected files or a single one.
- **Manual** in the LiveArea booklet, in Spanish and English.
- **Five backgrounds** that react to the music, thirteen sound themes and ten color palettes plus your own.
- **12 languages**, chosen on first launch and changed in SETTINGS.
- Keeps playing with the screen off; L / R change tracks without turning it on.

## Install

1. Download `SOUNDEDGEVIDEO.vpk` from **Releases**.
2. Turn on "Enable unsafe homebrew" in HENkaku Settings; it is needed to read `ux0:music` and `ux0:video`.
3. Copy the file to the Vita and install it with VitaShell.
4. Copy your music to `ux0:music` and your videos to `ux0:video`.

It installs over previous versions and keeps playlists and settings.

## Notes

- Bluetooth: the app can reconnect your headphones or speaker each time it opens, in the order you choose (SETTINGS > BLUETOOTH). New devices are paired in the console Settings. If the console does not let the app use Bluetooth, a minimal kernel module is loaded until the next restart; `config.txt` is not touched.
- The screen can turn itself off during music: SETTINGS > SCREEN OFF, from 15 seconds to 5 minutes. There you can also choose L / R or the left / right arrows to change songs, and up / down to change playlist. SELECT or START turn it back on.
- To listen with the screen off, use the screen-off option instead of the power button.
- FTP is not encrypted. Use it on your home network.
- Texts live in `i18n/`, one file per language, same line in every file. The translations were made by an AI, so corrections from native speakers are welcome.
- Controls, build steps and credits are in the [Spanish README](README.md). License: GPL v3.
- Restart the console after updating. If music cannot continue outside the app, the message shows a code: `A4` means LiveArea is low on memory (with the free KB), `A5` a resource the console refused. With little free memory the music plays without the loading notice.
