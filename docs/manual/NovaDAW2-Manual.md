# NovaDAW2 — Manual de usuario

**Estación de audio digital · entorno Qt sobre motor en C · versión 0.52**

Grabación, edición, warping, instrumentos, efectos VST3/CLAP, mezcla y herramientas de IA
(separación de stems y transcripción a MIDI) en una aplicación nativa de Windows, rápida y estable.

![Vista principal de NovaDAW2](img/01-vista-principal.png)

---

## Índice

1. [Introducción](#1-introducción)
2. [Instalación](#2-instalación)
3. [La interfaz de un vistazo](#3-la-interfaz-de-un-vistazo)
4. [Barra de transporte](#4-barra-de-transporte)
5. [Menú superior](#5-menú-superior)
6. [El navegador](#6-el-navegador)
7. [Pistas](#7-pistas)
8. [Selección múltiple de pistas](#8-selección-múltiple-de-pistas)
9. [Clips y barra de edición](#9-clips-y-barra-de-edición)
10. [El Editor (panel inferior)](#10-el-editor-panel-inferior)
11. [Warp y tempo del audio](#11-warp-y-tempo-del-audio)
12. [IA: stems y transcripción](#12-ia-stems-y-transcripción)
13. [El Mezclador](#13-el-mezclador)
14. [El Lanzador (sesión)](#14-el-lanzador-sesión)
15. [Dispositivos y plugins](#15-dispositivos-y-plugins)
16. [Entradas y ASIO](#16-entradas-y-asio-focusrite)
17. [Exportar la mezcla](#17-exportar-la-mezcla)
18. [Atajos de teclado](#18-atajos-de-teclado)
19. [Formatos de proyecto](#19-formatos-de-proyecto)

---

## 1. Introducción

NovaDAW2 es una estación de audio digital (DAW) para Windows. Combina un **entorno gráfico en Qt** con el
**motor de audio en C original de NovaDAW**, de modo que la reproducción, la grabación y el procesado son
rápidos, fiables y estables, con una interfaz moderna inspirada en el flujo de trabajo de Ableton Live.

- **Arreglo** lineal con pistas, clips y ondas reales.
- **Lanzador** (vista de sesión) con escenas y slots de clip.
- **Editor** inferior para audio (warp, transcripción, detección de tempo) y MIDI (piano-roll, partitura y tablatura).
- **Mezclador** con envíos, retornos y bus máster.
- **Instrumentos y efectos** propios, más plugins **VST3** y **CLAP**.
- **Entradas Focusrite** (hasta 8 canales mono y estéreo) por **ASIO**.
- **IA** opcional: separación de stems y transcripción de audio a MIDI.

NovaDAW2 se instala en su propia carpeta (`C:\Program Files\NovaDAW2`) y convive con el NovaDAW original en C
sin interferir con él; comparte, eso sí, la caché de plugins.

## 2. Instalación

1. Ejecuta `NovaDAW2-Instalador.exe`. Instala en `C:\Program Files\NovaDAW2` y crea el acceso directo.
2. Abre NovaDAW2. El icono aparece en la ventana y en la barra de tareas.
3. **IA (opcional):** ejecuta una sola vez `Instalar-IA-NovaDAW2.bat`. Instala un Python portable y las
   dependencias en tu usuario, sin tocar el Python del sistema. Solo es necesario para «Separar stems» o
   «Transcribir → MIDI».

> NovaDAW2 es independiente del NovaDAW original: distinta carpeta, distinto ejecutable. Instalar o actualizar
> uno no afecta al otro.

## 3. La interfaz de un vistazo

La ventana se divide en cinco zonas: **menú superior**, **barra de transporte**, **navegador** (izquierda),
**área central** (Arreglo o Lanzador) y **panel inferior** (Dispositivos, Editor, Mezclador). Los separadores
entre paneles son arrastrables.

![Vista principal](img/01-vista-principal.png)

## 4. Barra de transporte

De izquierda a derecha: **▶ / ■ / ●** (reproducir, parar, grabar); **AUT** (automatización), **◆** (metrónomo),
**↻** (bucle); **BPM**, **compás**, **posición** y **tiempo**; **Lanzador / Panel**; **Grabador**, medidor
**Master** y **LIM** (limitador del máster); **selector de driver** (WASAPI / ASIO) y **DSP%**.

Haz clic en el tempo o el compás para editarlos; clic en el selector de driver para elegir la salida de audio.

> Haz clic en cualquier punto de la **línea de tiempo** (la regla, sobre las pistas) para llevar el cabezal de
> reproducción a ese punto; arrastra para desplazarlo. `Shift`+arrastrar fija la región de bucle.

## 5. Menú superior

**Archivo** — Abrir proyecto… (`.ndaw` y `.ndz`, incluidos los del NovaDAW original) · Guardar · Guardar como… ·
Recuperar autoguardado… · Exportar mezcla… (WAV 16 bits, MP3, FLAC, AIFF).

**Editar** — Deshacer · Rehacer · Duplicar clip · Borrar clip · Cuantizar notas (1/4, 1/8, 1/16).

**Crear** — Pista de audio · Pista de instrumento · Pista de grupo · Pista de retorno · Clip MIDI.

**Opciones** — Metrónomo · Bucle · Aprender MIDI (mapear controlador) · Claqueta antes de grabar (0/1/2
compases) · Automatización de tempo · Añadir/quitar cambios de tempo · Instalar IA.

**Ayuda** — Manual de NovaDAW2… · Atajos de teclado… · Acerca de.

## 6. El navegador

El panel izquierdo organiza el material por categorías. **Doble clic** añade el elemento a una pista:
**Sonidos**, **Baterías**, **Instrumentos** (NovaSynth, sinte FM, supersierra, bajo mono, piano eléctrico,
órgano, caja de ritmos, sampler, Drum Rack, instrumento externo…), **Efectos de audio**, **Efectos MIDI**,
**Envolventes**, **Plugins** (VST3/CLAP), **Clips**, **Acordes** y **Muestras**.

![Navegador de instrumentos](img/07-navegador.png)

## 7. Pistas

Cada cabecera muestra: **IN** (armar) · **M** (silenciar) · **S** (solo) · **A** (automatización), el
desplegable de **RUTEO** (entrada), los **Envíos** y el **fader** de volumen/panorama.

Clic derecho en el nombre: Armar, Silenciar, Solo, automatización de volumen/panorama/dispositivo, **Nuevo
grupo**, **Mover al grupo**, **Añadir carril de toma (comping)**, **Color**, **Renombrar**, **Duplicar pista**
y **Aplanar a audio (consolidar)**.

- **Grupos y comping** — agrupa pistas para plegarlas; el comping añade carriles de toma para componer la toma
  definitiva, imantada al pulso.
- **Automatización** — el botón **A** muestra el carril; clic para crear puntos, arrástralos (admiten curva).

## 8. Selección múltiple de pistas

Mantén **Ctrl** y haz clic en la cabecera de varias pistas para seleccionarlas en grupo (borde azul). Después,
**Supr** las borra todas, o clic derecho → **Eliminar pista** actúa sobre el grupo. Un clic normal deshace la
selección.

## 9. Clips y barra de edición

Arriba a la derecha del arreglo está la barra **«Editar clip»**: Cortar · Copiar · Pegar · Duplicar · Partir ·
Borrar · Loop · Encajar.

Clic derecho sobre un clip: Duplicar, Partir en el cursor, Borrar, Transponer…, Ganancia…, Color. En clips
MIDI, **Herramientas MIDI**: Legato, Humanizar, Rampa de velocidad, Plegar a escala, Acorde, Arpegiar, Invertir
notas, Octava ±12, Doble/Mitad de velocidad.

## 10. El Editor (panel inferior)

Tres pestañas: **Dispositivos**, **Editor** y **Mezclador**. El Editor cambia según el clip seleccionado.

**Editor de audio** — zoom con la rueda del ratón sobre la onda; Detectar ataques (Warp) con sensibilidad;
modo de warp (Complex, Beats, Tones, Texture, Re-Pitch, Complex Pro) y HiQ; Transcribir → MIDI; Separar stems
(IA); **Encajar tempo** y **Warp transcr.** (fila inferior); Rejilla y Cuantizar ataques; carril de envolventes.

![Editor de audio](img/02-editor-audio.png)

**Editor MIDI (piano-roll)** — vistas Piano / Partitura / Tablatura; barra de figuras (teclas `1`–`5`:
redonda…semicorchea, `.` puntillo, `0` silencio); carril de Velocity / Volumen / Panorama / Transporte / Afinación.

![Editor MIDI](img/04-editor-midi.png)

## 11. Warp y tempo del audio

![Warp con marcadores](img/03-warp.png)

- **Detectar ataques (Warp)** coloca marcadores en los transitorios.
- **Encajar tempo** — detecta el BPM del audio y lo estira a sus compases automáticamente.
- **Warp transcr.** — crea marcadores de warp a partir de la transcripción (notas detectadas). Primero pulsa
  **Transcribir → MIDI**; mientras no haya transcripción, el botón está atenuado.
- Bajo la onda aparece una franja con la **transcripción** como referencia.

Arrastra un marcador para estirar, clic para añadir, clic derecho para borrar.

## 12. IA: stems y transcripción

Con un clip de audio seleccionado: **Separar stems (IA)** divide el audio (voz, batería, bajo, otros) y
**Transcribir → MIDI** convierte el audio en notas. Requieren el componente de IA (menú **Opciones → Instalar
IA**, o `Instalar-IA-NovaDAW2.bat`); solo se instala una vez.

## 13. El Mezclador

![Mezclador](img/05-mezclador.png)

Cada canal muestra sus **envíos** a los retornos, el **panorama**, el **fader** y **silencio/solo**. Los
retornos (Reverb, Delay) y el **Master** aparecen a la derecha.

## 14. El Lanzador (sesión)

![Lanzador](img/06-lanzador.png)

Cada columna es una pista; cada fila, una **escena**. Clic en un slot lanza su clip; clic en la cabecera de
escena lanza la fila entera; clic derecho en un slot para la **follow action**. La fila inferior de cada pista
detiene su reproducción.

## 15. Dispositivos y plugins

La pestaña **Dispositivos** muestra la cadena de la pista: instrumentos y efectos en serie con sus mandos; el
botón **+** añade dispositivos. Clic derecho en un dispositivo: Bypass, Editar rack, mover ◂/▸, Guardar/Cargar
preset, Quitar. Los plugins con editor propio muestran **Ventana ⧉** para abrir su interfaz nativa.

![Plugins VST3/CLAP](img/08-plugins.png)

NovaDAW2 escanea las carpetas estándar de **VST3** y **CLAP** (incluidos los del NovaDAW original) y comparte la
caché, de modo que tus instrumentos y efectos aparecen sin esperas. Doble clic en un plugin para añadirlo.

## 16. Entradas y ASIO (Focusrite)

NovaDAW2 admite **hasta 8 canales de entrada**, en **mono** (Entrada 1–8) o en **pares estéreo** (1+2, 3+4,
5+6, 7+8), más **Monitor**. El ruteo se elige en el desplegable **RUTEO** de cada pista.

En el selector de driver puedes elegir **WASAPI (Windows)** o cualquier **ASIO** instalado, como el **Focusrite
USB ASIO**. Con ASIO activo se muestran nombre, frecuencia, tamaño de búfer y entradas, y se habilita el
**Panel de control ASIO…**.

## 17. Exportar la mezcla

**Archivo → Exportar mezcla…**: formato WAV (16 bits), MP3, FLAC o AIFF, con bitrate para MP3 (128/192/256/320
kbps). El atajo `Ctrl+E` exporta rápidamente a WAV junto al proyecto.

## 18. Atajos de teclado

| Atajo | Acción |
|---|---|
| `Espacio` | Reproducir / parar |
| `Inicio` | Ir al principio |
| `C` | Partir el clip en el cursor |
| `Q` / `Shift+Q` | Cuantizar a 1/16 / con swing |
| `F` | Encajar el proyecto en la vista |
| `M` / `L` | Metrónomo / Bucle |
| `←` / `→` | Desplazar el clip (con `Shift`, en 1/16) |
| `Supr` | Borrar clip o pistas seleccionadas |
| `Ctrl`+clic | Selección múltiple de pistas |
| `Ctrl+C` / `X` / `V` | Copiar / Cortar / Pegar clip |
| `Ctrl+D` | Duplicar clip |
| `Ctrl+Z` / `Ctrl+Y` | Deshacer / Rehacer |
| `Ctrl+S` | Guardar |
| `Ctrl+E` | Exportar mezcla a WAV |
| `Ctrl+G` | Crear grupo con la pista |
| `Ctrl+M` | Aprender MIDI |
| `1`–`5` | Figura MIDI: redonda, blanca, negra, corchea, semicorchea |
| `.` / `0` | Puntillo / silencio (edición MIDI) |

## 19. Formatos de proyecto

- **.ndaw** — proyecto de NovaDAW.
- **.ndz** — proyecto comprimido (incluye las muestras).

NovaDAW2 abre ambos, incluidos los proyectos del NovaDAW original en C. El autoguardado permite recuperar el
trabajo desde **Archivo → Recuperar autoguardado…**.

---

*NovaDAW2 (Qt) · versión 0.52 · motor en C · documentación del proyecto **nativedu2/NovaDAW**.*
