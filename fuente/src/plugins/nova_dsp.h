/* NovaDAW3 - utilidades DSP compartidas por los plugins (biquad RBJ). */
#ifndef NOVA_DSP_H
#define NOVA_DSP_H
#include <math.h>

#ifndef NOVA_PI
#define NOVA_PI 3.14159265358979323846
#endif

/* Evita picos de CPU por números denormales cuando el audio decae a silencio
   (colas de reverb/delay, estados de filtros). Activa FTZ+DAZ en SSE/SSE2,
   que cubre el cálculo en float y double de x86-64. Llamar al inicio de cada process(). */
#if defined(__SSE2__) || defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#include <pmmintrin.h>
static inline void nova_denormals_off(){ _mm_setcsr(_mm_getcsr() | 0x8040); } /* FTZ(0x8000)|DAZ(0x0040) */
#else
static inline void nova_denormals_off(){}
#endif

struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0;
    double z1=0,z2=0;   /* estado (forma directa II transpuesta) */
    void reset(){ z1=z2=0; }
    inline double process(double x){
        double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return y;
    }
    void setPeaking(double sr,double f,double Q,double gainDb){
        if(f<10)f=10; if(f>sr*0.49)f=sr*0.49; if(Q<0.05)Q=0.05;
        double A=pow(10.0,gainDb/40.0), w=2*NOVA_PI*f/sr, cs=cos(w), sn=sin(w);
        double al=sn/(2*Q);
        double a0=1+al/A;
        b0=(1+al*A)/a0; b1=(-2*cs)/a0; b2=(1-al*A)/a0;
        a1=(-2*cs)/a0; a2=(1-al/A)/a0;
    }
    void setLowShelf(double sr,double f,double gainDb){
        if(f<10)f=10; if(f>sr*0.49)f=sr*0.49;
        double A=pow(10.0,gainDb/40.0), w=2*NOVA_PI*f/sr, cs=cos(w), sn=sin(w);
        double S=1.0, beta=sqrt(A)/ (0.5*(A+1.0/A)*(1.0/S-1.0)+1.0>0? 1.0:1.0);
        double al=sn/2*sqrt((A+1/A)*(1/0.9-1)+2);
        double a0=(A+1)+(A-1)*cs+2*sqrt(A)*al;
        b0=A*((A+1)-(A-1)*cs+2*sqrt(A)*al)/a0;
        b1=2*A*((A-1)-(A+1)*cs)/a0;
        b2=A*((A+1)-(A-1)*cs-2*sqrt(A)*al)/a0;
        a1=-2*((A-1)+(A+1)*cs)/a0;
        a2=((A+1)+(A-1)*cs-2*sqrt(A)*al)/a0;
        (void)beta;
    }
    void setHighShelf(double sr,double f,double gainDb){
        if(f<10)f=10; if(f>sr*0.49)f=sr*0.49;
        double A=pow(10.0,gainDb/40.0), w=2*NOVA_PI*f/sr, cs=cos(w), sn=sin(w);
        double al=sn/2*sqrt((A+1/A)*(1/0.9-1)+2);
        double a0=(A+1)-(A-1)*cs+2*sqrt(A)*al;
        b0=A*((A+1)+(A-1)*cs+2*sqrt(A)*al)/a0;
        b1=-2*A*((A-1)+(A+1)*cs)/a0;
        b2=A*((A+1)+(A-1)*cs-2*sqrt(A)*al)/a0;
        a1=2*((A-1)-(A+1)*cs)/a0;
        a2=((A+1)-(A-1)*cs-2*sqrt(A)*al)/a0;
    }
    void setLowpass(double sr,double f,double Q=0.707){
        if(f<10)f=10; if(f>sr*0.49)f=sr*0.49; if(Q<0.05)Q=0.05;
        double w=2*NOVA_PI*f/sr, cs=cos(w), sn=sin(w), al=sn/(2*Q);
        double a0=1+al;
        b0=((1-cs)/2)/a0; b1=(1-cs)/a0; b2=((1-cs)/2)/a0;
        a1=(-2*cs)/a0; a2=(1-al)/a0;
    }
    void setHighpass(double sr,double f,double Q=0.707){
        if(f<10)f=10; if(f>sr*0.49)f=sr*0.49; if(Q<0.05)Q=0.05;
        double w=2*NOVA_PI*f/sr, cs=cos(w), sn=sin(w), al=sn/(2*Q);
        double a0=1+al;
        b0=((1+cs)/2)/a0; b1=-(1+cs)/a0; b2=((1+cs)/2)/a0;
        a1=(-2*cs)/a0; a2=(1-al)/a0;
    }
};

static inline double nova_db2lin(double db){ return pow(10.0, db/20.0); }

#endif
