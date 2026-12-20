<p align="center">
  <img src="img/01-vista-principal.png" alt="NovaDAW2" width="100%">
</p>

<h1 align="center">Nova<span>DAW2</span></h1>

<p align="center">
  <b>Estación de audio digital de nueva generación — interfaz en Qt sobre el motor en C de NovaDAW.</b><br>
  Grabación · Warping · Instrumentos y efectos VST3/CLAP · Mezcla · IA (stems y transcripción a MIDI)
</p>

<p align="center">
  <img alt="Estado" src="https://img.shields.io/badge/estado-EN%20DESARROLLO-ff8c00">
  <img alt="GPU" src="https://img.shields.io/badge/GPU%20probada-NVIDIA%20RTX%205060-76b900">
  <img alt="Plataforma" src="https://img.shields.io/badge/Windows-x64-2d2d2d">
  <img alt="Motor" src="https://img.shields.io/badge/Qt%20%2B%20motor%20C-f5c400">
  <img alt="Formatos" src="https://img.shields.io/badge/VST3%20%C2%B7%20CLAP-gold">
  <img alt="IA" src="https://img.shields.io/badge/IA-CUDA%2012.8-blue">
</p>

---

> ## 🚧 Proyecto en desarrollo
>
> **NovaDAW2 está en desarrollo activo.** Es una versión en evolución: puede contener fallos y el
> comportamiento cambia entre compilaciones. Se agradece el feedback.
>
> **⚠️ GPU para la IA:** por ahora la parte de IA (separación de stems y transcripción a MIDI) **solo
> se ha probado en tarjetas NVIDIA RTX 5060** (arquitectura Blackwell, CUDA 12.8). En otras GPU o sin
> GPU debería caer a CPU, pero **aún no está verificado**.

---

## ✨ Qué es

NovaDAW2 combina una **interfaz moderna en Qt** —inspirada en el flujo de trabajo de Ableton Live— con el
**motor de audio en C original de NovaDAW**, para que la reproducción, la grabación y el procesado sean
rápidos, fiables y estables. Se instala en su propia carpeta y convive con el NovaDAW original sin
interferir con él.

<p align="center"><img src="img/01-vista-principal.png" width="92%"></p>

## 🎛️ Características

### Arreglo y edición de audio
Pistas con ondas reales, barra de edición de clips (cortar, copiar, pegar, duplicar, partir), selección
múltiple de pistas con **Ctrl+clic**, y zoom fluido.

### Editor con Warp, transcripción y detección de tempo
Zoom de la onda con la rueda, detección de ataques (warp), **Encajar al tempo** (detecta el BPM y lo
estira al compás) y **Warp con la transcripción** de las notas detectadas.

<p align="center"><img src="img/02-editor-audio.png" width="92%"></p>
<p align="center"><img src="img/03-warp.png" width="92%"></p>

### Editor MIDI (piano-roll, partitura y tablatura)
Piano-roll con barra de figuras estilo Guitar Pro (redonda, blanca, negra, corchea…) y carril de velocity.

<p align="center"><img src="img/04-editor-midi.png" width="92%"></p>

### Mezclador
Canales con envíos, retornos (Reverb, Delay) y bus Master, cada uno con panorama, fader y silencio/solo.

<p align="center"><img src="img/05-mezclador.png" width="92%"></p>

### Lanzador (vista de sesión)
Rejilla de escenas × pistas para lanzar clips en directo, estilo Session view.

<p align="center"><img src="img/06-lanzador.png" width="92%"></p>

### Instrumentos, efectos y plugins
Navegador con instrumentos y efectos propios, más tus **plugins VST3 y CLAP** del sistema.

<p align="center"><img src="img/07-navegador.png" width="46%"> <img src="img/08-plugins.png" width="46%"></p>

## 🤖 IA (opcional)

En el Editor de audio, con un clip de audio seleccionado:

- **Separar stems (IA)** — divide el audio en voz, batería, bajo y resto (Demucs / audio-separator).
- **Transcribir → MIDI** — convierte el audio en notas MIDI (Basic Pitch, backend ONNX).

La IA se instala una sola vez con el script incluido, que descarga todo lo necesario (Python portable,
PyTorch con **CUDA 12.8**, el separador y la transcripción) en `%LOCALAPPDATA%\NovaDAW2\ia`.

> **Nota:** probado en **NVIDIA RTX 5060**. En otras configuraciones aún no está verificado.

## ⬇️ Instalación

1. **Programa:** ejecuta `NovaDAW2-Instalador.exe`. Se instala en `C:\Program Files\NovaDAW2`.
2. **IA (opcional):** cierra NovaDAW2 y ejecuta una vez `Instalar-IA-NovaDAW2.bat`.
3. Abre NovaDAW2. El **manual** está en el menú **Ayuda → Manual de NovaDAW2**.

## 🎹 Entradas y audio

Hasta **8 entradas** (mono y pares estéreo), driver **WASAPI** o **ASIO** (p. ej. Focusrite USB ASIO),
y proyectos `.ndaw` / `.ndz` compatibles con el NovaDAW original.

## 📘 Documentación

Manual completo con todas las opciones: [**Manual de NovaDAW2 (PDF)**](../manual/NovaDAW2-Manual.pdf) ·
[**versión web/HTML**](../manual/NovaDAW2-Manual.html) · [**Markdown**](../manual/NovaDAW2-Manual.md)

---

<p align="center"><sub>NovaDAW2 · interfaz Qt sobre el motor C de NovaDAW · proyecto en desarrollo · © 43AYE3</sub></p>
