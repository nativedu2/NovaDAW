/* NovaElectrica - canal dedicado para GUITARRA ELECTRICA (drive + ampli + pantalla). */
#include "../nova_vst3plug.h"
#include "nova_strip.h"

enum { P_EST, P_DRIVE, P_TONO, P_PRES, P_CUERPO, P_ESP, P_MIX, P_N };
enum { S_LIMP, S_CRUN, S_LEAD, S_BLU, S_FUNK, S_MET, S_NUM };
static const char* const EST[]={"Limpio","Crunch","Lead","Blues","Funk","Metal"};

struct Voz { double drive, preF,preDb, midF,midDb, cab, presDb, cThr,cRat, verb, low; };
static const Voz V[S_NUM]={
    /* drive preF preDb midF midDb cab   presDb cThr cRat verb low */
    { 0.08,  120, 1.0, 800,  1.0, 6500, 3.0, -18, 3.0, 0.14, 0 },  // Limpio
    { 0.35,  110, 0.0, 900,  3.0, 5200, 3.5, -20, 2.8, 0.12, 1 },  // Crunch
    { 0.60,  120, 0.0, 1000, 5.0, 5000, 4.0, -24, 4.0, 0.22, 1 },  // Lead
    { 0.28,  100, 1.5, 700,  2.0, 4800, 2.5, -20, 2.5, 0.16, 2 },  // Blues
    { 0.10,  130, 0.0, 1200, 1.0, 6800, 3.5, -16, 3.5, 0.08, -2}, // Funk
    { 0.75,   90,-1.0, 650, -4.0, 4200, 4.5, -26, 3.0, 0.14, 3 },  // Metal (mid-scoop)
};

struct El {
    double sr=48000;
    Biquad preL,preR, midL,midR, presL,presR, cabL,cabR, lowL,lowR;
    StripComp comp; StripVerb verb; NoiseGate gate; OverDrive od; OutLimiter lim; int cur=-1;
};
static void* cr(){ return new El(); }
static void de(void* p){ El* e=(El*)p; e->verb.free_(); delete e; }
static void pr(void* p,double sr,int){ El* e=(El*)p; e->sr=sr>0?sr:48000; e->comp.prepare(e->sr); e->verb.prepare(e->sr); e->gate.prepare(e->sr); e->od.prepare(e->sr); e->lim.prepare(e->sr); e->cur=-1; }
static void rs(void* p){ El* e=(El*)p; e->preL.reset();e->preR.reset();e->midL.reset();e->midR.reset();e->presL.reset();e->presR.reset();e->cabL.reset();e->cabR.reset();e->lowL.reset();e->lowR.reset();e->comp.reset(); }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off();
    El* e=(El*)vp; double sr=e->sr;
    int st=(int)(p[P_EST]+0.5); if(st<0)st=0; if(st>=S_NUM)st=S_NUM-1; const Voz& v=V[st];
    double drive=v.drive*(0.3+p[P_DRIVE]*0.014);        // 0..100 -> escala
    double tono=(p[P_TONO]-50)*0.12;                    // -6..+6 dB tilt
    double pres=p[P_PRES]*0.01, cuerpo=p[P_CUERPO]*0.01, esp=p[P_ESP]*0.01, mix=p[P_MIX]*0.01;
    e->preL.setPeaking(sr,v.preF,0.8,v.preDb+v.low*cuerpo*2.0); e->preR=e->preL;
    e->midL.setPeaking(sr,v.midF,0.8,v.midDb); e->midR=e->midL;
    e->presL.setHighShelf(sr,3200,v.presDb*(0.5+pres)+tono); e->presR=e->presL;
    e->cabL.setLowpass(sr,v.cab,0.9); e->cabR=e->cabL;
    e->lowL.setHighpass(sr,80,0.7); e->lowR=e->lowL;
    e->verb.setRoom(0.45,0.4);
    double g_in=1.0+drive*6.0, mkd=1.0/(1.0+drive*2.5);
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], dl=l, dr=r;
        double gg=e->gate.gain(0.5*(l+r)); l*=gg; r*=gg;   // puerta de ruido a la entrada
        l=e->lowL.process(l); r=e->lowR.process(r);
        l=e->preL.process(l); r=e->preR.process(r);
        e->od.proc(l,r,g_in,mkd);                        // drive de ampli (4x, anti-alias)
        l=e->midL.process(l); r=e->midR.process(r);
        l=e->cabL.process(l); r=e->cabR.process(r);     // pantalla (cab)
        l=e->presL.process(l); r=e->presR.process(r);
        double det=fmax(fabs(l),fabs(r));
        double g=e->comp.gain(det, v.cThr, v.cRat, 8, 140);
        l*=g; r*=g;
        e->verb.proc(l,r,v.verb*esp*1.6);
        double ol=dl*(1-mix)+l*mix, orr=dr*(1-mix)+r*mix; e->lim.proc(ol,orr); oL[i]=(float)ol; oR[i]=(float)orr;
    }
}
static const NovaParamDef g_params[P_N]={
    {"Estilo","",0,S_NUM-1,0,0,EST},
    {"Drive","%",0,100,40,0,0},
    {"Tono","%",0,100,50,0,0},
    {"Presencia","%",0,100,50,0,0},
    {"Cuerpo","%",0,100,50,0,0},
    {"Espacio","%",0,100,30,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaElectrica","NovaDAW","Fx|Guitar",
    {'N','v','E','l','e','c','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x12},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
