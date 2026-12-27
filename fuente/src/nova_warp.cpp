/* NovaDAW3 - warp con Rubber Band (API C del single-file build). */
#include "nova_warp.h"
#include "rubberband/rubberband-c.h"
#include <vector>
#include <stdlib.h>
#include <string.h>

extern "C" float* nova_warp_stretch_mode(const float* in, int frames, int channels, int sr,
                                    double timeRatio, double pitchScale, int mode, int* outFrames){
    if(outFrames) *outFrames=0;
    if(!in || frames<=0 || channels<=0 || sr<=0) return nullptr;
    if(timeRatio<=0) timeRatio=1.0;
    if(pitchScale<=0) pitchScale=1.0;

    /* Opciones de Rubber Band según el modo de warp de Ableton. */
    int opt = RubberBandOptionProcessOffline;
    switch(mode){
        case 0: /* Beats: preserva transitorios, ventana corta (percusión) */
            opt |= RubberBandOptionEngineFaster | RubberBandOptionTransientsCrisp | RubberBandOptionWindowShort; break;
        case 1: /* Tones: material tonal/monofónico, transitorios suaves */
            opt |= RubberBandOptionEngineFiner | RubberBandOptionTransientsSmooth; break;
        case 2: /* Texture: ventana larga, suave (pads/ambiente) */
            opt |= RubberBandOptionEngineFiner | RubberBandOptionWindowLong | RubberBandOptionTransientsSmooth; break;
        case 3: /* Re-Pitch: el tono sigue al tempo (efecto cinta) -> sin preservar tono */
            pitchScale = 1.0/timeRatio;
            opt |= RubberBandOptionEngineFaster; break;
        case 5: /* Complex Pro: máxima calidad + preserva formantes */
            opt |= RubberBandOptionEngineFiner | RubberBandOptionWindowLong | RubberBandOptionFormantPreserved | RubberBandOptionPitchHighQuality; break;
        case 6: /* Fast: motor rápido (R2) para edición interactiva; suena bien y es ágil */
            opt |= RubberBandOptionEngineFaster | RubberBandOptionTransientsSmooth; break;
        case 4: default: /* Complex: estándar de buena calidad */
            opt |= RubberBandOptionEngineFiner; break;
    }

    RubberBandState st = rubberband_new((unsigned)sr, (unsigned)channels,
        (RubberBandOptions)opt,
        timeRatio, pitchScale);
    if(!st) return nullptr;
    rubberband_set_time_ratio(st, timeRatio);
    rubberband_set_pitch_scale(st, pitchScale);

    // desintercalar la entrada
    std::vector<std::vector<float>> inb(channels, std::vector<float>(frames));
    for(int i=0;i<frames;i++) for(int c=0;c<channels;c++) inb[c][i]=in[(size_t)i*channels+c];
    std::vector<const float*> inp(channels);
    for(int c=0;c<channels;c++) inp[c]=inb[c].data();

    rubberband_study(st, inp.data(), (unsigned)frames, 1);
    rubberband_process(st, inp.data(), (unsigned)frames, 1);

    // recuperar toda la salida
    std::vector<std::vector<float>> out(channels);
    const int BLK=8192;
    std::vector<std::vector<float>> tmp(channels, std::vector<float>(BLK));
    std::vector<float*> outp(channels);
    for(;;){
        int avail=rubberband_available(st);
        if(avail<=0) break;
        int want = avail<BLK?avail:BLK;
        for(int c=0;c<channels;c++) outp[c]=tmp[c].data();
        unsigned got=rubberband_retrieve(st, outp.data(), (unsigned)want);
        if(got==0) break;
        for(int c=0;c<channels;c++) out[c].insert(out[c].end(), tmp[c].begin(), tmp[c].begin()+got);
    }
    rubberband_delete(st);

    int of = out.empty()?0:(int)out[0].size();
    if(of<=0) return nullptr;
    float* res=(float*)malloc((size_t)of*channels*sizeof(float));
    if(!res) return nullptr;
    for(int i=0;i<of;i++) for(int c=0;c<channels;c++) res[(size_t)i*channels+c] = (i<(int)out[c].size()? out[c][i]:0.f);
    if(outFrames) *outFrames=of;
    return res;
}

extern "C" float* nova_warp_stretch(const float* in, int frames, int channels, int sr,
                                    double timeRatio, double pitchScale, int* outFrames){
    return nova_warp_stretch_mode(in, frames, channels, sr, timeRatio, pitchScale, 4 /*Complex*/, outFrames);
}
