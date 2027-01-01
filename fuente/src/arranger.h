// NovaDAW3 (Qt) — vista de arreglo con comping estilo Ableton
// Hito 2. El tramo de comp se ancla en su sitio (no salta a la izquierda).
#pragma once
#include <QtWidgets>
#include <functional>
#include <QScrollArea>
#include <QScrollBar>
#include "model.h"
#include "peaks.h"
#include "nova_asio.h"

class Arranger : public QWidget {
    // (sin Q_OBJECT: no usa senales/slots propios, asi no hace falta moc)
    Project *P;
    int   HDR   = 205;     // ancho de la columna de cabeceras
    int   RULER = 22;      // alto de la regla de compases
    double pxPerBeat = 18; // zoom horizontal
    int   BASE  = 84;      // alto de la fila principal (cabecera: nombre, E/S, IN/M/S/A, volumen)
    int   TAKEH = 34;      // alto de cada carril de toma
    int   AUTOH = 72;      // alto del carril de automatizacion

    // arrastre de comping
    bool   dragging=false;
    int    dragTrack=-1, dragTake=-1;
    double dragA=0, dragB=0;
    double playheadBeat=0;
    int    apTrack=-1, apIdx=-1;   // arrastre de punto de automatizacion
    int    selTrack=-1, selClip=-1; bool clipDrag=false, clipResize=false, clipResizeL=false; double clipGrab=0;  // seleccion/arrastre/tamaño de clip
    QVector<ClipNote> clipResizeOrigNotes; double clipResizeOrigStart=0, clipResizeOrigLen=0;  // estado al empezar a redimensionar un clip MIDI (recorte no destructivo izq/der)
    bool   razor=false;            // herramienta tijera: clic en un clip lo divide ahí
    bool   recActive=false; int recTrk=-1; double recStart=0;   // grabación en vivo (feedback en el carril)
public:
    void setRecording(bool on, int trk, double startBeat){ recActive=on; recTrk=trk; recStart=startBeat; update(); }
private:
    bool   fadeInDrag=false, fadeOutDrag=false;   // arrastre de fundidos
    Clip   s_clip; bool hasClip=false;             // portapapeles de clip
    Track  s_track; bool hasTrack=false;           // portapapeles de pista
    bool   rulerDrag=false, rulerMoved=false; double rulerStart=0;   // regla: cabezal / bucle
    QVector<QPair<int,int>> msel;                  // seleccion multiple de clips (pista,clip)
    bool   boxing=false; QPoint boxA, boxB;        // caja de seleccion (marquesina)
    bool   selOf(int t,int c) const { return (t==selTrack&&c==selClip) || msel.contains(qMakePair(t,c)); }
    double loopA=0, loopB=8; bool loopOn=false;  // region de bucle (bracket); OFF por defecto: sin línea ni función
    int    selHeader=-1;                           // pista seleccionada (cabecera)
    int    volDrag=-1;                             // pista cuyo volumen se esta arrastrando
    int    trackDragFrom=-1, trackDragY0=0, trackDropIdx=-1; bool trackDragging=false;   // reordenar pistas arrastrando cabeceras
    int    rowResize=-1;                           // pista cuyo alto se está arrastrando (borde inferior)

public:
    int selectedTrack() const { return selHeader; }   // pista seleccionada (-1 si ninguna)
    void setSelectedTrack(int i){ selHeader=i; if(onSelect) onSelect(i); update(); }   // seleccionar por código
    std::function<void(int)> onSelect;             // al seleccionar una pista
    std::function<void(double)> onSeek;            // al mover el cabezal (regla)
    std::function<void(double,double,bool)> onLoop;// al cambiar la región de bucle
    std::function<void()> onBeforeEdit;            // antes de una edicion (para deshacer)
    double snapBeats=0.25;                          // rejilla de encaje (1/16 por defecto)
    void setSnap(double b){ snapBeats=b; }
    double qz(double v,bool fine) const { if(fine||snapBeats<=0) return v; return qRound(v/snapBeats)*snapBeats; }
    double snapBar(double v) const { int bb=(P&&P->tsNum>0)?P->tsNum:4; double r=qRound(v/(double)bb)*(double)bb; return r<0?0:r; }  // encaje a compás (para el bucle de comping)
    // indice de la pista cuya fila principal contiene la y (o -1)
    int trackLaneAtY(int y) const {
        for(int i=0;i<P->tracks.size();++i){ if(isHidden(i)) continue;
            int top=trackTop(i), h=trackHeight(P->tracks[i]);
            if(y>=top && y<top+h) return i; }
        return -1;
    }
    void deleteSelected(){
        if(!msel.isEmpty()){
            QMap<int,QVector<int>> byT; for(auto&p:msel) byT[p.first].append(p.second);
            for(auto it=byT.begin();it!=byT.end();++it){ QVector<int>&v=it.value();
                std::sort(v.begin(),v.end(),std::greater<int>());
                for(int ci:v) if(it.key()<P->tracks.size() && ci<P->tracks[it.key()].clips.size()) P->tracks[it.key()].clips.remove(ci); }
            msel.clear(); selTrack=selClip=-1; update(); return; }
        if(selTrack>=0&&selClip>=0&&selClip<P->tracks[selTrack].clips.size()){
            P->tracks[selTrack].clips.remove(selClip); selTrack=selClip=-1; update(); } }
    void selectInBox(){ QRect r=QRect(boxA,boxB).normalized(); msel.clear();
        for(int i=0;i<P->tracks.size();++i){ if(isHidden(i)||P->tracks[i].hasTakes) continue;
            int top=trackTop(i)+4, h=BASE-8;
            for(int ci=0;ci<P->tracks[i].clips.size();++ci){ const Clip&c=P->tracks[i].clips[ci];
                int cx1=beatToX(c.startBeat), cx2=beatToX(c.startBeat+c.lenBeat);
                if(r.intersects(QRect(cx1,top,cx2-cx1,h))) msel.append(qMakePair(i,ci)); } } }
    void duplicateSelected(){
        if(!msel.isEmpty()){ QVector<QPair<int,int>> add;
            for(auto&p:msel){ if(p.first<P->tracks.size()&&p.second<P->tracks[p.first].clips.size()){
                Clip d=P->tracks[p.first].clips[p.second]; d.startBeat+=d.lenBeat;
                P->tracks[p.first].clips.push_back(d); add.append(qMakePair(p.first,P->tracks[p.first].clips.size()-1)); } }
            msel=add; update(); return; }
        if(selTrack>=0&&selClip>=0&&selClip<P->tracks[selTrack].clips.size()){
            Clip d=P->tracks[selTrack].clips[selClip]; d.startBeat+=d.lenBeat;
            P->tracks[selTrack].clips.push_back(d); selClip=P->tracks[selTrack].clips.size()-1; update(); } }
    void copySel(){ if(selTrack>=0&&selClip>=0&&selClip<P->tracks[selTrack].clips.size()){ s_clip=P->tracks[selTrack].clips[selClip]; hasClip=true; } }
    void cutSel(){ copySel(); deleteSelected(); }
    void pasteClip(){ if(!hasClip) return; int t=selTrack>=0?selTrack:0; if(t>=P->tracks.size())t=0;
        Clip d=s_clip; d.startBeat=playheadBeat; P->tracks[t].clips.push_back(d); selTrack=t; selClip=P->tracks[t].clips.size()-1; update(); }
    void selectAll(){ msel.clear(); for(int i=0;i<P->tracks.size();++i){ if(isHidden(i)||P->tracks[i].hasTakes) continue;
        for(int ci=0;ci<P->tracks[i].clips.size();++ci) msel.append(qMakePair(i,ci)); } update(); }
    void muteSelected(){ if(!msel.isEmpty()){ for(auto&p:msel) if(p.first<P->tracks.size()&&p.second<P->tracks[p.first].clips.size()) P->tracks[p.first].clips[p.second].active=!P->tracks[p.first].clips[p.second].active; update(); return; }
        if(selTrack>=0&&selClip>=0&&selClip<P->tracks[selTrack].clips.size()){ Clip&c=P->tracks[selTrack].clips[selClip]; c.active=!c.active; update(); } }
    double snap() const { return snapBeats>0?snapBeats:1.0; }
    // bucle sobre el clip seleccionado (o conmuta el bucle si no hay seleccion)
    void loopSelected(){
        if(selTrack>=0&&selClip>=0&&selTrack<P->tracks.size()&&selClip<P->tracks[selTrack].clips.size()){
            const Clip&c=P->tracks[selTrack].clips[selClip];
            loopA=c.startBeat; loopB=c.startBeat+c.lenBeat; loopOn=true;
        } else loopOn=!loopOn;
        update();
    }
    void nudge(double d){
        if(!msel.isEmpty()){ for(auto&p:msel) if(p.first<P->tracks.size()&&p.second<P->tracks[p.first].clips.size()){ Clip&c=P->tracks[p.first].clips[p.second]; c.startBeat=qMax(0.0,c.startBeat+d);} update(); return; }
        if(selTrack>=0&&selClip>=0&&selClip<P->tracks[selTrack].clips.size()){ Clip&c=P->tracks[selTrack].clips[selClip]; c.startBeat=qMax(0.0,c.startBeat+d); update(); } }
    void nudgeTrack(int dir){ // mover clip seleccionado a pista contigua
        if(selTrack<0||selClip<0||selClip>=P->tracks[selTrack].clips.size()) return;
        int tgt=selTrack; do{ tgt+=dir; }while(tgt>=0&&tgt<P->tracks.size()&&(isHidden(tgt)||P->tracks[tgt].hasTakes));
        if(tgt<0||tgt>=P->tracks.size()||P->tracks[tgt].hasTakes) return;
        Clip m=P->tracks[selTrack].clips.takeAt(selClip); P->tracks[tgt].clips.push_back(m);
        selTrack=tgt; selClip=P->tracks[tgt].clips.size()-1; update(); }
    Clip* selClipPtr(){ if(selTrack>=0&&selClip>=0&&selTrack<P->tracks.size()&&selClip<P->tracks[selTrack].clips.size()) return &P->tracks[selTrack].clips[selClip]; return nullptr; }
    // getters de la region de bucle (para exportar por rango, punch, etc.)
    double getLoopA() const { return loopA; }
    double getLoopB() const { return loopB; }
    bool   getLoopOn() const { return loopOn; }
    void   setLoopEnabled(bool on){                       // activar/desactivar bucle (botón de barra / Ctrl+L)
        loopOn=on;
        if(on && loopB<=loopA){ loopA=0; loopB=(double)(((P&&P->tsNum>0)?P->tsNum:4)*4); }  // 4 compases por defecto
        if(onLoop) onLoop(loopA,loopB,loopOn);            // propaga al motor (off = sin función)
        update();
    }
    // --- COMPING (estilo Ableton) ---
    void toggleTakeLanes(){   // mostrar/ocultar carriles de tomas (Ctrl+Alt+U)
        int any=-1; for(int i=0;i<P->tracks.size();++i) if(P->tracks[i].hasTakes){ any=i; break; }
        if(any<0){ novaStatus("Ninguna pista tiene tomas todavía (graba para crearlas)"); return; }
        bool show=false; for(auto&t:P->tracks) if(t.hasTakes && !t.takesShown){ show=true; break; }
        for(auto&t:P->tracks) if(t.hasTakes) t.takesShown=show;
        updateGeometry(); update(); novaStatus(show?"Carriles de tomas mostrados":"Carriles de tomas ocultados"); }
    void insertTakeLane(){   // inserta un carril de tomas vacío en la pista seleccionada
        int i=selTrack>=0?selTrack:selHeader; if(i<0||i>=P->tracks.size()||P->tracks[i].isGroup){ novaStatus("Selecciona una pista"); return; }
        Track&t=P->tracks[i]; Take tk; tk.name=QString("%1 toma %2").arg(t.name).arg(t.takes.size()+1); tk.color=t.edge;
        t.takes.push_back(tk); t.hasTakes=true; t.takesShown=true; updateGeometry(); update(); novaStatus("Carril de tomas insertado"); }
    void cycleComp(int dir){   // Ctrl+↑/↓: cambia a la toma siguiente/anterior en el tramo seleccionado
        int i=selTrack>=0?selTrack:selHeader; if(i<0||i>=P->tracks.size()){ novaStatus("Selecciona una pista con tomas"); return; }
        Track&t=P->tracks[i]; if(!t.hasTakes||t.takes.isEmpty()){ novaStatus("La pista no tiene tomas"); return; }
        double a=loopOn?loopA:0, b=loopOn?loopB:beats();   // tramo (usa el bucle si está activo)
        int cur=-1; for(const CompRegion&r:t.comp) if(r.startBeat<b && r.endBeat>a){ cur=r.takeIndex; break; }
        int nx=((cur<0?0:cur)+dir); int n=t.takes.size(); nx=((nx%n)+n)%n;
        t.setComp(a,b,nx); update(); novaStatus(QString("Comp: toma %1").arg(nx+1)); if(onCompChanged)onCompChanged(); }
    std::function<void()> onCompChanged;   // al cambiar el comp (reconstruir motor)
    std::function<void(int,double)> onTrackGain;   // al arrastrar el volumen de una cabecera (aplicar al motor en vivo)
    std::function<void(int)> onTrackMuteSolo;      // al cambiar M/S en la cabecera (aplicar al motor en vivo)
    std::function<void(int,bool)> onFreeze;        // congelar(false) / aplanar(true) una pista: lo hace MainWindow (render)
    std::function<void(int)> onCompToClip;         // fusiona el comp en un clip y lo abre en el editor (lo hace MainWindow)
    std::function<void(int,int)> onWarpTake;       // warpea una toma (pista, toma) a la rejilla
    std::function<void(int)> onWarpAllTakes;       // warpea TODAS las tomas del comp a la rejilla
    std::function<void(int)> onBounceComp;         // vuelca el comp a una pista de audio nueva
    std::function<void(int)> onUnfreeze;           // descongelar una pista
    std::function<void(int,int)> onOpenEditor;     // doble clic en un clip -> abrirlo en el editor de onda
    void normalizeSelected(){ Clip*c=selClipPtr(); if(!c){ novaStatus("Selecciona un clip para normalizar"); return; }
        if(c->pcm.isEmpty()){ novaStatus("El clip no tiene audio real que normalizar"); return; }
        float mx=0.0001f; for(float v:c->pcm) mx=qMax(mx,std::fabs(v)); float g=0.98f/mx;
        for(float&v:c->pcm) v*=g; c->peaks.clear(); novaComputeClipPeaks(*c); update();
        novaStatus(QString("Normalizado «%1» (x%2)").arg(c->name).arg(g,0,'f',2)); }
    void toggleWarpSelected(const QString& what="Warp"){ Clip*c=selClipPtr(); if(!c){ novaStatus("Selecciona un clip"); return; }
        c->warp=!c->warp; update(); novaStatus(QString("%1 %2 en «%3»").arg(what, c->warp?"activado":"desactivado", c->name)); }
    void quantizeClipStarts(){ // encaja el inicio de los clips seleccionados a la rejilla de 1 beat
        auto q=[&](int t,int ci){ if(t<P->tracks.size()&&ci<P->tracks[t].clips.size()){ Clip&c=P->tracks[t].clips[ci]; c.startBeat=qRound(c.startBeat); } };
        if(!msel.isEmpty()){ for(auto&p:msel) q(p.first,p.second); } else q(selTrack,selClip);
        update(); novaStatus("Ataques encajados a la rejilla"); }
    void consolidateSelected(){   // fusiona los clips seleccionados de cada pista en uno
        if(msel.isEmpty()) return;
        QMap<int,QVector<int>> byT; for(auto&p:msel) byT[p.first].append(p.second);
        for(auto it=byT.begin();it!=byT.end();++it){ int t=it.key(); QVector<int>&idx=it.value();
            if(t>=P->tracks.size()||idx.size()<2) continue;
            double a=1e18,b=-1e18; QVector<float> pk; QColor col; QString nm;
            for(int ci:idx){ if(ci>=P->tracks[t].clips.size())continue; const Clip&c=P->tracks[t].clips[ci];
                a=qMin(a,c.startBeat); b=qMax(b,c.startBeat+c.lenBeat); if(pk.isEmpty()){pk=c.peaks;col=c.color;nm=c.name;} }
            std::sort(idx.begin(),idx.end(),std::greater<int>());
            for(int ci:idx) if(ci<P->tracks[t].clips.size()) P->tracks[t].clips.remove(ci);
            Clip m; m.name=nm.isEmpty()?"Consolidado":nm; m.startBeat=a; m.lenBeat=b-a; m.color=col; m.peaks=pk;
            P->tracks[t].clips.push_back(m); }
        msel.clear(); update(); }
    // Insertar silencio: desplaza a la derecha todos los clips que empiezan en/după `atBeat`,
    // en TODAS las pistas (como Ableton). len en beats.
    void insertSilence(double atBeat, double len){
        if(len<=0) return;
        for(Track&t:P->tracks) for(Clip&c:t.clips) if(c.startBeat>=atBeat-1e-6) c.startBeat+=len;
        if(onCompChanged) onCompChanged(); update(); }
    void insertSilenceAtPlayhead(double len){ insertSilence(playheadBeat,len); }
    // Crossfade automatico: cuando dos clips de una pista se solapan, el anterior
    // hace fundido de salida y el siguiente de entrada en el solapamiento (como Ableton).
    void autoCrossfades(){
        for(Track&t:P->tracks){ if(t.clips.size()<2) continue;
            QVector<int> idx; for(int i=0;i<t.clips.size();++i) idx.append(i);
            std::sort(idx.begin(),idx.end(),[&](int a,int b){return t.clips[a].startBeat<t.clips[b].startBeat;});
            for(int k=0;k+1<idx.size();++k){ Clip&c1=t.clips[idx[k]]; Clip&c2=t.clips[idx[k+1]];
                double ov=(c1.startBeat+c1.lenBeat)-c2.startBeat;
                if(ov>0.01 && ov<c1.lenBeat && ov<c2.lenBeat){ c1.fadeOut=qMax(c1.fadeOut,ov); c2.fadeIn=qMax(c2.fadeIn,ov); } }
        }
        if(onCompChanged) onCompChanged(); update(); }
    // Duplicar tiempo: copia el tramo [a,b) y lo inserta justo después, empujando el resto.
    void duplicateTimeRange(double a,double b){ if(b<=a) return; double len=b-a;
        for(Track&t:P->tracks){ QVector<Clip> copies;
            for(const Clip&c:t.clips){ double s=c.startBeat, e=c.startBeat+c.lenBeat;
                if(s>=a-1e-6 && e<=b+1e-6){ Clip d=c; d.startBeat=c.startBeat+len; copies.append(d); } }
            for(Clip&c:t.clips) if(c.startBeat>=b-1e-6) c.startBeat+=len;   // hueco para la copia
            for(const Clip&c:copies) t.clips.append(c); }
        if(onCompChanged) onCompChanged(); update(); }
    void addLocator(double beat, QString name=QString()){ Locator L; L.beat=qMax(0.0,beat);
        L.name=name.isEmpty()?QString("Loc %1").arg(P->locators.size()+1):name; P->locators.append(L);
        std::sort(P->locators.begin(),P->locators.end(),[](const Locator&a,const Locator&b){return a.beat<b.beat;});
        update(); novaStatus(QString("Localizador añadido en %1").arg(beat,0,'f',1)); }
    void addLocatorAtPlayhead(){ addLocator(playheadBeat); }
    // Borrar tiempo: elimina el tramo [a,b) en TODAS las pistas y desplaza el resto a la izquierda.
    void deleteTimeRange(double a,double b){ if(b<=a) return; double gap=b-a;
        for(Track&t:P->tracks){ QVector<Clip> keep;
            for(Clip c:t.clips){ double s=c.startBeat, e=c.startBeat+c.lenBeat;
                if(e<=a){ keep.append(c); }                                   // antes del tramo
                else if(s>=b){ c.startBeat-=gap; keep.append(c); }            // después: se desplaza
                else if(s>=a && e<=b){ /* dentro: se elimina */ }
                else if(s<a && e>b){ c.lenBeat-=gap; keep.append(c); }        // atraviesa: encoge
                else if(s<a && e<=b){ c.lenBeat=a-s; keep.append(c); }        // cola dentro: recorta final
                else { c.lenBeat=e-b; c.startBeat=a; keep.append(c); }        // cabeza dentro
            }
            t.clips=keep; }
        if(onCompChanged) onCompChanged(); update(); }
    void reverseSelected(){ auto rev=[&](int t,int ci){ if(t>=P->tracks.size()||ci>=P->tracks[t].clips.size())return; Clip&c=P->tracks[t].clips[ci];
            if(!c.pcm.isEmpty()){ int ch=c.pcmCh>0?c.pcmCh:2; int fr=c.pcm.size()/ch;   // invierte el AUDIO real
                for(int a=0,b=fr-1;a<b;a++,b--) for(int k=0;k<ch;k++) std::swap(c.pcm[a*ch+k],c.pcm[b*ch+k]); }
            std::reverse(c.peaks.begin(),c.peaks.end()); };
        if(!msel.isEmpty()){ for(auto&p:msel) rev(p.first,p.second); } else if(selTrack>=0&&selClip>=0) rev(selTrack,selClip);
        update(); novaStatus("Clip invertido"); }
    void zoomIn(){ pxPerBeat=qBound(4.0,pxPerBeat*1.2,120.0); setMinimumWidth(HDR+int(beats()*pxPerBeat)); updateGeometry(); update(); }
    void zoomOut(){ pxPerBeat=qBound(4.0,pxPerBeat/1.2,120.0); setMinimumWidth(HDR+int(beats()*pxPerBeat)); updateGeometry(); update(); }
    void zoomFit(){ double maxB=16; for(auto&t:P->tracks) for(auto&c:t.clips) maxB=qMax(maxB,c.startBeat+c.lenBeat);
        int vw=parentWidget()?parentWidget()->width():width(); pxPerBeat=qBound(4.0,(vw-HDR-20)/qMax(1.0,maxB),120.0);
        setMinimumWidth(HDR+int(beats()*pxPerBeat)); updateGeometry(); update(); }
    // divide el clip (t,ci) en el beat p: cada trozo conserva su parte del audio
    void splitClipAt(int t, int ci, double p){
        if(t<0||ci<0||t>=P->tracks.size()||ci>=P->tracks[t].clips.size()) return;
        Clip&c=P->tracks[t].clips[ci];
        if(p<=c.startBeat+0.01||p>=c.startBeat+c.lenBeat-0.01) return;   // fuera del clip
        if(c.srcLen<=0 && (!c.pcm.isEmpty()||!c.wavPath.isEmpty())){ c.srcLen=c.lenBeat; c.srcBeat=0; }
        double cut=p-c.startBeat;                       // beats desde el inicio del clip
        Clip left=c, right=c;
        left.lenBeat=cut; left.fadeOut=0;
        right.startBeat=p; right.lenBeat=c.startBeat+c.lenBeat-p; right.fadeIn=0;
        if(c.srcLen>0) right.srcBeat=c.srcBeat+cut;     // el trozo derecho empieza más adentro del audio
        P->tracks[t].clips[ci]=left; P->tracks[t].clips.insert(ci+1,right);
        update();
    }
    void splitAtPlayhead(){
        // Parte el clip que esté bajo el cabezal: primero el seleccionado si el cabezal
        // cae dentro; si no, busca cualquier clip (pista seleccionada primero) bajo el cabezal.
        auto inside=[&](int t,int ci){ if(t<0||ci<0||t>=P->tracks.size()||ci>=P->tracks[t].clips.size())return false;
            const Clip&c=P->tracks[t].clips[ci]; return playheadBeat>c.startBeat+0.001 && playheadBeat<c.startBeat+c.lenBeat-0.001; };
        if(inside(selTrack,selClip)){ splitClipAt(selTrack,selClip,playheadBeat); return; }
        int order0 = (selTrack>=0&&selTrack<P->tracks.size())? selTrack : 0;
        for(int d=0; d<P->tracks.size(); ++d){ int t=(order0+d)%P->tracks.size();
            for(int ci=0;ci<P->tracks[t].clips.size();++ci) if(inside(t,ci)){ selTrack=t; selClip=ci; splitClipAt(t,ci,playheadBeat); return; } }
        novaStatus("Mueve el cabezal (clic en la regla) sobre un clip para partir");
    }
    void setRazor(bool on){ razor=on; setCursor(on?Qt::SplitHCursor:Qt::ArrowCursor);
        novaStatus(on?"Tijera activada: haz clic en un clip para dividirlo (varios cortes)":"Tijera desactivada"); update(); }
    bool razorOn() const { return razor; }
    Arranger(Project *p, QWidget *parent=nullptr) : QWidget(p ? parent : parent), P(p) {
        setMouseTracking(true);
        setMinimumWidth(HDR + int(240*pxPerBeat));
    }
    bool followOn=false;
    void setFollow(bool f){ followOn=f; }
    double playhead() const { return playheadBeat; }
    void setPlayhead(double beat){ playheadBeat=beat;
        if(followOn){ if(QScrollArea* s=enclosingScroll()){
            int px=beatToX(beat); QScrollBar* hb=s->horizontalScrollBar();
            int vw=s->viewport()->width(), cur=hb->value();
            if(px < cur+HDR+40 || px > cur+vw-60) hb->setValue(qMax(0, px - vw/2)); } }
        update(); }
    void expandAllGroups(){ for(auto&t:P->tracks) if(t.isGroup&&t.childCount>0) t.collapsed=false; updateGeometry(); update(); }
    // AUT del transporte: mostrar/ocultar los carriles de automatizacion de todas las pistas
    bool automationShown=false;
    void showAllAutomation(bool on){ automationShown=on;
        for(auto&t:P->tracks){ if(t.isGroup) continue; t.autoShown=on;
            if(on && t.autoPts.isEmpty()){ t.autoPts={QPointF(0,t.volume),QPointF(16,t.volume)}; t.autoCurve={0,0}; } }
        updateGeometry(); update(); }
    // recuenta cuantas pistas hijas tiene cada grupo (tras meter/sacar/desagrupar)
    void recomputeGroupCounts(){
        for(int i=0;i<P->tracks.size();++i) if(P->tracks[i].isGroup){
            int gi=P->tracks[i].indent, c=0;
            for(int k=i+1;k<P->tracks.size() && P->tracks[k].indent>gi; ++k) ++c;
            P->tracks[i].childCount=c;
        }
    }

