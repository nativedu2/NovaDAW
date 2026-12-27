/* NovaOpto - compresor optico estilo LA-2A (suave, dependiente del programa).
   Dos mandos: "Reduccion" (cuanto comprime) y "Ganancia". Release en dos etapas
   (rapida + lenta) que imita la celula optica. Modo Comp/Limit. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <math.h>

enum { P_RED, P_GAIN, P_MODE, P_EMPH, P_MIX, P_N };
enum { M_COMP, M_LIMIT, M_NUM };
static const char* const MOD[]={"Comprimir","Limitar"};

struct Opto { double sr=48000, env=0, slow=0; Biquad emph; };
static void* cr(){ return new Opto(); }
static void de(void* p){ delete (Opto*)p; }
static void pr(void* p,double sr,int){ Opto* s=(Opto*)p; s->sr=sr>0?sr:48000; s->env=s->slow=0; s->emph.setHighShelf(s->sr,3000,0); }
static void rs(void* p){ Opto* s=(Opto*)p; s->env=s->slow=0; }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Opto* s=(Opto*)vp; double sr=s->sr;
    double red=p[P_RED]*0.01;                            // 0..1 reduccion de pico
    double gain=nova_db2lin(p[P_GAIN]);
    int mode=(int)(p[P_MODE]+0.5); if(mode<0)mode=0; if(mode>=M_NUM)mode=M_NUM-1;
    double ratio=(mode==M_LIMIT?10.0:3.0);
    double thr=nova_db2lin(-6.0 - red*24.0);             // mas reduccion => umbral mas bajo
    double emphDb=p[P_EMPH]*0.01*6.0; s->emph.setHighShelf(sr,3000,emphDb); // enfatiza agudos en la deteccion
    double aA=exp(-1.0/(0.010*sr));                      // ataque opto ~10ms
    double aF=exp(-1.0/(0.060*sr)), aS=exp(-1.0/(1.5*sr)); // release: rapida 60ms + lenta 1.5s
    double mix=p[P_MIX]*0.01;
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], m=0.5*(l+r);
        double det=fabs(s->emph.process(m));
        if(det>s->env) s->env=aA*s->env+(1-aA)*det;
        else { s->slow=aS*s->slow+(1-aS)*det; double fast=aF*s->env+(1-aF)*det; s->env=0.5*fast+0.5*s->slow; }
        double g=1.0;
        if(s->env>thr){ double over=s->env/thr; g=pow(over,1.0/ratio-1.0); }
        double yl=l*g*gain, yr=r*g*gain;
        oL[i]=(float)(l*(1-mix)+yl*mix);
        oR[i]=(float)(r*(1-mix)+yr*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Reducci\xC3\xB3n","%",0,100,45,0,0},
    {"Ganancia","dB",-6,24,6,0,0},
    {"Modo","",0,M_NUM-1,0,0,MOD},
    {"\xC3\x89nfasis","%",0,100,0,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaOpto","NovaDAW","Fx|Dynamics",
    {'N','v','O','p','t','o','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x19},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
