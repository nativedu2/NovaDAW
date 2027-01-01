/* NovaDAW3 — motor de audio en C (implementacion) */
#include "nova_core.h"
#include "nova_synth.h"
#include "nova_fx.h"
#include "nova_midi.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---- shim de hilos/mutex (Win32 nativo o pthread) ---- */
#ifdef _WIN32
  #include <windows.h>
  typedef CRITICAL_SECTION nmutex;
  static void nm_init(nmutex*m){ InitializeCriticalSection(m); }
  static void nm_destroy(nmutex*m){ DeleteCriticalSection(m); }
  static void nm_lock(nmutex*m){ EnterCriticalSection(m); }
  static int  nm_trylock(nmutex*m){ return TryEnterCriticalSection(m)!=0; }
  static void nm_unlock(nmutex*m){ LeaveCriticalSection(m); }
  static void nm_sleep_ms(int ms){ Sleep(ms); }
  typedef HANDLE nthread;
#else
  #include <pthread.h>
  #include <unistd.h>
  typedef pthread_mutex_t nmutex;
  static void nm_init(nmutex*m){ pthread_mutex_init(m,0); }
  static void nm_destroy(nmutex*m){ pthread_mutex_destroy(m); }
  static void nm_lock(nmutex*m){ pthread_mutex_lock(m); }
  static int  nm_trylock(nmutex*m){ return pthread_mutex_trylock(m)==0; }
  static void nm_unlock(nmutex*m){ pthread_mutex_unlock(m); }
  static void nm_sleep_ms(int ms){ usleep(ms*1000); }
  typedef pthread_t nthread;
#endif

/* ---- lector de WAV por bloques (para streaming desde disco) ---- */
#pragma pack(push,1)
typedef struct { char id[4]; uint32_t sz; } Chunk;
#pragma pack(pop)
typedef struct {
    FILE* f;
    long  dataPos;        /* offset de bytes al primer sample */
    int   frames, channels, rate, bits, fmt;
    int   bytesPerSample; /* por muestra (no por frame) */
    int   srcCh;          /* canales reales en el archivo (antes de limitar a 2) */
} NovaWav;

static int nova_wav_open(NovaWav* w, const char* path){
    memset(w,0,sizeof(*w));
    w->f=fopen(path,"rb"); if(!w->f) return 0;
    char riff[12];
    if(fread(riff,1,12,w->f)!=12 || memcmp(riff,"RIFF",4) || memcmp(riff+8,"WAVE",4)){ fclose(w->f); w->f=0; return 0; }
    int ch=2,rate=48000,bits=16,fmt=1; long dataPos=0; uint32_t dataSz=0;
    Chunk c;
    while(fread(&c,1,8,w->f)==8){
        if(!memcmp(c.id,"fmt ",4)){
            unsigned char b[40]; uint32_t n=c.sz>40?40:c.sz; fread(b,1,n,w->f);
            fmt=b[0]|(b[1]<<8); ch=b[2]|(b[3]<<8);
            rate=b[4]|(b[5]<<8)|(b[6]<<16)|(b[7]<<24);
            bits=b[14]|(b[15]<<8);
            if(c.sz>n) fseek(w->f,c.sz-n,SEEK_CUR);
        } else if(!memcmp(c.id,"data",4)){
            dataPos=ftell(w->f); dataSz=c.sz; fseek(w->f,c.sz,SEEK_CUR);
        } else fseek(w->f,c.sz,SEEK_CUR);
        if(c.sz&1) fseek(w->f,1,SEEK_CUR);
    }
    if(!dataPos){ fclose(w->f); w->f=0; return 0; }
    w->srcCh = ch<1?1:ch;
    w->channels = ch<1?1:(ch>2?2:ch);
    w->rate=rate; w->bits=bits; w->fmt=fmt;
    w->bytesPerSample = bits/8; if(w->bytesPerSample<1) w->bytesPerSample=2;
    w->dataPos=dataPos;
    w->frames = (int)(dataSz/((uint32_t)w->bytesPerSample*w->srcCh));
    return 1;
}
/* lee nFrames desde startFrame -> out intercalado (w->channels canales, max 2).
   Devuelve frames leidos (0 si EOF o error). Rellena de ceros lo que falte. */
static int nova_wav_read(NovaWav* w, long startFrame, int nFrames, float* out){
    if(!w->f || nFrames<=0) return 0;
    int oc=w->channels, sc=w->srcCh;
    if(startFrame<0){ /* zona previa: ceros */ int pad=(int)(-startFrame); if(pad>nFrames)pad=nFrames;
        memset(out,0,sizeof(float)*pad*oc);
        if(pad>=nFrames) return nFrames;
        int got=nova_wav_read(w,0,nFrames-pad,out+(size_t)pad*oc);
        return pad+got; }
    if(startFrame>=w->frames){ memset(out,0,sizeof(float)*nFrames*oc); return 0; }
    int avail=w->frames-(int)startFrame; int rd = nFrames<avail?nFrames:avail;
    long byteOff = w->dataPos + startFrame*(long)w->bytesPerSample*sc;
    if(fseek(w->f, byteOff, SEEK_SET)!=0){ memset(out,0,sizeof(float)*nFrames*oc); return 0; }
    for(int i=0;i<rd;i++){
        for(int chn=0; chn<sc; chn++){
            float v=0;
            if(w->fmt==3 && w->bits==32){ float t; if(fread(&t,4,1,w->f)==1)v=t; }
            else if(w->bits==16){ int16_t t; if(fread(&t,2,1,w->f)==1)v=t/32768.0f; }
            else if(w->bits==24){ unsigned char b[3]; if(fread(b,1,3,w->f)==3){ int32_t t=(b[0]<<8)|(b[1]<<16)|(b[2]<<24); v=t/2147483648.0f; } }
            else if(w->bits==32){ int32_t t; if(fread(&t,4,1,w->f)==1)v=t/2147483648.0f; }
            if(chn<oc) out[i*oc+chn]=v;            /* vuelca a los canales de salida (<=2) */
            else if(oc==1) out[i]+=v;              /* downmix extra a mono si hiciera falta */
        }
        if(oc==2 && sc==1) out[i*2+1]=out[i*2];    /* mono -> estereo */
    }
    if(rd<nFrames) memset(out+(size_t)rd*oc, 0, sizeof(float)*(nFrames-rd)*oc);
    return rd;
}
static void nova_wav_close(NovaWav* w){ if(w && w->f){ fclose(w->f); w->f=0; } }

#define MAX_TRACKS 64
#define MAX_CLIPS  512
#define NOVA_MAX_GBUS 24
/* streaming: ventana del buffer circular y margenes (en frames @ SR del motor) */
#define STREAM_RING_FR   (48000*4)   /* ~4 s por clip en streaming */
#define STREAM_PREROLL   (48000/4)   /* 0.25 s antes del cabezal */
#define STREAM_UNDERRUN_FALLBACK 8   /* tras N underruns, vuelve a RAM */

typedef struct {
    float *pcm;        /* intercalado (fuente en RAM; NULL si está en streaming) */
    int    frames;
    int    channels;
    double startSample;
    float  gain;       /* ganancia lineal del clip (1.0 = 0 dB) */
    float  pan;        /* panorama del clip (0=izq,0.5=centro,1=der) */
    /* --- streaming desde disco --- */
    int    streamed;   /* 1 = se lee del WAV por bloques en vez de RAM */
    NovaWav wav;       /* archivo abierto (si streamed) */
    char   path[1024]; /* ruta del WAV temporal (para la vuelta a RAM) */
    float *ring, *stage; /* buffer circular vivo + buffer de relleno */
    int    ringCap;    /* capacidad en frames */
    long   winStart;   /* primer frame del clip disponible en 'ring' */
    int    winLen;     /* frames válidos en 'ring' */
    int    underruns;  /* cuántas veces el disco no llegó a tiempo */
    nmutex lock;       /* protege ring/winStart/winLen (swap, microsegundos) */
    int    lockInit;
} Clip;

typedef struct {
    char   name[64];
    float  gain;       /* 0..1 lineal */
    float  pan;        /* 0..1 */
    int    mute, solo;
    Clip   clips[MAX_CLIPS];
    int    nclips;
    float  level;      /* medidor */
    NovaFx fx[8];      /* cadena de efectos */
    int    nfx;
    float  sendA, sendB, sendC, sendD;   /* envios a los retornos A/B/C/D (0..1) */
    int    sendPre;        /* 1 = envios pre-fader; 0 = post-fader (por defecto) */
    int    busRole;        /* 0=pista normal, 1=retorno A, 2=retorno B, 3=retorno C, 4=retorno D */
    int    outTarget;      /* destino: 0=Master,1=Ret A,2=Ret B,10+g=Grupo g,100+t=Pista t */
    float* tin;            /* bus de ENTRADA: audio enrutado desde otras pistas */
    int    monMode;        /* monitorización (como Ableton): 0=In, 1=Auto, 2=Off */
    int    armed;          /* pista armada para grabar */
    float  levelRMS;       /* medidor RMS (además del pico en 'level') */
    int    tapPoint;       /* punto de toma de la salida ruteada: 0=post-FX(pre-fader), 1=pre-FX, 2=post-mixer */
    int    rackOn;         /* 1 = RACK: las cadenas de efectos se procesan en PARALELO y se suman */
    float  chainGain[4];   /* ganancia de cada cadena paralela del rack (0..1+) */
} Track;

