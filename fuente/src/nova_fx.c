/* NovaDAW3 — efectos de audio (implementacion) */
#include "nova_fx.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>   /* calloc/free: sin esto el puntero se trunca a 32 bits en 64 bits */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---- biquad ---- */
static double bq(Biquad*f,double x){
    double y=f->b0*x+f->z1;
    f->z1=f->b1*x-f->a1*y+f->z2;
    f->z2=f->b2*x-f->a2*y;
    return y;
}
static void bq_peak(Biquad*f,double fs,double fc,double Q,double gainDb){
    double A=pow(10,gainDb/40), w=2*M_PI*fc/fs, a=sin(w)/(2*Q), c=cos(w);
    double a0=1+a/A;
    f->b0=(1+a*A)/a0; f->b1=(-2*c)/a0; f->b2=(1-a*A)/a0;
    f->a1=(-2*c)/a0;  f->a2=(1-a/A)/a0; f->z1=f->z2=0;
}
static void bq_lowshelf(Biquad*f,double fs,double fc,double gainDb){
    double A=pow(10,gainDb/40), w=2*M_PI*fc/fs, c=cos(w), s=sin(w);
    double S=1, a=s/2*sqrt((A+1/A)*(1/S-1)+2), b=2*sqrt(A)*a;
    double a0=(A+1)+(A-1)*c+b;
    f->b0=A*((A+1)-(A-1)*c+b)/a0;
    f->b1=2*A*((A-1)-(A+1)*c)/a0;
    f->b2=A*((A+1)-(A-1)*c-b)/a0;
    f->a1=-2*((A-1)+(A+1)*c)/a0;
    f->a2=((A+1)+(A-1)*c-b)/a0; f->z1=f->z2=0;
}
static void bq_highshelf(Biquad*f,double fs,double fc,double gainDb){
    double A=pow(10,gainDb/40), w=2*M_PI*fc/fs, c=cos(w), s=sin(w);
    double S=1, a=s/2*sqrt((A+1/A)*(1/S-1)+2), b=2*sqrt(A)*a;
    double a0=(A+1)-(A-1)*c+b;
    f->b0=A*((A+1)+(A-1)*c+b)/a0;
    f->b1=-2*A*((A-1)+(A+1)*c)/a0;
    f->b2=A*((A+1)+(A-1)*c-b)/a0;
    f->a1=2*((A-1)-(A+1)*c)/a0;
    f->a2=((A+1)-(A-1)*c-b)/a0; f->z1=f->z2=0;
}
static void bq_hp(Biquad*f,double fs,double fc){
    double w=2*M_PI*fc/fs, c=cos(w), s=sin(w), al=s/1.41421;
    double a0=1+al;
    f->b0=(1+c)/2/a0; f->b1=-(1+c)/a0; f->b2=(1+c)/2/a0;
    f->a1=-2*c/a0; f->a2=(1-al)/a0; f->z1=f->z2=0;
}

const char* nova_fx_name(int t){
    switch(t){case FX_EQ:return "NovaEQ";case FX_TONO:return "NovaTono";
        case FX_ESP:return "NovaEspanola";case FX_GTR:return "NovaGtrMaster";
        case FX_DUCK:return "NovaDuck";case FX_TUNE:return "NovaTune";
        case FX_DELAY:return "NovaDelay";case FX_REVERB:return "NovaReverb";} return "?";
}

