/* NovaDAW3 — motor de audio en C (API para la interfaz Qt via extern "C") */
#ifndef NOVA_CORE_H
#define NOVA_CORE_H
#ifdef __cplusplus
extern "C" {
#endif

typedef struct NovaEngine NovaEngine;

/* ciclo de vida */
NovaEngine* nova_create(int sampleRate);
void        nova_destroy(NovaEngine*);

/* transporte */
void   nova_play(NovaEngine*);
void   nova_stop(NovaEngine*);
int    nova_is_playing(NovaEngine*);
void   nova_set_bpm(NovaEngine*, double bpm);
double nova_get_bpm(NovaEngine*);
void   nova_set_pos_beat(NovaEngine*, double beat);
double nova_get_pos_beat(NovaEngine*);
void   nova_set_loop(NovaEngine*, double startBeat, double endBeat, int on);
void   nova_set_metro(NovaEngine*, int on);
void   nova_set_swing(NovaEngine*, double);
double nova_get_swing(NovaEngine*);
int    nova_get_metro(NovaEngine*);
void   nova_set_ts_num(NovaEngine*, int n);
int    nova_get_ts_num(NovaEngine*);   /* pulsos por compas (numerador); 4 por defecto */
void   nova_track_out(NovaEngine*, int i, int target);  /* salida seca: 0=Master, 1=Retorno A, 2=Retorno B, 10+g=Grupo g */
void   nova_track_monitor(NovaEngine*, int i, int mode); /* monitorización: 0=In, 1=Auto, 2=Off */
void   nova_track_arm(NovaEngine*, int i, int on);       /* armar pista (afecta a la monitorización Auto) */
void   nova_track_tap(NovaEngine*, int i, int tap);      /* punto de toma del ruteo: 0=Post Mixer, 1=Pre FX, 2=Post FX */
float  nova_track_level_rms(NovaEngine*, int i);         /* nivel RMS de la pista */
void   nova_track_sends_cd(NovaEngine*, int i, float c, float d); /* envios a los retornos C/D (0..1) */
void   nova_track_rack(NovaEngine*, int i, int on);              /* activa el RACK (cadenas de efectos en paralelo) */
void   nova_track_rack_gain(NovaEngine*, int i, int ch, float g); /* ganancia de una cadena del rack */
void   nova_track_fx_chain(NovaEngine*, int i, int fxi, int ch);  /* asigna un efecto a una cadena (0..3) */
/* --- buses de grupo (suman pistas con fader+FX antes del master) --- */
void   nova_set_group_count(NovaEngine*, int n);
void   nova_group_setup(NovaEngine*, int g, float gain, float pan, int dest, int indent, int mute);
float  nova_group_level(NovaEngine*, int g);
void   nova_group_fader(NovaEngine*, int g, float gain, float pan, int mute);  /* actualización en vivo del fader */
void   nova_group_sends(NovaEngine*, int g, float a, float b, float c, float d);  /* reenvíos del grupo a retornos A/B/C/D */
void   nova_set_bus_source(NovaEngine*, int track, int on);   /* marca una pista como fuente de bus (instrumento ruteado) */
void   nova_clear_bus_sources(NovaEngine*);                   /* limpia todas las marcas de fuente de bus */

/* pistas */
int  nova_add_track(NovaEngine*, const char* name);
void nova_track_gain(NovaEngine*, int track, float gain01);   /* 0..1 */
void nova_track_pan (NovaEngine*, int track, float pan01);    /* 0=izq .5=centro 1=der */
void nova_track_sends(NovaEngine*, int track, float a01, float b01);  /* envios a retornos A/B */
void nova_track_send_pre(NovaEngine*, int track, int pre);            /* 1=envios pre-fader, 0=post */
void nova_track_role (NovaEngine*, int track, int role);      /* 0=normal 1=retorno A 2=retorno B */
void nova_track_mute(NovaEngine*, int track, int mute);
void nova_track_solo(NovaEngine*, int track, int solo);
int  nova_track_count(NovaEngine*);
const char* nova_track_name(NovaEngine*, int track);
float nova_track_get_gain(NovaEngine*, int track);
float nova_track_get_pan(NovaEngine*, int track);
void  nova_set_master_gain(NovaEngine*, float gain);
void  nova_set_limiter(NovaEngine*, int on);
/* Captura interna (resample/bounce): graba el audio YA PROCESADO de una pista (incluye lo
   recibido por routing de otras pistas), para hacer un clip real sin usar la entrada física. */
void  nova_capture_start(NovaEngine*, int track);
void  nova_capture_add(NovaEngine*, int track);                 /* añade otra pista a capturar (multipista) */
int   nova_capture_active(NovaEngine*);
int   nova_capture_count(NovaEngine*);                          /* nº de pistas en captura */
int   nova_capture_slot_track(NovaEngine*, int slot);          /* pista de una ranura */
int   nova_capture_take(NovaEngine*, int slot, float** pcm, int* frames, int* channels); /* recoge una ranura (free por el llamante) */
void  nova_capture_reset(NovaEngine*);                          /* termina la captura tras recoger */
int   nova_capture_stop(NovaEngine*, float** pcm, int* frames, int* channels);  /* compat: recoge la 1ª y limpia */

/* clips de audio (PCM float intercalado L/R o mono) */
int  nova_add_clip(NovaEngine*, int track, const float* pcm, int frames, int channels, double startBeat);
void nova_clip_gain(NovaEngine*, int track, int clip, float gainLinear);   /* ganancia de clip en tiempo real */
void nova_clip_pan(NovaEngine*, int track, int clip, float pan01);         /* panorama de clip en tiempo real */

/* --- streaming de clips desde disco (proyectos grandes: no carga el audio
   entero en RAM, lo lee del WAV por bloques con un hilo lector) --- */
void nova_set_streaming(NovaEngine*, int on);   /* activar/desactivar (motor en tiempo real) */
int  nova_get_streaming(NovaEngine*);
/* añade un clip leido del WAV 'path' por bloques; el WAV ya trae el audio final
   del clip. Devuelve indice de clip, o -1 si no se pudo abrir (usar RAM). */
int  nova_add_clip_stream(NovaEngine*, int track, const char* path, int frames, int channels, double startBeat);
/* prellena los buffers y arranca el hilo lector; llamar al terminar de construir */
void nova_stream_start(NovaEngine*);
/* tono de prueba (seno) */
int  nova_add_tone(NovaEngine*, int track, double freq, double startBeat, double lenBeats, float amp);
/* nota de instrumento: sintetiza el preset del navegador y la coloca como clip */
int  nova_add_note(NovaEngine*, int track, const char* preset, double freq, double startBeat, double lenBeats, float amp);
int  nova_add_note_sh(NovaEngine*, int track, const char* preset, double freq, double startBeat, double lenBeats, float amp,
                      double tono, double ataque, double liberacion, double pegada, double drive, double nivel);
/* golpe de bateria: sintetiza la percusion y la coloca como clip */
int  nova_add_drum(NovaEngine*, int track, const char* drum, double startBeat, float amp);

/* --- Tocar en vivo con teclado MIDI (el motor principal suena en tiempo real) --- */
void nova_live_attach(NovaEngine*);   /* marca cuál es el motor que suena en vivo */
void nova_live_enable(int on);        /* activa/desactiva tocar en vivo */
int  nova_live_enabled(void);
void nova_live_set_instrument(const char* sound,double tono,double ataque,double liberacion,double pegada,double drive,double nivel);

/* efectos de pista (tipos en nova_fx.h: FX_EQ, FX_TONO, FX_ESP, FX_GTR, FX_DUCK) */
int  nova_track_add_fx(NovaEngine*, int track, int fxType);
void nova_track_fx_amount(NovaEngine*, int track, int fxIndex, float amount01);

/* medicion de nivel (para vumetros) 0..1 */
float nova_track_level(NovaEngine*, int track);
float nova_master_level(NovaEngine*);

/* Hook de post-procesado por pista: tras los FX internos y ANTES de ganancia/pan,
   el motor llama a cb con el buffer estereo intercalado de esa pista. Lo usa la
   capa C++ para pasar el audio de la pista por sus plugins CLAP. */
typedef void (*nova_track_fx_cb)(void* ud, int track, float* stereo, int nframes, int sr);
void nova_set_track_fx_cb(NovaEngine*, nova_track_fx_cb cb, void* ud);
void nova_set_group_fx_cb(NovaEngine*, nova_track_fx_cb cb, void* ud);

/* render: escribe nframes estereo intercalado (L R L R...) en out.
   Lo llama el backend de audio (WASAPI en Windows) o el render offline. */
void nova_render(NovaEngine*, float* out, int nframes);

/* utilidades WAV (16-bit PCM o float32). Devuelve buffer malloc() intercalado;
   el llamador hace free(). *rate puede ser NULL. */
float* nova_load_wav(const char* path, int* outFrames, int* outChannels, int* outRate);
int    nova_write_wav(const char* path, const float* pcm, int frames, int channels, int rate);
int    nova_write_wav_f32(const char* path, const float* pcm, int frames, int channels, int rate); /* float32 sin pérdida */

#ifdef __cplusplus
}
#endif
#endif