struct NovaEngine {
    int    sr;
    double bpm;
    int    playing;
    double posSample;      /* cabezal en muestras */
    double loopA, loopB;   /* en muestras */
    int    loopOn;
    Track  tracks[MAX_TRACKS];
    int    ntracks;
    int    busSrc[MAX_TRACKS];       /* 1 = esta pista es FUENTE de bus (instrumento multisalida ruteado): se procesa siempre para llenar sus buses */
    float  masterLevel;
    float  masterGain;
    int    limiterOn;
    int    anySolo;
    float *scratch;        /* buffer de trabajo por pista */
    float *tapbuf;         /* copia pre-FX para el punto de toma "Pre FX" del ruteo */
    float *rackacc, *racktmp;  /* acumulador y copia por cadena para el RACK paralelo */
    int    scratchCap;     /* frames */
    float *busA, *busB, *busC, *busD;    /* buses de retorno A/B/C/D (suma de los envios) */
    /* --- buses de GRUPO (suman sus pistas con fader+FX antes del master) --- */
    float *gbus[NOVA_MAX_GBUS];      /* buffer estéreo por grupo */
    float  gGainL[NOVA_MAX_GBUS], gGainR[NOVA_MAX_GBUS];
    int    gDest[NOVA_MAX_GBUS];     /* 0=master,1=busA,2=busB,10+g=grupo padre */
    int    gIndent[NOVA_MAX_GBUS];   /* para procesar de dentro a fuera */
    int    gMute[NOVA_MAX_GBUS];
    float  gLevel[NOVA_MAX_GBUS];
    float  gSend[NOVA_MAX_GBUS][4];   /* reenvíos del grupo a los retornos A/B/C/D (0..1) */
    int    ngbus;
    nova_track_fx_cb groupFxCb;      /* FX/plugins de cada grupo (vía C++) */
    void*  groupFxUd;
    int    tsNum;          /* numerador de compas (para acentos) */
    int    metro;          /* metronomo on/off */
    double clickT;         /* muestras desde el ultimo click (-1 inactivo) */
    int    lastBeatInt, clickAccent;
    double swing;          /* 0..0.66: retardo de la corchea impar (groove) */
    int    lastSub;        /* ultima corchea sonada */
    nova_track_fx_cb trackFxCb;  /* post-FX por pista (plugins CLAP via C++) */
    void*  trackFxUd;
    /* --- streaming desde disco --- */
    int    streamingEnabled;     /* el usuario lo activó (solo motor en tiempo real) */
    int    streamRunning;        /* el hilo lector está vivo */
    int    streamStop;           /* señal para que el hilo termine */
    nthread streamThread;
    int    hasStreamed;          /* hay al menos un clip en streaming */
    /* --- captura interna (resample / bounce): graba el audio YA PROCESADO de una pista --- */
    int    capTrack;             /* pista a capturar (post-FX, pre-fader); -1 = inactivo */
    float* capBuf;               /* PCM estéreo capturado (intercalado L,R) */
    long   capLen;               /* frames capturados */
    long   capCap;               /* capacidad en frames */
    /* --- captura MULTIPISTA: hasta 16 pistas a la vez (grabar en varias pistas de audio) --- */
    int    capTrk[16];           /* pista de cada ranura de captura */
    float* capB[16];             /* buffer de cada ranura */
    long   capL[16], capC[16];   /* frames y capacidad de cada ranura */
    int    ncap;                 /* nº de ranuras activas */
};

void nova_set_track_fx_cb(NovaEngine*e, nova_track_fx_cb cb, void* ud){ if(e){ e->trackFxCb=cb; e->trackFxUd=ud; } }

static double spb(NovaEngine *e){ return (double)e->sr * 60.0 / e->bpm; } /* muestras por beat */

NovaEngine* nova_create(int sampleRate){
    NovaEngine *e = (NovaEngine*)calloc(1,sizeof(NovaEngine));
    e->sr = sampleRate>0?sampleRate:48000;
    e->bpm = 120.0; e->playing=0; e->posSample=0; e->loopOn=0;
    e->scratchCap=8192;
    e->scratch=(float*)malloc(sizeof(float)*e->scratchCap*2);
    e->tapbuf=(float*)malloc(sizeof(float)*e->scratchCap*2);
    e->rackacc=(float*)malloc(sizeof(float)*e->scratchCap*2);
    e->racktmp=(float*)malloc(sizeof(float)*e->scratchCap*2);
    e->busA=(float*)malloc(sizeof(float)*e->scratchCap*2);
    e->busB=(float*)malloc(sizeof(float)*e->scratchCap*2);
    e->busC=(float*)malloc(sizeof(float)*e->scratchCap*2);
    e->busD=(float*)malloc(sizeof(float)*e->scratchCap*2);
    e->tsNum=4; e->metro=0; e->clickT=-1; e->lastBeatInt=-1; e->clickAccent=0;
    e->swing=0; e->lastSub=-1;
    e->masterGain=1.0f; e->limiterOn=1;
    e->capTrack=-1; e->capBuf=0; e->capLen=0; e->capCap=0;
    e->ncap=0; for(int i=0;i<16;i++){ e->capB[i]=0; e->capTrk[i]=-1; e->capL[i]=0; e->capC[i]=0; }
    for(int i=0;i<MAX_TRACKS;i++) e->busSrc[i]=0;
    return e;
}
/* --- Captura interna (resample/bounce) de una o VARIAS pistas ya procesadas --- */
static void nova_cap_clear(NovaEngine*e){
    if(!e) return;
    for(int i=0;i<e->ncap;i++){ if(e->capB[i]) free(e->capB[i]); e->capB[i]=0; e->capL[i]=0; e->capC[i]=0; e->capTrk[i]=-1; }
    e->ncap=0;
}
void nova_capture_start(NovaEngine*e,int track){   /* empieza DE NUEVO capturando solo esta pista */
    if(!e) return;
    nova_cap_clear(e);
    nova_capture_add(e,track);
}
void nova_capture_add(NovaEngine*e,int track){     /* añade otra pista al conjunto de captura */
    if(!e || track<0 || e->ncap>=16) return;
    for(int i=0;i<e->ncap;i++) if(e->capTrk[i]==track) return;   /* ya está */
    int s=e->ncap++;
    e->capTrk[s]=track; e->capC[s]=(long)e->sr*2*60; e->capB[s]=(float*)malloc(sizeof(float)*e->capC[s]); e->capL[s]=0;
}
int nova_capture_active(NovaEngine*e){ return (e && e->ncap>0)?1:0; }
int nova_capture_count(NovaEngine*e){ return e? e->ncap:0; }
int nova_capture_slot_track(NovaEngine*e,int slot){ return (e&&slot>=0&&slot<e->ncap)? e->capTrk[slot] : -1; }
/* Entrega el PCM de la ranura 'slot' (el llamante hace free). Devuelve 1 si hay audio. */
int nova_capture_take(NovaEngine*e,int slot,float** pcm,int* frames,int* channels){
    if(!e||slot<0||slot>=e->ncap){ if(pcm)*pcm=0; if(frames)*frames=0; return 0; }
    if(pcm)*pcm=e->capB[slot]; if(frames)*frames=(int)e->capL[slot]; if(channels)*channels=2;
    int ok=(e->capB[slot] && e->capL[slot]>0)?1:0;
    e->capB[slot]=0; e->capL[slot]=0; e->capC[slot]=0;   /* la propiedad pasa al llamante */
    return ok;
}
void nova_capture_reset(NovaEngine*e){ nova_cap_clear(e); }   /* termina la captura (tras recoger) */
/* Compat: detiene y entrega la PRIMERA ranura; limpia el resto. */
int nova_capture_stop(NovaEngine*e,float** pcm,int* frames,int* channels){
    if(!e){ if(pcm)*pcm=0; if(frames)*frames=0; return 0; }
    int ok = nova_capture_take(e,0,pcm,frames,channels);
    nova_cap_clear(e);
    return ok;
}
void nova_set_master_gain(NovaEngine*e,float g){ if(e) e->masterGain=g<0?0:(g>2?2:g); }
void nova_set_limiter(NovaEngine*e,int on){ if(e) e->limiterOn=on; }
const char* nova_track_name(NovaEngine*e,int i){ Track*t=(e&&i>=0&&i<e->ntracks)?&e->tracks[i]:0; return t?t->name:""; }
float nova_track_get_gain(NovaEngine*e,int i){ Track*t=(e&&i>=0&&i<e->ntracks)?&e->tracks[i]:0; return t?t->gain:0; }
float nova_track_get_pan(NovaEngine*e,int i){ Track*t=(e&&i>=0&&i<e->ntracks)?&e->tracks[i]:0; return t?t->pan:0.5f; }
void nova_set_metro(NovaEngine*e,int on){ if(e) e->metro=on; }
int  nova_get_metro(NovaEngine*e){ return e?e->metro:0; }
void nova_set_ts_num(NovaEngine*e,int n){ if(e&&n>0) e->tsNum=n; }
int  nova_get_ts_num(NovaEngine*e){ return (e&&e->tsNum>0)? e->tsNum : 4; }
static void nova_stream_stop(NovaEngine*e);
void nova_destroy(NovaEngine *e){
    if(!e) return;
    nova_stream_stop(e);                 /* para el hilo lector antes de liberar nada */
    for(int t=0;t<e->ntracks;t++){
        for(int c=0;c<e->tracks[t].nclips;c++){
            Clip*cl=&e->tracks[t].clips[c];
            free(cl->pcm);
            if(cl->streamed || cl->ring){ nova_wav_close(&cl->wav); free(cl->ring); free(cl->stage);
                if(cl->lockInit) nm_destroy(&cl->lock); }
        }
        for(int k=0;k<e->tracks[t].nfx;k++) nova_fx_free(&e->tracks[t].fx[k]);
    }
    free(e->scratch); free(e->tapbuf); free(e->rackacc); free(e->racktmp); free(e->busA); free(e->busB); free(e->busC); free(e->busD);
    for(int g=0;g<NOVA_MAX_GBUS;g++) if(e->gbus[g]) free(e->gbus[g]);
    for(int t=0;t<e->ntracks;t++) if(e->tracks[t].tin) free(e->tracks[t].tin);
    if(e->capBuf) free(e->capBuf);
    for(int i=0;i<16;i++) if(e->capB[i]) free(e->capB[i]);
    free(e);
}

