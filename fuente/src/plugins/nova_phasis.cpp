/* NovaPhasis - phaser de varias etapas (inspirado en Phasis de NI).
   Cadena de filtros paso-todo modulados por un LFO, con realimentación y
   número de muescas (etapas) seleccionable. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
static inline double qbnd(double v,double lo,double hi){ return v<lo?lo:(v>hi?hi:v); }
enum { P_RATE, P_DEPTH, P_FB, P_NOTCH, P_CENTER, P_MIX, P_N };
enum { N_2, N_4, N_6, N_8, N_NUM };
static const char* const NOT[]={"2","4","6","8"};
static const int NV[]={2,4,6,8};
struct Ph { double sr=48000, lfo=0; double z[2][8]; double fbz[2]; };
static void* cr(){ Ph* p=new Ph(); for(int c=0;c<2;c++){ p->fbz[c]=0; for(int i=0;i<8;i++)p->z[c][i]=0; } return p; }
static void de(void* p){ delete (Ph*)p; }
static void pr(void* p,double sr,int){ Ph* h=(Ph*)p; h->sr=sr>0?sr:48000; h->lfo=0; }
static void rs(void* p){ Ph* h=(Ph*)p; for(int c=0;c<2;c++){ h->fbz[c]=0; for(int i=0;i<8;i++)h->z[c][i]=0; } }
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Ph* h=(Ph*)vp; double sr=h->sr;
    double rate=0.05*pow(100.0,p[P_RATE]*0.01);          // 0.05..5 Hz log
    double depth=p[P_DEPTH]*0.01, fb=p[P_FB]*0.0095, mix=p[P_MIX]*0.01;
    int ns=NV[(int)qbnd(p[P_NOTCH],0,N_NUM-1)];
    double center=p[P_CENTER];
    for(int i=0;i<n;i++){
        h->lfo+=2*M_PI*rate/sr; if(h->lfo>2*M_PI)h->lfo-=2*M_PI;
        double mfreq=center*pow(2.0, depth*sin(h->lfo)*1.5);  // centro modulado
        if(mfreq<60)mfreq=60; if(mfreq>sr*0.45)mfreq=sr*0.45;
        double a=(1.0 - tan(M_PI*mfreq/sr))/(1.0 + tan(M_PI*mfreq/sr));  // coef allpass 1er orden
        for(int ch=0;ch<2;ch++){ double x=(ch?iR[i]:iL[i]); double v=x + fb*h->fbz[ch];
            for(int s=0;s<ns;s++){ double y=a*v + h->z[ch][s]; h->z[ch][s]=v - a*y; v=y; }
            h->fbz[ch]=v; double out=0.5*(x+v);               // mezcla fase (muescas)
            if(ch==0) oL[i]=(float)(x*(1-mix)+out*mix); else oR[i]=(float)(x*(1-mix)+out*mix);
        }
    }
}
static const NovaParamDef g_params[P_N]={
    {"Velocidad","%",0,100,30,0,0},
    {"Profundidad","%",0,100,60,0,0},
    {"Realim.","%",0,100,40,0,0},
    {"Muescas","",0,N_NUM-1,2,0,NOT},
    {"Centro","Hz",100,6000,800,1,0},
    {"Mezcla","%",0,100,50,0,0},
};
static const NovaPlugDef g_def={
    "NovaPhasis","NovaDAW","Fx|Modulation",
    {'N','v','P','h','a','s','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x23},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
