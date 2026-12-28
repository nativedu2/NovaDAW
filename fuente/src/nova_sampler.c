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

/* ================= VOCES EN VIVO (tocar con teclado MIDI) ================= */
typedef struct {
    int active, pitch; const Smp* s; double pos, ratio; float amp;
    int releasing; float relGain, atk;
} SLV;
#define NSLV 24
static SLV g_slv[NSLV];
static char g_slv_bank[32]="growly";
static float g_slv_bend=1.0f;   /* MPE: multiplicador de frecuencia por pitch-bend */
void nova_sampler_live_set_bend(float mul){ g_slv_bend = (mul>0.01f&&mul<100.0f)? mul : 1.0f; }

void nova_sampler_live_set_bank(const char* bank){
    if(bank&&*bank){ strncpy(g_slv_bank,bank,sizeof(g_slv_bank)-1); g_slv_bank[sizeof(g_slv_bank)-1]=0; }
}
const char* nova_sampler_live_bank(void){ return g_slv_bank; }

void nova_sampler_live_on(int pitch, int vel){
    if(!g_loaded) return;
    Bank* b=find_bank(g_slv_bank); if(!b||b->n<=0) return;
    int v = vel<51?0:(vel<96?1:2);
    int rr=(b->rrcount++ %2)+1;
    Smp* s=pick(b, pitch, v, rr); if(!s) return;
    int idx=-1;
    for(int i=0;i<NSLV;i++){ if(g_slv[i].active && g_slv[i].pitch==pitch){ idx=i; break; } }
    if(idx<0) for(int i=0;i<NSLV;i++){ if(!g_slv[i].active){ idx=i; break; } }
    if(idx<0){ idx=0; for(int i=1;i<NSLV;i++) if(g_slv[i].pos>g_slv[idx].pos) idx=i; }
    SLV* L=&g_slv[idx];
    L->active=1; L->pitch=pitch; L->s=s; L->pos=0;
    L->ratio=midi_freq(pitch)/midi_freq(s->midi);
    L->amp=0.25f+0.75f*(vel/127.0f);
    L->releasing=0; L->relGain=1.0f; L->atk=0.0f;
}
void nova_sampler_live_off(int pitch){
    for(int i=0;i<NSLV;i++) if(g_slv[i].active && g_slv[i].pitch==pitch && !g_slv[i].releasing) g_slv[i].releasing=1;
}
void nova_sampler_live_all_off(void){ for(int i=0;i<NSLV;i++) g_slv[i].active=0; }
int  nova_sampler_live_active(void){ int c=0; for(int i=0;i<NSLV;i++) if(g_slv[i].active)c++; return c; }

/* Mezcla las voces vivas en 'outLR' (estéreo intercalado) de 'frames'. */
void nova_sampler_live_render(int frames, int sr, float* outLR){
    if(!g_loaded||!outLR||frames<=0) return;
    float relCoef = 1.0f - 6.0f/(float)sr;    /* release ~0.16 s */
    float atkStep = 1.0f/(0.004f*sr);         /* ataque ~4 ms (anti-clic) */
    for(int i=0;i<NSLV;i++){
        SLV* L=&g_slv[i]; if(!L->active) continue;
        const Smp* s=L->s; if(!s){ L->active=0; continue; }
        for(int n=0;n<frames;n++){
            long i0=(long)L->pos; double fr=L->pos-i0; double x=0;
            if(i0+1 < s->frames) x=s->pcm[i0]*(1-fr)+s->pcm[i0+1]*fr;
            else if(i0 < s->frames) x=s->pcm[i0];
            else { L->active=0; break; }
            if(L->atk<1.0f){ L->atk+=atkStep; if(L->atk>1.0f)L->atk=1.0f; }
            if(L->releasing){ L->relGain*=relCoef; if(L->relGain<0.0008f){ L->active=0; break; } }
            float smp=(float)(x*L->amp*L->atk*L->relGain*1.1f);
            outLR[n*2]+=smp; outLR[n*2+1]+=smp;
            L->pos += L->ratio*g_slv_bend;   // MPE pitch-bend
        }
    }
}

void nova_sampler_free(void){
    for(int i=0;i<g_nbank;i++) for(int k=0;k<g_bank[i].n;k++) free(g_bank[i].smp[k].pcm);
    g_nbank=0; g_loaded=0;
}
