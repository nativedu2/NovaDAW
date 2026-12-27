/* NovaSidechain - compresor de ducking con filtro de key (cadena lateral).
   El "key" es la propia señal filtrada (HP+LP): sirve para ducking ritmico,
   de-ess por banda o ese bombeo clasico. El modo "Escuchar" saca solo el key
   para afinar el filtro. (Para duckear ESTE canal desde OTRO canal, usa ademas
   la fuente de sidechain por pista del propio NovaDAW.) */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <math.h>

enum { P_THR, P_RATIO, P_ATK, P_REL, P_HP, P_LP, P_LISTEN, P_MK, P_MIX, P_N };
enum { L_NO, L_SI, L_NUM };
static const char* const LIS[]={"No","S\xC3\xAD"};

struct Sc { double sr=48000, env=0; Biquad hp, lp; };
static void* cr(){ return new Sc(); }
static void de(void* p){ delete (Sc*)p; }
static void pr(void* p,double sr,int){ ((Sc*)p)->sr=sr>0?sr:48000; ((Sc*)p)->env=0; }
static void rs(void* p){ Sc* s=(Sc*)p; s->env=0; s->hp.z1=s->hp.z2=0; s->lp.z1=s->lp.z2=0; }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Sc* s=(Sc*)vp; double sr=s->sr;
    double thr=nova_db2lin(p[P_THR]);
    double ratio=p[P_RATIO];
    double atkMs=0.1+p[P_ATK]*0.01*49.9;                 // 0.1..50 ms
    double relMs=20.0+p[P_REL]*0.01*980.0;               // 20..1000 ms
    double aA=exp(-1.0/(atkMs*0.001*sr)), aR=exp(-1.0/(relMs*0.001*sr));
    double hpf=p[P_HP], lpf=p[P_LP]; if(lpf<hpf+50)lpf=hpf+50;
    s->hp.setHighpass(sr,hpf); s->lp.setLowpass(sr,lpf);
    int listen=(int)(p[P_LISTEN]+0.5);
    double mk=nova_db2lin(p[P_MK]), mix=p[P_MIX]*0.01;
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], m=0.5*(l+r);
        double key=s->lp.process(s->hp.process(m));      // señal de control filtrada
        if(listen==L_SI){ oL[i]=(float)key; oR[i]=(float)key; continue; }
        double d=fabs(key), tgt=d>s->env?aA:aR; s->env=tgt*s->env+(1-tgt)*d;
        double g=1.0; if(s->env>thr){ double over=s->env/thr; g=pow(over,1.0/ratio-1.0); }
        double yl=l*g*mk, yr=r*g*mk;
        oL[i]=(float)(l*(1-mix)+yl*mix);
        oR[i]=(float)(r*(1-mix)+yr*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Umbral","dB",-48,0,-24,0,0},
    {"Ratio","",1,20,6,0,0},
    {"Ataque","%",0,100,5,0,0},
    {"Release","%",0,100,30,0,0},
    {"Key HP","Hz",20,2000,80,1,0},
    {"Key LP","Hz",200,20000,16000,1,0},
    {"Escuchar","",0,L_NUM-1,0,0,LIS},
    {"Makeup","dB",0,20,0,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaSidechain","NovaDAW","Fx|Dynamics",
    {'N','v','S','C','h','n','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x1C},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
