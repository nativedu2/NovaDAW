// NovaDAW2 (Qt) — modelo de datos del proyecto
// Hito 2: pistas, clips, tomas (comping), grupos, dispositivos.
#pragma once
#include <QtCore>
#include <QColor>
#include <QVector>
#include <functional>

// Estado global para mostrar mensajes en la barra (lo fija MainWindow).
inline std::function<void(QString)>& novaStatusFn(){ static std::function<void(QString)> f; return f; }
inline void novaStatus(const QString&s){ if(novaStatusFn()) novaStatusFn()(s); }
// --- BARRA DE PROGRESO GLOBAL (procesos de carga) ---
// La MainWindow registra la función real (QProgressBar en la barra de estado). El valor pct:
//   -1 = comienzo/indeterminado (barra "latiendo"),  0..100 = porcentaje,  -2 = fin (ocultar).
inline std::function<void(QString,int)>& novaProgFn(){ static std::function<void(QString,int)> f; return f; }
inline void novaProgressBegin(const QString& title){ if(novaProgFn()) novaProgFn()(title,-1); }
inline void novaProgressSet(const QString& msg,int pct){ if(novaProgFn()) novaProgFn()(msg,pct); }
inline void novaProgressEnd(){ if(novaProgFn()) novaProgFn()(QString(),-2); }
// RAII: muestra el progreso durante una operación y lo oculta al salir del ámbito.
struct NovaProgressScope { NovaProgressScope(const QString& t){ novaProgressBegin(t); } ~NovaProgressScope(){ novaProgressEnd(); } };
// hook global de acciones del editor (normalizar, loop, warp, etc.); lo fija MainWindow
inline std::function<void(QString)>& novaEditFn(){ static std::function<void(QString)> f; return f; }
inline void novaEdit(const QString&id){ if(novaEditFn()) novaEditFn()(id); else novaStatus("Selecciona un clip primero"); }
// abre el diálogo de dispositivo de audio (backend/ASIO); lo fija MainWindow
inline std::function<void()>& novaOpenAudioFn(){ static std::function<void()> f; return f; }
// muestra en el editor la onda real del clip seleccionado; lo fija EditorView
inline std::function<void(QVector<float>,QString)>& novaEditorWaveFn(){ static std::function<void(QVector<float>,QString)> f; return f; }
inline void novaEditorWave(const QVector<float>& pk, const QString& nm){ if(novaEditorWaveFn()) novaEditorWaveFn()(pk,nm); }
// --- loop/recorte DEL EDITOR (no del arreglo); los fija el Waveform del editor ---
inline std::function<void()>& novaEditorLoopFn(){ static std::function<void()> f; return f; }   // activar/desactivar loop del tramo
inline std::function<void()>& novaEditorCropFn(){ static std::function<void()> f; return f; }   // recortar el clip al tramo
inline std::function<void()>& novaEditorLoopAllFn(){ static std::function<void()> f; return f; } // tramo = todo el clip
inline std::function<void(int)>& novaEditorFitFn(){ static std::function<void(int)> f; return f; } // detectar tempo y cuadrar a N compases (0=auto)
// --- editor de clip estilo Ableton: clip seleccionado + enlace de controles ---
struct Clip;
inline Clip*& novaEditClip(){ static Clip* c=nullptr; return c; }           // clip en edición (audio)
inline Clip*& novaMidiClip(){ static Clip* c=nullptr; return c; }           // clip en edición (piano roll/MIDI)
inline std::function<void()>& novaEditorBindFn(){ static std::function<void()> f; return f; }  // recarga valores en el panel (lo fija ClipBox)
inline void novaEditorBind(){ if(novaEditorBindFn()) novaEditorBindFn()(); }
inline std::function<void()>& novaClipEditedFn(){ static std::function<void()> f; return f; }   // un control cambió el clip (lo fija MainWindow)
inline void novaClipEdited(){ if(novaClipEditedFn()) novaClipEditedFn()(); }
// Abrir el editor del INSTRUMENTO de una pista (bajo). Lo fija MainWindow.
inline std::function<void(int)>& novaOpenInstrumentFn(){ static std::function<void(int)> f; return f; }
inline void novaOpenInstrument(int track){ if(novaOpenInstrumentFn()) novaOpenInstrumentFn()(track); }
// Repintado VISUAL de las vistas (arreglo/lanzador) SIN reconstruir el motor. Para refresco en vivo
// durante arrastres (p. ej. recortar el loop y ver el clip recortarse a la vez). Lo fija MainWindow.
inline std::function<void()>& novaViewsRepaintFn(){ static std::function<void()> f; return f; }
inline void novaViewsRepaint(){ if(novaViewsRepaintFn()) novaViewsRepaintFn()(); }
// Abrir la pantalla propia de un plugin VST3 (track, device, nombre). Lo fija MainWindow.
inline std::function<void(int,int,QString)>& novaOpenPluginUIFn(){ static std::function<void(int,int,QString)> f; return f; }
inline void novaOpenPluginUI(int track,int dev,const QString& name){ if(novaOpenPluginUIFn()) novaOpenPluginUIFn()(track,dev,name); }

