/* NovaDAW3 — efectos de audio (los plugins del rack) en C */
#ifndef NOVA_FX_H
#define NOVA_FX_H
#ifdef __cplusplus
extern "C" {
#endif

enum { FX_EQ=0, FX_TONO, FX_ESP, FX_GTR, FX_DUCK, FX_TUNE, FX_DELAY, FX_REVERB };

typedef struct { double b0,b1,b2,a1,a2,z1,z2; } Biquad;

typedef struct {
    int    type;
    int    bypass;
    int    chain;      /* cadena del RACK (0..3): efectos de la misma cadena en serie, cadenas distintas en paralelo */
    Biquad bq[2][4];   /* [canal][seccion] */
    int    nbq;
    double env[2];     /* seguidor de envolvente (dinamica) */
    float  drive, amount, width, makeup;
    /* afinador (FX_TUNE): buffer circular + desplazador granular */
    float  *tbuf; int tcap, twr; double tphase; double tratio;
    /* delay/reverb (FX_DELAY/FX_REVERB): lineas de retardo estereo */
    float  *dbuf; int dcap, dwr; int dsamp; float dfb, dmix;
} NovaFx;

/* inicializa un efecto con ajustes por defecto como en el rack */
void nova_fx_init(NovaFx *fx, int type, int sampleRate);
/* ajusta la intensidad general del efecto (0..1) */
void nova_fx_set_amount(NovaFx *fx, float a);
/* procesa un bloque estereo intercalado in-place */
void nova_fx_process(NovaFx *fx, float *buf, int frames, int sampleRate);
/* libera los buffers internos del efecto (delay/reverb/tuner) */
void nova_fx_free(NovaFx *fx);
const char* nova_fx_name(int type);

#ifdef __cplusplus
}
#endif
#endif
