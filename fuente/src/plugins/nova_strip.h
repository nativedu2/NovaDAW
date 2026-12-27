/* NovaDAW3 - toolkit DSP compartido por los canales de guitarra y voz.
   Saturacion, compresor, de-esser, excitador de aire y reverb estereo. */
#ifndef NOVA_STRIP_H
#define NOVA_STRIP_H
#include "nova_dsp.h"
#include <string.h>
#include <stdlib.h>

/* ----- puerta de ruido / expansor suave -----
   Silencia el suelo de ruido cuando no se toca, para que el drive/aire no lo
   amplifiquen. Detecta la envolvente de entrada y devuelve una ganancia 0..1
   con transicion suave entre dos umbrales. */
struct NoiseGate {
    double sr=48000, env=0, g=1;
    void prepare(double s){ sr=s>0?s:48000; env=0; g=1; }
    void reset(){ env=0; g=1; }
    inline double gain(double x){
        double d=fabs(x);
        double ca=exp(-1.0/(0.003*sr)), cr=exp(-1.0/(0.080*sr));   // env: ataque 3ms, release 80ms
        env = d>env ? ca*env+(1-ca)*d : cr*env+(1-cr)*d;
        const double lo=0.0010, hi=0.0040;                          // ~ -60dB .. -48dB
        double tgt = env<=lo?0.0 : (env>=hi?1.0 : (env-lo)/(hi-lo));
        double gs = tgt>g ? exp(-1.0/(0.002*sr)) : exp(-1.0/(0.060*sr)); // abre rapido, cierra lento
        g = gs*g + (1-gs)*tgt;
        return g;
    }
};

/* ----- limitador de pico suave (evita sobresaturacion/recorte en la salida) -----
   Reduce la ganancia cuando la señal se acerca al techo. Es un cambio de
   ganancia (no una no-linealidad), asi que NO genera aliasing. ----- */
struct OutLimiter {
    double sr=48000, env=0;
    void prepare(double s){ sr=s>0?s:48000; env=0; }
    inline void proc(double& l,double& r){
        double d=fmax(fabs(l),fabs(r));
        double aA=exp(-1.0/(0.001*sr)), aR=exp(-1.0/(0.080*sr));
        env = d>env ? aA*env+(1-aA)*d : aR*env+(1-aR)*d;
        const double ceil=0.97; double g=1.0;
        if(env>ceil) g=ceil/env;              // techo ~ -0.26 dBFS
        l*=g; r*=g;
    }
};

/* ----- saturacion suave (tanh con drive y compensacion) ----- */
static inline double nova_sat(double x, double drive){
    if(drive<=0.0001) return x;
    double d=1.0+drive*8.0;
    return tanh(x*d)/tanh(d>6?6:d);
}

/* ----- distorsion con SOBREMUESTREO 4x (evita el aliasing que suena a
   "mal plugin"). Aplica la no-linealidad a 4x y filtra con un paso-bajo
   de 4º orden antes de decimar. ----- */
struct OverDrive {
    double sr=48000, zL=0, zR=0;
    Biquad aaL1,aaL2,aaR1,aaR2;
    void prepare(double s){ sr=s>0?s:48000; double os=sr*4.0, fc=sr*0.46;
        aaL1.setLowpass(os,fc,0.5412); aaL2.setLowpass(os,fc,1.3066); aaR1=aaL1; aaR2=aaL2;
        zL=zR=0; aaL1.reset();aaL2.reset();aaR1.reset();aaR2.reset(); }
    void reset(){ zL=zR=0; aaL1.reset();aaL2.reset();aaR1.reset();aaR2.reset(); }
    // forma: f(x)=tanh(x*g)*mk, aplicada a 4x con filtrado anti-alias
    inline void proc(double& l,double& r,double g,double mk){
        double ol=0,orr=0;
        for(int k=1;k<=4;k++){ double fr=k*0.25;
            double xl=zL+(l-zL)*fr, xr=zR+(r-zR)*fr;        // upsample (interp lineal)
            double yl=tanh(xl*g)*mk, yr=tanh(xr*g)*mk;      // no-linealidad a 4x
            yl=aaL1.process(yl); yl=aaL2.process(yl);        // paso-bajo AA
            yr=aaR1.process(yr); yr=aaR2.process(yr);
            ol=yl; orr=yr;                                   // nos quedamos la ultima (decima x4)
        }
        zL=l; zR=r; l=ol; r=orr;
    }
};

/* ----- compresor sencillo (envolvente de pico, suave) ----- */
struct StripComp {
    double sr=48000, env=0, gr=1;
    void prepare(double s){ sr=s>0?s:48000; env=0; gr=1; }
    void reset(){ env=0; gr=1; }
    /* thrDb umbral, ratio, atkMs, relMs. Devuelve la ganancia a aplicar (lineal). */
    inline double gain(double det, double thrDb, double ratio, double atkMs, double relMs){
        double thr=nova_db2lin(thrDb); if(ratio<1)ratio=1;
        double aC=exp(-1.0/((atkMs*0.001)*sr+1e-9));
        double aR=exp(-1.0/((relMs*0.001)*sr+1e-9));
        double a=(det>env)?aC:aR; env=a*env+(1-a)*det;
        double g=1.0;
        if(env>thr && thr>0){ double over=env/thr; g=pow(over,(1.0/ratio)-1.0); }
        double sa=(g<gr)?aC:aR; gr=sa*gr+(1-sa)*g;
        return gr;
    }
};