// --- Tema: oscuro (por defecto) o carbon (opcional, un poco mas claro) ---
//     El tema "claro" NO es gris medio: es un gris carbon, apenas mas
//     claro que el oscuro por defecto, con texto claro (se lee en todo).
inline bool& novaLight(){ static bool l=false; return l; }
// Cuantización de lanzamiento global (Lanzador), en beats. 0 = inmediato. (1=1/4, 4=1 compás 4/4)
inline double& novaLaunchQuant(){ static double q=4.0; return q; }
// Beat de canción actual (lo actualiza el timer de MainWindow; lo lee el Lanzador para cuantizar).
inline double& novaSongBeat(){ static double b=0; return b; }
inline bool& novaPlaying(){ static bool p=false; return p; }

// Audio de un clip de sesión en reproducción, para que el motor lo inyecte en bucle en su pista.
struct SessAudio { QVector<float> pcm; int ch=2; double lenBeat=4; };
// Mapa: índice de pista (modelo) -> audio de sesión sonando en esa pista (vacío = nada).
inline QHash<int,SessAudio>& novaSessionCells(){ static QHash<int,SessAudio> m; return m; }
inline QString novaLaunchQuantName(){ double q=novaLaunchQuant();
    if(q<=0) return "Ninguna"; if(qAbs(q-0.25)<1e-6)return "1/16"; if(qAbs(q-0.5)<1e-6)return "1/8";
    if(qAbs(q-1.0)<1e-6)return "1/4"; if(qAbs(q-2.0)<1e-6)return "1/2 comp\u00E1s"; if(qAbs(q-4.0)<1e-6)return "1 comp\u00E1s";
    if(qAbs(q-8.0)<1e-6)return "2 compases"; if(qAbs(q-16.0)<1e-6)return "4 compases"; return QString::number(q)+" beats"; }
inline QColor T_BG()     { return novaLight()?QColor(0x2c,0x2c,0x30):QColor(0x2c,0x2c,0x2b); } // fondo arreglo (gris medio Ableton)
inline QColor T_RULER()  { return novaLight()?QColor(0x29,0x29,0x2d):QColor(0x23,0x23,0x23); }
inline QColor T_HDR()    { return novaLight()?QColor(0x34,0x34,0x39):QColor(0x37,0x37,0x36); } // cabecera pista
inline QColor T_HDR2()   { return novaLight()?QColor(0x2f,0x2f,0x34):QColor(0x31,0x31,0x30); } // cabecera pista hija
inline QColor T_LANE()   { return novaLight()?QColor(0x30,0x30,0x35):QColor(0x30,0x30,0x2f); } // carril toma
inline QColor T_AUTO()   { return novaLight()?QColor(0x2f,0x2f,0x24):QColor(0x2a,0x2a,0x20); } // carril automatizacion
inline QColor T_GRID()   { return novaLight()?QColor(0x3e,0x3e,0x45):QColor(0x42,0x42,0x41); }
inline QColor T_LINE()   { return novaLight()?QColor(0x3a,0x3a,0x40):QColor(0x22,0x22,0x22); }
inline QColor T_TEXT()   { return novaLight()?QColor(0xea,0xea,0xea):QColor(0xe8,0xe8,0xe8); }
inline QColor T_TEXTDIM(){ return novaLight()?QColor(0x9c,0x9c,0xa2):QColor(0x88,0x88,0x88); }
inline QString T_HEX(const QColor&c){ return c.name(); }

