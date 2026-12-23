/* NovaDAW3 - host CLAP minimo: carga un .clap, instancia el primer plugin,
   lo activa y procesa audio estereo a traves de el. API en C. */
#ifndef NOVA_CLAP_H
#define NOVA_CLAP_H
#ifdef __cplusplus
extern "C" {
#endif

typedef struct NovaClap NovaClap;

/* Carga el primer plugin del archivo .clap y lo activa. NULL si falla. */
NovaClap* nova_clap_open(const char* path, double sampleRate, int maxBlock);

/* Procesa un bloque estereo (n frames, n<=maxBlock). in->out. Si el plugin
   no esta, copia la entrada a la salida (passthrough). */
void nova_clap_process(NovaClap* h, const float* inL, const float* inR,
                       float* outL, float* outR, int n);

const char* nova_clap_name(NovaClap* h);
void nova_clap_close(NovaClap* h);

/* Solo lee el nombre del primer plugin (para el escaneo). 1 si ok. */
int nova_clap_probe(const char* path, char* nameOut, int cap);

#ifdef __cplusplus
}
#endif
#endif
