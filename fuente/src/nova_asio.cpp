/* NovaDAW3 — host ASIO. Windows: carga el driver ASIO por COM y bombea audio.
   No-Windows: stub (0 drivers) para poder compilar/verificar la GUI en Linux. */
#include "nova_asio.h"
#include <string.h>
#include <stdlib.h>
#include <cstdint>
#include <math.h>

static char g_err[256] = "";
static void seterr(const char* s){ strncpy(g_err,s,sizeof(g_err)-1); g_err[sizeof(g_err)-1]=0; }
extern "C" const char* nova_asio_last_error(void){ return g_err; }

#ifdef _WIN32
#include <windows.h>
#include <objbase.h>
#include <stdio.h>

/* ------------------------------------------------------------------ */
/* Tipos e interfaz ASIO (definición mínima propia; el driver es COM)  */
/* ------------------------------------------------------------------ */
typedef long ASIOBool;
typedef long ASIOError;
typedef long ASIOSampleType;
#define ASE_OK 0
#define ASIOTrue 1
#define ASIOFalse 0
/* tipos de muestra habituales en Windows */
enum { ASIOSTInt16LSB=16, ASIOSTInt24LSB=17, ASIOSTInt32LSB=18, ASIOSTFloat32LSB=19,
       ASIOSTFloat64LSB=20, ASIOSTInt32LSB16=24, ASIOSTInt32LSB18=21,
       ASIOSTInt32LSB20=22, ASIOSTInt32LSB24=23 };

typedef struct ASIOChannelInfo {
    long channel; ASIOBool isInput; ASIOBool isActive; long channelGroup;
    ASIOSampleType type; char name[32];
} ASIOChannelInfo;

typedef struct ASIOBufferInfo {
    ASIOBool isInput; long channelNum; void* buffers[2];
} ASIOBufferInfo;

typedef struct ASIOTimeStamp { long hi, lo; } ASIOTimeStamp;
typedef struct ASIOSamples   { long hi, lo; } ASIOSamples;

typedef struct ASIOCallbacks {
    void      (*bufferSwitch)(long doubleBufferIndex, ASIOBool directProcess);
    void      (*sampleRateDidChange)(double sRate);
    long      (*asioMessage)(long selector, long value, void* message, double* opt);
    void*     (*bufferSwitchTimeInfo)(void* params, long index, ASIOBool directProcess);
} ASIOCallbacks;

class IASIO : public IUnknown {
public:
    virtual ASIOBool  init(void* sysHandle) = 0;
    virtual void      getDriverName(char* name) = 0;
    virtual long      getDriverVersion() = 0;
    virtual void      getErrorMessage(char* string) = 0;
    virtual ASIOError start() = 0;
    virtual ASIOError stop() = 0;
    virtual ASIOError getChannels(long* numInputChannels, long* numOutputChannels) = 0;
    virtual ASIOError getLatencies(long* inputLatency, long* outputLatency) = 0;
    virtual ASIOError getBufferSize(long* minSize, long* maxSize, long* preferredSize, long* granularity) = 0;
    virtual ASIOError canSampleRate(double sampleRate) = 0;
    virtual ASIOError getSampleRate(double* sampleRate) = 0;
    virtual ASIOError setSampleRate(double sampleRate) = 0;
    virtual ASIOError getClockSources(void* clocks, long* numSources) = 0;
    virtual ASIOError setClockSource(long reference) = 0;
    virtual ASIOError getSamplePosition(ASIOSamples* sPos, ASIOTimeStamp* tStamp) = 0;
    virtual ASIOError getChannelInfo(ASIOChannelInfo* info) = 0;
    virtual ASIOError createBuffers(ASIOBufferInfo* bufferInfos, long numChannels, long bufferSize, ASIOCallbacks* callbacks) = 0;
    virtual ASIOError disposeBuffers() = 0;
    virtual ASIOError controlPanel() = 0;
    virtual ASIOError future(long selector, void* opt) = 0;
    virtual ASIOError outputReady() = 0;
};

/* ------------------------------------------------------------------ */
/* Enumeración de drivers desde el registro (HKLM\SOFTWARE\ASIO)        */
/* ------------------------------------------------------------------ */
#define MAXDRV 32
typedef struct { char name[128]; char clsid[64]; } DrvEntry;
static DrvEntry g_drv[MAXDRV];
static int g_ndrv = -1;