// --- Fuentes de ENTRADA y destinos de SALIDA (compartidos arranger/mezclador) ---
inline QStringList novaInputSources(){
    // entradas REALES de hardware (ASIO/WASAPI); sin dispositivos inventados.
    // "Resample (interno)": graba la propia señal procesada de la pista (lo que recibe por routing).
    return { "Sin entrada","Ext. In 1/2","Ext. In 1","Ext. In 2","Resample (interno)" };
}
// (lista fija antigua; sustituida por novaRoutingTargets, que lista destinos REALES)
QVector<QPair<QString,int>> novaRoutingTargets(int selfModelIdx);   // Master/retornos/grupos/otras pistas (definida en main.cpp)
QString novaRouteSourceName(int selfModelIdx);                      // nombres de las pistas que rutean hacia ésta (de dónde viene el sonido)
void novaSetTrackInputFrom(int destModelIdx, int srcModelIdx);     // "Audio From": elegir en la destino de qué pista viene el sonido (<0 = ninguna)
QVector<QPair<QString,int>> novaInputTrackSources(int destModelIdx);// pistas que pueden ser fuente de 'dest' {nombre, modelIdx}
// Ruteo MULTISALIDA (Kontakt/Maschine a varias pistas): definidas en main.cpp
void novaSetTrackBusSource(int destMi, int srcMi, int busIdx);      // la destino recibe el bus 'busIdx' del instrumento de 'srcMi' (srcMi<0 = quitar)
int  novaTrackOutBusCount(int modelIdx);                            // nº de buses de salida del instrumento de esa pista (0 si no hay)
QString novaTrackOutBusName(int modelIdx, int busIdx);             // nombre del bus de salida
float   novaTrackOutBusLevel(int modelIdx, int busIdx);           // nivel 0..1 del bus (para ver cuál suena)
QString novaBusActivityTag(int modelIdx, int busIdx);             // etiqueta "▍ (sonando)" según el nivel
void novaTrackSetMute(int modelIdx, bool on);                      // M/S/armar centralizados (modelo+motor+sincronía de vistas)
void novaTrackSetSolo(int modelIdx, bool on);
void novaTrackSetArm(int modelIdx, bool on);
void novaTrackSetMonitor(int modelIdx, int mode);                 // monitorización In/Auto/Off (motor + vistas)
void novaTrackSetTap(int modelIdx, int tap);                     // punto de toma del ruteo (Post Mixer/Pre FX/Post FX)
void novaSyncTrackPanels();                                        // reconstruye mezclador + refresca arreglo (botones sincronizados)
void novaRepaintArranger();                                        // repinta solo el arreglo (sin reconstruir el mezclador)

// --- Parametro de un dispositivo/plugin ---
struct Param { QString name; QString value; double norm=0.5; };

// Info de un grupo (bus) para el mezclador
struct NovaGroupInfo { int gidx; int modelIdx; QString name; double vol, pan; bool mute; };

// --- Zona de un rack de instrumentos (split de teclado/velocity como Ableton) ---
struct RackZone { QString instrument="NovaSynth"; int loKey=0, hiKey=127, loVel=1, hiVel=127; };
// --- Dispositivo (plugin) en el rack de una pista ---
struct Device { QString name; QString mode="Espectro"; QVector<Param> params; bool bypass=false;
    QString pluginPath;        // ruta del .vst3/.clap si es un plugin externo
    bool    pluginClap=false;  // true=CLAP, false=VST3 (o efecto interno si pluginPath vacio)
    int     sidechainSrc=-1;   // fuente de sidechain (índice de pista modelo), -1 = ninguna
    QByteArray state;          // estado interno del plugin (instrumento cargado en Kontakt/Maschine/KK) para guardar/restaurar
    int     chain=0;           // cadena del RACK (0..3): plugins de la misma cadena en serie, cadenas distintas en paralelo
    QVector<RackZone> zones;   // zonas (solo en un rack de instrumentos)
};
// nombres de pista en caché (para los selectores de sidechain de los dispositivos)
inline QStringList& novaTrackNamesCache(){ static QStringList s; return s; }

// --- Macro (mando asignable, como el rack de Ableton): controla un parámetro de un dispositivo ---
struct Macro { QString name="Macro"; double value=0.5; int devIdx=-1; int paramIdx=-1; };

// --- Una toma grabada (para comping) ---
struct Take {
    QString name;               // "Audio 1 toma 13"
    QColor  color;
    QVector<float> peaks;       // envolvente de picos (para dibujar la onda)
    bool    warp=false;
    QVector<float> pcm;         // AUDIO REAL de la toma (intercalado); vacio = sin audio
    int     pcmCh=2;            // canales del pcm
    double  startBeat=0;        // posicion de la toma en el tiempo de cancion
    double  lenBeat=0;          // longitud de la toma en beats (0 = usa peaks/length)
    QString wavFile;            // nombre del WAV anexo donde se guarda el PCM (persistencia del proyecto)
};

