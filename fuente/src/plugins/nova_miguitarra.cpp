/* NovaMiGuitarra - canal dedicado a una guitarra OSCURA y muy DINAMICA
   (resonancia de caja ~410 Hz, crest alto, poco aire). Trae integrada la
   correccion: paso-alto, corte de la caja a 410 Hz y del barro, compresion
   para domar la dinamica, presencia, aire y un drive opcional con
   sobremuestreo (sin aliasing), mas puerta de ruido. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include "nova_strip.h"
#include <math.h>
enum { P_EST, P_CUERPO, P_PRES, P_AIRE, P_DRIVE, P_COMP, P_MIX, P_N };
enum { E_LIMP, E_BRI, E_CAL, E_DIR, E_NUM };
static const char* const EST[]={"Limpia","Brillante","C\xC3\xA1lida","Directa"};

struct MG { double sr=48000; Biquad hpL,hpR, cajaL,cajaR, mudL,mudR, presL,presR, airL,airR, lpL,lpR;
            StripComp comp; NoiseGate gate; OverDrive od; StripVerb verb;  OutLimiter lim; };
static void* cr(){ MG* g=new MG(); g->verb.prepare(48000); return g; }
static void de_(void* p){ MG* g=(MG*)p; g->verb.free_(); delete g; }
static void pr(void* p,double sr,int){ MG* g=(MG*)p; g->sr=sr>0?sr:48000; g->comp.prepare(g->sr); g->gate.prepare(g->sr); g->od.prepare(g->sr); g->lim.prepare(g->sr); g->verb.free_(); g->verb.prepare(g->sr); }
static void rs(void* p){ MG* g=(MG*)p; g->comp.gr=1; g->gate.reset(); g->od.reset(); }
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); MG* g=(MG*)vp; double sr=g->sr;
    int e=(int)(p[P_EST]+0.5); if(e<0)e=0; if(e>=E_NUM)e=E_NUM-1;
    double cuerpo=p[P_CUERPO]*0.01, pres=p[P_PRES]*0.01, aire=p[P_AIRE]*0.01, drive=p[P_DRIVE]*0.01, cmp=p[P_COMP]*0.01, mix=p[P_MIX]*0.01;
    double hp=(e==E_DIR?95:85);
    double presAdd=(e==E_BRI?2.0:(e==E_DIR?1.0:0.0));
    double airAdd =(e==E_BRI?1.5:(e==E_CAL?-2.0:0.0));
    double lpf=(e==E_CAL?9000:16000);
    g->hpL.setHighpass(sr,hp,0.7); g->hpR=g->hpL;
    g->cajaL.setPeaking(sr,185,1.5,-4.0); g->cajaR=g->cajaL;                  // corte del retumbe de caja (~182 Hz)
    g->mudL.setLowShelf(sr,320,-3.0+cuerpo*5.0); g->mudR=g->mudL;            // cuerpo (medios-graves): -3..+2 dB
    g->presL.setPeaking(sr,2900,1.1,pres*5.0+presAdd); g->presR=g->presL;    // presencia (moderada)
    g->airL.setHighShelf(sr,10000,aire*3.5+airAdd); g->airR=g->airL;         // aire suave (esta guitarra arriba solo tiene ruido)
    // tope de agudos para no amplificar el siseo; mas abierto cuanto mas "aire" pidas
    double lpf2 = fmin(lpf, 11000.0 + aire*5000.0); g->lpL.setLowpass(sr,lpf2); g->lpR=g->lpL;
    g->verb.setRoom(0.4,0.4);
    double g_in=1.0+drive*5.0, mkd=1.0/(1.0+drive*2.0);
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], dl=l, dr=r;
        double gg=g->gate.gain(0.5*(l+r)); l*=gg; r*=gg;       // puerta de ruido
        l=g->hpL.process(l); r=g->hpR.process(r);
        l=g->cajaL.process(l); r=g->cajaR.process(r);
        l=g->mudL.process(l); r=g->mudR.process(r);
        double det=fmax(fabs(l),fabs(r));
        double gc=g->comp.gain(det, -24.0, 1.0+cmp*4.0, 20, 150); l*=gc; r*=gc;
        if(drive>0.001) g->od.proc(l,r,g_in,mkd);              // drive opcional (4x anti-alias)
        l=g->presL.process(l); r=g->presR.process(r);
        l=g->airL.process(l); r=g->airR.process(r);
        l=g->lpL.process(l); r=g->lpR.process(r);
        double ol=dl*(1-mix)+l*mix, orr=dr*(1-mix)+r*mix; g->lim.proc(ol,orr); oL[i]=(float)ol; oR[i]=(float)orr;
    }
}
static const NovaParamDef g_params[P_N]={
    {"Estilo","",0,E_NUM-1,0,0,EST},
    {"Cuerpo","%",0,100,50,0,0},
    {"Presencia","%",0,100,55,0,0},
    {"Aire","%",0,100,55,0,0},
    {"Drive","%",0,100,0,0,0},
    {"Comp","%",0,100,50,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaMiGuitarra","NovaDAW","Fx|Channel",
    {'N','v','M','G','t','r','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x29},
    P_N,g_params, cr,de_,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
