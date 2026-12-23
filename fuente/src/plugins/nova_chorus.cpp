/* NovaChorus - chorus original de NovaDAW (2 voces con LFO desfasado). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <stdlib.h>
#include <vector>

struct Chorus {
    double sr=48000;
    std::vector<float> dl, dr; int w=0, cap=0;
    double ph=0;
    void build(double s){ sr=s>0?s:48000; cap=(int)(sr*0.05)+8; dl.assign(cap,0.f); dr.assign(cap,0.f); w=0; ph=0; }
};
enum { P_RATE,P_DEPTH,P_MIX,P_N };

static inline float frac_read(std::vector<float>& b,int w,int cap,double delaySamp){
    double rp=w-delaySamp; while(rp<0)rp+=cap; while(rp>=cap)rp-=cap;
    int i0=(int)rp; int i1=(i0+1)%cap; double f=rp-i0;
    return (float)(b[i0]*(1-f)+b[i1]*f);
}
static void* c_create(){ Chorus* c=new Chorus(); c->build(48000); return c; }
static void  c_destroy(void* p){ delete (Chorus*)p; }
static void  c_prepare(void* p,double sr,int){ ((Chorus*)p)->build(sr>0?sr:48000); }
static void  c_reset(void* p){ Chorus* c=(Chorus*)p; std::fill(c->dl.begin(),c->dl.end(),0.f); std::fill(c->dr.begin(),c->dr.end(),0.f); c->ph=0; }

static void c_process(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* pr){
    nova_denormals_off();
    Chorus* c=(Chorus*)vp; int cap=c->cap;
    double rate=pr[P_RATE]; double depth=pr[P_DEPTH]*0.001*c->sr;   /* ms -> muestras */
    double base=0.012*c->sr;                                       /* 12 ms de retardo base */
    double mix=pr[P_MIX]*0.01; if(mix<0)mix=0; if(mix>1)mix=1;
    double inc=2*NOVA_PI*rate/c->sr;
    for(int i=0;i<n;i++){
        c->dl[c->w]=iL[i]; c->dr[c->w]=iR[i];
        double m1=sin(c->ph), m2=sin(c->ph+NOVA_PI*0.5);   /* dos voces desfasadas 90° */
        double dL=base+depth*(0.5+0.5*m1);
        double dR=base+depth*(0.5+0.5*m2);
        float wl=frac_read(c->dl,c->w,cap,dL);
        float wr=frac_read(c->dr,c->w,cap,dR);
        if(++c->w>=cap)c->w=0;
        c->ph+=inc; if(c->ph>2*NOVA_PI)c->ph-=2*NOVA_PI;
        oL[i]=(float)(iL[i]*(1-mix)+wl*mix);
        oR[i]=(float)(iR[i]*(1-mix)+wr*mix);
    }
}

static const NovaParamDef g_params[P_N]={
    {"Velocidad","Hz",0.05,5,0.6,1},
    {"Profund.","ms",1,15,6,0},
    {"Mezcla","%",0,100,50,0},
};
static const NovaPlugDef g_def={
    "NovaChorus","NovaDAW","Fx|Modulation",
    {'N','v','C','h','o','r','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x09},
    P_N, g_params,
    c_create,c_destroy,c_prepare,c_reset,c_process
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