// --- Region de comping: en TIEMPO de cancion (beats), anclada en su sitio ---
//     Esta es la clave del fix: la region guarda startBeat/endBeat reales,
//     NUNCA se normaliza a 0, asi el tramo se queda donde lo arrastras.
struct CompRegion {
    double startBeat;
    double endBeat;
    int    takeIndex;           // que toma suena en este tramo
};

// --- Clip de audio/MIDI colocado en el arreglo ---
// Nota MIDI de un clip de instrumento (para que el piano roll SE REPRODUZCA).
struct ClipNote { int pitch=60; double start=0, len=1; int vel=100; float bend=0; };   // bend = note expression MPE (semitonos)

struct Clip {
    QString name;
    double  startBeat=0, lenBeat=16;
    QColor  color;
    bool    warp=false;
    QVector<float> peaks;
    double  fadeIn=0, fadeOut=0;   // fundidos en beats (como Ableton)
    bool    active=true;           // clip activo/desactivado (mute)
    QVector<float> pcm;            // audio REAL intercalado (p.ej. grabado); vacio = sintetizado
    int     pcmCh=2;               // canales del pcm
    QString wavPath;               // ruta del WAV de origen (proyectos antiguos); se carga al reproducir
    double  warpBpm=0;             // tempo base del warp (si warp): se estira a P.bpm con Rubber Band
    // --- ventana de contenido (para dividir y recortar sin repetir el audio) ---
    // srcLen = longitud total del audio de origen en beats; srcBeat = offset
    // (en beats) dentro de ese audio donde empieza este clip. srcLen==0 => clip
    // sin ventana (sintetizado o audio completo): se reproduce entero.
    double  srcBeat=0, srcLen=0;
    // --- parámetros de clip estilo Ableton (editor) ---
    double  gainDb=0;              // ganancia del clip (dB)
    double  pan=0.5;              // panorama del clip (0=izq, 0.5=centro, 1=der)
    int     transpose=0;          // transposición (-48..48 semitonos)
    int     detune=0;             // afinado fino (-50..50 cents)
    bool    loopOn=false;         // reproducir en bucle la región del clip
    double  loopA=-1, loopB=-1;   // región de loop/recorte local al clip (0..1); -1 = todo el clip
    double  loopUnitBeats=0;      // beats de UNA repetición del loop (para rellenar al estirar el clip)
    bool    fitStretch=false;     // al estirar SIN loop, estira el audio (warp) para encajar en lenBeat
    QString warpMode="Complex";   // modo de warp (Beats/Tones/Texture/Re-Pitch/Complex/Complex Pro)
    double  segBpm=0;             // tempo original del segmento (0 = auto)
    QVector<double> warpMarks;    // marcadores de warp (posición 0..1 en la onda)
    QVector<double> onsets;       // transitorios del editor (posición 0..1); se guardan en el proyecto
    QVector<ClipNote> notes;      // notas MIDI (clip de instrumento); vacío = clip de audio
};

enum class TrackKind { Audio, Instrument, Group, Return, Master };

struct Track {
    QString   name;
    TrackKind kind=TrackKind::Audio;
    QString   sound;            // instrumento asignado (preset del sintetizador/sampler); vacío = ninguno
    // --- parámetros del instrumento (editor del bajo): dan forma al sonido ---
    double    iTono=0.62, iAtaque=0.0, iLiberacion=0.28, iPegada=0.5, iDrive=0.12, iNivel=0.85;
    QColor    edge;             // color del borde/identidad
    double    volume=1.0, pan=0.5;   // unidad = 0 dB (como Ableton)
    int       rowH=0;           // alto personalizado de la pista en el arreglo (0 = por defecto)
    float     meter=0;          // nivel de salida en vivo (VU de la cabecera), 0..1
    bool      mute=false, solo=false, armed=false;
    // --- E/S de pista (como la cabecera de Ableton) ---
    QString   inputSrc="Ext. In 1/2";     // ENTRADA (Audio From)
    QString   outputDst="Master";        // SALIDA (Audio To) — texto mostrado
    int       outTarget=-1;              // destino: -1=auto(grupo/master), 0=Master, 1=Retorno A, 2=Retorno B, 10+g=Grupo g
    int       monitor=1;                  // 0=In  1=Auto  2=Off
    // --- RUTEO MULTISALIDA: esta pista recibe una salida (bus) de un instrumento de otra pista ---
    int       busSrcTrackMi=-1;           // índice de modelo de la pista del instrumento fuente (-1 = ninguno)
    int       busSrcIdx=0;                // qué bus de salida del plugin se trae (0 = principal)
    int       tapPoint=0;                 // punto de toma del ruteo: 0=Post Mixer, 1=Pre FX, 2=Post FX
    bool      rackOn=false;               // RACK: procesar los plugins de la pista en cadenas PARALELAS
    double    sendA=0.0, sendB=0.0, sendC=0.0, sendD=0.0;   // ENVIOS A / B / C / D (0..1)
    bool      sendPre=false;               // envíos pre-fader (true) o post-fader (false)
    // grupo
    bool      isGroup=false; int childCount=0; bool collapsed=false; int indent=0;
    // contenido
    QVector<Clip>   clips;
    QVector<Device> devices;
    QVector<Macro>  macros;     // 8 macros asignables (rack de la pista)
    // comping
    bool              hasTakes=false;
    QVector<Take>     takes;
    QVector<CompRegion> comp;   // ordenadas, sin solapar
    bool              takesShown=true;  // mostrar carriles de tomas debajo
    // automatizacion (envolvente): puntos (x=beat, y=valor 0..1)
    bool              autoShown=false;
    QString           autoParam="Volumen";
    QVector<QPointF>  autoPts;
    QVector<int>      autoCurve;   // por punto: 0=recta hacia el siguiente, 1=curva Bezier
    // congelar/aplanar: al congelar se renderiza la pista a una toma y se guarda copia de
    // clips/devices para poder descongelar; al aplanar es permanente (no se guarda copia).
    bool              frozen=false;
    QVector<Clip>     frozenClips;
    QVector<Device>   frozenDevices;
    double            frozenVol=0.78, frozenPan=0.5;   // fader/pan originales (el render los integra; al congelar se dejan en unidad)

