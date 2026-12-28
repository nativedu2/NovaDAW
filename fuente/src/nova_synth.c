/* NovaDAW3 — motor de sintesis (implementacion) */
#include "nova_synth.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Tabla de presets (instrumentos del navegador).
   {name, osc, unison, detune, fm, fmRatio, fmDepth, cutoff, reso, envCut, a,d,s,r, drive, gain} */
static const SynthPreset PRES[] = {
 /* Bajos */
 {"Bajo sub redondo", OSC_SINE,1,0, 0,0,0,   1.00f,0.0f,0.0f,  0.005f,0.10f,0.90f,0.10f, 0.0f,0.95f},
 {"Bajo \xC3\xA1""cido",OSC_SAW,1,0, 0,0,0,   0.35f,0.85f,0.6f, 0.002f,0.16f,0.30f,0.10f, 0.35f,0.85f},
 {"Bajo de pulso",   OSC_SQUARE,1,0,0,0,0,    0.60f,0.25f,0.2f, 0.005f,0.10f,0.80f,0.10f, 0.0f,0.85f},
 {"Bajo saturado",   OSC_SAW,2,8,  0,0,0,     0.50f,0.30f,0.2f, 0.005f,0.10f,0.80f,0.10f, 0.6f,0.80f},
 {"Reese",           OSC_SAW,3,22, 0,0,0,     0.45f,0.40f,0.1f, 0.005f,0.20f,0.80f,0.15f, 0.2f,0.78f},
 {"Bajo FM",         OSC_SINE,1,0, 1,1.0f,1.5f,1.00f,0.0f,0.0f, 0.005f,0.15f,0.70f,0.12f, 0.0f,0.9f},
 /* --- Bajos electricos ORIGINALES (estilo brillante con pegada de pua) --- */
 {"Bajo el\xC3\xA9""ctrico p\xC3\xBAa",  OSC_SAW,2,6,  0,0,0,  0.44f,0.18f,0.55f, 0.002f,0.28f,0.52f,0.14f, 0.32f,0.86f, 0.55f},
 {"Bajo el\xC3\xA9""ctrico dedos",OSC_SAW,2,5,  0,0,0,  0.36f,0.15f,0.45f, 0.006f,0.32f,0.58f,0.16f, 0.22f,0.88f, 0.18f},
 {"Bajo el\xC3\xA9""ctrico pisado",OSC_SAW,2,6, 0,0,0,  0.40f,0.20f,0.60f, 0.002f,0.10f,0.20f,0.08f, 0.35f,0.86f, 0.60f},
 {"Bajo el\xC3\xA9""ctrico brillante",OSC_SAW,2,8,0,0,0,0.55f,0.22f,0.65f, 0.002f,0.26f,0.50f,0.14f, 0.40f,0.82f, 0.70f},
 /* Bajos MUESTREADOS reales (CC0): el motor usa el sampler, no estos valores */
 {"Bajo Growly (muestreado)",OSC_SAW,1,0, 0,0,0, 0.50f,0.1f,0.2f, 0.002f,0.20f,0.80f,0.12f, 0.0f,0.9f, 0.0f},
 {"Bajo Swag (muestreado)",  OSC_SAW,1,0, 0,0,0, 0.50f,0.1f,0.2f, 0.002f,0.20f,0.80f,0.12f, 0.0f,0.9f, 0.0f},
 /* Pads */
 {"Pad c\xC3\xA1lido",OSC_SAW,5,14, 0,0,0,    0.50f,0.20f,0.2f, 0.40f,0.50f,0.80f,0.60f, 0.0f,0.72f},
 {"Pad supersierra", OSC_SAW,7,25, 0,0,0,     0.70f,0.20f,0.1f, 0.30f,0.40f,0.85f,0.55f, 0.0f,0.62f},
 {"Pad de cristal",  OSC_SINE,1,0, 1,3.5f,2.0f,1.00f,0.0f,0.0f, 0.30f,0.50f,0.80f,0.60f, 0.0f,0.65f},
 {"Cuerdas anal\xC3\xB3gicas",OSC_SAW,5,12,0,0,0,0.60f,0.20f,0.3f,0.15f,0.30f,0.85f,0.45f,0.0f,0.68f},
 {"Pad oscuro",      OSC_SAW,5,16, 0,0,0,     0.30f,0.30f,0.2f, 0.50f,0.60f,0.80f,0.70f, 0.0f,0.72f},
 /* Leads */
 {"Lead de sierra",  OSC_SAW,1,0,  0,0,0,     0.80f,0.20f,0.3f, 0.005f,0.10f,0.80f,0.10f, 0.1f,0.82f},
 {"Lead cuadrado",   OSC_SQUARE,1,0,0,0,0,    0.75f,0.20f,0.2f, 0.005f,0.10f,0.80f,0.10f, 0.0f,0.82f},
 {"Lead supersierra",OSC_SAW,7,20, 0,0,0,     0.80f,0.20f,0.2f, 0.01f,0.10f,0.85f,0.15f, 0.0f,0.72f},
 {"Lead FM met\xC3\xA1lico",OSC_SINE,1,0,1,2.01f,3.0f,1.00f,0.0f,0.0f,0.005f,0.20f,0.60f,0.15f,0.2f,0.82f},
 /* Teclas */
 {"Piano el\xC3\xA9""ctrico cl\xC3\xA1sico",OSC_SINE,1,0,1,1.0f,1.2f,1.00f,0.0f,0.0f,0.002f,0.70f,0.18f,0.30f,0.0f,0.88f},
 {"Piano el\xC3\xA9""ctrico brillante",OSC_SINE,1,0,1,2.0f,2.5f,1.00f,0.0f,0.0f,0.002f,0.55f,0.15f,0.30f,0.0f,0.82f},
 {"Piano el\xC3\xA9""ctrico suave",OSC_SINE,1,0,1,1.0f,0.8f,0.80f,0.0f,0.0f,0.004f,0.75f,0.22f,0.32f,0.0f,0.82f},
 {"\xC3\x93rgano de jazz",OSC_SQUARE,1,0,0,0,0,0.60f,0.0f,0.0f, 0.010f,0.05f,1.00f,0.08f,0.0f,0.6f},
 {"\xC3\x93rgano gospel",OSC_SQUARE,1,0,0,0,0,0.72f,0.1f,0.0f,  0.010f,0.05f,1.00f,0.10f,0.1f,0.6f},
 {"\xC3\x93rgano suave",OSC_SINE,3,5, 0,0,0,  0.85f,0.0f,0.0f,  0.020f,0.10f,1.00f,0.12f,0.0f,0.62f},
 {"Campanas FM",     OSC_SINE,1,0, 1,3.5f,4.0f,1.00f,0.0f,0.0f, 0.001f,1.50f,0.00f,0.80f, 0.0f,0.72f},
 {"Marimba FM",      OSC_SINE,1,0, 1,4.0f,3.0f,1.00f,0.0f,0.0f, 0.001f,0.40f,0.00f,0.20f, 0.0f,0.82f},
 /* Pulsados */
 {"Pluck de sierra", OSC_SAW,1,0,  0,0,0,     0.70f,0.30f,0.5f, 0.001f,0.30f,0.00f,0.15f, 0.0f,0.82f},
 {"Pluck cuadrado",  OSC_SQUARE,1,0,0,0,0,    0.70f,0.20f,0.4f, 0.001f,0.30f,0.00f,0.15f, 0.0f,0.82f},
 {"Arpa FM",         OSC_SINE,1,0, 1,2.0f,2.0f,1.00f,0.0f,0.0f, 0.001f,0.50f,0.00f,0.30f, 0.0f,0.78f},
 {"Stab de supersierra",OSC_SAW,7,22,0,0,0,   0.80f,0.20f,0.3f, 0.005f,0.25f,0.20f,0.15f, 0.0f,0.72f},
};
#define NPRESET ((int)(sizeof(PRES)/sizeof(PRES[0])))

