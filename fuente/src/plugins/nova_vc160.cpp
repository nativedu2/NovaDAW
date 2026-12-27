/* NovaVC160 - compresor VCA rápido y contundente (inspirado en el VC 160 de NI,
   a su vez basado en el dbx 160). Pocos mandos, rodilla "over-easy", ataque muy
   rápido automático. Ideal para batería y pegada. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <math.h>
enum { P_THR, P_RATIO, P_OUT, P_MIX, P_N };
struct Vc { double sr=48000, env=0; };
static void* cr(){ return new Vc(); }
static void de(void* p){ delete (Vc*)p; }
static void pr(void* p,double sr,int){ ((Vc*)p)->sr=sr>0?sr:48000; ((Vc*)p)->env=0; }
static void rs(void* p){ ((Vc*)p)->env=0; }
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Vc* s=(Vc*)vp; double sr=s->sr;
    double thr=nova_db2lin(p[P_THR]); double ratio=p[P_RATIO];
    double outg=nova_db2lin(p[P_OUT]), mix=p[P_MIX]*0.01;
    double aA=exp(-1.0/(0.0008*sr));                      // ataque VCA muy rápido ~0.8ms
    double aR=exp(-1.0/(0.090*sr));                       // release ~90ms (auto, tipo dbx)
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], det=fabs(l)>fabs(r)?fabs(l):fabs(r);
        double tgt=det>s->env?aA:aR; s->env=tgt*s->env+(1-tgt)*det;
        double g=1.0;
        if(s->env>thr*0.5){ // rodilla over-easy: empieza suave por debajo del umbral
            double over=s->env/thr; if(over<1e-6)over=1e-6;
            double softknee=1.0/(1.0+exp(-6.0*(log(over)))); // 0..1 alrededor del umbral
            double gr=pow(over,(1.0/ratio-1.0)*softknee); g=gr;
        }
        double yl=l*g*outg, yr=r*g*outg;
        oL[i]=(float)(l*(1-mix)+yl*mix); oR[i]=(float)(r*(1-mix)+yr*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Umbral","dB",-40,0,-16,0,0},
    {"Ratio","",1,20,4,0,0},
    {"Salida","dB",-12,12,0,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaVC160","NovaDAW","Fx|Dynamics",
    {'N','v','V','1','6','0','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x27},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
