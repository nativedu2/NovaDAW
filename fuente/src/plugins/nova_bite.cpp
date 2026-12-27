/* NovaBite - bitcrusher / decimador (inspirado en Bite de NI).
   Reduce la resolución de bits y la frecuencia de muestreo, con 'jitter'
   para un carácter más sucio. Filtro de salida para domar el aliasing. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <math.h>
#include <stdlib.h>
enum { P_BITS, P_DOWN, P_JIT, P_TONE, P_MIX, P_N };
struct Bt { double sr=48000; double holdL,holdR; double phase; Biquad lpL,lpR; unsigned rng; };
static void* cr(){ Bt* b=new Bt(); b->holdL=b->holdR=0; b->phase=0; b->rng=22222; return b; }
static void de(void* p){ delete (Bt*)p; }
static void pr(void* p,double sr,int){ Bt* b=(Bt*)p; b->sr=sr>0?sr:48000; b->phase=0; }
static void rs(void* p){ Bt* b=(Bt*)p; b->holdL=b->holdR=0; b->phase=0; }
static inline float frand(unsigned& s){ s=s*1664525u+1013904223u; return (s>>8)*(1.0f/16777216.0f); }
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Bt* b=(Bt*)vp; double sr=b->sr;
    double bits=1.0+p[P_BITS]*0.01*15.0;                  // 1..16 bits
    double down=p[P_DOWN]*0.01, jit=p[P_JIT]*0.01, mix=p[P_MIX]*0.01;
    double step=pow(2.0,bits); double factor=1.0+down*49.0;   // 1x..50x submuestreo
    b->lpL.setLowpass(sr,p[P_TONE]); b->lpR.setLowpass(sr,p[P_TONE]);
    for(int i=0;i<n;i++){
        b->phase+=1.0;
        double thr=factor*(1.0+ (frand(b->rng)-0.5)*jit*0.8 );
        if(b->phase>=thr){ b->phase-=thr;
            b->holdL=floor(iL[i]*step+0.5)/step;           // cuantiza bits
            b->holdR=floor(iR[i]*step+0.5)/step; }
        double yl=b->lpL.process(b->holdL), yr=b->lpR.process(b->holdR);
        oL[i]=(float)(iL[i]*(1-mix)+yl*mix); oR[i]=(float)(iR[i]*(1-mix)+yr*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Bits","%",0,100,70,0,0},
    {"Submuestreo","%",0,100,30,0,0},
    {"Jitter","%",0,100,0,0,0},
    {"Tono","Hz",500,18000,12000,1,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaBite","NovaDAW","Fx|Distortion",
    {'N','v','B','i','t','e','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x25},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
