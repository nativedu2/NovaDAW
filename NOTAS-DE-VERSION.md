# Notas de versión · NovaDAW + NovaFX

Historial de cambios del proyecto. La descarga está siempre en
**[`descargas/`](descargas/)** (instalador único, firmado por 43aye3).

---

## v5.65 — Las pistas ruteadas ya suenan + la línea de tiempo no sale del loop

Dos arreglos:

- **Las pistas ruteadas ahora SÍ se oyen al reproducir.** Una pista que recibe la salida de un
  instrumento multisalida dependía de que ese instrumento se procesara en el mismo bloque; si el
  instrumento estaba muteado o silenciado por el solo, sus buses quedaban vacíos y la pista ruteada
  no sonaba. Ahora el instrumento **fuente de bus se procesa siempre** (para llenar sus buses),
  aunque su propia salida al máster esté muteada o no suene por el solo. Así puedes mutear el
  instrumento original y escuchar solo las pistas ruteadas, o solear una pista ruteada y oírla.
- **La línea de tiempo roja nunca sale del loop.** Con el bucle activo (tanto en el arreglo como en
  el editor MIDI, audio o instrumento), el cabezal se mantiene **siempre dentro del tramo del loop**:
  si lo pasa por el final o queda por delante del inicio, vuelve al principio del loop. Nunca corre
  fuera de la zona marcada.

---

## v5.64 — Grabar cada salida en su pista: cada pista solo graba el sonido de SU salida

La grabación multipista ya aislaba cada pista (graba su propia salida procesada), pero ahora además:
- **Auto-ruteo**: al armar varias pistas de audio y pulsar Grabar, si no las has ruteado y hay un
  instrumento MULTISALIDA, cada pista armada se asigna a una **salida sucesiva** del instrumento
  (salida 1 → pista 1, salida 2 → pista 2, …). Así cada pista graba **solo el sonido de su salida**
  (p. ej. cada salida de Maschine en su pista), sin mezclarse.
- Si ya habías ruteado las pistas a mano, se respeta tu ruteo.

---

## v5.63 — Indicador de qué salida del plugin está sonando (para identificarla al rutear)

Al listar las salidas de un instrumento para rutearlas, cada salida muestra ahora su **actividad**
(barritas ▆ + "(sonando)") según el nivel en tiempo real, para identificar cuál está en uso:
- En el menú del arreglo **"Recibir salida de instrumento →"** (se refresca al abrirlo, así marca lo
  que suena en ese momento).
- En el desplegable **ENTRADA** del mezclador.
El host calcula el nivel (pico con decaimiento) de cada bus de salida del plugin.

---

## v5.62 — Ruteo de salidas en el mezclador + persistencia de tipo de pista y ruteo

- **Ruteo en el mezclador**: en la ENTRADA de cada pista de audio, el desplegable incluye ahora
  "De <instrumento> · salida N" para traer una salida concreta de cualquier instrumento multisalida
  (cualquier fabricante, detección por el estándar VST3). Así enrutas la salida a la pista y la grabas.
- **Persistencia**: el proyecto ahora guarda y restaura el **tipo de pista** (audio/instrumento/retorno),
  el **ruteo de bus** (qué salida de qué instrumento recibe cada pista) y la **altura** de pista. Antes
  no se guardaban y se perdían al reabrir.

---

## v5.61 — Se guarda el ESTADO del plugin (el instrumento cargado) con el proyecto

Antes, al reabrir, el proyecto recordaba que había Kontakt/Maschine pero NO lo que tenían cargado
dentro (p. ej. el Scarbee Rickenbacker en Kontakt, o los sonidos de Maschine). Ahora:
- Al guardar (y en las copias de seguridad) se captura el **estado interno** de cada plugin VST3
  (`IComponent::getState` + estado del controlador) y se guarda en el `.ndaw` (base64).
- Al abrir el proyecto, tras instanciar el plugin se le **restaura ese estado** (`setState`), así
  Kontakt reaparece con su instrumento, Maschine con sus sonidos y Komplete Kontrol con su patch.
- Protegido con el cortafuegos de plugins (si un plugin falla al leer/escribir su estado, no tumba
  el programa).

---

## v5.60 — Pistas por color, instrumentos graban MIDI, y el editor corre solo en el loop

- **Color por tipo de pista**: en el arreglo, las pistas de audio (ámbar), instrumento/MIDI (verde) y
  retorno (azul) se distinguen por un tinte de fondo, una franja de color más ancha y una etiqueta
  (AUD / MIDI / RET).
- **Las pistas de instrumento graban MIDI**: al añadir un instrumento VST a una pista, ésta pasa a ser
  de INSTRUMENTO, así que grabar en ella graba MIDI (antes, si la pista seguía marcada como audio,
  grababa audio). Las pistas de audio graban audio.
- **Editor: la línea de tiempo corre solo en el loop**: al marcar un tramo con las asas, el transporte
  hace bucle solo en esa zona y el cabezal se sitúa en su inicio, así recorre solo el tramo y no desde
  el principio. Al salir del editor, ese bucle no afecta al arreglo.

---

## v5.59 — Grabar en varias pistas de audio a la vez (multipista)

- El motor soporta **captura multipista** (hasta 16 pistas simultáneas).
- Si **armas varias pistas de audio** (botón ● en más de una) y pulsas Grabar, se graba en **todas a la
  vez** (captura interna del audio procesado de cada pista, incluido el bus ruteado por la multisalida).
  Al parar, se crea un **clip de audio por pista**.
- Combínalo con el ruteo multisalida (v5.58): envía cada salida de Kontakt/Maschine a una pista de
  audio distinta y **grábalas todas a la vez** en sus pistas.
- Con una sola pista armada, la grabación sigue como antes (comping por bucle, punch, cuenta atrás).

---

## v5.58 — Multisalida reactivada de forma SEGURA (ruteo de buses de plugin a pistas)

La multisalida vuelve, pero sin tocar la carga del plugin (que fue lo que rompía Kontakt):
- La **configuración de carga sigue con una salida** (los plugins cargan como siempre).
- La multisalida se hace **solo en el proceso de audio**: si el plugin tiene varias salidas se le dan
  buffers a todas y cada bus se guarda para rutearlo.
- **Fallback por plugin**: si un plugin peta al procesar con multisalida, pasa automáticamente a una
  salida y **sigue funcionando** (no se queda mudo ni rompe nada).
- Ruteo: en una pista de audio, **ENTRADA (Audio From) → Recibir salida de instrumento →** eliges el
  instrumento y el bus; esa pista reproduce esa salida.

---

## v5.57 — Copia de seguridad automática del proyecto (por desastre)

- Cada **5 minutos**, si hay cambios y el proyecto ya está guardado, NovaDAW guarda una **instantánea**
  del proyecto en la subcarpeta **`_copias`** (dentro de la carpeta del proyecto), con la fecha y hora en
  el nombre. Conserva las **últimas 12** copias.
- Las copias guardan rutas de audio **absolutas**, así que se pueden abrir directamente con
  "Abrir proyecto" aunque estén en `_copias`.
- Menú **Archivo → Guardar copia de seguridad ahora** para forzar una copia en cualquier momento.

---

## v5.56 — Grupos: añadir plugins, salida con ruteo y reenvíos

- **Añadir plugins a un grupo**: con un grupo seleccionado, doble clic en un efecto del navegador lo
  mete en la cadena del grupo (se procesa en el bus del grupo). Los instrumentos se rechazan en grupos
  (un grupo es un bus).
- **Ruteo de salida del grupo**: el grupo puede ir a **Master**, a un **retorno A/B/C/D** o a **otro
  grupo** (antes solo a su grupo padre o a retorno 1/2).
- **Reenvíos (sends) del grupo**: el grupo envía a los retornos A/B/C/D (post-fader), aplicado en el
  motor.

---

## v5.55 — Archivos recientes + rejilla de tempo más clara en el editor MIDI

- **Archivo → Abrir reciente**: lista de los últimos proyectos abiertos/guardados (hasta 12),
  persistida entre sesiones, con opción de borrar la lista.
- **Rejilla de tempo** del piano roll más visible: líneas de **compás** bien marcadas y líneas de
  **tiempo** medias, sobre las subdivisiones finas de la rejilla elegida.

---

## v5.54 — Los plugins siguen el TEMPO del DAW (Maschine, arpegios, delays sincronizados)

El ProcessContext que NovaDAW pasaba a los plugins tenía el tempo FIJADO a 120 BPM, así que Maschine y
cualquier efecto/instrumento con sincronía no seguían el tempo del proyecto.

- El motor pasa ahora a los plugins el **tempo real** del DAW, la **posición** (en negras) y el estado
  **play/stop** reales, cada bloque. Así Maschine, arpegios, LFOs y delays al tempo van al tempo del
  proyecto y se detienen al parar el transporte.

