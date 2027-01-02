<p align="center"><img src="img/portada.jpg" width="100%" alt="NovaDAW: graba, edita y mezcla tu música, con 10 plugins propios"></p>

<h1 align="center">NovaDAW3</h1>

<p align="center">Estudio de grabación completo para Windows: graba, edita, mezcla y usa tus plugins VST3 y CLAP. Gratis, de código abierto y en español e inglés.</p>

<p align="center">
  <a href="https://github.com/nativedu2/NovaDAW/raw/main/descargas/NovaDAW3/NovaDAW3-Instalador-Completo-con-Fuentes.exe"><img src="https://img.shields.io/badge/Descargar_para_Windows-5.64-d9a900?style=for-the-badge" alt="Descargar para Windows"></a>
</p>

<p align="center"><a href="docs/NovaDAW3/MANUAL.md">Manual ilustrado</a> · <a href="https://nativedu2.github.io/NovaDAW/">Página web</a> · <a href="https://nativedu2.github.io/NovaDAW/tutorial.html">Tutorial</a> · <a href="NOTAS-DE-VERSION.md">Notas de versión</a> · <a href="fuente/">Código fuente</a></p>

## Cómo es

![Vista de arreglo de NovaDAW3](img/novadaw3/01-arreglo.png)

| | |
|---|---|
| ![Mezclador](img/novadaw3/03-mezclador.png)<br>**Mezclador** con envíos, grupos, retornos y sidechain. | ![Editor de audio](img/novadaw3/02-editor-audio.png)<br>**Editor de audio** con ganancia, fundidos y warp. |
| ![Lanzador de clips](img/novadaw3/04-lanzador.png)<br>**Lanzador de clips** para tocar en directo. | ![Ruteo de pistas](img/novadaw3/05-enrutado.png)<br>**Ruteo** de entradas y salidas por pista. |

## Qué puedes hacer

- **Grabar** varias pistas a la vez, en mono o estéreo, y elegir lo mejor de cada toma.
- **Tocar en vivo** con tu teclado MIDI, con instrumentos propios o con los tuyos.
- **Cargar tus plugins** VST3 y CLAP, instrumentos y efectos.
- **Repartir las salidas** de un instrumento en varias pistas y grabarlas por separado.
- **Editar MIDI** en piano roll y verlo también como partitura o tablatura.
- **Cuadrar el audio** a la rejilla con warp de alta calidad.
- **Mezclar** con automatización, sidechain y envíos antes o después del fader.
- **Conectar tu interfaz** por ASIO o WASAPI con baja latencia.
- **Separar una canción en pistas** o pasar audio a MIDI con la IA opcional (Demucs y basic-pitch).

## Los 10 plugins incluidos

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

Son diseños propios de NovaDAW. Una vez instalados, funcionan también en otros programas compatibles con VST3.

## Descargas

| Archivo | Para qué |
|---|---|
| [Instalador completo](https://github.com/nativedu2/NovaDAW/raw/main/descargas/NovaDAW3/NovaDAW3-Instalador-Completo-con-Fuentes.exe) | **Recomendado.** Versión 5.64, con los 10 plugins y el código fuente (30 MB). |
| [Versión portátil](https://github.com/nativedu2/NovaDAW/raw/main/descargas/NovaDAW3/NovaDAW3-v4.91.zip) | Versión 4.91, sin instalar: descomprime y abre `NovaDAW3.exe` (18 MB). |
| [Instalador de los plugins](https://github.com/nativedu2/NovaDAW/raw/main/descargas/NovaDAW3/NovaDAW3-Plugins-Instalador.zip) | Solo los 10 plugins VST3, para usarlos en otro programa. |
| [Plugins sin instalador](https://github.com/nativedu2/NovaDAW/raw/main/descargas/NovaDAW3/NovaDAW3-Plugins-VST3.zip) | Los mismos plugins, para copiarlos a mano. |
| [IA opcional](https://github.com/nativedu2/NovaDAW/raw/main/descargas/NovaDAW3/NovaDAW3-IA.zip) | Separación de pistas y audio a MIDI. El código está en [`IA/`](IA). |

Necesitas Windows de 64 bits. Si Windows SmartScreen avisa la primera vez, pulsa **Más información** y después **Ejecutar de todas formas**: aparece porque el instalador no lleva un certificado de pago.

## Novedades

El historial completo está en las [notas de versión](NOTAS-DE-VERSION.md). Lo más reciente:

- **5.65 (solo en el código fuente):** las pistas que reciben el sonido de otra ya suenan, y el cabezal no sale del bucle.
- **5.64:** al grabar un instrumento con varias salidas, cada pista graba solo la suya.
- **5.63:** un indicador muestra qué salida del plugin está sonando.
- **5.61:** el proyecto guarda el estado de cada plugin.
- **5.57:** copia de seguridad automática del proyecto.

## Compilar desde el código

El código completo está en [`fuente/`](fuente). Necesitas `mingw-w64`, Qt 5.15.2 (mingw) y, si quieres crear el instalador, `nsis`.

```bash
bash fuente/build_cross.sh     # NovaDAW3.exe (Windows)
bash fuente/build_plugins.sh   # los 10 plugins VST3 (+ instalador si hay NSIS)
```

Detalles en [`fuente/COMO_COMPILAR.txt`](fuente/COMO_COMPILAR.txt) y en la
[documentación de NovaDAW3](docs/NovaDAW3/).

## Un proyecto de software libre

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

## Apoya el proyecto

NovaDAW3 es gratis y seguirá siéndolo. Si te sirve, puedes [donar con PayPal](https://www.paypal.com/donate/?business=info%4043aye3.es&item_name=NovaDAW%20-%20software%20libre&currency_code=EUR).

## Créditos y licencia

Desarrollado por **[nativedu2](https://github.com/nativedu2)** y **43aye3**.

Código bajo [GPL-2.0](LICENSE). Componentes de terceros en [THIRD-PARTY.md](THIRD-PARTY.md) y privacidad en [PRIVACIDAD.md](PRIVACIDAD.md). VST3 y ASIO son marcas de Steinberg Media Technologies GmbH.
