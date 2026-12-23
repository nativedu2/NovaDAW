<p align="center">
  <img alt="NovaDAW3" src="https://img.shields.io/badge/NovaDAW3-v4.82-f5c400">
  <img alt="Estado" src="https://img.shields.io/badge/estado-la%20build%20m%C3%A1s%20estable-brightgreen">
  <img alt="Plataforma" src="https://img.shields.io/badge/Windows-x64-2d2d2d">
  <img alt="Formatos" src="https://img.shields.io/badge/VST3%20%C2%B7%20CLAP%20%C2%B7%20ASIO-gold">
</p>

<h1 align="center">NovaDAW3 — v4.82</h1>

<p align="center"><b>La versión más estable de NovaDAW hasta ahora.</b><br>
DAW completa en Qt sobre motor de audio en C, con 10 plugins VST3 propios e IA opcional.</p>

<p align="center"><a href="MANUAL.md"><b>📖 Manual ilustrado — cómo se usa todo</b></a></p>

---

## Qué es

NovaDAW3 es una estación de audio digital (DAW) para Windows x64: grabación, arreglo,
edición de audio y MIDI, warp, mezclador, lanzador de clips (estilo sesión), comping a
color, racks de instrumentos, automatización, y hospedaje de plugins **VST3** y **CLAP**.
El motor de audio está escrito en C; la interfaz en C++/Qt.

## Novedades destacadas de esta build

- **10 plugins VST3 propios de NovaDAW** incluidos (ver tabla abajo), con diseños 100 %
  originales — no son copias de productos comerciales.
- **Comping → clip**: lleva el comp al editor en un clic (clic derecho en la cabecera de
  la pista → *Comp → clip*). Fusiona las tomas elegidas en un clip y lo abre en el editor.
- **Grooves por estilo** (Groove Pool ampliado): hip-hop, house, funk, jazz, latino, D&B,
  presets MPC, etc.
- **Comping más pulido**: grabación lineal, bucle desactivado por defecto (sin línea ni
  función si no lo activas), selección de bucle imantada a compases, y un color distinto
  por carril de toma.
- **Ronda de estabilidad en los plugins**: protección de denormales (FTZ/DAZ) para evitar
  picos de CPU al decaer el audio a silencio, y de-esser reescrito con el método
  sustractivo (mucho menos coste).

## Los 10 plugins VST3

| Plugin | Categoría | Parámetros principales |
|---|---|---|
| **NovaComp** | Dinámica | Umbral, Ratio, Ataque, Release, Makeup, Mezcla |
| **NovaLimiter** | Dinámica | Ganancia, Techo, Release (con look-ahead) |
| **NovaGate** | Dinámica | Umbral, Ataque, Hold, Release, Rango |
| **NovaDeEsser** | Dinámica | Frecuencia, Umbral, Reducción (sustractivo) |
| **NovaEQ** | EQ | 3 bandas: graves/medios (con Q)/agudos + salida |
| **NovaVerb** | Reverb | Tamaño, Amortiguación, Anchura, Mezcla |
| **NovaDelay** | Delay | Tiempo, Realimentación, Tono, Ping-Pong, Mezcla |
| **NovaDrive** | Distorsión | Drive, Tono, Mezcla, Salida |
| **NovaChorus** | Modulación | Velocidad, Profundidad, Mezcla |
| **NovaFlanger** | Modulación | Velocidad, Profundidad, Realimentación, Mezcla |

Los plugins se cargan en NovaDAW (pestaña **Dispositivos → +**) y, instalados, en
cualquier otro DAW (Bitwig, Reaper, etc.).

## Instalación

**Opción A — Instalador (recomendado).** Descarga
[`NovaDAW3-Instalador.exe`](../../descargas/NovaDAW3/NovaDAW3-Instalador.exe) y ejecútalo.
Instala el programa, los 10 plugins (en el sistema, para todos los DAW), accesos directos y
desinstalador.

**Opción B — Portátil.** Descarga
[`NovaDAW3-v4.82.zip`](../../descargas/NovaDAW3/NovaDAW3-v4.82.zip), descomprime y ejecuta
`NovaDAW3.exe` (deja los `.dll`, `platforms\` y `VST3\` al lado).

> También: [solo los plugins VST3](../../descargas/NovaDAW3/NovaDAW3-Plugins-VST3.zip) ·
> [instalador de IA](../../descargas/NovaDAW3/NovaDAW3-IA.zip).

> El instalador no está firmado con un certificado de pago, así que Windows SmartScreen
> puede avisar la primera vez: *Más información → Ejecutar de todas formas*.

## IA opcional (separación de stems + audio→MIDI)

En la carpeta [`IA/`](../../IA) hay un instalador del backend de IA basado en herramientas
open-source:

- **Demucs** — separa una mezcla en pistas (batería, bajo, voz, otros). Usa GPU NVIDIA si la hay.
- **basic-pitch** (Spotify) — transcribe audio a MIDI polifónico.

Ejecuta `IA/instalar_IA.bat` (requiere Python 3.9–3.11). La primera vez descarga PyTorch y
los modelos en tu PC.

## Compilar desde el código

El código completo está en [`fuente/`](../../fuente) (programa + plugins + scripts).
Requisitos: `mingw-w64`, Qt 5.15.2 (mingw) y, opcional, `nsis` para el instalador.

```bash
bash fuente/build_cross.sh     # NovaDAW3.exe (Windows)
bash fuente/build_plugins.sh   # los 10 plugins VST3 (+ instalador si hay NSIS)
```

Detalles en [`fuente/COMO_COMPILAR.txt`](../../fuente/COMO_COMPILAR.txt).

## Licencia

Código bajo GPL-2.0 (ver [LICENSE](../../LICENSE)). Los plugins son diseños propios de
NovaDAW. Componentes de terceros en [THIRD-PARTY.md](../../THIRD-PARTY.md).
