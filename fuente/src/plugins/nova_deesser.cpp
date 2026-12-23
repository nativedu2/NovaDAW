/* NovaDeEsser - de-esser original de NovaDAW (compresión dinámica de la banda de sibilancia). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <stdlib.h>

struct DeEss {
    double sr=48000;
    Biquad hpL,hpR;      /* extrae la banda alta (sibilancia) */
    double env=0, gr=1;
    double cFreq=-1;
};
enum { P_FREQ,P_THRESH,P_RANGE,P_N };

static void* x_create(){ return new DeEss(); }
static void  x_destroy(void* p){ delete (DeEss*)p; }
static void  x_prepare(void* p,double sr,int){ ((DeEss*)p)->sr=sr>0?sr:48000; }
static void  x_reset(void* p){ DeEss* d=(DeEss*)p; d->hpL.reset();d->hpR.reset(); d->env=0; d->gr=1; }

static void x_process(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* pr){
    nova_denormals_off();
    DeEss* d=(DeEss*)vp; double sr=d->sr;
    double thr=nova_db2lin(pr[P_THRESH]);
    double range=pr[P_RANGE];            /* dB máx de reducción */
    if(pr[P_FREQ]!=d->cFreq){ d->hpL.setHighpass(sr,pr[P_FREQ]); d->hpR=d->hpL; d->hpR.reset(); d->cFreq=pr[P_FREQ]; }
    double aC=exp(-1.0/(0.0005*sr)), aR=exp(-1.0/(0.050*sr));
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i];
        /* banda alta (sibilancia) con el filtro paso-alto fijo */
        double hl=d->hpL.process(l), hr=d->hpR.process(r);
        double det=fmax(fabs(hl),fabs(hr));
        double a=(det>d->env)?aC:aR; d->env=a*d->env+(1-a)*det;
        /* ganancia dinámica de la banda alta (1 = sin reducción) */
        double redDb=0;
        if(d->env>thr && thr>0){ double over=20.0*log10(d->env/thr); redDb=-fmin(range, over); }
        double target=nova_db2lin(redDb);
        double ga=(target<d->gr)?aC:aR; d->gr=ga*d->gr+(1-ga)*target;
        /* de-esser sustractivo: resta la parte reducida de la banda alta */
        double k=1.0-d->gr;
        oL[i]=(float)(l-k*hl);
        oR[i]=(float)(r-k*hr);
    }
}

static const NovaParamDef g_params[P_N]={
    {"Frecuencia","Hz",2000,12000,6000,1},
    {"Umbral","dB",-40,0,-24,0},
    {"Reducción","dB",0,24,8,0},
};
static const NovaPlugDef g_def={
    "NovaDeEsser","NovaDAW","Fx|Dynamics",
    {'N','v','D','e','s','s','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x08},
    P_N, g_params,
    x_create,x_destroy,x_prepare,x_reset,x_process
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
