# NovaDAW3 — Qué es, qué puedes hacer y todo lo avanzado

**NovaDAW3** es un DAW (estación de audio digital) propio para **Windows**, con motor de audio en C/C++,
interfaz en Qt y soporte de plugins **VST3** (y CLAP). Graba y edita audio y MIDI, aloja instrumentos y
efectos de terceros (Native Instruments, etc.), y trae un flujo de trabajo inspirado en Ableton Live.

Este documento resume **qué puedes hacer ahora** y **todos los cambios** de esta ronda de trabajo
(aprox. v5.37 → v5.53). El changelog versión a versión está en `NOTAS-DE-VERSION.md`.

---

## 1. Qué puedes hacer ahora (resumen de funciones)

### Instrumentos y efectos VST3
- Cargar **instrumentos** (Kontakt, Komplete Kontrol, Massive, FM8, Maschine…) y **efectos** (Raum,
  Guitar Rig, Ozone…) de cualquier fabricante.
- **Tocar en vivo** con el teclado/controlador MIDI: la pista armada suena por su instrumento VST3 en
  tiempo real. También entra el MIDI de la guitarra (Fishman TriplePlay).
- **GUI nativa** del plugin dentro de NovaDAW (ventana contenedora para Kontakt, etc.).
- Detección **instrumento/efecto por la subcategoría estándar VST3** (no por marca): los instrumentos
  generan sonido desde MIDI y los efectos procesan el audio de la pista. Esto arregla casos como **Raum**
  (reverb que recibe MIDI) que antes se quedaban mudos.
- Las instancias se **conservan** al reconstruir el motor (pool de plugins): no se reinician al editar.

### Grabación y secuenciación MIDI
- **Grabar MIDI** creando un clip que va creciendo, con las notas guardadas en el piano roll; el
  instrumento suena **mientras grabas**.
- Al meter un instrumento, la **pista toma el nombre** del instrumento (como Ableton).

### Editor MIDI (piano roll) — ahora completo
- Mismas opciones que el editor de audio: **regla de tiempo**, **rejilla** (1/4, 1/8, 1/8T, 1/16, 1/16T,
  1/32), **cabezal de reproducción** (línea de tiempo) y **asas de loop**.
- **Dibujar / Lápiz / Borrar / Probabilidad**, transponer (±1, ±12), **Cuantizar** (ahora a la **rejilla
  elegida**, no a 1/16 fijo), Legato, Doblar, y MIDI Tools (euclídeo, strum, ornamento, recombinar,
  estirar, velocidad aleatoria).
- **Ver el clip completo** y **zoom horizontal**: botón **Encajar** (ajusta el clip a su contenido),
  botones **+ / −** y **Ctrl + rueda** para hacer zoom **hacia el cursor** (izquierda, centro o derecha).
- **Carril de velocidad** bajo el piano roll.

### Bucle del clip MIDI (estilo Ableton)
Basado en la documentación oficial de Ableton Live (Clip View / Editing MIDI):
- Dos **tiradores** en los extremos (uno desde el principio hacia la derecha, otro desde el final hacia la
  izquierda); la **franja central** es el tramo del bucle. Las asas ocupan **toda la altura visible** y se
  agarran en cualquier punto; también puedes **arrastrar el cuerpo** del corchete para mover el tramo.
- Botón **Loop**: **consolida** el clip a ese tramo (sin borrar notas) y lo deja como **unidad de bucle**;
  el transporte reproduce el tramo en bucle en el mezclador.
- **Repetir**: arrastrando el **borde derecho del clip** en el arreglo, la secuencia de notas **se repite**
  para llenar la longitud nueva, y las repeticiones **se dibujan dentro del clip**.
- **Recortar al tramo** deja el clip solo con ese tramo (destructivo, opción aparte).

### Arreglo (arrangement)
- **Reordenar pistas** arrastrando sus cabeceras arriba/abajo.
- **Redimensionar la altura** de cada pista arrastrando su borde inferior.
- **Notas MIDI dibujadas** dentro del clip (mini-preview a todo el alto), con repeticiones si está en bucle.
- **Recortar el clip por ambos lados**: borde derecho y **borde izquierdo** (en MIDI, no destructivo: las
  notas se mantienen en su sitio y reaparecen si estiras de nuevo).
