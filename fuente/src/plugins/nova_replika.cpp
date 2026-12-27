/* NovaReplika - delay con modos (inspirado en Replika de NI).
   Modos: Moderno (limpio), Vintage (filtrado y saturado), Difusión (ecos
   difusos tipo reverb). Tiempo, realimentación, difusión, modulación y tono. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
enum { P_MODO, P_TIME, P_FB, P_DIFF, P_MOD, P_TONE, P_MIX, P_N };
enum { M_MOD, M_VIN, M_DIF, M_NUM };
static const char* const MOD[]={"Moderno","Vintage","Difusi\xC3\xB3n"};

struct Rep { double sr=48000; float* d[2]; int cap,pos; double lfo; Biquad tL,tR,hpL,hpR; float apz[2][2]; int appos[2][2]; float* ap[2][2]; int apcap; };
static void* cr(){ Rep* r=new Rep(); int c=48000*2.2; r->d[0]=(float*)calloc(c,sizeof(float)); r->d[1]=(float*)calloc(c,sizeof(float)); r->cap=c; r->pos=0; r->lfo=0;
    r->apcap=48000*0.05; for(int ch=0;ch<2;ch++)for(int i=0;i<2;i++){ r->ap[ch][i]=(float*)calloc(r->apcap,sizeof(float)); r->appos[ch][i]=0; r->apz[ch][i]=0; } return r; }
static void de(void* p){ Rep* r=(Rep*)p; free(r->d[0]); free(r->d[1]); for(int ch=0;ch<2;ch++)for(int i=0;i<2;i++) free(r->ap[ch][i]); delete r; }
static void pr(void* p,double sr,int){ Rep* r=(Rep*)p; r->sr=sr>0?sr:48000; r->lfo=0; }
static void rs(void* p){ Rep* r=(Rep*)p; r->pos=0; memset(r->d[0],0,sizeof(float)*r->cap); memset(r->d[1],0,sizeof(float)*r->cap); }
static inline float apProc(float* buf,int cap,int& pos,float x,float g){ int rp=pos; float bufv=buf[rp]; float y=-x*g+bufv; buf[pos]=x+bufv*g; if(++pos>=cap)pos=0; return y; }
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Rep* r=(Rep*)vp; double sr=r->sr;
    int m=(int)(p[P_MODO]+0.5); if(m<0)m=0; if(m>=M_NUM)m=M_NUM-1;
    double tms=p[P_TIME]; if(tms<1)tms=1; double fb=p[P_FB]*0.0098; double diff=p[P_DIFF]*0.01;
    double mod=p[P_MOD]*0.01, mix=p[P_MIX]*0.01;
    double tone=p[P_TONE]; r->tL.setLowpass(sr,tone); r->tR.setLowpass(sr,tone);
    r->hpL.setHighpass(sr, m==M_VIN?180:40); r->hpR=r->hpL;
    double modRate=0.4, modDepth=mod*(m==M_MOD?1.5:4.0)*0.001*sr;
    double apg=(m==M_DIF?0.7:0.0)*diff;
    int base=(int)(tms*0.001*sr);
    for(int i=0;i<n;i++){
        r->lfo+=2*M_PI*modRate/sr; if(r->lfo>2*M_PI)r->lfo-=2*M_PI;
        double off=modDepth*sin(r->lfo);
        double di=base+off; if(di<1)di=1; if(di>=r->cap-2)di=r->cap-2;
        int i0=(int)di; double fr=di-i0;
        auto rd=[&](float* b){ int a=(r->pos-i0+r->cap)%r->cap, a1=(a-1+r->cap)%r->cap; return b[a]*(1-fr)+b[a1]*fr; };
        double el=rd(r->d[0]), er=rd(r->d[1]);
        el=r->tL.process(el); er=r->tR.process(er);
        el=r->hpL.process(el); er=r->hpR.process(er);
        if(m==M_VIN){ el=tanh(el*1.3)/1.3; er=tanh(er*1.3)/1.3; }     // saturación vintage
        if(apg>0.01){ el=apProc(r->ap[0][0],r->apcap,r->appos[0][0],(float)el,(float)apg); el=apProc(r->ap[0][1],r->apcap,r->appos[0][1],(float)el,(float)apg);
                      er=apProc(r->ap[1][0],r->apcap,r->appos[1][0],(float)er,(float)apg); er=apProc(r->ap[1][1],r->apcap,r->appos[1][1],(float)er,(float)apg); }
        r->d[0][r->pos]=(float)(iL[i]+el*fb); r->d[1][r->pos]=(float)(iR[i]+er*fb);
        r->pos=(r->pos+1)%r->cap;
        oL[i]=(float)(iL[i]*(1-mix)+el*mix); oR[i]=(float)(iR[i]*(1-mix)+er*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Modo","",0,M_NUM-1,0,0,MOD},
    {"Tiempo","ms",1,2000,350,0,0},
    {"Realim.","%",0,100,40,0,0},
    {"Difusi\xC3\xB3n","%",0,100,30,0,0},
    {"Modulaci\xC3\xB3n","%",0,100,20,0,0},
    {"Tono","Hz",500,18000,9000,1,0},
    {"Mezcla","%",0,100,30,0,0},
};
static const NovaPlugDef g_def={
    "NovaReplika","NovaDAW","Fx|Delay",
    {'N','v','R','e','p','k','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x21},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
