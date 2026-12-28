/* NovaDAW3 — entrada MIDI en tiempo real.
   Windows: abre la entrada MIDI por defecto (winmm) y guarda los eventos en un
   buffer en anillo. No-Windows: stub (0 dispositivos) para compilar/verificar en Linux. */
#ifndef NOVA_MIDI_H
#define NOVA_MIDI_H
#ifdef __cplusplus
extern "C" {
#endif

typedef struct { unsigned char status, data1, data2, _pad; double tMs; } NovaMidiEvt;

/* Abre la entrada MIDI por defecto y arranca la captura. Devuelve 1 si hay dispositivo, 0 si no. */
int    nova_midi_open(void);
void   nova_midi_close(void);
int    nova_midi_is_open(void);
int    nova_midi_num_devices(void);
/* Nombre del dispositivo de entrada por defecto (o cadena vacía). */
const char* nova_midi_device_name(void);

/* Reloj en milisegundos del subsistema MIDI (mismo origen que los tMs de los eventos). */
double nova_midi_now_ms(void);

/* SINCRONÍA DE TEMPO (MIDI Clock entrante): BPM estimado del maestro externo (0 si no llega
   reloj) y estado de transporte (1 = el maestro está en marcha). Como "Link" pero por MIDI. */
double nova_midi_clock_bpm(void);
int    nova_midi_clock_transport(void);

/* Copia hasta max eventos con tMs >= sinceMs, en orden cronológico. Devuelve cuántos copió. */
int    nova_midi_snapshot(NovaMidiEvt* out, int max, double sinceMs);

/* tMs del evento más antiguo y más reciente que hay en el buffer; 1 si hay eventos, 0 si vacío. */
int    nova_midi_span(double* firstMs, double* lastMs);

/* Número de eventos recibidos desde que se abrió (para saber si "ha entrado algo"). */
long   nova_midi_count(void);

/* Consume SOLO los eventos nuevos desde la última llamada (cursor interno). Para tocar en vivo
   desde el hilo de audio. Devuelve cuántos copió en 'out' (máximo 'max'). */
int    nova_midi_poll(NovaMidiEvt* out, int max);

/* --- SALIDA MIDI (para enviar MIDI clock de sincronización) --- */
int    nova_midiout_open(void);       /* abre la salida MIDI por defecto; 1 ok */
void   nova_midiout_close(void);
int    nova_midiout_is_open(void);
const char* nova_midiout_name(void);
void   nova_midiout_short(unsigned long msg);   /* mensaje corto (status|d1<<8|d2<<16) */
void   nova_midiout_clock(void);      /* 0xF8 timing clock */
void   nova_midiout_start(void);      /* 0xFA start */
void   nova_midiout_stop(void);       /* 0xFC stop */

#ifdef __cplusplus
}
#endif
#endif
