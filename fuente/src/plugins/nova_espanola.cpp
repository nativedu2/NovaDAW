/* NovaEspanola - canal dedicado para GUITARRA ESPANOLA / FLAMENCA (nylon).
   AFINADO para la guitarra de referencia 01_GUITARRA_BASE: resonancia de caja
   ~182 Hz, medios ahuecados y agudos que caen pronto; suelo de ruido ~-46 dBFS.
   Cadena LIMPIA (sin aliasing): expansor/puerta ajustable, EQ por bandas,
   realce de ataque (uñas), compresion, saturacion de madera a 4x, aire y reverb.
   Muchos parametros y muchos presets de estilo. */
#include "../nova_vst3plug.h"
#include "nova_strip.h"

enum { P_EST, P_PUERTA, P_RUIDO, P_HP, P_LPF, P_CAJA, P_CUERPO, P_CALIDEZ, P_DEF,
       P_ATAQUE, P_UNAS, P_PRES, P_BRILLO, P_AIRE, P_COMP, P_MADERA,
       P_ESPACIO, P_TAMANO, P_ANCHO, P_SALIDA, P_MIX, P_N };

/* --------- MUCHOS PRESETS DE ESTILO ---------
   Cada voz fija el CARACTER base (frecuencias y dB de referencia); los mandos
   escalan/ajustan ese caracter. Afinado a la caja de esta guitarra (caja~182Hz). */
enum { S_NAT, S_CLAS, S_FLAM, S_RUMBA, S_BOLERO, S_COPLA, S_BULERIA, S_SEVIL,
       S_TREMOLO, S_PUNTEO, S_RASGUEO, S_PICADO, S_CONCIERTO, S_CALIDO,
       S_BRILLANTE, S_INTIMA, S_MODERNA, S_CERCANA, S_NUM };
static const char* const EST[]={
  "Natural","Cl\xC3\xA1sica","Flamenca","Rumba","Bolero","Copla","Buler\xC3\xADa",
  "Sevillanas","Tr\xC3\xA9molo","Punteo","Rasgueo","Picado","Concierto","C\xC3\xA1lida",
  "Brillante","\xC3\x8Dntima","Moderna","Cercana" };

/* caja = resonancia a ~182 Hz (dB, normalmente recorte) · cuerpoDb(lowshelf 250)
   calidezDb(400) · defDb(900, contrarresta el hueco) · unasDb(3k) · presDb(4.2k)
   brilloDb(6.5k shelf) · aireDb(11k) · atk(ataque) · comp(0..1) · mad(0..1) · verb(0..1) */
struct Voz { double cajaDb, cuerpoDb, calidezDb, defDb, unasDb, presDb, brilloDb, aireDb,
                    atk, comp, mad, verb; };
