# Novedades de NovaDAW3 · v5.10

Esta versión se centra en **tocar**: ahora puedes interpretar tus instrumentos
con un teclado MIDI real y el piano roll por fin se trabaja a gusto, a toda
altura y sin perder nunca la referencia de octava.

---

## 1. Tocar en vivo con teclado/controlador MIDI 🎹

Antes el MIDI solo servía para **grabar** (capturar lo tocado y volcarlo al piano
roll). Ahora puedes **tocar en directo**: el teclado hace sonar en tiempo real el
instrumento de la pista que tengas seleccionada.

![Botón EN VIVO en la barra de transporte](../../img/novadaw3/v510-transporte-envivo.png)

### Cómo se usa
1. Conecta tu teclado o controlador MIDI por USB **antes** de abrir NovaDAW3
   (o antes de activar el modo en vivo).
2. Selecciona una pista de **instrumento** que tenga un sonido cargado
   (por ejemplo un bajo muestreado).
3. Pulsa el botón **🎹 EN VIVO** de la barra de transporte.
4. Toca. El sonido sale por la misma salida de audio del proyecto (WASAPI/ASIO).

La barra de estado confirma el teclado detectado (`EN VIVO: ON — teclado: <nombre>`).
Si no hay teclado conectado, lo avisa para que lo conectes y vuelvas a activarlo.

### Qué hace por dentro
- **Motor de voces polifónico** de hasta **24 voces** simultáneas.
- Reacciona a **note-on / note-off** y a la **velocidad** (fuerza) de cada tecla:
  en los bajos muestreados eso elige además la **capa de velocidad** correcta.
- **Ataque anti-clic** (~4 ms) y **liberación suave** al soltar la tecla, para que
  no chasquee.
- Respeta los **mandos del instrumento** (tono, ataque, liberación, pegada, drive,
  nivel). Si mueves un mando mientras tocas, **se oye el cambio al instante**.
- Soporta **"all notes off"** (CC 123) por si tu controlador lo envía al parar.
- El instrumento en vivo **sigue a la pista seleccionada**: cambia de pista y
  cambias de sonido sin tocar nada más.

> Funciona tanto con los **bajos muestreados** (Growly / Swag) como con los
> **presets de sintetizador** (bajos eléctricos, pads, leads…).

---

## 2. Piano roll a toda altura

El editor de piano ocupaba solo una franja pequeña y dejaba hueco vacío debajo.
Ahora **llena todo el panel** y se desplaza por un **rango completo (C1–B6)**.

![Piano roll a toda altura con las notas y las octavas](../../img/novadaw3/v510-pianoroll-octavas.png)

- Al abrir un clip, el piano roll **se centra automáticamente en sus notas**
  (o en C3 si el clip está vacío), así no tienes que buscar dónde escribir.
- Sigue funcionando igual: dibujar, lápiz, borrar, probabilidad, rejilla de encaje,
  velocidad por nota, etc.

---

## 3. La octava, siempre visible

Cada **tecla blanca** del teclado del piano roll muestra su **nombre + octava**
(C3, D3, E3, F3…), con el **do en negrita** para localizarlo de un vistazo. Ya no
hace falta contar teclas para saber en qué octava estás.

---

## 4. Recordatorio: el instrumento en Dispositivos y su editor

Al seleccionar una pista de instrumento, en la pestaña **Dispositivos** aparece su
bloque, y con **doble clic** se abre el editor del sonido.

![Bloque de instrumento en Dispositivos](../../img/novadaw3/v510-dispositivos-instrumento.png)

El editor del bajo, con selector de voz y seis mandos (TONO, ATAQUE, LIBERACIÓN,
PEGADA, DRIVE, NIVEL):

![Editor del bajo](../../img/novadaw3/v510-editor-bajo.png)

Estos mandos son los mismos que respeta el modo **EN VIVO**: lo que ajustes aquí es
lo que sonará al tocar con el teclado.

---

## Resumen de la versión

| Mejora | Qué aporta |
|--------|------------|
| 🎹 Tocar en vivo con MIDI | Interpreta el instrumento de la pista en tiempo real, con 24 voces, velocidad y envolvente |
| Piano roll a toda altura | Llena el panel, rango C1–B6, centrado automático en las notas |
| Octava visible | Nombre + octava en cada tecla blanca (do en negrita) |

El plugin de **guitarra española** sigue en proceso de afinado; el resto de la
cadena (instrumentos, bajos muestreados, efectos VST3/CLAP, warp, mezclador,
lanzador de clips) funciona con normalidad.
