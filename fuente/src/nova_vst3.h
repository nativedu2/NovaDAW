/* NovaDAW3 - host VST3 minimo: carga un .vst3, instancia el componente de audio,
   lo activa y procesa audio estereo a traves de el. API en C (igual que CLAP). */
#ifndef NOVA_VST3_H
#define NOVA_VST3_H
#ifdef __cplusplus
extern "C" {
#endif

typedef struct NovaVst3 NovaVst3;

NovaVst3* nova_vst3_open(const char* path, double sampleRate, int maxBlock);
void nova_vst3_process(NovaVst3* h, const float* inL, const float* inR,
                       float* outL, float* outR, int n);
const char* nova_vst3_name(NovaVst3* h);
void nova_vst3_close(NovaVst3* h);
void nova_vst3_logline(const char* msg);   // escribe una línea en nova_plugin_log.txt
/* Estado del plugin (instrumento cargado): guardar/restaurar con el proyecto.
   get: devuelve bloque malloc() (liberar con free) y *len; set: restaura. */
unsigned char* nova_vst3_get_state(NovaVst3* h, int* len);
void           nova_vst3_set_state(NovaVst3* h, const unsigned char* data, int len);
/* Transporte del host (tempo/posición/play) para que los plugins sincronicen al tempo del DAW. */
void nova_vst3_set_transport(double bpm, double beat, int playing);
/* Multisalida: buses de salida del plugin (para rutear a distintas pistas). */
int  nova_vst3_out_bus_count(NovaVst3* h);
void nova_vst3_out_bus_name(NovaVst3* h, int bus, char* out, int cap);
int  nova_vst3_read_out_bus(NovaVst3* h, int bus, float* L, float* R, int n);
float nova_vst3_out_bus_level(NovaVst3* h, int bus);   /* nivel 0..1 del bus (para ver cuál suena) */
/* Instrumentos VST3: encolar notas MIDI (teclado en vivo o secuenciador). */
int  nova_vst3_is_instrument(NovaVst3* h);
void nova_vst3_note_on(NovaVst3* h, int pitch, float vel, int chan);
void nova_vst3_note_off(NovaVst3* h, int pitch, int chan);
void nova_vst3_all_notes_off(NovaVst3* h);
/* GUI nativa del plugin (Kontakt, Komplete Kontrol...): se incrusta en una ventana contenedora. */
void nova_vst3_set_resize_cb(NovaVst3* h, void(*cb)(void*,int,int), void* ctx); // redimensionar contenedor
void nova_vst3_prepare_container(void* hwnd);  // WS_CLIPCHILDREN para no pintar encima del plugin
void nova_vst3_repaint(void* hwnd);            // repintado fuerte (tras abrir/redimensionar)
void nova_vst3_pump(void* hwnd);               // repintado por fotograma (mantiene viva la GUI)
int  nova_vst3_has_editor(NovaVst3* h);
int  nova_vst3_open_editor(NovaVst3* h, void* parentHwnd, int* w, int* h2);
void nova_vst3_editor_size(NovaVst3* h, int* w, int* h2);
void nova_vst3_close_editor(NovaVst3* h);
int nova_vst3_probe(const char* path, char* nameOut, int cap);

/* --- parámetros del plugin (para su propia pantalla en NovaDAW) --- */
int    nova_vst3_param_count(NovaVst3* h);
/* rellena name/unit (UTF-8) y defNorm; devuelve el id del parámetro o -1 */
int    nova_vst3_param_info(NovaVst3* h, int idx, char* name, int ncap, char* unit, int ucap, double* defNorm);
int    nova_vst3_param_step(NovaVst3* h, int idx);  /* 0=mando; >0=selector con (step+1) opciones */
double nova_vst3_param_get(NovaVst3* h, int idx);
void   nova_vst3_param_set(NovaVst3* h, int idx, double norm);   /* norm 0..1 */
int    nova_vst3_param_text(NovaVst3* h, int idx, double norm, char* out, int cap); /* valor formateado */

#ifdef __cplusplus
}
#endif
#endif