int nova_synth_count(void){ return NPRESET; }
const SynthPreset* nova_synth_get(int i){ return (i>=0&&i<NPRESET)?&PRES[i]:NULL; }
const SynthPreset* nova_synth_find(const char*name){
    if(!name) return NULL;
    for(int i=0;i<NPRESET;i++) if(!strcmp(PRES[i].name,name)) return &PRES[i];
    return NULL;
}

void nova_synth_render(const SynthPreset*p, double freq, int frames, int sr, float amp, float*out){
    if(!p||frames<=0) return;
    const double TAU=2.0*M_PI;
    int U=p->unison<1?1:(p->unison>9?9:p->unison);
    double ph[9]={0}, mph[9]={0}, inc[9], minc[9];
    for(int v=0;v<U;v++){
        double cents = (U>1)? (((double)v/(U-1))-0.5)*2.0*p->detune : 0.0;
        double f = freq*pow(2.0, cents/1200.0);
        inc[v]=TAU*f/sr; minc[v]=TAU*f*p->fmRatio/sr;
    }
    double low=0, band=0, pickHp=0;
    double fcBase = 20.0*pow(1000.0, p->cutoff);     /* 20Hz..20kHz log */
    int aS=(int)(p->a*sr), dS=(int)(p->d*sr), rS=(int)(p->r*sr);
    int relStart=frames-rS; if(relStart<0)relStart=0;
    float un=1.0f/sqrtf((float)U);
    for(int n=0;n<frames;n++){
        /* ADSR */
        float env;
        if(n<aS) env = aS? (float)n/aS : 1.0f;
        else if(n<aS+dS) env = 1.0f - (1.0f-p->s)*((float)(n-aS)/(dS?dS:1));
        else if(n<relStart) env = p->s;
        else env = p->s * (rS? (float)(frames-n)/rS : 0.0f);
        if(env<0)env=0;
        /* oscilador(es) */
        double s=0;
        for(int v=0;v<U;v++){
            double x;
            if(p->fm){
                x = sin(ph[v] + p->fmDepth*sin(mph[v]));
                mph[v]+=minc[v]; if(mph[v]>TAU)mph[v]-=TAU;
            } else {
                double t=ph[v]/TAU;
                switch(p->osc){
                    case OSC_SAW:    x=2.0*t-1.0; break;
                    case OSC_SQUARE: x=(t<0.5)?1.0:-1.0; break;
                    case OSC_TRI:    x=4.0*fabs(t-0.5)-1.0; break;
                    case OSC_NOISE:  x=(double)rand()/RAND_MAX*2.0-1.0; break;
                    default:         x=sin(ph[v]);
                }
            }
            ph[v]+=inc[v]; if(ph[v]>TAU)ph[v]-=TAU;
            s+=x;
        }
        s*=un;
        /* filtro paso-bajo SVF (si no esta totalmente abierto) */
        double y=s;
        if(p->cutoff<0.985f){
            double fc=fcBase*(1.0+p->envToCutoff*env*4.0);
            if(fc<20)fc=20; if(fc>sr*0.45)fc=sr*0.45;
            double f=2.0*sin(M_PI*fc/sr);
            double q=1.0-p->reso*0.9;
            low+=f*band;
            double high=s-low-q*band;
            band+=f*high;
            y=low;
        }
        /* pegada de pua: click de ataque (ruido filtrado muy corto) al inicio de la nota */
        if(p->pick>0.001f){
            double tms = 1000.0*n/sr;
            if(tms<12.0){
                double decay = exp(-tms/2.5);                 /* ~2.5ms */
                double nz = (double)rand()/RAND_MAX*2.0-1.0;
                double clk=nz-pickHp; pickHp=nz*0.5+pickHp*0.5;  /* paso-alto suave: brillo del click */
                y += clk*decay*p->pick*0.6;
            }
        }
        /* saturacion */
        if(p->drive>0.01f){ double g=1.0+p->drive*4.0; y=tanh(y*g)/tanh(g); }
        out[n]=(float)(y*env*amp*p->gain);
    }
}

