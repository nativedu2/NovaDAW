/* NovaDAW3 — entrada MIDI. Implementación Windows (winmm) + stub no-Windows. */
#include "nova_midi.h"
#include <string.h>

#define NM_RING 16384

static NovaMidiEvt g_ring[NM_RING];
static volatile long g_head = 0;     /* siguiente posición de escritura */
static volatile long g_count = 0;    /* total recibidos desde open */
static volatile long g_read = 0;     /* cursor de consumo en vivo (nova_midi_poll) */
static char  g_devname[128] = "";
static int   g_open = 0;

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>

#define NM_MAXDEV 16
static HMIDIIN g_hmis[NM_MAXDEV];     /* abrimos TODOS los puertos MIDI de entrada (teclado, Fishman, etc.) */
static int     g_ndev = 0;
static CRITICAL_SECTION g_cs;
static int g_cs_init = 0;

/* --- RELOJ MIDI ENTRANTE (sincronía de tempo tipo Ableton Link, vía MIDI Clock) --- */
static volatile double g_clkBpm = 0;      /* BPM estimado del reloj entrante (0 = sin reloj) */
static volatile int    g_clkTransport = 0;/* 1 = el maestro externo está en marcha (Start) */
static double g_clkLastMs = 0;            /* ms del último pulso de reloj */
static double g_clkInterval = 0;          /* intervalo suavizado entre pulsos (ms) */
static long   g_clkCount = 0;

static void CALLBACK midiCb(HMIDIIN h, UINT msg, DWORD_PTR inst, DWORD_PTR p1, DWORD_PTR p2){
    (void)h; (void)inst; (void)p2;
    if(msg != MIM_DATA) return;
    unsigned char status = (unsigned char)(p1 & 0xFF);
    unsigned char d1     = (unsigned char)((p1 >> 8) & 0xFF);
    unsigned char d2     = (unsigned char)((p1 >> 16) & 0xFF);
    unsigned char hi = status & 0xF0;
    /* --- mensajes de sistema en tiempo real: reloj/transporte (0xF8/0xFA/0xFB/0xFC) --- */
    if(status==0xF8){                      /* MIDI Clock: 24 pulsos por negra */
        double now=(double)timeGetTime();
        if(g_clkLastMs>0){ double dt=now-g_clkLastMs;
            if(dt>0.5 && dt<200.0){        /* intervalo plausible */
                if(g_clkInterval<=0) g_clkInterval=dt; else g_clkInterval=g_clkInterval*0.85+dt*0.15;  /* suavizado */
                double bpm=60000.0/(g_clkInterval*24.0);
                if(bpm>=20.0 && bpm<=320.0) g_clkBpm=bpm; } }
        g_clkLastMs=now; g_clkCount++;
        return;
    }
    if(status==0xFA || status==0xFB){ g_clkTransport=1; return; }   /* Start / Continue */
    if(status==0xFC){ g_clkTransport=0; return; }                   /* Stop */
    /* nos quedamos con note on/off y control; ignoramos resto de system/activo */
    if(hi != 0x80 && hi != 0x90 && hi != 0xB0 && hi != 0xE0) return;
    EnterCriticalSection(&g_cs);
    long i = g_head % NM_RING;
    g_ring[i].status = status; g_ring[i].data1 = d1; g_ring[i].data2 = d2; g_ring[i]._pad = 0;
    g_ring[i].tMs = (double)timeGetTime();
    g_head++; g_count++;
    LeaveCriticalSection(&g_cs);
}

int nova_midi_num_devices(void){ return (int)midiInGetNumDevs(); }

const char* nova_midi_device_name(void){ return g_devname; }

int nova_midi_open(void){
    if(g_open) return 1;
    UINT n = midiInGetNumDevs();
    if(n == 0) return 0;
    if(!g_cs_init){ InitializeCriticalSection(&g_cs); g_cs_init = 1; }
    g_ndev = 0; g_devname[0] = 0;
    /* Abrimos TODOS los puertos de entrada MIDI, para recibir el teclado Y la guitarra
       MIDI de Fishman (y cualquier otro controlador) sin tener que elegir uno. */
    for(UINT d = 0; d < n && g_ndev < NM_MAXDEV; ++d){
        HMIDIIN h = NULL;
        if(midiInOpen(&h, d, (DWORD_PTR)midiCb, 0, CALLBACK_FUNCTION) == MMSYSERR_NOERROR && h){
            midiInStart(h);
            g_hmis[g_ndev++] = h;
            MIDIINCAPSA caps; memset(&caps, 0, sizeof(caps));
            if(midiInGetDevCapsA(d, &caps, sizeof(caps)) == MMSYSERR_NOERROR){
                size_t used = strlen(g_devname);
                if(used && used < sizeof(g_devname)-3){ strncat(g_devname, ", ", sizeof(g_devname)-used-1); used+=2; }
                strncat(g_devname, caps.szPname, sizeof(g_devname)-used-1);
            }
        }
    }
    if(g_ndev == 0) return 0;
    g_head = 0; g_count = 0; g_read = 0;
    g_open = 1;
    return 1;
}

