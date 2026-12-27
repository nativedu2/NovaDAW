/* NovaDAW3 - framework de plugins VST3 originales.
   Cada plugin define UN NovaPlugDef (metadatos + DSP) y enlaza con
   nova_vst3plug.cpp, que implementa todo el andamiaje COM de VST3. */
#ifndef NOVA_VST3PLUG_H
#define NOVA_VST3PLUG_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char* name;   /* nombre corto del parametro */
    const char* unit;   /* unidad mostrada ("dB", "Hz", "%", "ms", "") */
    double min, max, def;
    int    logScale;    /* 1 = mapeo normalizado->plano logaritmico (frecuencias) */
    const char* const* labels; /* NULL = numerico; si no, lista de (max-min+1) nombres (selector/preset) */
} NovaParamDef;

/* DSP por instancia: puntero opaco propio de cada plugin. */
typedef struct {
    const char*  name;      /* nombre del plugin (y del .vst3) */
    const char*  vendor;
    const char*  category;  /* "Fx", "Fx|EQ", "Fx|Dynamics", "Fx|Reverb", "Fx|Delay", "Fx|Distortion" */
    unsigned char cid[16];  /* ClassID unico (16 bytes) */
    int          nparams;
    const NovaParamDef* params;

    void* (*create)(void);
    void  (*destroy)(void*);
    void  (*prepare)(void*, double sampleRate, int maxBlock);
    void  (*reset)(void*);
    /* p[] = valores PLANOS (ya convertidos de normalizado) de longitud nparams */
    void  (*process)(void*, const float* inL, const float* inR,
                     float* outL, float* outR, int n, const double* p);
    /* OPCIONAL (puede ser NULL): tras process, el plugin publica valores de SOLO
       LECTURA (p.ej. un analizador escribe el resultado detectado) en pnorm[],
       que la interfaz lee en vivo con nova_vst3_param_get. Longitud = nparams.
       Los plugins antiguos lo dejan a 0 (NULL) por inicialización agregada. */
    void  (*poll)(void* state, double* pnorm, int nparams);
} NovaPlugDef;

/* Cada plugin implementa esta funcion. */
const NovaPlugDef* nova_plug_def(void);

#ifdef __cplusplus
}
#endif
#endif
