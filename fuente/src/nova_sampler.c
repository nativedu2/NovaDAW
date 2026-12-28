/* NovaDAW3 - motor de MUESTREO (sampler) para instrumentos de bajo realistas.
   Carga un banco de muestras WAV (una por nota raiz, nombradas bass_<midi>.wav),
   y al tocar una nota elige la muestra mas cercana y la reproduce resampleada al
   tono pedido (interpolacion lineal) con una envolvente de amplitud.
   Muestras: Growlybass de dsmolken / Karoryfer (licencia CC0 1.0). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define SMP_MAX 64
typedef struct { int midi; float* pcm; int frames; } Smp;
static Smp g_smp[SMP_MAX];
static int g_nsmp=0;
static int g_loaded=0;

/* nova_load_wav vive en el motor; lo declaramos para reutilizarlo */
extern float* nova_load_wav(const char* path,int* fr,int* ch,int* rate);

static double midi_freq(int m){ return 440.0*pow(2.0,(m-69)/12.0); }

/* Carga bass_<midi>.wav para un rango amplio de notas desde 'dir'. */
int nova_sampler_load(const char* dir){
    g_nsmp=0; g_loaded=0;
    if(!dir) return 0;
    for(int m=20; m<=72 && g_nsmp<SMP_MAX; m++){
        char path[1024];
        snprintf(path,sizeof(path),"%s/bass_%d.wav",dir,m);
        int fr=0,ch=0,rate=0;
        float* d=nova_load_wav(path,&fr,&ch,&rate);
        if(!d||fr<=0){ if(d)free(d); continue; }
        /* a mono si viene estereo */
        float* mono=(float*)malloc(sizeof(float)*fr);
        for(int i=0;i<fr;i++){ if(ch>=2) mono[i]=0.5f*(d[i*ch]+d[i*ch+1]); else mono[i]=d[i*ch]; }
        free(d);
        /* si el WAV no estuviera a 48k se podria reajustar; aqui ya vienen a 48k */
        g_smp[g_nsmp].midi=m; g_smp[g_nsmp].pcm=mono; g_smp[g_nsmp].frames=fr; g_nsmp++;
    }
    g_loaded = (g_nsmp>0);
    return g_nsmp;
}
int nova_sampler_ready(void){ return g_loaded; }
int nova_sampler_count(void){ return g_nsmp; }

/* Elige la muestra cuya nota raiz esté más cerca (en semitonos) del MIDI pedido. */
static int nearest(int midi){
    int best=-1, bd=1e9;
    for(int i=0;i<g_nsmp;i++){ int d=abs(g_smp[i].midi-midi); if(d<bd){bd=d;best=i;} }
    return best;
}

/* Renderiza una nota (freq Hz) resampleando la muestra raiz. Escribe 'frames' al buffer.
   amp: amplitud; envRel: segundos de release al final de la nota. */
void nova_sampler_render(double freq, int frames, int sr, float amp, float* out){
    if(!g_loaded||frames<=0||!out) return;
    int midi = (int)lround(69.0 + 12.0*log2(freq/440.0));
    int si = nearest(midi); if(si<0) return;
    const Smp* s=&g_smp[si];
    double ratio = freq / midi_freq(s->midi);     /* paso de lectura (pitch shift) */
    /* envolvente: ataque corto (2ms) + release (120ms) al final */
    int aS=(int)(0.002*sr), rS=(int)(0.12*sr);
    int relStart=frames-rS; if(relStart<0)relStart=0;
    double pos=0;
    for(int n=0;n<frames;n++){
        double fidx=pos; long i0=(long)fidx; double fr=fidx-i0;
        double x=0;
        if(i0+1 < s->frames) x = s->pcm[i0]*(1-fr) + s->pcm[i0+1]*fr;
        else if(i0 < s->frames) x = s->pcm[i0];
        /* envolvente de amplitud */
        float env=1.0f;
        if(n<aS) env = aS? (float)n/aS : 1.0f;
        else if(n>=relStart) env = rS? (float)(frames-n)/rS : 0.0f;
        if(env<0)env=0;
        out[n] = (float)(x*env*amp);
        pos += ratio;
        if(pos >= s->frames-1) { /* se acabó la muestra: silencio el resto */ }
    }
}

void nova_sampler_free(void){
    for(int i=0;i<g_nsmp;i++){ free(g_smp[i].pcm); g_smp[i].pcm=0; }
    g_nsmp=0; g_loaded=0;
}
