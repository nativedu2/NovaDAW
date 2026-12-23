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
int nova_vst3_probe(const char* path, char* nameOut, int cap);

#ifdef __cplusplus
}
#endif
#endif
