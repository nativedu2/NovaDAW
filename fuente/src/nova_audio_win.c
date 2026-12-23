/* NovaDAW3 — backend de salida de audio.
   Windows: waveOut (winmm), doble/cuadruple buffer, hilo dedicado.
   Otros SO: stub silencioso (para compilar la GUI en Linux). */
#include "nova_audio.h"
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>

#define NBUF   4
#define NFRAME 1024

static HWAVEOUT  g_wo = NULL;
static WAVEHDR   g_hdr[NBUF];
static short    *g_buf[NBUF];
static float    *g_mix = NULL;
static HANDLE    g_ev = NULL, g_th = NULL;
static volatile int g_run = 0;
static NovaEngine *g_eng = NULL;
static int       g_sr = 48000;

static void fill(int i){
    nova_render(g_eng, g_mix, NFRAME);
    short *o = g_buf[i];
    for(int n=0;n<NFRAME*2;n++){
        float v=g_mix[n]; if(v>1)v=1; if(v<-1)v=-1;
        o[n]=(short)(v*32767);
    }
    g_hdr[i].dwBufferLength = NFRAME*2*sizeof(short);
    waveOutWrite(g_wo, &g_hdr[i], sizeof(WAVEHDR));
}

static DWORD WINAPI audio_thread(LPVOID p){
    (void)p;
    for(int i=0;i<NBUF;i++) fill(i);
    while(g_run){
        WaitForSingleObject(g_ev, 100);
        for(int i=0;i<NBUF;i++){
            if(g_hdr[i].dwFlags & WHDR_DONE){
                g_hdr[i].dwFlags &= ~WHDR_DONE;
                if(g_run) fill(i);
            }
        }
    }
    return 0;
}

int nova_audio_start(NovaEngine* eng, int sampleRate){
    if(g_wo) return 1;
    g_eng=eng; g_sr=sampleRate>0?sampleRate:48000;
    WAVEFORMATEX wf; memset(&wf,0,sizeof(wf));
    wf.wFormatTag=WAVE_FORMAT_PCM; wf.nChannels=2; wf.nSamplesPerSec=g_sr;
    wf.wBitsPerSample=16; wf.nBlockAlign=wf.nChannels*wf.wBitsPerSample/8;
    wf.nAvgBytesPerSec=wf.nSamplesPerSec*wf.nBlockAlign;
    g_ev=CreateEvent(NULL,FALSE,FALSE,NULL);
    if(waveOutOpen(&g_wo,WAVE_MAPPER,&wf,(DWORD_PTR)g_ev,0,CALLBACK_EVENT)!=MMSYSERR_NOERROR){
        g_wo=NULL; return 0;
    }
    g_mix=(float*)calloc(NFRAME*2,sizeof(float));
    for(int i=0;i<NBUF;i++){
        g_buf[i]=(short*)calloc(NFRAME*2,sizeof(short));
        memset(&g_hdr[i],0,sizeof(WAVEHDR));
        g_hdr[i].lpData=(LPSTR)g_buf[i];
        g_hdr[i].dwBufferLength=NFRAME*2*sizeof(short);
        waveOutPrepareHeader(g_wo,&g_hdr[i],sizeof(WAVEHDR));
        g_hdr[i].dwFlags|=WHDR_DONE;   /* arranca libre */
    }
    g_run=1;
    g_th=CreateThread(NULL,0,audio_thread,NULL,0,NULL);
    return 1;
}

void nova_audio_stop(void){
    if(!g_wo) return;
    g_run=0;
    if(g_th){ WaitForSingleObject(g_th,1000); CloseHandle(g_th); g_th=NULL; }
    waveOutReset(g_wo);
    for(int i=0;i<NBUF;i++){ waveOutUnprepareHeader(g_wo,&g_hdr[i],sizeof(WAVEHDR)); free(g_buf[i]); }
    waveOutClose(g_wo); g_wo=NULL;
    if(g_ev){ CloseHandle(g_ev); g_ev=NULL; }
    free(g_mix); g_mix=NULL;
}
const char* nova_audio_backend(void){ return "waveOut (winmm)"; }

/* ---- captura de entrada (waveIn) ---- */
#define IN_NBUF   8
#define IN_NFRAME 2048
static HWAVEIN  g_wi=NULL;
static WAVEHDR  g_ihdr[IN_NBUF];
static short   *g_ibuf[IN_NBUF];
static HANDLE   g_iev=NULL, g_ith=NULL;
static volatile int g_irun=0;
static int      g_isr=48000, g_ich=2;
static float   *g_cap=NULL; static size_t g_capLen=0, g_capCap=0;

