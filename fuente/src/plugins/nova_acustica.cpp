/* NovaAcustica - canal dedicado para GUITARRA ACUSTICA.
   Selector de estilo (presets) + cuerpo/brillo/presencia/comp/espacio/mezcla. */
#include "../nova_vst3plug.h"
#include "nova_strip.h"

enum { P_EST, P_CUERPO, P_BRILLO, P_PRES, P_COMP, P_ESP, P_MIX, P_N };
enum { S_RASG, S_PUNT, S_FING, S_BRILL, S_CAL, S_DIR, S_NUM };
static const char* const EST[]={"Rasgueo","Punteo","Fingerstyle","Brillante","C\xC3\xA1lido","Directo"};

struct Voz { double hp, boom, boomDb, presF, presDb, airDb, sat, cThr, cRat, verb; };
static const Voz V[S_NUM]={
    /* hp   boom boomDb presF presDb airDb sat  cThr cRat verb */
    {  85,  240, -3.0,  3200,  3.0,  4.0, 0.10,-20, 2.5, 0.22}, // Rasgueo
    {  95,  300, -2.0,  2600,  4.5,  3.0, 0.06,-22, 2.8, 0.12}, // Punteo
    {  75,  200, -1.5,  2200,  2.5,  3.5, 0.08,-24, 2.2, 0.18}, // Fingerstyle
    {  90,  260, -2.5,  4000,  4.0,  6.5, 0.07,-20, 2.5, 0.20}, // Brillante
    {  70,  180,  1.5,  1800,  1.5,  1.0, 0.12,-22, 2.3, 0.20}, // Calido
    {  80,  250, -1.0,  3000,  2.0,  2.5, 0.03,-26, 1.8, 0.08}, // Directo
};

struct Ac {
    double sr=48000;
    Biquad hpL,hpR, boomL,boomR, presL,presR, airL,airR;
    StripComp comp; StripVerb verb; StripAir air; NoiseGate gate; OverDrive od;
    int cur=-1;
};
static void* cr(){ Ac* a=new Ac(); return a; }
static void de(void* p){ Ac* a=(Ac*)p; a->verb.free_(); delete a; }
static void pr(void* p,double sr,int){ Ac* a=(Ac*)p; a->sr=sr>0?sr:48000; a->comp.prepare(a->sr); a->verb.prepare(a->sr); a->air.prepare(a->sr,9000); a->gate.prepare(a->sr); a->od.prepare(a->sr); a->cur=-1; }
static void rs(void* p){ Ac* a=(Ac*)p; a->hpL.reset();a->hpR.reset();a->boomL.reset();a->boomR.reset();a->presL.reset();a->presR.reset();a->airL.reset();a->airR.reset();a->comp.reset();a->air.reset(); a->cur=-1; }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off();
    Ac* a=(Ac*)vp; double sr=a->sr;
    int st=(int)(p[P_EST]+0.5); if(st<0)st=0; if(st>=S_NUM)st=S_NUM-1;
    const Voz& v=V[st];
    double cuerpo=p[P_CUERPO];                 // dB extra de cuerpo
    double brillo=p[P_BRILLO]*0.01, pres=p[P_PRES]*0.01, cmp=p[P_COMP]*0.01;
    double esp=p[P_ESP]*0.01, mix=p[P_MIX]*0.01;
    // coeficientes (a ritmo de bloque)
    a->hpL.setHighpass(sr,v.hp,0.7); a->hpR=a->hpL;
    a->boomL.setPeaking(sr,v.boom,1.0,v.boomDb+cuerpo); a->boomR=a->boomL;
    a->presL.setPeaking(sr,v.presF,0.9,v.presDb*pres*2.0); a->presR=a->presL;
    a->airL.setHighShelf(sr,10000,v.airDb*(0.4+brillo)); a->airR=a->airL;
    a->verb.setRoom(0.5,0.35);
    double satAmt=v.sat, verbMix=v.verb*esp*1.4;
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], dl=l, dr=r;
        double gg=a->gate.gain(0.5*(l+r)); l*=gg; r*=gg;    // puerta de ruido a la entrada
        l=a->hpL.process(l); r=a->hpR.process(r);
        l=a->boomL.process(l); r=a->boomR.process(r);
        l=a->presL.process(l); r=a->presR.process(r);
        if(satAmt>0.001){ double sd=1.0+satAmt*8.0, smk=1.0/tanh(sd>6?6:sd); a->od.proc(l,r,sd,smk); } // saturación 4x anti-alias
        double det=fmax(fabs(l),fabs(r));
        double g=a->comp.gain(det, v.cThr, 1.0+(v.cRat-1.0)*cmp, 12, 160);
        double mk=nova_db2lin(cmp*4.0);
        l*=g*mk; r*=g*mk;
        l=a->airL.process(l); r=a->airR.process(r);   // shelf de aire
        a->air.proc(l,r,brillo*0.5);                   // excitador de aire
        a->verb.proc(l,r,verbMix);
        oL[i]=(float)(dl*(1-mix)+l*mix);
        oR[i]=(float)(dr*(1-mix)+r*mix);
    }
}

static const NovaParamDef g_params[P_N]={
    {"Estilo","",0,S_NUM-1,0,0,EST},
    {"Cuerpo","dB",-6,6,0,0,0},
    {"Brillo","%",0,100,45,0,0},
    {"Presencia","%",0,100,50,0,0},
    {"Comp","%",0,100,40,0,0},
    {"Espacio","%",0,100,35,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaAcustica","NovaDAW","Fx|Guitar",
    {'N','v','A','c','u','s','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x11},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
