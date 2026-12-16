<p align="center">
  <img src="img/banner.png" alt="NovaDAW + NovaFX" width="100%">
</p>

<h1 align="center">NovaDAW&nbsp;+&nbsp;NovaFX</h1>

<p align="center">
  <b>Una estación de audio digital (DAW) completa y 42 plugins — libres y gratuitos.</b><br>
  Windows&nbsp;x64&nbsp;·&nbsp;VST3&nbsp;·&nbsp;CLAP&nbsp;·&nbsp;ASIO&nbsp;/&nbsp;WASAPI&nbsp;·&nbsp;Interfaz en&nbsp;Español&nbsp;/&nbsp;English
</p>

<p align="center">
  <a href="https://github.com/nativedu2/NovaDAW/releases/latest"><b>⬇️ Descargar NovaDAW 9.23 (instalador)</b></a> &nbsp;·&nbsp;
  <a href="docs/NovaDAW-Manual.pdf"><b>📘 Manual (PDF)</b></a> &nbsp;·&nbsp;
  <a href="NOTAS-DE-VERSION.md"><b>📝 Novedades</b></a> &nbsp;·&nbsp;
  <a href="#-donativos"><b>💛 Donar</b></a>
</p>

<p align="center">
  <img alt="Versión" src="https://img.shields.io/badge/versi%C3%B3n-9.23-f5c400">
  <img alt="Plataforma" src="https://img.shields.io/badge/Windows-x64-2d2d2d">
  <img alt="Formatos" src="https://img.shields.io/badge/VST3%20%C2%B7%20CLAP-gold">
  <img alt="Licencia" src="https://img.shields.io/badge/licencia-GPL--2.0-blue">
  <img alt="Precio" src="https://img.shields.io/badge/precio-gratis-brightgreen">
</p>

<p align="center"><sub>Versión 9.23 · instalador firmado por 43aye3 (SHA-256)</sub></p>

---

<p align="center">
  <img src="img/capturas/daw-arreglo.png" alt="NovaDAW — arreglo multipista con plugins NovaFX" width="100%">
  <br><sub>Arreglo multipista con los plugins NovaFX (NovaSala, NovaMono, NovaAmp) abiertos.</sub>
</p>

## Qué es NovaDAW

**NovaDAW** es una estación de trabajo de audio digital **escrita en C, nativa para Windows**, con un flujo inspirado en los grandes secuenciadores pero **100 % libre y gratuita**. Graba, edita, mezcla y masteriza música completa sin pagar licencias. Se acompaña de **NovaFX**, una suite de **42 plugins** (VST3 y CLAP) que también funcionan en otras DAW.

### Lo que puede hacer

- 🎙️ **Grabación multipista** (mono y estéreo), con **comping por tomas** en carriles y **claqueta de entrada** (1/2/4 compases).
- 🧲 **Cuantización de audio a la rejilla**: alinea los golpes de voz/guitarra a los pulsos de la canción con warp.
- 🎛️ **Mezclador** completo: volumen, panorama, envíos, grupos, retornos, crossfader A/B, M/S, automatización.
- 🎹 **Editor** de MIDI (piano roll) y de audio (ganancia, fundidos, warp, transitorios, automatización).
- 🧩 **60+ efectos e instrumentos internos** + **42 plugins NovaFX** (VST3/CLAP) + carga de tus propios VST3/CLAP.
- 🎚️ **Masterización** con medición **LUFS** y **true-peak**, limitador, dither y normalización al exportar.
- 💾 **Exportación** a WAV / AIFF / FLAC / MP3, y **proyectos portables** (.ndz) para compartir con audios incluidos.
- 🛟 **Autoguardado y recuperación** ante cierres inesperados.
- 🌍 **Interfaz bilingüe** español / inglés.
- 🔌 Audio por **ASIO** (mínima latencia) o **WASAPI**.

---

## ✨ Novedades de la 9.23

- **4 efectos pro nuevos:** Modelador de transitorios, De-esser, Imager estéreo y Exciter.
- **Cuantización de audio a la rejilla** (manual con `Ctrl+Mayús+Q` o automática al grabar).
- **Comping a color:** cada trozo subido conserva el color de su toma y se cuadra a los compases.
- **Presets "Voz nasal" de fábrica** en todos los plugins de voz, calculados a partir del análisis de una voz grave real.
- **La numeración pública pasa a coincidir con la del programa** (9.23).

> Historial completo en **[NOTAS-DE-VERSION.md](NOTAS-DE-VERSION.md)**.

---

## 📸 Capturas