/* ----- de-esser: detecta sibilancia (banda alta) y la atenua ----- */
struct StripDeEss {
    Biquad hpL,hpR; double sr=48000, env=0;
    void prepare(double s,double f){ sr=s>0?s:48000; hpL.setHighpass(sr,f,0.9); hpR=hpL; env=0; hpL.reset(); hpR.reset(); }
    void reset(){ hpL.reset(); hpR.reset(); env=0; }
    /* amount 0..1; thrDb umbral de sibilancia. Atenua L/R in situ en la banda alta. */
    inline void proc(double& l,double& r,double thrDb,double amount){
        if(amount<=0.001) return;
        double sl=hpL.process(l), sr2=hpR.process(r);
        double det=fmax(fabs(sl),fabs(sr2));
        double aR=exp(-1.0/(0.030*sr)); env=(det>env)?det:aR*env+(1-aR)*det;
        double thr=nova_db2lin(thrDb); double red=1.0;
        if(env>thr && thr>0){ double over=env/thr; red=pow(over,-0.6*amount); if(red<0.1)red=0.1; }
        /* resta de la banda alta lo atenuado */
        l -= sl*(1.0-red); r -= sr2*(1.0-red);
    }
};

/* ----- excitador de aire: brillo armonico suave en agudos ----- */
struct StripAir {
    Biquad hpL,hpR;
    void prepare(double sr,double f){ hpL.setHighpass(sr,f,0.7); hpR=hpL; hpL.reset(); hpR.reset(); }
    void reset(){ hpL.reset(); hpR.reset(); }
    inline void proc(double& l,double& r,double amt){
        if(amt<=0.001) return;
        // no-linealidad suave sobre la banda alta; drive bajo para no generar
        // armonicos por encima de Nyquist (evita el aliasing "sucio")
        double hl=hpL.process(l), hr=hpR.process(r);
        l += tanh(hl*1.4)*amt*0.7; r += tanh(hr*1.4)*amt*0.7;
    }
};

/* ----- reverb estereo tipo Schroeder (4 combs + 2 allpass por canal) ----- */
struct StripVerb {
    enum { NC=4, NA=2 };
    float *cbuf[2][NC]; int clen[2][NC], cpos[2][NC]; float cz[2][NC];
    float *abuf[2][NA]; int alen[2][NA], apos[2][NA];
    double sr=48000; double fb=0.84, damp=0.3; float ds[2]={0,0};
    void alloc(){
        // longitudes (en frames @48k) ligeramente distintas por canal para estereo
        static const int cbase[NC]={1557,1617,1491,1422};
        static const int abase[NA]={225,556};
        for(int ch=0;ch<2;ch++){
            for(int i=0;i<NC;i++){ int L=(int)(cbase[i]*(sr/48000.0))+(ch?23:0); clen[ch][i]=L;
                cbuf[ch][i]=(float*)calloc(L,sizeof(float)); cpos[ch][i]=0; cz[ch][i]=0; }
            for(int i=0;i<NA;i++){ int L=(int)(abase[i]*(sr/48000.0))+(ch?11:0); alen[ch][i]=L;
                abuf[ch][i]=(float*)calloc(L,sizeof(float)); apos[ch][i]=0; }
        }
    }
    void free_(){ for(int ch=0;ch<2;ch++){ for(int i=0;i<NC;i++) free(cbuf[ch][i]); for(int i=0;i<NA;i++) free(abuf[ch][i]); } }
    void prepare(double s){ sr=s>0?s:48000; alloc(); ds[0]=ds[1]=0; }
    void setRoom(double size,double d){ fb=0.7+0.28*size; if(fb>0.98)fb=0.98; damp=d; }
    inline float one(int ch,float x){
        float out=0;
        for(int i=0;i<NC;i++){ int p=cpos[ch][i]; float y=cbuf[ch][i][p];
            cz[ch][i]=y*(1-damp)+cz[ch][i]*damp;                 // damping
            cbuf[ch][i][p]=x + cz[ch][i]*(float)fb;
            if(++cpos[ch][i]>=clen[ch][i]) cpos[ch][i]=0; out+=y; }
        out*=0.25f;
        for(int i=0;i<NA;i++){ int p=apos[ch][i]; float bufv=abuf[ch][i][p];
            float y=-out*0.5f+bufv; abuf[ch][i][p]=out+bufv*0.5f;
            if(++apos[ch][i]>=alen[ch][i]) apos[ch][i]=0; out=y; }
        return out;
    }
    inline void proc(double& l,double& r,double mix){
        if(mix<=0.001) return;
        float wl=one(0,(float)((l+r)*0.5)); float wr=one(1,(float)((l+r)*0.5));
        l = l*(1-mix)+wl*mix; r = r*(1-mix)+wr*mix;
    }
};

#endif