    double beats() const { return 240; }                 // longitud visible (beats)
    int  beatToX(double b) const { return HDR + int(b*pxPerBeat); }
    double xToBeat(int x)  const { return (x-HDR)/pxPerBeat; }
    QScrollArea* enclosingScroll() const {   // el QScrollArea que contiene el arreglo (para el zoom)
        QWidget* w=parentWidget();
        while(w){ if(QScrollArea* s=qobject_cast<QScrollArea*>(w)) return s; w=w->parentWidget(); }
        return nullptr; }
    int  barBeats() const { return P ? P->tsNum : 4; }

    int trackHeight(const Track &t) const {
        int h = (t.rowH>0)? t.rowH : BASE;        // alto personalizado (arrastrable) o por defecto
        if (t.hasTakes && t.takesShown) h += t.takes.size()*TAKEH;
        if (t.autoShown) h += AUTOH;
        return h;
    }
    int autoStripTop(int idx) const {
        const Track &t=P->tracks[idx];
        int y=trackTop(idx)+BASE;
        if (t.hasTakes && t.takesShown) y += t.takes.size()*TAKEH;
        return y;
    }
    // ¿esta pista está oculta por un grupo padre plegado?
    bool isHidden(int idx) const {
        const Track &t=P->tracks[idx];
        if (t.indent<=0) return false;
        for (int i=idx-1;i>=0;--i){
            if (P->tracks[i].indent < t.indent)
                return P->tracks[i].isGroup ? P->tracks[i].collapsed : false;
        }
        return false;
    }
    int trackHeightIdx(int idx) const { return isHidden(idx)?0:trackHeight(P->tracks[idx]); }
    int trackTop(int idx) const {
        int y = RULER;
        for (int i=0;i<idx;i++) y += trackHeightIdx(i);
        return y;
    }