<p align="center">
  <img src="img/capturas/daw-mezclador.png" alt="Explorador, arreglo y mezclador" width="100%">
  <br><sub>Explorador de sonidos, arreglo y mezclador a la vez.</sub>
</p>

<p align="center">
  <img src="img/capturas/novamaster.png" alt="NovaMaster — masterización con LUFS y true-peak" width="100%">
  <br><sub><b>NovaMaster</b>: cadena de masterización con analizador, medición LUFS, true-peak y limitador.</sub>
</p>

<p align="center">
  <img src="img/capturas/novamaster-generos.png" alt="NovaMaster con presets por género" width="100%">
  <br><sub>Presets de masterización por género, listos para empezar.</sub>
</p>

### Algunos plugins NovaFX

<p align="center">
  <img src="img/NovaSala.png" width="32%">
  <img src="img/NovaAmp.png" width="32%">
  <img src="img/NovaMono.png" width="32%">
  <img src="img/NovaMaster.png" width="32%">
  <img src="img/NovaFuego.png" width="32%">
  <img src="img/NovaGranReal.png" width="32%">
</p>

---

## 📥 Descargar e instalar

Binario listo para Windows. **No hace falta compilar nada.**

1. Descarga el instalador desde **[Releases](https://github.com/nativedu2/NovaDAW/releases/latest)** → `NovaDAW-Instalador-v9.23.zip`.
2. Descomprime el ZIP (botón derecho → *Extraer todo*).
3. Ejecuta **`NovaDAW-9.23-Instalador.exe`**.

El instalador único trae el programa **NovaDAW** y los **42 plugins NovaFX** (VST3 y CLAP) en un solo paquete.

### Con winget

```powershell
winget install 43aye3.NovaDAW
```

> El instalador está **firmado por 43aye3** (SHA-256). Al ser un certificado propio, Windows puede mostrar el aviso de SmartScreen ("Editor desconocido"): pulsa *Más información → Ejecutar de todos modos*. Para que Windows reconozca la firma, instala el certificado público siguiendo [`descargas/Firma-43aye3-LEEME.txt`](descargas/Firma-43aye3-LEEME.txt).

Durante la instalación puedes elegir:
- ✅ Instalar los **plugins NovaFX** en las carpetas estándar (`Archivos comunes\VST3` y `\CLAP`).
- ✅ Instalar la **IA** opcional al terminar (descarga aparte; necesita internet).

**Requisitos:** Windows 10/11 de 64 bits. Para la latencia más baja se recomienda un driver **ASIO** (p. ej. [ASIO4ALL](https://www.asio4all.org/)); también funciona con **WASAPI**.

---

## 📚 Documentación

- 📘 **[Manual de NovaDAW (PDF)](docs/NovaDAW-Manual.pdf)** — guía completa del programa.
- 📙 **[Manual de NovaDAW y NovaFX (PDF)](docs/Manual-NovaDAW-y-NovaFX.pdf)** — programa + plugins.
- 🎓 **[Curso de NovaDAW (PDF)](docs/Curso-NovaDAW.pdf)** · **[versión web](docs/Curso-NovaDAW.html)** — de cero a producir.
- 📝 **[Notas de versión](NOTAS-DE-VERSION.md)** — todo el control de cambios.
- 🔒 **[Privacidad](PRIVACIDAD.md)** · ⚖️ **[Terceros / licencias](THIRD-PARTY.md)**

---

## 🌍 Idioma · Language

La interfaz está en **español e inglés**. Al primer arranque se pregunta el idioma; se puede cambiar luego en *Opciones → Idioma / Language*.

---

## 💛 Donativos

El proyecto es y será **gratuito**. Si te ha servido y quieres ayudar a que siga creciendo, puedes dejar un donativo voluntario. Cada aportación va a mantener el proyecto y a seguir desarrollándolo para quienes no pueden pagar estas herramientas.

> 👉 **[Donar con PayPal](https://www.paypal.com/donate/?business=info%4043aye3.es&item_name=NovaDAW%20-%20software%20libre&currency_code=EUR)** &nbsp;·&nbsp; PayPal: **info@43aye3.es**

Gracias de corazón. 💛

---

## Quiénes somos

Somos un proyecto independiente de **software libre**. No somos una empresa ni buscamos beneficio: desarrollamos herramientas de producción musical de nivel profesional —una DAW completa (**NovaDAW**) y un set de plugins (**NovaFX**)— y las publicamos gratis para que cualquiera pueda crear música sin pagar licencias caras.

<p align="center"><sub>© 43aye3 · Licencia GPL-2.0 · Hecho con cariño para la gente que hace música.</sub></p>
