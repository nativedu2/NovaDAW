/* NovaRaum - reverb con modos (inspirado en Raum de NI).
   Modos: Grounded (sala corta y densa), Airy (placa amplia), Cosmic (cola larga
   y modulada). Predelay, tamaño, decaimiento, amortiguación y modulación. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include "nova_strip.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
static inline double cl01(double x){ return x<0?0:(x>1?1:x); }
enum { P_MODO, P_SIZE, P_DECAY, P_PRE, P_DAMP, P_MOD, P_MIX, P_DIFF, P_WIDTH, P_FREEZE, P_N };
enum { M_GROUND, M_AIRY, M_COSMIC, M_NUM };
static const char* const MOD[]={"Grounded","Airy","Cosmic"};
enum { F_NO, F_SI, F_NUM };
static const char* const FRZ[]={"No","S\xC3\xAD"};

struct Raum { double sr=48000; StripVerb v; float* pre[2]; int pcap,ppos; double lfo;
              Biquad lpL,lpR; float* ap[2][2]; int apcap,appos[2][2]; };
static void* cr(){ Raum* r=new Raum(); r->v.prepare(48000); int c=48000*0.21; r->pre[0]=(float*)calloc(c,sizeof(float)); r->pre[1]=(float*)calloc(c,sizeof(float)); r->pcap=c; r->ppos=0; r->lfo=0;
    r->apcap=(int)(48000*0.012); for(int ch=0;ch<2;ch++)for(int i=0;i<2;i++){ r->ap[ch][i]=(float*)calloc(r->apcap,sizeof(float)); r->appos[ch][i]=0; } return r; }
static void de(void* p){ Raum* r=(Raum*)p; r->v.free_(); free(r->pre[0]); free(r->pre[1]); for(int ch=0;ch<2;ch++)for(int i=0;i<2;i++)free(r->ap[ch][i]); delete r; }
static void pr(void* p,double sr,int){ Raum* r=(Raum*)p; r->sr=sr>0?sr:48000; r->v.free_(); r->v.prepare(r->sr); r->lfo=0; }
static void rs(void* p){ Raum* r=(Raum*)p; r->ppos=0; }
static inline float apf(float* b,int cap,int& pos,float x,float g){ float v=b[pos]; float y=-x*g+v; b[pos]=x+v*g; if(++pos>=cap)pos=0; return y; }
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Raum* r=(Raum*)vp; double sr=r->sr;
    int m=(int)(p[P_MODO]+0.5); if(m<0)m=0; if(m>=M_NUM)m=M_NUM-1;
    double size=p[P_SIZE]*0.01, decay=p[P_DECAY]*0.01, damp=p[P_DAMP]*0.01, mod=p[P_MOD]*0.01, mix=p[P_MIX]*0.01;
    double diff=p[P_DIFF]*0.01, width=p[P_WIDTH]*0.01;
    bool freeze = ((int)(p[P_FREEZE]+0.5))==F_SI;
    double sizeM = (m==M_GROUND?0.45:(m==M_AIRY?0.75:0.95))*size;
    double decM  = (m==M_GROUND?0.55:(m==M_AIRY?0.8:1.0))*decay;
    r->v.setRoom(cl01(sizeM*0.5+decM*0.5), cl01(0.2+0.7*damp));
    r->v.fb = fmin(0.985, r->v.fb + mod*0.03);                // modulación aporta cola algo más lush
    if(freeze) r->v.fb = 0.9995;                              // CONGELAR: cola infinita
    double lpf = 20000.0 - damp*16000.0; r->lpL.setLowpass(sr,lpf); r->lpR.setLowpass(sr,lpf);
    int pd = (int)(p[P_PRE]*0.001*sr); if(pd<0)pd=0; if(pd>=r->pcap)pd=r->pcap-1;
    double apg=0.62*diff;
    for(int i=0;i<n;i++){
        double inl = freeze?0.0:iL[i], inr = freeze?0.0:iR[i];  // al congelar no entra señal nueva
        r->pre[0][r->ppos]=(float)inl; r->pre[1][r->ppos]=(float)inr;
        int rp=(r->ppos-pd+r->pcap)%r->pcap; double dl=r->pre[0][rp], dr=r->pre[1][rp];
        r->ppos=(r->ppos+1)%r->pcap;
        if(apg>0.01){ // DIFUSIÓN: allpass en cadena
            dl=apf(r->ap[0][0],r->apcap,r->appos[0][0],(float)dl,(float)apg); dl=apf(r->ap[0][1],r->apcap,r->appos[0][1],(float)dl,(float)apg);
            dr=apf(r->ap[1][0],r->apcap,r->appos[1][0],(float)dr,(float)apg); dr=apf(r->ap[1][1],r->apcap,r->appos[1][1],(float)dr,(float)apg);
        }
        double wl=dl, wr=dr; r->v.proc(wl,wr,1.0);           // reverb 100%, mezclamos abajo
        wl=r->lpL.process(wl); wr=r->lpR.process(wr);
        // ANCHURA: mid/side del wet
        double mid=0.5*(wl+wr), side=0.5*(wl-wr)*(0.3+width*1.7);
        wl=mid+side; wr=mid-side;
        oL[i]=(float)(iL[i]*(1-mix)+wl*mix);
        oR[i]=(float)(iR[i]*(1-mix)+wr*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Modo","",0,M_NUM-1,1,0,MOD},
    {"Tama\xC3\xB1o","%",0,100,60,0,0},
    {"Decaimiento","%",0,100,55,0,0},
    {"Predelay","ms",0,200,20,0,0},
    {"Amortig.","%",0,100,45,0,0},
    {"Modulaci\xC3\xB3n","%",0,100,30,0,0},
    {"Mezcla","%",0,100,30,0,0},
    {"Difusi\xC3\xB3n","%",0,100,50,0,0},
    {"Anchura","%",0,100,70,0,0},
    {"Congelar","",0,F_NUM-1,0,0,FRZ},
};
static const NovaPlugDef g_def={
    "NovaRaum","NovaDAW","Fx|Reverb",
    {'N','v','R','a','u','m','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x20},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
