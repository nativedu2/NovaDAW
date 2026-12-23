/* NovaDAW3 - warp (time-stretch) con Rubber Band. Estira audio en el tiempo
   SIN cambiar el tono. API en C. */
#ifndef NOVA_WARP_H
#define NOVA_WARP_H
#ifdef __cplusplus
extern "C" {
#endif
/* Estira `in` (interleaved, `channels` canales, `frames` por canal) por
   `timeRatio` = duracion_salida / duracion_entrada (ej. 2.0 = el doble de largo,
   mas lento; 0.5 = la mitad, mas rapido). Devuelve buffer malloc() interleaved;
   el llamador hace free(). *outFrames = frames resultantes por canal.
   Opcional: pitchScale (1.0 = sin cambio de tono). NULL si falla. */
float* nova_warp_stretch(const float* in, int frames, int channels, int sr,
                         double timeRatio, double pitchScale, int* outFrames);
/* Igual, pero con MODO de warp (como Ableton):
   0=Beats 1=Tones 2=Texture 3=Re-Pitch 4=Complex 5=Complex Pro.
   Cada modo ajusta el algoritmo de Rubber Band. Re-Pitch cambia el tono con el tempo. */
float* nova_warp_stretch_mode(const float* in, int frames, int channels, int sr,
                              double timeRatio, double pitchScale, int mode, int* outFrames);
#ifdef __cplusplus
}
#endif
#endif