---

## v5.53 — Al abrir un proyecto se INSTANCIAN los plugins guardados (Kontakt y demás reaparecen)

Los plugins SÍ se guardaban en el .ndaw (verificado), pero al abrir el proyecto solo se marcaba el
motor para reconstruir y los plugins no se instanciaban hasta reproducir, así que no se podían abrir
ni se veían. Ahora `openProjectFrom`:
- **Reconstruye el motor al abrir** (con barra de progreso) para instanciar los plugins guardados.
- Muestra en Dispositivos la primera pista que tenga plugins, para que se vean al instante.
Así Kontakt, instrumentos NI y efectos vuelven a aparecer y abrir al reabrir el proyecto.

---

## v5.52 — ARREGLO URGENTE: vuelven a cargar todos los plugins (multisalida desactivada temporalmente)

La configuración multisalida de v5.50/v5.51 (pedir varias salidas al plugin) impedía que Kontakt y
otros instrumentos/efectos NI cargaran al abrir el proyecto. Se revierte a **una salida estéreo**
(lo que funcionaba), así que todos los plugins vuelven a abrir con normalidad. La API de buses se
mantiene pero expone solo la salida principal. La multisalida se reimplementará de forma que NO pueda
romper la carga.

---

## v5.50 / v5.51 — Ruteo MULTISALIDA: Kontakt/Maschine a varias pistas del DAW

Cualquier plugin que exponga varias salidas (Kontakt, Maschine, etc.) puede ahora sacar sus sonidos
a distintas pistas de audio del DAW.

**v5.50 (base):** el host VST3 configura y **renderiza TODAS las salidas** del plugin (estéreo por
bus), guarda cada bus y lo expone (`nova_vst3_out_bus_count/_name/_read_out_bus`). El bus 0 sigue
siendo la salida principal de la pista; sin cambios para plugins de una sola salida.

**v5.51 (ruteo + UI):**
- En una pista de audio, clic en su **ENTRADA (Audio From)** → menú **"Recibir salida de instrumento →"**
  con cada instrumento multisalida y sus buses (1, 2, 3…). Al elegir uno, esa pista reproduce esa
  salida del instrumento.
- Funciona con cualquier plugin que declare varias salidas, sin importar marca/fabricante.
- El motor trae el bus elegido a la pista destino antes de sus propios efectos (coloca el
  instrumento en una pista anterior para latencia cero).

---

## v5.49 — Instrumento vs efecto por categoría VST3 (arregla Raum y otros efectos que quedaban mudos)

Algunos efectos (p. ej. Raum) declaran bus de eventos MIDI, y desde v5.38 se trataban como
instrumentos, por lo que recibían SILENCIO en su entrada de audio y la pista no sonaba.

- La detección instrumento/efecto usa ahora la **subcategoría estándar VST3** (`IPluginFactory2`):
  "Instrument" = instrumento (aunque declare entradas de audio, como Kontakt); "Fx" = efecto
  SIEMPRE (aunque reciba MIDI); sin categoría, se deduce por las entradas de audio.
- Es un criterio del estándar VST3, no por marca ni fabricante, así que cualquier plugin se trata
  correctamente. El log anota la subcategoría detectada.

---

## v5.48 — Los loops se ven repetidos dentro del clip al estirarlo

Al estirar un clip MIDI en bucle hacia la derecha en el arreglo, ahora se dibujan las **repeticiones
del tramo dentro del propio clip** (las notas del bucle se repiten para llenar la longitud), con un
separador tenue en cada repetición, igual que en Ableton. Coincide con lo que ya reproduce el motor.

---

## v5.47 — Cuantizar en el editor MIDI respeta la rejilla elegida

El botón "Cuantizar" del piano roll cuadra el inicio de las notas a la **rejilla seleccionada** en el
desplegable (1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32), no a un 1/16 fijo. Cuadra también el final a la
rejilla con una duración mínima de un paso. Opera sobre la selección si la hay, o sobre todas.

---

## v5.46 — Recortar el clip MIDI también por la izquierda

El borde IZQUIERDO del clip MIDI ya recorta de verdad: al arrastrarlo las notas se mantienen en su
sitio (se recortan las que quedan antes del nuevo inicio) y, si estiras hacia la izquierda, reaparecen
(no destructivo). El clip de audio conserva su comportamiento de ventana/offset.

---

## v5.45 — Partitura y Tablatura muestran las notas reales del clip MIDI

- **Partitura**: pentagrama en clave de sol que dibuja las notas del clip MIDI colocadas por tono
  (con líneas adicionales y sostenidos) y por tiempo, encajadas al ancho.
- **Tablatura**: 6 cuerdas en afinación estándar (EADGBe); cada nota se coloca en la cuerda con el
  menor traste posible (0–16) y en su posición temporal.
- Ambas se actualizan solas al editar el clip. (Antes eran vistas de ejemplo con notas fijas.)

---

## v5.44 — "Encajar" ajusta el CLIP a su contenido

El botón "Encajar" del piano roll ahora redimensiona el CLIP a su contenido: ajusta la longitud al
final de la última nota (redondeado al compás, mínimo 1). Si el clip se había quedado más corto que
sus notas, crece para contenerlas; si era más largo, se encoge. Actualiza el arreglo y el motor, y
encaja la vista. (Cambiar de pestaña solo encaja la vista, no toca el clip.)

---

## v5.43 — Editor MIDI: encajar el clip completo + zoom horizontal; arreglo del botón Loop

- **El clip se ve COMPLETO**: el piano roll ya no se queda en 32 pulsos fijos; su ancho sigue la
  longitud real del clip (y el final de la última nota). Al abrir un clip MIDI se **encaja** solo en
  el ancho visible.
- **Zoom horizontal**: botones "Encajar", "−" y "+" en la barra del piano roll, y **Ctrl+rueda**
  hace zoom **hacia el cursor** (puedes ampliar por la izquierda, el centro o la derecha).
- **Botón Loop del editor MIDI arreglado**: cada editor (audio/MIDI) reclama los botones de la barra
  al mostrarse y al cambiar de pestaña, así que "Loop" y "Recortar al tramo" actúan sobre el clip MIDI
  cuando el piano roll está a la vista.

---

## v5.42 — Bucle MIDI: tiradores en los extremos, Loop consolida (sin borrar notas), repetir desde el borde del clip

Aclaraciones del usuario sobre el flujo (doc oficial de Ableton):
- Los **tiradores salen en los EXTREMOS** del clip: el del principio se tira hacia la derecha y el
  del final hacia la izquierda; las flechas apuntan hacia dentro. La franja del medio es el bucle.
- El botón **Loop CONSOLIDA** el clip a esa franja (su longitud pasa a ser la del tramo) y lo deja
  como unidad de bucle, **sin borrar notas** (las de fuera del tramo se conservan). El transporte
  reproduce el tramo en bucle en el mezclador.
- La **repetición** se hace arrastrando el **BORDE DERECHO DEL CLIP en el arreglo** hacia la derecha.
- Se mantiene "Recortar al tramo" (sí borra lo de fuera) como acción aparte.

---

## v5.41 — Bucle MIDI estilo Ableton: brace con tiradores hacia fuera, mover el tramo, repetir al arrastrar

Basado en la documentación oficial de Ableton Live (Clip View y "Editing MIDI"): el loop brace.

- **Brace de loop** (corchete) en la regla superior del piano roll, con dos tiradores que
  **miran hacia fuera**: el izquierdo se tira de derecha a izquierda y el derecho de izquierda a
  derecha; la **franja central** es la que se reproduce en bucle.
- **Arrastrar el cuerpo del brace MUEVE todo el tramo** sin cambiar su longitud (igual que el loop
  brace de Ableton); los extremos lo redimensionan.
- En modo bucle, **arrastrar el borde del clip en el arreglo repite la secuencia de notas** del
  tramo para llenar la longitud nueva.
- Mover o redimensionar el tramo con el bucle activo re-aplana el motor para repetir desde el nuevo
  sitio.
- Manual del programa (LEEME.txt) actualizado con la sección del bucle MIDI.

---

## v5.40 — Editor MIDI: loop con los mismos gráficos del audio + repetir al arrastrar; barras de progreso

**Loop del editor MIDI idéntico al de audio:**
- Mismos gráficos que el editor de audio: sombreado de lo que queda fuera del tramo, tinte del
  tramo, asas con pastilla + grip + triángulo, y etiqueta de pulsos.
- Las **dos asas (tiradores) salen juntas en el CENTRO** del clip: se tira de una hacia la izquierda
  y de la otra hacia la derecha para abrir el bucle.
- Las asas ocupan **toda la altura visible** del editor (a lo alto de lo que se ve) y se pueden
  agarrar en cualquier punto de su altura, no solo en la regla.