/* ---------------------- Baterias ---------------------- */
static const char* DRUMS[] = { "Bombo","Caja","Charles","Charles abierto","Palmas","Tom" };
#define NDRUM ((int)(sizeof(DRUMS)/sizeof(DRUMS[0])))
int nova_drum_count(void){ return NDRUM; }
const char* nova_drum_name(int k){ return (k>=0&&k<NDRUM)?DRUMS[k]:"?"; }
int nova_drum_find(const char*name){ if(name) for(int i=0;i<NDRUM;i++) if(!strcmp(DRUMS[i],name)) return i; return -1; }

void nova_synth_drum(int kind,int frames,int sr,float amp,float*out){
    if(frames<=0) return;
    double ph=0, lp=0;
    for(int n=0;n<frames;n++){
        double t=(double)n/sr, y=0;
        double nz=(double)rand()/RAND_MAX*2.0-1.0;
        switch(kind){
            case DR_KICK: {
                double pe=exp(-t*32), f=48+(120-48)*pe;   /* caida de tono */
                ph+=2*M_PI*f/sr; y=sin(ph)*exp(-t*8);
            } break;
            case DR_SNARE: {
                double tone=sin(2*M_PI*185*t)*exp(-t*22);
                y=(0.45*tone+0.65*nz*exp(-t*18));
            } break;
            case DR_HHC: {
                lp+=0.5*(nz-lp); double hp=nz-lp;       /* paso-alto simple */
                y=hp*exp(-t*90);
            } break;
            case DR_HHO: {
                lp+=0.5*(nz-lp); double hp=nz-lp;
                y=hp*exp(-t*11);
            } break;
            case DR_CLAP: {
                /* varios micro-golpes y cola */
                double g=0; double rt=t*1000;           /* ms */
                if(rt<3||(rt>8&&rt<11)||(rt>16&&rt<19)) g=1; else g=exp(-t*30);
                lp+=0.5*(nz-lp); double hp=nz-lp;
                y=hp*g;
            } break;
            case DR_TOM: {
                double pe=exp(-t*10), f=90+(200-90)*pe;
                ph+=2*M_PI*f/sr; y=sin(ph)*exp(-t*9);
            } break;
        }
        if(y>1)y=1; if(y<-1)y=-1;
        out[n]=(float)(y*amp);
    }
}
