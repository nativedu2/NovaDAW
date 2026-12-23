/* NovaFlanger - flanger original de NovaDAW (delay corto modulado con realimentación). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <stdlib.h>
#include <vector>

struct Flanger {
    double sr=48000;
    std::vector<float> dl, dr; int w=0, cap=0;
    double ph=0; float fbL=0, fbR=0;
    void build(double s){ sr=s>0?s:48000; cap=(int)(sr*0.02)+8; dl.assign(cap,0.f); dr.assign(cap,0.f); w=0; ph=0; fbL=fbR=0; }
};
enum { P_RATE,P_DEPTH,P_FB,P_MIX,P_N };

static inline float fread_(std::vector<float>& b,int w,int cap,double d){
    double rp=w-d; while(rp<0)rp+=cap; while(rp>=cap)rp-=cap;
    int i0=(int)rp; int i1=(i0+1)%cap; double f=rp-i0;
    return (float)(b[i0]*(1-f)+b[i1]*f);
}
static void* f_create(){ Flanger* f=new Flanger(); f->build(48000); return f; }
static void  f_destroy(void* p){ delete (Flanger*)p; }
static void  f_prepare(void* p,double sr,int){ ((Flanger*)p)->build(sr>0?sr:48000); }
static void  f_reset(void* p){ Flanger* f=(Flanger*)p; std::fill(f->dl.begin(),f->dl.end(),0.f); std::fill(f->dr.begin(),f->dr.end(),0.f); f->ph=0; f->fbL=f->fbR=0; }

static void f_process(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* pr){
    nova_denormals_off();
    Flanger* f=(Flanger*)vp; int cap=f->cap;
    double rate=pr[P_RATE]; double depth=pr[P_DEPTH]*0.001*f->sr;
    double base=0.001*f->sr;                 /* 1 ms base */
    double fb=pr[P_FB]*0.01; if(fb<-0.95)fb=-0.95; if(fb>0.95)fb=0.95;
    double mix=pr[P_MIX]*0.01; if(mix<0)mix=0; if(mix>1)mix=1;
    double inc=2*NOVA_PI*rate/f->sr;
    for(int i=0;i<n;i++){
        f->dl[f->w]=(float)(iL[i]+f->fbL*fb);
        f->dr[f->w]=(float)(iR[i]+f->fbR*fb);
        double m=sin(f->ph);
        double d=base+depth*(0.5+0.5*m);
        float wl=fread_(f->dl,f->w,cap,d);
        float wr=fread_(f->dr,f->w,cap,d);
        f->fbL=wl; f->fbR=wr;
        if(++f->w>=cap)f->w=0;
        f->ph+=inc; if(f->ph>2*NOVA_PI)f->ph-=2*NOVA_PI;
        oL[i]=(float)(iL[i]*(1-mix)+wl*mix);
        oR[i]=(float)(iR[i]*(1-mix)+wr*mix);
    }
}

static const NovaParamDef g_params[P_N]={
    {"Velocidad","Hz",0.05,5,0.3,1},
    {"Profund.","ms",0.5,8,3,0},
    {"Realim.","%",-95,95,40,0},
    {"Mezcla","%",0,100,50,0},
};
static const NovaPlugDef g_def={
    "NovaFlanger","NovaDAW","Fx|Modulation",
    {'N','v','F','l','n','g','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x0A},
    P_N, g_params,
    f_create,f_destroy,f_prepare,f_reset,f_process
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