- **Arrastrar el clip en el arreglo estando en modo loop repite la secuencia de notas**: el tramo
  [A,B] es la unidad y se repite para llenar la nueva longitud al alargar el clip (estilo Ableton).

**Barras de progreso en los procesos de carga:**
- Barra de progreso global en la barra de estado para: reconstrucción del motor / carga de plugins
  (muestra el nombre del plugin que se está cargando, p. ej. Kontakt), exportación de audio (con %),
  congelar/aplanar pista (con %), abrir proyecto e importar audio.

---

## v5.39 — ARREGLO: loop y recorte del editor MIDI (asas visibles, bucle real, recorte al tramo)

Los botones **Loop** y **Recortar al tramo** de la barra del editor solo los reclamaba el editor de
audio, así que con el editor MIDI abierto no hacían nada sobre el clip de notas. Además las asas del
loop solo aparecían tras arrastrar una región.

- Cada editor (audio y MIDI) **reclama los botones de la barra** al abrir o mostrar su clip, así que
  Loop / Recortar al tramo / Loop todo actúan sobre el editor que está a la vista.
- En el editor MIDI, las **dos asas (tiras) se ven siempre** en los extremos del clip; se tira de
  ellas hacia el centro para elegir el tramo, igual que en el audio.
- **Loop** reproduce en bucle el tramo elegido de verdad (el transporte repite [A,B] y se reposiciona
  al inicio del bucle).
- **Recortar al tramo** deja el clip MIDI solo con el tramo: conserva las notas de esa zona
  (desplazadas a 0), ajusta la longitud del clip y limpia el loop.
- Botón derecho sobre la regla quita el bucle. El tramo se guarda en el clip y sobrevive al proyecto.

---

## v5.38 — ARREGLO: el sonido MIDI entra en Kontakt y en cualquier instrumento con entradas de audio

Causa: NovaDAW consideraba "instrumento" solo a los plugins con 0 entradas de audio. Komplete
Kontrol tiene 0, pero **Kontakt declara entradas de audio**, así que no se le detectaba como
instrumento y el teclado NO se le enrutaba: no sonaba.

- **Un plugin es instrumento si recibe MIDI** (tiene bus de eventos de entrada), tenga o no
  entradas de audio. Así Kontakt, Komplete Kontrol y cualquier instrumento cuentan.
- **Se activa el bus de eventos (MIDI)** del plugin: algunos instrumentos no reciben notas si
  ese bus no se activa.
- En el proceso, a un instrumento con entradas de audio se le dan esas entradas en **silencio**
  (no se descuadra con la configuración de buses) y genera su sonido desde las notas.
- El log anota ahora `audioIn/audioOut/eventIn -> INSTRUMENTO o efecto` para cada plugin.

Con esto, el teclado (y la guitarra Fishman) suenan en Kontakt y en el resto de instrumentos,
en vivo y al reproducir.

---

## v5.37 — Reordenar y redimensionar pistas en el arreglo; notas a todo el alto del clip

- **Reordenar pistas arrastrando la cabecera.** Agarra la cabecera de una pista (en una zona
  libre, no sobre un botón) y arrástrala arriba o abajo para colocarla donde quieras; una
  línea azul indica dónde caerá. Al soltar, el orden cambia y el motor se reconstruye.
- **Redimensionar el alto de cada pista.** Arrastra el borde inferior de la cabecera de una
  pista hacia abajo o hacia arriba para hacerla más alta o más baja (38–400 px). El cursor
  cambia a doble flecha al acercarte al borde.
- **Notas del clip a todo el alto.** La representación de las notas MIDI dentro del clip usa
  toda la altura del clip (se reparten por tono de arriba abajo), con barras claras y bien
  visibles; se ven todas.

---

## v5.36 — Ajuste de la miniatura de notas en el clip

Las notas dentro del clip se dibujan como barras claras ocupando el alto del clip.

---

## v5.35 — Las notas MIDI se ven dibujadas dentro del clip en el arreglo

Los clips de instrumento (MIDI) ya no son un bloque liso: dibujan una **miniatura del piano
roll** dentro del clip, como en Ableton/Bitwig. Cada nota aparece como una pequeña barra,
colocada por tono (vertical) y por tiempo (horizontal), escalada al tamaño del clip. Se
actualiza al grabar, dibujar o editar las notas.

---

## v5.34 — El piano roll, con todas las opciones del editor de audio

Completa el editor MIDI con lo mismo que tiene el editor de audio:

- **Asas de loop arrastrables** (deslizadores): tras marcar el loop, agarras sus bordes en la
  regla para ajustarlo, igual que en el editor de audio. Botón derecho para quitarlo.
- **Rejilla fina**: subdivisiones de la cuadrícula según la denominación elegida (1/4, 1/8,
  1/16…), dibujadas tenues bajo las líneas de compás/tiempo.
- **Cabezal de reproducción (línea de tiempo)**: una línea roja recorre el piano roll al
  reproducir, sincronizada con el sonido (con compensación de latencia), igual que en el
  editor de audio.

Con la regla numerada (v5.33), el loop, la rejilla y el cabezal, el editor MIDI tiene ya las
mismas opciones de tiempo que el de audio.

---

## v5.33 — El piano roll tiene regla de tiempo y loop, como el editor de audio

- **Regla de tiempo numerada** en la parte superior del piano roll, con los números de
  compás y las líneas de compás/tiempo, igual que el editor de audio. Las notas y la rejilla
  se alinean bajo la regla.
- **Loop en el piano roll:** arrastra en la franja superior (la regla) para marcar la región
  de bucle, igual que en el editor. El bucle se aplica al transporte (se mapea del clip a la
  posición de la canción), así reproduces en bucle ese tramo. Botón derecho en la regla para
  quitarlo.

---

## v5.32 — Los plugins CONSERVAN su estado al editar/grabar (no más pantalla negra ni perder el instrumento)

Causa del problema: al grabar o editar, NovaDAW reconstruía el motor antes de reproducir y
**cerraba y reabría todos los plugins**. Eso reinstanciaba Komplete Kontrol/Kontakt y
cualquier otro: perdían el instrumento cargado, la ventana se quedaba en negro y se cortaba
el sonido.

- **Pool de instancias de plugin.** Ahora, al reconstruir el motor, las instancias de los
  plugins **se guardan y se reutilizan** si siguen en el proyecto, en vez de cerrarlas y
  volver a abrirlas. Conservan su estado (instrumento cargado, preset, parámetros), su
  ventana abierta y su sonido entre ediciones y grabaciones. Solo se cierran los plugins que
  de verdad quitas del proyecto.
- A una instancia reutilizada **no se le reaplican** los parámetros guardados (eso la
  reiniciaría); se respeta su estado actual.
- Es **universal**: vale para cualquier plugin VST3 o CLAP de cualquier fabricante, tanto en
  pistas como en buses de grupo.

Con esto, los instrumentos de terceros funcionan de forma estable para grabar notas, componer
y tocar en tiempo real sin perder el sonido ni el instrumento al editar.

---

## v5.31 — Grabar MIDI crea un clip, y el instrumento suena mientras grabas

- **Grabar MIDI crea un CLIP en la pista** (como el audio). Al parar la grabación, las notas
  tocadas se guardan en un clip colocado en el beat donde empezaste, con su longitud
  redondeada a compases. El clip aparece en el arreglo y se abre en el piano roll, y al
  reproducir suena por el instrumento VST3 (gracias a v5.30).
- **El instrumento suena mientras grabas.** Al empezar a grabar MIDI en una pista de
  instrumento, el teclado se enruta a su instrumento VST3, así que lo oyes en tiempo real
  mientras tocas y grabas.

Pendiente (lo siguiente): darle al piano roll la misma **regla de tiempo numerada** (compases/
tiempos) que el editor de audio, y la misma rejilla/cuadrícula.

---

## v5.30 — Las notas de los clips suenan por el instrumento VST3 + la pista toma su nombre

Dos cosas que cierran el flujo de trabajo con instrumentos VST3:

- **Las notas dibujadas o grabadas en un clip se reproducen por el instrumento VST3.** En cada
  bloque de audio, el secuenciador emite al instrumento las notas que caen en ese momento
  (note-on/note-off), con corte de notas colgadas al parar o al saltar/loopear. Así grabas
  tocando (el teclado ya suena en vivo desde v5.28) y al reproducir se oye el instrumento.
- **Al meter un instrumento VST (Kontakt, Komplete Kontrol, Massive…), la pista toma su
  nombre** automáticamente, como en Ableton, salvo que ya le hayas puesto un nombre propio.

Nota: esto vale para pistas cuyo sonido es el instrumento VST3 (sin sonido interno asignado),
que es el caso normal al cargar Kontakt/Komplete Kontrol.

