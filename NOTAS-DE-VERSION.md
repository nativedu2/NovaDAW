# Notas de versión · NovaDAW + NovaFX

Historial de cambios del proyecto. La descarga está siempre en
**[`descargas/`](descargas/)** (instalador único, firmado por 43aye3).

---

## v9.23 — Efectos pro, cuantización de audio, comping a color y presets de voz

> **Nota sobre la numeración:** a partir de esta versión la numeración pública **coincide con la del propio programa** (la que ves en el título de la ventana y en *Ayuda → Acerca de*). Por eso saltamos de la 6.6 a la **9.23**. Es una actualización normal; en winget aparece como versión superior.

**Efectos nuevos (internos del DAW)**
- **Modelador de transitorios** — más pegada o más cuerpo en baterías, guitarras y percusión, sin umbral.
- **De-esser** — quita sibilancias ("eses") de la voz con compresión de banda dividida y modo *Escuchar*.
- **Imager estéreo** — anchura M/S con graves en mono para una base sólida.
- **Exciter (realce de aire)** — brillo y presencia generando armónicos de agudos.

**Grabación y edición**
- **Cuantización de audio a la rejilla.** Detecta los golpes (transitorios) de voz/guitarra y los **alinea a los pulsos** de la canción estirando el audio con warp. Manual con **Ctrl+Mayús+Q** o automática al grabar; rejilla elegible **1/4, 1/8, 1/16 o 1/32** (menú *Editar*).
- **Comping a color.** Cada trozo que subes a la pista principal **conserva el color de la toma de la que viene**, así ves de un vistazo de qué carril procede cada parte. Además, los trozos se **cuadran a la rejilla de compases** al subirlos.
- Recordatorio: **claqueta de entrada** de 1, 2 o 4 compases en *Opciones → Claqueta antes de grabar*.

**Presets de voz (de fábrica)**
- Nuevos presets **"Voz nasal"** que aparecen solos en el menú de presets de cada plugin de voz (EQ, compresor, de-esser, exciter, saturador, transitorios, imager, reverb, chorus, puerta, limitador, multibanda y afinador). Están calculados a partir del **análisis de una voz grave real** (recorte de graves y "caja", apertura de la nasalidad, realce de presencia y aire).
- Nueva cadena completa **"Voz · Grave nasal"** en *Macro de mezcla* de la pista.

**Plugins**
- **NovaFX: 42 plugins** (VST3 y CLAP).

---

## v6.6 — Comping arreglado (una pista por toma)
- El modo de grabación por defecto vuelve a ser **Tomas (comping)**: al grabar sobre algo que ya existe, **cada toma va a su propio carril** (una pista por toma) y la pista principal muestra la *comp* (lo que se oye). Ya no se pierde ninguna toma ni se graba todo en una sola pista.
- El **overdub** (fundir MIDI / sound-on-sound de audio) y el **looper** siguen disponibles: cambia de modo con **Mayús+O** o en *Editar → Modo de grabación*.

## v6.5 — Fiabilidad, looper de audio y dos masterizadores

**Fiabilidad**
- **Autoguardado + recuperación ante cierres inesperados.** Cada ~2 minutos, si hay cambios sin guardar, NovaDAW escribe un respaldo en `Documentos\NovaDAW\Recuperacion`. Si el programa se cierra de forma inesperada, al reabrir ofrece **recuperar** ese trabajo. Al cerrar o guardar bien, el respaldo se borra solo.

**Grabación**
- **Looper de audio (overdub por vueltas).** Grabando en bucle con el modo **Overdub**, cada vuelta de audio se **suma** sobre el clip (sound-on-sound): se apilan capas como en un looper. En **Reemplazar** se queda con la última vuelta; en **Tomas**, carriles para comp.

**Plugins nuevos (NovaFX, VST3 y CLAP)**
- **NovaGtrMaster** — masterizador/strip de **guitarra** con selector de **todos los estilos** (limpio, crunch, rock, hard rock, metal, metal moderno, djent, blues, jazz, funk, pop, indie, country, acústica, folk, reggae, punk, surf, lead, rítmica, ambiental, stoner). Cadena: HPF, EQ, compresor, saturación sobremuestreada y anchura. Analizador de espectro y curva de EQ en pantalla.
- **NovaVozMaster** — masterizador/strip de **voz** con de-esser dinámico, EQ, compresor, calidez y anchura, y estilos (pop, balada, rock, urbano, trap, R&B, jazz, indie, locución/podcast, coros, country, gospel, EDM, reggaetón). Analizador y curva de EQ.
- NovaFX pasa a **38 plugins**.

**Distribución**
- El instalador va **firmado digitalmente por 43aye3** (SHA-256). Ver [`descargas/Firma-43aye3-LEEME.txt`](descargas/Firma-43aye3-LEEME.txt) para confiar en la firma en Windows.

---

## v6.4 — Idioma e instalador unificado
- Interfaz en **español e inglés** con selector (pregunta al primer arranque; cambiable en Opciones → Idioma / Language).
- **Instalador unificado**: el DAW y todos los plugins NovaFX en un único instalador, con casilla para incluir los plugins.
- Casilla para **instalar la IA** al terminar (o no), opcional.

## v6.3 — Rejilla de pulsos y warp manual
- En el editor, la rejilla permite elegir el **número de pulsos por compás** (o divisiones clásicas).
- Al warpear, se puede **acoplar un marcador al pulso** que elijas (arrastrar e imantar a la rejilla).

## v6.2 — Grabación mono/estéreo a elección
- Las pistas de audio graban en **mono por defecto**; el selector de entrada de cada pista permite **E1 / E2 / estéreo (1+2)**.

## v6.1 — Sobregrabación real + estéreo
- Modos de grabación **Overdub / Tomas / Reemplazar** (Mayús+O): overdub MIDI que funde las notas en el mismo clip, y sound-on-sound en audio.
- Grabación en estéreo.

## v6.0 — Caché de warp (“freeze”)
- Los clips warpeados se pre-renderizan con calidad profesional (Rubber Band) y se reproducen desde memoria, como el *freeze* de Ableton/Bitwig: el bucle suena exactamente igual que la onda dibujada.
