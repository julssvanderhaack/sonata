# Sonata

Reproductor de música local para Linux, escrito en C++ con Qt 6, FFmpeg y PipeWire.
Pensado para gastar poca CPU y batería en equipos modestos, y para verse bien
junto al escritorio [Omarchy](https://omarchy.org), cuyos colores sigue.

<img src="data/sonata.svg" alt="Icono de Sonata" width="96">

![Sonata con la lista a la izquierda y la letra sincronizada a la derecha](docs/capturas/letra.png)

| Ecualizador | Espectro |
|---|---|
| ![Ecualizador de 10 bandas con su curva](docs/capturas/ecualizador.png) | ![Espectro en tiempo real, en barras](docs/capturas/espectro.png) |

![La biblioteca por álbumes y el espectro en espejo](docs/capturas/biblioteca.png)

| Otro tema, otra tipografía y otros botones | Ajustes |
|---|---|
| ![Sonata con el tema Catppuccin Latte y los botones de macOS a la izquierda](docs/capturas/tema-claro.png) | ![Ajustes: tema, tipografías, esquinas y botones de la ventana](docs/capturas/ajustes.png) |

<img src="docs/capturas/media-pantalla.png" alt="A media pantalla: lista arriba y reproducción debajo" width="420">

*A media pantalla, la lista queda arriba y la reproducción debajo. Las canciones, carátulas y
letras de las capturas son inventadas, y el tema es Cobalt2 de Omarchy (Catppuccin Latte en la clara).*

## Qué hace

- Reproduce cualquier formato de audio que entienda FFmpeg (MP3, FLAC, Opus, Ogg,
  AAC/M4A, WAV, APE, WavPack, WMA…), sin cortes entre pistas con la misma frecuencia
  de muestreo y sin remuestrear: el audio va tal cual a PipeWire, también el
  multicanal (hasta 7.1). Si PipeWire se reinicia, sigue sonando.
- **Letras**: busca un `.lrc` junto al archivo, la letra incrustada en las etiquetas
  o la descarga de [lrclib.net](https://lrclib.net). Las sincronizadas resaltan la
  línea que suena y se puede pulsar una línea para saltar a ella; ±0,5 s para
  ajustar el desfase, que se recuerda para cada canción.
- **Editar etiquetas** (título, artista, álbum, artista del álbum, género, año,
  pista y disco) para corregir canciones mal etiquetadas: clic derecho en la lista
  o en el título de lo que suena, o Ctrl + I. Se guardan en el propio archivo con
  TagLib; con varias canciones seleccionadas solo cambian los campos que edites.
  Al corregir la canción que suena, la letra se vuelve a buscar con los datos
  nuevos. Si el archivo no se puede escribir, la corrección puede quedarse solo en
  Sonata.
- **Biblioteca** con tu música por canciones, álbumes (con carátulas),
  artistas, carpetas y géneros, como en Sonata para Android. Lee las carpetas
  que elijas (por defecto `~/Music`); la primera vez lee las etiquetas y luego
  solo mira qué archivos han cambiado.
- **Cola**: «Reproducir a continuación» y «Añadir a la cola» desde cualquier
  canción, álbum o artista; después la lista sigue por donde iba.
- **Temporizador para dormir**: para dentro de un rato (con un fundido) o al
  acabar la canción.
- **Ecualizador** de 10 bandas con preajustes, los tuyos propios y ajuste
  automático de volumen para no saturar.
- **ReplayGain**, por canción o por álbum, para que todas suenen igual de fuerte.
- Un limitador en lugar de recortar cuando algo pasa de 0 dB, y fundidos
  cortos al pausar, saltar o mover el ecualizador: sin chasquidos.
- **Espectro** en tiempo real: una curva continua de 20 Hz hasta la frecuencia de
  Nyquist de la canción (la mitad de su frecuencia de muestreo). Un clic sobre él
  cambia de estilo — curva, barras, bloques, espejo, línea u onda — y el clic
  derecho deja elegirlo; se recuerda el último.
- **Listas** en pestañas: arrastrar y soltar, búsqueda, ordenar, quitar duplicados,
  importar y exportar M3U.
- Se adapta al tamaño de la ventana: lista y reproducción lado a lado, una encima de
  otra a media pantalla, y compacta en un cuarto de pantalla.
- Controlable desde el escritorio por **MPRIS** (teclas multimedia, `playerctl`,
  barras de estado).
- Una sola instancia: abrir canciones desde el explorador de archivos las añade a la
  ventana que ya está abierta.
- **Ajustes** (Ctrl + , o el menú del logo), aplicados al momento: tema (los 56 de
  Cid y los de Omarchy instalados), tipografía y tamaño de la interfaz y de las
  letras, redondeo de las esquinas, y estilo y posición de los botones de la ventana
  (GNOME, GNOME en caja, KDE, macOS, Windows, Windows clásico, Windows XP, Cid u
  Omarchy; a la derecha, a la izquierda u ocultos).
- Si no se elige tema, sigue los colores del de Omarchy
  (`~/.local/state/omarchy/current/theme/colors.toml`) y cambia con él; sin Omarchy
  usa un tema oscuro propio.
- Interfaz en español.

## Instalar desde el zip

El zip de cada [versión](https://github.com/julssvanderhaack/sonata/releases) trae
el ejecutable ya compilado para x86-64. Está enlazado con las bibliotecas del
sistema, así que necesitas versiones al menos tan recientes como aquellas con las
que se compiló: **Qt 6.12, FFmpeg 9, TagLib 2 y PipeWire 1.x**. En la práctica, una
distribución basada en Arch al día (Arch, Omarchy, EndeavourOS, CachyOS…):

```sh
sudo pacman -S --needed qt6-base ffmpeg taglib pipewire
unzip sonata-1.3.0-linux-x86_64.zip
cd sonata-1.3.0-linux-x86_64
./install.sh            # en ~/.local (sin sudo)
# sudo ./install.sh --system   # para todos los usuarios, en /usr/local
```

`./install.sh --uninstall` (o `sudo ./install.sh --system --uninstall`) lo quita.

Para que sea el reproductor por defecto de tus archivos de música:

```sh
xdg-mime default sonata.desktop audio/mpeg audio/flac audio/ogg audio/x-vorbis+ogg audio/opus audio/mp4 audio/x-m4a audio/wav audio/x-wav
```

En otras distribuciones, o si el ejecutable se queja de alguna biblioteca, compílalo.

## Compilar

Necesitas un compilador con C++20, CMake ≥ 3.20, Qt 6 (Widgets, Network, DBus,
Concurrent), FFmpeg (libavformat, libavcodec, libavutil, libswresample), TagLib ≥ 2
y PipeWire.

```sh
# Arch:   sudo pacman -S --needed base-devel cmake qt6-base ffmpeg taglib pipewire
# Debian/Ubuntu: sudo apt install build-essential cmake qt6-base-dev libavformat-dev \
#                libavcodec-dev libavutil-dev libswresample-dev libtag-dev libpipewire-0.3-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
cmake --install build --prefix ~/.local
```

Los tests se compilan con `-DSONATA_TESTS=ON` y se pasan con
`QT_QPA_PLATFORM=offscreen build/sonata-tests`.

Por defecto se optimiza para el procesador de la máquina que compila
(`-march=native`); `-DSONATA_NATIVE=OFF` genera un ejecutable para cualquier x86-64.

## Atajos de teclado

| Tecla | Acción |
|---|---|
| Espacio | Reproducir / pausa |
| ← / → | −5 s / +5 s (con Mayús: 30 s) |
| Ctrl + ← / → | Canción anterior / siguiente |
| Ctrl + ↑ / ↓ | Volumen |
| Ctrl + O / Ctrl + Mayús + O | Añadir archivos / carpeta |
| Ctrl + F | Buscar en la biblioteca o en la lista |
| Ctrl + B | Biblioteca / listas |
| Ctrl + J | Ir a lo que suena |
| Ctrl + T / Ctrl + W | Nueva lista / cerrar lista |
| Ctrl + L / E / G | Letra / ecualizador / espectro |
| Ctrl + K | Mostrar u ocultar letra, ecualizador y espectro |
| Ctrl + , | Ajustes |
| Ctrl + I | Editar etiquetas (de las seleccionadas o de la que suena) |

## Dónde guarda las cosas

- Listas: `~/.local/share/sonata/playlists/`
- Estado (volumen, ecualizador, posición): `~/.local/state/sonata/state.json`
- Ajustes: `~/.config/sonata/settings.json`
- Ajuste de ±0,5 s de cada letra: `~/.local/share/sonata/lyrics-offsets.json`
- Letras, carátulas e índice de la biblioteca: `~/.cache/sonata/`
- Correcciones de etiquetas guardadas solo en Sonata: `~/.local/share/sonata/tags.json`

## Licencia

[GPL-3.0](LICENSE).
