/* NovaTonalidad - detector de tonalidad (encuentra el tono de una cancion).
   Analiza el audio que pasa, calcula un cromagrama con un banco Goertzel
   afinado a las notas y lo correla con los perfiles de Krumhansl-Schmuckler
   para decidir la tonalidad (24: 12 mayores + 12 menores). El audio pasa
   intacto (es un analizador). El resultado se publica via poll() para que
   la interfaz lo muestre en vivo. */
#include "../nova_vst3plug.h"
#include <cmath>
#include <cstring>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---- parametros ---- */
enum { P_SMOOTH=0, P_RESET, P_KEY, P_CONF, P_C0, /* C0..C11 */
       P_N = P_C0 + 12 };

static const char* NO_SI[] = {"No","S\xC3\xAD"};
/* 24 tonalidades: 12 mayores (Do..Si) + 12 menores (Do..Si) */
static const char* KEYS[] = {
  "Do mayor","Do# mayor","Re mayor","Re# mayor","Mi mayor","Fa mayor",
  "Fa# mayor","Sol mayor","Sol# mayor","La mayor","La# mayor","Si mayor",
  "Do menor","Do# menor","Re menor","Re# menor","Mi menor","Fa menor",
  "Fa# menor","Sol menor","Sol# menor","La menor","La# menor","Si menor"
};

static const NovaParamDef g_params[P_N] = {
  /* P_SMOOTH */ {"Estabilidad","%",0,100,70,0,0},
  /* P_RESET  */ {"Reiniciar","",0,1,0,0,NO_SI},
  /* P_KEY    */ {"Tonalidad","",0,23,0,0,KEYS},   /* SALIDA (solo lectura) */
  /* P_CONF   */ {"Confianza","%",0,100,0,0,0},    /* SALIDA */
  /* P_C0..11 */ {"Do","",0,1,0,0,0}, {"Do#","",0,1,0,0,0}, {"Re","",0,1,0,0,0},
                 {"Re#","",0,1,0,0,0},{"Mi","",0,1,0,0,0}, {"Fa","",0,1,0,0,0},
                 {"Fa#","",0,1,0,0,0},{"Sol","",0,1,0,0,0},{"Sol#","",0,1,0,0,0},
                 {"La","",0,1,0,0,0}, {"La#","",0,1,0,0,0},{"Si","",0,1,0,0,0},
};

/* perfiles Krumhansl-Kessler (mayor / menor), relativos a la tonica */
static const double PROF_MAJ[12] = {6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88};
static const double PROF_MIN[12] = {6.33,2.68,3.52,5.38,2.60,3.53,2.54,4.75,3.98,2.69,3.34,3.17};

#define WN 8192          /* ventana de analisis (~170 ms a 48 kHz) */
#define NLO 36           /* MIDI mas grave (Do2) */
#define NHI 96           /* MIDI exclusivo -> 60 notas (Do2..Si6) */
#define NNOTES (NHI-NLO)

struct KF {
    double sr;
    float  win[WN];
    double hann[WN];
    int    wpos;
    double coeff[NNOTES];    /* 2*cos(w) por nota (Goertzel) */
    int    pc[NNOTES];       /* clase de tono (0..11) de cada nota */
    double chroma[12];       /* cromagrama suavizado */
    double disp[12];         /* cromagrama normalizado 0..1 para mostrar */
    double alpha;            /* suavizado temporal (de Estabilidad) */
    int    keyIdx; double conf;
    int    lastReset;
};

static void kf_recalc_coeffs(KF* k){
    for(int i=0;i<NNOTES;i++){
        int midi=NLO+i;
        double f=440.0*pow(2.0,(midi-69)/12.0);
        double w=2.0*M_PI*f/k->sr;
        k->coeff[i]=2.0*cos(w);
        k->pc[i]=((midi%12)+12)%12;
    }
}
static void* cr(void){
    KF* k=new KF(); memset(k,0,sizeof(KF));
    k->sr=48000; k->alpha=0.85; k->keyIdx=0; k->conf=0; k->lastReset=0; k->wpos=0;
    for(int i=0;i<WN;i++) k->hann[i]=0.5-0.5*cos(2.0*M_PI*i/(WN-1));
    kf_recalc_coeffs(k); return k;
}
static void de(void* s){ delete (KF*)s; }
static void pr(void* s,double sr,int){ KF* k=(KF*)s; if(sr>0){ k->sr=sr; kf_recalc_coeffs(k);} }
static void rs(void* s){ KF* k=(KF*)s; k->wpos=0; for(int i=0;i<12;i++){k->chroma[i]=0;k->disp[i]=0;} k->conf=0; }