    // Índice de inserción al soltar una pista arrastrada (según la y del ratón).
    int dropIndexAtY(int y) const {
        for(int i=0;i<P->tracks.size();++i){ if(isHidden(i)) continue;
            int top=trackTop(i), h=trackHeight(P->tracks[i]);
            if(y < top + h/2) return i;        // soltar ANTES de esta pista
        }
        return P->tracks.size();              // soltar al final
    }
    int contentHeight() const { int h=RULER; for(int i=0;i<P->tracks.size();++i) h+=trackHeightIdx(i); return h+40; }
    QSize sizeHint() const override { return QSize(HDR + int(beats()*pxPerBeat), contentHeight()); }
    // en un QScrollArea con widgetResizable, el minimo fuerza el tamano real ->
    // asi aparecen las barras y la rueda del raton desplaza de verdad
    QSize minimumSizeHint() const override { return QSize(HDR + int(beats()*pxPerBeat), contentHeight()); }

    // --- Geometria del encabezado (clavado al diseno del usuario) ---
    //     Compartida por el pintado y la deteccion de clics para que coincidan.
    //     Filas: nombre (y+4), [Ent][Salida] (y+22), IN/arm/M/S..A (y+42), volumen (y+62)
    int  ioLeft(int i) const { return P->tracks[i].indent*14 + 8; }
    bool isComp(int i) const { return P->tracks[i].hasTakes; }
    bool isReturnT(int i) const { const Track&t=P->tracks[i];
        return t.kind==TrackKind::Return || t.name.toLower().startsWith("retorno") || t.name.toLower().startsWith("buteo"); }
    bool hdControls(int i) const {                    // muestra controles (no en pistas de comp)
        const Track&t=P->tracks[i]; return !t.hasTakes && trackHeight(t) >= 74; }
    QRect hdEntRect(int i) const { int L=ioLeft(i); return QRect(L, trackTop(i)+22, 56, 15); }
    QRect hdOutRect(int i) const { int L=ioLeft(i)+60; return QRect(L, trackTop(i)+22, HDR-L-6, 15); }
    QRect hdInRect (int i) const { int L=ioLeft(i); return QRect(L, trackTop(i)+42, 22, 14); }
    QRect hdArmRect(int i) const { int L=ioLeft(i)+26; return QRect(L, trackTop(i)+42, 14, 14); }
    QRect hdMRect  (int i) const { int L=ioLeft(i)+44; return QRect(L, trackTop(i)+42, 16, 14); }
    QRect hdSRect  (int i) const { int L=ioLeft(i)+62; return QRect(L, trackTop(i)+42, 16, 14); }
    QRect hdARect  (int i) const { return QRect(HDR-24, trackTop(i)+42, 18, 14); }
    QRect hdVolRect(int i) const { int L=ioLeft(i); return QRect(L, trackTop(i)+62, HDR-L-8, 11); }
    int countChildren(int i) const { int c=0,gi=P->tracks[i].indent;
        for(int k=i+1;k<P->tracks.size()&&P->tracks[k].indent>gi;++k) c++; return c; }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.fillRect(rect(), T_BG());

        // --- regla de compases ---
        g.fillRect(0,0,width(),RULER, T_RULER());
        if (loopOn){ int lx1=beatToX(loopA), lx2=beatToX(loopB);
            g.fillRect(lx1,0,lx2-lx1,4, QColor(0xe8,0xb2,0x00));
            g.fillRect(lx1,0,2,RULER, QColor(0xe8,0xb2,0x00,120));
            g.fillRect(lx2-2,0,2,RULER, QColor(0xe8,0xb2,0x00,120)); }
        // rejilla fina de encaje (si cada división es suficientemente ancha)
        if(snapBeats>0 && pxPerBeat*snapBeats>=7.0){
            g.setPen(QColor(T_GRID().red(),T_GRID().green(),T_GRID().blue(),70));
            for(double b=0; beatToX(b)<width(); b+=snapBeats){ int x=beatToX(b); if(x>=HDR) g.drawLine(x,RULER,x,height()); }
        }
        for (int bar=0; beatToX(bar*barBeats())<width(); ++bar) {
            int x = beatToX(bar*barBeats());
            g.setPen(T_GRID()); g.drawLine(x,RULER,x,height());
            g.setPen(QColor(0x9a,0x9a,0x9a));   // números de compás en gris (como Ableton)
            g.drawText(x+3,15, QString("\u25B8%1").arg(bar+1));
        }
        // --- localizadores (marcadores con bandera, como Ableton) ---
        for(const Locator& L : P->locators){ int lx=beatToX(L.beat); if(lx<HDR||lx>width()) continue;
            g.setPen(QColor(0x5a,0xc8,0xe8,90)); g.drawLine(lx,RULER,lx,height());
            g.setBrush(QColor(0x5a,0xc8,0xe8)); g.setPen(Qt::NoPen);
            QPolygon fl; fl<<QPoint(lx,RULER-9)<<QPoint(lx+9,RULER-9)<<QPoint(lx,RULER); g.drawPolygon(fl);
            g.setBrush(Qt::NoBrush); g.setPen(QColor(0xdf,0xf4,0xff)); QFont lf=g.font(); lf.setPointSize(7); g.setFont(lf);
            g.drawText(lx+11,RULER-2, L.name); g.setFont(QFont()); }