---

## v5.29 — NovaDAW escucha TODOS los puertos MIDI (teclado + guitarra Fishman TriplePlay)

Para tocar un instrumento con la guitarra MIDI de Fishman **no hace falta el plugin de
Fishman** dentro de NovaDAW: el TriplePlay convierte las pastillas en MIDI y lo saca por su
propio puerto. El problema era que NovaDAW abría **solo el primer dispositivo MIDI** (el
teclado), así que nunca recibía el Fishman.

- **Ahora NovaDAW abre TODOS los puertos de entrada MIDI a la vez** (hasta 16): teclado,
  Fishman TriplePlay y cualquier otro controlador, sin tener que elegir. Lo que toques en
  cualquiera de ellos entra en NovaDAW y va al instrumento VST3 de la pista armada.

Así, con la pista del instrumento (Komplete Kontrol, Kontakt…) armada, puedes tocar con la
guitarra MIDI de Fishman y oír el instrumento en tiempo real.

---

## v5.28 — Los instrumentos VST3 YA SUENAN al tocar en vivo (Kontakt, Komplete Kontrol…)

La pieza de fondo que faltaba: NovaDAW pasaba los instrumentos VST3 en *bypass* y no les
enviaba MIDI, así que no sonaban. Ahora los aloja como un instrumento de verdad, igual que
hacen Ableton/Cubase:

- **El instrumento genera audio desde MIDI.** Se le pasa al plugin una lista de eventos
  (`IEventList`) con las notas (note-on/note-off, con `sampleOffset` dentro del bloque) y el
  instrumento produce su audio, que se enruta a la salida de la pista. Un instrumento se
  detecta por no tener entradas de audio (0 entradas → genera sonido desde notas).
- **El teclado suena en tiempo real, sin grabar.** El MIDI de tu teclado va al instrumento
  VST3 de la pista **armada** (o, si no hay ninguna armada, al primer instrumento VST3), y lo
  oyes al instante. Su audio lo genera el inserto de la pista, que corre en cada bloque
  también con el transporte parado.
- Cola de notas con bloqueo mínimo entre el hilo de MIDI y el de audio; "all notes off" para
  silenciar. Si un instrumento peta al procesar, el cortafuegos lo aísla y el DAW sigue.

Pendiente (siguiente paso): que las notas **dibujadas en un clip** se reproduzcan también por
el instrumento VST3 durante la reproducción (programar sus eventos según el cabezal). El tocar
en vivo ya es la base de eso.

---

## v5.27 — Corrige la lentitud y la interferencia de dibujado de v5.26

v5.26 añadió un repintado forzado a ~30 fps (`RedrawWindow` con `RDW_UPDATENOW`) que resultó
contraproducente: bloqueaba el hilo de la interfaz (todo el DAW iba lento) y peleaba con el
propio dibujado de Komplete Kontrol (dejaba knobs y presets en blanco).

- **Quitado el repintado continuo.** Se mantiene `WS_CLIPCHILDREN | WS_CLIPSIBLINGS` en el
  contenedor (que es lo correcto para no pintar encima del plugin), pero en vez de forzar el
  repintado 30 veces por segundo, ahora se hacen unos pocos repintados **puntuales** tras abrir
  la ventana (a 60/250/700 ms) y uno cada vez que el plugin cambia de tamaño.
- Quitados los atributos de Qt que impedían pintar el fondo, que también contribuían al blanco.

Resultado: el DAW vuelve a ir fluido y la GUI del plugin se dibuja sin pelear con él.

Pendiente (siguiente versión): que los instrumentos VST3 (Kontakt, Komplete Kontrol) SUENEN
desde NovaDAW en tiempo real al tocar el teclado. Hoy el motor los pasa en bypass y no les
envía MIDI; esa ruta (MIDI → instrumento → audio) es la que falta por construir.

---

## v5.26 — GUI de plugins incrustada robusta (sin zonas sin pintar) — versión estable

Cierra el alojamiento de las GUIs nativas de plugins (Native Instruments, etc.) siguiendo
cómo lo hacen los hosts profesionales en Windows. Resuelve las zonas que quedaban sin pintar
("grises") dentro de la ventana del plugin:

- **`WS_CLIPCHILDREN | WS_CLIPSIBLINGS` en la ventana contenedora.** Sin esos estilos, Windows
  pinta el fondo del contenedor **encima** de la ventana del plugin y deja huecos sin dibujar.
  Ahora el contenedor recorta correctamente y no tapa al plugin. Además, el contenedor de Qt
  ya no borra su fondo sobre esa zona (`WA_NoSystemBackground` / `WA_OpaquePaintEvent`).
- **Repintado por fotograma (~30 fps)** con `RedrawWindow(RDW_UPDATENOW | RDW_ALLCHILDREN)`, que
  es como los hosts mantienen vivas y repintadas las ventanas hijas del plugin (navegador,
  medidores, animaciones). Se activa al abrir la ventana y se detiene al cerrarla.
- **Repintado completo al abrir y cada vez que el plugin cambia de tamaño**, para que el
  contenido nuevo (p. ej. el navegador de presets) aparezca entero de inmediato.

Con esto, la cadena de alojamiento de plugins queda completa: cargar (v5.24, InitDll),
redimensionar (v5.25) y repintar correctamente (v5.26).

---

## v5.25 — La ventana del plugin se redimensiona cuando el plugin lo pide (presets visibles)

Con v5.24 la ventana de los plugins de Native Instruments ya se abre dentro de NovaDAW. Pero
al abrir, por ejemplo, el navegador de presets de Komplete Kontrol, no se veían los presets.

Causa: cuando el plugin necesita agrandar su ventana (abrir el navegador, cambiar de vista),
llama a `IPlugFrame::resizeView` para pedir al anfitrión que redimensione el contenedor.
NovaDAW aceptaba la petición pero **no redimensionaba de verdad la ventana contenedora**, así
que el contenido nuevo (los presets) quedaba recortado y no se veía.

- **Ahora NovaDAW redimensiona el contenedor al tamaño que pide el plugin.** El host avisa al
  lado gráfico (Qt) a través de un callback y ajusta la ventana; después confirma el tamaño a
  la vista para que se redibuje. Así el navegador de presets y las vistas que cambian de
  tamaño se ven completos.

---

## v5.24 — ARREGLO de raíz: los plugins de Native Instruments ya cargan (InitDll)

El registro de diagnóstico señaló la causa exacta: plugins como **Maschine, Kontakt,
Komplete Kontrol o Massive** reventaban en el primer paso (`createInstance`), nada más
intentar instanciarse.

El motivo: la norma VST3 **exige que el host llame a la función `InitDll()` del módulo**
(en Windows) nada más cargar el `.vst3` y **antes** de pedir la factoría. Native Instruments
monta ahí su estado interno; sin esa llamada, instanciar el plugin accede a memoria sin
inicializar y revienta. Los plugins de NovaDAW no usan `InitDll`, por eso siempre habían
cargado y no se notaba la falta.

- **Ahora NovaDAW llama a `InitDll()` al cargar cada plugin** (y a `ExitDll()` al
  descargarlo; en Linux, `ModuleEntry`/`ModuleExit`). Con eso, los plugins de Native
  Instruments se instancian correctamente y pueden abrir su ventana.
- Tanto `InitDll()` como la obtención de la factoría van bajo el cortafuegos, así que un
  plugin roto se descarta sin tumbar el programa, y el log lo refleja.

---

## v5.23 — El registro de diagnóstico ahora funciona también en la versión instalada

Si el programa está instalado en `C:\Program Files\NovaDAW3` (carpeta protegida por
Windows), no podía escribir `nova_plugin_log.txt` a su lado, así que el registro de
diagnóstico salía vacío por mucho que el plugin fallara.

- **El log se escribe ahora en `%LOCALAPPDATA%\NovaDAW3\nova_plugin_log.txt`**, una ubicación
  siempre escribible, se ejecute el programa desde donde se ejecute (instalado o portable).
  Así se puede ver por fin en qué fase concreta se queda la carga/ventana de cada plugin.

El título de la ventana sigue mostrando la versión (`NovaDAW3 v5.23 · …`) para confirmar de
un vistazo qué build se está ejecutando.

---

## v5.22 — Versión visible, log de arranque y contenedor visible antes de incrustar

Mejoras para diagnosticar y abrir correctamente la ventana de los plugins grandes:

- **La versión aparece en el título** de la ventana (`NovaDAW3 v5.22 · …`) y en una línea de
  arranque del `nova_plugin_log.txt`. Así se confirma de un vistazo qué versión se está
  ejecutando (evita trabajar con una copia antigua abierta en memoria).
