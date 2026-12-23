/* NovaDAW3 — cálculo de picos (envolvente de onda) para dibujar los clips.
   Fuentes, por orden: PCM real del clip -> WAV en disco (wavPath) ->
   previsualización sintética determinista (para que ningún clip quede vacío). */
#ifndef NOVA_PEAKS_H
#define NOVA_PEAKS_H
#include "model.h"
#include <cmath>
#include <cstdlib>

extern "C" float* nova_load_wav(const char* path, int* outFrames, int* outChannels, int* outRate);

/* decima PCM intercalado a `want` picos (máximo absoluto por tramo, 0..1) */
static inline void novaPeaksFromInterleaved(QVector<float>& out, const float* pcm,
                                            int frames, int ch, int want){
    out.clear();
    if(frames<=0 || !pcm || ch<1) return;
    if(want<1) want=1;
    out.resize(want);
    for(int i=0;i<want;i++){
        long a=(long)((double)i/want*frames), b=(long)((double)(i+1)/want*frames);
        if(b<=a) b=a+1; if(b>frames) b=frames;
        float mx=0.0f;
        for(long s=a;s<b;s++)
            for(int c=0;c<ch;c++){ float v=fabsf(pcm[s*ch+c]); if(v>mx) mx=v; }
        out[i] = mx>1.0f?1.0f:mx;
    }
}

/* calcula c.peaks si está vacío. No recalcula si ya hay picos (caché). */
static inline void novaComputeClipPeaks(Clip& c, int want=1400){
    if(!c.peaks.isEmpty()) return;
    // 1) PCM real (grabado / cargado)
    if(!c.pcm.isEmpty()){
        int ch=c.pcmCh>0?c.pcmCh:2;
        novaPeaksFromInterleaved(c.peaks, c.pcm.constData(), c.pcm.size()/ch, ch, want);
        if(!c.peaks.isEmpty()) return;
    }
    // 2) WAV en disco (proyectos antiguos)
    if(!c.wavPath.isEmpty()){
        int fr=0,ch=0,rate=0;
        float* pcm=nova_load_wav(c.wavPath.toLocal8Bit().constData(), &fr,&ch,&rate);
        if(pcm){ novaPeaksFromInterleaved(c.peaks, pcm, fr, ch, want); free(pcm);
                 if(!c.peaks.isEmpty()) return; }
    }
    // 3) sin audio real (clip vacío o instrumento MIDI): se deja SIN onda.
    //    (antes se generaba una onda sintética de relleno; un clip vacío debe
    //     verse vacío.)
}

#endif