    // --- Comping estilo Ableton: fijar una toma en un tramo ANCLADO ---
    // Inserta/recorta regiones para que [a,b) suene la toma `tk`, dejando
    // intactas las demas. El tramo queda en [a,b) reales (no salta a 0).
    void setComp(double a, double b, int tk) {
        if (a < 0) a = 0;                 // nunca antes del origen (evita comp en beats negativos)
        if (b <= a || tk < 0) return;
        QVector<CompRegion> out;
        for (const CompRegion &r : comp) {
            if (r.endBeat <= a || r.startBeat >= b) { out.push_back(r); continue; }
            // parte izquierda que sobrevive
            if (r.startBeat < a) out.push_back({r.startBeat, a, r.takeIndex});
            // parte derecha que sobrevive
            if (r.endBeat > b)   out.push_back({b, r.endBeat, r.takeIndex});
            // el centro [a,b) lo ocupara la nueva toma
        }
        out.push_back({a, b, tk});                       // ANCLADA en [a,b)
        std::sort(out.begin(), out.end(),
                  [](const CompRegion&x, const CompRegion&y){ return x.startBeat < y.startBeat; });
        // fusionar contiguas de la misma toma
        comp.clear();
        for (const CompRegion &r : out) {
            if (!comp.isEmpty() && comp.last().takeIndex == r.takeIndex
                && qAbs(comp.last().endBeat - r.startBeat) < 1e-6)
                comp.last().endBeat = r.endBeat;
            else comp.push_back(r);
        }
    }
    // Que toma suena en un beat dado (-1 si ninguna)
    int takeAt(double beat) const {
        for (const CompRegion &r : comp)
            if (beat >= r.startBeat && beat < r.endBeat) return r.takeIndex;
        return -1;
    }
};

struct Locator { double beat=0; QString name; };   // marcador en la línea de tiempo (como Ableton)
struct Project {
    QString name = "Proyecto sin t\u00EDtulo";
    double  bpm = 147.9;
    int     tsNum = 4, tsDen = 4;
    QVector<Track> tracks;
    QVector<Locator> locators;   // localizadores
    QVector<QPointF> tempoMap;    // automatización de tempo: x=beat, y=BPM (vacío = tempo fijo)
    double  swing = 0.0;          // groove/swing global (0..0.66); se reaplica al reconstruir el motor
};

// BPM en un beat dado según el mapa de tempo (interpolación lineal). base = tempo fijo si el mapa está vacío.
inline double novaTempoAt(const QVector<QPointF>& tm, double beat, double base){
    if(tm.isEmpty()) return base;
    if(beat<=tm.first().x()) return tm.first().y();
    if(beat>=tm.last().x())  return tm.last().y();
    for(int i=0;i+1<tm.size();++i){
        if(beat>=tm[i].x() && beat<=tm[i+1].x()){
            double t=(beat-tm[i].x())/qMax(1e-9,(tm[i+1].x()-tm[i].x()));
            return tm[i].y()+t*(tm[i+1].y()-tm[i].y());
        }
    }
    return base;
}
