/* NovaDrive - saturación original de NovaDAW (drive tanh con tono y mezcla paralela). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <stdlib.h>

struct Drive {
    double sr=48000;
    Biquad toneL,toneR; double cTone=-1;
};
enum { P_DRIVE,P_TONE,P_MIX,P_OUT,P_N };

static void* s_create(){ return new Drive(); }
static void  s_destroy(void* p){ delete (Drive*)p; }
static void  s_prepare(void* p,double sr,int){ ((Drive*)p)->sr=sr>0?sr:48000; }
static void  s_reset(void* p){ Drive* d=(Drive*)p; d->toneL.reset(); d->toneR.reset(); }

static void s_process(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* pr){
    nova_denormals_off();
    Drive* d=(Drive*)vp;
    double drv=nova_db2lin(pr[P_DRIVE]);          /* ganancia de entrada */
    double comp=1.0/tanh(drv>1?drv:1.0001);       /* normaliza el nivel de salida */
    double mix=pr[P_MIX]*0.01; if(mix<0)mix=0; if(mix>1)mix=1;
    double out=nova_db2lin(pr[P_OUT]);
    if(pr[P_TONE]!=d->cTone){ d->toneL.setLowpass(d->sr,pr[P_TONE]); d->toneR=d->toneL; d->toneR.reset(); d->cTone=pr[P_TONE]; }
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i];
        double wl=tanh(l*drv)*comp;
        double wr=tanh(r*drv)*comp;
        wl=d->toneL.process(wl);
        wr=d->toneR.process(wr);
        oL[i]=(float)((l*(1-mix)+wl*mix)*out);
        oR[i]=(float)((r*(1-mix)+wr*mix)*out);
    }
}

static const NovaParamDef g_params[P_N]={
    {"Drive","dB",0,48,12,0},
    {"Tono","Hz",500,18000,12000,1},
    {"Mezcla","%",0,100,100,0},
    {"Salida","dB",-24,12,0,0},
};
static const NovaPlugDef g_def={
    "NovaDrive","NovaDAW","Fx|Distortion",
    {'N','v','D','r','v','0','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x05},
    P_N, g_params,
    s_create,s_destroy,s_prepare,s_reset,s_process
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