static void enum_drivers(void){
    g_ndrv = 0;
    HKEY root;
    /* los drivers ASIO de 64 bits están en la vista normal del registro */
    if(RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\ASIO", 0, KEY_READ, &root)!=ERROR_SUCCESS)
        return;
    char sub[256]; DWORD i=0, len;
    while(g_ndrv<MAXDRV){
        len=sizeof(sub);
        if(RegEnumKeyExA(root, i++, sub, &len, 0,0,0,0)!=ERROR_SUCCESS) break;
        HKEY k;
        if(RegOpenKeyExA(root, sub, 0, KEY_READ, &k)==ERROR_SUCCESS){
            char clsid[64]=""; DWORD cl=sizeof(clsid), type=0;
            if(RegQueryValueExA(k,"CLSID",0,&type,(LPBYTE)clsid,&cl)==ERROR_SUCCESS && clsid[0]){
                DrvEntry* e=&g_drv[g_ndrv++];
                strncpy(e->name, sub, sizeof(e->name)-1); e->name[sizeof(e->name)-1]=0;
                strncpy(e->clsid, clsid, sizeof(e->clsid)-1); e->clsid[sizeof(e->clsid)-1]=0;
            }
            RegCloseKey(k);
        }
    }
    RegCloseKey(root);
}

/* ------------------------------------------------------------------ */
/* Estado del stream activo                                            */
/* ------------------------------------------------------------------ */
static IASIO*      g_iasio = NULL;
static int         g_active = -1;
static void*       g_hwnd = NULL;
static NovaEngine* g_eng = NULL;
static long        g_bufFrames = 0;
static long        g_latIn = 0, g_latOut = 0;   /* latencia ASIO (frames) entrada/salida */
static long        g_nIn=0, g_nOut=0;
static int         g_useIn=0, g_useOut=0;           /* canales realmente abiertos */
static ASIOBufferInfo g_bi[8];
static ASIOSampleType g_typeOut[2], g_typeIn[2];
static float*      g_mix = NULL;                    /* buffer de mezcla estéreo del motor */
static int         g_coinit = 0;

/* captura (grabación) */
static volatile int g_recArm = 0;
static float*  g_cap = NULL; static size_t g_capLen=0, g_capCap=0; static int g_capCh=2;
static volatile float g_recLevel = 0.0f;   // nivel de pico en vivo (0..1)

static ASIOCallbacks g_cb;

/* --- conversión de tipos de muestra --- */
static inline void writeOut(void* buf, long frame, ASIOSampleType t, float v){
    if(v>1)v=1; if(v<-1)v=-1;
    switch(t){
    case ASIOSTInt32LSB: ((int32_t*)buf)[frame]=(int32_t)(v*2147483647.0f); break;
    case ASIOSTInt16LSB: ((int16_t*)buf)[frame]=(int16_t)(v*32767.0f); break;
    case ASIOSTFloat32LSB: ((float*)buf)[frame]=v; break;
    case ASIOSTInt24LSB: { int32_t s=(int32_t)(v*8388607.0f); unsigned char* p=((unsigned char*)buf)+frame*3;
                           p[0]=s&0xff; p[1]=(s>>8)&0xff; p[2]=(s>>16)&0xff; } break;
    case ASIOSTInt32LSB16: ((int32_t*)buf)[frame]=(int32_t)(v*32767.0f); break;
    case ASIOSTInt32LSB24: ((int32_t*)buf)[frame]=(int32_t)(v*8388607.0f); break;
    default: ((int32_t*)buf)[frame]=(int32_t)(v*2147483647.0f); break;
    }
}
static inline float readIn(void* buf, long frame, ASIOSampleType t){
    switch(t){
    case ASIOSTInt32LSB: return ((int32_t*)buf)[frame]/2147483648.0f;
    case ASIOSTInt16LSB: return ((int16_t*)buf)[frame]/32768.0f;
    case ASIOSTFloat32LSB: return ((float*)buf)[frame];
    case ASIOSTInt24LSB: { unsigned char* p=((unsigned char*)buf)+frame*3;
                           int32_t s=(p[0])|(p[1]<<8)|(p[2]<<16); if(s&0x800000)s|=~0xffffff; return s/8388608.0f; }
    case ASIOSTInt32LSB16: return ((int32_t*)buf)[frame]/32768.0f;
    case ASIOSTInt32LSB24: return ((int32_t*)buf)[frame]/8388608.0f;
    default: return ((int32_t*)buf)[frame]/2147483648.0f;
    }
}

static void cap_append2(float l, float r){
    // El búfer se pre-reserva en rec_start y NO se reasigna aquí: así el hilo de
    // dibujo (nova_asio_rec_peaks) nunca lee un puntero liberado por un realloc.
    if(!g_cap || g_capLen+2 > g_capCap) return;   // lleno: dejar de añadir (sin realloc)
    g_cap[g_capLen++]=l; g_cap[g_capLen++]=r;
}

/* --- callback principal del driver: aquí se mueve el audio --- */
static void onBufferSwitch(long index, ASIOBool /*direct*/){
    if(!g_eng || !g_mix){ return; }
    /* 1) render del motor -> g_mix (estéreo intercalado) */
    nova_render(g_eng, g_mix, g_bufFrames);
    /* 2) a las salidas del driver */
    for(int c=0;c<g_useOut;c++){
        void* ob=NULL; ASIOSampleType t=g_typeOut[c];
        for(int b=0;b<g_useOut+g_useIn;b++) if(!g_bi[b].isInput && g_bi[b].channelNum==c){ ob=g_bi[b].buffers[index]; break; }
        if(!ob) continue;
        for(long n=0;n<g_bufFrames;n++) writeOut(ob,n,t, g_mix[n*2 + (c<2?c:0)]);
    }
    /* 3) de las entradas del driver (si grabando) */
    if(g_recArm && g_useIn>0){
        void *i0=NULL,*i1=NULL; ASIOSampleType t0=g_typeIn[0], t1=g_typeIn[g_useIn>1?1:0];
        for(int b=0;b<g_useOut+g_useIn;b++) if(g_bi[b].isInput){ if(g_bi[b].channelNum==0)i0=g_bi[b].buffers[index];
                                                                 else if(g_bi[b].channelNum==1)i1=g_bi[b].buffers[index]; }
        float pk=0.0f;
        for(long n=0;n<g_bufFrames;n++){
            float l=i0?readIn(i0,n,t0):0.0f;
            float r=i1?readIn(i1,n,t1):l;
            cap_append2(l,r);
            float a=fabsf(l)>fabsf(r)?fabsf(l):fabsf(r); if(a>pk)pk=a;
        }
        g_recLevel=pk;
    }
    if(g_iasio) g_iasio->outputReady();
}
static void onRateChange(double){}
static long onMessage(long selector, long value, void*, double*){
    /* respuestas mínimas: selector 1=kAsioSelectorSupported, 4=kAsioEngineVersion,
       6=kAsioResetRequest, 7=kAsioBufferSizeChange, etc. */
    switch(selector){
    case 1: /* kAsioSelectorSupported */
        if(value==2||value==4||value==5) return 1; return 0; /* EngineVersion, ResetRequest, ... */
    case 4: return 2;   /* kAsioEngineVersion */
    default: return 0;
    }
}
static void* onBufferSwitchTI(void* params, long index, ASIOBool direct){ onBufferSwitch(index,direct); return params; }

/* ------------------------------------------------------------------ */
/* API pública                                                        */
/* ------------------------------------------------------------------ */
extern "C" int nova_asio_num_drivers(void){ if(g_ndrv<0) enum_drivers(); return g_ndrv; }
extern "C" const char* nova_asio_driver_name(int i){ if(g_ndrv<0) enum_drivers(); return (i>=0&&i<g_ndrv)?g_drv[i].name:NULL; }
extern "C" void nova_asio_set_hwnd(void* h){ g_hwnd=h; }
extern "C" int nova_asio_is_running(void){ return g_iasio!=NULL; }
extern "C" const char* nova_asio_active_name(void){ return (g_active>=0&&g_active<g_ndrv)?g_drv[g_active].name:""; }
extern "C" int nova_asio_buffer_frames(void){ return (int)g_bufFrames; }
extern "C" int nova_asio_total_latency_frames(void){ return (int)(g_latIn+g_latOut); }  /* round-trip entrada+salida */
extern "C" int nova_asio_output_latency_frames(void){ return (int)g_latOut; }            /* latencia de salida (para el cursor) */
extern "C" int nova_asio_rec_active(void){ return g_recArm; }
extern "C" int nova_asio_inputs(void){ return g_useIn; }
extern "C" float nova_asio_rec_level(void){ return g_recLevel; }
extern "C" int nova_asio_rec_peaks(float* out, int want){
    if(!out||want<=0) return 0; long frames=(long)(g_capLen/2); if(frames<=0) return 0;
    for(int i=0;i<want;i++){ long a=(long)((double)i/want*frames), b=(long)((double)(i+1)/want*frames);
        if(b<=a)b=a+1; if(b>frames)b=frames; float mx=0;
        for(long s=a;s<b;s++){ float l=fabsf(g_cap[s*2]), r=fabsf(g_cap[s*2+1]); float v=l>r?l:r; if(v>mx)mx=v; }
        out[i]=mx>1?1:mx; }
    return want;
}

static IASIO* load_driver(int index){
    if(g_ndrv<0) enum_drivers();
    if(index<0||index>=g_ndrv){ seterr("índice de driver ASIO fuera de rango"); return NULL; }
    if(!g_coinit){ CoInitialize(NULL); g_coinit=1; }
    WCHAR wclsid[64]; MultiByteToWideChar(CP_ACP,0,g_drv[index].clsid,-1,wclsid,64);
    CLSID clsid;
    if(CLSIDFromString(wclsid,&clsid)!=S_OK){ seterr("CLSID del driver ASIO no válido"); return NULL; }
    IASIO* drv=NULL;
    /* el truco ASIO: el IID coincide con el CLSID */
    if(CoCreateInstance(clsid, NULL, CLSCTX_INPROC_SERVER, clsid, (void**)&drv)!=S_OK || !drv){
        seterr("no se pudo crear la instancia COM del driver ASIO"); return NULL; }
    return drv;
}

extern "C" int nova_asio_control_panel(int index){
    IASIO* drv = (g_iasio && g_active==index)? g_iasio : load_driver(index);
    if(!drv) return 0;
    void* hwnd = g_hwnd? g_hwnd : (void*)GetDesktopWindow();
    bool temp = (drv!=g_iasio);
    if(temp){ if(!drv->init(hwnd)){ char m[128]=""; drv->getErrorMessage(m); seterr(m[0]?m:"init() del driver falló"); drv->Release(); return 0; } }
    drv->controlPanel();
    if(temp){ drv->Release(); }
    return 1;
}

extern "C" int nova_asio_start(NovaEngine* eng, int index, int sampleRate,
                               int* outLat, int* outSR){
    if(g_iasio) nova_asio_stop();
    g_eng=eng;
    IASIO* drv=load_driver(index);
    if(!drv) return 0;
    void* hwnd = g_hwnd? g_hwnd : (void*)GetDesktopWindow();
    if(!drv->init(hwnd)){ char m[128]=""; drv->getErrorMessage(m); seterr(m[0]?m:"init() del driver ASIO falló"); drv->Release(); return 0; }

    long nin=0,nout=0;
    if(drv->getChannels(&nin,&nout)!=ASE_OK || nout<1){ seterr("getChannels falló / sin salidas"); drv->Release(); return 0; }
    g_nIn=nin; g_nOut=nout;

    long mn=0,mx=0,pref=0,gran=0;
    if(drv->getBufferSize(&mn,&mx,&pref,&gran)!=ASE_OK || pref<1){ seterr("getBufferSize falló"); drv->Release(); return 0; }
    g_bufFrames=pref;

    double sr=sampleRate>0?sampleRate:48000;
    if(drv->canSampleRate(sr)==ASE_OK) drv->setSampleRate(sr);
    double real=sr; drv->getSampleRate(&real);
    if(outSR) *outSR=(int)(real+0.5);

    /* abrir 2 salidas + hasta 2 entradas */
    g_useOut = nout>=2?2:1;
    g_useIn  = nin>=2?2:(nin>=1?1:0);
    int nb=0;
    for(int c=0;c<g_useOut;c++){ g_bi[nb].isInput=ASIOFalse; g_bi[nb].channelNum=c; g_bi[nb].buffers[0]=g_bi[nb].buffers[1]=NULL; nb++; }
    for(int c=0;c<g_useIn;c++){ g_bi[nb].isInput=ASIOTrue; g_bi[nb].channelNum=c; g_bi[nb].buffers[0]=g_bi[nb].buffers[1]=NULL; nb++; }

    g_cb.bufferSwitch=onBufferSwitch; g_cb.sampleRateDidChange=onRateChange;
    g_cb.asioMessage=onMessage; g_cb.bufferSwitchTimeInfo=onBufferSwitchTI;

    if(drv->createBuffers(g_bi, nb, g_bufFrames, &g_cb)!=ASE_OK){ seterr("createBuffers falló"); drv->Release(); return 0; }

    /* tipos de muestra por canal */
    for(int c=0;c<g_useOut;c++){ ASIOChannelInfo ci; memset(&ci,0,sizeof(ci)); ci.channel=c; ci.isInput=ASIOFalse;
        if(drv->getChannelInfo(&ci)==ASE_OK) g_typeOut[c]=ci.type; else g_typeOut[c]=ASIOSTInt32LSB; }
    for(int c=0;c<g_useIn;c++){ ASIOChannelInfo ci; memset(&ci,0,sizeof(ci)); ci.channel=c; ci.isInput=ASIOTrue;
        if(drv->getChannelInfo(&ci)==ASE_OK) g_typeIn[c]=ci.type; else g_typeIn[c]=ASIOSTInt32LSB; }

    free(g_mix); g_mix=(float*)calloc((size_t)g_bufFrames*2,sizeof(float));

    long li=0,lo=0; drv->getLatencies(&li,&lo); if(outLat) *outLat=(int)lo;
    g_latIn=li; g_latOut=lo;   /* guardadas para compensar la latencia al grabar */

    if(drv->start()!=ASE_OK){ seterr("start() del driver ASIO falló"); drv->disposeBuffers(); drv->Release(); free(g_mix); g_mix=NULL; return 0; }

    g_iasio=drv; g_active=index; seterr("");
    return 1;
}

extern "C" void nova_asio_stop(void){
    if(!g_iasio) return;
    g_iasio->stop();
    g_iasio->disposeBuffers();
    g_iasio->Release();
    g_iasio=NULL; g_active=-1;
    free(g_mix); g_mix=NULL;
    g_recArm=0;
}

extern "C" int nova_asio_rec_start(void){
    if(!g_iasio){ seterr("ASIO no está activo"); return 0; }
    if(g_useIn<1){ seterr("el driver ASIO no expone entradas"); return 0; }
    free(g_cap); g_cap=NULL; g_capLen=0; g_capCap=0; g_capCh=2;
    // Pre-reserva un búfer FIJO (no se reasigna durante la captura -> sin carrera
    // con el dibujo en vivo). Prueba duraciones decrecientes si falta memoria.
    { const size_t secs[]={600,360,180,120,60,30}; // 10,6,3,2,1,0.5 min estéreo @48k
      for(size_t k=0;k<6;k++){ size_t cap=(size_t)48000*2*secs[k];
          g_cap=(float*)malloc(cap*sizeof(float)); if(g_cap){ g_capCap=cap; break; } } }
    if(!g_cap){ seterr("sin memoria para el búfer de grabación"); return 0; }
    g_capLen=0; g_recArm=1; return 1;
}
extern "C" int nova_asio_rec_stop(float** pcm, int* frames, int* ch){
    g_recArm=0;
    if(ch)*ch=2;
    if(frames)*frames=(int)(g_capLen/2);
    if(pcm)*pcm=g_cap; else free(g_cap);
    g_cap=NULL; g_capLen=g_capCap=0;
    return 1;
}

#else  /* ----------------- no Windows: stub ----------------- */
extern "C" int  nova_asio_num_drivers(void){ return 0; }
extern "C" const char* nova_asio_driver_name(int){ return NULL; }
extern "C" void nova_asio_set_hwnd(void*){}
extern "C" int  nova_asio_start(NovaEngine*,int,int,int*,int*){ seterr("ASIO solo está disponible en Windows"); return 0; }
extern "C" void nova_asio_stop(void){}
extern "C" int  nova_asio_is_running(void){ return 0; }
extern "C" const char* nova_asio_active_name(void){ return ""; }
extern "C" int  nova_asio_buffer_frames(void){ return 0; }
extern "C" int  nova_asio_total_latency_frames(void){ return 0; }
extern "C" int  nova_asio_output_latency_frames(void){ return 0; }
extern "C" int  nova_asio_control_panel(int){ return 0; }
extern "C" int  nova_asio_rec_start(void){ return 0; }
extern "C" int  nova_asio_rec_stop(float** pcm,int* frames,int* ch){ if(pcm)*pcm=NULL; if(frames)*frames=0; if(ch)*ch=2; return 0; }
extern "C" int  nova_asio_rec_active(void){ return 0; }
extern "C" int  nova_asio_inputs(void){ return 0; }
extern "C" float nova_asio_rec_level(void){ return 0.0f; }
extern "C" int  nova_asio_rec_peaks(float* out,int want){ (void)out;(void)want; return 0; }
#endif
