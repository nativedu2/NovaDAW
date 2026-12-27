/* NovaFET - compresor FET estilo 1176 (rapido y agresivo).
   Control por "Entrada" (cuanto golpeas el comp) y "Salida"; ratios conmutados
   incluido el modo "Todos" (all-buttons). Carácter con algo de armonicos. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <math.h>

enum { P_IN, P_OUT, P_ATK, P_REL, P_RATIO, P_MIX, P_N };
enum { R_4, R_8, R_12, R_20, R_ALL, R_NUM };
static const char* const RAT[]={"4:1","8:1","12:1","20:1","Todos"};
static const double RV[]={4,8,12,20,30};

struct Fet { double sr=48000, env=0; };
static void* cr(){ return new Fet(); }
static void de(void* p){ delete (Fet*)p; }
static void pr(void* p,double sr,int){ ((Fet*)p)->sr=sr>0?sr:48000; ((Fet*)p)->env=0; }
static void rs(void* p){ ((Fet*)p)->env=0; }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Fet* s=(Fet*)vp; double sr=s->sr;
    double drive=nova_db2lin(p[P_IN]);                  // "Entrada" sube la señal contra el umbral fijo
    double outg =nova_db2lin(p[P_OUT]);
    int ri=(int)(p[P_RATIO]+0.5); if(ri<0)ri=0; if(ri>=R_NUM)ri=R_NUM-1;
    double ratio=RV[ri];
    double atkMs=0.02+p[P_ATK]*0.01*0.78;               // 0.02..0.8 ms (muy rapido)
    double relMs=50.0+p[P_REL]*0.01*1050.0;             // 50..1100 ms
    double aA=exp(-1.0/(atkMs*0.001*sr)), aR=exp(-1.0/(relMs*0.001*sr));
    double thr=nova_db2lin(-18.0), mix=p[P_MIX]*0.01, kneeK=(ri==R_ALL?1.3:1.0);
    for(int i=0;i<n;i++){
        double l=iL[i]*drive, r=iR[i]*drive, d=fabs(l)>fabs(r)?fabs(l):fabs(r);
        double tgt=d>s->env?aA:aR; s->env=tgt*s->env+(1-tgt)*d;
        double g=1.0;
        if(s->env>thr){ double over=s->env/thr; g=pow(over,(1.0/ratio-1.0)*kneeK); }
        double yl=l*g, yr=r*g;
        yl=tanh(yl*1.08)/1.08; yr=tanh(yr*1.08)/1.08;   // armonicos FET suaves
        yl*=outg; yr*=outg;
        oL[i]=(float)(iL[i]*(1-mix)+yl*mix);
        oR[i]=(float)(iR[i]*(1-mix)+yr*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Entrada","dB",0,24,12,0,0},
    {"Salida","dB",-12,12,-4,0,0},
    {"Ataque","%",0,100,20,0,0},
    {"Release","%",0,100,35,0,0},
    {"Ratio","",0,R_NUM-1,0,0,RAT},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaFET","NovaDAW","Fx|Dynamics",
    {'N','v','F','E','T','0','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x18},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
