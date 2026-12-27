/* NovaVozLead - canal de VOZ PRINCIPAL. Selector de tipo de voz (nasal, grave,
   tenor, aire, radio, potente, suave) + de-esser, EQ, compresor y espacio. */
#include "../nova_vst3plug.h"
#include "nova_strip.h"

enum { P_VOZ, P_CUERPO, P_PRES, P_AIRE, P_DEESS, P_COMP, P_ESP, P_MIX, P_N };
enum { V_NAS, V_GRA, V_TEN, V_AIR, V_RAD, V_POT, V_SUA, V_NUM };
static const char* const VOZ[]={"Nasal","Grave","Tenor","Aire","Radio","Potente","Suave"};

struct Perfil {
    double hp, lp;            // paso alto / paso bajo (lp=0 -> sin)
    double nasF, nasDb;       // notch nasal (dB negativos)
    double warmF, warmDb;     // cuerpo
    double presF, presDb;     // presencia
    double airDb;             // aire
    double cThr, cRat;        // compresor
    double deessF, deess;     // de-esser
    double verb;
};
static const Perfil V[V_NUM]={
  /* hp  lp    nasF nasDb warmF warmDb presF presDb airDb cThr cRat deessF deess verb */
  { 90,  0,    1000,-4.0, 180,  1.5,  3500, 3.0,  2.5, -20, 2.5, 6500, 0.5, 0.12}, // Nasal
  { 80,  0,    900, -1.0, 150, -1.5,  3800, 4.5,  3.5, -20, 2.8, 6500, 0.4, 0.12}, // Grave
  {100,  0,    1100,-1.5, 200,  1.0,  2600,-2.0,  3.0, -22, 2.5, 7000, 0.6, 0.12}, // Tenor (doma dureza)
  { 90,  0,    1000, 0.0, 180,  1.0,  4000, 3.0,  6.5, -22, 2.3, 7000, 0.6, 0.14}, // Aire
  {220, 3400, 1000, 0.0, 700,  3.0,  2000, 4.0,  0.0, -16, 4.0, 6000, 0.3, 0.06}, // Radio (telefono)
  { 85,  0,    950, -1.0, 170,  1.5,  3200, 3.5,  3.0, -24, 4.0, 6500, 0.5, 0.14}, // Potente
  { 80,  0,    950, -1.0, 160,  2.0,  2800, 1.5,  2.0, -24, 2.0, 7000, 0.4, 0.18}, // Suave
};

struct Vz {
    double sr=48000;
    Biquad hpL,hpR, lpL,lpR, nasL,nasR, warmL,warmR, presL,presR, airL,airR;
    StripComp comp; StripDeEss deess; StripVerb verb; StripAir air; int cur=-1;
};
static void* cr(){ return new Vz(); }
static void de(void* p){ Vz* z=(Vz*)p; z->verb.free_(); delete z; }
static void pr(void* p,double sr,int){ Vz* z=(Vz*)p; z->sr=sr>0?sr:48000; z->comp.prepare(z->sr); z->verb.prepare(z->sr); z->air.prepare(z->sr,9000); z->deess.prepare(z->sr,6500); z->cur=-1; }
static void rs(void* p){ Vz* z=(Vz*)p; z->hpL.reset();z->hpR.reset();z->lpL.reset();z->lpR.reset();z->nasL.reset();z->nasR.reset();z->warmL.reset();z->warmR.reset();z->presL.reset();z->presR.reset();z->airL.reset();z->airR.reset();z->comp.reset();z->deess.reset();z->air.reset(); }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off();
    Vz* z=(Vz*)vp; double sr=z->sr;
    int vi=(int)(p[P_VOZ]+0.5); if(vi<0)vi=0; if(vi>=V_NUM)vi=V_NUM-1; const Perfil& v=V[vi];
    double cuerpo=p[P_CUERPO]*0.01, pres=p[P_PRES]*0.01, aire=p[P_AIRE]*0.01;
    double deAmt=p[P_DEESS]*0.01, cmp=p[P_COMP]*0.01, esp=p[P_ESP]*0.01, mix=p[P_MIX]*0.01;
    z->hpL.setHighpass(sr,v.hp,0.7); z->hpR=z->hpL;
    bool useLp=v.lp>0; if(useLp){ z->lpL.setLowpass(sr,v.lp,0.7); z->lpR=z->lpL; }
    z->nasL.setPeaking(sr,v.nasF,1.4,v.nasDb); z->nasR=z->nasL;
    z->warmL.setLowShelf(sr,v.warmF,v.warmDb*(0.5+cuerpo)); z->warmR=z->warmL;
    z->presL.setPeaking(sr,v.presF,0.9,v.presDb*(0.4+pres*1.4)); z->presR=z->presL;
    z->airL.setHighShelf(sr,10000,v.airDb*(0.3+aire)); z->airR=z->airL;
    z->verb.setRoom(0.5,0.35);
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], dl=l, dr=r;
        l=z->hpL.process(l); r=z->hpR.process(r);
        if(useLp){ l=z->lpL.process(l); r=z->lpR.process(r); }
        l=z->nasL.process(l); r=z->nasR.process(r);          // control nasal
        z->deess.proc(l,r,-22,v.deess*(0.3+deAmt*1.4));      // de-esser
        l=z->warmL.process(l); r=z->warmR.process(r);
        l=z->presL.process(l); r=z->presR.process(r);
        double det=fmax(fabs(l),fabs(r));
        double g=z->comp.gain(det, v.cThr, 1.0+(v.cRat-1.0)*(0.3+cmp), 6, 120);
        double mk=nova_db2lin(cmp*5.0);
        l*=g*mk; r*=g*mk;
        l=z->airL.process(l); r=z->airR.process(r);
        z->air.proc(l,r,aire*0.5);
        z->verb.proc(l,r,v.verb*esp*1.6);
        oL[i]=(float)(dl*(1-mix)+l*mix); oR[i]=(float)(dr*(1-mix)+r*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Voz","",0,V_NUM-1,0,0,VOZ},
    {"Cuerpo","%",0,100,50,0,0},
    {"Presencia","%",0,100,50,0,0},
    {"Aire","%",0,100,45,0,0},
    {"DeEss","%",0,100,45,0,0},
    {"Comp","%",0,100,50,0,0},
    {"Espacio","%",0,100,30,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaVozLead","NovaDAW","Fx|Vocal",
    {'N','v','V','o','z','L','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x14},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
