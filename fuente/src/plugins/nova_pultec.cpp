/* NovaPultec - EQ pasivo estilo Pultec EQP-1A.
   El truco clasico: realzar y atenuar los graves a la MISMA frecuencia crea esa
   curva redonda. Agudos con realce de pico (ancho ajustable) + corte en shelf. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <math.h>

enum { P_LB, P_LA, P_LF, P_HB, P_HF, P_HW, P_HA, P_HAF, P_OUT, P_N };
enum { LF_NUM=4, HF_NUM=7, HAF_NUM=3 };
static const char* const LFS[]={"20 Hz","30 Hz","60 Hz","100 Hz"};
static const double LFV[]={20,30,60,100};
static const char* const HFS[]={"3 kHz","4 kHz","5 kHz","8 kHz","10 kHz","12 kHz","16 kHz"};
static const double HFV[]={3000,4000,5000,8000,10000,12000,16000};
static const char* const HAFS[]={"5 kHz","10 kHz","20 kHz"};
static const double HAFV[]={5000,10000,20000};

struct Pul { double sr=48000; Biquad lShelf, lCut, hPeak, hCut; };
static void* cr(){ return new Pul(); }
static void de(void* p){ delete (Pul*)p; }
static void pr(void* p,double sr,int){ ((Pul*)p)->sr=sr>0?sr:48000; }
static void rs(void* p){ Pul* s=(Pul*)p; s->lShelf.z1=s->lShelf.z2=0; s->lCut.z1=s->lCut.z2=0; s->hPeak.z1=s->hPeak.z2=0; s->hCut.z1=s->hCut.z2=0; }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Pul* s=(Pul*)vp; double sr=s->sr;
    int lf=(int)(p[P_LF]+0.5); if(lf<0)lf=0; if(lf>=LF_NUM)lf=LF_NUM-1;
    int hf=(int)(p[P_HF]+0.5); if(hf<0)hf=0; if(hf>=HF_NUM)hf=HF_NUM-1;
    int ha=(int)(p[P_HAF]+0.5); if(ha<0)ha=0; if(ha>=HAF_NUM)ha=HAF_NUM-1;
    s->lShelf.setLowShelf(sr,LFV[lf], p[P_LB]);                 // realce de graves
    s->lCut.setLowShelf  (sr,LFV[lf]*1.6, -p[P_LA]);           // atenuacion ligeramente por encima (el "dip")
    double Q=0.6+p[P_HW]*0.01*3.4;                              // ancho de banda del pico de agudos
    s->hPeak.setPeaking(sr,HFV[hf],Q, p[P_HB]);
    s->hCut.setHighShelf(sr,HAFV[ha], -p[P_HA]);
    double outg=nova_db2lin(p[P_OUT]);
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i];
        l=s->lShelf.process(l); l=s->lCut.process(l); l=s->hPeak.process(l); l=s->hCut.process(l); l*=outg;
        r=s->lShelf.process(r); r=s->lCut.process(r); r=s->hPeak.process(r); r=s->hCut.process(r); r*=outg;
        oL[i]=(float)l; oR[i]=(float)r;
    }
}
static const NovaParamDef g_params[P_N]={
    {"Graves Realce","dB",0,14,4,0,0},
    {"Graves Corte","dB",0,14,2,0,0},
    {"Frec Graves","",0,LF_NUM-1,2,0,LFS},
    {"Agudos Realce","dB",0,16,5,0,0},
    {"Frec Agudos","",0,HF_NUM-1,2,0,HFS},
    {"Ancho Agudos","%",0,100,40,0,0},
    {"Agudos Corte","dB",0,16,0,0,0},
    {"Frec Corte","",0,HAF_NUM-1,1,0,HAFS},
    {"Salida","dB",-12,12,0,0,0},
};
static const NovaPlugDef g_def={
    "NovaPultec","NovaDAW","Fx|EQ",
    {'N','v','P','u','l','t','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x1A},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