- **El contenedor del plugin se muestra ANTES de incrustar su ventana.** Muchos plugins de
  Native Instruments exigen que la ventana anfitriona ya esté creada y visible para dibujarse;
  si se incrusta sobre una ventana aún no realizada, no aparece nada. Ahora se muestra el
  diálogo, se procesan los eventos de Qt para que la ventana nativa exista de verdad y
  entonces se incrusta la GUI del plugin.
- El log registra `abrir editor: createView` / `attached` / `editor ABIERTO OK`, para ver si
  la ventana del plugin llega a crearse o en qué paso se queda.

Nota sobre Fishman TriplePlay y similares: NovaDAW aloja plugins **VST3 y CLAP**. Un plugin
que solo venga en formato **VST2** (un `.dll` suelto) no aparece en la lista, porque ese
formato no está soportado.

---

## v5.21 — Cortafuegos de fallos + registro de diagnóstico

Si un plugin mal portado (Kontakt, Komplete Kontrol…) provoca un fallo de memoria dentro
de SU propio código, ya **no se lleva por delante todo NovaDAW**.

- **Cortafuegos con `SetUnhandledExceptionFilter` + `setjmp/longjmp`.** MinGW no admite el
  `__try/__except` de MSVC, pero este mecanismo sí funciona: envuelve cada llamada al
  plugin (instanciar, inicializar, configurar, activar, procesar, abrir ventana). Si el
  plugin revienta, NovaDAW lo descarta y **sigue vivo** en vez de cerrarse. Solo atrapa
  fallos duros de memoria/instrucción; las excepciones de C++ que el plugin lanza y captura
  por su cuenta se respetan (si no, lo romperíamos), y el `__try` interno del propio plugin
  se ejecuta antes que este filtro.
- **Registro de carga** en `nova_plugin_log.txt`, junto al ejecutable. Apunta cada fase de
  la carga del plugin (instanciar, initialize, buses, controlador, activar, abrir
  ventana…) y marca con «REVENTO (atrapado)» el punto exacto donde un plugin falla. Así se
  sabe DÓNDE muere cada plugin y se puede corregir con precisión en vez de a ciegas.

Si Kontakt o Komplete Kontrol siguen sin cargar, ese fichero de log dirá en qué paso
concreto fallan.

---

## v5.20 — Ventana contenedora: GUI nativa de los plugins (Kontakt, Komplete Kontrol…)

La causa real de que Kontakt 8 y Komplete Kontrol tumbaran el programa era que NovaDAW
les ofrecía un panel de mandos genérico en vez de **su propia ventana**. Esos plugins
no funcionan sin su interfaz nativa: necesitan que el host les dé una **ventana
contenedora** donde dibujarse. Ahora NovaDAW lo hace:

- **GUI nativa incrustada.** Al abrir un plugin que trae su propia pantalla, NovaDAW
  crea una ventana contenedora nativa (HWND en Windows) y le incrusta la vista del
  plugin mediante `IPlugView` (`attached` sobre `kPlatformTypeHWND`), ajustando el
  tamaño al que pide el plugin. Si el plugin no tiene GUI nativa, se usa el panel de
  mandos de siempre.
- **`IPlugFrame`.** NovaDAW actúa de marco contenedor: el plugin puede pedir
  redimensionar su ventana y el host lo acepta (`resizeView` → `onSize`). Sin un marco
  válido muchos plugins ni abren su interfaz.
- **`IComponentHandler`.** Se le entrega al controlador un gestor de parámetros. Es
  **obligatorio** en la norma VST3 y plugins como los de Native Instruments petaban al
  notificar cambios de parámetro si no lo encontraban.
- Cierre limpio de la vista (`removed` + `release`) al cerrar la ventana del plugin.

Nota: no puedo probar aquí los plugins de Native Instruments reales; esta versión
implementa el hospedaje de ventana nativa según la norma VST3. Verifica abriendo
Kontakt/Komplete Kontrol en una pista y pulsando su botón de edición.

---

## v5.19 — Compatibilidad con plugins exigentes (Native Instruments, etc.)

Mejoras en el host VST3 para que los plugins grandes (Kontakt, Massive, Komplete
Kontrol...) carguen y funcionen, no solo que no tumben el programa:

- **Inicialización de COM** en el hilo que carga el plugin. Muchos plugins comerciales
  usan COM internamente y petaban al cargarse porque el host no lo inicializaba.
- **Controlador de edición SEPARADO.** Los plugins de Native Instruments tienen el
  componente de audio y el controlador en objetos distintos; ahora NovaDAW pide la
  clase del controlador, lo instancia, lo inicializa y **conecta ambos** por
  IConnectionPoint (como exige la norma VST3). Antes se quedaba sin controlador.
- **ProcessContext válido** (tempo, sample rate y posición) en cada bloque. Los
  instrumentos y los efectos con sincronía lo exigen; con el contexto nulo anterior se
  portaban mal.

Nota: NovaDAW compila con MinGW/GCC, que no admite el blindaje por SEH de MSVC, así que
un plugin que aun así peta por dentro no se puede "atrapar"; estas mejoras van dirigidas
a que arranquen y suenen correctamente.

---

## v5.18 — Opción para desinstalar los plugins VST3

- Nuevo: **Opciones → Desinstalar plugins VST3 de NovaDAW…**. Busca los plugins de
  NovaDAW instalados en las carpetas VST3 del sistema, los lista con casillas y borra
  los que elijas. Si alguna carpeta está protegida, avisa de que hay que ejecutar el
  desinstalador como administrador. (El desinstalador completo del instalador ya los
  quitaba; esto permite quitar solo los plugins sin desinstalar el programa.)

---

## v5.17 — Correcciones de diseño del mezclador y las ganancias

- **Mezclador completo visible.** Las tiras se recortaban y los botones **Silenciar /
  Solo / Armar** (y el fader en dB) quedaban por debajo del panel. Ahora la tira es
  compacta y se ve entera, y el panel inferior arranca con más altura.
- **dB coherente.** El fader muestra **0.0 dB en la unidad** (antes el master marcaba
  +2.2 dB y las pistas no eran coherentes). La lectura en dB es la ganancia real.
- **Pistas a 0 dB por defecto** (unidad, como Ableton) en vez de a -2 dB.
- **Ganancia hasta +6 dB.** El motor limitaba la ganancia a la unidad, así que subir el
  fader por encima de 0 dB no hacía nada; ahora sí.
- Botón **RACK** con etiqueta legible.

---

## v5.16 — MPE (note expression), Rack de efectos en paralelo y sincronía de tempo

Tres de las grandes piezas que faltaban frente a Ableton Live:

**MPE / note expression.** Las notas de instrumento guardan su propio **bend
(pitch por nota)**: lo que grabes con un teclado MPE (pitch-bend por nota) se
reproduce con ese doblaje de afinación. En directo, la rueda de pitch del teclado
también dobla el tono de las voces (sampler y sintetizador). Se guarda en el proyecto.

**Rack de efectos en paralelo.** Nuevo botón **RACK ⫴** en Dispositivos: al activarlo,
los plugins de la pista se procesan en **cadenas paralelas** (asigna cada plugin a la
Cadena 1-4) y se **suman** a la salida, como un Audio Effect Rack de Ableton. Con los
8 macros por pista ya existentes, tienes el rack con macros completo. Se guarda en el
proyecto y es 100% compatible: con el rack apagado, los plugins siguen en serie.

**Sincronía de tempo (MIDI Clock IN / Link).** *Opciones → Sincronizar al tempo externo*:
NovaDAW **sigue el tempo y el play/stop** de otro equipo o app que envíe MIDI Clock
(detección de BPM suavizada). Junto al envío de MIDI Clock que ya existía, la sincronía
es bidireccional. (El protocolo propietario Ableton Link requiere su SDK; MIDI Clock es
el estándar compatible con prácticamente todo.)

**Además:** la automatización por puntos ahora cubre los Envíos A/B/C/D, y el Lanzador
tiene Follow Actions (lanzar el siguiente clip o parar tras N compases).

---

## v5.15 — Automatización de envíos + Follow Actions (sesión)

**Automatización completa de parámetros.** La automatización por puntos (breakpoints)
del arreglo ahora controla, además de Volumen y Panorama, los **Envíos A / B / C / D**.
En la cabecera de pista, el selector de parámetro cicla por los seis. El motor aplica
el valor automatizado en tiempo real durante la reproducción.

**Follow Actions (acciones de seguimiento) en el Lanzador.** Clic derecho en un clip
de sesión → *Follow Action*: que tras 1, 2 o 4 compases lance automáticamente el
**siguiente clip** de la pista (encadena secciones), o que **pare**. Un indicador
(↪ / ■) marca los clips con acción. Como en Ableton Live.