void nova_midi_close(void){
    if(!g_open) return;
    for(int i = 0; i < g_ndev; ++i){
        if(g_hmis[i]){ midiInStop(g_hmis[i]); midiInReset(g_hmis[i]); midiInClose(g_hmis[i]); g_hmis[i] = NULL; }
    }
    g_ndev = 0;
    g_open = 0;
}

double nova_midi_now_ms(void){ return (double)timeGetTime(); }

/* reloj MIDI entrante: BPM estimado (0 si no llega reloj) y estado de transporte del maestro */
double nova_midi_clock_bpm(void){
    if(g_clkLastMs>0 && (double)timeGetTime()-g_clkLastMs>500.0){ g_clkBpm=0; g_clkInterval=0; }  /* sin reloj reciente */
    return g_clkBpm;
}
int nova_midi_clock_transport(void){ return g_clkTransport; }

int nova_midi_snapshot(NovaMidiEvt* out, int max, double sinceMs){
    if(!out || max<=0) return 0;
    int got = 0;
    EnterCriticalSection(&g_cs);
    long total = g_count < NM_RING ? g_count : NM_RING;
    long start = g_head - total;   /* índice lógico del más antiguo disponible */
    for(long k = 0; k < total && got < max; ++k){
        long idx = (start + k) % NM_RING; if(idx < 0) idx += NM_RING;
        if(g_ring[idx].tMs >= sinceMs){ out[got++] = g_ring[idx]; }
    }
    LeaveCriticalSection(&g_cs);
    return got;
}

int nova_midi_span(double* firstMs, double* lastMs){
    int ok = 0;
    EnterCriticalSection(&g_cs);
    long total = g_count < NM_RING ? g_count : NM_RING;
    if(total > 0){
        long start = g_head - total;
        long oi = start % NM_RING; if(oi<0) oi+=NM_RING;
        long li = (g_head - 1) % NM_RING; if(li<0) li+=NM_RING;
        if(firstMs) *firstMs = g_ring[oi].tMs;
        if(lastMs)  *lastMs  = g_ring[li].tMs;
        ok = 1;
    }
    LeaveCriticalSection(&g_cs);
    return ok;
}

long nova_midi_count(void){ return g_count; }

int nova_midi_poll(NovaMidiEvt* out, int max){
    if(!out || max<=0) return 0;
    int got=0;
    EnterCriticalSection(&g_cs);
    if(g_head - g_read > NM_RING) g_read = g_head - NM_RING;  /* se perdieron: saltar a lo disponible */
    while(g_read < g_head && got < max){
        long idx = g_read % NM_RING; if(idx<0) idx+=NM_RING;
        out[got++] = g_ring[idx];
        g_read++;
    }
    LeaveCriticalSection(&g_cs);
    return got;
}

int nova_midi_is_open(void){ return g_open; }

/* --- salida MIDI --- */
static HMIDIOUT g_hmo = NULL; static char g_outname[128]="";
int nova_midiout_open(void){
    if(g_hmo) return 1;
    if(midiOutGetNumDevs()==0) return 0;
    MIDIOUTCAPSA c; memset(&c,0,sizeof(c));
    if(midiOutGetDevCapsA(0,&c,sizeof(c))==MMSYSERR_NOERROR) strncpy(g_outname,c.szPname,sizeof(g_outname)-1);
    if(midiOutOpen(&g_hmo,0,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){ g_hmo=NULL; return 0; }
    return 1;
}
void nova_midiout_close(void){ if(g_hmo){ midiOutClose(g_hmo); g_hmo=NULL; } }
int  nova_midiout_is_open(void){ return g_hmo?1:0; }
const char* nova_midiout_name(void){ return g_outname; }
void nova_midiout_short(unsigned long msg){ if(g_hmo) midiOutShortMsg(g_hmo,msg); }
void nova_midiout_clock(void){ if(g_hmo) midiOutShortMsg(g_hmo,0xF8); }
void nova_midiout_start(void){ if(g_hmo) midiOutShortMsg(g_hmo,0xFA); }
void nova_midiout_stop(void){ if(g_hmo) midiOutShortMsg(g_hmo,0xFC); }

#else  /* ---------------- no Windows: stub ---------------- */

int    nova_midi_num_devices(void){ return 0; }
const char* nova_midi_device_name(void){ return ""; }
int    nova_midi_open(void){ return 0; }
void   nova_midi_close(void){}
int    nova_midi_is_open(void){ return 0; }
double nova_midi_now_ms(void){ return 0.0; }
double nova_midi_clock_bpm(void){ return 0.0; }
int    nova_midi_clock_transport(void){ return 0; }
int    nova_midi_snapshot(NovaMidiEvt* out, int max, double sinceMs){ (void)out;(void)max;(void)sinceMs; return 0; }
int    nova_midi_poll(NovaMidiEvt* out, int max){ (void)out;(void)max; return 0; }
int    nova_midi_span(double* a, double* b){ (void)a;(void)b; return 0; }
long   nova_midi_count(void){ return 0; }
int    nova_midiout_open(void){ return 0; }
void   nova_midiout_close(void){}
int    nova_midiout_is_open(void){ return 0; }
const char* nova_midiout_name(void){ return ""; }
void   nova_midiout_short(unsigned long msg){ (void)msg; }
void   nova_midiout_clock(void){}
void   nova_midiout_start(void){}
void   nova_midiout_stop(void){}

#endif
