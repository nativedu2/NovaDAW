<h1 align="center">NovaDAW3</h1>

<p align="center">
  <img src="img/novadaw3/01-arreglo.png" alt="NovaDAW3 — arreglo multipista" width="100%">
</p>

<p align="center">
  <b>La versión más estable de NovaDAW hasta ahora.</b><br>
  Una estación de audio digital (DAW) completa en Qt, con 10 plugins VST3 propios e IA opcional.<br>
  Windows&nbsp;x64&nbsp;·&nbsp;VST3&nbsp;·&nbsp;CLAP&nbsp;·&nbsp;ASIO&nbsp;/&nbsp;WASAPI&nbsp;·&nbsp;Español&nbsp;/&nbsp;English
</p>

<p align="center">
  <a href="descargas/NovaDAW3/NovaDAW3-Instalador-Completo-con-Fuentes.exe"><b>⬇️ Descargar NovaDAW3 (instalador completo)</b></a> &nbsp;·&nbsp;
  <a href="docs/NovaDAW3/NOVEDADES-v5.10.md"><b>✨ Novedades v5.10</b></a> &nbsp;·&nbsp;
  <a href="docs/NovaDAW3/MANUAL.md"><b>📖 Manual ilustrado</b></a> &nbsp;·&nbsp;
  <a href="fuente/"><b>💻 Código fuente</b></a>
</p>

<p align="center">
  <img alt="Versión" src="https://img.shields.io/badge/NovaDAW3-v5.19-f5c400">
  <img alt="Estable" src="https://img.shields.io/badge/la%20build%20m%C3%A1s%20estable-brightgreen">
  <img alt="Plataforma" src="https://img.shields.io/badge/Windows-x64-2d2d2d">
  <img alt="Formatos" src="https://img.shields.io/badge/VST3%20%C2%B7%20CLAP-gold">
  <img alt="Licencia" src="https://img.shields.io/badge/licencia-GPL--2.0-blue">
  <img alt="Precio" src="https://img.shields.io/badge/precio-gratis-brightgreen">
</p>

---

## Qué es

NovaDAW3 es una estación de audio digital (DAW) para Windows x64: grabación, arreglo,
edición de audio y MIDI, warp, mezclador, lanzador de clips (estilo sesión), comping a
color, racks de instrumentos, automatización, y hospedaje de plugins **VST3** y **CLAP**.
El motor de audio está escrito en C; la interfaz en C++/Qt.

### Lo que puede hacer

- **Grabación y comping** multipista (mono/estéreo), tomas a color en carriles, claqueta de
  entrada y **comping → clip** en un clic.
- **Warp / cuantización de audio** de alta calidad para alinear el audio a la rejilla.
- **Mezclador completo**: volumen, panorama, envíos pre/post, grupos, retornos, sidechain y
  automatización.
- **Editores pro**: piano roll de MIDI (con MPE) y editor de audio con ganancia, fundidos,
  warp y transitorios.
- **10 plugins VST3 propios** (ver abajo) + carga de tus propios VST3 / CLAP.
- **IA opcional**: separación de stems (Demucs) y audio→MIDI (basic-pitch), con GPU NVIDIA.
- **Grooves por estilo**: Groove Pool ampliado (hip-hop, house, funk, jazz, latino, D&B, MPC…).
- **ASIO / WASAPI** para baja latencia (Focusrite, ASIO4ALL, etc.).

---

## 🧩 Los 10 plugins VST3

| Plugin | Categoría | Parámetros principales |
|---|---|---|
| **NovaComp** | Dinámica | Umbral, Ratio, Ataque, Release, Makeup, Mezcla |
| **NovaLimiter** | Dinámica | Ganancia, Techo, Release (con look-ahead) |
| **NovaGate** | Dinámica | Umbral, Ataque, Hold, Release, Rango |
| **NovaDeEsser** | Dinámica | Frecuencia, Umbral, Reducción |
| **NovaEQ** | EQ | 3 bandas: graves/medios (con Q)/agudos + salida |
| **NovaVerb** | Reverb | Tamaño, Amortiguación, Anchura, Mezcla |
| **NovaDelay** | Delay | Tiempo, Realimentación, Tono, Ping-Pong, Mezcla |
| **NovaDrive** | Distorsión | Drive, Tono, Mezcla, Salida |
| **NovaChorus** | Modulación | Velocidad, Profundidad, Mezcla |
| **NovaFlanger** | Modulación | Velocidad, Profundidad, Realimentación, Mezcla |