> Nota: tras revisar el motor, varias funciones que parecían faltar YA existían en
> NovaDAW: Capture MIDI (menú Crear), Groove Pool (swing/plantillas) y los seis modos
> de warp (Beats, Tones, Texture, Re-Pitch, Complex, Complex Pro).

---

## v5.14 — Envíos y retornos A/B/C/D (punto 4 completo)

**Más envíos/retornos, como Ableton.** Además de los retornos A y B, ahora puedes
tener hasta cuatro retornos dedicados (A, B, C, D) con sus propios **mandos de
envío** en cada tira del mezclador. Crea retornos desde *Crear → Pista de retorno*
(se nombran A, B, C, D…) y cada pista muestra un mando de envío por cada retorno
existente. El motor suma cada envío a su bus, lo procesa con los efectos y el fader
del retorno y lo manda al Master. Los envíos C/D respetan pre/post-fader y el solo.
Se guardan en el proyecto.

Corregido también un valor por defecto del motor (monitorización) para que una
pista recién creada reproduzca siempre sus clips salvo que elijas In/Auto+armada.

---

## v5.13 — Más cerca de Ableton: monitorización real, RMS, puntos de toma y freeze

Tras estudiar el motor interno de Ableton Live, cuatro mejoras para igualar su flujo:

**Monitorización In / Auto / Off real.** Como en Ableton: **In** convierte la pista
en un *aux* (pasa su ENTRADA/resample y silencia sus clips), **Auto** monitoriza la
entrada solo cuando la pista está armada, **Off** reproduce siempre los clips. Los
botones del mezclador y de la cabecera están sincronizados y afectan al motor en vivo.

**Puntos de toma del ruteo (Pre FX / Post FX / Post Mixer).** Al rutear una pista a
otra puedes elegir dónde se toma la señal: **Post Mixer** (tras fader y pan, por
defecto), **Pre FX** (antes de los efectos) o **Post FX** (tras los efectos, antes del
fader). Selector "Toma:" en cada tira del mezclador.

**Medidores con RMS + pico.** Los medidores muestran ahora la barra clara de RMS
(sensación de volumen) además de la línea de pico, como los de Ableton.

**Congelar / Aplanar pista a audio.** (Ya disponible) Clic derecho en la cabecera →
*Congelar* (reversible) o *Aplanar a audio* (integra los efectos en un clip).

> Envíos/retornos: además de los retornos A y B con sus mandos, puedes crear tantos
> buses de efectos como quieras ruteando varias pistas a una pista-bus (ahora que el
> ruteo pista→pista funciona). Mandos de envío dedicados C/D: próximamente.

---

## v5.12 — Arreglado el ruteo pista→pista (resample) + varias fuentes a un destino

**Corregido el resample que salía EN BLANCO.** Al rutear una pista hacia otra
(p. ej. un instrumento o un audio hacia Audio 1 en "Resample") la grabación salía
muda. Causa: el motor aplicaba el enrutado mientras aún construía las pistas, así
que la pista destino todavía no existía y el ruteo se caía a Master. Ahora el
enrutado de salida se aplica en una 2ª pasada, con todas las pistas ya creadas.
El audio ruteado llega a la pista destino y se graba correctamente.

**Rutear VARIAS pistas al mismo destino.** La entrada "De otra pista →" ahora
AÑADE la fuente sin quitar las demás: puedes mandar varias pistas (instrumentos y
audios) a una sola pista de audio y grabarlas juntas (submezcla/bounce). La pista
destino muestra todas las fuentes ("← de A, B"). "(ninguna)" las quita todas.

---

## v5.11 — Ruteo "de dónde viene el sonido" + mezclador y pistas totalmente sincronizados

**Grabar en la pista armada (resample de instrumento → audio).** La grabación va
ahora a la pista **armada** (punto rojo ●), no a la seleccionada. Así, para hacer
resample de un instrumento a una pista de audio: armas la pista de audio (con el
instrumento ruteado hacia ella) y graba AHÍ, aunque tengas seleccionado el
instrumento. Antes grababa por error en la pista de instrumento.

**"Audio From": elige de dónde viene el sonido.** En la ENTRADA de cualquier pista
(cabecera del arreglo o tira del mezclador) puedes elegir **De otra pista →** y
seleccionar el instrumento o la pista de audio que la alimenta. La pista destino
muestra **"← de X"** para que se vea siempre el origen del sonido.

**Mezclador y pistas totalmente sincronizados.** Los botones **M / S / Armar**, el
**fader** de volumen, el **knob** de panorama y los **ruteos** comparten estado: lo
que cambies en el mezclador se refleja en la pista del arreglo y viceversa, al
instante.

---

## v5.10.1 — Arreglo: el mezclador ya no se cae

- **Corregido un cierre inesperado al abrir el Mezclador** (y al importar/añadir
  pistas con el mezclador abierto). El temporizador de medidores podía usar punteros
  a tiras ya destruidas; ahora el registro de medidores se limpia al reconstruir el
  mezclador y cada medidor se autodesregistra al destruirse.

---

## v5.10 — Tocar en vivo con teclado MIDI + piano roll a toda altura

**Tocar en vivo con un teclado/controlador MIDI.** Nuevo botón **🎹 EN VIVO**
en la barra de transporte: al activarlo, el teclado MIDI hace sonar en tiempo
real el instrumento de la pista seleccionada (bajos muestreados Growly/Swag o el
sintetizador). Motor de voces polifónico (24 voces) con ataque anti-clic y
liberación suave; respeta tono, ataque, liberación, pegada, drive y nivel del
instrumento, y los cambios de los mandos se oyen al instante. Note-on/off,
velocidad y *all-notes-off* (CC 123) soportados.

**Piano roll a toda altura.** El editor de piano ahora ocupa todo el panel y se
desplaza por un rango completo (C1–B6) en vez de verse solo un trozo. Al abrir un
clip se centra automáticamente en sus notas (o en C3 si está vacío).

**Octava siempre visible.** Cada tecla blanca muestra su nombre + octava
(C3, D3, E3…), con el *do* en negrita, para no perder nunca la referencia.

---

## v5.09 — Instrumentos tocables: piano roll → sonido (se cierra el círculo)

- **Las notas del piano roll ahora SUENAN** con el instrumento de la pista. Antes el piano roll era solo un editor: las notas no se guardaban ni se reproducían. Ahora:
  - Cada pista guarda su **instrumento** (`sound`), y cada clip guarda sus **notas MIDI** (se persisten en el .ndaw).
  - Al reproducir, el motor **renderiza las notas con el instrumento de la pista** (sintetizador o sampler). Verificado: suena de verdad.
- **Asignar instrumento**: doble clic en un instrumento del navegador lo asigna a la pista seleccionada (o crea una pista nueva con él). Doble clic en el clip abre el **piano roll** ligado a ese clip; dibuja notas y pulsa Play.
- **Los bajos nuevos aparecen en el navegador** (Instrumentos → Bajos muestreados / eléctricos / sinte, y Sonidos → Bajos). Antes las listas estaban escritas a mano y no los incluían.

## v5.08 — Sampler con velocidad y round-robins + segundo bajo

- **Capas de velocidad (3) y round-robins (2)** en el sampler: la fuerza con que tocas elige una muestra más suave o más dura, y las notas repetidas alternan toma para evitar el efecto «ametralladora». Afinación verificada en todo el rango.
- **Segundo bajo muestreado: «Bajo Swag (muestreado)»** — bajo con cuerdas planas (Swagbass), más oscuro y percusivo, como contraste al Growly brillante.
- Nota sobre Fashionbass: no está disponible en un repositorio accesible (la web de Karoryfer está bloqueada por la red del entorno de compilación), así que como segunda voz se incluye Swagbass, también CC0. Ambos bancos: 174 muestras WAV en `samples/bass`.
- Muestras: Growlybass + Swagbass de dsmolken / Karoryfer Samples, **CC0 1.0** (dominio público).

## v5.07 — Bajo realista MUESTREADO (sampler) con samples CC0

- **Nuevo motor de muestreo (sampler)** en NovaDAW: carga un banco de WAV (una por nota raíz) y al tocar reproduce la muestra más cercana resampleada al tono pedido, con envolvente. Afinación verificada (error <0.5% en casi todo el rango del bajo).
- **Nuevo instrumento «Bajo Growly (muestreado)»**: bajo eléctrico real (Squier Jazz) con 14 notas muestreadas cada tercera menor, cubriendo el rango de un bajo. Se toca por MIDI como cualquier instrumento.
- **Muestras: Growlybass de dsmolken / Karoryfer Samples, licencia CC0 1.0** (dominio público, redistribuibles). Incluidas en `samples/bass` junto al programa (y en el instalador). No es el Scarbee Rickenbacker de Native Instruments, pero sí un bajo real muestreado y legal.

