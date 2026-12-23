/* NovaVerb - reverb original de NovaDAW (8 peines + 4 allpass por canal, estilo Schroeder/Freeverb). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <stdlib.h>
#include <string.h>
#include <vector>

struct Comb {
    std::vector<float> buf; int idx=0; float store=0; float fb=0.5f, damp=0.5f;
    void init(int n){ buf.assign(n>1?n:1,0.f); idx=0; store=0; }
    inline float process(float x){
        float y=buf[idx];
        store=y*(1-damp)+store*damp;
        buf[idx]=x+store*fb;
        if(++idx>=(int)buf.size()) idx=0;
        return y;
    }
};
struct Allpass {
    std::vector<float> buf; int idx=0; float fb=0.5f;
    void init(int n){ buf.assign(n>1?n:1,0.f); idx=0; }
    inline float process(float x){
        float y=buf[idx];
        float out=-x+y;
        buf[idx]=x+y*fb;
        if(++idx>=(int)buf.size()) idx=0;
        return out;
    }
};
/* longitudes base (a 44.1k) escaladas al sr real */
static const int CT[8]={1116,1188,1277,1356,1422,1491,1557,1617};
static const int AT[4]={556,441,341,225};
static const int SPREAD=23;

struct Verb {
    double sr=48000;
    Comb cL[8],cR[8]; Allpass aL[4],aR[4];
    void build(double s){
        sr=s; double k=sr/44100.0;
        for(int i=0;i<8;i++){ cL[i].init((int)(CT[i]*k)); cR[i].init((int)((CT[i]+SPREAD)*k)); }
        for(int i=0;i<4;i++){ aL[i].init((int)(AT[i]*k)); aR[i].init((int)((AT[i]+SPREAD)*k)); aL[i].fb=0.5f; aR[i].fb=0.5f; }
    }
};
enum { P_SIZE,P_DAMP,P_WIDTH,P_MIX,P_N };

static void* v_create(){ Verb* v=new Verb(); v->build(48000); return v; }
static void  v_destroy(void* p){ delete (Verb*)p; }
static void  v_prepare(void* p,double sr,int){ ((Verb*)p)->build(sr>0?sr:48000); }
static void  v_reset(void* p){ Verb* v=(Verb*)p;
    for(int i=0;i<8;i++){ memset(v->cL[i].buf.data(),0,v->cL[i].buf.size()*4); memset(v->cR[i].buf.data(),0,v->cR[i].buf.size()*4); v->cL[i].store=v->cR[i].store=0; }
    for(int i=0;i<4;i++){ memset(v->aL[i].buf.data(),0,v->aL[i].buf.size()*4); memset(v->aR[i].buf.data(),0,v->aR[i].buf.size()*4); } }

static void v_process(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* pr){
    nova_denormals_off();
    Verb* v=(Verb*)vp;
    float room=0.7f+0.28f*(float)pr[P_SIZE];     /* feedback de los peines */
    float damp=(float)pr[P_DAMP];
    float width=(float)pr[P_WIDTH];
    float mix=(float)(pr[P_MIX]*0.01); if(mix<0)mix=0; if(mix>1)mix=1;
    for(int i=0;i<8;i++){ v->cL[i].fb=room; v->cR[i].fb=room; v->cL[i].damp=damp; v->cR[i].damp=damp; }
    for(int i=0;i<n;i++){
        float in=(iL[i]+iR[i])*0.5f*0.3f;
        float wl=0,wr=0;
        for(int c=0;c<8;c++){ wl+=v->cL[c].process(in); wr+=v->cR[c].process(in); }
        for(int a=0;a<4;a++){ wl=v->aL[a].process(wl); wr=v->aR[a].process(wr); }
        /* ancho estereo */
        float ml=wl*(0.5f+0.5f*width)+wr*(0.5f-0.5f*width);
        float mr=wr*(0.5f+0.5f*width)+wl*(0.5f-0.5f*width);
        oL[i]=iL[i]*(1-mix)+ml*mix;
        oR[i]=iR[i]*(1-mix)+mr*mix;
    }
}

static const NovaParamDef g_params[P_N]={
    {"Tamaño","",0,1,0.6,0},
    {"Amortig.","",0,1,0.5,0},
    {"Anchura","",0,1,1.0,0},
    {"Mezcla","%",0,100,30,0},
};
static const NovaPlugDef g_def={
    "NovaVerb","NovaDAW","Fx|Reverb",
    {'N','v','V','r','b','0','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x03},
    P_N, g_params,
    v_create,v_destroy,v_prepare,v_reset,v_process
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