Diseños 100 % propios de NovaDAW, no copias de productos comerciales. Se cargan en NovaDAW
(**Dispositivos → +**) y, instalados, en cualquier otro DAW (Bitwig, Reaper…).

---

## 📥 Descargar e instalar

- **Instalador (recomendado):** [`NovaDAW3-Instalador.exe`](descargas/NovaDAW3/NovaDAW3-Instalador.exe)
  — instala el programa **y** los 10 plugins (para todos los DAW), con accesos directos y desinstalador.
- **Portátil:** [`NovaDAW3-v4.91.zip`](descargas/NovaDAW3/NovaDAW3-v4.91.zip) — descomprime y ejecuta
  `NovaDAW3.exe` (deja los `.dll`, `platforms\` y `VST3\` al lado).
- **Solo plugins (instalador):** [`NovaDAW3-Plugins-Instalador.zip`](descargas/NovaDAW3/NovaDAW3-Plugins-Instalador.zip)
  — instala los 10 plugins VST3 en el sistema (a prueba de bloqueos).
- **Solo plugins (portátil):** [`NovaDAW3-Plugins-VST3.zip`](descargas/NovaDAW3/NovaDAW3-Plugins-VST3.zip)
- **IA:** [`NovaDAW3-IA.zip`](descargas/NovaDAW3/NovaDAW3-IA.zip) · fuentes en [`IA/`](IA)

> El instalador no está firmado con certificado de pago: Windows SmartScreen puede avisar la
> primera vez → *Más información → Ejecutar de todas formas*.

---

## ✨ Novedades de v5.10 — tocar en vivo con MIDI + piano roll a toda altura

> Detalle completo con imágenes: **[Novedades v5.10](docs/NovaDAW3/NOVEDADES-v5.10.md)**

- **🎹 Tocar en vivo con teclado/controlador MIDI.** Nuevo botón **EN VIVO** en el
  transporte: el teclado hace sonar en tiempo real el instrumento de la pista
  seleccionada (bajos muestreados Growly/Swag o sintetizador). Motor polifónico de
  **24 voces**, con velocidad, ataque anti-clic y liberación suave; respeta los
  mandos del instrumento y los cambios se oyen al instante.

  <img src="img/novadaw3/v510-transporte-envivo.png" alt="Botón EN VIVO" width="55%">

- **Piano roll a toda altura.** El editor de piano llena todo el panel y se
  desplaza por un rango completo (**C1–B6**); al abrir un clip se **centra solo**
  en sus notas.

  <img src="img/novadaw3/v510-pianoroll-octavas.png" alt="Piano roll con octavas" width="100%">

- **Octava siempre visible.** Cada tecla blanca muestra su nombre + octava
  (C3, D3, E3…), con el *do* en negrita.

- **Recordatorio:** el instrumento aparece en **Dispositivos** y su editor
  (selector de voz + 6 mandos: tono, ataque, liberación, pegada, drive, nivel)
  abre con doble clic.

  <img src="img/novadaw3/v510-editor-bajo.png" alt="Editor del bajo" width="55%">

---

## 📝 Novedades de v4.91 — grabación, warp y editor

- **Compensación de latencia al grabar:** lo que tocas cae en la rejilla (no desfasado).
  Ajustable en *Opciones → Compensación de grabación (ms)*.
- **Warp con marcadores estilo Ableton** en el editor: doble clic crea un marcador,
  lo arrastras a la rejilla y el audio se estira con **Rubber Band (Complex)**. Botón
  *Warp → rejilla* para hacerlo de una vez; pseudomarcador gris sobre los transitorios.
- **Warp por toma** y **volcado del comp a una pista de audio** (clic derecho en un carril).
- **La línea de tiempo pasa por el editor** (cursor de reproducción).
- **Guardado estilo Ableton:** cada proyecto en su carpeta y con su nombre.
- **Editor con zoom por todos los lados** (rueda = horizontal, Ctrl+rueda = vertical).
- Comping sin pasadas mudas.

## 📝 Novedades de v4.89 — rendimiento en proyectos grandes

- **Streaming de audio desde disco.** Los clips grandes se leen del disco por bloques mientras
  suenan (hilo lector dedicado + búfer circular por clip), en vez de cargar todo el audio en RAM.
  Muchísima menos memoria en proyectos grandes. El audio en streaming es idéntico al de RAM
  (temporales en float32, sin pérdida); los clips cortos siguen en RAM; warp/tono se pre-renderizan
  a un temporal; y hay **vuelta automática a RAM** si el disco no da abasto. Activable en
  *Opciones → Streaming de disco*.
- **Apertura instantánea de proyectos** (v4.88): la onda se guarda en el propio `.ndaw`, así que
  abrir un proyecto grande ya no recalcula los picos de cada WAV.
- **Cada plugin con su propia pantalla** (v4.87): los 10 plugins VST3 tienen interfaz propia y
  distinta, con mandos mapeados a sus parámetros (doble clic sobre el plugin en *Dispositivos*).

### Antes, en v4.82
- **10 plugins VST3 propios** incluidos + instalador único (programa + plugins).
- **Comping → clip**, **grooves por estilo**, comping pulido (imantado a compases, color por toma),
  protección de denormales y de-esser reescrito.

Historial completo en [NOTAS-DE-VERSION.md](NOTAS-DE-VERSION.md).

---

## 💻 Compilar desde el código

Código completo en [`fuente/`](fuente) (programa + plugins + scripts).
Requisitos: `mingw-w64`, Qt 5.15.2 (mingw) y, opcional, `nsis` para el instalador.

```bash
bash fuente/build_cross.sh     # NovaDAW3.exe (Windows)
bash fuente/build_plugins.sh   # los 10 plugins VST3 (+ instalador si hay NSIS)
```

Detalles en [`fuente/COMO_COMPILAR.txt`](fuente/COMO_COMPILAR.txt) y en la
[documentación de NovaDAW3](docs/NovaDAW3/).

---

## 🌍 Un proyecto de software libre

NovaDAW3 no es solo *gratis* — es **software libre**. Se publica bajo la **GPL-2.0**, la
licencia que garantiza cuatro libertades a cualquiera que lo reciba: **usarlo** para lo que
quiera, **estudiar** cómo funciona (el código está aquí, entero), **modificarlo** a su gusto
y **compartirlo** —tal cual o con sus cambios— con quien quiera.

La idea detrás del proyecto es sencilla: **producir música no debería depender de licencias
caras**. Una DAW profesional y un buen puñado de plugins pueden costar cientos de euros, y no
todo el mundo puede pagarlos — estudiantes, gente que empieza, proyectos sin presupuesto. Si
las herramientas son libres, el talento deja de estar limitado por el bolsillo.

Por eso NovaDAW3:

- **Es abierto de verdad.** No hay versión «pro» de pago ni funciones recortadas: todo el
  código del programa y de los 10 plugins está publicado en este repositorio.
- **Se puede auditar.** Al estar el código a la vista, cualquiera puede revisar qué hace
  (y qué *no* hace) con sus datos y su equipo.
- **Es copyleft.** La GPL hace que todo lo que se construya a partir de NovaDAW3 siga siendo
  libre: lo que es de todos, sigue siendo de todos.
- **Se apoya en hombros de gigantes.** Está hecho con otras piezas de software libre (Qt,
  Rubber Band, CLAP y más), cada una acreditada en [THIRD-PARTY.md](THIRD-PARTY.md). Devolver
  algo a ese ecosistema es parte del trato.

Si NovaDAW3 te sirve, la mejor forma de apoyarlo es **usarlo, compartirlo y, si puedes,
contribuir** — con código, con documentación, reportando fallos o, simplemente, haciendo
música con él.

---

## ⚖️ Licencia

Código bajo **GPL-2.0** (ver [LICENSE](LICENSE)). Los plugins son diseños propios de NovaDAW.
Componentes de terceros y sus licencias en [THIRD-PARTY.md](THIRD-PARTY.md).
Privacidad en [PRIVACIDAD.md](PRIVACIDAD.md).

---

## 💛 Donativos

NovaDAW3 es gratis y seguirá siéndolo. Si te sirve y quieres apoyar el proyecto:
**[💛 Donar con PayPal](https://www.paypal.com/donate/?business=info%4043aye3.es&item_name=NovaDAW%20-%20software%20libre&currency_code=EUR)**.