int nova_track_add_fx(NovaEngine*e,int i,int type){
    Track*t=(e&&i>=0&&i<e->ntracks)?&e->tracks[i]:NULL;
    if(!t||t->nfx>=8) return -1;
    nova_fx_init(&t->fx[t->nfx],type,e->sr);
    return t->nfx++;
}
void nova_track_fx_amount(NovaEngine*e,int i,int fxi,float a){
    Track*t=(e&&i>=0&&i<e->ntracks)?&e->tracks[i]:NULL;
    if(t&&fxi>=0&&fxi<t->nfx) nova_fx_set_amount(&t->fx[fxi],a);
}

void nova_play(NovaEngine*e){ if(e) e->playing=1; }
void nova_stop(NovaEngine*e){ if(e){ e->playing=0; } }
int  nova_is_playing(NovaEngine*e){ return e?e->playing:0; }
void nova_set_bpm(NovaEngine*e,double b){ if(e&&b>1) e->bpm=b; }
double nova_get_bpm(NovaEngine*e){ return e?e->bpm:120.0; }
void nova_set_pos_beat(NovaEngine*e,double beat){ if(e){ e->posSample=beat*spb(e); e->lastSub=(int)floor(e->posSample/(spb(e)*0.5))-1; } }
void nova_set_swing(NovaEngine*e,double s){ if(e){ e->swing=(s<0?0:(s>0.66?0.66:s)); } }
double nova_get_swing(NovaEngine*e){ return e?e->swing:0; }
double nova_get_pos_beat(NovaEngine*e){ return e? e->posSample/spb(e):0; }
void nova_set_loop(NovaEngine*e,double a,double b,int on){ if(e){ e->loopA=a*spb(e); e->loopB=b*spb(e); e->loopOn=on; } }

int nova_add_track(NovaEngine*e,const char*name){
    if(!e||e->ntracks>=MAX_TRACKS) return -1;
    Track *t=&e->tracks[e->ntracks];
    memset(t,0,sizeof(Track));
    strncpy(t->name,name?name:"",63);
    t->gain=0.8f; t->pan=0.5f; t->monMode=1;   /* por defecto Auto (no suprimir clips) */
    for(int c=0;c<4;c++) t->chainGain[c]=1.0f; /* ganancias del rack por defecto a la unidad */
    t->tin=(float*)malloc(sizeof(float)*e->scratchCap*2);   // bus de entrada (routing pista->pista)
    return e->ntracks++;
}
static Track* tk(NovaEngine*e,int i){ return (e&&i>=0&&i<e->ntracks)?&e->tracks[i]:NULL; }
void nova_track_gain(NovaEngine*e,int i,float g){ Track*t=tk(e,i); if(t)t->gain=g<0?0:(g>2?2:g); }   /* hasta +6 dB (como Ableton) */
void nova_track_pan (NovaEngine*e,int i,float p){ Track*t=tk(e,i); if(t)t->pan=p<0?0:(p>1?1:p); }
void nova_track_sends(NovaEngine*e,int i,float a,float b){ Track*t=tk(e,i); if(t){ t->sendA=a<0?0:(a>1?1:a); t->sendB=b<0?0:(b>1?1:b); } }
void nova_track_sends_cd(NovaEngine*e,int i,float c,float d){ Track*t=tk(e,i); if(t){ t->sendC=c<0?0:(c>1?1:c); t->sendD=d<0?0:(d>1?1:d); } }
void nova_track_send_pre(NovaEngine*e,int i,int pre){ Track*t=tk(e,i); if(t) t->sendPre=pre?1:0; }
void nova_track_role (NovaEngine*e,int i,int role){ Track*t=tk(e,i); if(t) t->busRole=role; }
void nova_track_monitor(NovaEngine*e,int i,int mode){ Track*t=tk(e,i); if(t) t->monMode=mode; }
void nova_track_arm    (NovaEngine*e,int i,int on){ Track*t=tk(e,i); if(t) t->armed=on?1:0; }
void nova_track_tap    (NovaEngine*e,int i,int tap){ Track*t=tk(e,i); if(t) t->tapPoint=tap; }
void nova_track_rack   (NovaEngine*e,int i,int on){ Track*t=tk(e,i); if(t) t->rackOn=on?1:0; }
void nova_track_rack_gain(NovaEngine*e,int i,int ch,float g){ Track*t=tk(e,i); if(t&&ch>=0&&ch<4) t->chainGain[ch]=g<0?0:g; }
void nova_track_fx_chain(NovaEngine*e,int i,int fxi,int ch){ Track*t=tk(e,i); if(t&&fxi>=0&&fxi<t->nfx&&ch>=0&&ch<4) t->fx[fxi].chain=ch; }
float nova_track_level_rms(NovaEngine*e,int i){ Track*t=tk(e,i); return t?t->levelRMS:0; }
void nova_track_out  (NovaEngine*e,int i,int target){ Track*t=tk(e,i); if(t){
    if(target<0) target=0;
    else if(target>=100){ int dt=target-100; if(dt<0||dt>=e->ntracks||dt==i) target=0; }   /* pista destino válida (no a sí misma) */
    else if(target>=10){ if(target-10>=e->ngbus) target=0; }
    else if(target>2) target=0;
    t->outTarget=target; } }
/* --- buses de grupo --- */
void nova_set_group_count(NovaEngine*e,int n){ if(!e)return; if(n<0)n=0; if(n>NOVA_MAX_GBUS)n=NOVA_MAX_GBUS;
    for(int g=0;g<n;g++){ if(!e->gbus[g]) e->gbus[g]=(float*)malloc(sizeof(float)*e->scratchCap*2);
        e->gGainL[g]=e->gGainR[g]=1.0f; e->gDest[g]=0; e->gIndent[g]=0; e->gMute[g]=0; e->gLevel[g]=0; }
    e->ngbus=n; }
void nova_group_setup(NovaEngine*e,int g,float gain,float pan,int dest,int indent,int mute){
    if(!e||g<0||g>=e->ngbus)return; if(gain<0)gain=0;
    e->gGainL[g]=gain*cosf(pan*1.5708f); e->gGainR[g]=gain*sinf(pan*1.5708f);
    if(dest<0)dest=0; if(dest>2 && dest<10)dest=0; if(dest>=10 && dest-10>=e->ngbus)dest=0;
    e->gDest[g]=dest; e->gIndent[g]=indent; e->gMute[g]=mute?1:0; }
void nova_set_group_fx_cb(NovaEngine*e,nova_track_fx_cb cb,void* ud){ if(e){ e->groupFxCb=cb; e->groupFxUd=ud; } }
void nova_set_bus_source(NovaEngine*e,int track,int on){ if(e&&track>=0&&track<MAX_TRACKS) e->busSrc[track]=on?1:0; }
void nova_clear_bus_sources(NovaEngine*e){ if(e) for(int i=0;i<MAX_TRACKS;i++) e->busSrc[i]=0; }
void nova_group_sends(NovaEngine*e,int g,float a,float b,float c,float d){ if(!e||g<0||g>=e->ngbus)return;
    e->gSend[g][0]=a<0?0:a; e->gSend[g][1]=b<0?0:b; e->gSend[g][2]=c<0?0:c; e->gSend[g][3]=d<0?0:d; }
float nova_group_level(NovaEngine*e,int g){ return (e&&g>=0&&g<e->ngbus)?e->gLevel[g]:0; }
void nova_group_fader(NovaEngine*e,int g,float gain,float pan,int mute){ if(!e||g<0||g>=e->ngbus)return; if(gain<0)gain=0;
    e->gGainL[g]=gain*cosf(pan*1.5708f); e->gGainR[g]=gain*sinf(pan*1.5708f); e->gMute[g]=mute?1:0; }
void nova_track_mute(NovaEngine*e,int i,int m){ Track*t=tk(e,i); if(t)t->mute=m; }
void nova_track_solo(NovaEngine*e,int i,int s){ Track*t=tk(e,i); if(t){t->solo=s;
    e->anySolo=0; for(int k=0;k<e->ntracks;k++) if(e->tracks[k].solo) e->anySolo=1; } }
int  nova_track_count(NovaEngine*e){ return e?e->ntracks:0; }
float nova_track_level(NovaEngine*e,int i){ Track*t=tk(e,i); return t?t->level:0; }
float nova_master_level(NovaEngine*e){ return e?e->masterLevel:0; }

