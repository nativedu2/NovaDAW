<h1 align="center">Manual de NovaDAW3</h1>

<p align="center"><b>v4.82 — la build más estable hasta ahora</b><br>
Guía ilustrada de cómo se usa todo.</p>

---

## Índice

1. [La interfaz de un vistazo](#1-la-interfaz-de-un-vistazo)
2. [Panel (arreglo) y Lanzador (sesión)](#2-panel-arreglo-y-lanzador-sesión)
3. [El navegador de sonidos](#3-el-navegador-de-sonidos)
4. [Grabar audio y MIDI](#4-grabar-audio-y-midi)
5. [Comping por tomas y «Comp → clip»](#5-comping-por-tomas-y-comp--clip)
6. [Editor de audio (warp, fundidos, ganancia)](#6-editor-de-audio)
7. [Editor MIDI (piano roll)](#7-editor-midi-piano-roll)
8. [El mezclador](#8-el-mezclador)
9. [Dispositivos y plugins](#9-dispositivos-y-plugins)
10. [Los 10 plugins VST3](#10-los-10-plugins-vst3)
11. [Groove Pool](#11-groove-pool)
12. [IA: separar stems y audio → MIDI](#12-ia-separar-stems-y-audio--midi)
13. [Exportar](#13-exportar)
14. [Atajos de teclado](#14-atajos-de-teclado)

---

## 1. La interfaz de un vistazo

![Vista de arreglo de NovaDAW3](../../img/novadaw3/01-arreglo.png)

De arriba abajo:

- **Barra de transporte** (arriba): reproducir/parar/grabar, metrónomo (◆), bucle (↻), TAP,
  tempo, compás, posición, y a la derecha **Master**, limitador (**LIM**), teclado musical
  (**TECLA**), **MIDI** y el **dispositivo de audio** (ASIO/WASAPI).
- **Barra de edición** (debajo): Cortar, Copiar, Pegar, Duplicar, Partir, Tijera, Borrar,
  Loop, Consolidar y la **Rejilla** de cuantización.
- **Navegador** (izquierda): sonidos, baterías, instrumentos, efectos, grooves, plantillas…
- **Zona de pistas** (centro): cada pista con su entrada, salida, envíos y botones
  **AU/M/S** (automatización, mute, solo) y la línea de tiempo por compases.
- **Panel inferior** con tres pestañas: **Dispositivos**, **Editor** y **Mezclador**.

> Consejo: pasa el ratón por encima de cualquier control y abajo del todo verás qué hace.

---

## 2. Panel (arreglo) y Lanzador (sesión)

Arriba a la derecha tienes **Lanzador · Panel · Grabador**:

- **Panel** = vista de **arreglo** (línea de tiempo lineal, para montar la canción).
- **Lanzador** = vista de **sesión** (celdas de clips que disparas en vivo, estilo Ableton).

![Vista de lanzador / sesión](../../img/novadaw3/04-lanzador.png)

En el **Lanzador**, cada pista tiene celdas: haz clic en una para lanzar su clip; se
sincroniza a la cuantización de lanzamiento. Ideal para improvisar y construir ideas.

---

## 3. El navegador de sonidos

A la izquierda, en **Colecciones → Sonidos**, tienes las categorías (Bajos, Pads, Leads,
Teclas, Baterías…). Arrastra un sonido a una pista para cargarlo, o usa **Buscar…** para
filtrar. **Grooves** y **Plantillas** también viven aquí.

---

## 4. Grabar audio y MIDI

1. Elige la **entrada** de la pista (menú *Entrada* en la cabecera o en el mezclador).
2. Arma la pista con el botón de **grabación** (●) de la pista.
3. Opcional: activa la **claqueta** de entrada (1, 2 o 4 compases) y el **tempo**.
4. Pulsa **Grabar** (● de la barra de transporte) y toca.

La grabación es **lineal** (ya no se corta cada 2 compases). Si quieres grabar en un tramo
concreto, activa el **bucle** marcándolo con el ratón en la regla superior (se imanta a los
compases); si el bucle está desactivado, la línea amarilla no aparece y no hace nada.

En pistas de **instrumento**, la grabación captura **MIDI** (incluido pitch-bend / MPE).

---

## 5. Comping por tomas y «Comp → clip»

Cada vez que grabas sobre la misma pista se añade una **toma** en su propio carril, y **cada
toma sale de un color distinto**. La fila de arriba es el **resultado del comp**.

- **Elegir lo mejor de cada toma:** arrastra sobre el carril de la toma que quieras, en los
  compases que quieras. Ese tramo se «sube» al comp y conserva el color de su toma, así ves
  de dónde viene cada trozo.
- **Llevar el comp al editor:** cuando te guste, **clic derecho en la cabecera de la pista →
  «Comp → clip (editar)»**. NovaDAW funde el comp (el audio elegido, en seco) en **un solo
  clip**, lo coloca en la pista y lo abre en el **Editor**.
- Si prefieres el audio con los **efectos integrados**, usa **«Aplanar a audio»**.

---

## 6. Editor de audio

Pestaña **Editor** (con un clip de audio seleccionado):

![Editor de audio](../../img/novadaw3/02-editor-audio.png)

Desde aquí ajustas el clip: **ganancia**, **fundidos** de entrada/salida, **transposición**
y **detune**, **panorama**, y el **Warp** (estirar el audio para cuadrarlo al tempo). El warp
usa un motor de alta calidad con varios modos (percusivo, tonal, complejo…).

---

## 7. Editor MIDI (piano roll)

Pestaña **Editor** con un clip MIDI:

![Piano roll](../../img/novadaw3/05-piano-roll.png)

Dibuja y edita notas con el lápiz, ajusta **velocidad**, **probabilidad** (chance) y
**pitch-bend por nota (MPE)**. Incluye herramientas MIDI: euclídeo, strum, ornamentos,
recombinar, estirar y aleatorizar velocidad. La **rejilla** controla la cuantización.

---

## 8. El mezclador

Pestaña **Mezclador**:

![Mezclador](../../img/novadaw3/03-mezclador.png)

Cada pista es un canal con:

- **Entrada** y **Salida** (enrutado estilo Ableton: a Master, a un grupo o a un retorno).
- **Monitor** In / Auto / Off.
- **Envíos** A/B con conmutador **pre/post** fader.
- **Pan**, **fader** y medidor.
- **Retornos A/B** para efectos compartidos y, en el **Master**, **crossfader** A/B y medición.

La **automatización** se graba y edita por pista (botón **AU**).

---

## 9. Dispositivos y plugins

Pestaña **Dispositivos**: es la **cadena** de la pista seleccionada. Con el botón **«+»**
añades:

- Efectos **internos** de NovaDAW.
- Un **rack de instrumentos** (con zonas de teclado/velocidad).
- Tus plugins **VST3** y **CLAP** (y los 10 plugins propios de NovaDAW).

Arriba verás los **8 macros** asignables (como en Ableton): asigna un macro a cualquier
parámetro para controlarlo con un solo mando.

NovaDAW detecta los plugins instalados en el sistema **y** los que están en la carpeta
`VST3\` junto al ejecutable (los 10 propios vienen ahí).

---

## 10. Los 10 plugins VST3

Diseños 100 % propios de NovaDAW (no copias de productos comerciales). Instalados, también
funcionan en cualquier otro DAW (Bitwig, Reaper…).

| Plugin | Categoría | Para qué |
|---|---|---|
| **NovaComp** | Dinámica | Compresor (umbral, ratio, ataque, release, makeup, mezcla) |
| **NovaLimiter** | Dinámica | Limitador brickwall con look-ahead |
| **NovaGate** | Dinámica | Puerta de ruido (umbral, hold, rango) |
| **NovaDeEsser** | Dinámica | Quita sibilancias de la voz |
| **NovaEQ** | EQ | Ecualizador de 3 bandas (con Q en medios) |
| **NovaVerb** | Reverb | Reverberación (tamaño, amortiguación, anchura) |
| **NovaDelay** | Delay | Eco estéreo con ping-pong y tono |
| **NovaDrive** | Distorsión | Saturación/calor (tanh) con mezcla paralela |
| **NovaChorus** | Modulación | Coro de 2 voces |
| **NovaFlanger** | Modulación | Flanger con realimentación |

---

## 11. Groove Pool

En **Opciones → Groove Pool…** tienes ~45 grooves organizados por estilo: hip-hop/trap,
house/techno/EDM, funk/soul/R&B, jazz/swing, latino, pop/rock, D&B/breaks y presets MPC.
Elige uno y **Aplicar** para darle el «swing» de ese estilo a la reproducción.

---

## 12. IA: separar stems y audio → MIDI

NovaDAW3 incluye un **instalador de IA** aparte (carpeta `IA/`), basado en herramientas
open-source:

- **Demucs** — separa una mezcla en pistas (batería, bajo, voz, otros). Usa tu **GPU NVIDIA**
  si la tienes.
- **basic-pitch** (Spotify) — transcribe audio a **MIDI polifónico**.

Instálalo una vez con `IA/instalar_IA.bat` (requiere Python 3.9–3.11; la primera vez descarga
PyTorch y los modelos). Luego:

```bat
venv_ia\Scripts\python separar_stems.py "C:\ruta\cancion.wav"
venv_ia\Scripts\python transcribir_a_midi.py "C:\ruta\audio.wav"
```

---

## 13. Exportar

Desde **Archivo → Exportar** generas el audio de la canción (WAV). El **limitador** del
Master (botón **LIM**) te protege de picos al exportar.

---

## 14. Atajos de teclado

| Acción | Atajo |
|---|---|
| Reproducir / Parar | Barra espaciadora |
| Grabar | (botón ● de transporte) |
| Deshacer / Rehacer | Ctrl+Z / Ctrl+Mayús+Z |
| Consolidar clips | Ctrl+J |
| Bucle (activar/desactivar) | Ctrl+L |
| Renombrar pista/clip | F2 / doble clic |
| Partir en el cursor | Ctrl+clic con la Tijera |

---

<p align="center"><sub>NovaDAW3 · software libre (GPL-2.0) · hecho con cariño para quien hace música.</sub></p>
