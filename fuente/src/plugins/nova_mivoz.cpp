/* NovaMiVoz - canal dedicado a una voz OSCURA y RETUMBANTE (resonancia ~105 Hz,
   poca presencia y aire). Trae ya la correccion integrada: paso-alto, corte del
   retumbe y del barro, compresion, presencia, aire, de-esser y puerta de ruido.
   Carácter seleccionable + macros musicales. Sonido limpio (sin aliasing). */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include "nova_strip.h"
#include <math.h>
enum { P_CAR, P_GRAVES, P_PRES, P_AIRE, P_DEESS, P_COMP, P_MIX, P_N };
enum { C_NAT, C_BRI, C_RAD, C_CAL, C_NUM };
static const char* const CAR[]={"Natural","Brillante","Radio","C\xC3\xA1lida"};

struct MV { double sr=48000; Biquad hpL,hpR, boomL,boomR, mudL,mudR, presL,presR, airL,airR, lpL,lpR;
            StripComp comp; StripDeEss de; NoiseGate gate;  OutLimiter lim; };
static void* cr(){ return new MV(); }
static void de_(void* p){ delete (MV*)p; }
static void pr(void* p,double sr,int){ MV* m=(MV*)p; m->sr=sr>0?sr:48000; m->comp.prepare(m->sr); m->de.prepare(m->sr,6500); m->gate.prepare(m->sr); m->lim.prepare(m->sr); }
static void rs(void* p){ MV* m=(MV*)p; m->comp.gr=1; m->de.reset(); m->gate.reset(); }
static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); MV* m=(MV*)vp; double sr=m->sr;
    int c=(int)(p[P_CAR]+0.5); if(c<0)c=0; if(c>=C_NUM)c=C_NUM-1;
    double graves=p[P_GRAVES]*0.01, pres=p[P_PRES]*0.01, aire=p[P_AIRE]*0.01, deess=p[P_DEESS]*0.01, cmp=p[P_COMP]*0.01, mix=p[P_MIX]*0.01;
    // carácter -> desplazamientos
    double hp   = (c==C_RAD?120:(c==C_CAL?70:90));
    double presAdd=(c==C_BRI?2.0:(c==C_RAD?1.5:0.0));
    double airAdd =(c==C_BRI?2.0:(c==C_CAL?-2.0:0.0));
    double lpf    =(c==C_RAD?12000:19000);
    m->hpL.setHighpass(sr,hp,0.7); m->hpR=m->hpL;
    m->boomL.setPeaking(sr,105,1.4,-3.0); m->boomR=m->boomL;                 // corte fijo del retumbe
    m->mudL.setLowShelf(sr,170, -4.0+graves*7.0); m->mudR=m->mudL;           // graves: de -4 a +3 dB
    m->presL.setPeaking(sr,3200,1.2, pres*6.0+presAdd); m->presR=m->presL;   // presencia
    m->airL.setHighShelf(sr,11000, aire*8.0+airAdd); m->airR=m->airL;        // aire
    m->lpL.setLowpass(sr,lpf); m->lpR=m->lpL;
    double mk=nova_db2lin(cmp*5.0);
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], dl=l, dr=r;
        double gg=m->gate.gain(0.5*(l+r)); l*=gg; r*=gg;       // puerta de ruido
        l=m->hpL.process(l); r=m->hpR.process(r);
        l=m->boomL.process(l); r=m->boomR.process(r);
        l=m->mudL.process(l); r=m->mudR.process(r);
        double det=fmax(fabs(l),fabs(r));
        double g=m->comp.gain(det, -22.0, 1.0+cmp*3.0, 10, 140); l*=g*mk; r*=g*mk;
        l=m->presL.process(l); r=m->presR.process(r);
        l=m->airL.process(l); r=m->airR.process(r);
        m->de.proc(l,r,-24.0,deess);                           // de-esser
        l=m->lpL.process(l); r=m->lpR.process(r);
        double ol=dl*(1-mix)+l*mix, orr=dr*(1-mix)+r*mix; m->lim.proc(ol,orr); oL[i]=(float)ol; oR[i]=(float)orr;
    }
}
static const NovaParamDef g_params[P_N]={
    {"Car\xC3\xA1cter","",0,C_NUM-1,0,0,CAR},
    {"Graves","%",0,100,30,0,0},
    {"Presencia","%",0,100,55,0,0},
    {"Aire","%",0,100,55,0,0},
    {"DeEss","%",0,100,45,0,0},
    {"Comp","%",0,100,50,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaMiVoz","NovaDAW","Fx|Channel",
    {'N','v','M','V','o','z','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x28},
    P_N,g_params, cr,de_,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