## v5.06 — Pistas importadas en el mezclador + bajo eléctrico (instrumento)

- **La pista de un audio importado aparece ya en el mezclador** con sus envíos y retornos. Antes el mezclador se construía una sola vez desde el motor y no reflejaba las pistas nuevas; ahora se reconstruye al importar y al abrir la pestaña Mezclador, y el motor se reconstruye al importar (no solo al pulsar Play).
- **Nuevo instrumento: bajo eléctrico** (4 voces: púa, dedos, pisado, brillante) con pegada de púa en el ataque, en el motor de instrumentos, tocable por MIDI.
- Nota: no es un clon del Scarbee Rickenbacker Bass de Native Instruments (librería muestreada comercial, con marcas propias); es un bajo original de síntesis. Para un bajo realista muestreado existen librerías CC0 (dominio público) como las de Karoryfer o FreePats, que requerirían añadir un motor de muestreo.

## v5.05 — NovaEspañola rediseñado a medida de una guitarra concreta

- **NovaEspañola reconstruido** y afinado a una guitarra española de referencia (resonancia de caja medida ~182 Hz, medios ahuecados y agudos que caen pronto). Cadena limpia sin aliasing: expansor/puerta por **RMS** (limpia el suelo de ruido de ~−46 dBFS de verdad), **high-cut** para quitar el siseo, control de la **resonancia de caja a 182 Hz**, realce de ataque (uñas), compresión, saturación de madera a 4×, aire y reverb.
- **20 parámetros** y **18 presets de estilo** (Natural, Clásica, Flamenca, Rumba, Bolero, Copla, Bulería, Sevillanas, Trémolo, Punteo, Rasgueo, Picado, Concierto, Cálida, Brillante, Íntima, Moderna, Cercana).
- **17 presets «Esta guitarra»** en la barra de presets del plugin, y **6 presets de EQ** para esta guitarra en NovaEQ (equilibrada, anti-retumbo, presencia, cálida, definición, brillante).
- Nota: los plugins de guitarra siguen en proceso; este queda afinado a esta guitarra en concreto.

## v5.04 — Grabar en la barra amarilla + preservar la posición al reconstruir

- **La grabación empieza en la barra amarilla** (cabezal de la línea de tiempo), en cualquier pista, esté ruteada o no. Puedes grabar **una o varias veces** en la misma pista a distintas posiciones, y **dejar huecos en blanco** (grabar lejos del contenido; el motor no se para al final si no hay bucle).
- **El motor conserva la posición al reconstruirse**: antes, al reproducir/grabar con cambios pendientes se recreaba el motor en la posición 0 y el cabezal saltaba al principio; ahora se queda donde está. Esto arregla también el salto del cabezal al editar durante la reproducción.

## v5.03 — Grabación interna (resample / bounce) del ruteo

- **Grabar el ruteo a un clip real.** Al grabar una pista hacia la que otra está ruteada (o con su entrada puesta en «Resample (interno)»), NovaDAW graba el **audio ya procesado** de esa pista (que incluye lo recibido por routing), en vez de la entrada física. El resultado es un clip de audio real: puedes silenciar o borrar la pista original y la grabada sigue sonando.
- Arreglo de dos síntomas: antes se grababa **ruido** (de la entrada de hardware) y, al silenciar el origen, la pista grabada **no sonaba** (nunca se capturó la señal ruteada).

## v5.02 — Recorte del loop sincronizado en vivo con el clip

- **Al arrastrar las asas del loop en el editor, el clip de la pista se recorta a la vez**, en tiempo real (antes solo al soltar). Repintado visual ligero del arreglo/lanzador sin reconstruir el motor en cada píxel.

## v5.00 — Arreglo: los plugins VST3 insertados no aplicaban su efecto

- **Los efectos (reverb, delay, etc.) ahora se oyen al insertarlos.** Al añadir un plugin se guardaban 3 parámetros genéricos falsos («Mezcla/Entrada/Salida») que al cargar se aplicaban **por posición** y sobrescribían los 3 primeros parámetros REALES del plugin con valores equivocados, dejando el efecto prácticamente en seco (solo se notaba al poner la pista en solo).
- Ahora, al insertar un plugin se leen sus **parámetros reales** con sus **valores de fábrica reales**; el efecto suena desde el primer momento.
- **Proyectos antiguos**: al cargar, los valores guardados solo se aplican si su número coincide con el de parámetros reales del plugin; los 3 falsos se ignoran y el plugin usa sus valores por defecto.
- Nuevo **manual de usuario en PDF** con capturas: [`docs/NovaDAW3-Manual.pdf`](docs/NovaDAW3-Manual.pdf).

## v4.99 — Enrutado completo estilo Ableton (grupos-bus, pista→pista, MIDI→audio)

- **Grupos como buses reales**: cada grupo suma sus pistas con su propio fader, pan, mute y efectos (plugins) antes del máster; soporta grupos anidados. Las pistas de un grupo se enrutan a él automáticamente. Tiras de grupo en el mezclador.
- **Enrutado pista→pista y MIDI→audio** («Audio To» de Ableton): la salida de una pista puede ir a otra pista, que la procesa con su cadena y fader. Orden de proceso topológico (admite cadenas A→B→C).
- **Solo destinos REALES**: el selector de salida (en el mezclador y en la cabecera del arreglo) lista Master, los retornos, los grupos y las demás pistas que EXISTEN en el proyecto. Eliminados los grupos/entradas fijos inventados (p. ej. «Grupo COROS», entradas Maschine/Focusrite falsas).
- Enrutado conforme a la documentación oficial de Ableton Live (sección In/Out «Audio To»).
## v4.98 — Enrutado de salida de los canales (Master / Retornos)

- **Cada canal del mezclador se enruta de verdad**: su salida puede ir al Master o a un Retorno existente (A/B), y el motor dirige la señal seca al destino elegido (la pista pasa a sonar a través de ese retorno, con su fader y efectos).
- **Solo se listan destinos REALES**: el selector de salida muestra Master y los retornos que existen en el proyecto. Se eliminaron los grupos fijos inventados («Grupo VOCES/COROS») que aparecían aunque no existieran.
- **El máster ya no ofrece redirección** a grupos/canales: muestra «Salida física». Los retornos van al máster sin selector.
- El destino de salida se guarda en el proyecto.

## v4.97 — Arreglo del bucle de clip (sonaba sólo la 1ª vez / sin onda)

- **El segundo bucle y siguientes ya suenan**: un paso guardaba la región y la reseteaba cuando el tramo era el clip entero, con lo que el motor no entraba en modo bucle y sólo reproducía la primera repetición. Corregido.
- **La onda se dibuja en todas las repeticiones**: el arreglo ahora repite (tilea) la onda del tramo en cada repetición, con separadores entre repeticiones.
- El editor muestra el audio completo del clip en bucle (para reeditar el tramo) aunque el clip ocupe sólo una unidad.

## v4.96 — Bucle de clip estilo Ableton (loop en el editor ↔ clip)

- **El loop del editor configura el clip como bucle (estilo Ableton Live)**: al activar «Loop» en el editor, el clip se ajusta exactamente al tamaño del tramo elegido (se contrae o se alarga) y queda en modo bucle.
- **Arrastrar el borde derecho del clip repite el tramo en bucle** tantas veces como quieras (como en Ableton): estiras y se reproduce la misma secuencia repetida.
- **Sin loop, arrastrar el borde estira el clip** (time-stretch con warp). Los trozos divididos no cambian de comportamiento.
- Nuevos campos de clip persistentes (unidad de bucle y modo de estirado); el motor repite/estira también los clips en RAM, no solo los de WAV.

## v4.95 — Compases en el editor, tempo del clip y más presets de guitarra

- **Compases numerados con sus tiempos en el editor**: regla musical sobre la onda con el número de compás en negrita y los tiempos (1..n) dentro de cada compás, alineados a la línea de tiempo de la canción y a la signatura del proyecto.
- **Detectar tempo del clip y cuadrarlo a N compases**: nuevo control «Compases: Auto/1/2/4/8/12/16/24/32» + botón «Detectar y cuadrar». Calcula el tempo del clip y lo warpea para que encaje exactamente en esos compases al tempo del proyecto (Auto deduce los compases por la duración).
- **Muchos más presets de guitarra por técnica y estilo**, cada tipo en su plugin: acústica (rasgueo pop/folk/country/rock, punteo fingerstyle/celta/travis, arpegios, rítmica funk/reggae, bossa, percusiva), eléctrica (rítmica rock/funk/ska/metal, punteo blues/rock/shred, arpegio, chicken pickin, comping jazz, shoegaze) y española (rasgueo flamenco/rumba/sevillanas, punteo clásico/picado, arpegio, trémolo, bulería, golpe, bolero, tango, fandango).

