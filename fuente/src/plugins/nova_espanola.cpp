/* NovaEspanola - canal dedicado para GUITARRA ESPANOLA / FLAMENCA (nylon).
   Enfasis de ataque para picado/rasgueo, cuerpo calido y presencia de uñas. */
#include "../nova_vst3plug.h"
#include "nova_strip.h"

enum { P_EST, P_CUERPO, P_ATAQUE, P_BRILLO, P_PRES, P_ESP, P_MIX, P_N };
enum { S_RASG, S_PUNT, S_PICA, S_TREM, S_CAL, S_BRILL, S_NUM };
static const char* const EST[]={"Rasgueo","Punteo","Picado","Tr\xC3\xA9molo","C\xC3\xA1lido","Brillante"};

struct Voz { double hp, warmF,warmDb, presF,presDb, airDb, atk, verb; };
static const Voz V[S_NUM]={
    /* hp  warmF warmDb presF presDb airDb atk  verb */
    { 80,  220,  2.0,  3400, 3.0,  2.5, 0.5, 0.22}, // Rasgueo
    { 90,  240,  1.5,  2800, 4.0,  2.0, 0.3, 0.14}, // Punteo
    { 95,  260,  1.0,  3800, 4.5,  3.0, 0.9, 0.12}, // Picado (ataque fuerte)
    { 85,  230,  2.5,  3000, 2.5,  2.0, 0.2, 0.26}, // Tremolo (mas espacio)
    { 70,  200,  3.5,  2200, 1.5,  0.5, 0.2, 0.20}, // Calido
    { 85,  240,  1.0,  4200, 4.0,  5.0, 0.5, 0.18}, // Brillante
};

struct Es {
    double sr=48000;
    Biquad hpL,hpR, warmL,warmR, presL,presR, airL,airR;
    double envFastL=0,envSlowL=0,envFastR=0,envSlowR=0;
    StripVerb verb; StripAir air; NoiseGate gate; int cur=-1;
};
static void* cr(){ return new Es(); }
static void de(void* p){ Es* e=(Es*)p; e->verb.free_(); delete e; }
static void pr(void* p,double sr,int){ Es* e=(Es*)p; e->sr=sr>0?sr:48000; e->verb.prepare(e->sr); e->air.prepare(e->sr,8500); e->gate.prepare(e->sr); e->cur=-1; }
static void rs(void* p){ Es* e=(Es*)p; e->hpL.reset();e->hpR.reset();e->warmL.reset();e->warmR.reset();e->presL.reset();e->presR.reset();e->airL.reset();e->airR.reset();e->air.reset(); e->envFastL=e->envSlowL=e->envFastR=e->envSlowR=0; }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off();
    Es* e=(Es*)vp; double sr=e->sr;
    int st=(int)(p[P_EST]+0.5); if(st<0)st=0; if(st>=S_NUM)st=S_NUM-1; const Voz& v=V[st];
    double cuerpo=p[P_CUERPO]*0.01, ataque=p[P_ATAQUE]*0.01, brillo=p[P_BRILLO]*0.01, pres=p[P_PRES]*0.01;
    double esp=p[P_ESP]*0.01, mix=p[P_MIX]*0.01;
    e->hpL.setHighpass(sr,v.hp,0.7); e->hpR=e->hpL;
    e->warmL.setLowShelf(sr,v.warmF,v.warmDb*(0.5+cuerpo)); e->warmR=e->warmL;
    e->presL.setPeaking(sr,v.presF,0.9,v.presDb*(0.4+pres*1.4)); e->presR=e->presL;
    e->airL.setHighShelf(sr,11000,v.airDb*(0.3+brillo)); e->airR=e->airL;
    e->verb.setRoom(0.52,0.3);
    double aFast=exp(-1.0/(0.0008*sr)), aSlow=exp(-1.0/(0.030*sr));   // 0.8ms / 30ms
    double atkAmt=v.atk*(0.3+ataque*1.6);
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], dl=l, dr=r;
        double gg=e->gate.gain(0.5*(l+r)); l*=gg; r*=gg;    // puerta de ruido a la entrada
        l=e->hpL.process(l); r=e->hpR.process(r);
        l=e->warmL.process(l); r=e->warmR.process(r);
        // transient shaper: realza el ataque (fast-slow)
        double al=fabs(l); e->envFastL=(al>e->envFastL)?al:aFast*e->envFastL+(1-aFast)*al;
        e->envSlowL=aSlow*e->envSlowL+(1-aSlow)*al;
        double tL=e->envFastL-e->envSlowL; if(tL<0)tL=0;
        l += (l>=0?1:-1)*tL*atkAmt*1.5;
        double ar=fabs(r); e->envFastR=(ar>e->envFastR)?ar:aFast*e->envFastR+(1-aFast)*ar;
        e->envSlowR=aSlow*e->envSlowR+(1-aSlow)*ar;
        double tR=e->envFastR-e->envSlowR; if(tR<0)tR=0;
        r += (r>=0?1:-1)*tR*atkAmt*1.5;
        l=e->presL.process(l); r=e->presR.process(r);
        l=e->airL.process(l); r=e->airR.process(r);
        e->air.proc(l,r,brillo*0.4);
        e->verb.proc(l,r,v.verb*esp*1.5);
        oL[i]=(float)(dl*(1-mix)+l*mix); oR[i]=(float)(dr*(1-mix)+r*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Estilo","",0,S_NUM-1,0,0,EST},
    {"Cuerpo","%",0,100,50,0,0},
    {"Ataque","%",0,100,50,0,0},
    {"Brillo","%",0,100,45,0,0},
    {"Presencia","%",0,100,50,0,0},
    {"Espacio","%",0,100,35,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaEspanola","NovaDAW","Fx|Guitar",
    {'N','v','E','s','p','a','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x13},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
