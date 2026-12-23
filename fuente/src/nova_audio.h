/* NovaDAW3 — backend de salida de audio (arranca un stream que tira del motor) */
#ifndef NOVA_AUDIO_H
#define NOVA_AUDIO_H
#include "nova_core.h"
#ifdef __cplusplus
extern "C" {
#endif
/* arranca el stream de audio del sistema; el motor renderiza continuamente
   (silencio cuando no esta en Play). Devuelve 1 si ok. */
int  nova_audio_start(NovaEngine* eng, int sampleRate);
void nova_audio_stop(void);
const char* nova_audio_backend(void);  /* nombre del backend activo */

/* --- Grabacion por la entrada de audio (WASAPI/winmm) ---
   nova_input_start abre la captura; nova_input_stop la cierra y entrega el
   PCM capturado (float intercalado) en *pcm (el llamador hace free), con el
   numero de frames y canales. Devuelven 1 si ok. */
int  nova_input_start(int sampleRate);
int  nova_input_stop(float** pcm, int* frames, int* channels);
int  nova_input_is_active(void);
#ifdef __cplusplus
}
#endif
#endif
