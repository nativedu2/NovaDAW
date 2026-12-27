/* NovaGlue - compresor de bus estilo SSL (el "pegamento" del mix).
   Ratios conmutados 2/4/10, ataque/release conmutados y modo "Auto" de release
   dependiente del programa. Deteccion RMS suave sobre la suma estereo. */
#include "../nova_vst3plug.h"
#include "nova_dsp.h"
#include <math.h>

enum { P_THR, P_RATIO, P_ATK, P_REL, P_MK, P_MIX, P_N };
enum { RT_2, RT_4, RT_10, RT_NUM };
static const char* const RAT[]={"2:1","4:1","10:1"};
static const double RV[]={2,4,10};
enum { AT_NUM=5 };
static const char* const ATS[]={"0.1 ms","0.3 ms","1 ms","3 ms","10 ms"};
static const double ATV[]={0.1,0.3,1,3,10};
enum { RL_NUM=5 };
static const char* const RLS[]={"0.1 s","0.3 s","0.6 s","1.2 s","Auto"};
static const double RLV[]={0.1,0.3,0.6,1.2,-1};

struct Glue { double sr=48000, env=0, rel=0.3; };
static void* cr(){ return new Glue(); }
static void de(void* p){ delete (Glue*)p; }
static void pr(void* p,double sr,int){ ((Glue*)p)->sr=sr>0?sr:48000; ((Glue*)p)->env=0; }
static void rs(void* p){ ((Glue*)p)->env=0; }

static void proc(void* vp,const float* iL,const float* iR,float* oL,float* oR,int n,const double* p){
    nova_denormals_off(); Glue* s=(Glue*)vp; double sr=s->sr;
    double thr=nova_db2lin(p[P_THR]);
    int ri=(int)(p[P_RATIO]+0.5); if(ri<0)ri=0; if(ri>=RT_NUM)ri=RT_NUM-1; double ratio=RV[ri];
    int ai=(int)(p[P_ATK]+0.5); if(ai<0)ai=0; if(ai>=AT_NUM)ai=AT_NUM-1;
    int li=(int)(p[P_REL]+0.5); if(li<0)li=0; if(li>3)li=4; // 0..3 fijos, 4=Auto
    double mk=nova_db2lin(p[P_MK]), mix=p[P_MIX]*0.01;
    double aA=exp(-1.0/(ATV[ai]*0.001*sr));
    bool autoRel=(li==4); double relS=autoRel?0.3:RLV[li];
    double aRfix=exp(-1.0/(relS*sr));
    for(int i=0;i<n;i++){
        double l=iL[i], r=iR[i], d=fabs(l)>fabs(r)?fabs(l):fabs(r);
        if(d>s->env) s->env=aA*s->env+(1-aA)*d;
        else { double aR=aRfix;
            if(autoRel){ double depth=s->env>thr? s->env/thr:1.0;        // Auto: suelta mas lento cuanto mas comprime
                double rs2=0.1+0.9*fmin(1.0,log(depth+1e-9)); if(rs2<0.1)rs2=0.1; aR=exp(-1.0/(rs2*sr)); }
            s->env=aR*s->env+(1-aR)*d; }
        double g=1.0; if(s->env>thr){ double over=s->env/thr; g=pow(over,1.0/ratio-1.0); }
        double yl=l*g*mk, yr=r*g*mk;
        oL[i]=(float)(l*(1-mix)+yl*mix);
        oR[i]=(float)(r*(1-mix)+yr*mix);
    }
}
static const NovaParamDef g_params[P_N]={
    {"Umbral","dB",-40,0,-18,0,0},
    {"Ratio","",0,RT_NUM-1,1,0,RAT},
    {"Ataque","",0,AT_NUM-1,2,0,ATS},
    {"Release","",0,4,4,0,RLS},
    {"Makeup","dB",0,20,4,0,0},
    {"Mezcla","%",0,100,100,0,0},
};
static const NovaPlugDef g_def={
    "NovaGlue","NovaDAW","Fx|Dynamics",
    {'N','v','G','l','u','e','0','1',0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x1B},
    P_N,g_params, cr,de,pr,rs,proc
};
extern "C" const NovaPlugDef* nova_plug_def(){ return &g_def; }
