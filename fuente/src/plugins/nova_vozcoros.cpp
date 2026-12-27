/* NovaVozCoros - canal de SEGUNDA VOZ / COROS. Voz colocada "atras", con mas
   espacio, anchura estereo y presets de coro para cada tipo de voz. */
#include "../nova_vst3plug.h"
#include "nova_strip.h"

enum { P_VOZ, P_CUERPO, P_PRES, P_AIRE, P_DEESS, P_ESP, P_ANCHO, P_MIX, P_N };
enum { V_AIR, V_GRA, V_NAS, V_TEN, V_DOB, V_SUS, V_POT, V_NUM };
static const char* const VOZ[]={"Coro Aire","Coro Grave","Coro Nasal","Coro Tenor","Doblaje","Susurro","Potente"};

struct Perfil { double hp, nasF,nasDb, warmF,warmDb, presF,presDb, airDb, deess, verb, width; };
static const Perfil V[V_NUM]={
  /* hp  nasF nasDb warmF warmDb presF presDb airDb deess verb width */
  {100, 1000, 0.0, 180,  0.5, 4000, 2.0, 6.0, 0.5, 0.34, 1.4}, // Coro Aire
  { 90,  900,-1.0, 150, -1.0, 3600, 3.0, 3.5, 0.4, 0.30, 1.3}, // Coro Grave
  {100, 1000,-4.0, 180,  1.0, 3400, 1.5, 3.0, 0.5, 0.30, 1.3}, // Coro Nasal
  {110, 1100,-1.5, 200,  0.5, 2600,-2.0, 3.5, 0.6, 0.30, 1.3}, // Coro Tenor
  { 95, 1000, 0.0, 180,  1.0, 3200, 2.0, 3.0, 0.5, 0.18, 1.6}, // Doblaje (ancho)
  {120, 1000, 0.0, 220,  0.0, 5000, 2.5, 5.0, 0.3, 0.40, 1.2}, // Susurro
  { 90,  950,-1.0, 170,  1.0, 3200, 3.0, 3.0, 0.5, 0.26, 1.3}, // Potente
};

struct Vz {
    double sr=48000;
    Biquad hpL,hpR, nasL,nasR, warmL,warmR, presL,presR, airL,airR;
    StripDeEss deess; StripVerb verb; StripAir air; int cur=-1;
};
static void* cr(){ return new Vz(); }
static void de(void* p){ Vz* z=(Vz*)p; z->verb.free_(); delete z; }
static void pr(void* p,double sr,int){ Vz* z=(Vz*)p; z->sr=sr>0?sr:48000; z->verb.prepare(z->sr); z->air.prepare(z->sr,9000); z->deess.prepare(z->sr,6800); z->cur=-1; }
static void rs(void* p){ Vz* z=(Vz*)p; z->hpL.reset();z->hpR.reset();z->nasL.reset();z->nasR.reset();z->warmL.reset();z->warmR.reset();z->presL.reset();z->presR.reset();z->airL.reset();z->airR.reset();z->deess.reset();z->air.reset(); }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off();
    Vz* z=(Vz*)vp; double sr=z->sr;
    int vi=(int)(p[P_VOZ]+0.5); if(vi<0)vi=0; if(vi>=V_NUM)vi=V_NUM-1; const Perfil& v=V[vi];
    double cuerpo=p[P_CUERPO]*0.01, pres=p[P_PRES]*0.01, aire=p[P_AIRE]*0.01, deAmt=p[P_DEESS]*0.01;
    double esp=p[P_ESP]*0.01, ancho=p[P_ANCHO]*0.01, mix=p[P_MIX]*0.01;
    z->hpL.setHighpass(sr,v.hp,0.7); z->hpR=z->hpL;
    z->nasL.setPeaking(sr,v.nasF,1.4,v.nasDb); z->nasR=z->nasL;
    z->warmL.setLowShelf(sr,v.warmF,v.warmDb*(0.5+cuerpo)); z->warmR=z->warmL;
    z->presL.setPeaking(sr,v.presF,0.9,v.presDb*(0.4+pres*1.4)); z->presR=z->presL;
    z->airL.setHighShelf(sr,10000,v.airDb*(0.3+aire)); z->airR=z->airL;
    z->verb.setRoom(0.6,0.3);
    double width=v.width*(0.4+ancho*1.4);
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], dl=l, dr=r;
        l=z->hpL.process(l); r=z->hpR.process(r);
        l=z->nasL.process(l); r=z->nasR.process(r);
        z->deess.proc(l,r,-22,v.deess*(0.3+deAmt*1.4));
        l=z->warmL.process(l); r=z->warmR.process(r);
        l=z->presL.process(l); r=z->presR.process(r);
        l=z->airL.process(l); r=z->airR.process(r);
        z->air.proc(l,r,aire*0.5);
        z->verb.proc(l,r,v.verb*esp*1.7);
        // anchura estereo (M/S)
        double m=(l+r)*0.5, s=(l-r)*0.5*width;
        l=m+s; r=m-s;
        oL[i]=(float)(dl*(1-mix)+l*mix); oR[i]=(float)(dr*(1-mix)+r*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Voz","",0,V_NUM-1,0,0,VOZ},
    {"Cuerpo","%",0,100,50,0,0},
    {"Presencia","%",0,100,45,0,0},
    {"Aire","%",0,100,50,0,0},
    {"DeEss","%",0,100,45,0,0},
    {"Espacio","%",0,100,45,0,0},
    {"Ancho","%",0,100,55,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaVozCoros","NovaDAW","Fx|Vocal",
    {'N','v','V','o','z','C','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x15},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
