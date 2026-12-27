/* NovaEQGrafico - ecualizador parametrico de 6 bandas con grafica de respuesta
   (estilo Waves). Cada banda: Tipo + Frecuencia + Ganancia + Q. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"

#define NB 6
enum { T_OFF, T_HP, T_LOSH, T_BELL, T_HISH, T_LP, T_NUM };
static const char* const TIPO[]={"Off","Paso Alto","Shelf Bajo","Campana","Shelf Alto","Paso Bajo"};

/* parametros: por banda {Tipo,Frec,Gan,Q}, luego Salida */
enum { PB=4 };                 // params por banda
#define P_SAL (NB*PB)
#define P_N   (NB*PB+1)

struct Eq { double sr=48000; Biquad bL[NB], bR[NB];
           double sf[NB], sg[NB], sq[NB]; double sout; bool init; };
static void* cr(){ Eq* e=new Eq(); e->init=false; e->sout=1.0; return e; }
static void de(void* p){ delete (Eq*)p; }
static void pr(void* p,double sr,int){ Eq* e=(Eq*)p; e->sr=sr>0?sr:48000; e->init=false; for(int b=0;b<NB;b++){ e->bL[b].reset(); e->bR[b].reset(); } }
static void rs(void* p){ Eq* e=(Eq*)p; e->init=false; for(int b=0;b<NB;b++){ e->bL[b].reset(); e->bR[b].reset(); } }

static void setband(Biquad& bq,double sr,int tipo,double f,double g,double q){
    switch(tipo){
        case T_HP:   bq.setHighpass(sr,f,q); break;
        case T_LOSH: bq.setLowShelf(sr,f,g); break;
        case T_BELL: bq.setPeaking(sr,f,q,g); break;
        case T_HISH: bq.setHighShelf(sr,f,g); break;
        case T_LP:   bq.setLowpass(sr,f,q); break;
        default:     bq.b0=1;bq.b1=0;bq.b2=0;bq.a1=0;bq.a2=0; break; // Off = passthrough
    }
}
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off();
    Eq* e=(Eq*)vp; double sr=e->sr;
    // suavizado de parametros (evita zipper al automatizar o arrastrar nodos):
    // la primera pasada salta directa al valor; despues converge en pocos bloques.
    double sm = e->init ? 0.25 : 1.0;
    int tipo[NB];
    for(int b=0;b<NB;b++){
        int t=(int)(p[b*PB+0]+0.5); if(t<0)t=0; if(t>=T_NUM)t=T_NUM-1; tipo[b]=t;
        double f=p[b*PB+1], g=p[b*PB+2], q=p[b*PB+3];
        e->sf[b]+=(f-e->sf[b])*sm; e->sg[b]+=(g-e->sg[b])*sm; e->sq[b]+=(q-e->sq[b])*sm;
        setband(e->bL[b],sr,t,e->sf[b],e->sg[b],e->sq[b]); e->bR[b]=e->bL[b];
    }
    double outT=nova_db2lin(p[P_SAL]); e->sout+=(outT-e->sout)*sm; double out=e->sout;
    e->init=true;
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i];
        for(int b=0;b<NB;b++){ if(tipo[b]!=T_OFF){ l=e->bL[b].process(l); r=e->bR[b].process(r); } }
        oL[i]=(float)(l*out); oR[i]=(float)(r*out);
    }
}

/* defaults: banda1 shelf bajo, 2-3 campanas, 4 shelf alto, 0 y 5 (HP/LP) apagados */
static const NovaParamDef g_params[P_N]={
  {"B1 Tipo","",0,T_NUM-1,T_HP,  0,TIPO},{"B1 Frec","Hz",20,20000,40,  1,0},{"B1 Gan","dB",-18,18,0,0,0},{"B1 Q","",0.3,8,0.7,0,0},
  {"B2 Tipo","",0,T_NUM-1,T_LOSH,0,TIPO},{"B2 Frec","Hz",20,20000,120, 1,0},{"B2 Gan","dB",-18,18,0,0,0},{"B2 Q","",0.3,8,0.7,0,0},
  {"B3 Tipo","",0,T_NUM-1,T_BELL,0,TIPO},{"B3 Frec","Hz",20,20000,500, 1,0},{"B3 Gan","dB",-18,18,0,0,0},{"B3 Q","",0.3,8,1.0,0,0},
  {"B4 Tipo","",0,T_NUM-1,T_BELL,0,TIPO},{"B4 Frec","Hz",20,20000,2500,1,0},{"B4 Gan","dB",-18,18,0,0,0},{"B4 Q","",0.3,8,1.0,0,0},
  {"B5 Tipo","",0,T_NUM-1,T_HISH,0,TIPO},{"B5 Frec","Hz",20,20000,8000,1,0},{"B5 Gan","dB",-18,18,0,0,0},{"B5 Q","",0.3,8,0.7,0,0},
  {"B6 Tipo","",0,T_NUM-1,T_LP,  0,TIPO},{"B6 Frec","Hz",20,20000,16000,1,0},{"B6 Gan","dB",-18,18,0,0,0},{"B6 Q","",0.3,8,0.7,0,0},
  {"Salida","dB",-24,24,0,0,0},
};
static const NovaPlugDef g_def={
    "NovaEQGrafico","NovaDAW","Fx|EQ",
    {'N','v','E','Q','G','r','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x16},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
