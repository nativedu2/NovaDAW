/* NovaLimiter - limitador brickwall original de NovaDAW (look-ahead corto). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <stdlib.h>
#include <vector>

struct Lim {
    double sr=48000;
    double gr=1;                 /* reducción de ganancia suavizada */
    std::vector<float> dlL,dlR;  /* línea de look-ahead */
    int widx=0, la=0;
    void build(double s){ sr=s>0?s:48000; la=(int)(sr*0.002)+1; dlL.assign(la,0.f); dlR.assign(la,0.f); widx=0; gr=1; }
};
enum { P_GAIN,P_CEIL,P_RELEASE,P_N };

static void* l_create(){ Lim* l=new Lim(); l->build(48000); return l; }
static void  l_destroy(void* p){ delete (Lim*)p; }
static void  l_prepare(void* p,double sr,int){ ((Lim*)p)->build(sr>0?sr:48000); }
static void  l_reset(void* p){ Lim* l=(Lim*)p; std::fill(l->dlL.begin(),l->dlL.end(),0.f); std::fill(l->dlR.begin(),l->dlR.end(),0.f); l->gr=1; l->widx=0; }

static void l_process(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* pr){
    nova_denormals_off();
    Lim* l=(Lim*)vp; int la=l->la;
    double gain=nova_db2lin(pr[P_GAIN]);
    double ceil=nova_db2lin(pr[P_CEIL]);
    double aR=exp(-1.0/((pr[P_RELEASE]*0.001)*l->sr+1e-9));
    for(int i=0;i<n;i++){
        double l0=iL[i]*gain, r0=iR[i]*gain;
        /* escribe en la línea de retardo; lee la muestra retardada */
        float dL=l->dlL[l->widx], dR=l->dlR[l->widx];
        l->dlL[l->widx]=(float)l0; l->dlR[l->widx]=(float)r0;
        if(++l->widx>=la) l->widx=0;
        /* ganancia necesaria para no pasar del techo (mira la muestra entrante) */
        double peak=fmax(fabs(l0),fabs(r0));
        double need=(peak>ceil)? ceil/peak : 1.0;
        if(need<l->gr) l->gr=need;                 /* ataque instantáneo */
        else l->gr=aR*l->gr+(1-aR)*need;           /* release suave */
        oL[i]=(float)(dL*l->gr);
        oR[i]=(float)(dR*l->gr);
    }
}

static const NovaParamDef g_params[P_N]={
    {"Ganancia","dB",0,24,0,0},
    {"Techo","dB",-24,0,-0.3,0},
    {"Release","ms",5,500,100,0},
};
static const NovaPlugDef g_def={
    "NovaLimiter","NovaDAW","Fx|Dynamics",
    {'N','v','L','i','m','0','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x07},
    P_N, g_params,
    l_create,l_destroy,l_prepare,l_reset,l_process
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