        // --- pistas ---
        for (int i=0;i<P->tracks.size();++i) {
            if (isHidden(i)) continue;                   // oculta por grupo plegado
            const Track &t = P->tracks[i];
            int y = trackTop(i), h = trackHeight(t);
            int ind = t.indent*14;                       // sangría de pista hija

            // ===== CABECERA (clavada al diseno del usuario) =====
            QRect hd(0,y,HDR,h);
            g.fillRect(hd, t.indent>0?T_HDR2():T_HDR());
            // --- TINTE DE FONDO según el TIPO de pista, para diferenciarlas de un vistazo ---
            if(!t.isGroup){ QColor tint;
                if(t.kind==TrackKind::Instrument) tint=QColor(0x6f,0xb0,0x6f,34);   // verde = instrumento (MIDI)
                else if(t.kind==TrackKind::Return) tint=QColor(0x5a,0x9a,0xd0,34);  // azul = retorno
                else tint=QColor(0xd0,0x90,0x40,30);                                // ámbar = audio
                g.fillRect(hd, tint);
            }
            if (i==selHeader) g.fillRect(hd, QColor(0xff,0xff,0xff,20));   // pista seleccionada (realce neutro, como Ableton)
            g.fillRect(ind,y,5,h, t.edge);                 // franja de color de identidad (más ancha)
            // icono de tipo junto a la franja
            if(!t.isGroup && h>14){ g.setPen(QColor(0xff,0xff,0xff,150)); QFont sf=g.font(); sf.setPointSize(7); sf.setBold(true); g.setFont(sf);
                const char* tag = (t.kind==TrackKind::Instrument)?"MIDI":(t.kind==TrackKind::Return)?"RET":"AUD";
                g.drawText(ind+8, y+11, tag); }
            // --- VU de nivel en el borde derecho de la cabecera (verde/amarillo/rojo, como Ableton) ---
            if(!t.isGroup && h>14){ int mw=4, mx=HDR-mw-2, my=y+3, mh=h-6;
                g.fillRect(mx,my,mw,mh, QColor(0x10,0x10,0x10));
                float lv=qBound(0.0f,t.meter,1.0f); int fh=int(mh*lv);
                if(fh>0){ QLinearGradient lg(0,my+mh,0,my);
                    lg.setColorAt(0.0,QColor(0x3a,0xc8,0x6a)); lg.setColorAt(0.72,QColor(0xe8,0xb2,0x00)); lg.setColorAt(1.0,QColor(0xe2,0x4a,0x3b));
                    g.fillRect(mx,my+mh-fh,mw,fh, QBrush(lg)); }
                g.setPen(QColor(0,0,0,120)); g.drawRect(mx,my,mw,mh); }
            bool isGrp = t.isGroup;
            bool comp  = t.hasTakes;                        // pista de comp
            bool ret   = isReturnT(i);
            int  L     = ioLeft(i);
            // helpers de dibujo de celdas/botones
            auto cell=[&](const QRect&r,const QString&txt){
                g.setBrush(novaLight()?QColor(0x26,0x26,0x2b):QColor(0x12,0x12,0x14));
                g.setPen(QColor(0,0,0,80)); g.drawRect(r);
                g.setPen(T_TEXTDIM()); QFont f=g.font(); f.setPointSize(8); g.setFont(f);
                g.drawText(r.adjusted(4,0,-12,0), Qt::AlignVCenter|Qt::AlignLeft,
                           g.fontMetrics().elidedText(txt,Qt::ElideRight,r.width()-15));
                g.drawText(QRect(r.right()-11,r.top(),10,r.height()),Qt::AlignCenter,QChar(0x25BE));
                g.setFont(QFont()); g.setBrush(Qt::NoBrush); };
            auto btn=[&](const QRect&r,const QString&lbl,bool on,QColor onc){
                g.setBrush(on?onc:(novaLight()?QColor(0x26,0x26,0x2b):QColor(0x15,0x15,0x15)));
                g.setPen(QColor(0,0,0,80)); g.drawRect(r);
                g.setPen(on?QColor(0x1a,0x1a,0x1a):T_TEXTDIM()); QFont f=g.font(); f.setPointSize(8); g.setFont(f);
                g.drawText(r,Qt::AlignCenter,lbl); g.setFont(QFont()); g.setBrush(Qt::NoBrush); };

            // --- fila 1: nombre / titulo de grupo ---
            if(isGrp){
                g.setPen(QColor(0xe8,0xb2,0x00)); QFont bf=g.font(); bf.setBold(true); g.setFont(bf);
                g.drawText(QRect(ind+6,y+3,14,16),Qt::AlignVCenter|Qt::AlignLeft, QString(t.collapsed?QChar(0x25B6):QChar(0x25BC)));
                g.drawText(QRect(ind+22,y+3,HDR-ind-28,16),Qt::AlignVCenter|Qt::AlignLeft,
                           QString("%1  \u00B7 %2 pistas").arg(t.name).arg(countChildren(i)));
                g.setFont(QFont());
            } else {
                g.setPen(T_TEXT()); QFont bf=g.font(); bf.setBold(t.indent==0); g.setFont(bf);
                g.drawText(QRect(L,y+3,HDR-L-16,16),Qt::AlignVCenter|Qt::AlignLeft,
                           g.fontMetrics().elidedText(t.name,Qt::ElideRight,HDR-L-18));
                g.setFont(QFont());
                g.setPen(T_TEXTDIM()); g.drawText(QRect(HDR-16,y+3,12,15),Qt::AlignCenter,QString(QChar(0x25BE)));
            }

            if(comp && !isGrp){
                g.setPen(QColor(0x66,0x66,0x66)); QFont f=g.font(); f.setPointSize(8); g.setFont(f);
                g.drawText(hd.adjusted(L,0,-6,-6), Qt::AlignBottom|Qt::AlignLeft, "arrastra el tramo \u2192 comp");
                g.setFont(QFont());
            } else if (hdControls(i)) {
                // --- fila 2: entrada/ruteo + salida ---
                if(ret){ cell(QRect(L,y+22,HDR-L-28,15), "RUTEO"); }
                else {
                    // ENTRADA: si recibe ruteo de otra(s) pista(s), muéstralo ("← de X") para
                    // que se vea de dónde viene el sonido (resample/bounce interno).
                    QString src = novaRouteSourceName(i);
                    QString ent = t.inputSrc.isEmpty()?QString("Ent 1"):t.inputSrc;
                    if(!src.isEmpty()) ent = (t.inputSrc.startsWith("Resample")?QString("Resample"):ent) + " \u2190 " + src;
                    cell(hdEntRect(i), ent);
                    cell(hdOutRect(i), t.outputDst.isEmpty()?QString("ninguno"):t.outputDst);
                }
                // --- fila 3: IN . M S ...... A ---
                if(!ret){
                    const char* ML[]={"IN","AU","OF"};
                    btn(hdInRect(i), ML[qBound(0,t.monitor,2)], t.monitor==0, QColor(0x5a,0x9a,0xd0));
                    QRect ar=hdArmRect(i);
                    g.setBrush(t.armed?QColor(0xe2,0x4a,0x3b):(novaLight()?QColor(0x26,0x26,0x2b):QColor(0x15,0x15,0x15)));
                    g.setPen(QColor(0,0,0,80)); g.drawRect(ar);
                    g.setPen(t.armed?QColor(0xff,0xff,0xff):QColor(0xe2,0x4a,0x3b));
                    g.drawText(ar,Qt::AlignCenter,QString(QChar(0x25CF))); g.setBrush(Qt::NoBrush);
                }
                btn(hdMRect(i),"M",t.mute, QColor(0xe8,0xb2,0x00));
                btn(hdSRect(i),"S",t.solo, QColor(0x5a,0x9a,0xd0));   // Solo azul (como Ableton)
                btn(hdARect(i),"A",t.autoShown, QColor(0xe8,0xb2,0x00));
                // --- fila 4: volumen ---
                QRect vr=hdVolRect(i);
                g.setBrush(QColor(0x0e,0x0e,0x10)); g.setPen(QColor(0,0,0,80)); g.drawRect(vr);
                int fw=int((vr.width()-2)*qBound(0.0,t.volume,1.2)/1.2);
                g.fillRect(vr.x()+1,vr.y()+1,fw,vr.height()-2, ret?QColor(0x5a,0x9a,0xd0):QColor(0x86,0x86,0x82));
                g.setBrush(Qt::NoBrush);
            }
            // --- caja del grupo (borde dorado alrededor del grupo y sus hijas) ---
            if(isGrp && !t.collapsed){
                int endY=y+h;
                for(int k=i+1;k<P->tracks.size();++k){ if(P->tracks[k].indent<=t.indent) break;
                    if(isHidden(k)) continue; endY=trackTop(k)+trackHeight(P->tracks[k]); }
                g.setPen(QColor(0xe8,0xb2,0x00,150)); g.setBrush(Qt::NoBrush);
                g.drawRect(ind+1, y+1, HDR-ind-3, endY-y-2);
            }

            // --- fila principal: resultado del comp o clips ---
            int laneY=y, laneH=BASE;
            g.setPen(T_LINE());
            g.drawLine(HDR,y,width(),y);
            if (t.hasTakes) {
                for (const CompRegion &r : t.comp)
                    drawTakeRegion(g, t, r.takeIndex, r.startBeat, r.endBeat,
                                   laneY+4, laneH-8, true);
            } else {
                for (int ci=0; ci<t.clips.size(); ++ci) {
                    novaComputeClipPeaks(P->tracks[i].clips[ci]);   // asegura onda visible
                    drawClip(g, t, t.clips[ci], laneY+4, laneH-8, selOf(i,ci));
                }
            }

            // --- carriles de tomas (comping) ---
            if (t.hasTakes && t.takesShown) {
                for (int k=0;k<t.takes.size();++k) {
                    int ty = y + BASE + k*TAKEH;
                    g.fillRect(HDR,ty,width()-HDR,TAKEH, T_LANE());
                    g.setPen(QColor(0x15,0x15,0x15)); g.drawLine(HDR,ty,width(),ty);
                    // onda completa de la toma, atenuada (SOLO su tramo real, no todo el arreglo)
                    double tkA=t.takes[k].startBeat, tkB=tkA+qMax(0.25,t.takes[k].lenBeat);
                    drawTakeRegion(g, t, k, tkA, tkB, ty+3, TAKEH-6, false);
                    // tramo activo de esta toma, resaltado
                    for (const CompRegion &r : t.comp) if (r.takeIndex==k)
                        drawTakeRegion(g, t, k, r.startBeat, r.endBeat, ty+3, TAKEH-6, true);
                    // etiqueta
                    g.setPen(QColor(0x88,0x88,0x88));
                    g.drawText(HDR+4,ty+13, t.takes[k].name);
                }
            }

            // --- carril de automatizacion ---
            if (t.autoShown) {
                int ay=autoStripTop(i), ah=AUTOH, pad=6;
                g.fillRect(HDR,ay,width()-HDR,ah, T_AUTO());
                g.setPen(QColor(0x15,0x15,0x15)); g.drawLine(HDR,ay,width(),ay);
                // chip selector de parametro
                g.setBrush(QColor(0x2a,0x2a,0x1a)); g.setPen(QColor(0xe8,0xb2,0x00));
                g.drawRect(4,ay+4,HDR-14,18); g.setBrush(Qt::NoBrush);
                g.drawText(10,ay+17, t.autoParam+"  \u25BE");
                // envolvente (lineas + puntos)
                auto vy=[&](double v){ return ay+ah-pad - int(v*(ah-2*pad)); };
                const QVector<QPointF> &pts=t.autoPts;
                g.setRenderHint(QPainter::Antialiasing,true);
                g.setPen(QPen(QColor(0xe8,0xb2,0x00),2));
                if (pts.size()>=2){
                    QPainterPath path; path.moveTo(beatToX(pts[0].x()),vy(pts[0].y()));
                    for (int k=0;k+1<pts.size();++k){
                        double x1=beatToX(pts[k].x()),y1=vy(pts[k].y());
                        double x2=beatToX(pts[k+1].x()),y2=vy(pts[k+1].y());
                        bool curve = k<t.autoCurve.size() && t.autoCurve[k]==1;
                        if (curve) path.cubicTo(QPointF((x1+x2)/2,y1),QPointF((x1+x2)/2,y2),QPointF(x2,y2));
                        else path.lineTo(x2,y2);
                    }
                    g.drawPath(path);
                }
                for (int k=0;k<pts.size();++k){
                    int x=beatToX(pts[k].x()),y=vy(pts[k].y());
                    bool curve = k<t.autoCurve.size() && t.autoCurve[k]==1;
                    g.setPen(QColor(0xe8,0xb2,0x00));
                    if (curve){ g.setBrush(Qt::NoBrush); g.drawEllipse(QPoint(x,y),4,4);
                                g.setBrush(QColor(0xe8,0xb2,0x00)); g.drawEllipse(QPoint(x,y),1,1); }
                    else { g.setBrush(QColor(0xe8,0xb2,0x00)); g.drawEllipse(QPoint(x,y),3,3); }
                }
                g.setBrush(Qt::NoBrush);
                g.setRenderHint(QPainter::Antialiasing,false);
            }

            // previsualizacion del arrastre
            if (dragging && dragTrack==i) {
                int x1=beatToX(qMin(dragA,dragB)), x2=beatToX(qMax(dragA,dragB));
                int ty = y + BASE + dragTake*TAKEH;
                g.setPen(QPen(QColor(0xe8,0xb2,0x00),1));
                g.setBrush(QColor(0xe8,0xb2,0x00,60));
                g.drawRect(x1,ty+2,x2-x1,TAKEH-4);
            }
        }
        // marquesina de seleccion
        if(boxing){ QRect r=QRect(boxA,boxB).normalized();
            g.setPen(QPen(QColor(0xe8,0xb2,0x00),1)); g.setBrush(QColor(0xe8,0xb2,0x00,40)); g.drawRect(r); g.setBrush(Qt::NoBrush); }
        // --- indicador de SOLTADO al reordenar pistas (línea donde caerá la pista) ---
        if(trackDragging && trackDropIdx>=0){
            int dy = (trackDropIdx<P->tracks.size())? trackTop(trackDropIdx) : contentHeight()-40;
            g.setPen(QPen(QColor(0x4a,0xa8,0xff),3)); g.drawLine(0,dy,width(),dy);
            g.setBrush(QColor(0x4a,0xa8,0xff)); g.setPen(Qt::NoPen);
            g.drawEllipse(QPoint(6,dy),4,4); g.setBrush(Qt::NoBrush);
        }
        // --- GRABACIÓN EN VIVO: región roja que crece en el carril armado ---
        if(recActive && recTrk>=0 && recTrk<P->tracks.size()){
            int ry=trackTop(recTrk)+4, rh=BASE-8;
            int rx1=qMax(HDR, beatToX(recStart));
            int rx2=qMax(rx1+2, beatToX(playheadBeat));
            QRect rr(rx1, ry, rx2-rx1, rh);
            g.setBrush(QColor(0xd0,0x30,0x30,70)); g.setPen(QPen(QColor(0xff,0x55,0x55),1));
            g.drawRect(rr); g.setBrush(Qt::NoBrush);
            // waveform en vivo de lo que entra (ASIO)
            int wN=rx2-rx1;
            if(wN>2){ QVector<float> pk(wN); int got=nova_asio_rec_peaks(pk.data(), wN);
                if(got>0){ g.setPen(QColor(0xff,0x90,0x90)); int mid=ry+rh/2;
                    for(int x=0;x<got && rx1+x<width();++x){ int amp=int((rh/2-2)*pk[x]); g.drawLine(rx1+x,mid-amp,rx1+x,mid+amp);} }
            }
            // etiqueta y medidor de nivel
            g.setPen(QColor(0xff,0x80,0x80)); g.setFont(QFont("",8,QFont::Bold));
            g.drawText(rx1+4, ry+12, "\u25CF Grabando");
            float lvl=nova_asio_rec_level();
            int mw=int(40*qBound(0.0f,lvl,1.0f));
            g.fillRect(rx1+70, ry+5, mw, 5, QColor(0x50,0xff,0x70));
            g.setPen(QColor(0x60,0x60,0x60)); g.drawRect(rx1+70, ry+5, 40, 5);
        }
        // cabezal de reproduccion
        int px=beatToX(playheadBeat);
        if(px>=HDR){ g.setPen(QPen(QColor(0xe8,0xb2,0x00),1)); g.drawLine(px,0,px,height()); }
    }

    // dibuja un tramo de una toma (onda) entre dos beats
    // Color distinto por carril de toma (y el comp hereda el color de su toma de origen)
    static QColor takeLaneColor(int k){
        static const QColor pal[] = {
            QColor(0xd0,0x6a,0x3a), QColor(0x3a,0x8a,0xd0), QColor(0x5a,0xc0,0x6a),
            QColor(0xc8,0x9a,0x1e), QColor(0xa0,0x6a,0xd0), QColor(0xd0,0x3a,0x6a),
            QColor(0x3a,0xc0,0xc0), QColor(0x9a,0xc0,0x3a), QColor(0xd0,0x9a,0x6a),
            QColor(0x6a,0x7a,0xd0) };
        int n=(int)(sizeof(pal)/sizeof(pal[0])); return pal[((k%n)+n)%n];
    }
    void drawTakeRegion(QPainter &g, const Track &t, int tk, double a, double b,
                        int y, int h, bool active) {
        if (tk<0 || tk>=t.takes.size()) return;
        int x1=beatToX(a), x2=beatToX(b); if (x2<=x1) return;
        const Take &take = t.takes[tk];
        QColor base = takeLaneColor(tk);   // color por índice de toma: cada carril diferente
        QColor fill = active ? base : base.darker(170);
        g.fillRect(x1,y,x2-x1,h, fill.darker(active?130:200));
        // onda REAL (de los picos de la toma, bucle de 8 beats)
        const QVector<float> &pk=take.peaks;
        g.setPen(active ? base.lighter(165) : base.lighter(120));
        int mid=y+h/2, x0=qMax(x1,HDR);
        for (int x=x0; x<x2 && x<width(); ++x) {
            double frac = xToBeat(x)/8.0; frac-=floor(frac);
            float e = pk.isEmpty()?0.3f : pk[qMin((int)(frac*pk.size()), pk.size()-1)];
            int amp=int((h/2-2)*e);
            g.drawLine(x,mid-amp,x,mid+amp);
        }
        if (active) { g.setPen(base.lighter(130)); g.drawRect(x1,y,x2-x1-1,h-1); }
    }

    void drawClip(QPainter &g, const Track &t, const Clip &c, int y, int h, bool sel=false) {
        int x1=beatToX(c.startBeat), x2=beatToX(c.startBeat+c.lenBeat);
        QColor col = c.color.isValid()? c.color : QColor(0x3a,0x3a,0x3a);
        g.fillRect(x1,y,x2-x1,h, col.darker(150));
        g.fillRect(x1,y,x2-x1,14, col);
        g.setPen(col.lighter(135)); g.drawLine(x1,y,x2-1,y);   // filo superior claro (como Ableton)
        // onda REAL del clip
        const QVector<float> &pk=c.peaks;
        if(!pk.isEmpty()){
            int mid=y+14+(h-14)/2, x0=qMax(x1,HDR);
            bool looped = c.loopOn && c.loopUnitBeats>0.001 && c.loopB>c.loopA;
            if(looped){
                // BUCLE: repite el tramo [loopA,loopB] de los picos cada loopUnitBeats,
                // y marca el inicio de cada repetición con una línea tenue.
                double pa=c.loopA, pb=c.loopB; if(pb<=pa){pa=0;pb=1;}
                double ub=c.loopUnitBeats;
                g.setPen(col.lighter(155));
                for(int x=x0; x<x2 && x<width(); ++x){
                    double beatOff=double(x-x1)/qMax(1.0,pxPerBeat);
                    double posInUnit=fmod(beatOff,ub)/ub;                 // 0..1 dentro de la repetición
                    double uu=pa+posInUnit*(pb-pa); int idx=qBound(0,(int)(uu*pk.size()),pk.size()-1);
                    int amp=int(((h-14)/2-2)*pk[idx]);
                    g.drawLine(x,mid-amp,x,mid+amp);
                }
                // separadores de repetición
                g.setPen(QPen(QColor(255,255,255,45),1));
                for(double bb=ub; bb < c.lenBeat-1e-3; bb+=ub){ int xr=x1+(int)(bb*pxPerBeat); if(xr>x0&&xr<x2) g.drawLine(xr,y+14,xr,y+h); }
            } else {
                // ventana de contenido: muestra sólo el tramo [srcBeat, srcBeat+lenBeat] del audio
                double u0 = (c.srcLen>0)? c.srcBeat/c.srcLen : 0.0;
                double u1 = (c.srcLen>0)? (c.srcBeat+c.lenBeat)/c.srcLen : 1.0;
                g.setPen(col.lighter(155));
                for(int x=x0; x<x2 && x<width(); ++x){ double frac=double(x-x1)/double(qMax(1,x2-x1));
                    double uu=u0+frac*(u1-u0); int idx=qBound(0,(int)(uu*pk.size()),pk.size()-1);
                    int amp=int(((h-14)/2-2)*pk[idx]);
                    g.drawLine(x,mid-amp,x,mid+amp); }
            }
        }
        // --- NOTAS MIDI dentro del clip: solo las notas (barras), TODAS visibles ---
        if(!c.notes.isEmpty()){
            int topN=y+16, botN=y+h-3; int hN=qMax(6, botN-topN);
            int plo=127, phi=0; for(const ClipNote&n:c.notes){ plo=qMin(plo,n.pitch); phi=qMax(phi,n.pitch); }
            if(phi<plo){ plo=48; phi=72; } if(phi==plo){ plo=qMax(0,plo-2); phi=plo+4; }
            double span=qMax(1, phi-plo);
            double clipLen=qMax(0.0625, c.lenBeat);
            int rowH=qMax(2, qMin(5, hN/qMax(1,(phi-plo+1))));   // alto de cada nota, para que se distingan
            QColor nc(0xf2,0xf2,0xf5);                           // barras claras, bien visibles
            bool loopedMidi = c.loopOn && c.loopUnitBeats>0.001;
            double unit = loopedMidi? c.loopUnitBeats : clipLen;
            double regA = loopedMidi? c.loopA : 0.0;
            // Dibuja una nota (en coords de clip) recortada al ancho del clip.
            auto drawNote=[&](double ns,double ne,int pitch){
                if(ns>=clipLen) return; if(ne>clipLen) ne=clipLen; if(ne<=ns) return;
                int nx1=beatToX(c.startBeat+ns), nx2=beatToX(c.startBeat+ne);
                if(nx2<=nx1) nx2=nx1+1; if(nx1<x1) nx1=x1; if(nx2>x2) nx2=x2;
                int ny=botN - int((double)(pitch-plo)/span*hN) - rowH; if(ny<topN) ny=topN;
                g.fillRect(QRect(nx1, ny, qMax(1,nx2-nx1), rowH), nc);
            };
            g.setPen(Qt::NoPen); g.setBrush(nc);
            if(loopedMidi){
                // BUCLE: repite las notas del tramo [regA, regA+unit) a lo largo de TODO el clip,
                // de modo que al estirar el clip hacia la derecha salgan los loops repetidos dentro.
                for(double off=0; off<clipLen-1e-6; off+=unit){
                    for(const ClipNote&n:c.notes){
                        double rel=n.start-regA; if(rel<-1e-6 || rel>=unit-1e-9) continue;   // solo las del tramo
                        double ns=off+rel, ne=ns+qMax(0.03125, qMin(n.len, unit-rel));
                        drawNote(ns,ne,n.pitch);
                    }
                }
                // separadores tenues en cada repetición del bucle
                g.setPen(QPen(QColor(0xff,0xff,0xff,60),1));
                for(double off=unit; off<clipLen-1e-6; off+=unit){ int xr=beatToX(c.startBeat+off); if(xr>x1&&xr<x2) g.drawLine(xr,topN,xr,botN); }
                g.setPen(Qt::NoPen);
            } else {
                for(const ClipNote&n:c.notes) drawNote(n.start, n.start+qMax(0.03125,n.len), n.pitch);
            }
            g.setBrush(Qt::NoBrush);
        }
        // fundidos (fades) estilo Ableton
        int fiPx=int(c.fadeIn*pxPerBeat), foPx=int(c.fadeOut*pxPerBeat);
        g.setRenderHint(QPainter::Antialiasing,true);
        if(fiPx>1){ QPolygon p; p<<QPoint(x1,y)<<QPoint(x1+fiPx,y)<<QPoint(x1,y+h);
            g.setBrush(QColor(0,0,0,110)); g.setPen(Qt::NoPen); g.drawPolygon(p);
            g.setPen(QPen(QColor(0xff,0xff,0xff,170),1)); g.drawLine(x1,y+h,x1+fiPx,y); }
        if(foPx>1){ QPolygon p; p<<QPoint(x2,y)<<QPoint(x2-foPx,y)<<QPoint(x2,y+h);
            g.setBrush(QColor(0,0,0,110)); g.setPen(Qt::NoPen); g.drawPolygon(p);
            g.setPen(QPen(QColor(0xff,0xff,0xff,170),1)); g.drawLine(x2,y+h,x2-foPx,y); }
        // tiradores de fundido (esquinas superiores)
        g.setBrush(QColor(0xff,0xff,0xff,200)); g.setPen(Qt::NoPen);
        g.drawRect(x1+fiPx-3,y,5,5); g.drawRect(x2-foPx-2,y,5,5);
        g.setBrush(Qt::NoBrush); g.setRenderHint(QPainter::Antialiasing,false);
        g.setPen(QColor(0x15,0x15,0x15));
        g.drawText(x1+8+fiPx,y+11, c.name + (c.warp? "  ~warp":"") + (c.active?"":"  (off)"));
        if(!c.active){ g.fillRect(x1,y,x2-x1,h, QColor(0x30,0x30,0x30,150)); }   // desactivado
        if(sel){ g.setPen(QPen(QColor(0xff,0xff,0xff),2)); g.setBrush(Qt::NoBrush); g.drawRect(x1,y,x2-x1-1,h-1); }
    }

    // --- comping: arrastrar sobre un carril de toma ---
    int clipAt(const QPoint &p, int &trackOut, int &clipOut) const {
        for(int i=0;i<P->tracks.size();++i){
            if(isHidden(i)) continue; const Track&t=P->tracks[i];
            if(t.hasTakes) continue;
            int top=trackTop(i)+4, bot=trackTop(i)+BASE-4;
            if(p.y()<top||p.y()>bot||p.x()<HDR) continue;
            for(int ci=0;ci<t.clips.size();++ci){
                const Clip&c=t.clips[ci];
                int x1=beatToX(c.startBeat), x2=beatToX(c.startBeat+c.lenBeat);
                if(p.x()>=x1 && p.x()<=x2){ trackOut=i; clipOut=ci; return ci; }
            }
        }
        trackOut=clipOut=-1; return -1;
    }
    int takeLaneAt(const QPoint &p, int &trackOut) const {
        for (int i=0;i<P->tracks.size();++i) {
            if(isHidden(i)) continue; const Track &t=P->tracks[i];
            if (!(t.hasTakes && t.takesShown)) continue;
            int base = trackTop(i)+BASE;
            for (int k=0;k<t.takes.size();++k) {
                int ty=base+k*TAKEH;
                if (p.y()>=ty && p.y()<ty+TAKEH && p.x()>=HDR) { trackOut=i; return k; }
            }
        }
        trackOut=-1; return -1;
    }

    void handleAuto(int i,int ay,QMouseEvent*e){
        Track &t=P->tracks[i]; int pad=6;
        while(t.autoCurve.size()<t.autoPts.size()) t.autoCurve.append(0);
        for (int k=0;k<t.autoPts.size();++k){
            int x=beatToX(t.autoPts[k].x());
            int py=ay+AUTOH-pad-int(t.autoPts[k].y()*(AUTOH-2*pad));
            if (qAbs(e->x()-x)<6 && qAbs(e->y()-py)<6){
                if (e->modifiers()&Qt::ControlModifier){ t.autoCurve[k]^=1; update(); return; } // Bezier
                if (e->button()==Qt::RightButton){ t.autoPts.remove(k); t.autoCurve.remove(k); update(); return; }
                apTrack=i; apIdx=k; return;
            }
        }
        if (e->button()==Qt::RightButton) return;
        double b=qMax(0.0,xToBeat(e->x()));
        double v=qBound(0.0,1.0-double(e->y()-(ay+pad))/(AUTOH-2*pad),1.0);
        int ins=0; while(ins<t.autoPts.size() && t.autoPts[ins].x()<b) ins++;
        t.autoPts.insert(ins, QPointF(b,v)); t.autoCurve.insert(ins,0); apTrack=i; apIdx=ins; update();
    }
    // menu contextual de pista (clic derecho en la cabecera)
    void trackMenu(int i, QPoint gp){
        Track &t=P->tracks[i];
        QMenu m;
        QAction *cut=m.addAction("Cortar pista");
        QAction *cpy=m.addAction("Copiar pista");
        QAction *pst=m.addAction("Pegar pista"); pst->setEnabled(hasTrack);
        QAction *dup=m.addAction("Duplicar pista");
        QAction *del=m.addAction("Borrar pista");
        m.addSeparator();
        QAction *ren=m.addAction("Renombrar pista...");
        QMenu *colm=m.addMenu("Color de pista");
        static const QRgb tpal[]={0xffe24a3b,0xffe08a3a,0xffe8b200,0xff9ac84a,0xff3ab27a,0xff3a9ad0,
                                  0xff5a6ad0,0xff9a5ad0,0xffd05a9a,0xffc89a1e,0xff8a8a8a,0xffd0d0d0};
        QVector<QPair<QAction*,QColor>> tsw;
        for(QRgb rg:tpal){ QColor qc(rg); QPixmap pm(18,14); pm.fill(qc); QAction*sa=colm->addAction(QIcon(pm),""); tsw.append(qMakePair(sa,qc)); }
        colm->addSeparator(); QAction *colmore=colm->addAction("M\u00E1s colores...");
        m.addSeparator();
        QAction *insA=m.addAction("Insertar pista de audio");
        QAction *insM=m.addAction("Insertar pista MIDI");
        QAction *insR=m.addAction("Insertar pista de retorno");
        m.addSeparator();
        QAction *grp=(!t.isGroup)? m.addAction("Crear nuevo grupo para esta pista"):nullptr;
        // Meter en un grupo existente
        QVector<QPair<QAction*,int>> intoActs;
        if(!t.isGroup){
            QMenu *gi=nullptr;
            for(int k=0;k<P->tracks.size();++k) if(P->tracks[k].isGroup){
                if(!gi) gi=m.addMenu("Meter en grupo");
                intoActs.append(qMakePair(gi->addAction(P->tracks[k].name), k)); }
        }
        QAction *outg=(!t.isGroup && t.indent>0)? m.addAction("Sacar del grupo"):nullptr;
        QAction *ungrp=(t.isGroup)? m.addAction("Desagrupar"):nullptr;
        QAction *fold=(t.isGroup&&t.childCount>0)? m.addAction(t.collapsed?"Desplegar grupo":"Plegar grupo"):nullptr;
        m.addSeparator();
        QAction *c2c = t.hasTakes? m.addAction("Comp \u2192 clip (editar)") : nullptr;   // fusiona el comp y lo abre en el editor
        QAction *frz = t.frozen? nullptr : m.addAction("Congelar pista");
        QAction *unf = t.frozen? m.addAction("Descongelar pista") : nullptr;
        QAction *flat=m.addAction("Aplanar a audio");
        QAction *a=m.exec(gp); if(!a) return;
        auto status=[&](const QString&s){ if(QMainWindow*mw=qobject_cast<QMainWindow*>(window())) mw->statusBar()->showMessage(s,3000); };
        for(auto&pr:tsw) if(a==pr.first){ t.edge=pr.second; update(); return; }
        // meter esta pista en un grupo existente
        for(auto&pr:intoActs) if(a==pr.first){
            int gk=pr.second; Track moved=P->tracks[i];
            P->tracks.remove(i);
            if(i<gk) gk--;                                   // el grupo se desplaza al quitar i
            moved.indent = P->tracks[gk].indent + 1;
            int ins=gk+1; while(ins<P->tracks.size() && P->tracks[ins].indent>P->tracks[gk].indent) ins++;
            P->tracks.insert(ins, moved);
            P->tracks[gk].collapsed=false;                   // desplegar para ver la pista metida
            recomputeGroupCounts(); updateGeometry(); update(); return;
        }
        if(a==colmore){ QColor c=QColorDialog::getColor(t.edge,this,"Color de pista"); if(c.isValid()) t.edge=c; update(); return; }
        if(a==ren){ bool ok; QString s=QInputDialog::getText(this,"Renombrar pista","Nombre:",QLineEdit::Normal,t.name,&ok); if(ok) t.name=s; }
        else if(a==cpy){ s_track=t; hasTrack=true; }
        else if(a==cut){ s_track=t; hasTrack=true; if(P->tracks.size()>1) P->tracks.remove(i); }
        else if(a==pst && hasTrack){ Track d=s_track; d.name=s_track.name+" (pegada)"; P->tracks.insert(i+1,d); }
        else if(a==dup){ Track d=t; d.name=t.name+" copia"; P->tracks.insert(i+1,d); }
        else if(a==insA){ Track n; n.name="Audio nuevo"; n.edge=QColor(0x9a,0x9a,0x9a); n.clips={Clip{"Clip",0,4,n.edge,false,{}}}; P->tracks.insert(i+1,n); }
        else if(a==insM){ Track n; n.name="MIDI nuevo"; n.kind=TrackKind::Instrument; n.edge=QColor(0x6a,0x8a,0xc8); n.clips={Clip{"Clip",0,4,n.edge,false,{}}}; P->tracks.insert(i+1,n); }
        else if(a==insR){ Track n; n.name="Retorno"; n.kind=TrackKind::Return; n.edge=QColor(0x5a,0x9a,0xd0); P->tracks.insert(i+1,n); }
        else if(grp&&a==grp){ Track g; g.name="Grupo"; g.isGroup=true; g.childCount=1; g.edge=t.edge; g.collapsed=false;
            Track child=t; child.indent=1; P->tracks[i]=g; P->tracks.insert(i+1,child); }
        else if(ungrp&&a==ungrp){ t.isGroup=false; t.childCount=0; for(int k=i+1;k<P->tracks.size()&&P->tracks[k].indent>0;++k) P->tracks[k].indent=0; }
        else if(fold&&a==fold){ t.collapsed=!t.collapsed; }
        else if(outg&&a==outg){ P->tracks[i].indent=0; recomputeGroupCounts(); }
        else if(c2c&&a==c2c){ if(onCompToClip) onCompToClip(i); else status("No disponible"); return; }
        else if(frz&&a==frz){ if(onFreeze) onFreeze(i,false); else status("Congelar no disponible"); return; }
        else if(unf&&a==unf){ if(onUnfreeze) onUnfreeze(i); else status("Descongelar no disponible"); return; }
        else if(a==flat){ if(onFreeze) onFreeze(i,true); else status("Aplanar no disponible"); return; }
        else if(a==del){ if(P->tracks.size()>1) P->tracks.remove(i); }
        updateGeometry(); update();
    }
    // menu de zona vacia del arreglo (como el clic derecho en Ableton)
    void emptyMenu(int ti, double beat, QPoint gp){
        QMenu m;
        QAction *pst=m.addAction("Pegar clip"); pst->setEnabled(hasClip);
        QAction *newc=m.addAction("Crear clip vac\u00EDo");
        m.addSeparator();
        QAction *ins=m.addAction("Insertar silencio");
        QAction *delT=m.addAction("Borrar tiempo");
        QAction *dupT=m.addAction("Duplicar tiempo (tramo del bucle)");
        m.addSeparator();
        QAction *loc=m.addAction("A\u00F1adir localizador");
        QAction *selall=m.addAction("Seleccionar todo");
        QAction *a=m.exec(gp); if(!a) return;
        auto status=[&](const QString&s){ if(QMainWindow*mw=qobject_cast<QMainWindow*>(window())) mw->statusBar()->showMessage(s,3000); };
        double q=qz(beat,false); if(q<0)q=0;
        if(a==pst && hasClip){ Clip d=s_clip; d.startBeat=q; P->tracks[ti].clips.push_back(d); selTrack=ti; selClip=P->tracks[ti].clips.size()-1; }
        else if(a==newc){ Clip d; d.name="Clip"; d.startBeat=q; d.lenBeat=4; d.color=P->tracks[ti].edge;
            if(!P->tracks[ti].clips.isEmpty()) d.peaks=P->tracks[ti].clips[0].peaks;
            P->tracks[ti].clips.push_back(d); selTrack=ti; selClip=P->tracks[ti].clips.size()-1; }
        else if(a==ins){ double bar=P->tsNum>0?P->tsNum:4; insertSilence(q,bar); status("Silencio insertado (1 compás) desde el punto"); }
        else if(a==delT){ if(loopOn && loopB>loopA){ deleteTimeRange(loopA,loopB);
            status(QString("Tiempo borrado: %1 pulsos desde %2").arg(loopB-loopA,0,'f',1).arg(loopA,0,'f',1)); }
            else status("Marca primero un tramo en la regla (arrastra) y vuelve a Borrar tiempo"); }
        else if(a==dupT){ if(loopOn && loopB>loopA){ duplicateTimeRange(loopA,loopB);
            status(QString("Tiempo duplicado: %1 pulsos").arg(loopB-loopA,0,'f',1)); }
            else status("Marca primero un tramo en la regla (arrastra) y vuelve a Duplicar tiempo"); }
        else if(a==loc){ addLocator(q); }
        else if(a==selall){ selectAll(); status("Todo seleccionado"); }
        update();
    }
    void mousePressEvent(QMouseEvent *e) override {
        // clic en la regla: click = mover cabezal, arrastrar = fijar bucle
        if (e->y()<RULER && e->button()==Qt::LeftButton){
            rulerDrag=true; rulerMoved=false; rulerStart=qMax(0.0,xToBeat(e->x())); return;
        }
        if (onBeforeEdit) onBeforeEdit();   // snapshot para deshacer (toda pulsacion editable)
        // --- REDIMENSIONAR el alto de una pista: arrastrar el borde inferior de su cabecera ---
        if (e->x()<HDR && e->button()==Qt::LeftButton){
            for (int i=0;i<P->tracks.size();++i){ if(isHidden(i)) continue;
                int bottom=trackTop(i)+trackHeight(P->tracks[i]);
                if (qAbs(e->y()-bottom)<=4){ rowResize=i; setCursor(Qt::SizeVerCursor); return; }
            }
        }
        // clic derecho en la cabecera -> menu de pista
        if (e->x()<HDR && e->button()==Qt::RightButton){
            for (int i=0;i<P->tracks.size();++i){ if(isHidden(i)) continue;
                if (e->y()>=trackTop(i) && e->y()<trackTop(i)+trackHeight(P->tracks[i])){ trackMenu(i,e->globalPos()); return; } }
        }
        // clic en el chip de parametro de automatizacion -> cambia parametro
        if (e->x()<HDR && e->button()==Qt::LeftButton){
            for (int i=0;i<P->tracks.size();++i){ if(isHidden(i)) continue;
                Track &t=P->tracks[i]; if(!t.autoShown) continue;
                if (QRect(4,autoStripTop(i)+4,HDR-14,18).contains(e->pos())){
                    static const char* ps[]={"Volumen","Panorama","Env\u00EDo A","Env\u00EDo B","Env\u00EDo C","Env\u00EDo D"};
                    int cur=0; for(int k=0;k<6;k++) if(t.autoParam==ps[k]) cur=k;
                    t.autoParam=ps[(cur+1)%6]; update(); return;
                }
            }
        }
        // clic en M/S de cabecera, o en el triangulo de grupo
        if (e->x()<HDR && e->button()==Qt::LeftButton){
            for (int i=0;i<P->tracks.size();++i){
                if (isHidden(i)) continue;
                Track &t=P->tracks[i];
                bool grp=t.isGroup, ret=isReturnT(i);
                // controles del encabezado (coinciden con el pintado)
                if (hdControls(i)) {
                    if (hdMRect(i).contains(e->pos())){ t.mute=!t.mute; if(onTrackMuteSolo)onTrackMuteSolo(i); novaSyncTrackPanels(); update(); return; }
                    if (hdSRect(i).contains(e->pos())){ t.solo=!t.solo; if(onTrackMuteSolo)onTrackMuteSolo(i); novaSyncTrackPanels(); update(); return; }
                    if (hdARect(i).contains(e->pos())){
                        t.autoShown=!t.autoShown;
                        if(t.autoShown && t.autoPts.isEmpty()){ double v=(t.autoParam=="Panorama")?t.pan:t.volume;
                            t.autoPts={QPointF(0,v),QPointF(16,v)}; t.autoCurve={0,0}; }   // plano al valor REAL (no salta)
                        updateGeometry(); update(); return; }
                    if (!ret && hdInRect(i).contains(e->pos())){ novaTrackSetMonitor(i,(t.monitor+1)%3); return; }   // IN/AU/OF (motor + sincronía)
                    if (!ret && hdArmRect(i).contains(e->pos())){ t.armed=!t.armed; novaSyncTrackPanels(); update(); return; }  // armar
                    if (!ret && hdEntRect(i).contains(e->pos())){                                                 // ENTRADA (Audio From)
                        QMenu m;
                        for(const QString&s: novaInputSources()){ QAction*a=m.addAction(s);
                            a->setCheckable(true); a->setChecked(s==t.inputSrc); a->setData(QStringLiteral("src:")+s); }
                        // --- de otra pista / instrumento (de dónde viene el sonido) ---
                        auto srcs=novaInputTrackSources(i);
                        if(!srcs.isEmpty()){ m.addSeparator(); QMenu* sm=m.addMenu(QStringLiteral("De otra pista \u2192"));
                            { QAction*none=sm->addAction(QStringLiteral("(ninguna)")); none->setData(QStringLiteral("from:-1")); }
                            for(const auto& pr: srcs){ QAction*a=sm->addAction(pr.first);
                                a->setData(QStringLiteral("from:")+QString::number(pr.second)); } }
                        // --- RUTEO MULTISALIDA: recibir una SALIDA (bus) de un instrumento de otra pista ---
                        { QMenu* bm=nullptr;
                          for(int i2=0;i2<P->tracks.size();++i2){ if(i2==i) continue;
                              int nb=novaTrackOutBusCount(i2); if(nb<=1) continue;   // solo instrumentos multisalida
                              if(!bm){ m.addSeparator(); bm=m.addMenu(QStringLiteral("Recibir salida de instrumento \u2192")); }
                              QMenu* im=bm->addMenu(P->tracks[i2].name);
                              for(int b=0;b<nb;b++){ QAction*a=im->addAction(QString("%1 \u2014 %2%3").arg(b+1).arg(novaTrackOutBusName(i2,b)).arg(novaBusActivityTag(i2,b)));
                                  a->setCheckable(true); a->setChecked(t.busSrcTrackMi==i2 && t.busSrcIdx==b);
                                  a->setData(QStringLiteral("bus:")+QString::number(i2)+":"+QString::number(b)); } }
                          if(bm){ QAction*none=bm->addAction(QStringLiteral("(quitar ruteo de salida)")); none->setData(QStringLiteral("bus:-1:0")); }
                        }
                        QAction*a=m.exec(e->globalPos());
                        if(a){ QString d=a->data().toString();
                            if(d.startsWith("from:")) novaSetTrackInputFrom(i, d.mid(5).toInt());
                            else if(d.startsWith("bus:")){ QStringList ps=d.mid(4).split(':'); if(ps.size()==2) novaSetTrackBusSource(i, ps[0].toInt(), ps[1].toInt()); }
                            else { t.inputSrc=a->text(); update(); } } return; }
                    if (!ret && hdOutRect(i).contains(e->pos())){                                                 // SALIDA (Audio To)
                        QMenu m; auto tgts=novaRoutingTargets(i);
                        // "Automático" (grupo contenedor si lo hay, si no Master)
                        { QAction*a=m.addAction("Autom\u00E1tico"); a->setCheckable(true); a->setChecked(t.outTarget<0); a->setData(-1); }
                        m.addSeparator();
                        for(const auto& tg: tgts){ QAction*a=m.addAction(tg.first); a->setCheckable(true);
                            a->setChecked(t.outTarget>=0 && tg.second==t.outTarget); a->setData(tg.second); }
                        QAction*a=m.exec(e->globalPos());
                        if(a){ t.outTarget=a->data().toInt(); t.outputDst=a->text();
                            if(onCompChanged) onCompChanged(); update(); } return; }
                    if (hdVolRect(i).contains(e->pos())){ QRect vr=hdVolRect(i);                                  // volumen (arrastre)
                        volDrag=i; t.volume=qBound(0.0,double(e->x()-vr.x())/vr.width()*1.2,1.2);
                        if(onTrackGain) onTrackGain(i,t.volume); update(); return; }
                }
                // ¿clic dentro de esta cabecera? -> seleccionar (y plegar si es grupo + triangulo)
                if (QRect(0, trackTop(i), HDR, trackHeight(t)).contains(e->pos())){
                    selHeader=i; if(onSelect) onSelect(i);
                    if (grp){ int ind=t.indent*14;
                        if (QRect(ind, trackTop(i), 20, 18).contains(e->pos())){ t.collapsed=!t.collapsed; } }
                    // preparar posible ARRASTRE para reordenar la pista (se activa al mover)
                    trackDragFrom=i; trackDragY0=e->y(); trackDragging=false; trackDropIdx=i;
                    updateGeometry(); update(); return;
                }
            }
        }
        int ct,cc;
        if (clipAt(e->pos(),ct,cc)>=0){
            Clip &c=P->tracks[ct].clips[cc];
            if (e->button()==Qt::RightButton){ clipMenu(ct,cc,e->globalPos()); return; }  // menu contextual
            msel.clear();
            selTrack=ct; selClip=cc;
            novaComputeClipPeaks(c);                 // asegura la onda
            novaEditClip()=&c;                       // PRIMERO fija el clip (setClip lo lee para el pcm)
            novaEditorWave(c.peaks, c.name);         // ahora el editor carga el pcm del clip CORRECTO
            novaEditorBind();                        // liga el panel de clip a este clip
            // Ctrl+clic o tijera: partir el clip EXACTAMENTE donde está el ratón
            if ((razor || (e->modifiers()&Qt::ControlModifier)) && e->button()==Qt::LeftButton){
                splitClipAt(ct,cc,xToBeat(e->x())); return; }
            int x1=beatToX(c.startBeat), x2=beatToX(c.startBeat+c.lenBeat);
            int ctop=trackTop(ct)+4;
            if (e->y()<=ctop+9){   // zona superior -> tiradores de fundido
                int hi=x1+int(c.fadeIn*pxPerBeat), ho=x2-int(c.fadeOut*pxPerBeat);
                if (qAbs(e->x()-hi)<8){ fadeInDrag=true; update(); return; }
                if (qAbs(e->x()-ho)<8){ fadeOutDrag=true; update(); return; }
            }
            if (qAbs(e->x()-x2)<7) clipResize=true;                          // borde derecho -> redimensionar
            else if (qAbs(e->x()-x1)<7) clipResizeL=true;                    // borde izquierdo -> recortar inicio
            else { clipDrag=true; clipGrab=xToBeat(e->x())-c.startBeat; }     // cuerpo -> mover
            if(clipResize||clipResizeL){ clipResizeOrigNotes=c.notes; clipResizeOrigStart=c.startBeat; clipResizeOrigLen=c.lenBeat; }  // guarda estado para recorte MIDI
            update(); return;
        }
        // clic derecho en zona vacia del arreglo -> menu de zona
        if (e->button()==Qt::RightButton && e->x()>=HDR){
            for(int i=0;i<P->tracks.size();++i){ if(isHidden(i)||P->tracks[i].hasTakes) continue;
                int top=trackTop(i)+4, bot=trackTop(i)+BASE-4;
                if(e->y()>=top && e->y()<=bot){ emptyMenu(i, xToBeat(e->x()), e->globalPos()); return; } }
        }
        for (int i=0;i<P->tracks.size();++i){
            if (isHidden(i)) continue; if (!P->tracks[i].autoShown) continue;
            int ay=autoStripTop(i);
            if (e->x()>=HDR && e->y()>=ay && e->y()<ay+AUTOH){ handleAuto(i,ay,e); return; }
        }
        int tr; int k=takeLaneAt(e->pos(), tr);
        if (k>=0 && e->button()==Qt::RightButton){           // clic derecho en un carril de toma
            QMenu m; QAction*wa=m.addAction(QString("Warpear toma %1 a la rejilla").arg(k+1));
            QAction*wall=m.addAction("Warpear TODAS las tomas a la rejilla");
            QAction*ba=m.addAction("Volcar comp a una pista de audio");
            QAction*a=m.exec(e->globalPos());
            if(a==wa){ if(onWarpTake) onWarpTake(tr,k); }
            else if(a==wall){ if(onWarpAllTakes) onWarpAllTakes(tr); }
            else if(a==ba){ if(onBounceComp) onBounceComp(tr); }
            return;
        }
        if (k>=0) { dragging=true; dragTrack=tr; dragTake=k;
                    dragA=dragB=xToBeat(e->x()); update(); return; }
        // zona vacia + boton izq -> caja de seleccion (marquesina)
        if (e->button()==Qt::LeftButton && e->x()>=HDR && e->y()>=RULER){
            boxing=true; boxA=boxB=e->pos(); if(!(e->modifiers()&Qt::ControlModifier)) msel.clear();
            selTrack=selClip=-1; update();
        }
    }
    // menu contextual de clip (Ableton: renombrar / color / duplicar / borrar)
    void clipMenu(int ct,int cc,QPoint gp){
        Clip &c=P->tracks[ct].clips[cc];
        QMenu m;
        QAction *cut=m.addAction("Cortar");
        QAction *cpy=m.addAction("Copiar");
        QAction *pst=m.addAction("Pegar"); pst->setEnabled(hasClip);
        QAction *dup=m.addAction("Duplicar");
        QAction *del=m.addAction("Borrar");
        m.addSeparator();
        QAction *ren=m.addAction("Renombrar...");
        // paleta de colores (como Ableton)
        QMenu *colm=m.addMenu("Color del clip");
        static const QRgb pal[]={0xffe24a3b,0xffe08a3a,0xffe8b200,0xff9ac84a,0xff3ab27a,0xff3a9ad0,
                                 0xff5a6ad0,0xff9a5ad0,0xffd05a9a,0xffc89a1e,0xff8a8a8a,0xffd0d0d0};
        QVector<QPair<QAction*,QColor>> sw;
        for(QRgb rg:pal){ QColor qc(rg); QPixmap pm(18,14); pm.fill(qc); QAction*sa=colm->addAction(QIcon(pm),""); sw.append(qMakePair(sa,qc)); }
        colm->addSeparator(); QAction *colmore=colm->addAction("M\u00E1s colores...");
        m.addSeparator();
        QAction *splt=m.addAction("Partir");
        QAction *rev=m.addAction("Invertir");
        QAction *crop=m.addAction("Recortar clip");
        QAction *cons=m.addAction("Consolidar");
        QAction *act=m.addAction(c.active?"Desactivar clip":"Activar clip"); act->setCheckable(true); act->setChecked(!c.active);
        m.addSeparator();
        QAction *warp=m.addAction(c.warp?"Desactivar Warp":"Activar Warp");
        QAction *fd=m.addAction("Crear fundidos 1/1");
        QAction *nofd=m.addAction("Quitar fundidos");
        QAction *loopsel=m.addAction("Bucle a la selecci\u00F3n");
        QAction *a=m.exec(gp);
        if(!a) return;
        auto status=[&](const QString&s){ if(QWidget*w=window()) if(QMainWindow*mw=qobject_cast<QMainWindow*>(w)) mw->statusBar()->showMessage(s,3000); };
        for(auto&pr:sw) if(a==pr.first){ c.color=pr.second; update(); return; }
        if(a==colmore){ QColor nc=QColorDialog::getColor(c.color,this,"Color del clip"); if(nc.isValid()) c.color=nc; update(); return; }
        if(a==ren){ bool ok; QString s=QInputDialog::getText(this,"Renombrar clip","Nombre:",QLineEdit::Normal,c.name,&ok); if(ok) c.name=s; }
        else if(a==cpy){ s_clip=c; hasClip=true; }
        else if(a==cut){ s_clip=c; hasClip=true; P->tracks[ct].clips.remove(cc); selTrack=selClip=-1; }
        else if(a==pst && hasClip){ Clip d=s_clip; d.startBeat=c.startBeat+c.lenBeat; P->tracks[ct].clips.push_back(d); }
        else if(a==dup){ Clip d=c; d.startBeat=c.startBeat+c.lenBeat; P->tracks[ct].clips.push_back(d); }
        else if(a==splt){ Clip left=c, right=c; double half=c.lenBeat/2;
            left.lenBeat=half; right.startBeat=c.startBeat+half; right.lenBeat=c.lenBeat-half; right.fadeIn=0; left.fadeOut=0;
            P->tracks[ct].clips[cc]=left; P->tracks[ct].clips.insert(cc+1,right); }
        else if(a==rev){ Clip&z=P->tracks[ct].clips[cc];
            if(!z.pcm.isEmpty()){ int ch=z.pcmCh>0?z.pcmCh:2; int fr=z.pcm.size()/ch;   // invierte el AUDIO real
                for(int x=0,y=fr-1;x<y;x++,y--) for(int k=0;k<ch;k++) std::swap(z.pcm[x*ch+k],z.pcm[y*ch+k]); }
            std::reverse(z.peaks.begin(),z.peaks.end()); if(onCompChanged)onCompChanged(); status("Audio invertido"); }
        else if(a==crop){ Clip&z=P->tracks[ct].clips[cc];   // recorta el PCM al contenido visible
            if(!z.pcm.isEmpty() && z.srcLen>0){ int ch=z.pcmCh>0?z.pcmCh:2; int fr=z.pcm.size()/ch;
                int i0=qBound(0,(int)(z.srcBeat/z.srcLen*fr),fr), i1=qBound(0,(int)((z.srcBeat+z.lenBeat)/z.srcLen*fr),fr);
                if(i1>i0){ QVector<float> np; np.reserve((i1-i0)*ch);
                    for(int i=i0;i<i1;i++) for(int k=0;k<ch;k++) np.append(z.pcm[(qint64)i*ch+k]);
                    z.pcm=np; int n2=i1-i0, NB=qBound(32,n2/256,2000); QVector<float> pk(NB,0.f);
                    for(int i=0;i<n2;i++){ float v=std::fabs(z.pcm[(qint64)i*ch]); int b=(int)qMin((qint64)NB-1,(qint64)i*NB/n2); if(v>pk[b])pk[b]=v; }
                    float mx=1e-4f; for(float v:pk)mx=qMax(mx,v); for(float&v:pk)v/=mx; z.peaks=pk;
                    z.srcBeat=0; z.srcLen=z.lenBeat; if(onCompChanged)onCompChanged(); status("Clip recortado al contenido visible"); } }
            else status("El clip no tiene audio para recortar"); }
        else if(a==cons){ int ns=0; for(auto&p:msel) if(p.first==ct) ns++;   // consolida la multiseleccion real
            if(ns>=2){ consolidateSelected(); if(onCompChanged)onCompChanged(); status("Clips consolidados"); }
            else status("Para consolidar, selecciona 2+ clips con Ctrl+clic"); }
        else if(a==act){ c.active=!c.active; }
        else if(a==warp){ c.warp=!c.warp; }
        else if(a==fd){ c.fadeIn=c.fadeOut=qMin(1.0,c.lenBeat*0.25); }
        else if(a==nofd){ c.fadeIn=c.fadeOut=0; }
        else if(a==loopsel){ loopA=c.startBeat; loopB=c.startBeat+c.lenBeat; loopOn=true; }
        else if(a==del){ P->tracks[ct].clips.remove(cc); selTrack=selClip=-1; }
        update();
    }
    // doble clic en carril vacio -> crear clip (hereda onda del primer clip de la pista)
    void mouseDoubleClickEvent(QMouseEvent *e) override {
        // doble clic en cabecera -> renombrar pista
        if (e->x()<HDR){
            for (int i=0;i<P->tracks.size();++i){ if(isHidden(i)) continue;
                if (e->y()>=trackTop(i) && e->y()<trackTop(i)+trackHeight(P->tracks[i])){
                    bool ok; QString s=QInputDialog::getText(this,"Renombrar pista","Nombre:",QLineEdit::Normal,P->tracks[i].name,&ok);
                    if(ok) P->tracks[i].name=s; update(); return; } }
            return;
        }
        int ct,cc;
        if (clipAt(e->pos(),ct,cc)>=0){                  // doble clic en clip -> ABRIR EN EL EDITOR
            selTrack=ct; selClip=cc; update();
            if(onOpenEditor) onOpenEditor(ct,cc);
            return;                                      // (renombrar sigue en el men\u00FA de clic derecho)
        }
        for (int i=0;i<P->tracks.size();++i){
            if (isHidden(i)) continue;
            const Track &t=P->tracks[i];
            if (t.hasTakes) continue;                     // las pistas de tomas no crean clips sueltos
            int top=trackTop(i)+4, bot=trackTop(i)+BASE-4;
            if (e->y()<top || e->y()>bot || e->x()<HDR) continue;
            double b=qMax(0.0, qz(xToBeat(e->x()),false));
            Clip nc; nc.name="Clip"; nc.startBeat=b; nc.lenBeat=4;
            nc.color = t.edge.isValid()? t.edge : QColor(0x6a,0x6a,0x6a);
            // clip VACÍO (sin onda ni audio) — se rellenará al grabar/importar
            nc.peaks.clear(); nc.srcLen=0;
            P->tracks[i].clips.push_back(nc);
            selTrack=i; selClip=P->tracks[i].clips.size()-1;
            update(); return;
        }
    }
    void wheelEvent(QWheelEvent *e) override {
        if ((e->modifiers()&Qt::ControlModifier) && (e->modifiers()&Qt::ShiftModifier)){ // zoom vertical
            BASE = qBound(34, BASE + (e->angleDelta().y()>0?6:-6), 140);
            updateGeometry(); update(); e->accept(); return;
        }
        if (e->modifiers()&Qt::ControlModifier){          // zoom horizontal centrado en el ratón
            double b = xToBeat(e->x());                    // beat bajo el cursor (se mantiene fijo)
            double f = e->angleDelta().y()>0 ? 1.15 : 1/1.15;
            pxPerBeat = qBound(4.0, pxPerBeat*f, 200.0);
            setMinimumWidth(HDR+int(beats()*pxPerBeat)); updateGeometry();
            // re-centrar: el beat 'b' debe quedar bajo el mismo punto de la vista
            if(QScrollArea* sa=enclosingScroll()){
                int delta = beatToX(b) - e->x();
                QScrollBar* h=sa->horizontalScrollBar(); h->setValue(h->value()+delta);
            }
            update(); e->accept(); return;
        }
        QWidget::wheelEvent(e);
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        // --- redimensionar alto de pista ---
        if (rowResize>=0 && rowResize<P->tracks.size()){
            int top=trackTop(rowResize); int nh=e->y()-top;
            int extra=0; const Track&rt=P->tracks[rowResize];
            if(rt.hasTakes && rt.takesShown) extra+=rt.takes.size()*TAKEH; if(rt.autoShown) extra+=AUTOH;
            P->tracks[rowResize].rowH=qBound(38, nh-extra, 400);   // alto base 38..400 px
            updateGeometry(); update(); return;
        }
        // --- arrastrar una cabecera para REORDENAR la pista ---
        if (trackDragFrom>=0 && (e->buttons()&Qt::LeftButton)){
            if(!trackDragging && qAbs(e->y()-trackDragY0)>6) trackDragging=true;   // umbral para empezar
            if(trackDragging){ trackDropIdx=dropIndexAtY(e->y()); setCursor(Qt::ClosedHandCursor); update(); return; }
        }
        // cursor de redimensión al pasar por el borde inferior de una cabecera
        if (rowResize<0 && !trackDragging && e->x()<HDR){
            bool onEdge=false;
            for(int i=0;i<P->tracks.size();++i){ if(isHidden(i))continue; int b=trackTop(i)+trackHeight(P->tracks[i]);
                if(qAbs(e->y()-b)<=4){ onEdge=true; break; } }
            setCursor(onEdge?Qt::SizeVerCursor:Qt::ArrowCursor);
        }
        if (volDrag>=0 && volDrag<P->tracks.size()){ QRect vr=hdVolRect(volDrag);   // arrastrar volumen en vivo
            P->tracks[volDrag].volume=qBound(0.0,double(e->x()-vr.x())/vr.width()*1.2,1.2);
            if(onTrackGain) onTrackGain(volDrag,P->tracks[volDrag].volume); update(); return; }
        if (fadeInDrag && selTrack>=0){ Clip&c=P->tracks[selTrack].clips[selClip];
            double f=qBound(0.0, xToBeat(e->x())-c.startBeat, c.lenBeat*0.5); c.fadeIn=f; update(); return; }
        if (fadeOutDrag && selTrack>=0){ Clip&c=P->tracks[selTrack].clips[selClip];
            double f=qBound(0.0, (c.startBeat+c.lenBeat)-xToBeat(e->x()), c.lenBeat*0.5); c.fadeOut=f; update(); return; }
        if (rulerDrag){ double b=qMax(0.0,xToBeat(e->x()));
            if(qAbs(b-rulerStart)>0.1){ rulerMoved=true;
                double a=qMin(rulerStart,b), c=qMax(rulerStart,b);
                loopA=snapBar(a); loopB=snapBar(c);                 // imantado a compases
                if(loopB<=loopA) loopB=loopA+(double)((P&&P->tsNum>0)?P->tsNum:4);  // mínimo 1 compás
                loopOn=true; update(); }
            return; }
        if (boxing){ boxB=e->pos(); selectInBox(); update(); return; }
        bool fine = e->modifiers()&Qt::AltModifier;   // Alt = sin encaje (fino)
        if (clipResize && selTrack>=0){
            Clip &c=P->tracks[selTrack].clips[selClip];
            double len=xToBeat(e->x())-c.startBeat; if(len<0.125)len=0.125; len=qz(len,fine);
            c.lenBeat=len;
            // Ableton: con LOOP activo el clip repite su tramo al alargar; sin loop (clip de
            // audio entero) se estira (time-stretch). Los trozos divididos (srcLen>0) no cambian.
            if(!c.loopOn && c.srcLen<=0 && (!c.pcm.isEmpty()||!c.wavPath.isEmpty())) c.fitStretch=true;
            update(); return;
        }
        if (clipResizeL && selTrack>=0){   // recortar/estirar el borde IZQUIERDO
            Clip &c=P->tracks[selTrack].clips[selClip];
            double end=clipResizeOrigStart+clipResizeOrigLen;          // final fijo (desde el estado original)
            double ns=qz(xToBeat(e->x()),fine); if(ns<0)ns=0; if(ns>end-0.125)ns=end-0.125;
            double d=ns-clipResizeOrigStart;                           // cuánto se mueve el inicio (+ = recorta por la izq)
            bool isMidi = !clipResizeOrigNotes.isEmpty() && c.pcm.isEmpty() && c.wavPath.isEmpty();
            if(isMidi){
                // CLIP MIDI: el borde izquierdo recorta por la izquierda manteniendo las notas en su
                // sitio (se desplazan -d respecto al inicio). Las notas que quedan antes del nuevo
                // inicio se recortan; al estirar hacia la izquierda reaparecen (no destructivo).
                double newLen=end-ns;
                QVector<ClipNote> out;
                for(const ClipNote& on : clipResizeOrigNotes){
                    ClipNote n=on; n.start=on.start - d;              // reposiciona respecto al nuevo inicio
                    double e0=n.start, e1=n.start+n.len;
                    if(e1<=0 || e0>=newLen) continue;                 // fuera del clip: se recorta
                    if(e0<0){ n.len+=n.start; n.start=0; }            // cruza el inicio: recorta el principio
                    if(n.start+n.len>newLen) n.len=newLen-n.start;    // cruza el final: recorta el final
                    if(n.len>0.01) out.push_back(n);
                }
                c.notes=out; c.startBeat=ns; c.lenBeat=newLen;
                if(c.loopOn){ c.loopA=qMax(0.0,c.loopA-d); c.loopB=qMax(c.loopA+0.0625,c.loopB-d); }
                update(); return;
            }
            // CLIP DE AUDIO: mueve el inicio y el offset de la ventana de audio (incremental).
            double dinc=ns-c.startBeat;                // incremento respecto a la posición actual
            if(c.srcLen<=0 && (!c.pcm.isEmpty()||!c.wavPath.isEmpty())){ c.srcLen=c.lenBeat; c.srcBeat=0; }
            if(c.srcLen>0) c.srcBeat += dinc;          // el audio empieza más adentro
            c.startBeat=ns; c.lenBeat=end-ns; update(); return;
        }
        if (clipDrag && selTrack>=0){
            double b=xToBeat(e->x())-clipGrab; if(b<0)b=0;
            if(!(e->modifiers()&Qt::AltModifier)) b=qz(b,fine);   // imán al beat; Alt = movimiento libre
            // cambiar de pista si el cursor esta sobre otra fila principal
            int tgt=trackLaneAtY(e->y());
            if(tgt>=0 && tgt!=selTrack && !P->tracks[tgt].hasTakes && !P->tracks[selTrack].hasTakes){
                Clip moved=P->tracks[selTrack].clips.takeAt(selClip);
                P->tracks[tgt].clips.push_back(moved);
                selTrack=tgt; selClip=P->tracks[tgt].clips.size()-1;
            }
            P->tracks[selTrack].clips[selClip].startBeat=b; update(); return;
        }
        if (apTrack>=0){
            Track &t=P->tracks[apTrack];
            int ay=autoStripTop(apTrack), pad=6;
            double v=qBound(0.0,1.0-double(e->y()-(ay+pad))/(AUTOH-2*pad),1.0);
            double b=qMax(0.0,xToBeat(e->x()));
            double lo2=(apIdx>0)? t.autoPts[apIdx-1].x():0.0;
            double hi2=(apIdx<t.autoPts.size()-1)? t.autoPts[apIdx+1].x():1e9;
            b=qBound(lo2,b,hi2);
            t.autoPts[apIdx]=QPointF(b,v); update(); return;
        }
        if (dragging) { dragB=xToBeat(e->x()); update(); }
    }
    void mouseReleaseEvent(QMouseEvent*) override {
        if (rowResize>=0){ rowResize=-1; setCursor(Qt::ArrowCursor); updateGeometry(); update(); return; }   // fin de redimensionar alto
        if (trackDragFrom>=0){   // fin de arrastrar cabecera para reordenar
            if (trackDragging){
                int from=trackDragFrom, to=trackDropIdx;
                if (to>from) to--;                         // compensa el hueco que deja la pista
                to=qBound(0, to, P->tracks.size()-1);
                if (to!=from){ P->tracks.move(from, to);
                    selHeader=to; if(onSelect) onSelect(to);
                    if(onCompChanged) onCompChanged();      // reconstruye el motor con el nuevo orden
                    novaStatus("Pista reubicada"); }
            }
            trackDragFrom=-1; trackDragging=false; trackDropIdx=-1; setCursor(Qt::ArrowCursor); updateGeometry(); update(); return;
        }
        if (volDrag>=0){ volDrag=-1; novaSyncTrackPanels(); update(); return; }   // sincroniza el fader del mezclador
        if (rulerDrag){ if(!rulerMoved){ playheadBeat=rulerStart; if(onSeek) onSeek(rulerStart); }
            else if(onLoop) onLoop(loopA,loopB,loopOn);   // fija el bucle en el motor
            rulerDrag=false; update(); return; }
        if (boxing){ boxing=false; update(); return; }
        if (fadeInDrag||fadeOutDrag){ fadeInDrag=fadeOutDrag=false; update(); return; }
        if (clipResize){ clipResize=false; autoCrossfades();
            if(onCompChanged) onCompChanged(); return; }   // re-aplana (clip MIDI en bucle repite al alargar)
        if (clipResizeL){ clipResizeL=false; autoCrossfades();
            if(onCompChanged) onCompChanged(); return; }
        if (clipDrag){ clipDrag=false; autoCrossfades();
            if(onCompChanged) onCompChanged(); return; }
        if (apTrack>=0){ apTrack=apIdx=-1; update(); return; }
        if (dragging) {
            double a=qMin(dragA,dragB), b=qMax(dragA,dragB);
            auto q=[](double v){ return qRound(v*4)/4.0; };
            a=q(a); b=q(b);
            if (b>a && dragTrack>=0){
                P->tracks[dragTrack].setComp(a,b,dragTake);  // ANCLADO en [a,b)
                if(onCompChanged) onCompChanged(); }
            dragging=false; dragTrack=dragTake=-1; update();
        }
    }
};
