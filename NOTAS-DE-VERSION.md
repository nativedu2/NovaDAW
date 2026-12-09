# Notas de versión · NovaDAW + NovaFX

Historial de cambios del proyecto. La descarga está siempre en
**[`descargas/`](descargas/)** (instalador único, firmado por 43aye3).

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