int nova_add_clip(NovaEngine*e,int i,const float*pcm,int frames,int ch,double startBeat){
    Track*t=tk(e,i); if(!t||t->nclips>=MAX_CLIPS||frames<=0) return -1;
    Clip*c=&t->clips[t->nclips];
    c->channels = ch<1?1:(ch>2?2:ch);
    c->frames=frames;
    c->pcm=(float*)malloc(sizeof(float)*frames*c->channels);
    memcpy(c->pcm,pcm,sizeof(float)*frames*c->channels);
    c->startSample=startBeat*spb(e);
    c->gain=1.0f; c->pan=0.5f;
    return t->nclips++;
}
/* ganancia (lineal) de un clip ya añadido; aplicada en tiempo real en la mezcla */
void nova_clip_gain(NovaEngine*e,int i,int c,float g){
    Track*t=tk(e,i); if(!t||c<0||c>=t->nclips) return; t->clips[c].gain=g<0?0:g;
}
void nova_clip_pan(NovaEngine*e,int i,int c,float p){
    Track*t=tk(e,i); if(!t||c<0||c>=t->nclips) return; t->clips[c].pan=p<0?0:(p>1?1:p);
}

/* ---------------- STREAMING DE CLIPS DESDE DISCO ---------------- */
void nova_set_streaming(NovaEngine*e,int on){ if(e) e->streamingEnabled=on?1:0; }
int  nova_get_streaming(NovaEngine*e){ return e?e->streamingEnabled:0; }

/* Añade un clip que se leerá del WAV 'path' por bloques (sin cargarlo entero en RAM).
   El WAV ya contiene el audio final del clip (warp/pitch/fundidos aplicados al
   generarlo). frames/ch son los del archivo (deben coincidir). */
int nova_add_clip_stream(NovaEngine*e,int i,const char*path,int frames,int ch,double startBeat){
    Track*t=tk(e,i); if(!t||t->nclips>=MAX_CLIPS||frames<=0||!path) return -1;
    Clip*c=&t->clips[t->nclips];
    memset(c,0,sizeof(Clip));
    if(!nova_wav_open(&c->wav, path)) return -1;         /* si falla, el llamador usa RAM */
    c->channels = c->wav.channels;
    c->frames   = c->wav.frames>0? c->wav.frames : frames;
    c->startSample=startBeat*spb(e);
    c->gain=1.0f; c->pan=0.5f;
    c->streamed=1;
    strncpy(c->path, path, sizeof(c->path)-1);
    c->ringCap = STREAM_RING_FR;
    c->ring =(float*)malloc(sizeof(float)*c->ringCap*c->channels);
    c->stage=(float*)malloc(sizeof(float)*c->ringCap*c->channels);
    if(!c->ring||!c->stage){ nova_wav_close(&c->wav); free(c->ring); free(c->stage); return -1; }
    c->winStart=0; c->winLen=0; c->underruns=0;
    nm_init(&c->lock); c->lockInit=1;
    e->hasStreamed=1;
    return t->nclips++;
}

/* rellena el buffer circular de un clip en streaming segun el cabezal actual.
   Corre SOLO en el hilo lector (nunca en el callback de audio). */
static void stream_fill_clip(NovaEngine*e, Clip*c){
    if(!c->streamed || !c->ring) return;
    long cur = (long)(e->posSample - c->startSample);     /* frame actual dentro del clip */
    long target = cur - STREAM_PREROLL; if(target<0) target=0;
    /* ¿hace falta recargar? si la ventana no cubre [cur, cur+mitad) o se quedó atras */
    long need = cur + c->ringCap/2;
    int cover = (c->winLen>0 && target>=c->winStart && need <= c->winStart + c->winLen);
    if(cover) return;
    /* leer una ventana nueva a 'stage' (sin cerrojo: el callback no toca 'stage') */
    int got = nova_wav_read(&c->wav, target, c->ringCap, c->stage);
    /* publicar: intercambiar ring<->stage bajo cerrojo (solo punteros/enteros) */
    nm_lock(&c->lock);
    float* tmp=c->ring; c->ring=c->stage; c->stage=tmp;
    c->winStart=target; c->winLen = got>0? got : c->ringCap;  /* si got==0 (mas alla del fin) marca ventana de ceros */
    if(got<=0) c->winLen=c->ringCap;
    nm_unlock(&c->lock);
    /* vuelta a RAM si el disco no da abasto */
    if(c->underruns > STREAM_UNDERRUN_FALLBACK){
        int fr=0,ch=0,rate=0; float* full=nova_load_wav(c->path,&fr,&ch,&rate);
        if(full && fr>0){
            nm_lock(&c->lock);
            c->pcm=full; c->frames=fr; c->channels=(ch>2?2:(ch<1?1:ch));
            c->streamed=0;                 /* el callback pasara a leer de RAM */
            nm_unlock(&c->lock);
            nova_wav_close(&c->wav);
        }
    }
}

