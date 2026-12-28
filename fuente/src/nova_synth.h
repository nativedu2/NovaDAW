/* NovaDAW3 — motor de sintesis (instrumentos del navegador) en C */
#ifndef NOVA_SYNTH_H
#define NOVA_SYNTH_H
#ifdef __cplusplus
extern "C" {
#endif

/* tipos de oscilador */
enum { OSC_SINE=0, OSC_SAW, OSC_SQUARE, OSC_TRI, OSC_NOISE };

/* definicion de un preset de instrumento */
typedef struct {
    const char *name;
    int   osc;          /* forma de onda base */
    int   unison;       /* nº de voces detune (1..9) */
    float detune;       /* cents de separacion */
    int   fm;           /* 1 = usa FM */
    float fmRatio;      /* relacion modulador/portadora */
    float fmDepth;      /* profundidad FM */
    float cutoff;       /* 0..1 corte del filtro paso-bajo */
    float reso;         /* 0..1 resonancia */
    float envToCutoff;  /* cuanto abre el filtro la envolvente */
    float a,d,s,r;      /* ADSR en segundos (s = nivel 0..1) */
    float drive;        /* saturacion 0..n */
    float gain;         /* nivel del preset */
    float pick;         /* 0..1: pegada de pua (click de ataque, para bajos/guitarras electricas) */
} SynthPreset;

/* nº de presets disponibles y acceso por indice o nombre */
int                 nova_synth_count(void);
const SynthPreset*  nova_synth_get(int i);
const SynthPreset*  nova_synth_find(const char *name);

/* renderiza una nota (mono) del preset a `out` (frames muestras).
   freq en Hz, sr sample rate, amp 0..1. Aplica ADSR sobre toda la nota. */
void nova_synth_render(const SynthPreset *p, double freq, int frames, int sr, float amp, float *out);

/* --- Baterias (sintesis de percusion) --- */
enum { DR_KICK=0, DR_SNARE, DR_HHC, DR_HHO, DR_CLAP, DR_TOM };
int         nova_drum_count(void);
const char* nova_drum_name(int kind);
int         nova_drum_find(const char *name);   /* -1 si no existe */
/* renderiza un golpe de bateria mono a `out` (frames). */
void        nova_synth_drum(int kind, int frames, int sr, float amp, float *out);

#ifdef __cplusplus
}
#endif
#endif
