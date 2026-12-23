/* NovaDelay - delay estéreo original de NovaDAW (con realimentación filtrada y ping-pong). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <stdlib.h>
#include <vector>

struct Delay {
    double sr=48000;
    std::vector<float> dl, dr; int wl=0, wr=0; int cap=0;
    Biquad toneL, toneR;
    double cTone=-1;
    void build(double s){ sr=s>0?s:48000; cap=(int)(sr*2.2)+16; dl.assign(cap,0.f); dr.assign(cap,0.f); wl=wr=0; }
};
enum { P_TIME,P_FB,P_TONE,P_PP,P_MIX,P_N };

static void* d_create(){ Delay* d=new Delay(); d->build(48000); return d; }
static void  d_destroy(void* p){ delete (Delay*)p; }
static void  d_prepare(void* p,double sr,int){ ((Delay*)p)->build(sr>0?sr:48000); }
static void  d_reset(void* p){ Delay* d=(Delay*)p; std::fill(d->dl.begin(),d->dl.end(),0.f); std::fill(d->dr.begin(),d->dr.end(),0.f); d->toneL.reset(); d->toneR.reset(); }

static inline float rd(std::vector<float>& b,int w,int cap,int delaySamp){
    int r=w-delaySamp; while(r<0)r+=cap; while(r>=cap)r-=cap; return b[r];
}

static void d_process(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* pr){
    nova_denormals_off();
    Delay* d=(Delay*)vp; int cap=d->cap;
    int ds=(int)(pr[P_TIME]*0.001*d->sr); if(ds<1)ds=1; if(ds>cap-2)ds=cap-2;
    float fb=(float)(pr[P_FB]*0.01); if(fb<0)fb=0; if(fb>0.98f)fb=0.98f;
    float mix=(float)(pr[P_MIX]*0.01); if(mix<0)mix=0; if(mix>1)mix=1;
    bool pp=pr[P_PP]>=0.5;
    if(pr[P_TONE]!=d->cTone){ d->toneL.setLowpass(d->sr,pr[P_TONE]); d->toneR=d->toneL; d->toneR.reset(); d->cTone=pr[P_TONE]; }
    for(int i=0;i<n;i++){
        float el=rd(d->dl,d->wl,cap,ds);
        float er=rd(d->dr,d->wr,cap,ds);
        el=(float)d->toneL.process(el);
        er=(float)d->toneR.process(er);
        float inL=iL[i], inR=iR[i];
        if(pp){
            /* ping-pong: la realimentacion cruza canales */
            d->dl[d->wl]=inL + er*fb;
            d->dr[d->wr]=inR + el*fb;
        } else {
            d->dl[d->wl]=inL + el*fb;
            d->dr[d->wr]=inR + er*fb;
        }
        if(++d->wl>=cap)d->wl=0; if(++d->wr>=cap)d->wr=0;
        oL[i]=inL*(1-mix)+el*mix;
        oR[i]=inR*(1-mix)+er*mix;
    }
}

static const NovaParamDef g_params[P_N]={
    {"Tiempo","ms",1,2000,350,0},
    {"Realim.","%",0,98,40,0},
    {"Tono","Hz",200,18000,8000,1},
    {"PingPong","",0,1,0,0},
    {"Mezcla","%",0,100,30,0},
};
static const NovaPlugDef g_def={
    "NovaDelay","NovaDAW","Fx|Delay",
    {'N','v','D','l','y','0','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x04},
    P_N, g_params,
    d_create,d_destroy,d_prepare,d_reset,d_process
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
