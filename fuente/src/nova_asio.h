/* NovaDAW3 — host ASIO (driver nativo de la interfaz, p.ej. Focusrite USB ASIO).
   Enumera los drivers ASIO instalados, carga el elegido por COM, y conecta la
   reproducción (salida) y la grabación (entrada) al motor. En no-Windows, stub. */
#ifndef NOVA_ASIO_H
#define NOVA_ASIO_H
#include "nova_core.h"
#ifdef __cplusplus
extern "C" {
#endif

/* --- enumeración de drivers --- */
int         nova_asio_num_drivers(void);
const char* nova_asio_driver_name(int index);   /* NULL si fuera de rango */

/* ventana principal para el init() del driver (HWND); opcional */
void nova_asio_set_hwnd(void* hwnd);

/* --- arranque/parada del stream (salida + entrada full-duplex) --- */
/* arranca el driver `index` al `sampleRate` pedido. Devuelve 1 si ok.
   Rellena (si no es NULL) la latencia de salida en frames y el SR real. */
int  nova_asio_start(NovaEngine* eng, int index, int sampleRate,
                     int* outLatencyFrames, int* outRealSR);
void nova_asio_stop(void);
int  nova_asio_is_running(void);
int  nova_asio_inputs(void);                    /* nº de canales de entrada abiertos */
const char* nova_asio_last_error(void);
const char* nova_asio_active_name(void);        /* nombre del driver activo */
int  nova_asio_buffer_frames(void);             /* tamaño de búfer en uso */
int  nova_asio_total_latency_frames(void);      /* latencia round-trip (entrada+salida) en frames */
int  nova_asio_output_latency_frames(void);     /* latencia de salida en frames (para el cursor) */

/* abre el panel de control del driver `index` (ajustes de latencia, etc.) */
int  nova_asio_control_panel(int index);

/* --- grabación: arma/desarma la captura de la entrada (el stream ya corre) --- */
int  nova_asio_rec_start(void);
int  nova_asio_rec_stop(float** pcm, int* frames, int* channels);
int  nova_asio_rec_active(void);
/* feedback en vivo: rellena `want` picos (0..1) de lo grabado hasta ahora */
int  nova_asio_rec_peaks(float* out, int want);
float nova_asio_rec_level(void);                /* nivel de pico instantáneo 0..1 */

#ifdef __cplusplus
}
#endif
#endif