#ifdef _WIN32
static DWORD WINAPI stream_thread_fn(LPVOID ud){
#else
static void* stream_thread_fn(void* ud){
#endif
    NovaEngine* e=(NovaEngine*)ud;
    while(!e->streamStop){
        if(e->playing){
            for(int t=0;t<e->ntracks && !e->streamStop;t++){
                Track*tr=&e->tracks[t];
                for(int ci=0;ci<tr->nclips && !e->streamStop;ci++)
                    if(tr->clips[ci].streamed) stream_fill_clip(e,&tr->clips[ci]);
            }
        }
        nm_sleep_ms(4);
    }
#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

/* prellena todos los clips en streaming y arranca el hilo lector. Lo llama
   la capa C++ al terminar de construir el motor (solo el de tiempo real). */
void nova_stream_start(NovaEngine*e){
    if(!e || !e->hasStreamed || e->streamRunning) return;
    for(int t=0;t<e->ntracks;t++){ Track*tr=&e->tracks[t];
        for(int ci=0;ci<tr->nclips;ci++){ Clip*c=&tr->clips[ci];
            if(c->streamed && c->ring){ int got=nova_wav_read(&c->wav,0,c->ringCap,c->ring);
                c->winStart=0; c->winLen= got>0?got:c->ringCap; } } }
    e->streamStop=0;
#ifdef _WIN32
    e->streamThread=CreateThread(NULL,0,stream_thread_fn,e,0,NULL);
    e->streamRunning = e->streamThread!=NULL;
#else
    e->streamRunning = (pthread_create(&e->streamThread,NULL,stream_thread_fn,e)==0);
#endif
}
static void nova_stream_stop(NovaEngine*e){
    if(!e || !e->streamRunning) return;
    e->streamStop=1;
#ifdef _WIN32
    WaitForSingleObject(e->streamThread, INFINITE); CloseHandle(e->streamThread);
#else
    pthread_join(e->streamThread,NULL);
#endif
    e->streamRunning=0;
}

int nova_add_tone(NovaEngine*e,int i,double freq,double startBeat,double lenBeats,float amp){
    Track*t=tk(e,i); if(!t) return -1;
    int frames=(int)(lenBeats*spb(e));
    if(frames<=0) return -1;
    float*buf=(float*)malloc(sizeof(float)*frames);
    double ph=0, dp=2.0*M_PI*freq/e->sr;
    for(int n=0;n<frames;n++){
        /* envolvente simple para que no "clicke" */
        double env=1.0; int fade=e->sr/100;
        if(n<fade) env=(double)n/fade;
        if(n>frames-fade) env=(double)(frames-n)/fade;
        buf[n]=(float)(amp*env*sin(ph)); ph+=dp;
    }
    int r=nova_add_clip(e,i,buf,frames,1,startBeat);
    free(buf);
    return r;
}

/* sampler (bajos realistas muestreados) */
extern int  nova_sampler_ready(void);
extern int  nova_sampler_has(const char* bank);
extern void nova_sampler_render_bank(const char* bank,double freq,int frames,int sr,float amp,float*out);

/* Rellena buf (frames mono) con la nota: sampler si el preset es muestreado, si no el sintetizador.
   Devuelve 1 si produjo algo. */
static int nova_render_note(NovaEngine*e,const char*preset,double freq,int frames,int sr,float amp,float*buf){
    const char* bank=0;
    if(preset && nova_sampler_ready()){
        if(strstr(preset,"Growly")||strstr(preset,"growly")) bank="growly";
        else if(strstr(preset,"Swag")||strstr(preset,"swag"))  bank="swag";
        if(bank && !nova_sampler_has(bank)) bank=0;
    }
    if(bank){ nova_sampler_render_bank(bank,freq,frames,sr,amp,buf); return 1; }
    const SynthPreset*p=nova_synth_find(preset);
    if(!p){ for(int n=0;n<frames;n++) buf[n]=0; return 0; }
    nova_synth_render(p,freq,frames,sr,amp,buf);
    return 1;
}

/* ===================== TOCAR EN VIVO CON TECLADO MIDI =====================
   El motor principal, al renderizar, consume los eventos MIDI nuevos y hace
   sonar el instrumento seleccionado en tiempo real (sampler o sintetizador). */
extern void nova_sampler_live_set_bank(const char* bank);
extern void nova_sampler_live_on(int pitch,int vel);
extern void nova_sampler_live_off(int pitch);
extern void nova_sampler_live_all_off(void);
extern void nova_sampler_live_render(int frames,int sr,float* outLR);

static NovaEngine* g_liveEng = NULL;     /* motor que suena en vivo (el principal) */
static int   g_liveOn = 0;               /* ¿tocar en vivo activado? */
static char  g_liveSound[64] = "";       /* instrumento actual */
static int   g_liveIsSampler = 0;        /* 1 = banco muestreado; 0 = sintetizador */
static double g_liTono=0.62,g_liLib=0.28,g_liPeg=0.5,g_liDrive=0.12,g_liNivel=0.85,g_liAtk=0.0;
static float  g_liveBendMul=1.0f;         /* MPE: multiplicador de frecuencia por pitch-bend del teclado */
extern void nova_sampler_live_set_bend(float mul);

/* voces del sintetizador en vivo (para presets no muestreados) */
typedef struct { int active,pitch; double ph,dp; float amp,env; int releasing; float lpf; } SynVoice;
#define NSYNV 24
static SynVoice g_sv[NSYNV];

void nova_live_attach(NovaEngine* e){ g_liveEng=e; }
void nova_live_enable(int on){ g_liveOn=on?1:0; if(!on){ for(int i=0;i<NSYNV;i++) g_sv[i].active=0; nova_sampler_live_all_off(); } }
int  nova_live_enabled(void){ return g_liveOn; }

void nova_live_set_instrument(const char* sound,double tono,double ataque,double liberacion,double pegada,double drive,double nivel){
    if(sound){ strncpy(g_liveSound,sound,sizeof(g_liveSound)-1); g_liveSound[sizeof(g_liveSound)-1]=0; }
    g_liTono=tono; g_liAtk=ataque; g_liLib=liberacion; g_liPeg=pegada; g_liDrive=drive; g_liNivel=nivel;
    const char* bank=0;
    if(nova_sampler_ready() && g_liveSound[0]){
        if(strstr(g_liveSound,"Growly")||strstr(g_liveSound,"growly")) bank="growly";
        else if(strstr(g_liveSound,"Swag")||strstr(g_liveSound,"swag")) bank="swag";
        if(bank && !nova_sampler_has(bank)) bank=0;
    }
    g_liveIsSampler = bank?1:0;
    if(bank) nova_sampler_live_set_bank(bank);
}

static void syn_note_on(int pitch,int vel){
    int idx=-1;
    for(int i=0;i<NSYNV;i++){ if(g_sv[i].active && g_sv[i].pitch==pitch){ idx=i; break; } }
    if(idx<0) for(int i=0;i<NSYNV;i++){ if(!g_sv[i].active){ idx=i; break; } }
    if(idx<0) idx=0;
    SynVoice* v=&g_sv[idx];
    v->active=1; v->pitch=pitch; v->ph=0; v->releasing=0; v->lpf=0;
    v->dp=2.0*M_PI*(440.0*pow(2.0,(pitch-69)/12.0))/(g_liveEng?g_liveEng->sr:48000);
    v->amp=0.20f+0.80f*(vel/127.0f); v->env=0.0f;
}
static void syn_note_off(int pitch){ for(int i=0;i<NSYNV;i++) if(g_sv[i].active&&g_sv[i].pitch==pitch&&!g_sv[i].releasing) g_sv[i].releasing=1; }

/* saw simple + LPF (tono) + pegada + drive + nivel; mezcla en outLR. */
static void syn_live_render(int frames,int sr,float* outLR){
    float fc=350.0f*powf(9000.0f/350.0f,(float)g_liTono);         /* corte del tono */
    float a=1.0f-expf(-2.0f*3.14159f*fc/sr);
    float atkStep=1.0f/((0.003f+0.15f*(float)g_liAtk)*sr);
    float relStep=1.0f/((0.04f+0.6f*(float)g_liLib)*sr);
    float drv=1.0f+6.0f*(float)g_liDrive;
    for(int i=0;i<NSYNV;i++){ SynVoice* v=&g_sv[i]; if(!v->active) continue;
        for(int n=0;n<frames;n++){
            double t=v->ph/(2.0*M_PI); float saw=(float)(2.0*(t-floor(t+0.5)));  /* -1..1 */
            v->lpf += a*(saw - v->lpf);
            if(!v->releasing){ v->env+=atkStep; if(v->env>1.0f)v->env=1.0f; }
            else { v->env-=relStep; if(v->env<=0.0f){ v->env=0; v->active=0; } }
            float x=v->lpf*v->amp*v->env;
            x=tanhf(x*drv)/tanhf(drv>1?drv:1.0f);                 /* drive */
            x*=(float)g_liNivel;
            outLR[n*2]+=x; outLR[n*2+1]+=x;
            v->ph+=v->dp*g_liveBendMul; if(v->ph>2.0*M_PI)v->ph-=2.0*M_PI;   // MPE pitch-bend
            if(!v->active) break;
        }
    }
}

/* Hook opcional: el MIDI en vivo se entrega también a un instrumento VST3 de la pista armada.
   Devuelve 1 si lo ha consumido (entonces NO disparamos el sintetizador interno, para no
   oír las dos cosas a la vez). Lo registra main.cpp con nova_set_live_midi_hook(). */
static int (*g_liveMidiHook)(unsigned char,unsigned char,unsigned char)=0;
void nova_set_live_midi_hook(int(*cb)(unsigned char,unsigned char,unsigned char)){ g_liveMidiHook=cb; }

/* Consume los eventos MIDI nuevos y mezcla las voces vivas en 'out' (solo motor principal). */
static void nova_live_pump_and_mix(NovaEngine*e,float*out,int nframes){
    if(e!=g_liveEng) return;    /* solo el motor principal */
    NovaMidiEvt ev[256];
    int got=nova_midi_poll(ev,256);
    for(int k=0;k<got;k++){
        unsigned char hi=ev[k].status&0xF0, d1=ev[k].data1, d2=ev[k].data2;
        /* El teclado va SIEMPRE al instrumento VST3 de la pista armada, si lo hay (aunque la
           monitorización interna esté apagada). Su audio lo genera el inserto de la pista. */
        int consumed = g_liveMidiHook ? g_liveMidiHook(ev[k].status, d1, d2) : 0;
        if(consumed) continue;
        if(!g_liveOn) continue;   /* sin instrumento VST3 ni monitorización interna: nada que disparar */
        if(hi==0x90 && d2>0){ if(g_liveIsSampler) nova_sampler_live_on(d1,d2); else syn_note_on(d1,d2); }
        else if(hi==0x80 || (hi==0x90 && d2==0)){ if(g_liveIsSampler) nova_sampler_live_off(d1); else syn_note_off(d1); }
        else if(hi==0xB0 && d1==123){ nova_sampler_live_all_off(); for(int i=0;i<NSYNV;i++) g_sv[i].active=0; }  /* all notes off */
        else if(hi==0xE0){ float semis=(((d2<<7)|d1)-8192)/8192.0f*2.0f;   /* MPE: ±2 semitonos */
            g_liveBendMul=powf(2.0f, semis/12.0f); nova_sampler_live_set_bend(g_liveBendMul); }
    }
    if(g_liveOn){ if(g_liveIsSampler) nova_sampler_live_render(nframes,e->sr,out);
                  else                syn_live_render(nframes,e->sr,out); }
}

int nova_add_note(NovaEngine*e,int i,const char*preset,double freq,double startBeat,double lenBeats,float amp){
    Track*t=tk(e,i);
    if(!t) return -1;
    int frames=(int)(lenBeats*spb(e));
    if(frames<=0) return -1;
    float*buf=(float*)malloc(sizeof(float)*frames);
    if(!nova_render_note(e,preset,freq,frames,e->sr,amp,buf)){ free(buf); return -1; }
    int r=nova_add_clip(e,i,buf,frames,1,startBeat);
    free(buf);
    return r;
}

/* Variante con el EDITOR DE INSTRUMENTO: aplica tono, ataque, liberación, pegada, drive y nivel. */
int nova_add_note_sh(NovaEngine*e,int i,const char*preset,double freq,double startBeat,double lenBeats,float amp,
                     double tono,double ataque,double liberacion,double pegada,double drive,double nivel){
    Track*t=tk(e,i);
    if(!t) return -1;
    int frames=(int)(lenBeats*spb(e));
    if(frames<=0) return -1;
    int sr=e->sr;
    float*buf=(float*)malloc(sizeof(float)*frames);
    if(!nova_render_note(e,preset,freq,frames,sr,amp,buf)){ free(buf); return -1; }
    /* TONO: paso-bajo de un polo. tono 0 -> oscuro (~350 Hz), 1 -> brillante (~9 kHz) */
    double fc = 350.0 * pow(9000.0/350.0, tono<0?0:(tono>1?1:tono));
    double a = 1.0 - exp(-2.0*3.14159265*fc/sr); double lp=0;
    /* ATAQUE (hasta 120 ms) y LIBERACIÓN (hasta 400 ms) */
    int aS=(int)(ataque*0.120*sr), rS=(int)(liberacion*0.400*sr);
    if(rS>frames) rS=frames; int relStart=frames-rS; if(relStart<0)relStart=0;
    double g=1.0+drive*5.0, gc=1.0/(1.0+drive*0.8);
    double pickHp=0;
    for(int n=0;n<frames;n++){
        double x=buf[n];
        /* pegada: click de ataque (ruido filtrado) muy corto */
        if(pegada>0.001){ double tms=1000.0*n/sr; if(tms<10.0){ double dec=exp(-tms/2.5);
            double nz=(double)rand()/RAND_MAX*2.0-1.0; double clk=nz-pickHp; pickHp=nz*0.5+pickHp*0.5;
            x += clk*dec*pegada*0.5; } }
        lp += a*(x-lp); x=lp;                       /* tono */
        if(drive>0.001) x = tanh(x*g)*gc;           /* drive */
        float env=1.0f;
        if(n<aS) env=aS?(float)n/aS:1.0f;
        else if(n>=relStart) env=rS?(float)(frames-n)/rS:0.0f;
        buf[n]=(float)(x*env*nivel*1.1);
    }
    int r=nova_add_clip(e,i,buf,frames,1,startBeat);
    free(buf);
    return r;
}

int nova_add_drum(NovaEngine*e,int i,const char*drum,double startBeat,float amp){
    int kind=nova_drum_find(drum);
    Track*t=tk(e,i);
    if(kind<0||!t) return -1;
    int frames=(int)(0.6*e->sr);
    float*buf=(float*)malloc(sizeof(float)*frames);
    nova_synth_drum(kind,frames,e->sr,amp,buf);
    int r=nova_add_clip(e,i,buf,frames,1,startBeat);
    free(buf);
    return r;
}

static inline float clipf(float x){ /* limitador suave */
    if(x> 0.98f) return 0.98f + 0.02f*tanhf((x-0.98f)*8);
    if(x<-0.98f) return -0.98f + 0.02f*tanhf((x+0.98f)*8);
    return x;
}

/* Callback de secuenciador: se llama una vez por bloque (solo el motor en vivo) con el rango
   de beats [startBeat, endBeat) y si está reproduciendo. Lo usa main.cpp para emitir las notas
   de los clips a los instrumentos VST3 en el momento correcto. */
static void (*g_seqCb)(void*,double,double,int)=0; static void* g_seqUd=0;
void nova_set_seq_cb(void(*cb)(void*,double,double,int), void* ud){ g_seqCb=cb; g_seqUd=ud; }

void nova_render(NovaEngine*e,float*out,int nframes){
    memset(out,0,sizeof(float)*nframes*2);
    if(!e) return;
    if(nframes>e->scratchCap) nframes=e->scratchCap;
    /* emitir al instrumento VST3 las notas de los clips que caen en este bloque */
    if(g_seqCb && e==g_liveEng){
        double sb=e->posSample/spb(e), eb=(e->posSample+nframes)/spb(e);
        g_seqCb(g_seqUd, sb, eb, e->playing);
    }
    float peakL=0,peakR=0;
    float *sc=e->scratch;
    memset(e->busA,0,sizeof(float)*nframes*2);   /* buses de retorno a cero */
    memset(e->busB,0,sizeof(float)*nframes*2);
    memset(e->busC,0,sizeof(float)*nframes*2);
    memset(e->busD,0,sizeof(float)*nframes*2);
    for(int g=0;g<e->ngbus;g++) if(e->gbus[g]) memset(e->gbus[g],0,sizeof(float)*nframes*2);  /* buses de grupo a cero */
    for(int t=0;t<e->ntracks;t++) if(e->tracks[t].tin) memset(e->tracks[t].tin,0,sizeof(float)*nframes*2);  /* buses de entrada a cero */
    for(int t=0;t<e->ntracks;t++) e->tracks[t].level=0;
    /* ¿hay un retorno A/B/C/D en solo? (para dejar que sus fuentes lo alimenten) */
    int soloRetA=0, soloRetB=0, soloRetC=0, soloRetD=0;
    for(int t=0;t<e->ntracks;t++){ Track*rt=&e->tracks[t];
        if(rt->busRole==1 && rt->solo) soloRetA=1; if(rt->busRole==2 && rt->solo) soloRetB=1;
        if(rt->busRole==3 && rt->solo) soloRetC=1; if(rt->busRole==4 && rt->solo) soloRetD=1; }
    /* --- ORDEN TOPOLÓGICO: una pista enrutada a otra (100+t) debe procesarse ANTES
       que su destino, para que éste reciba su señal en el bus de entrada. --- */
    int order[MAX_TRACKS], no=0, doneT[MAX_TRACKS];
    for(int t=0;t<e->ntracks;t++) doneT[t]=0;
    for(int guard=0; guard<e->ntracks+1 && no<e->ntracks; guard++){
        int progress=0;
        for(int t=0;t<e->ntracks;t++){ if(doneT[t]) continue;
            if(e->tracks[t].busRole){ doneT[t]=1; continue; }   /* los retornos no entran aquí */
            int ready=1;                                        /* ¿todas las fuentes que entran en t ya están hechas? */
            for(int s=0;s<e->ntracks;s++){ if(s==t||doneT[s]||e->tracks[s].busRole) continue;
                if(e->tracks[s].outTarget==100+t){ ready=0; break; } }
            if(ready){ order[no++]=t; doneT[t]=1; progress=1; }
        }
        if(!progress) break;   /* ciclo: añade el resto en orden de índice */
    }
    for(int t=0;t<e->ntracks;t++) if(!doneT[t] && !e->tracks[t].busRole){ order[no++]=t; doneT[t]=1; }
    for(int oi=0; oi<no; oi++){
        int t=order[oi];
        Track*tr=&e->tracks[t];
        tr->level=0;
        if(tr->busRole) continue;                /* los retornos se procesan en la 2a pasada */
        int isBusSrc = e->busSrc[t];             /* instrumento cuyo audio rutea otra pista: procesar SIEMPRE */
        if(tr->mute && !isBusSrc) continue;      /* muteado y no es fuente de bus: saltar del todo */
        int dryAud   = (!e->anySolo || tr->solo); /* suena en seco al master */
        int sendAudA = (!e->anySolo || tr->solo || (tr->sendA>0.0001f && soloRetA));
        int sendAudB = (!e->anySolo || tr->solo || (tr->sendB>0.0001f && soloRetB));
        int sendAudC = (!e->anySolo || tr->solo || (tr->sendC>0.0001f && soloRetC));
        int sendAudD = (!e->anySolo || tr->solo || (tr->sendD>0.0001f && soloRetD));
        if(!dryAud && !sendAudA && !sendAudB && !sendAudC && !sendAudD && !isBusSrc) continue;   /* nada que aportar y no es fuente */
        /* Si es fuente de bus pero no debería sonar (muteada o sin aportar por el solo), la procesamos
           igualmente para LLENAR SUS BUSES, pero no la enviamos al master ni a los retornos. */
        int outSilenced = isBusSrc && (tr->mute || (!dryAud && !sendAudA && !sendAudB && !sendAudC && !sendAudD));
        if(outSilenced){ dryAud=0; sendAudA=sendAudB=sendAudC=sendAudD=0; }
        memset(sc,0,sizeof(float)*nframes*2);
        float tpk=0;
        /* MONITORIZACIÓN (como Ableton): In => la pista pasa solo su ENTRADA (resample/ruteo) y
           SUPRIME sus clips (se convierte en un aux). Auto => suprime los clips solo si está armada.
           Off => siempre reproduce los clips. */
        int clipsSuppressed = (tr->monMode==0) || (tr->monMode==1 && tr->armed);
        /* clips -> scratch (seco, centrado) */
        if(e->playing && !clipsSuppressed) for(int c=0;c<tr->nclips;c++){
            Clip*cl=&tr->clips[c];
            float cg=cl->gain>0?cl->gain:1.0f;   // ganancia del clip (tiempo real)
            float cp=cl->pan;                    // panorama del clip
            float pl=cosf(cp*1.5708f)*1.4142f, pr=sinf(cp*1.5708f)*1.4142f;
            if(cl->streamed){
                /* lee del buffer circular; trylock para NO bloquear nunca el audio */
                if(!nm_trylock(&cl->lock)){ cl->underruns++; continue; }
                const float* ring=cl->ring; long ws=cl->winStart; int wl=cl->winLen; int ch=cl->channels;
                int missed=0;
                for(int n=0;n<nframes;n++){
                    double rel=(e->posSample+n)-cl->startSample;
                    if(rel<0||rel>=cl->frames) continue;
                    long ri=(long)rel - ws;
                    if(ri<0||ri>=wl){ missed=1; continue; }   // fuera de ventana (disco atrasado)
                    float sl,sr;
                    if(ch==2){ sl=ring[ri*2]; sr=ring[ri*2+1]; } else { sl=sr=ring[ri]; }
                    sl*=cg*pl; sr*=cg*pr; sc[n*2]+=sl; sc[n*2+1]+=sr;
                    float a=fabsf(sl); if(a>tpk)tpk=a;
                }
                nm_unlock(&cl->lock);
                if(missed) cl->underruns++;
            } else {
                for(int n=0;n<nframes;n++){
                    double rel=(e->posSample+n)-cl->startSample;
                    if(rel<0||rel>=cl->frames) continue;
                    int idx=(int)rel;
                    float sl,sr;
                    if(cl->channels==2){ sl=cl->pcm[idx*2]; sr=cl->pcm[idx*2+1]; }
                    else { sl=sr=cl->pcm[idx]; }
                    sl*=cg*pl; sr*=cg*pr; sc[n*2]+=sl; sc[n*2+1]+=sr;
                    float a=fabsf(sl); if(a>tpk)tpk=a;
                }
            }
        }
        /* audio recibido de otras pistas (routing pista->pista): entra ANTES de la cadena,
           para que pase por los efectos y el fader de esta pista (como "Audio To" de Ableton) */
        if(tr->tin){ for(int n=0;n<nframes;n++){ sc[n*2]+=tr->tin[n*2]; sc[n*2+1]+=tr->tin[n*2+1];
            float a=fabsf(tr->tin[n*2]); if(a>tpk)tpk=a; } }
        /* TOMA PRE-FX: guarda la señal ANTES de la cadena de efectos (para el ruteo "Pre FX") */
        if(tr->tapPoint==1 && e->tapbuf) memcpy(e->tapbuf, sc, sizeof(float)*nframes*2);
        /* cadena de efectos de la pista */
        /* CADENA DE EFECTOS: en serie, o en PARALELO si el rack está activo (como un Audio Effect Rack) */
        if(!tr->rackOn){
            for(int k=0;k<tr->nfx;k++) nova_fx_process(&tr->fx[k],sc,nframes,e->sr);
        } else if(e->rackacc && e->racktmp){
            memset(e->rackacc,0,sizeof(float)*nframes*2);
            for(int ch=0; ch<4; ch++){
                int has=0; for(int k=0;k<tr->nfx;k++) if(tr->fx[k].chain==ch){ has=1; break; }
                if(!has) continue;
                memcpy(e->racktmp, sc, sizeof(float)*nframes*2);        /* cada cadena parte de la señal de entrada */
                for(int k=0;k<tr->nfx;k++) if(tr->fx[k].chain==ch) nova_fx_process(&tr->fx[k],e->racktmp,nframes,e->sr);
                float cg = tr->chainGain[ch];
                for(int n=0;n<nframes*2;n++) e->rackacc[n] += e->racktmp[n]*cg;   /* suma de cadenas */
            }
            memcpy(sc, e->rackacc, sizeof(float)*nframes*2);
        }
        /* post-FX por pista (plugins CLAP, procesados en la capa C++) */
        if(e->trackFxCb) e->trackFxCb(e->trackFxUd, t, sc, nframes, e->sr);
        /* MEDIDOR RMS (media cuadrática del bloque, suavizada) */
        { double s2=0; for(int n=0;n<nframes;n++){ s2+=sc[n*2]*(double)sc[n*2]+sc[n*2+1]*(double)sc[n*2+1]; }
          float rms=(float)sqrt(s2/(nframes*2>0?nframes*2:1));
          tr->levelRMS = tr->levelRMS*0.6f + rms*0.4f; }
        /* --- CAPTURA INTERNA (resample/bounce), MULTIPISTA: guarda el audio ya procesado de esta
               pista (post-FX, pre-fader) en cada ranura de captura que la apunte. --- */
        if(e->playing){
            for(int s=0;s<e->ncap;s++){ if(e->capTrk[s]!=t || !e->capB[s]) continue;
                long need=(e->capL[s]+nframes)*2;
                if(need > e->capC[s]){ long nc=e->capC[s]*2; if(nc<need) nc=need+e->sr*2;
                    float* nb=(float*)realloc(e->capB[s],sizeof(float)*nc);
                    if(nb){ e->capB[s]=nb; e->capC[s]=nc; } }
                if((e->capL[s]+nframes)*2 <= e->capC[s]){
                    float* d=e->capB[s] + e->capL[s]*2;
                    for(int n=0;n<nframes;n++){ d[n*2]=sc[n*2]; d[n*2+1]=sc[n*2+1]; }
                    e->capL[s] += nframes;
                }
            }
        }
        /* ganancia + pan -> master (solo si suena en seco) */
        float pan=tr->pan;
        float gl=tr->gain*cosf(pan*1.5708f);
        float gr=tr->gain*sinf(pan*1.5708f);
        if(dryAud){
            /* destino: 0=Master,1=Ret A,2=Ret B,10+g=Grupo g,100+d=Pista d */
            float* dst = out;
            int toTrack=0;
            if(tr->outTarget==1) dst=e->busA; else if(tr->outTarget==2) dst=e->busB;
            else if(tr->outTarget==3) dst=e->busC; else if(tr->outTarget==4) dst=e->busD;
            else if(tr->outTarget>=100){ int d=tr->outTarget-100; if(d>=0&&d<e->ntracks&&e->tracks[d].tin){ dst=e->tracks[d].tin; toTrack=1; } }
            else if(tr->outTarget>=10 && tr->outTarget-10<e->ngbus && e->gbus[tr->outTarget-10]) dst=e->gbus[tr->outTarget-10];
            /* PUNTO DE TOMA del ruteo pista->pista (como Ableton):
               0 = Post Mixer (por defecto): después del fader y el pan (sc*gl/gr) = lo que se oiría.
               1 = Pre FX: la señal guardada antes de los efectos (tapbuf), sin fader.
               2 = Post FX: después de los efectos pero antes del fader (sc), sin fader.
               A Master/retornos/grupos siempre va post-mixer (como siempre). */
            if(toTrack && tr->tapPoint==1 && e->tapbuf){
                for(int n=0;n<nframes;n++){ dst[n*2]+=e->tapbuf[n*2]; dst[n*2+1]+=e->tapbuf[n*2+1]; }
            } else if(toTrack && tr->tapPoint==2){
                for(int n=0;n<nframes;n++){ dst[n*2]+=sc[n*2]; dst[n*2+1]+=sc[n*2+1]; }
            } else {
                for(int n=0;n<nframes;n++){ dst[n*2]+=sc[n*2]*gl; dst[n*2+1]+=sc[n*2+1]*gr; }
            }
            tr->level=tpk*tr->gain; }
        /* envios a los buses de retorno (post-fader por defecto; pre-fader si sendPre) */
        if(sendAudA && tr->sendA>0.0001f){ if(tr->sendPre) for(int n=0;n<nframes;n++){ e->busA[n*2]+=sc[n*2]*tr->sendA; e->busA[n*2+1]+=sc[n*2+1]*tr->sendA; }
            else for(int n=0;n<nframes;n++){ e->busA[n*2]+=sc[n*2]*gl*tr->sendA; e->busA[n*2+1]+=sc[n*2+1]*gr*tr->sendA; } }
        if(sendAudB && tr->sendB>0.0001f){ if(tr->sendPre) for(int n=0;n<nframes;n++){ e->busB[n*2]+=sc[n*2]*tr->sendB; e->busB[n*2+1]+=sc[n*2+1]*tr->sendB; }
            else for(int n=0;n<nframes;n++){ e->busB[n*2]+=sc[n*2]*gl*tr->sendB; e->busB[n*2+1]+=sc[n*2+1]*gr*tr->sendB; } }
        if(sendAudC && tr->sendC>0.0001f){ if(tr->sendPre) for(int n=0;n<nframes;n++){ e->busC[n*2]+=sc[n*2]*tr->sendC; e->busC[n*2+1]+=sc[n*2+1]*tr->sendC; }
            else for(int n=0;n<nframes;n++){ e->busC[n*2]+=sc[n*2]*gl*tr->sendC; e->busC[n*2+1]+=sc[n*2+1]*gr*tr->sendC; } }
        if(sendAudD && tr->sendD>0.0001f){ if(tr->sendPre) for(int n=0;n<nframes;n++){ e->busD[n*2]+=sc[n*2]*tr->sendD; e->busD[n*2+1]+=sc[n*2+1]*tr->sendD; }
            else for(int n=0;n<nframes;n++){ e->busD[n*2]+=sc[n*2]*gl*tr->sendD; e->busD[n*2+1]+=sc[n*2+1]*gr*tr->sendD; } }
    }
    /* --- pasada de GRUPOS: suman sus pistas, aplican FX+fader y van a su destino.
       Se procesan de DENTRO a FUERA (indent mayor primero) para que un grupo anidado
       alimente a su grupo padre antes de que éste se procese. --- */
    if(e->ngbus>0){
        int maxInd=0; for(int g=0;g<e->ngbus;g++) if(e->gIndent[g]>maxInd)maxInd=e->gIndent[g];
        for(int lvl=maxInd; lvl>=0; lvl--){
            for(int g=0; g<e->ngbus; g++){
                if(e->gIndent[g]!=lvl || !e->gbus[g]) continue;
                float* buf=e->gbus[g];
                if(e->groupFxCb) e->groupFxCb(e->groupFxUd, g, buf, nframes, e->sr);  /* FX/plugins del grupo */
                float gpk=0; for(int n=0;n<nframes;n++){ float a=fabsf(buf[n*2]); if(a>gpk)gpk=a; }
                e->gLevel[g]=gpk;
                if(e->gMute[g]) continue;
                /* REENVÍOS del grupo a los retornos A/B/C/D (post-fader) */
                float gl=e->gGainL[g], gr=e->gGainR[g];
                float* rb[4]={e->busA,e->busB,e->busC,e->busD};
                for(int r=0;r<4;r++){ float sa=e->gSend[g][r]; if(sa>0 && rb[r]){
                    for(int n=0;n<nframes;n++){ rb[r][n*2]+=buf[n*2]*gl*sa; rb[r][n*2+1]+=buf[n*2+1]*gr*sa; } } }
                /* salida principal del grupo a su destino (master/retorno/otro grupo) */
                float* dst = out;
                if(e->gDest[g]==1) dst=e->busA; else if(e->gDest[g]==2) dst=e->busB;
                else if(e->gDest[g]==3) dst=e->busC; else if(e->gDest[g]==4) dst=e->busD;
                else if(e->gDest[g]>=10 && e->gDest[g]-10<e->ngbus && e->gbus[e->gDest[g]-10]) dst=e->gbus[e->gDest[g]-10];
                for(int n=0;n<nframes;n++){ dst[n*2]+=buf[n*2]*gl; dst[n*2+1]+=buf[n*2+1]*gr; }
            }
        }
    }
    /* --- 2a pasada: pistas de RETORNO (procesan el bus con sus FX y fader) --- */
    for(int t=0;t<e->ntracks;t++){
        Track*tr=&e->tracks[t];
        if(!tr->busRole) continue;
        int audible = !tr->mute;                 /* retornos SOLO-SAFE: suenan siempre su bus */
        if(!audible){ tr->level=0; continue; }
        float* bus = (tr->busRole==1)? e->busA : (tr->busRole==2)? e->busB : (tr->busRole==3)? e->busC : e->busD;
        memcpy(sc, bus, sizeof(float)*nframes*2);
        for(int k=0;k<tr->nfx;k++) nova_fx_process(&tr->fx[k],sc,nframes,e->sr);   /* FX del retorno */
        if(e->trackFxCb) e->trackFxCb(e->trackFxUd, t, sc, nframes, e->sr);
        float pan=tr->pan, gl=tr->gain*cosf(pan*1.5708f), gr=tr->gain*sinf(pan*1.5708f);
        float tpk=0;
        double s2=0;
        for(int n=0;n<nframes;n++){ out[n*2]+=sc[n*2]*gl; out[n*2+1]+=sc[n*2+1]*gr;
            float a=fabsf(sc[n*2]); if(a>tpk)tpk=a; s2+=sc[n*2]*(double)sc[n*2]+sc[n*2+1]*(double)sc[n*2+1]; }
        tr->level=tpk*tr->gain;
        tr->levelRMS=tr->levelRMS*0.6f + (float)sqrt(s2/(nframes*2>0?nframes*2:1))*0.4f;
    }
    /* metronomo con swing (corcheas; la impar se retarda segun el groove) */
    if(e->metro && e->playing){
        double h=spb(e)*0.5;          /* una corchea */
        double s=e->swing;
        for(int n=0;n<nframes;n++){
            double pos=e->posSample+n;
            int ns=e->lastSub+1;
            double bnext=ns*h + ((ns&1)? s*h : 0.0);   /* frontera swung de la corchea ns */
            if(pos>=bnext){ e->lastSub=ns; e->clickT=0;
                e->clickAccent=((ns&1)==0 && ((ns/2)%e->tsNum==0)); }
            if(e->clickT>=0){
                double t=e->clickT/(double)e->sr;
                double amp=((e->lastSub&1)?0.6:1.0)*0.5;   /* corchea impar mas floja */
                double cl=sin(2*M_PI*(e->clickAccent?1500:1000)*t)*exp(-t*60)*amp;
                out[n*2]+=(float)cl; out[n*2+1]+=(float)cl;
                e->clickT++; if(t>0.05) e->clickT=-1;
            }
        }
    }
    /* voces en vivo (teclado MIDI): se suman antes del limitador master */
    nova_live_pump_and_mix(e,out,nframes);
    /* limitador master + medidor + avance del cabezal */
    for(int n=0;n<nframes;n++){
        float gl=out[n*2]*e->masterGain, gr=out[n*2+1]*e->masterGain;
        float L=e->limiterOn?clipf(gl):gl, R=e->limiterOn?clipf(gr):gr;
        out[n*2]=L; out[n*2+1]=R;
        float al=fabsf(L),ar=fabsf(R);
        if(al>peakL)peakL=al; if(ar>peakR)peakR=ar;
    }
    e->masterLevel=(peakL>peakR?peakL:peakR);
    if(e->playing){
        e->posSample+=nframes;
        // Con BUCLE activo, el cabezal NUNCA sale del tramo [loopA,loopB): si lo pasa por el final O
        // está por delante del inicio, vuelve a loopA. Así la línea de tiempo solo corre dentro del loop.
        if(e->loopOn && e->loopB>e->loopA && (e->posSample>=e->loopB || e->posSample<e->loopA))
            e->posSample=e->loopA;
    }
}

/* ----------------------- WAV ----------------------- */
float* nova_load_wav(const char*path,int*outFrames,int*outCh,int*outRate){
    FILE*f=fopen(path,"rb"); if(!f) return NULL;
    char riff[12];
    if(fread(riff,1,12,f)!=12 || memcmp(riff,"RIFF",4) || memcmp(riff+8,"WAVE",4)){ fclose(f); return NULL; }
    int ch=2,rate=48000,bits=16,fmt=1; long dataPos=0; uint32_t dataSz=0;
    Chunk c;
    while(fread(&c,1,8,f)==8){
        if(!memcmp(c.id,"fmt ",4)){
            unsigned char b[40]; uint32_t n=c.sz>40?40:c.sz; fread(b,1,n,f);
            fmt=b[0]|(b[1]<<8); ch=b[2]|(b[3]<<8);
            rate=b[4]|(b[5]<<8)|(b[6]<<16)|(b[7]<<24);
            bits=b[14]|(b[15]<<8);
            if(c.sz>n) fseek(f,c.sz-n,SEEK_CUR);
        } else if(!memcmp(c.id,"data",4)){
            dataPos=ftell(f); dataSz=c.sz; fseek(f,c.sz,SEEK_CUR);
        } else fseek(f,c.sz,SEEK_CUR);
        if(c.sz&1) fseek(f,1,SEEK_CUR);
    }
    if(!dataPos){ fclose(f); return NULL; }
    if(ch<1)ch=1; if(ch>2)ch=2;
    int bytes=bits/8; int frames=dataSz/(bytes*ch);
    float*pcm=(float*)malloc(sizeof(float)*frames*ch);
    fseek(f,dataPos,SEEK_SET);
    for(int i=0;i<frames*ch;i++){
        if(fmt==3 && bits==32){ float v; fread(&v,4,1,f); pcm[i]=v; }
        else if(bits==16){ int16_t v; fread(&v,2,1,f); pcm[i]=v/32768.0f; }
        else if(bits==24){ unsigned char b[3]; fread(b,1,3,f); int32_t v=(b[0]<<8)|(b[1]<<16)|(b[2]<<24); pcm[i]=v/2147483648.0f; }
        else if(bits==32){ int32_t v; fread(&v,4,1,f); pcm[i]=v/2147483648.0f; }
        else { pcm[i]=0; }
    }
    fclose(f);
    if(outFrames)*outFrames=frames; if(outCh)*outCh=ch; if(outRate)*outRate=rate;
    return pcm;
}

/* escribe WAV float32 (sin pérdida) — para los temporales de streaming */
int nova_write_wav_f32(const char*path,const float*pcm,int frames,int ch,int rate){
    FILE*f=fopen(path,"wb"); if(!f) return 0;
    int bytes=4; uint32_t dataSz=(uint32_t)frames*ch*bytes;
    uint32_t riffSz=36+dataSz; uint16_t fmt=3, c16=ch, bits=32;
    uint32_t byteRate=(uint32_t)rate*ch*bytes; uint16_t blockAlign=ch*bytes; uint32_t r=rate,s16=16;
    fwrite("RIFF",1,4,f); fwrite(&riffSz,4,1,f); fwrite("WAVE",1,4,f);
    fwrite("fmt ",1,4,f); fwrite(&s16,4,1,f); fwrite(&fmt,2,1,f); fwrite(&c16,2,1,f);
    fwrite(&r,4,1,f); fwrite(&byteRate,4,1,f); fwrite(&blockAlign,2,1,f); fwrite(&bits,2,1,f);
    fwrite("data",1,4,f); fwrite(&dataSz,4,1,f);
    fwrite(pcm,sizeof(float),(size_t)frames*ch,f);
    fclose(f); return 1;
}
int nova_write_wav(const char*path,const float*pcm,int frames,int ch,int rate){
    FILE*f=fopen(path,"wb"); if(!f) return 0;
    int bytes=2; uint32_t dataSz=frames*ch*bytes;
    uint32_t riffSz=36+dataSz; uint16_t fmt=1, c16=ch, bits=16;
    uint32_t byteRate=rate*ch*bytes; uint16_t blockAlign=ch*bytes; uint32_t r=rate,s16=16;
    fwrite("RIFF",1,4,f); fwrite(&riffSz,4,1,f); fwrite("WAVE",1,4,f);
    fwrite("fmt ",1,4,f); fwrite(&s16,4,1,f); fwrite(&fmt,2,1,f); fwrite(&c16,2,1,f);
    fwrite(&r,4,1,f); fwrite(&byteRate,4,1,f); fwrite(&blockAlign,2,1,f); fwrite(&bits,2,1,f);
    fwrite("data",1,4,f); fwrite(&dataSz,4,1,f);
    for(int i=0;i<frames*ch;i++){
        float v=pcm[i]; if(v>1)v=1; if(v<-1)v=-1;
        int16_t s=(int16_t)(v*32767); fwrite(&s,2,1,f);
    }
    fclose(f); return 1;
}