## v4.94 — NovaTune: editor animado del autotune

- **Nuevo editor dedicado de NovaTune** en la línea de los nuevos plugins, con animaciones: tono detectado en grande (nota + Hz), medidor de cents con aguja viva, teclado con la nota objetivo iluminada y **curva de tono** que desplaza en vivo la entrada (gris) y el tono corregido (color), más barrido y cursor pulsante.
- **NovaTune publica su análisis** (nota detectada, cents, nota objetivo y presencia de voz) vía el hook `poll()`, para dibujarlo en vivo.
- **Detección de tono mejorada**: corrección de octava (prefiere la octava real cuando un submúltiplo correla bien), que afina tanto la lectura como la corrección.

## v4.93 — NovaTonalidad: detector del tono de la canción

- **Nuevo plugin NovaTonalidad**: encuentra la tonalidad de una canción (24: 12 mayores + 12 menores). Analiza el audio con un banco Goertzel afinado a las notas, calcula el cromagrama y lo correla con los perfiles de Krumhansl-Schmuckler. Editor dedicado con la tonalidad grande, la relativa y el código Camelot, barra de confianza y cromagrama de 12 barras en vivo; controles de Estabilidad y Reiniciar. Es un analizador: el audio pasa intacto.
- **Framework de plugins**: nuevo hook opcional `poll()` para que un plugin publique valores de solo lectura (como el resultado de un analizador) que la interfaz lee en vivo.

## v4.92 — Recorte de loop en el editor, retornos y presets afinados

- **Recortar y hacer loop desde el editor de clips**: sobre la onda aparecen dos **asas azules** (izquierda y derecha) que arrastras hacia dentro para elegir el tramo; lo de fuera se oscurece y una etiqueta muestra su longitud en pulsos. Tres botones nuevos en la barra del editor: **Loop** (reproduce solo el tramo), **Recortar al tramo** (deja el clip con ese tramo y recalcula la onda) y **Todo el clip**. El tramo se guarda en el clip y en el proyecto `.ndaw`. (También `Shift`+arrastre para dibujar un tramo nuevo.)
- **Pistas de retorno arregladas**: los efectos de los retornos suenan en la mezcla normal; ya no hace falta poner el retorno en solo para oírlos.
- **Presets de voz y guitarra afinados** para no producir siseo/sobresaturación, con tope de agudos dinámico en NovaMiGuitarra.
- **Nuevos plugins** de canal: **NovaMiVoz** y **NovaMiGuitarra**, y familia de efectos estilo NI enriquecida (NovaRaum con difusión/anchura/congelar, etc.).
- **Página de tutorial** con capturas reales de la aplicación: [`tutorial.html`](tutorial.html).

## v4.91 — Warp con marcadores (Ableton) y cursor en el editor

- **Warp con marcadores** en el editor de onda: franja superior con marcadores; doble clic crea uno, arrástralo a la rejilla y el audio se estira con Rubber Band (modo Complex). Pseudomarcador gris sobre los transitorios. Botones *Warp → rejilla* y *Deshacer warp*.
- **La línea de tiempo pasa por el editor**: cursor de reproducción (línea roja) que recorre la onda.

## v4.90 — Grabación en la rejilla, warp por toma y guardado Ableton

- **Compensación de latencia al grabar** (entrada+salida del ASIO) + ajuste manual en ms: lo grabado cae en la rejilla, no desfasado.
- **Comping** sin pasadas mudas; comp sin posiciones negativas.
- **Warp por toma** y **volcado del comp a una pista de audio** (clic derecho en un carril de toma), ajustando a la rejilla con Rubber Band Complex.
- **Guardado estilo Ableton**: cada proyecto en su carpeta y con su nombre (no más "La noche es su refugio"); el título muestra el nombre real.
- **Editor con zoom por todos los lados**: rueda = horizontal, Ctrl+rueda = vertical (amplitud), Shift+rueda/botón central = desplazar.

---

---

## v4.89 — Streaming de audio desde disco (proyectos grandes)

- **Streaming de clips desde disco.** Los clips grandes se leen del WAV por bloques mientras suenan, con un **hilo lector** dedicado y un **búfer circular** por clip, en vez de cargar todo el audio en RAM. El callback de audio nunca toca el disco (lee solo del búfer, con *trylock*). Muchísima menos memoria en proyectos grandes.
- **Sin pérdida.** Los temporales de streaming se escriben en float32: el audio en streaming es **bit a bit idéntico** al de RAM (verificado: diferencia 0).
- **Warp/tono.** Los clips warpeados o transpuestos se pre-renderizan una vez a un WAV temporal y se transmiten desde ahí (no se recalcula el warp en vivo).
- **Vuelta automática a RAM.** Si el disco no da abasto para un clip, ese clip se recarga solo en RAM; el sonido nunca se congela.
- **Umbral y ajuste.** Los clips de menos de 2 s se quedan en RAM. Conmutador en *Opciones → Streaming de disco (proyectos grandes)*, activado por defecto.

## v4.88 — Apertura instantánea de proyectos

- La onda (picos) se guarda dentro del propio `.ndaw` (1 byte/pico, base64). Abrir un proyecto grande ya no recalcula los picos releyendo cada WAV. Compatible hacia atrás.

## v4.87 — Cada plugin con su propia pantalla

- Los 10 plugins VST3 tienen interfaz gráfica propia y distinta, con sus gráficas (curva de transferencia, respuesta en frecuencia, LFO…) y mandos mapeados a sus parámetros reales. Doble clic sobre el plugin en *Dispositivos*.

---

---

## v9.34 — Enrutado al estilo Ableton Live, multisalida, grupos visuales y arranque con progreso

**Enrutado de audio como en Ableton (Audio From / Audio To)**
- Cada pista de audio tiene dos campos visuales, clicables con el ratón (clic izquierdo o derecho): **Audio From** (de dónde entra) y **Audio To** (a dónde sale). Se ven en la cabecera de la pista y muestran en todo momento el origen, el canal y el destino.
- **Audio From:** entrada física (micro/línea, con su canal mono o par estéreo), la **mezcla de otra pista**, o una **salida concreta de un instrumento** (ver multisalida).
- **Audio To:** **Master**, un **grupo**, o **la entrada de otra pista** (al mandarla a otra pista, la fuente sale del Master, como en Ableton). También *Nuevo grupo con esta pista*.
- **Monitor In / Auto / Off** de tres estados en cada pista, igual que Ableton (In = siempre; Auto = al armar y con el transporte parado; Off = nunca).

**Multisalida de instrumentos (Maschine, Kontakt…)**
- El host abre **todas** las salidas del plugin (hasta 16 estéreo + la principal). Así puedes enviar **cada sonido/pad a una pista distinta**: en la pista receptora eliges *Audio From → (instrumento) · salida 3/4, 5/6…*. Tú controlas el enrutado, sin que se creen pistas automáticamente.

**Grupos y comping perfectamente distinguibles (visual como Ableton)**
- Las pistas dentro de un **grupo** muestran la **franja de color del grupo** a la izquierda, el fondo tintado de ese color y un **corchete de cierre** en el último miembro.
- Los **carriles de comping (tomas)** tienen aspecto propio (franja a rayas y fondo distinto), se distinguen a simple vista de los grupos y se **pliegan/despliegan** desde el triángulo de la pista madre.

**Mapeo MIDI por proyecto (archivo propio)**
- El mapeo MIDI se guarda en un fichero **`<proyecto>.midimap`** junto al proyecto y se **carga al abrir ese proyecto**. Cada proyecto tiene el suyo; al abrir otro, se carga su propio mapeo.

**Arranque y apertura con barra de progreso**
- **Pantalla de inicio con barra de progreso** al abrir el programa (hasta que termina de cargar) y al **abrir un proyecto** (avanza mientras cargan las pistas).

**Máster de guitarra eléctrica**
- Nuevo plugin **NovaMasterGuitarraElectrica**: cadena de masterización (domado del medio nasal ~1,5 kHz, cuerpo, presencia, aire, pegada, calor, amplitud y limitador) con analizador y curva de EQ en vivo y 8 presets de limpio a carácter.

**Plugins**
- **NovaFX: 45 plugins** (VST3 y CLAP), incluidos el sintetizador wavetable **NovaColoso** y los másteres de guitarra.

---

## v9.34 — Efectos pro, cuantización de audio, comping a color y presets de voz

> **Nota sobre la numeración:** a partir de esta versión la numeración pública **coincide con la del propio programa** (la que ves en el título de la ventana y en *Ayuda → Acerca de*). Por eso saltamos de la 6.6 a la **9.34**. Es una actualización normal; en winget aparece como versión superior.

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
- **NovaFX: 45 plugins** (VST3 y CLAP).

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
