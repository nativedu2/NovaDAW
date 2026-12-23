/* NovaEQ - ecualizador paramétrico original de NovaDAW (3 bandas: shelf-pico-shelf). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <stdlib.h>

struct EQ {
    double sr=48000;
    Biquad lL,lR,mL,mR,hL,hR;
    double cLF=-1,cLG=-999,cMF=-1,cMG=-999,cMQ=-1,cHF=-1,cHG=-999;
};
enum { P_LF,P_LG, P_MF,P_MG,P_MQ, P_HF,P_HG, P_OUT, P_N };

static void* e_create(){ return new EQ(); }
static void  e_destroy(void* p){ delete (EQ*)p; }
static void  e_prepare(void* p,double sr,int){ ((EQ*)p)->sr=sr>0?sr:48000; }
static void  e_reset(void* p){ EQ* e=(EQ*)p; e->lL.reset();e->lR.reset();e->mL.reset();e->mR.reset();e->hL.reset();e->hR.reset(); }

static void e_process(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* pr){
    nova_denormals_off();
    EQ* e=(EQ*)vp; double sr=e->sr;
    if(pr[P_LF]!=e->cLF||pr[P_LG]!=e->cLG){ e->lL.setLowShelf(sr,pr[P_LF],pr[P_LG]); e->lR=e->lL; e->lR.reset(); e->cLF=pr[P_LF]; e->cLG=pr[P_LG]; }
    if(pr[P_MF]!=e->cMF||pr[P_MG]!=e->cMG||pr[P_MQ]!=e->cMQ){ e->mL.setPeaking(sr,pr[P_MF],pr[P_MQ],pr[P_MG]); e->mR=e->mL; e->mR.reset(); e->cMF=pr[P_MF]; e->cMG=pr[P_MG]; e->cMQ=pr[P_MQ]; }
    if(pr[P_HF]!=e->cHF||pr[P_HG]!=e->cHG){ e->hL.setHighShelf(sr,pr[P_HF],pr[P_HG]); e->hR=e->hL; e->hR.reset(); e->cHF=pr[P_HF]; e->cHG=pr[P_HG]; }
    double out=nova_db2lin(pr[P_OUT]);
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i];
        l=e->lL.process(l); l=e->mL.process(l); l=e->hL.process(l);
        r=e->lR.process(r); r=e->mR.process(r); r=e->hR.process(r);
        oL[i]=(float)(l*out); oR[i]=(float)(r*out);
    }
}

static const NovaParamDef g_params[P_N]={
    {"Graves Hz","Hz",30,500,100,1},
    {"Graves","dB",-18,18,0,0},
    {"Medios Hz","Hz",200,6000,1000,1},
    {"Medios","dB",-18,18,0,0},
    {"Medios Q","",0.3,4,1,0},
    {"Agudos Hz","Hz",2000,18000,8000,1},
    {"Agudos","dB",-18,18,0,0},
    {"Salida","dB",-12,12,0,0},
};
static const NovaPlugDef g_def={
    "NovaEQ","NovaDAW","Fx|EQ",
    {'N','v','E','q','0','0','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x02},
    P_N, g_params,
    e_create,e_destroy,e_prepare,e_reset,e_process
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
