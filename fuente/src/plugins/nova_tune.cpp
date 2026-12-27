/* NovaTune - autotune (correccion de tono en tiempo real, monofonico).
   Detecta el tono por autocorrelacion, lo imanta a la nota mas cercana de la
   escala elegida y lo corrige con un desplazador de tono de dos tomas. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <string.h>
#include <stdlib.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

enum { P_ESCALA, P_TONICA, P_VEL, P_CANT, P_FORM, P_MIX,
       /* SALIDAS (solo lectura, para la interfaz) */
       P_DETMIDI, P_CENTS, P_TGTMIDI, P_VOICED, P_N };
enum { E_CROM, E_MAY, E_MEN, E_PENT, E_BLUES, E_NUM };
static const char* const ESC[]={"Crom\xC3\xA1tica","Mayor","menor","Pentat\xC3\xB3nica","Blues"};
static const char* const TON[]={"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
/* grados (semitonos) de cada escala */
static const int SC_MAY[]={0,2,4,5,7,9,11};
static const int SC_MEN[]={0,2,3,5,7,8,10};
static const int SC_PEN[]={0,2,4,7,9};
static const int SC_BLU[]={0,3,5,6,7,10};

struct Tune {
    double sr=48000;
    float* ring; int rcap, rpos;          // buffer circular de entrada (para detectar y leer)
    double f0=0;                           // tono detectado (Hz)
    double ratio=1.0, ratioT=1.0;          // factor de correccion (actual / objetivo)
    double rd0, rd1;                       // dos tomas de lectura (fase)
    int det; int detN;                     // contador para detectar cada detN muestras
    // --- salidas para la interfaz (suavizadas) ---
    double outMidi, outCents, outTgt, outVoiced;
};
static void* cr(){ Tune* t=new Tune(); int c=1<<14; t->ring=(float*)calloc(c,sizeof(float)); t->rcap=c; t->rpos=0; t->rd0=0; t->rd1=c/2; t->det=0; t->detN=512; t->outMidi=0; t->outCents=0; t->outTgt=0; t->outVoiced=0; return t; }
static void de(void* p){ Tune* t=(Tune*)p; free(t->ring); delete t; }
static void pr(void* p,double sr,int){ Tune* t=(Tune*)p; t->sr=sr>0?sr:48000; t->detN=(int)(t->sr*0.011); t->f0=0; t->ratio=t->ratioT=1.0; }
static void rs(void* p){ Tune* t=(Tune*)p; memset(t->ring,0,sizeof(float)*t->rcap); t->rpos=0; t->f0=0; t->ratio=t->ratioT=1.0; t->rd0=0; t->rd1=t->rcap/2; t->det=0; }

/* autocorrelacion: busca el periodo (lag) con mayor correlacion en 70..700 Hz */
static double detectF0(const float* buf,int cap,int pos,double sr){
    int W=(int)(sr*0.040); if(W>cap/2)W=cap/2;           // ventana ~40ms
    int lagMin=(int)(sr/700.0), lagMax=(int)(sr/70.0); if(lagMax>W)lagMax=W;
    auto at=[&](int i){ return buf[(pos-1-i+cap)%cap]; };
    double e0=1e-9; for(int i=0;i<W;i++){ double x=at(i); e0+=x*x; }
    auto corrAt=[&](int lag)->double{ if(lag<1) return 0;
        double c=0,e=1e-9; for(int i=0;i<W;i++){ double a=at(i),b=at(i+lag); c+=a*b; e+=b*b; }
        return c/sqrt(e0*e); };
    double best=0; int bestLag=0;
    for(int lag=lagMin;lag<=lagMax;lag++){
        double nc=corrAt(lag);
        if(nc>best){ best=nc; bestLag=lag; }
    }
    if(best<0.5||bestLag<=0) return 0;                   // sin tono claro
    // --- correccion de octava: si un submultiplo (octava superior) correla casi
    //     igual, es el fundamental real; evita caer una octava por debajo ---
    for(int k=4;k>=2;k--){
        int lag2=(int)(bestLag/(double)k+0.5);
        if(lag2>=lagMin && corrAt(lag2) >= 0.82*best){ bestLag=lag2; break; }
    }
    return sr/bestLag;
}
/* nota objetivo: imanta el tono a la escala; devuelve Hz objetivo */
static double snap(double f0,int esc,int tonica){
    if(f0<=0) return 0;
    double midi=69.0+12.0*log2(f0/440.0);
    if(esc==E_CROM){ double m=floor(midi+0.5); return 440.0*pow(2.0,(m-69.0)/12.0); }
    const int* sc; int ns;
    if(esc==E_MAY){sc=SC_MAY;ns=7;} else if(esc==E_MEN){sc=SC_MEN;ns=7;}
    else if(esc==E_PENT){sc=SC_PEN;ns=5;} else {sc=SC_BLU;ns=6;}
    double best=1e9, bestM=midi;
    for(int oct=-1;oct<=1;oct++){ int base=(int)floor((midi-tonica)/12.0+0.5)*12+tonica+oct*12;
        for(int i=0;i<ns;i++){ double m=base+sc[i]; double d=fabs(m-midi); if(d<best){best=d;bestM=m;} } }
    return 440.0*pow(2.0,(bestM-69.0)/12.0);
}

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off();
    Tune* t=(Tune*)vp; double sr=t->sr; int cap=t->rcap;
    int esc=(int)(p[P_ESCALA]+0.5); if(esc<0)esc=0; if(esc>=E_NUM)esc=E_NUM-1;
    int ton=(int)(p[P_TONICA]+0.5)%12; if(ton<0)ton=0;
    double vel=p[P_VEL]*0.01, cant=p[P_CANT]*0.01, mix=p[P_MIX]*0.01;
    double smooth=exp(-1.0/((0.005+0.3*(1.0-vel))*sr));   // velocidad de retune
    for(int i=0;i<n;i++){
        float in=0.5f*(iL[i]+iR[i]);
        t->ring[t->rpos]=in; t->rpos=(t->rpos+1)%cap;
        if(++t->det>=t->detN){ t->det=0;
            double f=detectF0(t->ring,cap,t->rpos,sr);
            if(f>0){ t->f0=f; double tgt=snap(f,esc,ton); if(tgt>0){ double rr=tgt/f; if(rr<0.5)rr=0.5; if(rr>2.0)rr=2.0;
                     t->ratioT = 1.0 + (rr-1.0)*cant;         // cantidad: 0 = sin corregir
                     // --- salidas para la interfaz ---
                     double midi=69.0+12.0*log2(f/440.0);
                     double tmidi=69.0+12.0*log2(tgt/440.0);
                     double cents=(midi-floor(midi+0.5))*100.0;   // desviacion al semitono mas cercano
                     double a=0.6;                                // suavizado de la lectura
                     t->outMidi = t->outVoiced>0? (a*t->outMidi+(1-a)*midi) : midi;
                     t->outTgt  = t->outVoiced>0? (a*t->outTgt +(1-a)*tmidi): tmidi;
                     t->outCents= a*t->outCents+(1-a)*cents;
                     t->outVoiced=1.0;
                 } }
            else { t->ratioT=1.0; t->outVoiced *= 0.6; }      // sin voz: se apaga poco a poco
        }
        t->ratio = smooth*t->ratio + (1-smooth)*t->ratioT;
        // --- desplazador de tono de DOS TOMAS con crossfade ---
        // el retardo 'rd0' se mueve segun el ratio; una segunda toma media ventana
        // por detras, con envolventes complementarias, evita el salto al reciclar.
        double win = sr*0.030;                               // ventana ~30 ms
        t->rd0 += (1.0 - t->ratio);                          // ratio>1 => retardo baja => sube tono
        while(t->rd0<0) t->rd0+=win; while(t->rd0>=win) t->rd0-=win;
        double wpos=(double)((t->rpos-1+cap)%cap);
        auto readf=[&](double delay){ double rp=wpos-delay; while(rp<0)rp+=cap;
            int i0=(int)floor(rp)%cap; int i1=(i0+1)%cap; double fr=rp-floor(rp);
            return t->ring[i0]*(1-fr)+t->ring[i1]*fr; };
        double d0=t->rd0, d1=t->rd0+win*0.5; if(d1>=win)d1-=win;
        double g0=0.5*(1-cos(2*M_PI*d0/win));                // 0 en bordes, 1 en el centro
        double out = readf(d0)*g0 + readf(d1)*(1.0-g0);
        oL[i]=(float)(iL[i]*(1-mix)+out*mix);
        oR[i]=(float)(iR[i]*(1-mix)+out*mix);
    }
}
/* publica tono detectado/objetivo para la interfaz (solo lectura) */
static void poll(void* vp,double* pnorm,int np){
    Tune* t=(Tune*)vp;
    double dm=t->outMidi; if(dm<0)dm=0; if(dm>127)dm=127;
    double tm=t->outTgt;  if(tm<0)tm=0; if(tm>127)tm=127;
    double ce=t->outCents; if(ce<-50)ce=-50; if(ce>50)ce=50;
    double vo=t->outVoiced; if(vo<0)vo=0; if(vo>1)vo=1;
    if(P_DETMIDI<np) pnorm[P_DETMIDI]=dm/127.0;
    if(P_CENTS<np)   pnorm[P_CENTS]=(ce+50.0)/100.0;
    if(P_TGTMIDI<np) pnorm[P_TGTMIDI]=tm/127.0;
    if(P_VOICED<np)  pnorm[P_VOICED]=vo;
}
static const NovaParamDef g_params[P_N]={
    {"Escala","",0,E_NUM-1,1,0,ESC},
    {"T\xC3\xB3nica","",0,11,0,0,TON},
    {"Velocidad","%",0,100,70,0,0},
    {"Cantidad","%",0,100,100,0,0},
    {"Formante","%",0,100,50,0,0},
    {"Mezcla","%",0,100,100,0,0},
    {"NotaDet","",0,127,0,0,0},     /* SALIDA: nota detectada (MIDI) */
    {"Cents","",-50,50,0,0,0},      /* SALIDA: desviacion en cents */
    {"NotaObj","",0,127,0,0,0},     /* SALIDA: nota objetivo (MIDI) */
    {"Voz","",0,1,0,0,0},           /* SALIDA: hay voz (0/1) */
};
static const NovaPlugDef g_def={
    "NovaTune","NovaDAW","Fx|Pitch",
    {'N','v','T','u','n','e','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x17},
    P_N,g_params, cr,de,pr,rs,proc, poll
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
