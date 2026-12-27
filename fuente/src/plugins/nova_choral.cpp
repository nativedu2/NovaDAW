/* NovaChoral - chorus/ensemble (inspirado en Choral de NI).
   Modos: Ensemble (3 voces clásicas), Synth (más profundo), Dimension (anchura
   estéreo sin modulación audible). Voces con retardos modulados. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
enum { P_MODO, P_RATE, P_DEPTH, P_WIDTH, P_MIX, P_N };
enum { M_ENS, M_SYN, M_DIM, M_NUM };
static const char* const MOD[]={"Ensemble","Synth","Dimension"};
struct Ch { double sr=48000; float* d[2]; int cap,pos; double lfo[3]; };
static void* cr(){ Ch* c=new Ch(); int n=48000*0.05; c->d[0]=(float*)calloc(n,sizeof(float)); c->d[1]=(float*)calloc(n,sizeof(float)); c->cap=n; c->pos=0; c->lfo[0]=0;c->lfo[1]=2.0;c->lfo[2]=4.0; return c; }
static void de(void* p){ Ch* c=(Ch*)p; free(c->d[0]); free(c->d[1]); delete c; }
static void pr(void* p,double sr,int){ Ch* c=(Ch*)p; c->sr=sr>0?sr:48000; }
static void rs(void* p){ Ch* c=(Ch*)p; c->pos=0; memset(c->d[0],0,sizeof(float)*c->cap); memset(c->d[1],0,sizeof(float)*c->cap); }
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Ch* c=(Ch*)vp; double sr=c->sr;
    int m=(int)(p[P_MODO]+0.5); if(m<0)m=0; if(m>=M_NUM)m=M_NUM-1;
    double rate=0.1*pow(50.0,p[P_RATE]*0.01);            // 0.1..5 Hz
    double depth=p[P_DEPTH]*0.01, width=p[P_WIDTH]*0.01, mix=p[P_MIX]*0.01;
    double baseMs=(m==M_SYN?14:(m==M_DIM?9:11)), depMs=depth*(m==M_SYN?6:(m==M_DIM?2:4));
    int voices=(m==M_DIM?2:3);
    for(int i=0;i<n;i++){
        c->d[0][c->pos]=iL[i]; c->d[1][c->pos]=iR[i];
        double sl=0,sr2=0;
        for(int v=0;v<voices;v++){ c->lfo[v]+=2*M_PI*rate*(1.0+0.07*v)/sr; if(c->lfo[v]>2*M_PI)c->lfo[v]-=2*M_PI;
            double ph=(m==M_DIM)? (v? M_PI:0):c->lfo[v];
            double dms=baseMs+depMs*sin(ph); double di=dms*0.001*sr; if(di<1)di=1; if(di>=c->cap-2)di=c->cap-2;
            int i0=(int)di; double fr=di-i0; int a=(c->pos-i0+c->cap)%c->cap, a1=(a-1+c->cap)%c->cap;
            double pan=(v==0?-1:(v==1?1:0))*width;
            double gl=0.5*(1-pan), gr=0.5*(1+pan);
            double L=c->d[0][a]*(1-fr)+c->d[0][a1]*fr, R=c->d[1][a]*(1-fr)+c->d[1][a1]*fr;
            sl+=L*gl+R*(1-gl)*0.0; sr2+=R*gr+L*(1-gr)*0.0;
        }
        sl/=voices; sr2/=voices;
        c->pos=(c->pos+1)%c->cap;
        oL[i]=(float)(iL[i]*(1-mix)+sl*mix); oR[i]=(float)(iR[i]*(1-mix)+sr2*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Modo","",0,M_NUM-1,0,0,MOD},
    {"Velocidad","%",0,100,35,0,0},
    {"Profundidad","%",0,100,50,0,0},
    {"Anchura","%",0,100,70,0,0},
    {"Mezcla","%",0,100,45,0,0},
};
static const NovaPlugDef g_def={
    "NovaChoral","NovaDAW","Fx|Modulation",
    {'N','v','C','h','o','r','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x24},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
