# Componentes de terceros / Third-party components

NovaDAW y NovaFX son software libre (licencia **GPL v2 o posterior**). Los binarios
incluyen los siguientes componentes de terceros, cada uno bajo su propia licencia:

| Componente | Uso | Licencia |
|---|---|---|
| **Rubber Band Library** — © Particular Programs Ltd. | Estirado de tiempo / warp de alta calidad | GNU GPL v2+ · https://github.com/breakfastquay/rubberband |
| **dr_wav** (David Reid) | Lectura/escritura de WAV | Dominio público / MIT-0 |
| **Shine** | Codificación MP3 | LGPL |
| **KissFFT** | FFT (dentro de Rubber Band) | BSD |
| **Speex resampler** | Remuestreo (dentro de Rubber Band) | BSD |
| **VST3 SDK (API)** — Steinberg Media Technologies | Alojar/compilar plugins VST3 | Ver `third_party/vst3/LICENSE.txt` |
| **CLAP** | Formato de plugins CLAP | MIT |

El uso de Rubber Band (GPL) determina que el conjunto se distribuya como software libre
bajo GPL. El texto completo de la licencia está en el archivo [LICENSE](LICENSE).

VST3® es una marca de Steinberg Media Technologies GmbH. ASIO es una marca de Steinberg.
Los nombres de otros productos citados pertenecen a sus respectivos dueños.