static void cap_append(short* s, int nsamp){
    if(g_capLen+(size_t)nsamp > g_capCap){ size_t nc=g_capCap?g_capCap*2:(size_t)48000*2;
        while(nc<g_capLen+(size_t)nsamp) nc*=2; g_cap=(float*)realloc(g_cap,nc*sizeof(float)); g_capCap=nc; }
    for(int i=0;i<nsamp;i++) g_cap[g_capLen++]=s[i]/32768.0f;
}
static DWORD WINAPI cap_thread(LPVOID p){ (void)p;
    while(g_irun){
        WaitForSingleObject(g_iev,100);
        for(int i=0;i<IN_NBUF;i++){
            if(g_ihdr[i].dwFlags & WHDR_DONE){
                cap_append(g_ibuf[i], (int)(g_ihdr[i].dwBytesRecorded/sizeof(short)));
                g_ihdr[i].dwFlags &= ~WHDR_DONE;
                if(g_irun) waveInAddBuffer(g_wi,&g_ihdr[i],sizeof(WAVEHDR));
            }
        }
    }
    return 0;
}
int nova_input_start(int sampleRate){
    if(g_wi) return 1;
    g_isr=sampleRate>0?sampleRate:48000; g_ich=2;
    g_cap=NULL; g_capLen=0; g_capCap=0;
    WAVEFORMATEX wf; memset(&wf,0,sizeof(wf));
    wf.wFormatTag=WAVE_FORMAT_PCM; wf.nChannels=g_ich; wf.nSamplesPerSec=g_isr;
    wf.wBitsPerSample=16; wf.nBlockAlign=wf.nChannels*2; wf.nAvgBytesPerSec=wf.nSamplesPerSec*wf.nBlockAlign;
    g_iev=CreateEvent(NULL,FALSE,FALSE,NULL);
    if(waveInOpen(&g_wi,WAVE_MAPPER,&wf,(DWORD_PTR)g_iev,0,CALLBACK_EVENT)!=MMSYSERR_NOERROR){ g_wi=NULL; return 0; }
    for(int i=0;i<IN_NBUF;i++){
        g_ibuf[i]=(short*)calloc(IN_NFRAME*g_ich,sizeof(short));
        memset(&g_ihdr[i],0,sizeof(WAVEHDR));
        g_ihdr[i].lpData=(LPSTR)g_ibuf[i]; g_ihdr[i].dwBufferLength=IN_NFRAME*g_ich*sizeof(short);
        waveInPrepareHeader(g_wi,&g_ihdr[i],sizeof(WAVEHDR));
        waveInAddBuffer(g_wi,&g_ihdr[i],sizeof(WAVEHDR));
    }
    g_irun=1; g_ith=CreateThread(NULL,0,cap_thread,NULL,0,NULL);
    waveInStart(g_wi);
    return 1;
}
int nova_input_stop(float** pcm, int* frames, int* channels){
    if(!g_wi){ if(pcm)*pcm=NULL; if(frames)*frames=0; if(channels)*channels=2; return 0; }
    g_irun=0; waveInStop(g_wi);
    if(g_ith){ WaitForSingleObject(g_ith,1000); CloseHandle(g_ith); g_ith=NULL; }
    waveInReset(g_wi);
    for(int i=0;i<IN_NBUF;i++){ waveInUnprepareHeader(g_wi,&g_ihdr[i],sizeof(WAVEHDR)); free(g_ibuf[i]); }
    waveInClose(g_wi); g_wi=NULL;
    if(g_iev){ CloseHandle(g_iev); g_iev=NULL; }
    if(channels)*channels=g_ich;
    if(frames)*frames=(int)(g_capLen/g_ich);
    if(pcm)*pcm=g_cap; else free(g_cap);
    g_cap=NULL; g_capLen=g_capCap=0;
    return 1;
}
int nova_input_is_active(void){ return g_wi!=NULL; }

#else  /* ---- no Windows: stub ---- */
#include <math.h>
int nova_audio_start(NovaEngine* eng, int sr){ (void)eng;(void)sr; return 0; }
void nova_audio_stop(void){}
const char* nova_audio_backend(void){ return "nulo (no Windows)"; }
/* stub de captura: al parar entrega 2 s de tono 440 Hz con envolvente, para
   poder verificar el flujo grabar->clip en Linux sin hardware. */
static int g_stub_in=0;
int nova_input_start(int sr){ (void)sr; g_stub_in=1; return 1; }
int nova_input_stop(float** pcm, int* frames, int* channels){
    if(!g_stub_in){ if(pcm)*pcm=NULL; if(frames)*frames=0; if(channels)*channels=2; return 0; }
    g_stub_in=0; int sr=48000, secs=2, ch=2, n=sr*secs;
    float* b=(float*)malloc((size_t)n*ch*sizeof(float));
    for(int i=0;i<n;i++){ float t=(float)i/sr; float env=0.5f*(1.0f-cosf(6.2831853f*t/secs));
        float s=0.3f*env*sinf(6.2831853f*440.0f*t); b[i*2]=s; b[i*2+1]=s; }
    if(pcm)*pcm=b; else free(b);
    if(frames)*frames=n; if(channels)*channels=ch; return 1;
}
int nova_input_is_active(void){ return g_stub_in; }
#endif