static const Voz V[S_NUM]={
 /* caja cuer cali  def unas pres bril aire  atk  comp mad  verb */
 {-3.0, 1.5, 0.5, 2.0, 2.5, 3.0, 2.0, 2.5, 0.40,0.25,0.06,0.16}, // Natural (equilibrada para esta guitarra)
 {-2.0, 2.0, 0.5, 1.0, 1.5, 2.5, 1.5, 2.0, 0.30,0.20,0.04,0.20}, // Clasica
 {-3.5, 0.5, 0.0, 3.0, 4.0, 4.5, 3.0, 3.0, 0.85,0.30,0.10,0.12}, // Flamenca (ataque fuerte)
 {-3.0, 1.0, 0.5, 2.5, 3.5, 3.5, 2.5, 2.0, 0.70,0.45,0.10,0.14}, // Rumba (percusiva/comprimida)
 {-2.5, 2.5, 1.0, 1.0, 1.0, 2.0, 1.0, 1.5, 0.25,0.25,0.05,0.26}, // Bolero (calido, con espacio)
 {-2.0, 2.0, 1.5, 1.5, 1.5, 2.5, 1.5, 2.0, 0.35,0.30,0.06,0.22}, // Copla
 {-4.0, 0.5, 0.0, 3.5, 4.5, 4.5, 3.0, 2.5, 0.95,0.35,0.12,0.10}, // Buleria (muy percusiva)
 {-3.0, 1.0, 0.5, 3.0, 3.5, 3.5, 2.5, 2.5, 0.75,0.30,0.08,0.14}, // Sevillanas
 {-2.5, 2.0, 0.5, 1.0, 1.0, 3.0, 2.0, 2.0, 0.20,0.20,0.04,0.30}, // Tremolo (fluido, con cola)
 {-2.5, 1.5, 0.5, 2.0, 2.0, 3.5, 2.0, 2.0, 0.30,0.15,0.04,0.12}, // Punteo
 {-3.5, 0.5, 0.0, 2.5, 3.5, 3.5, 2.5, 2.5, 0.80,0.35,0.09,0.14}, // Rasgueo
 {-3.5, 0.5, 0.0, 3.0, 4.5, 4.5, 3.5, 3.0, 0.95,0.30,0.10,0.10}, // Picado (ataque maximo)
 {-2.0, 2.0, 0.5, 1.5, 2.0, 3.0, 2.0, 3.0, 0.35,0.20,0.05,0.28}, // Concierto (natural, con sala)
 {-1.5, 3.5, 2.0, 0.5, 0.5, 1.5, 0.5, 0.5, 0.20,0.25,0.12,0.20}, // Calida (vintage, oscura)
 {-3.0, 0.5, 0.0, 2.5, 3.5, 4.5, 4.0, 5.0, 0.55,0.20,0.04,0.16}, // Brillante
 {-2.0, 1.5, 0.5, 1.5, 1.5, 2.5, 1.5, 1.5, 0.25,0.15,0.03,0.10}, // Intima (seca, suave)
 {-3.0, 1.0, 0.0, 2.5, 3.0, 3.5, 3.0, 3.5, 0.45,0.40,0.07,0.14}, // Moderna (pulida)
 {-4.0, 0.5, 0.0, 3.0, 4.0, 4.0, 3.0, 2.0, 0.60,0.30,0.08,0.08}, // Cercana (micro de cerca, menos caja)
};

/* ----- expansor/puerta ajustable y LIMPIO (reduccion de ganancia, no distorsiona) ----- */
struct ExpGate {
    double sr=48000, p=0, g=1;   // p = potencia suavizada (RMS^2)
    void prepare(double s){ sr=s>0?s:48000; p=0; g=1; }
    void reset(){ p=0; g=1; }
    // Detector por RMS (sigue el NIVEL medio, no los picos), para que el ruido quede
    // por debajo del umbral y el expansor lo reduzca de verdad.
    // thrDb: umbral; ratio: >1 expande (2..5); depthDb: reduccion maxima.
    inline double gain(double x,double thrDb,double ratio,double depthDb){
        double cr=exp(-1.0/(0.025*sr));            // ventana RMS ~25ms
        p = cr*p + (1-cr)*(x*x);
        double edb = 10.0*log10(p+1e-12);          // nivel RMS en dB
        double gdb = 0.0;
        if(edb < thrDb){ gdb = (edb - thrDb)*(ratio-1.0); if(gdb<depthDb) gdb=depthDb; }
        double tgt = pow(10.0, gdb/20.0);
        double gs = tgt>g ? exp(-1.0/(0.004*sr)) : exp(-1.0/(0.080*sr)); // abre rapido, cierra lento
        g = gs*g + (1-gs)*tgt;
        return g;
    }
};

struct Es {
    double sr=48000;
    Biquad hpL,hpR, lpL,lpR, cajaL,cajaR, cuerpoL,cuerpoR, caliL,caliR, defL,defR,
           unasL,unasR, presL,presR, brilloL,brilloR;
    double envFastL=0,envSlowL=0,envFastR=0,envSlowR=0;
    ExpGate gate;
    StripComp comp; StripVerb verb; StripAir air; OverDrive od; OutLimiter lim;
};
static void* cr(){ return new Es(); }
static void de(void* p){ Es* e=(Es*)p; e->verb.free_(); delete e; }
static void pr(void* p,double sr,int){ Es* e=(Es*)p; e->sr=sr>0?sr:48000;
    e->gate.prepare(e->sr); e->comp.prepare(e->sr); e->verb.prepare(e->sr);
    e->air.prepare(e->sr,8500); e->od.prepare(e->sr); e->lim.prepare(e->sr); }
