/* NovaGate - puerta de ruido original de NovaDAW (con hold y rango de atenuación). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <stdlib.h>

struct Gate {
    double sr=48000;
    double env=0;      /* detector de nivel */
    double gain=0;     /* ganancia de la puerta (0..1) suavizada */
    double holdCnt=0;  /* muestras restantes de hold */
};
enum { P_THRESH,P_ATTACK,P_HOLD,P_RELEASE,P_RANGE,P_N };

static void* g_create(){ return new Gate(); }
static void  g_destroy(void* p){ delete (Gate*)p; }
static void  g_prepare(void* p,double sr,int){ ((Gate*)p)->sr=sr>0?sr:48000; }
static void  g_reset(void* p){ Gate* g=(Gate*)p; g->env=0; g->gain=0; g->holdCnt=0; }

static void g_process(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* pr){
    nova_denormals_off();
    Gate* g=(Gate*)vp; double sr=g->sr;
    double thr=nova_db2lin(pr[P_THRESH]);
    double aC=exp(-1.0/((pr[P_ATTACK]*0.001)*sr+1e-9));
    double aR=exp(-1.0/((pr[P_RELEASE]*0.001)*sr+1e-9));
    double holdS=pr[P_HOLD]*0.001*sr;
    double floorg=nova_db2lin(pr[P_RANGE]);   /* atenuación con la puerta cerrada */
    double det_a=exp(-1.0/(0.002*sr));        /* detector rápido */
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i];
        double det=fmax(fabs(l),fabs(r));
        g->env=det_a*g->env+(1-det_a)*det;
        double target;
        if(g->env>=thr){ target=1.0; g->holdCnt=holdS; }
        else if(g->holdCnt>0){ target=1.0; g->holdCnt-=1; }
        else target=floorg;
        double a=(target>g->gain)?aC:aR;      /* abre con ataque, cierra con release */
        g->gain=a*g->gain+(1-a)*target;
        oL[i]=(float)(l*g->gain);
        oR[i]=(float)(r*g->gain);
    }
}

static const NovaParamDef g_params[P_N]={
    {"Umbral","dB",-60,0,-40,0},
    {"Ataque","ms",0.1,50,1,0},
    {"Hold","ms",0,500,50,0},
    {"Release","ms",5,1000,150,0},
    {"Rango","dB",-80,0,-60,0},
};
static const NovaPlugDef g_def={
    "NovaGate","NovaDAW","Fx|Dynamics",
    {'N','v','G','a','t','e','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x06},
    P_N, g_params,
    g_create,g_destroy,g_prepare,g_reset,g_process
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