- Comping de tomas, warp estilo Ableton, fundidos, grupos, retornos, sidechain, racks en paralelo.

### Partitura y Tablatura
- Las vistas **Partitura** (pentagrama en clave de sol, con líneas adicionales y sostenidos) y
  **Tablatura** (6 cuerdas, afinación estándar, menor traste posible) muestran las **notas reales del clip
  MIDI**, encajadas al ancho y actualizándose solas.

### Mezclador, exportación y proyecto
- Mezclador con faders, envíos, grupos y retornos.
- **Exportar** el arreglo a WAV.
- **Guardar / abrir proyecto** (`.ndaw`): se guardan pistas, clips (con su audio), notas MIDI, tomas,
  automatización y **los plugins con su ruta**. Al abrir, el motor se reconstruye e **instancia los
  plugins guardados** (reaparecen y se pueden abrir sin tener que reproducir).
- **Barras de progreso** en los procesos de carga: reconstrucción del motor / carga de plugins (muestra el
  nombre del plugin), exportar audio, congelar/aplanar, abrir proyecto e importar audio.

---

## 2. Todos los cambios de esta sesión (por áreas)

### Sonido MIDI e instrumentos
- **Entra el sonido MIDI en Kontakt** y cualquier instrumento con entradas de audio: un plugin es
  instrumento si recibe MIDI (bus de eventos) o no tiene entradas de audio; se activa su bus de eventos y
  se le da silencio en las entradas de audio para que genere desde las notas.
- **Instrumento vs efecto por subcategoría VST3** (`IPluginFactory2`): "Instrument" = instrumento (aunque
  declare entradas de audio, como Kontakt), "Fx" = efecto siempre (aunque reciba MIDI, como Raum). Arregla
  efectos que se quedaban mudos. Criterio del estándar, válido para cualquier fabricante.

### Editor MIDI y bucle
- Editor MIDI con regla de tiempo, rejilla, loop, cabezal y carril de velocidad (paridad con el de audio).
- Bucle estilo Ableton: brace con tiradores en los extremos, mover el tramo, consolidar sin borrar notas,
  repetir arrastrando el borde derecho del clip, y repeticiones dibujadas dentro del clip.
- Ver el clip completo + zoom horizontal (Encajar, +/−, Ctrl+rueda hacia el cursor).
- Botón **Loop** del editor MIDI reconectado (cada editor reclama los botones de la barra al mostrarse).
- **Cuantizar** a la rejilla elegida (inicio y fin, mínimo un paso).
- El botón **Encajar** ajusta el clip a su contenido (crece o se encoge, redondeando al compás).

### Arreglo
- Reordenar y redimensionar pistas; notas dibujadas en el clip; recorte por la izquierda en MIDI.

### Partitura y Tablatura
- Muestran las notas reales del clip MIDI (antes eran vistas de ejemplo con notas fijas).

### Proyecto, UI y rendimiento
- Barras de progreso en las cargas.
- Al abrir un proyecto se instancian los plugins guardados y se muestran.
- Manual del programa (LEEME.txt) actualizado con el bucle MIDI.

---

## 3. Estado actual y pendientes

- **Multisalida (Kontakt/Maschine a varias pistas)**: la base está hecha (el host puede renderizar y
  exponer las salidas), **pero está temporalmente desactivada** porque pedirle varias salidas al plugin en
  la carga impedía que Kontakt y otros NI cargaran. Se reactivará por una vía que **no toca la carga**
  (solo el proceso de audio), con pruebas.
- El ruteo multisalida requiere que la pista del instrumento vaya **antes** que las pistas de audio destino
  para latencia cero.

---

## 4. Compilación (resumen)

- GUI: Qt 5.15.2 (mingw) en Windows; motor de audio en C/C++; cross-compilación deswde Linux con
  `x86_64-w64-mingw32-g++`.
- Instalador NSIS (`installer_full_src.nsi`) → instala en `C:\Program Files\NovaDAW3`.
- Las fuentes completas van en la carpeta `fuente/` (o `fuentes/` del paquete).
- Log de diagnóstico de plugins: `%LOCALAPPDATA%\NovaDAW3\nova_plugin_log.txt`.

---

*Documento generado para acompañar el proyecto NovaDAW3 en GitHub. Para el detalle versión a versión,
ver `NOTAS-DE-VERSION.md`.*