void nova_fx_init(NovaFx*fx,int type,int fs){
    memset(fx,0,sizeof(*fx));
    fx->type=type; fx->amount=1.0f; fx->drive=0; fx->width=1; fx->makeup=1;
    for(int ch=0;ch<2;ch++){
        switch(type){
        case FX_EQ: /* corte graves + cuerpo + presencia + aire */
            bq_hp       (&fx->bq[ch][0],fs,65);
            bq_lowshelf (&fx->bq[ch][1],fs,180,-1.0);
            bq_peak     (&fx->bq[ch][2],fs,1000,0.8,1.0);
            bq_highshelf(&fx->bq[ch][3],fs,8000,4.0);
            fx->nbq=4; break;
        case FX_TONO: /* inclinacion + calor */
            bq_lowshelf (&fx->bq[ch][0],fs,250,-1.5);
            bq_highshelf(&fx->bq[ch][1],fs,6000,2.5);
            fx->nbq=2; fx->drive=0.25f; break;
        case FX_ESP: /* voz de guitarra acustica: presencia + aire */
            bq_peak     (&fx->bq[ch][0],fs,3000,1.0,3.0);
            bq_highshelf(&fx->bq[ch][1],fs,12000,3.0);
            bq_lowshelf (&fx->bq[ch][2],fs,120,-2.0);
            fx->nbq=3; break;
        case FX_GTR: /* master guitarra: drive + comp + anchura */
            fx->nbq=0; fx->drive=0.4f; fx->amount=0.3f; fx->width=1.0f; fx->makeup=1.3f; break;
        case FX_DUCK: /* ducking por envolvente */
            fx->nbq=0; fx->amount=0.6f; break;
        case FX_TUNE: /* afinador (autotune) */
            fx->nbq=0; fx->amount=0.85f;
            if(ch==0){ fx->tcap=16384; fx->tbuf=(float*)calloc(fx->tcap,sizeof(float));
                       fx->twr=0; fx->tphase=0; fx->tratio=1.0; }
            break;
        case FX_DELAY: /* delay estereo con realimentacion (envio a delay) */
            if(ch==0){ fx->dsamp=(int)(fs*0.30);              /* 300 ms */
                       fx->dcap=(fs)*2; fx->dbuf=(float*)calloc((size_t)fx->dcap*2,sizeof(float));
                       fx->dwr=0; fx->dfb=0.38f; fx->dmix=0.9f; }
            fx->nbq=0; break;
        case FX_REVERB: /* reverb simple: delay corto muy realimentado + filtrado */
            if(ch==0){ fx->dsamp=(int)(fs*0.045);             /* 45 ms */
                       fx->dcap=(fs)*2; fx->dbuf=(float*)calloc((size_t)fx->dcap*2,sizeof(float));
                       fx->dwr=0; fx->dfb=0.72f; fx->dmix=0.8f; }
            bq_lowshelf(&fx->bq[ch][0],fs,250,-2.0);          /* oscurecer la cola */
            bq_highshelf(&fx->bq[ch][1],fs,6000,-4.0);
            fx->nbq=2; break;
        }
    }
}
void nova_fx_free(NovaFx*fx){ if(!fx) return; if(fx->tbuf){ free(fx->tbuf); fx->tbuf=NULL; } if(fx->dbuf){ free(fx->dbuf); fx->dbuf=NULL; } }
void nova_fx_set_amount(NovaFx*fx,float a){ fx->amount=a<0?0:(a>1?1:a); }

