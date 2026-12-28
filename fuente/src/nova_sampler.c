/* NovaDAW3 - motor de MUESTREO (sampler) para bajos realistas.
   Bancos multi-muestra con CAPAS DE VELOCIDAD y ROUND-ROBINS.
   Ficheros: <banco>_<midi>_v<0..2>_rr<1..2>.wav (una por nota raiz/velocidad/toma).
   Al tocar: elige la nota raiz mas cercana, la capa de velocidad segun la fuerza,
   rota el round-robin, y reproduce resampleada al tono pedido con envolvente.
   Muestras: Growlybass y Swagbass de dsmolken / Karoryfer Samples (licencia CC0 1.0). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAXSMP 400
#define MAXBANK 4
typedef struct { int midi, vel, rr; float* pcm; int frames; } Smp;
typedef struct { char name[32]; Smp smp[MAXSMP]; int n; int rrcount; } Bank;
static Bank g_bank[MAXBANK];
static int g_nbank=0;
static int g_loaded=0;

extern float* nova_load_wav(const char* path,int* fr,int* ch,int* rate);
static double midi_freq(int m){ return 440.0*pow(2.0,(m-69)/12.0); }

static Bank* find_bank(const char* nm){
    for(int i=0;i<g_nbank;i++) if(!strcmp(g_bank[i].name,nm)) return &g_bank[i];
    return 0;
}
static Bank* get_bank(const char* nm){
    Bank* b=find_bank(nm); if(b) return b;
    if(g_nbank>=MAXBANK) return 0;
    b=&g_bank[g_nbank++]; memset(b,0,sizeof(*b));
    strncpy(b->name,nm,sizeof(b->name)-1); return b;
}

/* Carga todos los <banco>_<midi>_v<vel>_rr<rr>.wav de 'dir' para los bancos dados. */
int nova_sampler_load(const char* dir){
    for(int i=0;i<g_nbank;i++) for(int k=0;k<g_bank[i].n;k++) free(g_bank[i].smp[k].pcm);
    g_nbank=0; g_loaded=0;
    if(!dir) return 0;
    static const char* banks[]={"growly","swag"};
    int total=0;
    for(int bi=0; bi<2; bi++){
        Bank* b=get_bank(banks[bi]); if(!b) continue;
        for(int m=16;m<=76;m++) for(int v=0;v<3;v++) for(int rr=1;rr<=4;rr++){
            if(b->n>=MAXSMP) break;
            char path[1024];
            snprintf(path,sizeof(path),"%s/%s_%d_v%d_rr%d.wav",dir,banks[bi],m,v,rr);
            int fr=0,ch=0,rate=0;
            float* d=nova_load_wav(path,&fr,&ch,&rate);
            if(!d||fr<=0){ if(d)free(d); continue; }
            float* mono=(float*)malloc(sizeof(float)*fr);
            for(int i=0;i<fr;i++){ if(ch>=2) mono[i]=0.5f*(d[i*ch]+d[i*ch+1]); else mono[i]=d[i*ch]; }
            free(d);
            Smp* s=&b->smp[b->n++]; s->midi=m; s->vel=v; s->rr=rr; s->pcm=mono; s->frames=fr; total++;
        }
    }
    /* quitar bancos vacios */
    int w=0; for(int i=0;i<g_nbank;i++){ if(g_bank[i].n>0){ if(w!=i) g_bank[w]=g_bank[i]; w++; } }
    g_nbank=w;
    g_loaded=(total>0);
    return total;
}
int nova_sampler_ready(void){ return g_loaded; }
int nova_sampler_has(const char* bank){ return find_bank(bank)!=0; }

/* Elige la muestra: nota raiz mas cercana, capa de velocidad mas cercana a 'vel', round-robin 'rr'. */
static Smp* pick(Bank* b, int midi, int vel, int rr){
    /* nota raiz mas cercana presente */
    int bestMidi=-1, bd=1e9;
    for(int i=0;i<b->n;i++){ int d=abs(b->smp[i].midi-midi); if(d<bd){bd=d;bestMidi=b->smp[i].midi;} }
    if(bestMidi<0) return 0;
    /* entre las de esa nota, la capa de velocidad mas cercana y el rr pedido (o el mas cercano) */
    Smp* best=0; int bbv=1e9, bbr=1e9;
    for(int i=0;i<b->n;i++){ Smp* s=&b->smp[i]; if(s->midi!=bestMidi) continue;
        int dv=abs(s->vel-vel), dr=abs(s->rr-rr);
        if(dv<bbv || (dv==bbv && dr<bbr)){ bbv=dv; bbr=dr; best=s; }
    }
    return best;
}

/* Render por BANCO. amp (0..1) tambien elige la capa de velocidad. */
void nova_sampler_render_bank(const char* bank, double freq, int frames, int sr, float amp, float* out){
    if(!g_loaded||frames<=0||!out) return;
    Bank* b=find_bank(bank); if(!b||b->n<=0) return;
    int midi=(int)lround(69.0+12.0*log2(freq/440.0));
    int vel = amp<0.40f?0 : (amp<0.75f?1:2);
    int rr = (b->rrcount++ % 2) + 1;
    Smp* s=pick(b,midi,vel,rr); if(!s) return;
    double ratio = freq / midi_freq(s->midi);
    int aS=(int)(0.002*sr), rS=(int)(0.12*sr);
    int relStart=frames-rS; if(relStart<0)relStart=0;
    double pos=0;
    for(int n=0;n<frames;n++){
        long i0=(long)pos; double fr=pos-i0; double x=0;
        if(i0+1<s->frames) x=s->pcm[i0]*(1-fr)+s->pcm[i0+1]*fr;
        else if(i0<s->frames) x=s->pcm[i0];
        float env=1.0f;
        if(n<aS) env=aS?(float)n/aS:1.0f;
        else if(n>=relStart) env=rS?(float)(frames-n)/rS:0.0f;
        if(env<0)env=0;
        out[n]=(float)(x*env*amp*1.1);
        pos+=ratio;
    }
}
/* Compatibilidad: render del banco por defecto (growly). */
void nova_sampler_render(double freq,int frames,int sr,float amp,float* out){
    nova_sampler_render_bank("growly",freq,frames,sr,amp,out);
}

void nova_sampler_free(void){
    for(int i=0;i<g_nbank;i++) for(int k=0;k<g_bank[i].n;k++) free(g_bank[i].smp[k].pcm);
    g_nbank=0; g_loaded=0;
}
