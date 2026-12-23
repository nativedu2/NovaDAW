/* NovaComp - compresor original de NovaDAW (peak, RMS-ish, con makeup y mezcla). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <stdlib.h>

struct Comp {
    double sr=48000;
    double env=0;      /* envolvente de nivel (lineal) */
    double gr=1;       /* reduccion de ganancia suavizada */
};
enum { P_THRESH, P_RATIO, P_ATTACK, P_RELEASE, P_MAKEUP, P_MIX, P_N };

static void* c_create(){ return new Comp(); }
static void  c_destroy(void* p){ delete (Comp*)p; }
static void  c_prepare(void* p,double sr,int){ ((Comp*)p)->sr=sr>0?sr:48000; }
static void  c_reset(void* p){ Comp* c=(Comp*)p; c->env=0; c->gr=1; }

static void c_process(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* pr){
    nova_denormals_off();
    Comp* c=(Comp*)vp; double sr=c->sr;
    double thr=nova_db2lin(pr[P_THRESH]);
    double ratio=pr[P_RATIO]<1?1:pr[P_RATIO];
    double atk=pr[P_ATTACK], rel=pr[P_RELEASE];
    double aC=exp(-1.0/((atk*0.001)*sr+1e-9));
    double aR=exp(-1.0/((rel*0.001)*sr+1e-9));
    double mk=nova_db2lin(pr[P_MAKEUP]);
    double mix=pr[P_MIX]*0.01; if(mix<0)mix=0; if(mix>1)mix=1;
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i];
        double det=fmax(fabs(l),fabs(r));
        /* envolvente de pico con ataque/release */
        double a=(det>c->env)?aC:aR;
        c->env=a*c->env+(1-a)*det;
        /* ganancia objetivo segun el exceso sobre el umbral */
        double g=1.0;
        if(c->env>thr && thr>0){
            double over=c->env/thr;                 /* >1 */
            double comp=pow(over, (1.0/ratio)-1.0);  /* reduce el exceso */
            g=comp;
        }
        /* suaviza la reduccion de ganancia */
        double sa=(g<c->gr)?aC:aR;
        c->gr=sa*c->gr+(1-sa)*g;
        double wl=l*c->gr*mk, wr=r*c->gr*mk;
        oL[i]=(float)(l*(1-mix)+wl*mix);
        oR[i]=(float)(r*(1-mix)+wr*mix);
    }
}

static const NovaParamDef g_params[P_N]={
    {"Umbral","dB",-48,0,-18,0},
    {"Ratio","",1,20,4,0},
    {"Ataque","ms",0.1,100,10,0},
    {"Release","ms",5,1000,120,0},
    {"Makeup","dB",0,24,0,0},
    {"Mezcla","%",0,100,100,0},
};
static const NovaPlugDef g_def={
    "NovaComp","NovaDAW","Fx|Dynamics",
    {'N','v','C','o','m','p','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x01},
    P_N, g_params,
    c_create,c_destroy,c_prepare,c_reset,c_process
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