void nova_fx_process(NovaFx*fx,float*buf,int frames,int fs){
    if(fx->bypass) return;
    if(fx->type==FX_DELAY || fx->type==FX_REVERB){
        if(!fx->dbuf || fx->dcap<=0) return;
        int cap=fx->dcap, ds=fx->dsamp; float fb=fx->dfb, mix=fx->dmix*fx->amount;
        int isRev=(fx->type==FX_REVERB);
        for(int n=0;n<frames;n++){
            int rd=((fx->dwr-ds)%cap+cap)%cap;
            for(int ch=0;ch<2;ch++){
                float in=buf[n*2+ch];
                float wet=fx->dbuf[rd*2+ch];
                if(isRev){ double lp=fx->env[ch]*0.6 + wet*0.4; fx->env[ch]=lp; wet=(float)lp; }
                fx->dbuf[fx->dwr*2+ch] = in + fb*wet;      /* realimentacion */
                buf[n*2+ch] = in + mix*wet;                /* seco + humedo */
            }
            fx->dwr=(fx->dwr+1)%cap;
        }
        return;
    }
    if(fx->type==FX_TUNE){
        if(!fx->tbuf) return;
        /* 1) detectar tono por autocorrelacion sobre el mono del bloque */
        int N=frames<2048?frames:2048;
        float mono[2048];
        for(int n=0;n<N;n++) mono[n]=0.5f*(buf[n*2]+buf[n*2+1]);
        int minLag=fs/800, maxLag=fs/80; if(maxLag>N-1)maxLag=N-1;
        double best=0; int bestLag=0;
        for(int lag=minLag;lag<=maxLag;lag++){ double s=0;
            for(int n=0;n<N-lag;n++) s+=mono[n]*mono[n+lag];
            if(s>best){best=s;bestLag=lag;} }
        if(bestLag>0 && best>1e-4){
            double f=(double)fs/bestLag;
            double semis=12.0*log2(f/440.0);
            double target=440.0*pow(2.0, floor(semis+0.5)/12.0);
            double ratio=target/f; if(ratio<0.7)ratio=0.7; if(ratio>1.5)ratio=1.5;
            double eff=1.0+fx->amount*(ratio-1.0);
            fx->tratio=fx->tratio*0.85+eff*0.15;   /* suavizar */
        }
        /* 2) desplazamiento granular hacia el tono corregido */
        double ratio=fx->tratio; int G=fs/20;      /* grano ~50ms */
        for(int n=0;n<frames;n++){
            float in=0.5f*(buf[n*2]+buf[n*2+1]);
            fx->tbuf[fx->twr % fx->tcap]=in;
            double ph=fx->tphase, ph2=fmod(ph+0.5,1.0);
            int r1=fx->twr-(int)(G*ph), r2=fx->twr-(int)(G*ph2);
            float s1=fx->tbuf[((r1%fx->tcap)+fx->tcap)%fx->tcap];
            float s2=fx->tbuf[((r2%fx->tcap)+fx->tcap)%fx->tcap];
            float out=(float)(s1*sin(M_PI*ph)+s2*sin(M_PI*ph2));
            fx->tphase+=(1.0-ratio)/G; if(fx->tphase>=1)fx->tphase-=1; if(fx->tphase<0)fx->tphase+=1;
            fx->twr++;
            buf[n*2]=out; buf[n*2+1]=out;
        }
        return;
    }
    double atkC=exp(-1.0/(0.005*fs)), relC=exp(-1.0/(0.12*fs));
    for(int n=0;n<frames;n++){
        double L=buf[n*2], R=buf[n*2+1];
        /* EQ biquads */
        for(int s=0;s<fx->nbq;s++){ L=bq(&fx->bq[0][s],L); R=bq(&fx->bq[1][s],R); }
        if(fx->type==FX_TONO || fx->type==FX_GTR){
            double g=1+fx->drive*4;
            L=tanh(L*g)/tanh(g); R=tanh(R*g)/tanh(g);
        }
        if(fx->type==FX_GTR){
            /* compresor sencillo */
            double lvl=fabs(L)>fabs(R)?fabs(L):fabs(R);
            double c=(lvl>fx->env[0])?atkC:relC;
            fx->env[0]=c*fx->env[0]+(1-c)*lvl;
            double thr=0.3, gr=1.0;
            if(fx->env[0]>thr) gr=thr/fx->env[0];
            gr=1-(1-gr)*fx->amount;
            L*=gr*fx->makeup; R*=gr*fx->makeup;
            /* anchura M/S */
            double m=(L+R)*0.5, s=(L-R)*0.5*fx->width;
            L=m+s; R=m-s;
        }
        if(fx->type==FX_DUCK){
            /* ducking: la propia envolvente reduce la ganancia (pumping) */
            double lvl=fabs(L)>fabs(R)?fabs(L):fabs(R);
            double c=(lvl>fx->env[0])?atkC:relC;
            fx->env[0]=c*fx->env[0]+(1-c)*lvl;
            double duck=1.0-fx->amount*0.8*(fx->env[0]<1?fx->env[0]:1);
            L*=duck; R*=duck;
        }
        buf[n*2]=(float)L; buf[n*2+1]=(float)R;
    }
}