/* correlacion de Pearson entre el cromagrama y un perfil de 12 */
static double pearson12(const double* a, const double* b){
    double ma=0,mb=0; for(int i=0;i<12;i++){ma+=a[i];mb+=b[i];} ma/=12;mb/=12;
    double num=0,da=0,db=0;
    for(int i=0;i<12;i++){ double x=a[i]-ma,y=b[i]-mb; num+=x*y; da+=x*x; db+=y*y; }
    if(da<=1e-12||db<=1e-12) return 0;
    return num/sqrt(da*db);
}

/* analiza la ventana llena: cromagrama -> tonalidad + confianza */
static void analyze(KF* k){
    double chn[12]={0,0,0,0,0,0,0,0,0,0,0,0};
    for(int nt=0;nt<NNOTES;nt++){
        double c=k->coeff[nt], s1=0,s2=0;
        for(int i=0;i<WN;i++){ double x=k->win[i]*k->hann[i];
            double s0=x + c*s1 - s2; s2=s1; s1=s0; }
        double power=s1*s1 + s2*s2 - c*s1*s2; if(power<0)power=0;
        chn[k->pc[nt]] += sqrt(power);
    }
    double tot=0; for(int i=0;i<12;i++) tot+=chn[i];
    if(tot < 1e-4){ return; }                      /* silencio: manten lo ultimo */
    for(int i=0;i<12;i++) chn[i]/=tot;
    double a=k->alpha;
    for(int i=0;i<12;i++) k->chroma[i] = k->chroma[i]*a + chn[i]*(1.0-a);
    double mx=1e-9; for(int i=0;i<12;i++) if(k->chroma[i]>mx)mx=k->chroma[i];
    for(int i=0;i<12;i++) k->disp[i]=k->chroma[i]/mx;
    double best=-2, second=-2; int bi=0;
    for(int key=0;key<12;key++){
        double rot[12]; for(int i=0;i<12;i++) rot[i]=PROF_MAJ[((i-key)%12+12)%12];
        double r=pearson12(k->chroma,rot);
        if(r>best){ second=best; best=r; bi=key; } else if(r>second) second=r;
    }
    for(int key=0;key<12;key++){
        double rot[12]; for(int i=0;i<12;i++) rot[i]=PROF_MIN[((i-key)%12+12)%12];
        double r=pearson12(k->chroma,rot);
        if(r>best){ second=best; best=r; bi=12+key; } else if(r>second) second=r;
    }
    k->keyIdx=bi;
    double gap=best-second; if(gap<0)gap=0;
    double conf=0.55*(best>0?best:0)+2.2*gap; if(conf>1)conf=1; if(conf<0)conf=0;
    k->conf=conf;
}

static void proc(void* s,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    KF* k=(KF*)s;
    /* Estabilidad -> alpha (0.50..0.985) */
    double sm=p[P_SMOOTH]/100.0; if(sm<0)sm=0; if(sm>1)sm=1;
    k->alpha=0.50+0.485*sm;
    /* Reiniciar: flanco No->Si borra la acumulacion */
    int reset=(p[P_RESET]>0.5)?1:0;
    if(reset && !k->lastReset){ rs(k); }
    k->lastReset=reset;
    /* pasa el audio intacto (analizador) y alimenta la ventana con la mezcla mono */
    for(int i=0;i<n;i++){
        float l=iL[i], r=iR?iR[i]:iL[i];
        oL[i]=l; if(oR) oR[i]=r;
        k->win[k->wpos++]=0.5f*(l+r);
        if(k->wpos>=WN){ analyze(k); k->wpos=0; }
    }
}

/* publica los valores de SOLO LECTURA en pnorm para la interfaz */
static void poll(void* s,double* pnorm,int np){
    KF* k=(KF*)s;
    if(P_KEY <np) pnorm[P_KEY] = (double)k->keyIdx/23.0;   /* selector 0..23 -> 0..1 */
    if(P_CONF<np) pnorm[P_CONF]= k->conf;                  /* 0..1 */
    for(int i=0;i<12;i++){ int id=P_C0+i; if(id<np) pnorm[id]=k->disp[i]; }
}

static const NovaPlugDef g_def={
    "NovaTonalidad","NovaDAW","Fx|Analyzer",
    {'N','v','T','o','n','a','l','1',0x2A,0x5B,0x6C,0x7D,0x8E,0x9F,0xA0,0x2A},
    P_N, g_params, cr,de,pr,rs,proc, poll
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