static void rs(void* p){ Es* e=(Es*)p;
    e->hpL.reset();e->hpR.reset();e->lpL.reset();e->lpR.reset();e->cajaL.reset();e->cajaR.reset();e->cuerpoL.reset();e->cuerpoR.reset();
    e->caliL.reset();e->caliR.reset();e->defL.reset();e->defR.reset();e->unasL.reset();e->unasR.reset();
    e->presL.reset();e->presR.reset();e->brilloL.reset();e->brilloR.reset();
    e->air.reset(); e->od.reset(); e->gate.reset();
    e->envFastL=e->envSlowL=e->envFastR=e->envSlowR=0; }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off();
    Es* e=(Es*)vp; double sr=e->sr;
    int st=(int)(p[P_EST]+0.5); if(st<0)st=0; if(st>=S_NUM)st=S_NUM-1; const Voz& v=V[st];
    // mandos 0..100 -> 0..1 (1.0 = valor de referencia de la voz)
    double gate=p[P_PUERTA]*0.01, ruido=p[P_RUIDO]*0.01, caja=p[P_CAJA]*0.01, cuerpo=p[P_CUERPO]*0.01;
    double cali=p[P_CALIDEZ]*0.01, def=p[P_DEF]*0.01, atk=p[P_ATAQUE]*0.01, unas=p[P_UNAS]*0.01;
    double pres=p[P_PRES]*0.01, brillo=p[P_BRILLO]*0.01, aire=p[P_AIRE]*0.01, comp=p[P_COMP]*0.01;
    double mad=p[P_MADERA]*0.01, esp=p[P_ESPACIO]*0.01, tam=p[P_TAMANO]*0.01, ancho=p[P_ANCHO]*0.01;
    double sal=pow(10.0, p[P_SALIDA]/20.0);   // P_SALIDA en dB
    double mix=p[P_MIX]*0.01;
    // --- coeficientes de EQ (una vez por bloque): la voz da el dB base, el mando lo escala ---
    double hpHz = p[P_HP];                                // anti-retumbo (Hz directo del parametro)
    e->hpL.setHighpass(sr,hpHz,0.7); e->hpR=e->hpL;
    double lpHz = p[P_LPF]; if(lpHz>sr*0.45) lpHz=sr*0.45; // high-cut: quita el siseo por encima del contenido
    e->lpL.setLowpass(sr,lpHz,0.7); e->lpR=e->lpL;
    e->cajaL.setPeaking(sr,182.0,1.4, v.cajaDb*(caja*2.0)); e->cajaR=e->cajaL;      // resonancia de caja
    e->cuerpoL.setLowShelf(sr,250.0, v.cuerpoDb*(cuerpo*2.0)); e->cuerpoR=e->cuerpoL;
    e->caliL.setPeaking(sr,420.0,0.9, v.calidezDb*(cali*2.0)); e->caliR=e->caliL;
    e->defL.setPeaking(sr,950.0,0.8, v.defDb*(def*2.0)); e->defR=e->defL;           // definicion (medios)
    e->unasL.setPeaking(sr,3000.0,1.1, v.unasDb*(unas*2.0)); e->unasR=e->unasL;     // unas/cuerda
    e->presL.setPeaking(sr,4200.0,0.9, v.presDb*(pres*2.0)); e->presR=e->presL;
    e->brilloL.setHighShelf(sr,6500.0, v.brilloDb*(brillo*2.0)); e->brilloR=e->brilloL;
    e->verb.setRoom(0.35+tam*0.55, 0.30);
    // envolventes del transient shaper
    double aFast=exp(-1.0/(0.0008*sr)), aSlow=exp(-1.0/(0.030*sr));
    double atkAmt=v.atk*(atk*2.0);
    // puerta/expansor: umbral y profundidad
    double thrDb = -75.0 + gate*50.0;        // 0%=-75dB .. 100%=-25dB
    double ratio = 1.0 + ruido*3.0;          // 1..4
    double depth = -6.0 - ruido*30.0;        // hasta -36 dB
    // compresor
    double cThr=-24.0, cRatio=2.0+comp*2.0;
    double madG=1.0+mad*3.0, madMk=1.0/(1.0+mad*0.6);
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], dl=l, dr=r;
        // 1) expansor/puerta LIMPIO (reduccion de ganancia)
        double gg=e->gate.gain(0.5*(l+r), thrDb, ratio, depth); l*=gg; r*=gg;
        // 2) EQ: anti-retumbo + caja + cuerpo + calidez + definicion
        l=e->hpL.process(l); r=e->hpR.process(r);
        l=e->cajaL.process(l); r=e->cajaR.process(r);
        l=e->cuerpoL.process(l); r=e->cuerpoR.process(r);
        l=e->caliL.process(l); r=e->caliR.process(r);
        l=e->defL.process(l); r=e->defR.process(r);
        // 3) realce de ataque (uñas): fast-slow
        double al=fabs(l); e->envFastL=(al>e->envFastL)?al:aFast*e->envFastL+(1-aFast)*al;
        e->envSlowL=aSlow*e->envSlowL+(1-aSlow)*al;
        double tL=e->envFastL-e->envSlowL; if(tL<0)tL=0; l += (l>=0?1:-1)*tL*atkAmt*1.4;
        double ar=fabs(r); e->envFastR=(ar>e->envFastR)?ar:aFast*e->envFastR+(1-aFast)*ar;
        e->envSlowR=aSlow*e->envSlowR+(1-aSlow)*ar;
        double tR=e->envFastR-e->envSlowR; if(tR<0)tR=0; r += (r>=0?1:-1)*tR*atkAmt*1.4;
        // 4) presencia de unas + presencia + brillo
        l=e->unasL.process(l); r=e->unasR.process(r);
        l=e->presL.process(l); r=e->presR.process(r);
        l=e->brilloL.process(l); r=e->brilloR.process(r);
        // 5) compresion (suave, para igualar)
        if(comp>0.001){ double det=fmax(fabs(l),fabs(r)); double cg=e->comp.gain(det,cThr,cRatio,12.0,120.0); l*=cg; r*=cg; }
        // 6) saturacion de madera (4x, sin aliasing)
        if(mad>0.001){ e->od.proc(l,r,madG,madMk); }
        // 7) aire (excitador de agudos)
        if(aire>0.001) e->air.proc(l,r, v.aireDb*0.1*aire*2.0);
        // 8) anchura estereo (mid/side)
        if(fabs(ancho-0.5)>0.001){ double m=0.5*(l+r), s=0.5*(l-r); double w=0.4+ancho*1.2; s*=w; l=m+s; r=m-s; }
        // 9) high-cut (quita el siseo por encima del contenido de la guitarra)
        l=e->lpL.process(l); r=e->lpR.process(r);
        // 10) reverb (espacio)
        if(esp>0.001) e->verb.proc(l,r, v.verb*esp*1.6);
        // 11) salida + limitador limpio
        l*=sal; r*=sal; e->lim.proc(l,r);
        oL[i]=(float)(dl*(1-mix)+l*mix); oR[i]=(float)(dr*(1-mix)+r*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Estilo","",0,S_NUM-1,0,0,EST},
    {"Puerta","%",0,100,72,0,0},      // umbral del expansor (limpia el suelo de ruido de esta guitarra)
    {"Red. ruido","%",0,100,60,0,0},  // profundidad/ratio de expansion
    {"Anti-retumbo","Hz",40,180,75,0,0},
    {"High-cut","Hz",6000,20000,13000,1,0},  // quita el siseo por encima del contenido
    {"Caja 182Hz","%",0,100,50,0,0},  // control de la resonancia de caja medida
    {"Cuerpo","%",0,100,50,0,0},
    {"Calidez","%",0,100,45,0,0},
    {"Definici\xC3\xB3n","%",0,100,50,0,0},
    {"Ataque","%",0,100,50,0,0},
    {"U\xC3\xB1as","%",0,100,50,0,0},
    {"Presencia","%",0,100,50,0,0},
    {"Brillo","%",0,100,40,0,0},
    {"Aire","%",0,100,35,0,0},
    {"Compresi\xC3\xB3n","%",0,100,25,0,0},
    {"Madera","%",0,100,12,0,0},
    {"Espacio","%",0,100,30,0,0},
    {"Tama\xC3\xB1o","%",0,100,45,0,0},
    {"Anchura","%",0,100,50,0,0},
    {"Salida","dB",-18,18,0,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaEspanola","NovaDAW","Fx|Guitar",
    {'N','v','E','s','p','a','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x13},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
