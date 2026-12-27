/* NovaTransient - modelador de transitorios (inspirado en Transient Master de NI).
   Realza o suaviza el ATAQUE y el SOSTENIDO según la diferencia entre una
   envolvente rápida y una lenta. Sin umbral: responde a la dinámica. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <math.h>
enum { P_ATK, P_SUS, P_GAN, P_MIX, P_N };
struct Tr { double sr=48000, fast=0, slow=0; };
static void* cr(){ return new Tr(); }
static void de(void* p){ delete (Tr*)p; }
static void pr(void* p,double sr,int){ Tr* t=(Tr*)p; t->sr=sr>0?sr:48000; t->fast=t->slow=0; }
static void rs(void* p){ Tr* t=(Tr*)p; t->fast=t->slow=0; }
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Tr* t=(Tr*)vp; double sr=t->sr;
    double atk=p[P_ATK]*0.01, sus=p[P_SUS]*0.01;         // -1..1
    double gain=nova_db2lin(p[P_GAN]), mix=p[P_MIX]*0.01;
    double aF=exp(-1.0/(0.002*sr)), aS=exp(-1.0/(0.050*sr));   // rápida 2ms, lenta 50ms
    double rF=exp(-1.0/(0.030*sr)), rS=exp(-1.0/(0.200*sr));
    for(int i=0;i<n;i++){
        double x=0.5*(iL[i]+iR[i]), d=fabs(x);
        t->fast = d>t->fast ? aF*t->fast+(1-aF)*d : rF*t->fast+(1-rF)*d;
        t->slow = d>t->slow ? aS*t->slow+(1-aS)*d : rS*t->slow+(1-rS)*d;
        double trans = t->fast - t->slow;                 // >0 ataque, <0 cola/sostenido
        double g=1.0;
        if(trans>0) g += atk*trans*6.0;                   // moldea ataque
        else        g += sus*(-trans)*6.0;                // moldea sostenido
        if(g<0.05)g=0.05; if(g>6.0)g=6.0;
        double yl=iL[i]*g*gain, yr=iR[i]*g*gain;
        oL[i]=(float)(iL[i]*(1-mix)+yl*mix);
        oR[i]=(float)(iR[i]*(1-mix)+yr*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Ataque","%",-100,100,0,0,0},
    {"Sostenido","%",-100,100,0,0,0},
    {"Ganancia","dB",-12,12,0,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaTransient","NovaDAW","Fx|Dynamics",
    {'N','v','T','r','a','n','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x22},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
