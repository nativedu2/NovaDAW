/* NovaDirt - distorsión/saturación con modos (inspirado en Dirt de NI).
   Modos: Válvula (tanh suave), Fuzz (recorte duro asimétrico), Diodo (recorte
   tipo diodo), Cinta (compresión + saturación). Tono y nivel de salida. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <math.h>
enum { P_MODO, P_AMT, P_TONE, P_LVL, P_MIX, P_N };
enum { M_TUBE, M_FUZZ, M_DIODE, M_TAPE, M_NUM };
static const char* const MOD[]={"V\xC3\xA1lvula","Fuzz","Diodo","Cinta"};
struct Dt { double sr=48000; Biquad lpL,lpR; double tz[2]; };
static void* cr(){ Dt* d=new Dt(); d->tz[0]=d->tz[1]=0; return d; }
static void de(void* p){ delete (Dt*)p; }
static void pr(void* p,double sr,int){ ((Dt*)p)->sr=sr>0?sr:48000; }
static void rs(void* p){ Dt* d=(Dt*)p; d->tz[0]=d->tz[1]=0; }
static inline double shape(int m,double x,double drv){
    double g=1.0+drv*24.0; x*=g;
    switch(m){
        case M_TUBE: return tanh(x)/tanh(g>1?g:1);
        case M_FUZZ: { double y=x/(1.0+fabs(x)); if(y>0.7)y=0.7; if(y<-0.6)y=-0.6; return y*1.3; }
        case M_DIODE:{ double y=(exp(0.7*x)-exp(-0.3*x)); y=y/(1.0+fabs(y)); return y*0.8; }
        case M_TAPE: { double y=tanh(x*0.8); return y; }
    }
    return x;
}
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Dt* d=(Dt*)vp; double sr=d->sr;
    int m=(int)(p[P_MODO]+0.5); if(m<0)m=0; if(m>=M_NUM)m=M_NUM-1;
    double amt=p[P_AMT]*0.01, lvl=nova_db2lin(p[P_LVL]), mix=p[P_MIX]*0.01;
    d->lpL.setLowpass(sr,p[P_TONE]); d->lpR.setLowpass(sr,p[P_TONE]);
    for(int i=0;i<n;i++){
        double yl=shape(m,iL[i],amt), yr=shape(m,iR[i],amt);
        if(m==M_TAPE){ yl=0.5*(yl+d->tz[0]); yr=0.5*(yr+d->tz[1]); d->tz[0]=yl; d->tz[1]=yr; } // leve suavizado
        yl=d->lpL.process(yl)*lvl; yr=d->lpR.process(yr)*lvl;
        oL[i]=(float)(iL[i]*(1-mix)+yl*mix); oR[i]=(float)(iR[i]*(1-mix)+yr*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Modo","",0,M_NUM-1,0,0,MOD},
    {"Cantidad","%",0,100,40,0,0},
    {"Tono","Hz",500,18000,10000,1,0},
    {"Nivel","dB",-24,12,0,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaDirt","NovaDAW","Fx|Distortion",
    {'N','v','D','i','r','t','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x26},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
