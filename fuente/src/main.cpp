// NovaDAW3 (Qt) — reconstruccion (continua de NovaDAW2 v0.67 "final, motor C")
// Hito 1: esqueleto de ventana (fiel a la captura 1)
// Hito 2: arreglo con comping anclado estilo Ableton (ver arranger.h / model.h)
// GUI en Qt5 Widgets. Nucleo de audio en C (motor C) en hitos posteriores.
#include <QtWidgets>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <algorithm>
#include "model.h"
#include "arranger.h"
#include "views.h"
#include "nova_plugin_ui.h"
#include "proj_io.h"
#include "nova_core.h"
#include "nova_fx.h"
#include "nova_audio.h"
#include "nova_clap.h"
#include "nova_vst3.h"
#include "nova_warp.h"
#include "nova_asio.h"
#include "nova_midi.h"

// ---- selección de backend de audio (0=MME/waveOut, 1=ASIO) ----
static int g_backend = 0;      // backend activo
static int g_asioDrv = 0;      // índice de driver ASIO elegido
static int g_recBackend = 0;   // backend con el que se armó la grabación en curso
static int g_asioRealSR = 48000; // SR real que reporta el driver ASIO (puede != 48000)
static int  g_recCompMs = 0;     // compensación de latencia al grabar (ms): adelanta lo grabado
static bool g_recCompUser = false; // true si el usuario la fijó a mano (no sobrescribir con el auto)
static float* novaResample(const float* in, int frames, int ch, int srcRate, int dstRate, int* outFrames); // def. más abajo
static int novaOutStart(NovaEngine* e, int sr){
    if(g_backend==1){ int lat=0,rsr=0;
        if(nova_asio_start(e,g_asioDrv,sr,&lat,&rsr)){
            if(rsr>0) g_asioRealSR = rsr;
            // compensación de grabación por defecto = latencia round-trip ASIO (si el usuario no la fijó)
            if(!g_recCompUser){ int lf=nova_asio_total_latency_frames(); int rs=rsr>0?rsr:48000;
                g_recCompMs = (int)((double)lf*1000.0/rs + 0.5); }
            novaStatus(QString("ASIO activo: %1 \u00B7 b\u00FAfer %2 \u00B7 %3 Hz \u00B7 compensaci\u00F3n grab. %4 ms")
                .arg(nova_asio_active_name()).arg(nova_asio_buffer_frames()).arg(rsr).arg(g_recCompMs));
            return 1; }
        novaStatus(QString("ASIO no disponible (%1); usando MME").arg(nova_asio_last_error())); g_backend=0; }
    return nova_audio_start(e,sr);
}
static void novaOutStop(void){ if(nova_asio_is_running()) nova_asio_stop(); nova_audio_stop(); }
static int novaRecStart(int sr){
    if(g_backend==1 && nova_asio_is_running()){ if(nova_asio_rec_start()){ g_recBackend=1; return 1; } }
    g_recBackend=0; return nova_input_start(sr);
}
static int novaRecStop(float** p,int* f,int* c){
    if(g_recBackend==1) return nova_asio_rec_stop(p,f,c);
    return nova_input_stop(p,f,c);
}
static QString novaBackendLabel(void){
    if(g_backend==1 && nova_asio_is_running()) return QString("ASIO \u00B7 ")+nova_asio_active_name();
    return QString::fromUtf8(nova_audio_backend());
}

static const char *NOVADAW_VERSION = "5.65";  // NovaDAW3, continua de la perdida v0.67
NovaEngine *g_engine = nullptr;               // motor de audio en C (global, lo usa views.h)
bool g_streamingOn = false;                   // streaming de clips desde disco: OFF por defecto
                                              // (el streaming daba reproducción MUDA; RAM suena bien).
                                              // Se puede reactivar en Opciones para proyectos muy grandes.

namespace Col {
    const QColor bg(0x19,0x19,0x19), text(0xc8,0xc8,0xc8), textHi(0xe8,0xe8,0xe8),
                 textDim(0x8a,0x8a,0x8a), yellow(0xe8,0xb2,0x00), red(0xe2,0x4a,0x3b);
}

static QString appStyle() {
    if (novaLight()) {
        // --- TEMA CARBON (opcional): gris oscuro, apenas mas claro que el
        //     oscuro por defecto, con texto claro. Todo el cromo (transporte,
        //     navegador, pestanas, casillas) va por nombre de objeto para que
        //     conmute entero y no quede ninguna zona en negro. ---
        return R"(
        QMainWindow, QWidget { background:#2c2c30; color:#dcdce0;
            font-family:'Segoe UI','DejaVu Sans',sans-serif; font-size:12px; }
        QMenuBar { background:#303035; color:#dcdce0; } QMenuBar::item:selected { background:#44444a; }
        QMenu { background:#34343a; color:#dcdce0; border:1px solid #4a4a52; }
        QMenu::item:selected { background:#45454d; }
        QLineEdit { background:#26262a; border:1px solid #45454d; border-radius:3px; padding:3px; color:#e4e4e8; }
        QComboBox { background:#303036; border:1px solid #45454d; border-radius:3px; padding:2px 6px; color:#dcdce0; }
        QComboBox::drop-down { border:0; }
        QComboBox QAbstractItemView { background:#34343a; color:#dcdce0; selection-background-color:#45454d; }
        QScrollBar:vertical { background:#2a2a2e; width:10px; }
        QScrollBar::handle:vertical { background:#4c4c54; border-radius:5px; min-height:24px; }
        QScrollBar:horizontal { background:#2a2a2e; height:10px; }
        QScrollBar::handle:horizontal { background:#4c4c54; border-radius:5px; min-width:24px; }
        QStatusBar { background:#303035; color:#a0a0a6; }
        QToolTip { background:#34343a; color:#eaeaea; border:1px solid #4a4a52; }
        QFrame#chStrip { background:#303036; border-right:1px solid #45454d; }
        QFrame#edTool  { background:#2e2e33; border-bottom:1px solid #45454d; }
        QFrame#devBox  { background:#323238; border:1px solid #45454d; border-radius:3px; }
        QFrame#xport   { background:#303036; border-bottom:1px solid #1d1d20; }
        QFrame#brow    { background:#2b2b30; border-right:1px solid #1d1d20; }
        QWidget#browCat{ background:#27272b; }
        QWidget#stile  { background:#26262b; border:1px solid #3c3c44; border-radius:4px; }
        QPushButton#tbtn{ background:#3a3a40; border:1px solid #4a4a52; border-radius:3px; padding:4px 9px; color:#dcdce0; }
        QPushButton#tbtn:hover{ background:#44444b; }
        QPushButton#tbtn:checked{ background:#e8b200; color:#1a1a1a; font-weight:bold; }
        QPushButton#tbtnRec{ background:#3a3a40; border:1px solid #4a4a52; border-radius:3px; padding:4px 9px; color:#e24a3b; }
        QPushButton#tbtnRec:hover{ background:#44444b; }
        QPushButton#tbtnRec:checked{ background:#e24a3b; color:#fff; font-weight:bold; }
        QTabWidget#botTabs::pane{ border-top:1px solid #1d1d20; background:#2c2c31; }
        QTabWidget#botTabs QTabBar::tab{ background:#303036; color:#b8b8be; padding:5px 14px; border:0; }
        QTabWidget#botTabs QTabBar::tab:selected{ background:#2c2c31; color:#e8b200; }
        )";
    }
    // --- TEMA OSCURO (por defecto) ---
    return R"(
    QMainWindow, QWidget { background:#191919; color:#c8c8c8;
        font-family:'Segoe UI','DejaVu Sans',sans-serif; font-size:12px; }
    QMenuBar { background:#1c1c1c; color:#c8c8c8; } QMenuBar::item:selected { background:#333; }
    QMenu { background:#242424; color:#c8c8c8; border:1px solid #333; }
    QMenu::item:selected { background:#3a3a3a; }
    QLineEdit { background:#111; border:1px solid #333; border-radius:3px; padding:3px; color:#d8d8d8; }
    QComboBox { background:#222; border:1px solid #333; border-radius:3px; padding:2px 6px; color:#c8c8c8; }
    QComboBox::drop-down { border:0; }
    QComboBox QAbstractItemView { background:#242424; color:#c8c8c8; selection-background-color:#3a3a3a; }
    QScrollBar:vertical { background:#1a1a1a; width:10px; }
    QScrollBar::handle:vertical { background:#3a3a3a; border-radius:5px; min-height:24px; }
    QScrollBar:horizontal { background:#1a1a1a; height:10px; }
    QScrollBar::handle:horizontal { background:#3a3a3a; border-radius:5px; min-width:24px; }
    QStatusBar { background:#1c1c1c; color:#8a8a8a; }
    QToolTip { background:#242424; color:#e8e8e8; border:1px solid #444; }
    QFrame#chStrip { background:#1e1e1e; border-right:1px solid #111; }
    QFrame#edTool  { background:#1b1b1b; border-bottom:1px solid #000; }
    QFrame#devBox  { background:#202020; border:1px solid #333; border-radius:3px; }
    QFrame#xport   { background:#333333; border-bottom:1px solid #000; }
    QFrame#brow    { background:#1b1b1b; border-right:1px solid #000; }
    QWidget#browCat{ background:#171717; }
    QWidget#stile  { background:#262626; border:1px solid #3a3a3a; border-radius:3px; }
    QPushButton#tbtn{ background:#454545; border:1px solid #565656; border-radius:3px; padding:4px 9px; color:#d4d4d4; }
    QPushButton#tbtn:hover{ background:#505050; }
    QPushButton#tbtn:checked{ background:#6a6a6a; color:#ffffff; font-weight:bold; border:1px solid #7a7a7a; }
    QPushButton#tbtnRec{ background:#454545; border:1px solid #565656; border-radius:3px; padding:4px 9px; color:#e24a3b; }
    QPushButton#tbtnRec:hover{ background:#505050; }
    QPushButton#tbtnRec:checked{ background:#e24a3b; color:#fff; font-weight:bold; }
    QTabWidget#botTabs::pane{ border-top:1px solid #000; background:#1a1a1a; }
    QTabWidget#botTabs QTabBar::tab{ background:#2a2a2a; color:#b8b8be; padding:5px 14px; border:0; }
    QTabWidget#botTabs QTabBar::tab:selected{ background:#1a1a1a; color:#ffffff; }
    )";
}

class TButton : public QPushButton {
public:
    TButton(const QString &t, QWidget *p=nullptr) : QPushButton(t,p) {
        setFlat(true); setCursor(Qt::PointingHandCursor);
        setObjectName("tbtn");   // estilo tematico en appStyle() (conmuta con el tema)
    }
};

// Casilla de estadistica; admite doble clic (para editar TEMPO/COMPAS como en Ableton)
struct StatTile : public QWidget {
    std::function<void()> onDouble;
    using QWidget::QWidget;
    void mouseDoubleClickEvent(QMouseEvent*) override { if(onDouble) onDouble(); }
};
static QWidget* field(const QString &cap, const QString &val, QColor c=Col::textHi, QLabel **out=nullptr, StatTile **tileOut=nullptr) {
    StatTile *w = new StatTile; QVBoxLayout *v = new QVBoxLayout(w);
    v->setContentsMargins(8,2,8,2); v->setSpacing(0);
    QLabel *l = new QLabel(cap); l->setStyleSheet("color:#777;font-size:8px;letter-spacing:1px;");
    QLabel *vv = new QLabel(val); vv->setStyleSheet(QString("color:%1;font-size:15px;font-weight:bold;").arg(c.name()));
    v->addWidget(l); v->addWidget(vv);
    w->setObjectName("stile");   // casilla tematica (TEMPO/COMPAS/POSICION/TIEMPO)
    if(out)*out=vv;
    if(tileOut)*tileOut=w;
    return w;
}

extern Arranger* g_arranger;   // definido mas abajo; el transporte lo usa para AUT
class Transport : public QFrame {
    QLabel *posLbl=nullptr, *timeLbl=nullptr, *bpmLbl=nullptr, *compasLbl=nullptr;
    QProgressBar *meter=nullptr;
    double bpm=120; int tsNum=4, tsDen=4;
public:
    QButtonGroup *viewGroup=nullptr;
    std::function<void()> onBeforePlay;   // reconstruir el motor desde el arreglo antes de sonar
    std::function<void(double)> onBpm;    // al cambiar el tempo (actualizar proyecto + warp)
    std::function<void(bool)> onLive;     // al activar "EN VIVO" (aplicar el instrumento de la pista)
    std::function<void()> onRecord;       // alternar grabacion por la entrada
    bool recording=false;
    void setLevel(float l){ if(meter) meter->setValue(int(l*100)); }
    void setBpm(double b){ bpm=b; if(bpmLbl) bpmLbl->setText(QString::number(b,'f',1)); if(g_engine) nova_set_bpm(g_engine,b); if(onBpm) onBpm(b); }
    void displayBpm(double b){ if(bpmLbl) bpmLbl->setText(QString::number(b,'f',1)); }   // solo refresca la etiqueta (automatizacion de tempo)
    bool playing=false;
    void startPlay(){ if(onBeforePlay) onBeforePlay(); if(g_engine) nova_play(g_engine); playing=true; }
    void togglePlay(){ if(playing){ if(g_engine) nova_stop(g_engine); playing=false; } else startPlay(); }
    void updatePlayhead(double beat,int tsNum){
        if(posLbl){ int bar=(int)(beat/tsNum)+1, bt=((int)floor(beat))%tsNum+1, tk=(int)((beat-floor(beat))*100);
            posLbl->setText(QString("%1 . %2 . %3").arg(bar).arg(bt).arg(tk,2,10,QChar('0'))); }
        if(timeLbl){ double sec=beat*60.0/bpm; int mm=(int)sec/60, ss=(int)sec%60, cc=(int)((sec-(int)sec)*100);
            timeLbl->setText(QString("%1:%2:%3").arg(mm).arg(ss,2,10,QChar('0')).arg(cc,2,10,QChar('0'))); }
    }
    Transport(const Project &P, QWidget *p=nullptr) : QFrame(p) {
        setFixedHeight(54); setObjectName("xport");
        QHBoxLayout *h = new QHBoxLayout(this); h->setContentsMargins(10,4,10,4); h->setSpacing(6);
        QLabel *dot = new QLabel(QChar(0x25CF)); dot->setStyleSheet("color:#e24a3b;font-size:13px;");
        QLabel *logo = new QLabel("NovaDAW"); logo->setStyleSheet("color:#eaeaea;font-weight:bold;font-size:14px;");
        h->addWidget(dot); h->addWidget(logo); h->addSpacing(10);
        TButton *play=new TButton(QChar(0x25B6)); TButton *stop=new TButton(QChar(0x25A0));
        play->setToolTip("Reproducir (Espacio)"); stop->setToolTip("Parar (Espacio)");
        { extern QPushButton* g_playBtn; g_playBtn=play; }
        h->addWidget(play); h->addWidget(stop);
        QObject::connect(play,&QPushButton::clicked,[this](){ startPlay(); });
        QObject::connect(stop,&QPushButton::clicked,[this](){ if(g_engine){ nova_stop(g_engine); nova_set_pos_beat(g_engine,0); } playing=false; });
        TButton *rec = new TButton(QChar(0x25CF)); rec->setToolTip("Grabar en la pista seleccionada"); rec->setObjectName("tbtnRec");
        rec->setCheckable(true);
        QObject::connect(rec,&QPushButton::clicked,[this,rec]{ if(onRecord) onRecord(); rec->setChecked(recording); });
        TButton *aut=new TButton("AUT"); aut->setCheckable(true); aut->setToolTip("Mostrar automatizaci\u00F3n de todas las pistas");
        QObject::connect(aut,&QPushButton::toggled,[](bool on){ if(g_arranger) g_arranger->showAllAutomation(on); });
        h->addWidget(rec); h->addWidget(aut);
        TButton *met=new TButton(QChar(0x25C6)); met->setCheckable(true); met->setToolTip("Metr\u00F3nomo"); h->addWidget(met);
        QObject::connect(met,&QPushButton::clicked,[](bool on){ if(g_engine) nova_set_metro(g_engine,on); });
        TButton *loop=new TButton(QChar(0x21BB)); loop->setCheckable(true); loop->setChecked(false); loop->setToolTip("Bucle (Ctrl+L)"); h->addWidget(loop);
        QObject::connect(loop,&QPushButton::clicked,[](bool on){
            if(g_arranger) g_arranger->setLoopEnabled(on);
            else if(g_engine) nova_set_loop(g_engine,0,8,on?1:0); });
        // extras de transporte (como Ableton): Tap, Dibujar, Seguir
        TButton *tap=new TButton("TAP"); tap->setToolTip("Marcar el tempo (pulsa al ritmo)"); h->addWidget(tap);
        // tap tempo: mide el intervalo entre pulsaciones y fija el BPM
        auto taps=std::make_shared<QVector<qint64>>(); auto et=std::make_shared<QElapsedTimer>(); et->start();
        QObject::connect(tap,&QPushButton::clicked,[this,taps,et]{
            qint64 t=et->elapsed(); if(!taps->isEmpty() && t-taps->last()>2500) taps->clear();
            taps->append(t); while(taps->size()>4) taps->removeFirst();
            if(taps->size()>=2){ double sum=0; for(int i=1;i<taps->size();++i) sum+=(*taps)[i]-(*taps)[i-1];
                double avg=sum/(taps->size()-1); if(avg>0){ double b=qBound(20.0,60000.0/avg,300.0); setBpm(b); } }
        });
        // feedback de estado para los modos (nada queda mudo)
        auto say=[this](const QString&s){ if(QMainWindow*mw=qobject_cast<QMainWindow*>(window())) mw->statusBar()->showMessage(s,2500); };
        TButton *draw=new TButton(QChar(0x270E)); draw->setCheckable(true); draw->setToolTip("Modo dibujar (B)"); h->addWidget(draw);
        QObject::connect(draw,&QPushButton::toggled,[say](bool on){ say(on?"Modo dibujar activado (clic y arrastra en clips/automatizaci\u00F3n)":"Modo dibujar desactivado"); });
        TButton *follow=new TButton(QChar(0x21E5)); follow->setCheckable(true); follow->setToolTip("Seguir la reproducci\u00F3n"); h->addWidget(follow);
        QObject::connect(follow,&QPushButton::toggled,[say](bool on){ if(g_arranger) g_arranger->setFollow(on);
            say(on?"Seguir reproducci\u00F3n: ON (el arreglo sigue el cabezal)":"Seguir reproducci\u00F3n: OFF"); });
        // --- EN VIVO: tocar el instrumento seleccionado con un teclado/controlador MIDI ---
        TButton *live=new TButton(QString::fromUtf8("\xF0\x9F\x8E\xB9"));   // 🎹
        live->setCheckable(true); live->setToolTip("Tocar en vivo con teclado MIDI (toca el instrumento de la pista seleccionada)");
        h->addWidget(live);
        QObject::connect(live,&QPushButton::toggled,[this,say](bool on){
            if(on){
                bool hay = nova_midi_is_open() || nova_midi_open();
                nova_live_enable(1); if(onLive) onLive(true);
                say(hay? QString::fromUtf8("EN VIVO: ON — teclado: %1").arg(nova_midi_device_name())
                       : "EN VIVO: ON — conecta un teclado MIDI y vuelve a activarlo");
            } else { nova_live_enable(0); say("EN VIVO: OFF"); }
        });
        h->addSpacing(6);
        StatTile *tTempo=nullptr, *tComp=nullptr;
        h->addWidget(field("TEMPO", QString::number(P.bpm,'f',1), Col::textHi, &bpmLbl, &tTempo));
        h->addWidget(field("COMPAS", QString("%1/%2").arg(P.tsNum).arg(P.tsDen), Col::textHi, &compasLbl, &tComp));
        h->addWidget(field("POSICION","1 . 1 . 00",Col::textHi,&posLbl));
        h->addWidget(field("TIEMPO","0:00:00",Col::textHi,&timeLbl));
        bpm=P.bpm; tsNum=P.tsNum; tsDen=P.tsDen;
        // Doble clic en TEMPO -> editar BPM (como en Ableton)
        if(tTempo){ tTempo->setCursor(Qt::PointingHandCursor); tTempo->setToolTip("Doble clic para escribir el tempo");
            tTempo->onDouble=[this](){ bool ok; double b=QInputDialog::getDouble(this,"Tempo",
            "Pulsos por minuto (BPM):", bpm, 20.0, 999.0, 2, &ok); if(ok) setBpm(b); }; }
        // Doble clic en COMPAS -> editar numerador/denominador
        if(tComp){ tComp->setCursor(Qt::PointingHandCursor); tComp->setToolTip("Doble clic para cambiar el comp\u00E1s");
        tComp->onDouble=[this](){ bool ok;
            int n=QInputDialog::getInt(this,"Comp\u00E1s","Numerador (pulsos por comp\u00E1s):",tsNum,1,32,1,&ok);
            if(!ok) return;
            QStringList dens; dens<<"1"<<"2"<<"4"<<"8"<<"16"; int di=dens.indexOf(QString::number(tsDen)); if(di<0)di=2;
            QString d=QInputDialog::getItem(this,"Comp\u00E1s","Denominador (figura):",dens,di,false,&ok);
            if(!ok) return;
            tsNum=n; tsDen=d.toInt();
            if(compasLbl) compasLbl->setText(QString("%1/%2").arg(tsNum).arg(tsDen));
            if(g_engine) nova_set_ts_num(g_engine,tsNum); }; }
        h->addSpacing(8);
        viewGroup = new QButtonGroup(this); const char* views[]={"Lanzador","Panel","Grabador"};
        const char* vtip[]={"Vista de sesi\u00F3n (1)","Vista de arreglo (2)","Vista de grabaci\u00F3n (3)"};
        for (int i=0;i<3;i++){ TButton *b=new TButton(views[i]); b->setCheckable(true); if(i==1)b->setChecked(true);
            b->setToolTip(vtip[i]); viewGroup->addButton(b,i); h->addWidget(b);}
        h->addStretch();
        QLabel *m=new QLabel("Master"); m->setStyleSheet("color:#999;"); h->addWidget(m);
        // Deslizador de volumen master (cableado al motor C)
        QSlider *mvol=new QSlider(Qt::Horizontal); mvol->setRange(0,120); mvol->setValue(85); mvol->setFixedWidth(70);
        mvol->setToolTip("Volumen general (Master)");
        mvol->setStyleSheet("QSlider::groove:horizontal{height:4px;background:#111;border-radius:2px;}"
            "QSlider::sub-page:horizontal{background:#9a9a96;border-radius:2px;}"
            "QSlider::handle:horizontal{background:#e8e8e8;width:10px;margin:-4px 0;border-radius:5px;}");
        QObject::connect(mvol,&QSlider::valueChanged,[](int v){ if(g_engine) nova_set_master_gain(g_engine, v/100.0f); });
        h->addWidget(mvol);
        meter=new QProgressBar; meter->setRange(0,100); meter->setTextVisible(false); meter->setFixedSize(54,10);
        meter->setStyleSheet("QProgressBar{background:#111;border:1px solid #333;border-radius:2px;}QProgressBar::chunk{background:#e8b200;border-radius:2px;}");
        h->addWidget(meter);
        TButton *lim=new TButton("LIM"); lim->setCheckable(true); lim->setChecked(true); h->addWidget(lim);
        QObject::connect(lim,&QPushButton::clicked,[](bool on){ if(g_engine) nova_set_limiter(g_engine,on); });
        // teclado MIDI del ordenador + mapeos (como Ableton)
        TButton *kbd=new TButton(QChar(0x2328)); kbd->setCheckable(true); kbd->setToolTip("Teclado MIDI del ordenador"); h->addWidget(kbd);
        QObject::connect(kbd,&QPushButton::toggled,[say](bool on){ say(on?"Teclado del ordenador como MIDI: ON (A-K = notas)":"Teclado del ordenador: OFF"); });
        TButton *keyMap=new TButton("TECLA"); keyMap->setCheckable(true); keyMap->setToolTip("Modo asignaci\u00F3n de teclas"); h->addWidget(keyMap);
        QObject::connect(keyMap,&QPushButton::toggled,[say](bool on){ say(on?"Modo asignaci\u00F3n de TECLAS: pulsa un control y luego una tecla":"Asignaci\u00F3n de teclas: OFF"); });
        TButton *midiMap=new TButton("MIDI"); midiMap->setCheckable(true); midiMap->setToolTip("Modo asignaci\u00F3n MIDI"); h->addWidget(midiMap);
        QObject::connect(midiMap,&QPushButton::toggled,[say](bool on){ say(on?"Modo asignaci\u00F3n MIDI: mueve un control y luego un mando del controlador":"Asignaci\u00F3n MIDI: OFF"); });
        // botón de backend de audio: muestra el backend activo y abre el diálogo
        extern QPushButton* g_backendBtn;
        QPushButton *drv=new QPushButton("Audio: MME"); drv->setFixedWidth(170); drv->setCursor(Qt::PointingHandCursor);
        drv->setToolTip("Dispositivo de audio (backend / ASIO / Focusrite)");
        drv->setStyleSheet("QPushButton{background:#1a1a1a;border:1px solid #3a3a3a;border-radius:3px;color:#c8c8c8;padding:3px 8px;}QPushButton:hover{border-color:#e8b200;}");
        QObject::connect(drv,&QPushButton::clicked,[]{ if(novaOpenAudioFn()) novaOpenAudioFn()(); });
        g_backendBtn=drv; h->addWidget(drv);
        QLabel *dsp=new QLabel("DSP 2%"); dsp->setStyleSheet("color:#777;"); h->addWidget(dsp);
    }
};

class ClickLabel : public QLabel {
public:
    std::function<void()> onDouble;
    std::function<void()> onClick;
    using QLabel::QLabel;
    void mouseDoubleClickEvent(QMouseEvent*) override { if(onDouble) onDouble(); }
    void mousePressEvent(QMouseEvent*) override { if(onClick) onClick(); }
};

// --- Escaneo REAL de plugins instalados (.vst3 / .clap) ---
struct PluginInfo { QString name; QString path; bool clap=false; };
static QVector<PluginInfo> novaScanPlugins(){
    QVector<PluginInfo> out;
    QStringList vst3dirs, clapdirs;
#ifdef _WIN32
    QString pf=qEnvironmentVariable("CommonProgramFiles", QString("C:/Program Files/Common Files"));
    vst3dirs << pf+"/VST3";  clapdirs << pf+"/CLAP";
    QString pf32=qEnvironmentVariable("CommonProgramFiles(x86)");
    if(!pf32.isEmpty()){ vst3dirs<<pf32+"/VST3"; clapdirs<<pf32+"/CLAP"; }
    QString la=qEnvironmentVariable("LOCALAPPDATA");
    if(!la.isEmpty()){ vst3dirs<<la+"/Programs/Common/VST3"; clapdirs<<la+"/Programs/Common/CLAP"; }
#endif
    QString extra=qEnvironmentVariable("NOVA_PLUGDIR");   // carpeta extra (pruebas / rutas propias)
    if(!extra.isEmpty()){ for(const QString&d:extra.split(';',Qt::SkipEmptyParts)){ vst3dirs<<d; clapdirs<<d; } }
    // Carpetas junto al ejecutable: plugins incluidos DENTRO de esta versión de NovaDAW
    QString appDir=QCoreApplication::applicationDirPath();
    if(!appDir.isEmpty()){ vst3dirs<<appDir+"/VST3"; clapdirs<<appDir+"/CLAP"; }
    auto scan=[&](const QStringList&dirs,const QString&ext,bool clap){
        for(const QString&d:dirs){ QDir dir(d); if(!dir.exists()) continue;
            QDirIterator it(d, QStringList()<<("*"+ext), QDir::Files|QDir::Dirs|QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
            int guard=0;
            while(it.hasNext() && guard++<6000){ QString p=it.next();
                if(!p.endsWith(ext,Qt::CaseInsensitive)) continue;
                PluginInfo pi; pi.path=p; pi.clap=clap; pi.name=QFileInfo(p).completeBaseName();
                out.push_back(pi); } }
    };
    scan(vst3dirs,".vst3",false);
    scan(clapdirs,".clap",true);
    return out;
}

class Browser : public QFrame {
public:
    std::function<void(QString)> onAddTrack;   // doble clic en un sonido
    std::function<void(const QString&,const QString&,bool)> onAddPlugin;  // nombre, ruta, esCLAP
    Browser(QWidget *p=nullptr) : QFrame(p) {
        setFixedWidth(360); setObjectName("brow");
        QHBoxLayout *root=new QHBoxLayout(this); root->setContentsMargins(0,0,0,0); root->setSpacing(0);
        QWidget *cat=new QWidget; cat->setFixedWidth(150); cat->setObjectName("browCat");
        QVBoxLayout *cv=new QVBoxLayout(cat); cv->setContentsMargins(10,10,6,10); cv->setSpacing(3);
        auto header=[&](const QString&t){QLabel*l=new QLabel(t);l->setStyleSheet("color:#666;font-size:9px;letter-spacing:1px;margin-top:8px;");cv->addWidget(l);};
        auto item=[&](const QString&t,bool s=false){QLabel*l=new QLabel(t);l->setStyleSheet(s?"color:#e8b200;background:#242424;border-radius:3px;padding:3px 6px;":"color:#bdbdbd;padding:3px 6px;");cv->addWidget(l);};
        header("COLECCIONES"); item("\u2605 Favoritos");
        header("CATEGOR\u00CDAS");
        // panel de lista (se rellena segun la categoria)
        QWidget *list=new QWidget; QVBoxLayout *lv=new QVBoxLayout(list); lv->setContentsMargins(8,8,8,8); lv->setSpacing(2);
        QLineEdit *se=new QLineEdit; se->setPlaceholderText("Buscar..."); lv->addWidget(se);
        QLabel *ct=new QLabel("Sonidos \u00B7 49"); ct->setStyleSheet("color:#e0e0e0;font-weight:bold;margin-top:4px;"); lv->addWidget(ct);
        QWidget *box=new QWidget; QVBoxLayout *bl=new QVBoxLayout(box); bl->setContentsMargins(0,0,0,0); bl->setSpacing(2); lv->addWidget(box);
        lv->addStretch();
        QLabel *hint=new QLabel("Doble clic para a\u00F1adir una pista");
        hint->setStyleSheet("color:#666;font-size:10px;border-top:1px solid #2a2a2a;padding-top:4px;"); lv->addWidget(hint);
        // escaneo real de plugins instalados (una vez; compartido por valor)
        auto plugCache=std::make_shared<QVector<PluginInfo>>(novaScanPlugins());
        // contenido por categoria: {categoria -> [ {grupo, items...} ]}
        auto content=[plugCache](const QString&c)->QVector<QPair<QString,QStringList>>{
            if(c.contains("Bater")) return {{"Kit 808",{"Bombo","Caja","Charles","Charles abierto","Palmas","Tom"}},{"Kit ac\u00FAstico",{"Bombo ac.","Caja ac.","Charles ac.","Tom alto","Tom bajo"}}};
            if(c.contains("Instrumentos")) return {
                {"Bajos muestreados",{"Bajo Growly (muestreado)","Bajo Swag (muestreado)"}},
                {"Bajos el\u00E9ctricos",{"Bajo el\u00E9ctrico p\u00FAa","Bajo el\u00E9ctrico dedos","Bajo el\u00E9ctrico pisado","Bajo el\u00E9ctrico brillante"}},
                {"Bajos sinte",{"Bajo sub redondo","Bajo \u00E1cido","Bajo de pulso","Bajo saturado","Reese","Bajo FM"}},
                {"Teclas",{"Piano el\u00E9ctrico cl\u00E1sico","\u00D3rgano de jazz","\u00D3rgano gospel"}},
                {"Leads y pads",{"Lead de sierra","Lead cuadrado","Lead supersierra","Lead FM met\u00E1lico","Pad c\u00E1lido","Pad supersierra","Pad de cristal"}}};
            if(c.contains("Efectos de audio")) return {{"Dinamica/EQ",{"NovaEQ","NovaTono","NovaDuck"}},{"Color",{"NovaEspa\u00F1ola","NovaGtrMaster","NovaTune"}}};
            if(c.contains("Efectos MIDI")) return {{"MIDI",{"Arpegiador","Acorde","Escala","Velocidad","Nota aleatoria"}}};
            if(c.contains("Plugins")){ QStringList v,cl;
                for(const PluginInfo&pi:*plugCache){ (pi.clap?cl:v) << pi.name; }
                v.removeDuplicates(); cl.removeDuplicates();
                QVector<QPair<QString,QStringList>> r;
                if(!v.isEmpty())  r << qMakePair(QString("VST3 (%1)").arg(v.size()), v);
                if(!cl.isEmpty()) r << qMakePair(QString("CLAP (%1)").arg(cl.size()), cl);
                if(r.isEmpty())   r << qMakePair(QString("VST3 / CLAP"), QStringList()<<"(no se encontraron plugins instalados)");
                return r; }
            if(c.contains("Clips")) return {{"Clips",{"Loop bajo 1","Loop bateria 1","Vox chop","Riser","Impacto"}}};
            if(c.contains("Acordes")) return {{"Progresiones",{"i-VI-III-VII","ii-V-I","I-V-vi-IV"}}};
            if(c.contains("Muestras")) return {{"One-shots",{"Kick punch","Snare clap","Vocal ah","FX sweep"}}};
            if(c.contains("Grooves")) return {{"Swing",{"16 Swing 54%","MPC 62%","Humanize"}}};
            if(c.contains("Plantillas")) return {{"Plantillas",{"Pop vocal","Techno","Trap","Cinematic"}}};
            // Sonidos (por defecto)
            return {{"Bajos",{"Bajo Growly (muestreado)","Bajo Swag (muestreado)","Bajo el\u00E9ctrico p\u00FAa","Bajo el\u00E9ctrico dedos","Bajo el\u00E9ctrico pisado","Bajo el\u00E9ctrico brillante","Bajo sub redondo","Bajo \u00E1cido","Bajo de pulso","Bajo saturado","Reese","Bajo FM"}},
                    {"Pads",{"Pad c\u00E1lido","Pad supersierra","Pad de cristal","Cuerdas anal\u00F3gicas","Pad oscuro"}},
                    {"Leads",{"Lead de sierra","Lead cuadrado","Lead supersierra","Lead FM met\u00E1lico"}},
                    {"Teclas",{"Piano el\u00E9ctrico cl\u00E1sico","\u00D3rgano de jazz","\u00D3rgano gospel"}}};
        };
        auto curCat=std::make_shared<QString>("\u266A Sonidos");
        auto fill=[this,bl,ct,content,plugCache](const QString&cat,const QString&flt){
            QLayoutItem*it; while((it=bl->takeAt(0))){ if(it->widget()) it->widget()->deleteLater(); delete it; }
            auto grp=[&](const QString&t){QLabel*l=new QLabel("\u25BC "+t);l->setStyleSheet("color:#cfcfcf;font-weight:bold;margin-top:4px;");bl->addWidget(l);};
            bool isPlug=cat.contains("Plugins");
            auto snd=[&](const QString&t){ ClickLabel*l=new ClickLabel("  \u2509\u2509\u2509  "+t);
                l->setStyleSheet("color:#b4b4b4;padding:1px 0;"); l->setCursor(Qt::PointingHandCursor);
                l->onDouble=[this,t,isPlug,plugCache](){
                    if(isPlug){ if(!onAddPlugin) return;
                        QString path; bool clap=false;                 // busca la ruta/tipo por nombre
                        for(const PluginInfo&pi:*plugCache) if(pi.name==t){ path=pi.path; clap=pi.clap; break; }
                        onAddPlugin(t, path, clap);
                    } else if(onAddTrack) onAddTrack(t); }; bl->addWidget(l); };
            int n=0; QString f=flt.trimmed().toLower();
            for(auto&sec:content(cat)){ QStringList hits;
                for(const QString&s:sec.second) if(f.isEmpty()||s.toLower().contains(f)) hits<<s;
                if(hits.isEmpty()) continue; grp(sec.first); for(const QString&s:hits){ snd(s); n++; } }
            QString nm=cat; nm.remove(QChar(0x266A)).remove(QChar(0x25B6)); nm=nm.trimmed();
            ct->setText(QString("%1 \u00B7 %2").arg(nm).arg(n));
        };
        // el buscador filtra la lista actual
        QObject::connect(se,&QLineEdit::textChanged,[fill,curCat](const QString&t){ fill(*curCat,t); });
        // items de categoria clicables
        auto items=std::make_shared<QVector<ClickLabel*>>();
        for (auto s:{"\u266A Sonidos","Bater\u00EDas","Instrumentos","Efectos de audio","Efectos MIDI","Envolventes","Plugins","Clips","Acordes","Muestras","Grooves","Plantillas"}){
            ClickLabel*l=new ClickLabel(s); bool sel=QString(s).contains("Sonidos");
            l->setStyleSheet(sel?"color:#e8b200;background:#242424;border-radius:3px;padding:3px 6px;":"color:#bdbdbd;padding:3px 6px;");
            l->setCursor(Qt::PointingHandCursor); cv->addWidget(l); items->append(l);
            QString cat=s;
            l->onClick=[this,cat,fill,items,curCat,se]{ *curCat=cat; fill(cat,se->text());
                for(ClickLabel* it:*items){ bool on=it->text()==cat;
                    it->setStyleSheet(on?"color:#e8b200;background:#242424;border-radius:3px;padding:3px 6px;":"color:#bdbdbd;padding:3px 6px;"); } };
        }
        header("LUGARES"); item("+ A\u00F1adir carpeta..."); cv->addStretch();
        root->addWidget(cat);
        fill("\u266A Sonidos","");
        QScrollArea *sa=new QScrollArea; sa->setWidget(list); sa->setWidgetResizable(true);
        sa->setFrameShape(QFrame::NoFrame); sa->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        root->addWidget(sa,1);
    }
};

static QScrollArea* scroll(QWidget *w) {
    QScrollArea *s=new QScrollArea; s->setWidget(w); s->setWidgetResizable(true);
    s->setFrameShape(QFrame::NoFrame); return s;
}

static QWidget* bottomTabs(Project &P) {
    QTabWidget *tabs=new QTabWidget;
    tabs->setObjectName("botTabs");   // estilo tematico en appStyle()
    // Dispositivos: primera pista con dispositivos
    tabs->addTab(scroll(new DevicesView(&P)), "Dispositivos");
    tabs->addTab(new EditorView(), "Editor");
    tabs->addTab(scroll(new MixerView(&P, tabs)), "Mezclador");
    tabs->setMinimumHeight(90);   // NO fijar la altura: el divisor lo estira/encoge en vivo
    // Al mostrar el MEZCLADOR, reconstruir sus tiras para que refleje las pistas actuales
    // (p. ej. una pista de audio importada aparece con sus envíos/retornos).
    QObject::connect(tabs,&QTabWidget::currentChanged,[tabs](int idx){
        if(idx==2 && MixerView::instance) MixerView::instance->rebuild(); });
    return tabs;
}

// --- proyecto de ejemplo (demuestra el comping) ---
static void buildContent(NovaEngine* e);
// construye el motor desde el arreglo; si claps!=null, carga los plugins CLAP de
// cada pista en *claps (alineado al indice de pista del motor) y engancha el post-FX.
// un plugin externo cargado: CLAP o VST3 (solo uno de los dos no es NULL)
struct LoadedPlugin { NovaClap* clap=nullptr; NovaVst3* vst=nullptr; int chain=0; QString path; };   // chain = cadena del rack (0..3); path para reutilizar la instancia

// --- POOL de plugins: al reconstruir el motor, en vez de cerrar y reabrir los plugins (lo que
//     hacía perder el instrumento de Kontakt/Komplete Kontrol, dejaba la ventana en negro y
//     cortaba el sonido), guardamos las instancias y las REUTILIZAMOS si siguen en el proyecto.
//     Así conservan su estado, su ventana y su sonido entre ediciones/grabaciones. ---
inline QHash<QString, QVector<LoadedPlugin>>& novaPluginPool(){ static QHash<QString, QVector<LoadedPlugin>> m; return m; }
static void poolChains(QVector<QVector<LoadedPlugin>>& chains){   // mueve las instancias actuales al pool
    for(auto& ch : chains) for(const LoadedPlugin& p : ch)
        if((p.vst||p.clap) && !p.path.isEmpty()) novaPluginPool()[p.path].push_back(p);
    chains.clear();
}
static bool poolTake(const QString& path, bool clap, LoadedPlugin& out){   // reutiliza una del pool (misma ruta y tipo)
    auto it=novaPluginPool().find(path);
    if(it!=novaPluginPool().end()){
        for(int i=0;i<it.value().size();++i){ const LoadedPlugin& p=it.value()[i];
            if((clap && p.clap) || (!clap && p.vst)){ out=p; it.value().removeAt(i); return true; } }
    }
    return false;
}
static void poolCloseLeftovers(){   // cierra las que ya no están en el proyecto
    for(auto it=novaPluginPool().begin(); it!=novaPluginPool().end(); ++it)
        for(LoadedPlugin& p : it.value()){ if(p.clap) nova_clap_close(p.clap); if(p.vst) nova_vst3_close(p.vst); }
    novaPluginPool().clear();
}
// Registro de handles VST3 VIVOS del motor principal, por (pista modelo, dispositivo),
// para que la PANTALLA del plugin controle la instancia que suena. Clave=(track<<16)|dev.
inline QHash<quint32,NovaVst3*>& novaLiveVst3(){ static QHash<quint32,NovaVst3*> m; return m; }
inline NovaVst3* novaLiveVst3At(int track,int dev){ return novaLiveVst3().value(((quint32)track<<16)|(quint32)(dev&0xffff), nullptr); }
// Instrumento VST3 de una pista de modelo (el primero que haya), para el ruteo multisalida.
inline NovaVst3* novaInstHandleForTrack(int mt){
    for(int d=0; d<16; ++d){ NovaVst3* v=novaLiveVst3At(mt,d); if(v && nova_vst3_is_instrument(v)) return v; }
    return nullptr;
}
// Nº de buses de salida del instrumento de una pista (>1 = multisalida tipo Kontakt/Maschine).
int novaTrackOutBusCount(int mt){ NovaVst3* v=novaInstHandleForTrack(mt); return v? nova_vst3_out_bus_count(v):0; }
QString novaTrackOutBusName(int mt, int busIdx){ NovaVst3* v=novaInstHandleForTrack(mt); if(!v) return QString("Salida %1").arg(busIdx+1);
    char nm[128]; nova_vst3_out_bus_name(v, busIdx, nm, sizeof(nm)); QString s=QString::fromUtf8(nm); return s.isEmpty()?QString("Salida %1").arg(busIdx+1):s; }
// Nivel 0..1 de una salida de instrumento (para marcar en el ruteo qué salida está sonando).
float novaTrackOutBusLevel(int mt, int busIdx){ NovaVst3* v=novaInstHandleForTrack(mt); return v? nova_vst3_out_bus_level(v, busIdx):0.f; }
// Barritas de actividad según el nivel, para mostrar junto a cada salida en los menús de ruteo.
QString novaBusActivityTag(int mt, int busIdx){ float lv=novaTrackOutBusLevel(mt,busIdx);
    if(lv<0.002f) return QString();
    int bars=lv>0.5f?4:lv>0.2f?3:lv>0.05f?2:1; QString s=" "; for(int i=0;i<bars;i++) s+=QString::fromUtf8("\u2588");
    return s+" (sonando)"; }
// Instrumento VST3 de la pista ARMADA al que va el teclado en vivo (y las notas dibujadas).
#include <atomic>
inline std::atomic<NovaVst3*>& novaLiveInstVst3(){ static std::atomic<NovaVst3*> p{nullptr}; return p; }
extern "C" void nova_set_live_midi_hook(int(*cb)(unsigned char,unsigned char,unsigned char));
// Hook (hilo de audio): entrega el MIDI en vivo al instrumento VST3 armado. Devuelve 1 si lo
// consumió (para no disparar también el sintetizador interno).
static int novaLiveMidiToVst3(unsigned char status, unsigned char d1, unsigned char d2){
    NovaVst3* v = novaLiveInstVst3().load(std::memory_order_relaxed);
    if(!v) return 0;
    unsigned char hi=status&0xF0, ch=status&0x0F;
    if(hi==0x90 && d2>0){ nova_vst3_note_on(v, d1, d2/127.0f, ch); return 1; }
    if(hi==0x80 || (hi==0x90 && d2==0)){ nova_vst3_note_off(v, d1, ch); return 1; }
    if(hi==0xB0 && d1==123){ nova_vst3_all_notes_off(v); return 1; }
    return 0;   // pitch-bend y demás: que los trate el motor
}

// ---- Secuenciador -> instrumentos VST3 : reproducir las notas de los clips ----
#include <mutex>
#include <algorithm>
struct NovaSeqEvt { double beat; int pitch; float vel; int on; };
struct NovaInstSched { NovaVst3* v=nullptr; std::vector<NovaSeqEvt> evs; };
static std::vector<NovaInstSched> g_instScheds;   // un calendario de notas por instrumento VST3
static std::mutex g_schedMx;
static bool       g_seqWasPlaying=false;
extern "C" void nova_set_seq_cb(void(*cb)(void*,double,double,int), void* ud);
// Hook del motor (hilo de audio): emite las notas que caen en el bloque [sb,eb) a su instrumento.
static void novaSeqEmit(void* ud, double sb, double eb, int playing){
    (void)ud; std::lock_guard<std::mutex> lk(g_schedMx);
    if(!playing){
        if(g_seqWasPlaying){ for(auto& is:g_instScheds) if(is.v) nova_vst3_all_notes_off(is.v); g_seqWasPlaying=false; }
        return;
    }
    static double lastEb=0;
    if(sb < lastEb-1e-6){ for(auto& is:g_instScheds) if(is.v) nova_vst3_all_notes_off(is.v); }  // loop/salto: cortar notas colgadas
    lastEb=eb; g_seqWasPlaying=true;
    for(auto& is : g_instScheds){ if(!is.v) continue;
        for(const NovaSeqEvt& e : is.evs){
            if(e.beat>=sb && e.beat<eb){
                if(e.on) nova_vst3_note_on(is.v, e.pitch, e.vel, 0);
                else     nova_vst3_note_off(is.v, e.pitch, 0);
            }
        }
    }
}
typedef QVector<QVector<LoadedPlugin>> PluginChains;   // por pista del motor
struct TrackFxCtx;
static void buildFromProject(NovaEngine* e, const Project& P, PluginChains* claps=nullptr, TrackFxCtx* fxctx=nullptr, PluginChains* groupClaps=nullptr);
// cierra y vacia las cadenas de plugins
static void freeClaps(PluginChains& claps){
    for(auto& ch: claps) for(LoadedPlugin& p: ch){ if(p.clap) nova_clap_close(p.clap); if(p.vst) nova_vst3_close(p.vst); }
    claps.clear();
}
// post-FX por pista: pasa el audio de la pista por sus plugins (CLAP o VST3).
// buffers thread_local para no cruzar el hilo de audio con el de exportacion.
// Contexto del hook post-FX por pista: cadenas de plugins + mapa de sidechain por pista de motor.
struct TrackFxCtx {
    PluginChains* claps=nullptr; NovaEngine* eng=nullptr;
    PluginChains* groupClaps=nullptr;   // cadenas de plugin por BUS DE GRUPO
    int   scSrc[64];   // por pista de motor: índice de motor de la fuente de sidechain (-1 = ninguna)
    float scAmt[64];   // profundidad del ducking por sidechain
    int   rackOn[64];  // por pista de motor: 1 = procesar los plugins en cadenas PARALELAS (rack)
    int   busSrcTrk[64]; // RUTEO MULTISALIDA: pista de motor del instrumento fuente (-1 = ninguno)
    int   busSrcIdx[64]; // qué bus de salida del instrumento se trae a esta pista
    TrackFxCtx(){ for(int i=0;i<64;i++){ scSrc[i]=-1; scAmt[i]=0.0f; rackOn[i]=0; busSrcTrk[i]=-1; busSrcIdx[i]=0; } }
    void reset(){ for(int i=0;i<64;i++){ scSrc[i]=-1; scAmt[i]=0.0f; rackOn[i]=0; busSrcTrk[i]=-1; busSrcIdx[i]=0; } }
};
// Hook por GRUPO: pasa el audio del bus de grupo por sus plugins (CLAP o VST3).
static void groupFxCb(void* ud, int g, float* st, int n, int sr){
    (void)sr; auto* ctx=(TrackFxCtx*)ud; if(!ctx||!ctx->groupClaps) return;
    if(g<0 || g>=ctx->groupClaps->size()) return;
    const QVector<LoadedPlugin>& chain=(*ctx->groupClaps)[g]; if(chain.isEmpty()) return;
    static thread_local float L[8192], R[8192]; int nn=n>8192?8192:n;
    for(const LoadedPlugin& p: chain){
        for(int i=0;i<nn;i++){ L[i]=st[i*2]; R[i]=st[i*2+1]; }
        if(p.clap) nova_clap_process(p.clap, L, R, L, R, nn);
        else if(p.vst) nova_vst3_process(p.vst, L, R, L, R, nn);
        else continue;
        for(int i=0;i<nn;i++){ st[i*2]=L[i]; st[i*2+1]=R[i]; }
    }
}
// Hook por pista: 1) procesa plugins CLAP/VST3, 2) aplica sidechain (duck por el nivel de la fuente).
static void trackFxCb(void* ud, int track, float* st, int n, int sr){
    (void)sr; auto* ctx=(TrackFxCtx*)ud; if(!ctx) return;
    // Pasa el TEMPO/posición/play reales del DAW a los plugins (Maschine y demás sincronizan al tempo).
    if(ctx->eng) nova_vst3_set_transport(nova_get_bpm(ctx->eng), nova_get_pos_beat(ctx->eng), nova_is_playing(ctx->eng));
    // --- RUTEO MULTISALIDA: si esta pista recibe un bus de un instrumento de otra pista, lo trae
    //     a su buffer ANTES de sus propios efectos. La pista fuente debe ir antes en el orden. ---
    if(ctx->claps && track>=0 && track<64 && ctx->busSrcTrk[track]>=0){
        int se=ctx->busSrcTrk[track];
        if(se>=0 && se<ctx->claps->size()){
            NovaVst3* src=nullptr;
            for(const LoadedPlugin& p:(*ctx->claps)[se]) if(p.vst && nova_vst3_is_instrument(p.vst)){ src=p.vst; break; }
            if(src){ static thread_local float bl[8192],br[8192]; int nn=n>8192?8192:n;
                if(nova_vst3_read_out_bus(src, ctx->busSrcIdx[track], bl, br, nn))
                    for(int i=0;i<nn;i++){ st[i*2]=bl[i]; st[i*2+1]=br[i]; } }
        }
    }
    if(ctx->claps && track>=0 && track<ctx->claps->size()){
        const QVector<LoadedPlugin>& chain=(*ctx->claps)[track];
        if(!chain.isEmpty()){
            static thread_local float L[8192], R[8192]; int nn=n>8192?8192:n;
            bool rack = (track<64 && ctx->rackOn[track]);
            if(!rack){
                // --- cadena en SERIE (por defecto) ---
                for(const LoadedPlugin& p: chain){
                    for(int i=0;i<nn;i++){ L[i]=st[i*2]; R[i]=st[i*2+1]; }
                    if(p.clap) nova_clap_process(p.clap, L, R, L, R, nn);
                    else if(p.vst) nova_vst3_process(p.vst, L, R, L, R, nn);
                    else continue;
                    for(int i=0;i<nn;i++){ st[i*2]=L[i]; st[i*2+1]=R[i]; }
                }
            } else {
                // --- RACK: cadenas en PARALELO (como un Audio Effect Rack de Ableton) ---
                static thread_local float accL[8192], accR[8192];
                for(int i=0;i<nn;i++){ accL[i]=0; accR[i]=0; }
                for(int ch=0; ch<4; ++ch){
                    bool has=false; for(const LoadedPlugin& p: chain) if(p.chain==ch){ has=true; break; }
                    if(!has) continue;
                    for(int i=0;i<nn;i++){ L[i]=st[i*2]; R[i]=st[i*2+1]; }   // cada cadena parte de la entrada
                    for(const LoadedPlugin& p: chain){ if(p.chain!=ch) continue;
                        if(p.clap) nova_clap_process(p.clap, L, R, L, R, nn);
                        else if(p.vst) nova_vst3_process(p.vst, L, R, L, R, nn); }
                    for(int i=0;i<nn;i++){ accL[i]+=L[i]; accR[i]+=R[i]; }
                }
                for(int i=0;i<nn;i++){ st[i*2]=accL[i]; st[i*2+1]=accR[i]; }
            }
        }
    }
    if(ctx->eng && track>=0 && track<64 && ctx->scSrc[track]>=0){
        float lv=nova_track_level(ctx->eng, ctx->scSrc[track]);   // nivel de la pista fuente
        float s=lv*2.0f; if(s>1.0f)s=1.0f;
        float duck=1.0f - ctx->scAmt[track]*s; if(duck<0)duck=0;  // fuente fuerte -> baja esta pista
        for(int i=0;i<n;i++){ st[i*2]*=duck; st[i*2+1]*=duck; }
    }
}
// compatibilidad: callback antiguo solo-plugins (sin sidechain)
static void clapTrackCb(void* ud, int track, float* st, int n, int sr){
    (void)sr; auto* claps=(PluginChains*)ud;
    if(!claps || track<0 || track>=claps->size()) return;
    const QVector<LoadedPlugin>& chain=(*claps)[track];
    if(chain.isEmpty()) return;
    static thread_local float L[8192], R[8192];
    if(n>8192) n=8192;
    for(const LoadedPlugin& p: chain){
        for(int i=0;i<n;i++){ L[i]=st[i*2]; R[i]=st[i*2+1]; }
        if(p.clap) nova_clap_process(p.clap, L, R, L, R, n);
        else if(p.vst) nova_vst3_process(p.vst, L, R, L, R, n);
        else continue;
        for(int i=0;i<n;i++){ st[i*2]=L[i]; st[i*2+1]=R[i]; }
    }
}
static QVector<float> renderTrackPeaks(int trackIdx, int nbuckets);  // onda REAL del audio
QVector<float> g_editorPeaks;   // onda de la pista en el editor (alta resolucion)
class Arranger; Arranger* g_arranger=nullptr;   // puntero al arreglo (sin Q_OBJECT no vale findChild)
QPushButton* g_backendBtn=nullptr;              // botón de backend de audio en la barra superior
QPushButton* g_playBtn=nullptr;                 // botón Play (se pone verde al reproducir, como Ableton)
const Project* g_proj=nullptr;                   // proyecto actual (para exportar el arreglo)
// Fija el envio A/B de una pista (por indice de MOTOR) en el modelo y en el motor en vivo.
void novaSetTrackSend(int engIdx, int which, double val){
    if(!g_proj) return; Project* P=(Project*)g_proj;
    int e=0, mi=-1; for(int i=0;i<P->tracks.size();++i){ if(P->tracks[i].isGroup) continue; if(e==engIdx){ mi=i; break; } e++; }
    if(mi<0) return; Track& t=P->tracks[mi];
    if(which==0) t.sendA=val; else if(which==1) t.sendB=val; else if(which==2) t.sendC=val; else t.sendD=val;
    if(g_engine){ nova_track_sends(g_engine, engIdx, (float)t.sendA, (float)t.sendB);
                  nova_track_sends_cd(g_engine, engIdx, (float)t.sendC, (float)t.sendD); }
    const char* nm[4]={"A","B","C","D"};
    novaStatus(QString("Envío %1 de «%2»: %3%").arg(nm[which&3]).arg(t.name).arg((int)(val*100)));
}
// Enruta la SALIDA de una pista (por índice de motor): 0=Master, 1=Retorno A, 2=Retorno B.
void novaSetTrackOut(int engIdx, int target, const QString& label){
    if(!g_proj) return; Project* P=(Project*)g_proj;
    int e=0, mi=-1; for(int i=0;i<P->tracks.size();++i){ if(P->tracks[i].isGroup) continue; if(e==engIdx){ mi=i; break; } e++; }
    if(mi<0) return; Track& t=P->tracks[mi];
    t.outTarget=target; t.outputDst=label;      // código del modelo (0/1/2/10+g/100+modelIdx)
    if(g_engine){
        int engCode=target;
        if(target>=100){ int dmi=target-100;    // pista destino: modelo -> motor
            int e2=0, em=-1; for(int k=0;k<P->tracks.size();++k){ if(P->tracks[k].isGroup) continue; if(k==dmi){ em=e2; break; } e2++; }
            engCode = (em>=0)? 100+em : 0; }
        nova_track_out(g_engine, engIdx, engCode);
    }
    novaStatus(QString("«%1» → salida: %2").arg(t.name, label));
    // SINCRONIZAR los paneles con el nuevo ruteo: reconstruye el mezclador (para que la
    // pista destino muestre "← de X") y refresca el arreglo. Diferido con singleShot(0) para
    // no destruir el combo que disparó el cambio mientras se procesa su señal.
    QTimer::singleShot(0, []{
        if(MixerView::instance) MixerView::instance->rebuild();
        if(DevicesView::instance) DevicesView::instance->refresh();
        if(g_arranger) g_arranger->update();
    });
}
// --- GRUPOS como buses: lista y fader en vivo ---
// Devuelve, por orden, los grupos del proyecto: {índice de bus, nombre, vol, pan, mute}.
QVector<NovaGroupInfo> novaGroupList(){
    QVector<NovaGroupInfo> r; if(!g_proj) return r; Project* P=(Project*)g_proj;
    int g=0; for(int i=0;i<P->tracks.size();++i){ if(!P->tracks[i].isGroup) continue;
        NovaGroupInfo gi; gi.gidx=g++; gi.modelIdx=i; gi.name=P->tracks[i].name; gi.vol=P->tracks[i].volume; gi.pan=P->tracks[i].pan; gi.mute=P->tracks[i].mute; r.push_back(gi); }
    return r;
}
// Destinos de salida REALES para una pista (modelo idx), al estilo Ableton "Audio To":
// Master, retornos existentes, grupos existentes y las DEMÁS pistas (para enrutar a otra pista).
// Código: 0=Master, 1/2=Retornos, 10+g=Grupo g, 100+modelIdx=otra pista.
QVector<QPair<QString,int>> novaRoutingTargets(int selfModelIdx){
    QVector<QPair<QString,int>> r; r.append({QStringLiteral("Master"),0});
    if(!g_proj) return r; Project* P=(Project*)g_proj;
    int retN=0;
    for(int i=0;i<P->tracks.size();++i){ const Track&t=P->tracks[i];
        if(t.kind==TrackKind::Return || t.name.toLower().startsWith("retorno")){ retN++; if(retN<=4) r.append({t.name, retN}); } }
    int g=0;
    for(int i=0;i<P->tracks.size();++i){ if(!P->tracks[i].isGroup) continue; r.append({QStringLiteral("Grupo ")+P->tracks[i].name, 10+g}); g++; }
    for(int i=0;i<P->tracks.size();++i){ const Track&t=P->tracks[i];
        if(i==selfModelIdx || t.isGroup) continue;
        if(t.kind==TrackKind::Return || t.name.toLower().startsWith("retorno")) continue;
        r.append({t.name, 100+i}); }   // enrutar a otra pista (audio o instrumento/MIDI)
    return r;
}
// "Audio From" (estilo Ableton): elegir EN LA PISTA DESTINO de qué pista/instrumento viene el
// sonido. Rutea la pista fuente hacia la destino y marca la entrada de la destino como interna
// (resample), para que se vea y se grabe de dónde viene. srcModelIdx<0 = quitar la fuente.
void novaSetTrackInputFrom(int destModelIdx, int srcModelIdx){
    if(!g_proj) return; Project* P=(Project*)g_proj;
    if(destModelIdx<0||destModelIdx>=P->tracks.size()) return;
    auto modelToEng=[&](int mi)->int{ if(mi<0) return -1; int e=0; for(int k=0;k<P->tracks.size();++k){ if(P->tracks[k].isGroup) continue; if(k==mi) return e; e++; } return -1; };
    Track& d=P->tracks[destModelIdx];
    if(srcModelIdx<0){
        // "(ninguna)": quitar TODAS las fuentes que entran en la destino
        for(int i=0;i<P->tracks.size();++i) if(P->tracks[i].outTarget==100+destModelIdx){
            P->tracks[i].outTarget=0; P->tracks[i].outputDst=QStringLiteral("Master");
            int se=modelToEng(i); if(g_engine&&se>=0) nova_track_out(g_engine,se,0); }
        d.inputSrc=QStringLiteral("Sin entrada");
    } else if(srcModelIdx<P->tracks.size() && srcModelIdx!=destModelIdx){
        // AÑADIR una fuente (SIN quitar las demás): se pueden rutear VARIAS pistas a la misma destino.
        Track& s=P->tracks[srcModelIdx];
        s.outTarget=100+destModelIdx; s.outputDst=d.name;          // la fuente rutea a la destino
        d.inputSrc=QStringLiteral("Resample (interno)");            // la destino capta lo ruteado
        int se=modelToEng(srcModelIdx), de=modelToEng(destModelIdx);
        if(g_engine&&se>=0&&de>=0) nova_track_out(g_engine,se,100+de);
        QString all=novaRouteSourceName(destModelIdx);
        novaStatus(QString("«%1» ← de %2").arg(d.name, all.isEmpty()?s.name:all));
    }
    QTimer::singleShot(0, []{ if(MixerView::instance) MixerView::instance->rebuild();
        if(DevicesView::instance) DevicesView::instance->refresh();
        if(g_arranger) g_arranger->update(); });
}
// --- RUTEO MULTISALIDA: la pista destino recibe un bus de salida de un instrumento de otra pista ---
void novaSetTrackBusSource(int destMi, int srcMi, int busIdx){
    if(!g_proj) return; Project* P=(Project*)g_proj;
    if(destMi<0||destMi>=P->tracks.size()) return;
    Track& d=P->tracks[destMi];
    if(srcMi<0){ d.busSrcTrackMi=-1; d.busSrcIdx=0; d.inputSrc=QStringLiteral("Sin entrada"); novaStatus("Ruteo de salida quitado"); }
    else { d.busSrcTrackMi=srcMi; d.busSrcIdx=qMax(0,busIdx);
        d.inputSrc=QString("%1 · salida %2").arg(srcMi>=0&&srcMi<P->tracks.size()?P->tracks[srcMi].name:QString("Instr")).arg(busIdx+1);
        novaStatus(QString("«%1» ← salida %2 de «%3»").arg(d.name).arg(busIdx+1).arg(P->tracks[srcMi].name)); }
    novaClipEdited();   // marca para reconstruir el motor y aplicar el ruteo
    QTimer::singleShot(0, []{ if(MixerView::instance) MixerView::instance->rebuild(); if(g_arranger) g_arranger->update(); });
}
// --- Estado M/S/Armar centralizado: actualiza modelo + motor y SINCRONIZA ambas vistas
//     (mezclador y pistas del arreglo) para que sus botones estén siempre igual. ---
static int novaModelToEngIdx(int mi){ if(!g_proj||mi<0) return -1; Project* P=(Project*)g_proj;
    int e=0; for(int k=0;k<P->tracks.size();++k){ if(P->tracks[k].isGroup) continue; if(k==mi) return e; e++; } return -1; }
void novaSyncTrackPanels(){ QTimer::singleShot(0, []{
    if(MixerView::instance) MixerView::instance->rebuild();
    if(g_arranger) g_arranger->update(); }); }
// Repinta SOLO el arreglo (sin reconstruir el mezclador). Para arrastres de fader/pan del
// mezclador: el arreglo se actualiza en vivo pero no se destruye el control que se arrastra.
void novaRepaintArranger(){ if(g_arranger) g_arranger->update(); }
void novaTrackSetMute(int modelIdx, bool on){ if(!g_proj) return; Project* P=(Project*)g_proj;
    if(modelIdx<0||modelIdx>=P->tracks.size()) return; P->tracks[modelIdx].mute=on;
    int e=novaModelToEngIdx(modelIdx); if(g_engine&&e>=0) nova_track_mute(g_engine,e,on); novaSyncTrackPanels(); }
void novaTrackSetSolo(int modelIdx, bool on){ if(!g_proj) return; Project* P=(Project*)g_proj;
    if(modelIdx<0||modelIdx>=P->tracks.size()) return; P->tracks[modelIdx].solo=on;
    int e=novaModelToEngIdx(modelIdx); if(g_engine&&e>=0) nova_track_solo(g_engine,e,on); novaSyncTrackPanels(); }
void novaTrackSetArm(int modelIdx, bool on){ if(!g_proj) return; Project* P=(Project*)g_proj;
    if(modelIdx<0||modelIdx>=P->tracks.size()) return; P->tracks[modelIdx].armed=on;
    int e=novaModelToEngIdx(modelIdx); if(g_engine&&e>=0) nova_track_arm(g_engine,e,on?1:0); novaSyncTrackPanels(); }
// Monitorización In/Auto/Off (como Ableton): aplica al motor en vivo y sincroniza las vistas.
void novaTrackSetMonitor(int modelIdx, int mode){ if(!g_proj) return; Project* P=(Project*)g_proj;
    if(modelIdx<0||modelIdx>=P->tracks.size()) return; P->tracks[modelIdx].monitor=mode;
    int e=novaModelToEngIdx(modelIdx); if(g_engine&&e>=0) nova_track_monitor(g_engine,e,mode); novaSyncTrackPanels(); }
// Punto de toma del ruteo (Post Mixer/Pre FX/Post FX).
void novaTrackSetTap(int modelIdx, int tap){ if(!g_proj) return; Project* P=(Project*)g_proj;
    if(modelIdx<0||modelIdx>=P->tracks.size()) return; P->tracks[modelIdx].tapPoint=tap;
    int e=novaModelToEngIdx(modelIdx); if(g_engine&&e>=0) nova_track_tap(g_engine,e,tap); novaSyncTrackPanels(); }
// Lista de pistas que pueden ser FUENTE de otra (para el selector "Audio From"): {nombre, modelIdx}.
QVector<QPair<QString,int>> novaInputTrackSources(int destModelIdx){
    QVector<QPair<QString,int>> r; if(!g_proj) return r; Project* P=(Project*)g_proj;
    for(int i=0;i<P->tracks.size();++i){ if(i==destModelIdx||P->tracks[i].isGroup) continue;
        if(P->tracks[i].kind==TrackKind::Return||P->tracks[i].name.toLower().startsWith("retorno")) continue;
        r.append({P->tracks[i].name, i}); }
    return r;
}
// Nombres de las pistas cuyo sonido ENTRA en 'selfModelIdx' (las que rutean hacia ella).
// Para mostrar "de dónde viene el sonido" en la pista destino (p. ej. resample).
QString novaRouteSourceName(int selfModelIdx){
    if(!g_proj) return QString(); Project* P=(Project*)g_proj;
    QStringList src;
    for(int i=0;i<P->tracks.size();++i){ if(i==selfModelIdx||P->tracks[i].isGroup) continue;
        if(P->tracks[i].outTarget==100+selfModelIdx) src<<P->tracks[i].name; }
    return src.join(", ");
}
// Ajusta el fader de un grupo (por índice de bus) en vivo + modelo.
void novaSetGroupFader(int gidx, double vol, double pan, int mute){
    if(!g_proj) return; Project* P=(Project*)g_proj;
    int g=0, mi=-1; for(int i=0;i<P->tracks.size();++i){ if(!P->tracks[i].isGroup) continue; if(g==gidx){ mi=i; break; } g++; }
    if(mi<0) return; Track& t=P->tracks[mi];
    if(vol>=0) t.volume=vol; if(pan>=0) t.pan=pan; if(mute>=0) t.mute=(mute!=0);
    if(g_engine) nova_group_fader(g_engine, gidx, (float)t.volume, (float)t.pan, t.mute?1:0);
}
// Estado pre/post-fader de los envíos de una pista (por índice de motor).
bool novaGetSendPre(int engIdx){
    if(!g_proj) return false; Project* P=(Project*)g_proj;
    int e=0; for(int i=0;i<P->tracks.size();++i){ if(P->tracks[i].isGroup) continue; if(e==engIdx) return P->tracks[i].sendPre; e++; }
    return false;
}
// Conmuta pre/post-fader de los envíos de una pista (por índice de motor). Devuelve el nuevo estado.
bool novaToggleSendPre(int engIdx){
    if(!g_proj) return false; Project* P=(Project*)g_proj;
    int e=0, mi=-1; for(int i=0;i<P->tracks.size();++i){ if(P->tracks[i].isGroup) continue; if(e==engIdx){ mi=i; break; } e++; }
    if(mi<0) return false; Track& t=P->tracks[mi];
    t.sendPre=!t.sendPre;
    if(g_engine) nova_track_send_pre(g_engine, engIdx, t.sendPre?1:0);
    novaStatus(QString("Envíos de «%1»: %2-fader").arg(t.name, t.sendPre?"PRE":"POST"));
    return t.sendPre;
}

static Project demoProject() {
    Project P; P.name="Proyecto sin t\u00EDtulo"; P.bpm=100;
    // ondas reales renderizando el audio de cada pista del motor
    QVector<float> pkBase=renderTrackPeaks(0,600), pkDef=renderTrackPeaks(1,600),
                   pkVoc=renderTrackPeaks(2,600), pkCor=renderTrackPeaks(3,600);
    g_editorPeaks=renderTrackPeaks(1,2400);   // DEFINITIVA en alta resolucion

    Track a1; a1.name="Audio 1"; a1.edge=Col::textDim; a1.hasTakes=true;
    Take t1{"Audio 1 toma 1", QColor(0x3a,0x3a,0x3a), pkBase, false};
    Take t2{"Audio 1 toma 2", QColor(0x3a,0x3a,0x3a), pkDef, false};
    Take t3{"Audio 1 toma 13",QColor(0x3a,0x3a,0x3a), pkVoc, true};
    a1.takes = {t1,t2,t3};
    // comp inicial anclado: toma 1 en 0-8, toma 3 en 8-20, toma 2 en 20-32
    a1.setComp(0,8,0); a1.setComp(8,20,2); a1.setComp(20,32,1);
    // rack de plugins (fiel a la captura del rack de Dispositivos)
    auto PM=[](const QString&n,const QString&v,double nm){ Param p; p.name=n; p.value=v; p.norm=nm; return p; };
    Device nt; nt.name="NovaTono"; nt.params={PM("Estabilidad","100%",1.0),PM("Congelar","No",0),PM("Bypass","No",0),
        PM("Aire","+5.0 dB",0.72),PM("Entrada","+0.0 dB",0.5),PM("Pegada","28%",0.28),PM("Calor","20%",0.2)};
    Device ne; ne.name="NovaEspa\u00F1ola"; ne.params={PM("anti-retumbo","70 Hz",0.2),PM("Cuerpo","+1.0 dB",0.55),PM("Madera","+0.0 dB",0.5),PM("Presencia","+3.0 dB",0.66),
        PM("Presencia 3k","+4.0 dB",0.7),PM("Entrada","+0.0 dB",0.5),PM("Aire 12k","+5.0 dB",0.75),PM("Corte agudo","0.00 kHz",0.5)};
    Device nq; nq.name="NovaEQ"; nq.mode="Respuesta"; nq.params={PM("Corte graves","65 Hz",0.2),PM("Cuerpo","-1.0 dB",0.45),PM("retumbe 34","-3.0 dB",0.4),PM("Medios 1k","+1.0 dB",0.55),
        PM("Presencia","+4.0 dB",0.7),PM("Brillo 7k5","+3.0 dB",0.65),PM("Aire 12k","+5.0 dB",0.75),PM("Corte agudo","0.00 kH",0.5)};
    Device ng; ng.name="NovaGtrMaster"; ng.params={PM("Estilo","Limpio",0.1),PM("Saturaci\u00F3n","10%",0.1),PM("Cuerpo","+0.0 dB",0.5),PM("Presencia","+0.0 dB",0.5),
        PM("Aire","+2.0 dB",0.6),PM("Compresi\u00F3n","30%",0.3),PM("Graves","0.00 Hz",0.0),PM("Anchura","100%",1.0)};
    Device nd; nd.name="NovaDuck"; nd.params={PM("Fuente","Interna",0.3),PM("Umbral","-10.5 dE",0.35),PM("Profundidad","-16.0 dE",0.3),PM("Ataque","4.56 ms",0.2),
        PM("Liberaci\u00F3n","320 ms",0.6),PM("Retenci\u00F3n","60 ms",0.3),PM("Suavizado","55%",0.55),PM("Ganancia","+0.0 dB",0.5)};
    Device ntu; ntu.name="NovaTune"; ntu.params={PM("Fuerza","85%",0.85),PM("Tono","Auto",0.5),PM("Escala","Crom.",0.5),
        PM("Velocidad","Media",0.5),PM("Formante","+0",0.5),PM("Mezcla","100%",1.0)};
    a1.devices={nt,ne,nq,ng,nd,ntu};

    Track def; def.name="DEFINITIVA"; def.isGroup=true; def.childCount=0;
    def.edge=QColor(0xc8,0x9a,0x1e); def.hasTakes=false;
    Clip dc{"DEFINITIVA", 0, 48, QColor(0xc8,0x9a,0x1e), true, pkDef}; dc.fadeIn=2; dc.fadeOut=4; def.clips={dc};
    def.autoShown=true; def.autoParam="Volumen";
    def.autoPts={ QPointF(0,0.8), QPointF(8,0.5), QPointF(16,0.95), QPointF(26,0.6), QPointF(40,0.85) };
    def.autoCurve={ 0,1,0,1,0 };   // algunos tramos en curva para mostrar Bezier

    // helper para crear una pista hija (indentada) con su clip y su onda
    auto child=[&](const QString&nm, QColor col, double st, double ln, const QVector<float>&pk){
        Track c; c.name=nm; c.kind=TrackKind::Audio; c.indent=1; c.edge=col;
        Clip cl{nm, st, ln, col, false, pk}; c.clips={cl}; return c;
    };

    // --- GRUPO VOCES (5 pistas hijas), arranca plegado ---
    Track voces; voces.name="VOCES"; voces.isGroup=true; voces.childCount=5; voces.collapsed=true;
    voces.edge=Col::red; Clip vc{"", 8, 40, Col::red, false, pkVoc}; voces.clips={vc};
    QColor vcol(0xd0,0x55,0x55);
    Track v1=child("Voz lead",      vcol,  8, 40, pkVoc);
    Track v2=child("Voz doble",     vcol,  8, 40, pkVoc);
    Track v3=child("Voz octava",    vcol, 12, 24, pkDef);
    Track v4=child("Ad-libs",       vcol, 20, 14, pkCor);
    Track v5=child("Susurros",      vcol, 28, 16, pkBase);

    // --- GRUPO COROS (3 pistas hijas), arranca plegado ---
    Track coros; coros.name="COROS"; coros.isGroup=true; coros.childCount=3; coros.collapsed=true;
    coros.edge=Col::red; Clip cc{"", 0, 48, Col::red, false, pkCor}; coros.clips={cc};
    QColor ccol(0xcf,0x6a,0x6a);
    Track c1=child("Coro alto",  ccol, 0, 48, pkCor);
    Track c2=child("Coro medio", ccol, 0, 48, pkVoc);
    Track c3=child("Coro grave", ccol, 8, 40, pkDef);

    // cadenas de dispositivos por pista (se ven al seleccionar la pista o su canal)
    auto DV=[&](const QString&n,const QString&mode,std::initializer_list<std::pair<QString,QString>> ps){
        Device d; d.name=n; d.mode=mode; double nm=0.55; for(auto&p:ps){ Param q; q.name=p.first; q.value=p.second; q.norm=nm; d.params.push_back(q);} return d; };
    def.devices={ DV("NovaEQ","Respuesta",{{"Graves","+1 dB"},{"Medios","-1 dB"},{"Aire","+3 dB"},{"Salida","0 dB"}}),
                  DV("NovaGlue","Compresor bus",{{"Umbral","-18 dB"},{"Ratio","4:1"},{"Ataque","10 ms"},{"Makeup","+2 dB"}}),
                  DV("NovaLimit","Limitador",{{"Techo","-0.3 dB"},{"Ganancia","+2 dB"}}) };
    voces.devices={ DV("NovaTono","Espectro",{{"Aire","+5 dB"},{"Pegada","28%"},{"Calor","20%"}}),
                    DV("NovaDeEsser","De-esser",{{"Frecuencia","6.5 kHz"},{"Umbral","-24 dB"},{"Rango","-6 dB"}}),
                    DV("NovaTune","Afinaci\u00F3n",{{"Fuerza","85%"},{"Escala","Crom."},{"Mezcla","100%"}}) };
    coros.devices={ DV("NovaEspa\u00F1ola","Espectro",{{"Cuerpo","+1 dB"},{"Aire","+4 dB"},{"Anchura","120%"}}),
                    DV("NovaReverb","Sala",{{"Tama\u00F1o","42%"},{"Decaim.","1.8 s"},{"Mezcla","18%"}}) };
    // cada pista saca su sonido de una salida distinta de Maschine (como el mezclador)
    a1.inputSrc="Maschine 1/2";
    v1.inputSrc="Maschine 3/4";  v2.inputSrc="Maschine 5/6";  v3.inputSrc="Maschine 7/8";
    v4.inputSrc="Maschine 9/10"; v5.inputSrc="Maschine 11/12";
    c1.inputSrc="Maschine 13/14"; c2.inputSrc="Maschine 15/16"; c3.inputSrc="Focusrite 1/2";
    P.tracks = {a1, def, voces, v1,v2,v3,v4,v5, coros, c1,c2,c3};
    return P;
}

// Proyecto inicial al abrir: 2 pistas de audio, 2 de instrumento, 2 de retorno.
static Project startupProject() {
    Project P; P.name="Proyecto nuevo"; P.bpm=120;
    auto mk=[&](const QString&nm, TrackKind k, QColor edge){
        Track t; t.name=nm; t.kind=k; t.edge=edge; return t; };
    Track a1=mk("Audio 1",      TrackKind::Audio,      QColor(0x8a,0x8a,0x90));
    Track a2=mk("Audio 2",      TrackKind::Audio,      QColor(0x8a,0x8a,0x90));
    Track i1=mk("Instrumento 1",TrackKind::Instrument, QColor(0x6f,0xb0,0x6f));
    Track i2=mk("Instrumento 2",TrackKind::Instrument, QColor(0x6f,0xb0,0x6f));
    Track r1=mk("Retorno A",    TrackKind::Return,     QColor(0x5a,0x9a,0xd0));
    Track r2=mk("Retorno B",    TrackKind::Return,     QColor(0x5a,0x9a,0xd0));
    r1.inputSrc="Sin entrada"; r2.inputSrc="Sin entrada";
    P.tracks = { a1, a2, i1, i2, r1, r2 };
    return P;
}

static bool exportWav(const char* path);   // definido mas abajo
static bool exportWavRange(const char* path, double startBeat, double endBeat, bool normalize, double tailSec);   // definido mas abajo

// --- Info View (como Ableton): etiqueta inferior que describe el control bajo el raton ---
inline QLabel*& novaInfoLabel(){ static QLabel* l=nullptr; return l; }
class NovaInfoFilter : public QObject {
public:
    using QObject::QObject;
    bool eventFilter(QObject* o, QEvent* e) override {
        if(e->type()==QEvent::Enter){
            if(QWidget* w=qobject_cast<QWidget*>(o)){
                QString t=w->toolTip();
                if(!t.isEmpty() && novaInfoLabel()){ t.replace('\n',QChar(' ')); t.replace('\t',QChar(' '));
                    novaInfoLabel()->setText(t); }
            }
        }
        return QObject::eventFilter(o,e);
    }
};

// ---- Warp de un PCM a la rejilla (reutilizable: clips y tomas) ----
// Detecta ataques por energía (RMS -> subida -> picos adaptativos) y estira cada
// segmento con Rubber Band para clavar cada transitorio a la rejilla.
static QVector<double> novaDetectOnsets(const float* pcm, long frames, int ch){
    if(frames<256) return {};
    const int SR=48000; int win=(int)(SR*0.02), hop=(int)(SR*0.005); if(win<1)win=1; if(hop<1)hop=1;
    int N=(int)((frames-win)/hop); if(N<4) return {};
    QVector<float> env(N);
    for(int i=0;i<N;i++){ double s=0; long b=(long)i*hop; for(int k=0;k<win;k++){ float v=pcm[(b+k)*ch]; s+=(double)v*v; } env[i]=(float)std::sqrt(s/win); }
    QVector<float> odf(N,0.f); for(int i=1;i<N;i++){ float d=env[i]-env[i-1]; odf[i]=d>0?d:0; }
    float mx=1e-6f; for(float v:env) mx=qMax(mx,v);
    QVector<double> on; int lastP=-100000; int gap=(int)(0.04*SR/hop); if(gap<1)gap=1;
    for(int i=1;i<N-1;i++){ int w=10; float m=0; int c=0;
        for(int j=qMax(0,i-w);j<=qMin(N-1,i+w);j++){ m+=odf[j]; c++; } m/=qMax(1,c);
        if(odf[i]>m*1.5f+0.0008f && odf[i]>=odf[i-1] && odf[i]>=odf[i+1] && env[i]>mx*0.08f && i-lastP>gap){
            long sample=(long)i*hop; on.push_back((double)sample/(double)frames); lastP=i; } }
    return on;
}
static QVector<float> novaWarpPcmToGrid(const QVector<float>& pcm, int ch, double lenBeat, int gridDenom, int warpMode){
    long frames=pcm.size()/qMax(1,ch); if(frames<256) return pcm;
    QVector<double> onsets=novaDetectOnsets(pcm.constData(), frames, ch);
    if(onsets.isEmpty()) return pcm;
    const int SR=48000; double gBeat=4.0/qMax(1,gridDenom); double cb=qMax(0.25,lenBeat);
    QVector<QPair<long,long>> wp; wp.push_back(qMakePair((long)0,(long)0));
    for(double u:onsets){ long src=(long)(u*frames); double beat=u*cb; double tb=qRound(beat/gBeat)*gBeat;
        if(tb<0)tb=0; if(tb>cb)tb=cb; long tgt=(long)(tb/cb*frames);
        if(src>wp.last().first+128 && tgt>wp.last().second+128) wp.push_back(qMakePair(src,tgt)); }
    wp.push_back(qMakePair(frames,frames));
    QVector<float> out; out.reserve(pcm.size());
    for(int i=0;i+1<wp.size();i++){ long s0=wp[i].first,s1=wp[i+1].first,t0=wp[i].second,t1=wp[i+1].second;
        long sn=s1-s0; if(sn<=0) continue; double ratio=(double)(t1-t0)/(double)sn;
        if(ratio<0.1)ratio=0.1; if(ratio>10)ratio=10;
        int of=0; float* seg=nova_warp_stretch_mode(pcm.constData()+s0*ch,(int)sn,ch,SR,ratio,1.0,warpMode,&of);
        if(seg && of>0){ int base=out.size(); out.resize(base+of*ch); for(long k=0;k<(long)of*ch;k++) out[base+k]=seg[k]; }
        if(seg) free(seg); }
    return out.isEmpty()? pcm : out;
}

class MainWindow : public QMainWindow {
    Project proj;
    Arranger *m_arr=nullptr;
    Transport *m_tr=nullptr;
    QVector<Project> undo_, redo_;
    bool dirty=false;
    bool needEngineRebuild=false;   // el arreglo cambio desde la ultima construccion del motor
    int recTarget=-1; double recStartBeat=0;   // grabacion: pista destino y beat de inicio
    bool m_recInternal=false;                   // grabación INTERNA (resample/bounce) en vez de entrada física
    QVector<int> m_multiRecTracks;              // grabación MULTIPISTA: pistas de modelo que graban a la vez
    double m_multiRecStartBeat=0;               // beat de inicio de la grabación multipista
    // índice de MOTOR de una pista del modelo (cuenta las no-grupo); -1 si es grupo
    int novaModelToEng(int mi){ int e=0; for(int k=0;k<proj.tracks.size();++k){ if(proj.tracks[k].isGroup) continue; if(k==mi) return e; e++; } return -1; }
    // ¿alguna pista enruta su salida hacia esta pista? (modelo idx) -> entonces grabamos internamente
    bool trackIsRouteDest(int mi){ for(const Track& t: proj.tracks) if(t.outTarget==100+mi) return true; return false; }
    // ¿grabación interna para esta pista? (es destino de ruteo, o su entrada es "Resample")
    bool wantInternalRec(int mi){ if(mi<0||mi>=proj.tracks.size()) return false;
        return trackIsRouteDest(mi) || proj.tracks[mi].inputSrc.startsWith("Resample"); }
    // arma la captura según el modo; true si ok
    bool novaArmCapture(){ if(m_recInternal){ if(!g_engine) return false; int ei=novaModelToEng(recTarget); if(ei<0) return false; nova_capture_start(g_engine, ei); return true; } return novaRecStart(48000)!=0; }
    bool m_countIn=false;                        // cuenta atras de 1 compas al grabar (como Ableton)
    bool m_punch=false;                          // punch in/out: grabar solo dentro de la region de bucle
    bool m_midiRecording=false; double m_midiRecStartMs=0;   // grabación MIDI en vivo (instrumento)
    double m_midiRecStartBeat=0;                             // beat donde empezó la grabación MIDI
    // --- MIDI learn (control remoto): CC -> {kind,index}. kind: 0=master vol, 1=vol pista, 2=pan pista, 3=play/stop ---
    QHash<int,QPair<int,int>> m_midiMap;     // número de CC -> destino
    double m_midiPollMs=0;                    // último ms de MIDI procesado por el poll
    int m_learnKind=-1, m_learnIdx=-1;        // destino a aprender (si >=0) con el próximo CC
    bool m_midiClock=false; double m_clockLastBeat=-1, m_clockAccum=0;   // envío de MIDI clock (24 PPQN)
    bool m_midiClockIn=false; double m_lastSyncBpm=0;   // sincronía al tempo externo (MIDI Clock IN)
    double m_punchStopBeat=-1;                   // beat en el que la grabacion se corta sola (punch out)
    PluginChains m_claps;                       // plugins (CLAP/VST3) cargados por pista del motor
    PluginChains m_groupClaps;                   // plugins cargados por BUS DE GRUPO
    TrackFxCtx   m_fxCtx;                        // contexto del hook post-FX (plugins + sidechain)
public:
    // CAPTURAR MIDI (como Ableton): convierte lo último tocado en el teclado MIDI
    // (guardado en el buffer de entrada) en notas del piano roll, sin haber grabado.
    void captureMidi(){
        if(!nova_midi_is_open()){ if(!nova_midi_open()){
            statusBar()->showMessage(nova_midi_num_devices()==0
                ? "No hay ninguna entrada MIDI conectada" : "No se pudo abrir la entrada MIDI",4500); return; } }
        if(nova_midi_count()<=0){ statusBar()->showMessage(
            QString("Entrada MIDI «%1» lista \u00B7 toca algo y pulsa Capturar MIDI").arg(nova_midi_device_name()),5000); return; }
        QVector<NovaMidiEvt> evs(8192);
        int got=nova_midi_snapshot(evs.data(),evs.size(),0.0);
        if(got<=0){ statusBar()->showMessage("Sin eventos MIDI recientes",3500); return; }
        double t0=evs[0].tMs;
        for(int i=got-1;i>0;--i){ if(evs[i].tMs-evs[i-1].tMs>2000.0){   // cortar en el último silencio largo
            QVector<NovaMidiEvt> tail; for(int k=i;k<got;++k) tail.push_back(evs[k]); evs=tail; got=tail.size(); t0=evs[0].tMs; break; } }
        int nn=midiEventsToPiano(evs,got,t0,true);
        if(nn<=0){ statusBar()->showMessage(PianoRoll::active?"No se detectaron notas completas en lo capturado":"Abre el Editor (piano roll) para recibir las notas",3500); return; }
        if(QStackedWidget*s=findChild<QStackedWidget*>("editorStack")) s->setCurrentIndex(1);
        if(QTabWidget*tw=findChild<QTabWidget*>()) tw->setCurrentIndex(1);
        statusBar()->showMessage(QString("Capturadas %1 notas MIDI \u2192 piano roll").arg(nn),5000);
    }
    // Convierte una lista de eventos MIDI (desde t0 ms) en notas del piano roll. Devuelve cuántas.
    int midiEventsToPiano(const QVector<NovaMidiEvt>& evs, int got, double t0, bool replace){
        double bpm=proj.bpm>0?proj.bpm:120;
        auto ms2beat=[&](double ms){ return (ms-t0)/1000.0*bpm/60.0; };
        struct Open{ int pitch; double startBeat; int vel; int ch; float bend; };
        QVector<Open> open; QVector<PianoRoll::CapNote> out;
        for(int i=0;i<got;++i){ unsigned char st=evs[i].status, hi=st&0xF0; int ch=st&0x0F;
            int d1=evs[i].data1, d2=evs[i].data2; double b=ms2beat(evs[i].tMs);
            if(hi==0x90 && d2>0) open.push_back({d1,b,d2,ch,0.0f});
            else if(hi==0x80 || (hi==0x90 && d2==0)){
                for(int k=open.size()-1;k>=0;--k) if(open[k].pitch==d1){
                    PianoRoll::CapNote cn{open[k].pitch,open[k].startBeat,qMax(0.0625,b-open[k].startBeat),open[k].vel};
                    cn.bend=open[k].bend; out.push_back(cn); open.remove(k); break; } }
            else if(hi==0xE0){ float bendSemi=(((d2<<7)|d1)-8192)/8192.0f*2.0f;   // MPE: ±2 semitonos
                for(Open&o:open) if(o.ch==ch) o.bend=bendSemi; } }
        for(const Open&o:open){ PianoRoll::CapNote cn{o.pitch,o.startBeat,0.25,o.vel}; cn.bend=o.bend; out.push_back(cn); }
        if(out.isEmpty() || !PianoRoll::active) return 0;
        std::sort(out.begin(),out.end(),[](const PianoRoll::CapNote&a,const PianoRoll::CapNote&b){ return a.startBeat<b.startBeat; });
        PianoRoll::active->loadCaptured(out,replace);
        return out.size();
    }
    // Encuentra el instrumento VST3 de una pista del modelo (para sonar en vivo al grabar).
    NovaVst3* novaInstrumentForModelTrack(int mt){
        for(int d=0; d<16; ++d){ NovaVst3* v=novaLiveVst3At(mt,d); if(v && nova_vst3_is_instrument(v)) return v; }
        return nullptr;
    }
    // Convierte eventos MIDI capturados en notas de CLIP (para crear un clip grabado).
    QVector<ClipNote> midiEventsToClipNotes(const QVector<NovaMidiEvt>& evs, int got, double t0){
        double bpm=proj.bpm>0?proj.bpm:120;
        auto ms2beat=[&](double ms){ double b=(ms-t0)/1000.0*bpm/60.0; return b<0?0:b; };
        struct Open{ int pitch; double startBeat; int vel; int ch; float bend; };
        QVector<Open> open; QVector<ClipNote> out;
        for(int i=0;i<got;++i){ unsigned char st=evs[i].status, hi=st&0xF0; int ch=st&0x0F;
            int d1=evs[i].data1, d2=evs[i].data2; double b=ms2beat(evs[i].tMs);
            if(hi==0x90 && d2>0) open.push_back({d1,b,d2,ch,0.0f});
            else if(hi==0x80 || (hi==0x90 && d2==0)){
                for(int k=open.size()-1;k>=0;--k) if(open[k].pitch==d1){
                    ClipNote cn; cn.pitch=open[k].pitch; cn.start=open[k].startBeat;
                    cn.len=qMax(0.0625, b-open[k].startBeat); cn.vel=open[k].vel; cn.bend=open[k].bend;
                    out.push_back(cn); open.remove(k); break; } }
            else if(hi==0xE0){ float bendSemi=(((d2<<7)|d1)-8192)/8192.0f*2.0f;
                for(Open&o:open) if(o.ch==ch) o.bend=bendSemi; } }
        for(const Open&o:open){ ClipNote cn; cn.pitch=o.pitch; cn.start=o.startBeat; cn.len=0.25; cn.vel=o.vel; cn.bend=o.bend; out.push_back(cn); }
        std::sort(out.begin(),out.end(),[](const ClipNote&a,const ClipNote&b){ return a.start<b.start; });
        return out;
    }
    // Aplica un CC MIDI a su destino mapeado (kind: 0=master,1=vol pista,2=pan pista,3=play/stop)
    void applyMidiCC(int kind,int idx,float v){
        switch(kind){
            case 0: if(g_engine) nova_set_master_gain(g_engine, v); break;
            case 1: if(g_engine){ nova_track_gain(g_engine,idx,v);
                int e=0; for(int i=0;i<proj.tracks.size();++i){ if(proj.tracks[i].isGroup)continue; if(e==idx){ proj.tracks[i].volume=v; break; } e++; } } break;
            case 2: if(g_engine) nova_track_pan(g_engine,idx,v); break;
            case 3: if(m_tr){ bool want=v>0.5f; if(want!=m_tr->playing) m_tr->togglePlay(); } break;
        }
    }
    // Procesa los CC MIDI nuevos: aprende (si armado) o aplica según el mapa. Lo llama el timer.
    void pollMidiCC(){
        if(!nova_midi_is_open()) return;
        if(m_midiPollMs<1){ m_midiPollMs=nova_midi_now_ms(); return; }   // no reprocesar lo anterior a abrir
        QVector<NovaMidiEvt> evs(1024);
        int got=nova_midi_snapshot(evs.data(),evs.size(), m_midiPollMs);
        for(int i=0;i<got;++i){ if((evs[i].status&0xF0)!=0xB0) continue;   // solo Control Change
            if(evs[i].tMs<=m_midiPollMs) continue; m_midiPollMs=evs[i].tMs;
            int cc=evs[i].data1; float v=evs[i].data2/127.0f;
            if(m_learnKind>=0){ m_midiMap[cc]=qMakePair(m_learnKind,m_learnIdx);
                statusBar()->showMessage(QString("CC %1 aprendido").arg(cc),3000); m_learnKind=-1; m_learnIdx=-1; continue; }
            if(m_midiMap.contains(cc)){ auto t=m_midiMap[cc]; applyMidiCC(t.first,t.second,v); } }
    }
    void showMidiMap(){
        if(!nova_midi_is_open()) nova_midi_open();
        QDialog d(this); d.setWindowTitle("Control remoto MIDI (MIDI learn)"); d.setMinimumWidth(420);
        QVBoxLayout*v=new QVBoxLayout(&d);
        QLabel*info=new QLabel(nova_midi_is_open()
            ? QString("Entrada: «%1». Pulsa \"Aprender\" en un destino y mueve un mando de tu controlador.").arg(nova_midi_device_name())
            : "No hay entrada MIDI conectada. Conecta tu controlador y reabre este diálogo.");
        info->setWordWrap(true); info->setStyleSheet("color:#9a9a9a;"); v->addWidget(info);
        // destinos: master, vol/pan de cada pista no-grupo, play/stop
        struct Tgt{ QString name; int kind; int idx; };
        QVector<Tgt> tgts; tgts.push_back({"Volumen Master",0,0});
        { int e=0; for(int i=0;i<proj.tracks.size();++i){ if(proj.tracks[i].isGroup)continue;
            tgts.push_back({QString("Volumen · %1").arg(proj.tracks[i].name),1,e});
            tgts.push_back({QString("Pan · %1").arg(proj.tracks[i].name),2,e}); e++; } }
        tgts.push_back({"Reproducir/Parar",3,0});
        QTableWidget*tb=new QTableWidget(tgts.size(),3,&d); tb->setHorizontalHeaderLabels({"Destino","CC asignado","Aprender"});
        tb->horizontalHeader()->setStretchLastSection(true);
        auto ccOf=[&](int kind,int idx)->int{ for(auto it=m_midiMap.begin();it!=m_midiMap.end();++it) if(it.value().first==kind&&it.value().second==idx) return it.key(); return -1; };
        for(int r=0;r<tgts.size();++r){ tb->setItem(r,0,new QTableWidgetItem(tgts[r].name));
            int cc=ccOf(tgts[r].kind,tgts[r].idx);
            tb->setItem(r,1,new QTableWidgetItem(cc>=0?QString("CC %1").arg(cc):"—"));
            QPushButton*lb=new QPushButton("Aprender"); tb->setCellWidget(r,2,lb);
            int kind=tgts[r].kind, idx=tgts[r].idx, row=r;
            connect(lb,&QPushButton::clicked,[this,kind,idx,row,tb]{ m_learnKind=kind; m_learnIdx=idx;
                tb->item(row,1)->setText("mueve un mando…"); statusBar()->showMessage("Aprendiendo: mueve un mando de tu controlador MIDI",4000); }); }
        v->addWidget(tb);
        QHBoxLayout*hb=new QHBoxLayout();
        QPushButton*clr=new QPushButton("Borrar todas"); QPushButton*ok=new QPushButton("Cerrar");
        connect(clr,&QPushButton::clicked,[this,tb]{ m_midiMap.clear(); for(int r=0;r<tb->rowCount();++r) tb->item(r,1)->setText("—"); });
        connect(ok,&QPushButton::clicked,&d,&QDialog::accept);
        hb->addWidget(clr); hb->addStretch(); hb->addWidget(ok); v->addLayout(hb);
        d.exec(); m_learnKind=-1; m_learnIdx=-1;
    }
    // AUDIO → MIDI (monofónico, por autocorrelación): detecta el tono del clip/toma
    // seleccionado a lo largo del tiempo y lo vuelca como notas al piano roll.
    void audioToMidi(){
        const QVector<float>* src=nullptr; int ch=2;
        if(m_arr){ if(Clip*c=m_arr->selClipPtr()) if(!c->pcm.isEmpty()){ src=&c->pcm; ch=c->pcmCh; } }
        if(!src){ for(const Track&t:proj.tracks){ if(t.hasTakes) for(const Take&tk:t.takes) if(!tk.pcm.isEmpty()){ src=&tk.pcm; ch=tk.pcmCh; break; } if(src)break; } }
        if(!src || src->isEmpty()){ statusBar()->showMessage("Selecciona un clip con audio (o graba/congela una pista) para transcribir a MIDI",4500); return; }
        int ns=src->size()/qMax(1,ch); double sr=48000.0, bpm=proj.bpm>0?proj.bpm:120;
        QVector<float> mono(ns); for(int i=0;i<ns;i++){ float s=0; for(int c=0;c<ch;c++) s+=(*src)[(qint64)i*ch+c]; mono[i]=s/ch; }
        const int W=2048, H=1024;
        struct Fr{ int pitch; }; QVector<Fr> fr;
        int minLag=(int)(sr/1000.0), maxLag=(int)(sr/80.0); if(maxLag>W-1)maxLag=W-1;
        for(int p=0;p+W<=ns;p+=H){
            float rms=0; for(int i=0;i<W;i++){ float v=mono[p+i]; rms+=v*v; } rms=std::sqrt(rms/W);
            int pitch=-1;
            if(rms>0.01f){ float best=0; int bestLag=0;
                for(int lag=minLag; lag<=maxLag; ++lag){ float s=0; for(int i=0;i<W-lag;i++) s+=mono[p+i]*mono[p+i+lag];
                    if(s>best){ best=s; bestLag=lag; } }
                if(bestLag>0){ double f=sr/bestLag; int m=(int)qRound(69.0+12.0*std::log2(f/440.0)); if(m>=24&&m<=108) pitch=m; } }
            fr.push_back({pitch});
        }
        double secPerFrame=H/sr; QVector<PianoRoll::CapNote> out;
        int i=0; while(i<fr.size()){ if(fr[i].pitch<0){ i++; continue; }
            int pit=fr[i].pitch, j=i; while(j<fr.size() && fr[j].pitch==pit) j++;
            double t0=i*secPerFrame, t1=j*secPerFrame;
            if(t1-t0 >= 0.04){   // descartar destellos < 40 ms
                out.push_back({pit, t0*bpm/60.0, qMax(0.0625,(t1-t0)*bpm/60.0), 100}); }
            i=j; }
        if(out.isEmpty()){ statusBar()->showMessage("No se detectó un tono claro (audio percusivo o muy silencioso)",4000); return; }
        if(!PianoRoll::active){ statusBar()->showMessage("Abre el Editor (piano roll) para recibir las notas",3500); return; }
        PianoRoll::active->loadCaptured(out,true);
        if(QStackedWidget*s=findChild<QStackedWidget*>("editorStack")) s->setCurrentIndex(1);
        if(QTabWidget*tw=findChild<QTabWidget*>()) tw->setCurrentIndex(1);
        statusBar()->showMessage(QString("Transcrito audio\u2192MIDI: %1 notas (monofónico)").arg(out.size()),5000);
    }
    // GRABAR SESIÓN → ARREGLO: vuelca los clips de sesión en reproducción al arreglo
    // como clips de audio reales (tiled sobre varios compases desde el inicio).
    void sessionToArrangement(){
        if(novaSessionCells().isEmpty()){ statusBar()->showMessage("Lanza clips en el Lanzador antes de volcarlos al arreglo",4000); return; }
        pushUndo();
        double barLen = proj.tsNum>0?proj.tsNum:4;
        double span = 8*barLen;   // 8 compases
        int added=0;
        for(auto it=novaSessionCells().begin(); it!=novaSessionCells().end(); ++it){
            int mi=it.key(); if(mi<0||mi>=proj.tracks.size()) continue;
            const SessAudio& sa=it.value(); if(sa.pcm.isEmpty()) continue;
            double seg = sa.lenBeat>0?sa.lenBeat:4; if(seg<0.25) seg=0.25;
            for(double s=0; s<span; s+=seg){
                Clip c; c.name="Sesión"; c.startBeat=s; c.lenBeat=seg;
                c.pcm=sa.pcm; c.pcmCh=sa.ch; c.color=proj.tracks[mi].edge;
                proj.tracks[mi].clips.push_back(c); added++;
            }
        }
        refreshProj(); needEngineRebuild=true; dirty=true;
        if(QStackedWidget*st=findChild<QStackedWidget*>("mainStack")) st->setCurrentIndex(1);   // ir al Panel
        statusBar()->showMessage(QString("Sesión volcada al arreglo (%1 clips)").arg(added),5000);
    }
    // Crea UNA toma (carril de comping) a partir de un trozo de PCM capturado (a 48 kHz).
    // Devuelve el índice de la nueva toma, o -1.
    int addRecordedTake(int trackIdx, const float* pcm, qint64 nframes, int ch, double startBeat, double lenBeats){
        if(trackIdx<0||trackIdx>=proj.tracks.size()||!pcm||nframes<=0||ch<=0) return -1;
        Track& T=proj.tracks[trackIdx];
        int NB=qBound(32,(int)(nframes/256),2000); QVector<float> pk(NB,0.f);
        for(qint64 i=0;i<nframes;i++){ float v=std::fabs(pcm[i*ch]); int b=(int)qMin((qint64)NB-1,i*NB/nframes); if(v>pk[b])pk[b]=v; }
        float mx=1e-4f; for(float v:pk)mx=qMax(mx,v); for(float&v:pk)v/=mx;
        Take tk; tk.name=QString("%1 toma %2").arg(T.name).arg(T.takes.size()+1);
        tk.color=QColor(0xd0,0x6a,0x3a); tk.peaks=pk; tk.pcmCh=ch;
        tk.startBeat=startBeat; tk.lenBeat=qMax(0.25,lenBeats);
        tk.pcm.resize((int)(nframes*ch)); for(qint64 i=0;i<nframes*ch;i++) tk.pcm[(int)i]=pcm[i];
        T.takes.push_back(tk);
        return T.takes.size()-1;
    }
    // Crea un CLIP normal de audio (grabación por pista, sin comping) desde PCM capturado.
    void addRecordedClip(int trackIdx, const float* pcm, qint64 nframes, int ch, double startBeat, double lenBeats){
        if(trackIdx<0||trackIdx>=proj.tracks.size()||!pcm||nframes<=0||ch<=0) return;
        Track& T=proj.tracks[trackIdx];
        int NB=qBound(32,(int)(nframes/256),2000); QVector<float> pk(NB,0.f);
        for(qint64 i=0;i<nframes;i++){ float v=std::fabs(pcm[i*ch]); int b=(int)qMin((qint64)NB-1,i*NB/nframes); if(v>pk[b])pk[b]=v; }
        float mx=1e-4f; for(float v:pk)mx=qMax(mx,v); for(float&v:pk)v/=mx;
        Clip c; c.name=QString("%1 grab").arg(T.name); c.startBeat=startBeat; c.lenBeat=qMax(0.25,lenBeats);
        c.pcm.resize((int)(nframes*ch)); for(qint64 i=0;i<nframes*ch;i++) c.pcm[(int)i]=pcm[i];
        c.pcmCh=ch; c.peaks=pk; c.srcBeat=0; c.srcLen=qMax(0.25,lenBeats); c.color=T.edge.isValid()?T.edge:QColor(0x4a,0xa8,0x9a);
        T.clips.push_back(c);
    }
    // Alterna grabacion por la entrada de audio. Graba en la pista seleccionada
    // (o la primera no-grupo) desde el cabezal; al parar crea un clip con el audio.
    void toggleRecord(){
        if(!m_tr) return;
        if(!m_tr->recording){
            // Destino de grabación: PRIORIZA la pista ARMADA (punto rojo ●). Así, para hacer
            // "resample" de un instrumento a un audio, armas la pista de audio (con entrada
            // Resample o que reciba el ruteo) y graba AHÍ, aunque tengas seleccionado el
            // instrumento. Si no hay ninguna armada, usa la pista seleccionada.
            // --- GRABACIÓN MULTIPISTA: si hay VARIAS pistas de AUDIO armadas, graba en todas a la vez
            //     (captura interna: cada pista graba su audio procesado, incluido el bus ruteado). ---
            {
                QVector<int> armedAudio;
                for(int i=0;i<proj.tracks.size();++i)
                    if(proj.tracks[i].armed && !proj.tracks[i].isGroup && proj.tracks[i].kind!=TrackKind::Instrument)
                        armedAudio.push_back(i);
                if(armedAudio.size()>=2 && g_engine){
                    m_multiRecTracks=armedAudio;
                    // AUTO-RUTEO: si las pistas armadas no tienen ruteo propio y hay un instrumento
                    // MULTISALIDA, asigna a cada pista una salida sucesiva de ese instrumento, para que
                    // cada una grabe SOLO el sonido de SU salida (Maschine salida 1 -> pista 1, etc.).
                    {
                        int instMi=-1, nb=0;
                        for(int i=0;i<proj.tracks.size();++i){ int c=novaTrackOutBusCount(i); if(c>1){ instMi=i; nb=c; break; } }
                        bool anyRouted=false; for(int mi:armedAudio) if(proj.tracks[mi].busSrcTrackMi>=0) anyRouted=true;
                        if(instMi>=0 && !anyRouted){
                            int b=0; for(int mi:armedAudio){ if(b>=nb) break;
                                proj.tracks[mi].busSrcTrackMi=instMi; proj.tracks[mi].busSrcIdx=b;
                                proj.tracks[mi].inputSrc=QString("%1 · salida %2").arg(proj.tracks[instMi].name).arg(b+1); b++; }
                            needEngineRebuild=true; rebuildEngineFromProject();   // aplica el ruteo antes de grabar
                            statusBar()->showMessage(QString("Auto-ruteo: cada pista armada recibe una salida de «%1»").arg(proj.tracks[instMi].name),3000);
                        }
                    }
                    bool loopActive = m_arr && m_arr->getLoopOn() && m_arr->getLoopB()>m_arr->getLoopA();
                    if(!loopActive && m_arr) nova_set_pos_beat(g_engine, m_arr->playhead());
                    m_tr->startPlay();
                    m_multiRecStartBeat = nova_get_pos_beat(g_engine);
                    // arma la captura de todas las pistas (índices de MOTOR)
                    bool first=true;
                    for(int mi:armedAudio){ int ei=novaModelToEng(mi); if(ei<0) continue;
                        if(first){ nova_capture_start(g_engine, ei); first=false; } else nova_capture_add(g_engine, ei); }
                    m_tr->recording=true;
                    if(g_arranger) g_arranger->setRecording(true, armedAudio.first(), m_multiRecStartBeat);
                    statusBar()->showMessage(QString("\u25CF Grabando en %1 pistas a la vez \u00B7 pulsa Grabar otra vez para parar").arg(armedAudio.size()),0);
                    return;
                }
            }
            recTarget = -1;
            for(int i=0;i<proj.tracks.size();++i) if(proj.tracks[i].armed && !proj.tracks[i].isGroup){ recTarget=i; break; }
            if(recTarget<0) recTarget = m_arr? m_arr->selectedTrack() : -1;
            if(recTarget<0 || recTarget>=proj.tracks.size() || proj.tracks[recTarget].isGroup){
                recTarget=-1; for(int i=0;i<proj.tracks.size();++i) if(!proj.tracks[i].isGroup){ recTarget=i; break; }
            }
            if(recTarget<0){ statusBar()->showMessage("No hay pista donde grabar",3000); return; }
            // --- GRABACIÓN MIDI: si la pista destino es de instrumento, graba el MIDI tocado
            //     (no audio). Marca el inicio y arranca; al parar se vuelca al piano roll. ---
            if(proj.tracks[recTarget].kind==TrackKind::Instrument){
                if(!nova_midi_is_open()) nova_midi_open();
                m_midiRecording=true; m_midiRecStartMs=nova_midi_now_ms();
                m_midiRecStartBeat = g_engine? nova_get_pos_beat(g_engine):0.0;   // beat de inicio del clip
                // Que el instrumento SUENE mientras grabo: enruto el teclado a su instrumento VST3.
                if(NovaVst3* iv = novaInstrumentForModelTrack(recTarget)) novaLiveInstVst3().store(iv, std::memory_order_relaxed);
                m_tr->recording=true; m_tr->startPlay();
                if(g_arranger) g_arranger->setRecording(true, recTarget, m_midiRecStartBeat);
                statusBar()->showMessage(nova_midi_is_open()
                    ? QString("\u25CF Grabando MIDI en \u00AB%1\u00BB \u00B7 toca el teclado y pulsa Grabar otra vez").arg(proj.tracks[recTarget].name)
                    : "\u25CF Grabando (sin entrada MIDI conectada: no entrarán notas)",0);
                return;
            }
            // EMPEZAR EN LA BARRA AMARILLA (playhead): la grabación arranca donde esté el
            // cabezal de la línea de tiempo, en cualquier pista. Así puedes grabar una o varias
            // veces en la misma pista a distintas posiciones, no solo desde el principio.
            // (Salvo que haya PUNCH o BUCLE activo, que fijan su propio punto de entrada.)
            {
                bool loopActive = m_arr && m_arr->getLoopOn() && m_arr->getLoopB()>m_arr->getLoopA();
                if(!loopActive && m_arr && g_engine) nova_set_pos_beat(g_engine, m_arr->playhead());
            }
            // IMPORTANTE: arrancar la reproduccion PRIMERO. startPlay() puede
            // reconstruir el motor y reiniciar el stream ASIO (salida+entrada van
            // por el mismo stream); si armamos la captura antes, ese reinicio la
            // borraria. Armamos la captura DESPUES, sobre el stream ya estable.
            m_tr->startPlay();
            // ¿grabación INTERNA (resample/bounce)? Si otra pista enruta hacia ésta, o su entrada
            // es "Resample", capturamos el audio YA PROCESADO de la pista (incluye lo ruteado),
            // en vez de la entrada física (que daría ruido/silencio).
            m_recInternal = wantInternalRec(recTarget);
            QString diag;
            if(m_recInternal) diag=QString(" \u00B7 interno (resample)");
            else if(g_backend==1){ int ins=nova_asio_inputs();
                diag=QString(" \u00B7 ASIO entradas=%1").arg(ins);
                if(ins<1) diag+=" \u26A0 sin entradas: abre el Panel de control ASIO y activa Input 1-2"; }
            bool usePunch = m_punch && m_arr && m_arr->getLoopOn() && m_arr->getLoopB()>m_arr->getLoopA();
            if(usePunch){
                // --- PUNCH IN/OUT (como Ableton): graba SOLO dentro de la region de bucle.
                //     Entra en loopA y se corta sola en loopB. ---
                double la=m_arr->getLoopA(), lb=m_arr->getLoopB();
                if(g_engine) nova_set_pos_beat(g_engine, la);
                recStartBeat=la; m_punchStopBeat=lb;
                if(!novaArmCapture()){ if(g_engine) nova_stop(g_engine); m_tr->playing=false; m_punchStopBeat=-1;
                    statusBar()->showMessage("No se pudo abrir la entrada de audio",4000); return; }
                m_tr->recording=true;
                if(g_arranger) g_arranger->setRecording(true, recTarget, recStartBeat);
                statusBar()->showMessage(QString("\u25CF Punch: grabando bucle [%1\u2013%2] en \u00AB%3\u00BB%4")
                    .arg(la,0,'f',1).arg(lb,0,'f',1).arg(proj.tracks[recTarget].name).arg(diag),0);
            } else if(m_countIn){
                // --- CUENTA ATRAS de 1 compas (como Ableton): suena el metronomo y la
                //     captura se arma al llegar al compas siguiente. ---
                if(g_engine) nova_set_metro(g_engine,1);
                double now = g_engine? nova_get_pos_beat(g_engine):0.0;
                double bar = proj.tsNum>0?proj.tsNum:4;
                recStartBeat = now + bar;
                m_tr->recording=true;
                if(g_arranger) g_arranger->setRecording(true, recTarget, recStartBeat);
                statusBar()->showMessage("Cuenta atr\u00E1s\u2026 (1 comp\u00E1s) antes de grabar",0);
                int barMs=(int)(bar*60000.0/(proj.bpm>0?proj.bpm:120));
                QTimer::singleShot(barMs, this, [this,diag]{
                    if(!m_tr->recording) return;   // cancelado durante la cuenta
                    if(!novaArmCapture()){ if(g_engine) nova_stop(g_engine); m_tr->playing=false; m_tr->recording=false;
                        if(g_arranger) g_arranger->setRecording(false,-1,0);
                        statusBar()->showMessage("No se pudo abrir la entrada de audio",4000); return; }
                    statusBar()->showMessage(QString("\u25CF Grabando en \u00AB%1\u00BB%2").arg(proj.tracks[recTarget].name).arg(diag),0);
                });
            } else {
                // COMPING: si hay BUCLE activo, empieza en loopA para que las pasadas cuadren
                bool loopRec = m_arr && m_arr->getLoopOn() && m_arr->getLoopB()>m_arr->getLoopA();
                if(loopRec){ recStartBeat=m_arr->getLoopA(); if(g_engine) nova_set_pos_beat(g_engine, recStartBeat); }
                else recStartBeat = g_engine? nova_get_pos_beat(g_engine) : 0.0;
                if(!novaArmCapture()){ if(g_engine) nova_stop(g_engine); m_tr->playing=false; statusBar()->showMessage("No se pudo abrir la entrada de audio",4000); return; }
                m_tr->recording=true;
                if(g_arranger) g_arranger->setRecording(true, recTarget, recStartBeat);   // feedback en vivo en el carril
                statusBar()->showMessage(loopRec
                    ? QString("\u25CF Grabando con BUCLE en \u00AB%1\u00BB%2 \u00B7 cada pasada ser\u00E1 una toma \u00B7 Grabar otra vez para parar").arg(proj.tracks[recTarget].name).arg(diag)
                    : QString("\u25CF Grabando en \u00AB%1\u00BB%2 (pulsa Grabar otra vez para parar)").arg(proj.tracks[recTarget].name).arg(diag),0);
            }
        } else if(!m_multiRecTracks.isEmpty()){
            // --- parar GRABACIÓN MULTIPISTA: crea un clip de audio por cada pista capturada ---
            m_tr->recording=false;
            if(g_arranger) g_arranger->setRecording(false,-1,0);
            if(g_engine) nova_stop(g_engine); m_tr->playing=false;
            pushUndo();
            double bpm=proj.bpm>0?proj.bpm:120;
            int nslots = g_engine? nova_capture_count(g_engine):0;
            int made=0;
            for(int s=0;s<nslots;s++){
                int ei = nova_capture_slot_track(g_engine, s);
                float* pcm=nullptr; int frames=0, ch=2;
                if(!nova_capture_take(g_engine, s, &pcm, &frames, &ch) || !pcm || frames<=0){ if(pcm) free(pcm); continue; }
                // índice de MOTOR -> índice de MODELO
                int mi=-1,e2=0; for(int k=0;k<proj.tracks.size();++k){ if(proj.tracks[k].isGroup) continue; if(e2==ei){ mi=k; break; } e2++; }
                if(mi<0){ free(pcm); continue; }
                // compensación de latencia (como en la grabación normal)
                float* p=pcm; int fr=frames;
                { qint64 comp=((qint64)g_recCompMs*48000)/1000; if(comp>0 && comp<(qint64)fr){ p+=comp*ch; fr-=(int)comp; } }
                double lenBeats=fr/48000.0*bpm/60.0; if(lenBeats<0.1){ free(pcm); continue; }
                Clip c; c.name=QString("Grab %1").arg(QTime::currentTime().toString("mm:ss"));
                c.startBeat=m_multiRecStartBeat; c.lenBeat=lenBeats; c.pcmCh=ch; c.srcLen=lenBeats;
                c.pcm.resize((qint64)fr*ch); for(qint64 i=0;i<(qint64)fr*ch;i++) c.pcm[i]=p[i];
                novaComputeClipPeaks(c);
                proj.tracks[mi].clips.push_back(c);
                free(pcm); made++;
            }
            if(g_engine) nova_capture_reset(g_engine);
            m_multiRecTracks.clear();
            refreshProj(); needEngineRebuild=true; rebuildEngineFromProject(); dirty=true;
            if(g_arranger) g_arranger->update();
            statusBar()->showMessage(QString("Grabadas %1 pistas a la vez").arg(made),5000);
        } else if(m_midiRecording){
            // --- parar GRABACIÓN MIDI: volcar lo tocado durante la grabación al piano roll ---
            m_midiRecording=false; m_tr->recording=false;
            if(g_arranger) g_arranger->setRecording(false,-1,0);
            if(g_engine) nova_stop(g_engine); m_tr->playing=false;
            QVector<NovaMidiEvt> evs(8192);
            int got=nova_midi_snapshot(evs.data(),evs.size(), m_midiRecStartMs);   // solo lo tocado durante la grabación
            QVector<ClipNote> cnotes = midiEventsToClipNotes(evs, got, m_midiRecStartMs);
            if(!cnotes.isEmpty() && recTarget>=0 && recTarget<proj.tracks.size()){
                // --- CREAR EL CLIP MIDI grabado en la pista (como el audio) ---
                pushUndo();
                double maxEnd=0; for(const ClipNote& n:cnotes) maxEnd=qMax(maxEnd, n.start+n.len);
                double bar = proj.tsNum>0?proj.tsNum:4;
                Clip c; c.name=proj.tracks[recTarget].name;
                c.startBeat=m_midiRecStartBeat;
                c.lenBeat=qMax(bar, std::ceil(maxEnd));   // al menos un compás, redondeado
                c.notes=cnotes;
                proj.tracks[recTarget].clips.push_back(c);
                refreshProj(); needEngineRebuild=true; rebuildEngineFromProject(); dirty=true;
                if(PianoRoll::active && !proj.tracks[recTarget].clips.isEmpty())
                    PianoRoll::active->loadFrom(&proj.tracks[recTarget].clips.last());   // abrir el clip en el piano roll
                if(QStackedWidget*s=findChild<QStackedWidget*>("editorStack")) s->setCurrentIndex(1);
                if(QTabWidget*tw=findChild<QTabWidget*>()) tw->setCurrentIndex(1);
                if(g_arranger) g_arranger->update();
                statusBar()->showMessage(QString("Grabado clip con %1 notas en \u00AB%2\u00BB").arg(cnotes.size()).arg(proj.tracks[recTarget].name),5000);
            }
            else statusBar()->showMessage(nova_midi_is_open()?"No entró ninguna nota MIDI durante la grabación":"No hay entrada MIDI conectada",4000);
        } else {
            float* pcm=nullptr; int frames=0, ch=2;
            bool wasInternal=m_recInternal; m_recInternal=false;
            if(wasInternal && g_engine) nova_capture_stop(g_engine,&pcm,&frames,&ch);
            else novaRecStop(&pcm,&frames,&ch);
            m_tr->recording=false; m_punchStopBeat=-1;
            if(g_arranger) g_arranger->setRecording(false,-1,0);
            if(g_engine) nova_stop(g_engine); m_tr->playing=false;
            if(pcm && frames>0){
                pushUndo();
                double bpm=proj.bpm>0?proj.bpm:120;
                // --- el audio capturado puede venir a un SR distinto de 48000 (el del motor):
                //     lo reajustamos a 48000 para que cuadre EXACTO con la rejilla de compases. ---
                int capSR = wasInternal? 48000 : ((g_recBackend==1)? g_asioRealSR : 48000);   // interno ya va a SR del motor
                float* rpcm = pcm; int rframes = frames; bool freeR=false;
                if(capSR>0 && capSR!=48000){ int of=0; float* t=novaResample(pcm,frames,ch,capSR,48000,&of);
                    if(t && of>0){ rpcm=t; rframes=of; freeR=true; } }
                // --- COMPENSACIÓN DE LATENCIA ---
                // Lo que tocas se captura tarde (latencia de la interfaz + lo que tardas en
                // reaccionar al claqueo). Descartamos los primeros 'comp' frames para adelantar
                // TODO lo grabado y que caiga en la rejilla/onda. Ajustable en Opciones.
                float* rbase = rpcm;   // base real para liberar (tras el resample)
                { qint64 comp=((qint64)g_recCompMs*48000)/1000;
                  if(comp>0 && comp < (qint64)rframes){ rpcm += comp*ch; rframes -= (int)comp; } }
                double lenBeats=rframes/48000.0*bpm/60.0;
                double fpb=48000.0*60.0/bpm;   // frames por beat a 48k
                // --- COMPING estilo Ableton/Live 11 ---
                // Con BUCLE activo, la grabación se parte en UN CARRIL POR PASADA del bucle
                // (grabas varias veces sobre la misma sección sin parar). Sin bucle, una sola toma.
                Track& T = proj.tracks[recTarget];
                bool loopRec = m_arr && m_arr->getLoopOn() && m_arr->getLoopB()>m_arr->getLoopA();
                int nTakes=0; double statSecs=lenBeats*60.0/bpm;
                if(loopRec){
                    double la=m_arr->getLoopA(), lb=m_arr->getLoopB(), loopLen=lb-la;
                    qint64 fpp=(qint64)(loopLen*fpb); if(fpp<1) fpp=rframes;   // frames por pasada
                    qint64 pos=0; int lastFull=-1;
                    while(pos < rframes){
                        qint64 n = qMin(fpp, (qint64)rframes-pos);
                        double passLen = (double)n/48000.0*bpm/60.0;
                        if(passLen < 0.1) break;                               // descarta cola insignificante
                        // ¿pasada MUDA? (no tocaste nada en esa vuelta) -> no crear carril vacío
                        float pk=0; const float* pp=rpcm+pos*ch; qint64 ns=n*ch;
                        for(qint64 i=0;i<ns;i++){ float a=fabsf(pp[i]); if(a>pk)pk=a; }
                        if(pk < 0.004f){ pos += fpp; continue; }               // ~ -48 dBFS: pasada sin nada
                        double takeLen = (n>=fpp)? loopLen : passLen;          // pasada completa = longitud del bucle
                        int ti=addRecordedTake(recTarget, rpcm+pos*ch, n, ch, la, takeLen);
                        if(ti>=0){ nTakes++; if(n>=fpp) lastFull=ti; }
                        pos += fpp;
                    }
                    // el comp usa la última pasada COMPLETA (no la cola parcial)
                    if(nTakes>0){ int use=(lastFull>=0)?lastFull:(int)T.takes.size()-1; T.setComp(la, lb, use); }
                } else {
                    // SIN bucle: grabación normal POR PISTA -> un clip (no comping)
                    addRecordedClip(recTarget, rpcm, rframes, ch, recStartBeat, qMax(0.25,lenBeats));
                }
                if(freeR) free(rbase);
                if(loopRec && nTakes>0){ T.hasTakes=true; T.takesShown=true; }
                if(g_arranger) g_arranger->recomputeGroupCounts();
                free(pcm); refreshProj(); needEngineRebuild=true;
                statusBar()->showMessage(loopRec
                    ? QString("Grabadas %1 tomas (comping) en \u00AB%2\u00BB \u00B7 arrastra sobre los carriles para elegir lo mejor de cada una").arg(nTakes).arg(T.name)
                    : QString("Grabado clip en \u00AB%1\u00BB (%2 s) \u00B7 sin bucle = grabación por pista").arg(T.name).arg(statSecs,0,'f',1),5000);
            } else { if(pcm) free(pcm);
                QString why = (g_backend==1)
                    ? QString("Grabaci\u00F3n vac\u00EDa \u00B7 ASIO entradas=%1 \u00B7 revisa el Panel de control ASIO y que entra se\u00F1al por Input 1-2").arg(nova_asio_inputs())
                    : QString("Grabaci\u00F3n vac\u00EDa \u00B7 backend MME: comprueba el dispositivo de entrada por defecto de Windows");
                statusBar()->showMessage(why,6000); }
        }
    }
private:
    // Reconstruye el motor desde el arreglo actual (para que suene lo que ves).
    // nova_audio_stop() une el hilo de audio, asi que destruir/crear es seguro.
    void rebuildEngineFromProject(){
        NovaProgressScope _prog("Reconstruyendo motor\u2026");   // barra de progreso durante la recarga de plugins
        bool wasPlaying = m_tr && m_tr->playing;
        double keepBeat = g_engine ? nova_get_pos_beat(g_engine) : 0.0;   // PRESERVA la posición (barra amarilla)
        novaOutStop();
        poolChains(m_claps); poolChains(m_groupClaps);   // GUARDA las instancias para reutilizarlas (no las cierra)
        if(g_engine) nova_destroy(g_engine);
        g_engine = nova_create(48000);
        nova_set_live_midi_hook(novaLiveMidiToVst3);   // el teclado en vivo llega al instrumento VST3 armado
        nova_set_seq_cb(novaSeqEmit, nullptr);         // las notas de los clips suenan por el instrumento VST3
        buildFromProject(g_engine, proj, &m_claps, &m_fxCtx, &m_groupClaps);
        poolCloseLeftovers();                    // cierra solo los plugins que ya no están en el proyecto
        nova_set_pos_beat(g_engine, keepBeat);   // el motor nuevo arranca donde estaba (no en 0)
        nova_live_attach(g_engine);              // el motor nuevo es el que suena en vivo (teclado MIDI)
        novaOutStart(g_engine, 48000);
        if(wasPlaying) nova_play(g_engine);
        needEngineRebuild=false;
        updateLiveInstrument();                  // reaplica el instrumento en vivo tras recrear el motor
    }
    // Ajusta el instrumento que suena en vivo según la pista seleccionada (si es de instrumento).
    void updateLiveInstrument(){
        int sel = m_arr? m_arr->selectedTrack() : -1;
        if(sel<0 || sel>=proj.tracks.size()) return;
        const Track& t = proj.tracks[sel];
        if(t.kind!=TrackKind::Instrument || t.sound.isEmpty()) return;
        nova_live_set_instrument(t.sound.toUtf8().constData(),
            t.iTono,t.iAtaque,t.iLiberacion,t.iPegada,t.iDrive,t.iNivel);
    }
public:
    // --- Guardar el proyecto + el AUDIO de las tomas en WAVs anexos (carpeta "<proyecto>_tomas") ---
    QString m_projPath;   // ruta del .ndaw del proyecto actual (vacío si sin guardar)
    void updateTitle(){
        QString nm = proj.name.isEmpty()? QStringLiteral("Proyecto sin t\u00EDtulo") : proj.name;
        setWindowTitle(QString("NovaDAW3 v%1 \u00B7 %2%3").arg(NOVADAW_VERSION).arg(nm).arg(dirty?" *":""));
    }
    // Guardado estilo Ableton Live: cada proyecto en SU carpeta y con SU nombre,
    // con el audio de las tomas recopilado al lado (como la carpeta de proyecto de Live).
    // Importa un WAV como clip de audio real en una pista (la seleccionada o una nueva).
    void importAudio(const QString& path){
        NovaProgressScope _prog(QString("Importando audio: %1").arg(QFileInfo(path).fileName()));
        int fr=0,ch=0,rate=0; float* d=nova_load_wav(path.toLocal8Bit().constData(),&fr,&ch,&rate);
        if(!d || fr<=0){ if(d)free(d); statusBar()->showMessage("No se pudo leer el audio (por ahora solo WAV): "+QFileInfo(path).fileName(),5000); return; }
        int cc=ch>0?ch:1; int rr=rate>0?rate:48000;
        if(rr!=48000){ int nf=0; float* rs=novaResample(d,fr,cc,rr,48000,&nf); if(rs&&nf>0){ free(d); d=rs; fr=nf; rr=48000; } }
        double bpm=proj.bpm>0?proj.bpm:120;
        double lenBeats=(double)fr/48000.0*bpm/60.0;
        int tgt = m_arr? m_arr->selectedTrack() : -1;
        if(tgt<0||tgt>=proj.tracks.size()||proj.tracks[tgt].isGroup||proj.tracks[tgt].kind!=TrackKind::Audio){
            Track at; at.name=QFileInfo(path).completeBaseName(); at.kind=TrackKind::Audio; at.edge=QColor(0x3a,0x8a,0xd0);
            proj.tracks.push_back(at); tgt=proj.tracks.size()-1; }
        pushUndo();
        Clip c; c.name=QFileInfo(path).fileName(); c.startBeat = m_arr? qMax(0.0,m_arr->playhead()) : 0.0;
        c.lenBeat=qMax(0.25,lenBeats); c.srcBeat=0; c.srcLen=c.lenBeat; c.active=true; c.color=QColor(0x4a,0xa8,0x9a);
        c.pcmCh=cc>2?2:cc; c.pcm.resize((qint64)fr*c.pcmCh);
        for(qint64 i=0;i<fr;i++) for(int k=0;k<c.pcmCh;k++) c.pcm[i*c.pcmCh+k]=d[i*cc+(k<cc?k:0)];
        free(d);
        int NB=qBound(32,(int)(fr/256),3000); c.peaks.resize(NB); c.peaks.fill(0.f);
        for(long i=0;i<fr;i++){ float v=std::fabs(c.pcm[(qint64)i*c.pcmCh]); int b=(int)qMin((qint64)NB-1,(qint64)i*NB/qMax((long)1,(long)fr)); if(v>c.peaks[b])c.peaks[b]=v; }
        float mx=1e-4f; for(float v:c.peaks)mx=qMax(mx,v); for(float&v:c.peaks)v/=mx;
        proj.tracks[tgt].clips.push_back(c);
        refreshProj(); dirty=true; if(m_arr){ m_arr->recomputeGroupCounts(); m_arr->update(); }
        // Reconstruir el motor YA (no solo al pulsar Play) para que la pista nueva exista
        // en el motor y aparezca en el MEZCLADOR con sus envíos/retornos.
        needEngineRebuild=true; rebuildEngineFromProject();
        if(MixerView::instance) MixerView::instance->rebuild();
        statusBar()->showMessage(QString("Audio importado en \u00AB%1\u00BB \u00B7 %2 beats \u00B7 en el mezclador y listo para Play").arg(proj.tracks[tgt].name).arg(c.lenBeat,0,'f',1),5000);
    }
    // Captura el ESTADO de cada plugin vivo (instrumento cargado) en su Device del modelo, para que
    // se guarde con el proyecto. Se llama antes de guardar o de hacer una copia de seguridad.
    void capturePluginStates(){
        if(!g_engine) return;
        for(int mti=0; mti<proj.tracks.size(); ++mti){ Track& t=proj.tracks[mti];
            for(int di=0; di<t.devices.size(); ++di){ Device& d=t.devices[di];
                if(d.pluginClap || d.pluginPath.isEmpty()) continue;
                NovaVst3* v=novaLiveVst3At(mti,di); if(!v) continue;
                int len=0; unsigned char* s=nova_vst3_get_state(v,&len);
                if(s && len>0){ d.state=QByteArray((const char*)s,len); }
                if(s) free(s);
            }
        }
    }
    bool saveProjectTo(const QString& path){
        capturePluginStates();                                  // guarda el instrumento cargado en cada plugin
        QString base=QFileInfo(path).completeBaseName();        // nombre del proyecto (sin .ndaw)
        if(base.isEmpty()) base=QStringLiteral("Proyecto sin t\u00EDtulo");
        QString dir=QFileInfo(path).absolutePath();
        if(QDir(dir).dirName()!=base) dir=dir+"/"+base;          // crea/usa la carpeta <nombre>/
        QDir().mkpath(dir);
        QString ndawPath=dir+"/"+base+".ndaw";
        QString mediaName=base+"_tomas";
        QString mediaDir=dir+"/"+mediaName;
        bool anyPcm=false; for(const Track&t:proj.tracks) for(const Take&tk:t.takes) if(!tk.pcm.isEmpty()){ anyPcm=true; }
        if(anyPcm) QDir().mkpath(mediaDir);
        for(int ti=0;ti<proj.tracks.size();++ti){ Track&t=proj.tracks[ti];
            for(int ki=0;ki<t.takes.size();++ki){ Take&tk=t.takes[ki];
                if(tk.pcm.isEmpty()){ tk.wavFile.clear(); continue; }
                QString fn=QString("toma_%1_%2.wav").arg(ti).arg(ki);
                int ch=qMax(1,tk.pcmCh); int frames=tk.pcm.size()/ch;
                nova_write_wav((mediaDir+"/"+fn).toLocal8Bit().constData(), tk.pcm.constData(), frames, ch, 48000);
                tk.wavFile=mediaName+"/"+fn;   // ruta relativa al .ndaw
            } }
        // --- persistir el AUDIO de los CLIPS (importado/warpeado) como WAV ---
        //     Sin esto, al reabrir el proyecto el clip se quedaba sin audio (sonaba
        //     un relleno, no la guitarra) y el warp, que se hornea en c.pcm, se perdia.
        bool anyClipPcm=false; for(const Track&t:proj.tracks) for(const Clip&c:t.clips) if(!c.pcm.isEmpty()){ anyClipPcm=true; }
        QString audioName=base+"_audio"; QString audioDir=dir+"/"+audioName;
        if(anyClipPcm) QDir().mkpath(audioDir);
        for(int ti=0;ti<proj.tracks.size();++ti){ Track&t=proj.tracks[ti];
            for(int ci=0;ci<t.clips.size();++ci){ Clip&c=t.clips[ci];
                if(c.pcm.isEmpty()) continue;                      // sin audio en memoria: conserva su wavPath
                QString fn=QString("clip_%1_%2.wav").arg(ti).arg(ci);
                int ch=qMax(1,c.pcmCh); int frames=c.pcm.size()/ch;
                nova_write_wav_f32((audioDir+"/"+fn).toLocal8Bit().constData(), c.pcm.constData(), frames, ch, 48000);
                c.wavPath=audioName+"/"+fn;                        // ruta RELATIVA al .ndaw (se resuelve al abrir)
            } }
        // precalcular los picos de onda que falten, para que el cache del .ndaw
        // quede completo (clips aun no dibujados) y abrir el proyecto sea instantaneo
        for(Track&t:proj.tracks) for(Clip&c:t.clips) novaComputeClipPeaks(c);
        proj.name=base;                           // el proyecto se llama como su archivo/carpeta
        bool ok=ProjIO::save(proj,ndawPath);
        if(ok){ m_projPath=ndawPath; updateTitle(); }
        return ok;
    }
    const QString& lastSavedPath() const { return m_projPath; }
    // --- COPIA DE SEGURIDAD AUTOMÁTICA (por desastre): cada cierto tiempo guarda una instantánea
    //     del proyecto (.ndaw) en una subcarpeta "_copias" dentro de la carpeta del proyecto, con la
    //     fecha/hora en el nombre, y conserva las últimas 12. No reescribe el audio (ya está en disco). ---
    void autoBackup(){
        if(m_projPath.isEmpty()) return;                 // solo si el proyecto ya se guardó alguna vez
        if(!dirty) return;                               // nada que respaldar si no hay cambios
        capturePluginStates();                           // incluye el instrumento cargado en la copia
        QFileInfo fi(m_projPath); QString dir=fi.absolutePath(); QString base=fi.completeBaseName();
        QString bdir=dir+"/_copias"; QDir().mkpath(bdir);
        // El audio se referencia por ruta RELATIVA al .ndaw; para que la copia se pueda abrir, guardamos
        // rutas de audio ABSOLUTAS en la instantánea (apuntan al audio real de la carpeta del proyecto).
        Project snap=proj;
        for(Track&t:snap.tracks) for(Clip&c:t.clips){
            if(!c.wavPath.isEmpty() && QFileInfo(c.wavPath).isRelative()) c.wavPath=QDir(dir).absoluteFilePath(c.wavPath);
        }
        for(Track&t:snap.tracks) for(Take&tk:t.takes){
            if(!tk.wavFile.isEmpty() && QFileInfo(tk.wavFile).isRelative()) tk.wavFile=QDir(dir).absoluteFilePath(tk.wavFile);
        }
        QString ts=QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
        QString bpath=QString("%1/%2__copia_%3.ndaw").arg(bdir, base, ts);
        if(ProjIO::save(snap, bpath)){
            // conserva solo las últimas 12 copias de este proyecto
            QDir bd(bdir); QStringList cps=bd.entryList(QStringList()<<(base+"__copia_*.ndaw"), QDir::Files, QDir::Name);
            while(cps.size()>12){ bd.remove(cps.first()); cps.removeFirst(); }
            statusBar()->showMessage(QString("Copia de seguridad guardada en _copias (%1)").arg(ts), 3000);
        }
    }
    // --- Abrir el proyecto y recargar el audio de las tomas desde los WAVs anexos ---
    bool openProjectFrom(const QString& path){
        if(!ProjIO::load(proj,path)) return false;
        QDir dir=QFileInfo(path).absoluteDir();
        for(Track&t:proj.tracks) for(Take&tk:t.takes){
            if(tk.pcm.isEmpty() && !tk.wavFile.isEmpty()){
                int fr=0,ch=2,rate=48000;
                float* d=nova_load_wav(dir.absoluteFilePath(tk.wavFile).toLocal8Bit().constData(), &fr,&ch,&rate);
                if(d && fr>0){ tk.pcm.resize((qint64)fr*ch); for(qint64 i=0;i<(qint64)fr*ch;i++) tk.pcm[i]=d[i]; tk.pcmCh=ch; free(d);
                    if(tk.peaks.isEmpty()){ int NB=qBound(32, fr/256, 2000); tk.peaks=QVector<float>(NB,0.0f);
                        for(int i=0;i<fr;i++){ float v=std::fabs(tk.pcm[(qint64)i*ch]); int b=qMin(NB-1,(int)((qint64)i*NB/fr)); if(v>tk.peaks[b])tk.peaks[b]=v; }
                        float mx=1e-4f; for(float v:tk.peaks)mx=qMax(mx,v); for(float&v:tk.peaks)v/=mx; } }
            } }
        // recargar el AUDIO de los CLIPS desde su WAV (guitarra importada + warp horneado)
        for(Track&t:proj.tracks) for(Clip&c:t.clips){
            if(c.pcm.isEmpty() && !c.wavPath.isEmpty()){
                QString wp=c.wavPath; if(QFileInfo(wp).isRelative()) wp=dir.absoluteFilePath(wp);
                int fr=0,ch=2,rate=48000;
                float* d=nova_load_wav(wp.toLocal8Bit().constData(), &fr,&ch,&rate);
                if(d && fr>0){ int chh=ch>0?ch:1; int rr=rate>0?rate:48000;
                    if(rr!=48000){ int nf=0; float* rs=novaResample(d,fr,chh,rr,48000,&nf); if(rs&&nf>0){ free(d); d=rs; fr=nf; } }
                    c.pcm.resize((qint64)fr*chh); for(qint64 i=0;i<(qint64)fr*chh;i++) c.pcm[i]=d[i]; c.pcmCh=chh; free(d); }
            } }
        proj.name=QFileInfo(path).completeBaseName();   // Ableton: el proyecto se llama como su archivo
        m_projPath=path; updateTitle();
        if(m_tr) m_tr->setBpm(proj.bpm);                 // aplica el tempo guardado al transporte y al motor
        g_proj=&proj; needEngineRebuild=true; refreshProj();
        // Reconstruye el motor para INSTANCIAR los plugins guardados (antes solo se marcaba para
        // reconstruir y los plugins no reaparecían hasta reproducir). Así Kontakt y demás vuelven.
        { NovaProgressScope _pg("Cargando plugins del proyecto\u2026"); rebuildEngineFromProject(); }
        // Muestra en Dispositivos la primera pista que tenga plugins, para que se vean al abrir.
        if(DevicesView::instance){ int showIdx=0;
            for(int i=0;i<proj.tracks.size();++i){ if(!proj.tracks[i].isGroup && !proj.tracks[i].devices.isEmpty()){ showIdx=i; break; } }
            DevicesView::instance->showTrack(showIdx); }
        if(m_arr) m_arr->update();
        addRecentFile(path);                 // registra en "Abrir reciente"
        return true;
    }
    // --- ARCHIVOS RECIENTES (menú Archivo -> Abrir reciente), persistidos en QSettings ---
    QMenu* m_recentMenu=nullptr;
    QStringList recentFiles(){ QSettings s("NovaDAW","NovaDAW3"); return s.value("recentFiles").toStringList(); }
    void addRecentFile(const QString& path){
        if(path.isEmpty()) return;
        QString abs=QFileInfo(path).absoluteFilePath();
        QSettings s("NovaDAW","NovaDAW3"); QStringList list=s.value("recentFiles").toStringList();
        list.removeAll(abs); list.prepend(abs);
        while(list.size()>12) list.removeLast();
        s.setValue("recentFiles", list);
        rebuildRecentMenu();
    }
    void rebuildRecentMenu(){
        if(!m_recentMenu) return; m_recentMenu->clear();
        QStringList list=recentFiles();
        if(list.isEmpty()){ QAction*a=m_recentMenu->addAction("(no hay recientes)"); a->setEnabled(false); return; }
        for(const QString& p : list){ QString shown=QFileInfo(p).completeBaseName();
            QAction* a=m_recentMenu->addAction(shown+"   —   "+p);
            QString pp=p; QObject::connect(a,&QAction::triggered,[this,pp]{
                if(!QFileInfo::exists(pp)){ statusBar()->showMessage("El archivo ya no existe: "+pp,4000); return; }
                NovaProgressScope _prog("Abriendo proyecto\u2026");
                if(openProjectFrom(pp)) { dirty=false; statusBar()->showMessage("Proyecto abierto: "+pp,4000); }
                else statusBar()->showMessage("No se pudo abrir: "+pp,4000); }); }
        m_recentMenu->addSeparator();
        QAction* clr=m_recentMenu->addAction("Borrar lista de recientes");
        QObject::connect(clr,&QAction::triggered,[this]{ QSettings s("NovaDAW","NovaDAW3"); s.remove("recentFiles"); rebuildRecentMenu(); });
    }
    bool testOpen(const QString& path){ return openProjectFrom(path); }
    void testSetBpm(double b){ proj.bpm=b; if(m_tr) m_tr->setBpm(b); needEngineRebuild=true; }
    void testSelTrk(int i){ if(m_arr) m_arr->setSelectedTrack(i); }
    void testAddClapToTrack0(const QString& path){   // solo para verificacion headless
        bool clap = path.endsWith(".clap",Qt::CaseInsensitive);   // si no, VST3
        for(Track& t: proj.tracks){ if(t.isGroup) continue;
            Device d; d.name=clap?"CLAP test":"VST3 test"; d.mode=clap?"CLAP":"VST3"; d.pluginClap=clap; d.pluginPath=path;
            t.devices.push_back(d); }
        needEngineRebuild=true;
    }
    void testCompToClip(){   // verificacion headless: varias tomas + comp con regiones -> clip
        if(proj.tracks.isEmpty()) return;
        int ti=0; Track& t=proj.tracks[ti];
        t.takes.clear(); t.comp.clear();
        double bpm=proj.bpm>0?proj.bpm:120, fpb=60.0/bpm*48000.0;
        // 3 tomas con distinto startBeat y longitud (como grabaciones reales encadenadas)
        auto mkTake=[&](const char*nm,double start,double lenB){
            Take tk; tk.name=nm; tk.pcmCh=2; tk.startBeat=start; tk.lenBeat=lenB;
            long fr=(long)(lenB*fpb); tk.pcm.resize((int)(fr*2));
            for(long i=0;i<fr;i++){ float s=0.4f*std::sin(i*0.03); tk.pcm[i*2]=s; tk.pcm[i*2+1]=s; }
            tk.peaks.resize(120); for(float&p:tk.peaks)p=0.4f; t.takes.push_back(tk); };
        mkTake("t1",0,8); mkTake("t2",0,16); mkTake("t3",4,30);
        t.hasTakes=true;
        // comp con regiones que referencian distintas tomas (incluye offset y una que excede)
        t.setComp(0,4,0); t.setComp(4,10,2); t.setComp(10,16,1); t.setComp(16,40,2);
        compToClip(ti);
        Track& t2=proj.tracks[ti];
        fprintf(stderr,"NOVA_COMP2CLIP: clips=%d pcm_frames=%d hasTakes=%d bound=%d\n",
                (int)t2.clips.size(), t2.clips.isEmpty()?0:(int)(t2.clips[0].pcm.size()/2),
                (int)t2.hasTakes, novaEditClip()!=nullptr?1:0);
        // fuerza la reconstrucción del motor con el clip resultante (aquí es donde podría caer)
        bool ok=exportWav("/tmp/comp2clip_rebuild.wav");
        fprintf(stderr,"NOVA_COMP2CLIP rebuild+export ok=%d\n", ok?1:0);
        // fuerza el REPINTADO del arranger (otra posible fuente de crash)
        if(m_arr){ m_arr->resize(1600,3000); QPixmap pm(1600,3000); pm.fill(Qt::black); m_arr->render(&pm); }
        QApplication::processEvents();
        fprintf(stderr,"NOVA_COMP2CLIP paint ok\n");
    }
    void testEditor(){   // verificacion headless: detección + warp a rejilla
        Clip c; c.name="test"; c.pcmCh=2; c.lenBeat=4; c.startBeat=0;
        int fr=96000; c.pcm.resize(fr*2);                          // 4 beats a 120bpm (24000 fr/beat)
        // golpes FUERA de rejilla: beats 0.12, 1.10, 1.95, 3.05
        double gb[4]={0.12,1.10,1.95,3.05};
        for(double g:gb){ long s0=(long)(g*24000); for(long k=0;k<2000 && s0+k<fr;k++){ float env=1.0f-k/2000.0f; float s=env*0.6f*std::sin(k*0.25f); c.pcm[(s0+k)*2]+=s; c.pcm[(s0+k)*2+1]+=s; } }
        int NB=200; c.peaks.resize(NB); for(int b=0;b<NB;b++){ float m=0; for(int k=0;k<fr/NB;k++){ float v=std::fabs(c.pcm[((long)b*fr/NB+k)*2]); if(v>m)m=v; } c.peaks[b]=m; }
        novaEditClip()=&c;
        Waveform w; w.setClip(c.peaks,"test"); w.detectOnsets();
        fprintf(stderr,"NOVA_EDITEST detección: onsets=%d\n", w.onsetCount());
        for(int i=0;i<w.onsetCount();i++) fprintf(stderr,"  onset %d en beat %.3f\n", i, w.onsetAt(i)*4.0);
        w.setGrid(4);                                               // rejilla 1/4 (beats enteros)
        w.warpMarkersToGrid();                                      // warp por marcadores estilo Ableton
        w.detectOnsets();                                           // re-detecta sobre el audio warpeado
        fprintf(stderr,"NOVA_EDITEST warp: pcm_frames=%d (orig 96000)\n", (int)(novaEditClip()?novaEditClip()->pcm.size()/2:0));
        for(int i=0;i<w.onsetCount();i++) fprintf(stderr,"  tras warp onset %d en beat %.3f (esperado ~entero)\n", i, w.onsetAt(i)*4.0);
        w.resize(1200,300); QPixmap pm(1200,300); pm.fill(QColor(0x1a,0x1a,0x1a)); w.render(&pm);
        QString out=qEnvironmentVariable("NOVA_EDITEST"); if(!out.isEmpty()&&out!="1") pm.save(out);
        novaEditClip()=nullptr;
    }
    void testSaveLoad(){   // ida y vuelta: guardar -> reabrir (audio del clip, tempo, onsets)
        proj=Project(); proj.name="SLtest"; proj.bpm=137;
        Track t; t.name="Guitarra"; t.kind=TrackKind::Audio; t.edge=QColor(0x3a,0x8a,0xd0);
        Clip c; c.name="guitarra.wav"; c.pcmCh=2; c.startBeat=0; c.lenBeat=4; c.srcLen=4;
        int fr=48000; c.pcm.resize(fr*2);
        for(long i=0;i<fr;i++){ float s=0.4f*std::sin(i*0.05f); c.pcm[i*2]=s; c.pcm[i*2+1]=s; }  // audio "guitarra" reconocible
        c.onsets = QVector<double>{0.10,0.37,0.62,0.88};
        int NB=200; c.peaks.resize(NB); for(int b=0;b<NB;b++)c.peaks[b]=0.5f;
        t.clips.push_back(c); proj.tracks.push_back(t);
        QDir().mkpath("/tmp/sltest");
        bool sok=saveProjectTo("/tmp/sltest/SLtest.ndaw");
        double savedBpm=proj.bpm; int savedFrames=proj.tracks[0].clips[0].pcm.size()/2;
        QString savedWav=proj.tracks[0].clips[0].wavPath;
        // reabrir en un proyecto limpio
        proj=Project(); proj.bpm=120;   // tempo "equivocado" a propósito
        bool ook=openProjectFrom("/tmp/sltest/SLtest/SLtest.ndaw");
        int nt=proj.tracks.size(); int nclips = nt>0? proj.tracks[0].clips.size():0;
        int rframes = (nclips>0)? proj.tracks[0].clips[0].pcm.size()/2 : 0;
        int ronsets = (nclips>0)? proj.tracks[0].clips[0].onsets.size() : -1;
        fprintf(stderr,"NOVA_SAVELOAD: save=%d open=%d  bpm=%.1f (esp 137)  wavPath=%s\n",
                sok?1:0, ook?1:0, proj.bpm, savedWav.toLocal8Bit().constData());
        fprintf(stderr,"  clip: frames_tras_reabrir=%d (esp %d)  onsets=%d (esp 4)\n", rframes, savedFrames, ronsets);
        if(ronsets==4){ for(int i=0;i<4;i++) fprintf(stderr,"    onset %d = %.3f\n", i, proj.tracks[0].clips[0].onsets[i]); }
        // ¿suena algo? mide energía del render
        bool rok=exportWav("/tmp/sltest/render_reabierto.wav");
        fprintf(stderr,"  render tras reabrir ok=%d\n", rok?1:0);
    }
    void testLoopComp(){   // verificacion headless: troceado de una grabación en bucle -> carriles
        if(proj.tracks.isEmpty()) return;
        int ti=0; Track& T=proj.tracks[ti]; T.takes.clear(); T.comp.clear();
        double bpm=proj.bpm>0?proj.bpm:120, fpb=48000.0*60.0/bpm;
        double la=0, lb=8, loopLen=8;                 // bucle de 8 beats
        qint64 fpp=(qint64)(loopLen*fpb);
        qint64 total=fpp*3 + fpp/4;                   // 3 pasadas completas + 1/4 de cola
        QVector<float> rpcm((int)(total*2));
        for(qint64 i=0;i<total;i++){ float s=0.3f*std::sin(i*0.02); rpcm[(int)(i*2)]=s; rpcm[(int)(i*2+1)]=s; }
        int ch=2; qint64 rframes=total; int nTakes=0; qint64 pos=0; int lastFull=-1;
        while(pos<rframes){ qint64 n=qMin(fpp,rframes-pos); double passLen=(double)n/48000.0*bpm/60.0;
            if(passLen<0.1)break; double takeLen=(n>=fpp)?loopLen:passLen;
            int tk=addRecordedTake(ti, rpcm.constData()+pos*ch, n, ch, la, takeLen);
            if(tk>=0){ nTakes++; if(n>=fpp) lastFull=tk; } pos+=fpp; }
        if(nTakes>0){ int use=(lastFull>=0)?lastFull:(int)T.takes.size()-1; T.setComp(la,lb,use); }
        T.hasTakes=true; T.takesShown=true;
        fprintf(stderr,"NOVA_LOOPCOMP: pasadas=%d total_takes=%d comp_regions=%d\n",
            nTakes,(int)T.takes.size(),(int)T.comp.size());
        for(int k=0;k<T.takes.size();k++) fprintf(stderr,"  toma %d start=%.1f len=%.1f frames=%d\n",
            k,T.takes[k].startBeat,T.takes[k].lenBeat,(int)(T.takes[k].pcm.size()/2));
        if(m_arr){ refreshProj(); m_arr->resize(1600,900); QPixmap pm(1600,900); pm.fill(QColor(0x1a,0x1a,0x1a)); m_arr->render(&pm);
            pm.save(qEnvironmentVariable("NOVA_LOOPCOMP")); }
    }
    void testFlatten(){   // verificacion headless: aplanar una pista con comp (render) -> toma
        if(proj.tracks.isEmpty()) return;
        int ti=0; Track& t=proj.tracks[ti];
        t.takes.clear(); t.comp.clear();
        double bpm=proj.bpm>0?proj.bpm:120, fpb=60.0/bpm*48000.0;
        Take tk; tk.name="t1"; tk.pcmCh=2; tk.startBeat=0; tk.lenBeat=16;
        long fr=(long)(16*fpb); tk.pcm.resize((int)(fr*2));
        for(long i=0;i<fr;i++){ float s=0.4f*std::sin(i*0.03); tk.pcm[i*2]=s; tk.pcm[i*2+1]=s; }
        tk.peaks.resize(120); for(float&p:tk.peaks)p=0.4f;
        t.takes.push_back(tk); t.hasTakes=true; t.setComp(0,16,0);
        freezeTrack(ti,true);   // "Aplanar a audio"
        Track& t2=proj.tracks[ti];
        fprintf(stderr,"NOVA_FLATTEN: takes=%d clips=%d hasTakes=%d\n",
                (int)t2.takes.size(), (int)t2.clips.size(), (int)t2.hasTakes);
        bool ok=exportWav("/tmp/flatten_rebuild.wav");
        fprintf(stderr,"NOVA_FLATTEN rebuild+export ok=%d\n", ok?1:0);
    }
private:
    void pushUndo(){ undo_.push_back(proj); if(undo_.size()>500) undo_.removeFirst(); redo_.clear(); dirty=true; needEngineRebuild=true; }
    // Salta a un estado del historial (índice en la línea combinada deshacer+actual+rehacer).
    void jumpHistory(int target){ int cur=undo_.size();
        while(cur>target && !undo_.isEmpty()){ doUndo(); cur--; }
        while(cur<target && !redo_.isEmpty()){ doRedo(); cur++; } }
    void showHistory(){
        QDialog d(this); d.setWindowTitle("Historial de deshacer"); d.setMinimumWidth(340); d.setMinimumHeight(360);
        QVBoxLayout *v=new QVBoxLayout(&d);
        int total=undo_.size()+1+redo_.size(); int cur=undo_.size();
        v->addWidget(new QLabel(QString("%1 estados en memoria. Doble clic para saltar a uno.").arg(total)));
        QListWidget *lw=new QListWidget(&d);
        for(int i=0;i<total;++i){ QString t;
            if(i<undo_.size()) t=QString("  Estado %1").arg(i+1);
            else if(i==undo_.size()) t=QString("\u25B6 Estado actual (%1)").arg(i+1);
            else t=QString("  Estado %1 (rehacer)").arg(i+1);
            lw->addItem(t); }
        lw->setCurrentRow(cur); v->addWidget(lw);
        QDialogButtonBox *bb=new QDialogButtonBox(QDialogButtonBox::Close); v->addWidget(bb);
        connect(bb,&QDialogButtonBox::rejected,&d,&QDialog::reject);
        connect(lw,&QListWidget::itemDoubleClicked,[&](QListWidgetItem*){ int row=lw->currentRow(); d.accept(); jumpHistory(row); });
        d.exec();
    }
    void closeEvent(QCloseEvent*e) override {
        if(!dirty){ e->accept(); return; }
        auto r=QMessageBox::question(this,"Salir de NovaDAW3","Hay cambios sin guardar.\n\u00BFGuardar antes de salir?",
            QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel);
        if(r==QMessageBox::Cancel){ e->ignore(); return; }
        if(r==QMessageBox::Save){ QString p=QFileDialog::getSaveFileName(this,"Guardar proyecto",(m_projPath.isEmpty()? proj.name+".ndaw" : m_projPath),"NovaDAW (*.ndaw)");
            if(p.isEmpty()){ e->ignore(); return; } saveProjectTo(p); }
        e->accept();
    }
    void refreshProj(){ if(m_arr){ m_arr->updateGeometry(); m_arr->update(); } if(DevicesView::instance) DevicesView::instance->showTrack(0); }
    void doUndo(){ if(undo_.isEmpty())return; redo_.push_back(proj); proj=undo_.takeLast(); refreshProj();
        statusBar()->showMessage("Deshacer",1500); }
    void doRedo(){ if(redo_.isEmpty())return; undo_.push_back(proj); proj=redo_.takeLast(); refreshProj();
        statusBar()->showMessage("Rehacer",1500); }
    void doNew(){
        if(QMessageBox::question(this,"Nuevo proyecto","\u00BFCrear un proyecto nuevo? Se perder\u00E1n los cambios no guardados.")!=QMessageBox::Yes) return;
        pushUndo(); proj=Project(); proj.name="Proyecto nuevo"; proj.bpm=120; proj.tsNum=4; proj.tsDen=4;
        Track a; a.name="Audio 1"; a.edge=QColor(0x9a,0x9a,0x9a); proj.tracks.push_back(a);
        Track b; b.name="Audio 2"; b.edge=QColor(0x9a,0x9a,0x9a); proj.tracks.push_back(b);
        Track m; m.name="MIDI 1"; m.kind=TrackKind::Instrument; m.edge=QColor(0x6a,0x8a,0xc8); proj.tracks.push_back(m);
        m_projPath.clear(); refreshProj(); dirty=false; updateTitle(); statusBar()->showMessage("Proyecto nuevo creado",3000);
    }
    void showShortcuts(){
        QMessageBox::information(this,"Atajos de teclado",
            "Espacio\t\tReproducir / Parar\n"
            "Supr\t\tBorrar clip(s)\n"
            "Ctrl+Z / Ctrl+Shift+Z\tDeshacer / Rehacer\n"
            "Ctrl+C / X / V\tCopiar / Cortar / Pegar\n"
            "Ctrl+D\t\tDuplicar\n"
            "Ctrl+A\t\tSeleccionar todo\n"
            "Ctrl+L\t\tBucle on/off\n"
            "Inicio\t\tIr al principio\n"
            "F11\t\tPantalla completa\n\n"
            "RAT\u00D3N:\n"
            "Clic en la regla\tMover el cabezal\n"
            "Arrastrar en la regla\tFijar el bucle\n"
            "Doble clic en vac\u00EDo\tCrear clip\n"
            "Arrastrar clip vertical\tCambiar de pista\n"
            "Ctrl+clic / caja\tSelecci\u00F3n m\u00FAltiple\n"
            "Alt+arrastrar\tSin encaje (fino)\n"
            "Ctrl+rueda\tZoom horizontal\n"
            "Ctrl+Shift+rueda\tZoom vertical");
    }
    void showExportAudio(){
        QDialog d(this); d.setWindowTitle("Exportar audio"); d.setMinimumWidth(360);
        QFormLayout *fl=new QFormLayout(&d);
        QComboBox *fmt=new QComboBox; fmt->addItems({"WAV","AIFF","FLAC","MP3 320k"}); fl->addRow("Formato:",fmt);
        QComboBox *sr=new QComboBox; sr->addItems({"44100 Hz","48000 Hz","88200 Hz","96000 Hz"}); sr->setCurrentIndex(1); fl->addRow("Frecuencia:",sr);
        QComboBox *bits=new QComboBox; bits->addItems({"16 bit","24 bit","32 bit float"}); bits->setCurrentIndex(1); fl->addRow("Profundidad:",bits);
        QComboBox *rng=new QComboBox; rng->addItems({"Todo el arreglo","Regi\u00F3n de bucle","Selecci\u00F3n"}); fl->addRow("Rango:",rng);
        QComboBox *dit=new QComboBox; dit->addItems({"Sin dither","Triangular","Rectangular","POW-r 1","POW-r 2"}); fl->addRow("Dither:",dit);
        QCheckBox *norm=new QCheckBox("Normalizar"); fl->addRow("",norm);
        QCheckBox *tail=new QCheckBox("Incluir cola de reverb"); tail->setChecked(true); fl->addRow("",tail);
        QDialogButtonBox *bb=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        static_cast<QPushButton*>(bb->button(QDialogButtonBox::Ok))->setText("Exportar");
        connect(bb,&QDialogButtonBox::accepted,&d,&QDialog::accept); connect(bb,&QDialogButtonBox::rejected,&d,&QDialog::reject);
        fl->addRow(bb);
        if(d.exec()!=QDialog::Accepted) return;
        QString ext=fmt->currentText().startsWith("WAV")?"wav":fmt->currentText().startsWith("AIFF")?"aiff":fmt->currentText().startsWith("FLAC")?"flac":"mp3";
        QString path=QFileDialog::getSaveFileName(this,"Exportar audio","NovaDAW3-mezcla."+ext,fmt->currentText()+" (*."+ext+")");
        if(path.isEmpty()) return;
        // rango segun seleccion del dialogo: 0=todo, 1=region de bucle, 2=clip seleccionado
        double sB=0,eB=0; int ri=rng->currentIndex();
        if(ri==1 && m_arr && m_arr->getLoopOn() && m_arr->getLoopB()>m_arr->getLoopA()){ sB=m_arr->getLoopA(); eB=m_arr->getLoopB(); }
        else if(ri==2 && m_arr){ if(Clip*c=m_arr->selClipPtr()){ sB=c->startBeat; eB=c->startBeat+c->lenBeat; } }
        double tailSec = tail->isChecked()? 2.0 : 0.0;
        bool ok=exportWavRange(path.toLocal8Bit().constData(), sB, eB, norm->isChecked(), tailSec);
        QString rangoTxt = ri==1?"bucle": ri==2?"selecci\u00F3n":"todo";
        statusBar()->showMessage(ok? ("Exportado: "+path+"  ("+sr->currentText()+", "+bits->currentText()+", rango: "+rangoTxt+(norm->isChecked()?", normalizado":"")+")") : "Error al exportar", 7000);
    }
    void autoWarpAll(){
        pushUndo(); int n=0;
        for(Track&t:proj.tracks) for(Clip&c:t.clips){ if(c.pcm.isEmpty()) continue;
            int ch=c.pcmCh>0?c.pcmCh:2; int fr=c.pcm.size()/ch; double sec=fr/48000.0;
            if(sec>0.1 && c.lenBeat>0){ c.warp=true; c.warpBpm = c.lenBeat*60.0/sec; n++; } }
        refreshProj(); needEngineRebuild=true; dirty=true;
        statusBar()->showMessage(n? QString("Auto-warp: %1 clips warpeados al tempo del proyecto").arg(n)
                                  : "No hay clips de audio que warpear",4000);
    }
    void showGroovePool(){
        QDialog d(this); d.setWindowTitle("Groove Pool"); d.setMinimumWidth(360);
        QVBoxLayout*v=new QVBoxLayout(&d);
        QLabel*info=new QLabel("Elige un groove y aplícalo al proyecto (swing de la reproducción):");
        info->setWordWrap(true); info->setStyleSheet("color:#9a9a9a;"); v->addWidget(info);
        struct GP{ const char* name; int pct; };
        static const GP gps[]={
            // --- Recto / genéricos ---
            {"Recto (sin swing)",0},{"Swing 1/8 ligero",18},{"Swing 1/8 medio",33},{"Swing 1/8 fuerte",50},
            {"Swing 1/16 ligero",12},{"Swing 1/16 medio",25},{"Swing 1/16 fuerte",40},{"Shuffle clásico",54},
            // --- Hip-Hop / Trap ---
            {"Hip-Hop boom bap",58},{"Hip-Hop lo-fi (relajado)",62},{"Trap (hats sueltos)",20},{"Dilla / drunk",66},
            // --- House / Techno / EDM ---
            {"House recto",0},{"Deep house (sutil)",15},{"Garage / UK (shuffle)",56},{"Techno recto",0},
            {"Tech-house groove",22},{"EDM recto",0},
            // --- Funk / Soul / R&B ---
            {"Funk 1/16",30},{"Funk fuerte (JB)",44},{"Soul / Motown",36},{"R&B moderno",28},{"Neo-soul (humano)",48},
            // --- Jazz / Swing ---
            {"Jazz swing ligero",52},{"Jazz swing medio",60},{"Jazz swing fuerte (hard bop)",66},{"Vals/ternario",60},
            // --- Latino ---
            {"Reggaetón (dembow)",16},{"Salsa / montuno",18},{"Bossa nova (sutil)",22},{"Afrobeat",26},
            // --- Pop / Rock ---
            {"Pop recto",0},{"Pop con groove",16},{"Rock recto",0},{"Balada (laid-back)",20},
            // --- D&B / Breaks ---
            {"Drum & Bass recto",0},{"Breakbeat (amen)",34},{"Jungle shuffle",46},
            // --- MPC presets ---
            {"MPC 50%",50},{"MPC 54%",54},{"MPC 58%",58},{"MPC 62%",62},{"MPC 66%",66}};
        const int NG=(int)(sizeof(gps)/sizeof(gps[0]));
        QListWidget*lw=new QListWidget(&d);
        for(int i=0;i<NG;i++) lw->addItem(QString("%1  (%2%)").arg(gps[i].name).arg(gps[i].pct));
        v->addWidget(lw);
        QLabel*amtL=new QLabel("Cantidad de groove: "); v->addWidget(amtL);
        QSlider*sl=new QSlider(Qt::Horizontal); sl->setRange(0,100);
        sl->setValue(g_engine? int(nova_get_swing(g_engine)/0.66*100.0+0.5):0);
        amtL->setText(QString("Cantidad de groove: %1%").arg(sl->value())); v->addWidget(sl);
        connect(sl,&QSlider::valueChanged,[amtL](int val){ amtL->setText(QString("Cantidad de groove: %1%").arg(val)); });
        connect(lw,&QListWidget::currentRowChanged,[sl](int r){ int ng=(int)(sizeof(gps)/sizeof(gps[0])); if(r>=0&&r<ng) sl->setValue(gps[r].pct); });
        QDialogButtonBox*bb=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        static_cast<QPushButton*>(bb->button(QDialogButtonBox::Ok))->setText("Aplicar");
        connect(bb,&QDialogButtonBox::accepted,&d,&QDialog::accept); connect(bb,&QDialogButtonBox::rejected,&d,&QDialog::reject);
        v->addWidget(bb);
        if(d.exec()!=QDialog::Accepted) return;
        int pct=sl->value(); proj.swing=pct/100.0*0.66; if(g_engine) nova_set_swing(g_engine, proj.swing); dirty=true;
        statusBar()->showMessage(QString("Groove aplicado: swing %1%").arg(pct),4000);
    }
    void showTempoMap(){
        QDialog d(this); d.setWindowTitle("Automatizaci\u00F3n de tempo (mapa de comp\u00E1s)"); d.setMinimumWidth(380);
        QVBoxLayout *v=new QVBoxLayout(&d);
        QLabel *info=new QLabel("Puntos de tempo (beat \u2192 BPM). El motor interpola entre puntos durante la reproducci\u00F3n. Sin puntos = tempo fijo.");
        info->setWordWrap(true); info->setStyleSheet("color:#9a9a9a;"); v->addWidget(info);
        QTableWidget *tb=new QTableWidget(0,2,&d); tb->setHorizontalHeaderLabels({"Beat","BPM"});
        tb->horizontalHeader()->setStretchLastSection(true);
        auto addRow=[&](double beat,double bpm){ int r=tb->rowCount(); tb->insertRow(r);
            tb->setItem(r,0,new QTableWidgetItem(QString::number(beat,'f',2)));
            tb->setItem(r,1,new QTableWidgetItem(QString::number(bpm,'f',2))); };
        for(const QPointF&p:proj.tempoMap) addRow(p.x(),p.y());
        if(proj.tempoMap.isEmpty()) addRow(0,proj.bpm);
        v->addWidget(tb);
        QHBoxLayout *hb=new QHBoxLayout();
        QPushButton *add=new QPushButton("A\u00F1adir punto"), *del=new QPushButton("Quitar"), *clr=new QPushButton("Limpiar");
        hb->addWidget(add); hb->addWidget(del); hb->addWidget(clr); hb->addStretch(); v->addLayout(hb);
        connect(add,&QPushButton::clicked,[&]{ double lb=0; if(tb->rowCount()&&tb->item(tb->rowCount()-1,0)) lb=tb->item(tb->rowCount()-1,0)->text().toDouble()+4;
            addRow(lb,proj.bpm); });
        connect(del,&QPushButton::clicked,[&]{ int r=tb->currentRow(); if(r>=0) tb->removeRow(r); });
        connect(clr,&QPushButton::clicked,[&]{ tb->setRowCount(0); });
        QDialogButtonBox *bb=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        connect(bb,&QDialogButtonBox::accepted,&d,&QDialog::accept); connect(bb,&QDialogButtonBox::rejected,&d,&QDialog::reject);
        v->addWidget(bb);
        if(d.exec()!=QDialog::Accepted) return;
        QVector<QPointF> tm;
        for(int r=0;r<tb->rowCount();++r){ if(!tb->item(r,0)||!tb->item(r,1)) continue;
            double beat=qMax(0.0,tb->item(r,0)->text().toDouble());
            double bpm=qBound(20.0,tb->item(r,1)->text().toDouble(),999.0);
            tm.append(QPointF(beat,bpm)); }
        std::sort(tm.begin(),tm.end(),[](const QPointF&a,const QPointF&b){ return a.x()<b.x(); });
        proj.tempoMap=tm; dirty=true;
        if(tm.isEmpty()){ statusBar()->showMessage("Automatizaci\u00F3n de tempo desactivada (tempo fijo)",3000);
            if(m_tr) m_tr->displayBpm(proj.bpm); }
        else statusBar()->showMessage(QString("Automatizaci\u00F3n de tempo: %1 puntos (%2\u2013%3 BPM)")
            .arg(tm.size()).arg(tm.first().y(),0,'f',0).arg(tm.last().y(),0,'f',0),4000);
    }
    // indice de la pista en el MOTOR (salta grupos), o -1 si es grupo
    int engIndexOf(int modelIdx){ if(modelIdx<0||modelIdx>=proj.tracks.size()||proj.tracks[modelIdx].isGroup) return -1;
        int e=0; for(int i=0;i<modelIdx;++i) if(!proj.tracks[i].isGroup) e++; return e; }
    // Renderiza una sola pista (con sus efectos) a PCM intercalado 48k estereo. Devuelve longitud en beats.
    bool renderTrackPcm(int modelIdx, QVector<float>& outPcm, double& lenBeats){
        int engIdx=engIndexOf(modelIdx); if(engIdx<0) return false;
        // Render EN SECO de la pista: copia del proyecto con el fader/pan en unidad y sin
        // automatización de vol/pan en esa pista, para integrar SOLO los efectos. Así el fader
        // y la automatización siguen vivos sobre la toma congelada (como Ableton), sin doble aplicación.
        Project pc=proj; pc.tracks[modelIdx].volume=1.0; pc.tracks[modelIdx].pan=0.5;
        pc.tracks[modelIdx].autoPts.clear(); pc.tracks[modelIdx].autoCurve.clear();
        NovaEngine* e=nova_create(48000); PluginChains claps, gclaps; TrackFxCtx fxc;
        buildFromProject(e,pc,&claps,&fxc,&gclaps);
        int tc=nova_track_count(e);
        if(engIdx>=tc){ nova_destroy(e); freeClaps(claps); freeClaps(gclaps); return false; }
        for(int t=0;t<tc;t++) nova_track_solo(e,t, t==engIdx?1:0);   // solo la pista pedida
        double bpm=nova_get_bpm(e); if(bpm<=0)bpm=120;
        double endBeat=8;
        for(const Track&t:proj.tracks){ for(const Clip&c:t.clips) endBeat=qMax(endBeat,c.startBeat+c.lenBeat);
            if(t.hasTakes) for(const CompRegion&r:t.comp) endBeat=qMax(endBeat,r.endBeat); }
        // frames en 64 bits + tope de seguridad (60 min): evita desbordes y malloc gigantes
        // (si una toma quedó con longitud inflada, antes esto devolvía NULL y tiraba el programa).
        qint64 frames=(qint64)(48000.0*endBeat*60.0/bpm)+24000;   // +0.5s de cola
        const qint64 MAXFR=(qint64)48000*60*60;
        if(frames<1){ nova_destroy(e); freeClaps(claps); freeClaps(gclaps); return false; }
        if(frames>MAXFR){ nova_destroy(e); freeClaps(claps); freeClaps(gclaps);
            statusBar()->showMessage("La pista es demasiado larga para aplanar \u2014 revisa la longitud de las tomas/clips",6000); return false; }
        float* mix=(float*)malloc(sizeof(float)*(size_t)frames*2);
        if(!mix){ nova_destroy(e); freeClaps(claps); freeClaps(gclaps);
            statusBar()->showMessage("No hay memoria suficiente para aplanar la pista",5000); return false; }
        nova_set_pos_beat(e,0); nova_play(e);
        qint64 _pstep=qMax((qint64)1,frames/50);
        for(qint64 d=0;d<frames;){ int n=(d+1024<=frames)?1024:(int)(frames-d); nova_render(e,mix+(size_t)d*2,n); d+=n;
            if((d % _pstep) < 1024) novaProgressSet(QString(), (int)(100*d/frames)); }
        outPcm.resize((int)(frames*2)); for(qint64 i=0;i<frames*2;i++) outPcm[(int)i]=mix[i];
        lenBeats=endBeat; free(mix); nova_destroy(e); freeClaps(claps); freeClaps(gclaps); return true;
    }
    void freezeTrack(int modelIdx, bool flatten){
        if(modelIdx<0||modelIdx>=proj.tracks.size()) return;
        Track& t=proj.tracks[modelIdx];
        if(t.isGroup){ statusBar()->showMessage("No se puede congelar un grupo",3000); return; }
        NovaProgressScope _prog(flatten?"Aplanando pista\u2026":"Congelando pista\u2026");
        QVector<float> pcm; double lenB=8;
        if(!renderTrackPcm(modelIdx,pcm,lenB) || pcm.isEmpty()){ statusBar()->showMessage("No se pudo renderizar la pista",3500); return; }
        pushUndo();
        int frames=pcm.size()/2; int NB=qBound(32, frames/256, 3000); QVector<float> pk(NB,0.0f);
        for(int i=0;i<frames;i++){ float v=std::fabs(pcm[(qint64)i*2]); int b=qMin(NB-1,(int)((qint64)i*NB/qMax(1,frames))); if(v>pk[b])pk[b]=v; }
        float mx=1e-4f; for(float v:pk) mx=qMax(mx,v); for(float&v:pk) v/=mx;
        Take tk; tk.name=QString("%1 (%2)").arg(t.name, flatten?"aplanada":"congelada");
        tk.color=QColor(0x6a,0x9a,0xd0); tk.peaks=pk; tk.pcm=pcm; tk.pcmCh=2; tk.startBeat=0; tk.lenBeat=qMax(0.25,lenB);
        if(!flatten){ t.frozen=true; t.frozenClips=t.clips; t.frozenDevices=t.devices; }
        else { t.frozen=false; t.frozenClips.clear(); t.frozenDevices.clear(); }
        t.clips.clear(); t.devices.clear();   // los efectos quedan integrados en la toma (render en seco)
        t.takes.clear(); t.takes.push_back(tk); t.hasTakes=true; t.takesShown=false;
        t.comp.clear(); t.setComp(0,qMax(0.25,lenB),0);
        // fader/pan/automatización se conservan: se aplican en vivo UNA vez sobre la toma seca.
        refreshProj(); needEngineRebuild=true; if(m_arr){ m_arr->recomputeGroupCounts(); m_arr->update(); }
        statusBar()->showMessage(flatten? QString("Pista \u00AB%1\u00BB aplanada a audio (efectos integrados)").arg(t.name)
                                        : QString("Pista \u00AB%1\u00BB congelada \u00B7 clic derecho \u2192 Descongelar para editarla").arg(t.name),5000);
    }
    void unfreezeTrack(int modelIdx){
        if(modelIdx<0||modelIdx>=proj.tracks.size()) return; Track& t=proj.tracks[modelIdx];
        if(!t.frozen){ statusBar()->showMessage("La pista no est\u00E1 congelada",2500); return; }
        pushUndo();
        t.clips=t.frozenClips; t.devices=t.frozenDevices;   // fader/pan/automatización nunca se tocaron
        t.frozenClips.clear(); t.frozenDevices.clear();
        t.takes.clear(); t.comp.clear(); t.hasTakes=false; t.frozen=false;
        refreshProj(); needEngineRebuild=true; if(m_arr){ m_arr->recomputeGroupCounts(); m_arr->update(); }
        statusBar()->showMessage(QString("Pista \u00AB%1\u00BB descongelada").arg(t.name),3000);
    }
    // Fusiona el comp (audio en seco de las tomas elegidas por regiones) en UN clip,
    // lo coloca en la pista y lo abre en el editor de onda.
    void compToClip(int modelIdx){
        if(modelIdx<0||modelIdx>=proj.tracks.size()) return;
        Track& t=proj.tracks[modelIdx];
        if(!t.hasTakes || t.comp.isEmpty()){ statusBar()->showMessage("Esta pista no tiene comp que llevar al editor",3500); return; }
        double minS=1e18, maxE=-1e18;
        for(const CompRegion& r:t.comp){ if(r.takeIndex<0||r.takeIndex>=t.takes.size()) continue; minS=qMin(minS,r.startBeat); maxE=qMax(maxE,r.endBeat); }
        if(maxE<=minS){ statusBar()->showMessage("El comp est\u00E1 vac\u00EDo",3000); return; }
        double lenB=maxE-minS;
        double fpb=60.0/(proj.bpm>0?proj.bpm:120)*48000.0;        // frames por beat
        qint64 totalFrames=(qint64)(lenB*fpb);
        if(totalFrames<=0){ statusBar()->showMessage("Comp demasiado corto",3000); return; }
        const int ch=2;
        // Límite de seguridad: evita reservas desorbitadas (p. ej. si una toma quedó con una
        // longitud inflada). 60 min a 48 kHz estéreo. Sin esto, una longitud absurda tiraba el programa.
        const qint64 MAXFR = (qint64)48000*60*60;
        if(totalFrames > MAXFR){
            statusBar()->showMessage(QString("El comp es demasiado largo (%1 min) \u2014 revisa la longitud de las tomas").arg(lenB*60.0/(proj.bpm>0?proj.bpm:120)/60.0,0,'f',0),6000);
            return;
        }
        QVector<float> buf;
        try { buf.resize((int)(totalFrames*ch)); }                // estéreo intercalado, en seco
        catch(...) { statusBar()->showMessage("No hay memoria suficiente para fusionar el comp",5000); return; }
        buf.fill(0.0f);
        bool any=false;
        for(const CompRegion& r:t.comp){
            if(r.takeIndex<0||r.takeIndex>=t.takes.size()) continue;
            const Take& tk=t.takes[r.takeIndex];
            if(tk.pcm.isEmpty()) continue;
            int tch=tk.pcmCh>0?tk.pcmCh:2; qint64 tfr=tk.pcm.size()/tch;
            double offBeat=r.startBeat - tk.startBeat;
            qint64 off=(qint64)(offBeat*fpb); qint64 n=(qint64)((r.endBeat-r.startBeat)*fpb);
            qint64 dst=(qint64)((r.startBeat-minS)*fpb);
            if(off<0){ qint64 sk=-off; dst+=sk; n-=sk; off=0; }
            if(off>=tfr||n<=0) continue; if(off+n>tfr) n=tfr-off;
            for(qint64 i=0;i<n;i++){
                qint64 d=dst+i; if(d<0||d>=totalFrames) continue;
                qint64 si=(off+i)*tch; if(si+ (tch>=2?1:0) >= tk.pcm.size()) break;
                float L=tk.pcm[si];
                float R=(tch>=2)? tk.pcm[si+1] : L;
                buf[(int)(d*ch)]=L; buf[(int)(d*ch+1)]=R;
            }
            any=true;
        }
        if(!any){ statusBar()->showMessage("Las tomas del comp no tienen audio real",3500); return; }
        pushUndo();
        qint64 frames=totalFrames; int NB=qBound(32,(int)(frames/256),3000); QVector<float> pk(NB,0.f);
        for(qint64 i=0;i<frames;i++){ float v=std::fabs(buf[(int)(i*ch)]); int b=qMin((qint64)NB-1,i*NB/qMax((qint64)1,frames)); if(v>pk[b])pk[b]=v; }
        float mx=1e-4f; for(float v:pk)mx=qMax(mx,v); for(float&v:pk)v/=mx;
        Clip c; c.name=t.name+" comp"; c.startBeat=minS; c.lenBeat=lenB;
        c.pcm=buf; c.pcmCh=ch; c.peaks=pk; c.srcBeat=0; c.srcLen=lenB; c.color=QColor(0x3a,0x8a,0xd0);
        t.takes.clear(); t.comp.clear(); t.hasTakes=false; t.takesShown=false;   // el comp pasa a ser el clip
        t.clips.clear(); t.clips.push_back(c);
        refreshProj(); needEngineRebuild=true; if(m_arr){ m_arr->recomputeGroupCounts(); m_arr->update(); }
        // abre el clip en el editor de onda
        Clip& cc=proj.tracks[modelIdx].clips[0];
        novaEditClip()=&cc; novaEditorWave(cc.peaks, cc.name); novaEditorBind();
        if(QStackedWidget*s=findChild<QStackedWidget*>("editorStack")) s->setCurrentIndex(0); // editor de onda
        if(QTabWidget*tw=findChild<QTabWidget*>("botTabs")) tw->setCurrentIndex(1);            // pestaña Editor
        statusBar()->showMessage(QString("Comp de \u00AB%1\u00BB llevado al editor como clip").arg(t.name),5000);
    }

    // ---- WARP POR TOMA: alinea los ataques de una toma a la rejilla ----
    void warpTakeToGrid(int ti, int tki){
        if(ti<0||ti>=proj.tracks.size()) return; Track& t=proj.tracks[ti];
        if(tki<0||tki>=t.takes.size()) return; Take& tk=t.takes[tki];
        if(tk.pcm.isEmpty()){ statusBar()->showMessage("Esa toma no tiene audio",3000); return; }
        int ch=tk.pcmCh>0?tk.pcmCh:2;
        pushUndo();
        QVector<float> w=novaWarpPcmToGrid(tk.pcm, ch, qMax(0.25,(double)tk.lenBeat), 4, 6); // rejilla 1/4
        if(w.size()>=ch){ tk.pcm=w; tk.warp=true;
            long nf=w.size()/ch; int NB=qBound(32,(int)(nf/256),2000); QVector<float> pk(NB,0.f);
            for(long i=0;i<nf;i++){ float v=std::fabs(w[i*ch]); int b=(int)qMin((qint64)NB-1,(qint64)i*NB/qMax((long)1,nf)); if(v>pk[b])pk[b]=v; }
            float mx=1e-4f; for(float v:pk)mx=qMax(mx,v); for(float&v:pk)v/=mx; tk.peaks=pk; }
        refreshProj(); needEngineRebuild=true; if(m_arr) m_arr->update();
        statusBar()->showMessage(QString("Toma %1 warpeada a la rejilla").arg(tki+1),3500);
    }

    // ---- WARP DE TODAS LAS TOMAS DEL COMP a la rejilla ----
    void warpAllTakesToGrid(int ti){
        if(ti<0||ti>=proj.tracks.size()) return; Track& t=proj.tracks[ti];
        if(t.takes.isEmpty()){ statusBar()->showMessage("Esta pista no tiene tomas que warpear",3000); return; }
        pushUndo(); int n=0;
        for(int k=0;k<t.takes.size();++k){ Take& tk=t.takes[k]; if(tk.pcm.isEmpty()) continue;
            int ch=tk.pcmCh>0?tk.pcmCh:2;
            QVector<float> w=novaWarpPcmToGrid(tk.pcm, ch, qMax(0.25,(double)tk.lenBeat), 4, 6);
            if(w.size()>=ch){ tk.pcm=w; tk.warp=true; n++;
                long nf=w.size()/ch; int NB=qBound(32,(int)(nf/256),2000); QVector<float> pk(NB,0.f);
                for(long i=0;i<nf;i++){ float v=std::fabs(w[i*ch]); int b=(int)qMin((qint64)NB-1,(qint64)i*NB/qMax((long)1,nf)); if(v>pk[b])pk[b]=v; }
                float mx=1e-4f; for(float v:pk)mx=qMax(mx,v); for(float&v:pk)v/=mx; tk.peaks=pk; } }
        refreshProj(); needEngineRebuild=true; if(m_arr) m_arr->update();
        statusBar()->showMessage(QString("Warpeadas %1 tomas a la rejilla").arg(n),4000);
    }
    // ---- VOLCADO DEL COMP A UNA PISTA DE AUDIO ----
    // Renderiza el comp elegido (los tramos de cada toma) en UN clip, lo ajusta a la
    // rejilla (warp) y lo mete en una PISTA DE AUDIO nueva. Las tomas se conservan para
    // seguir compilando; volver a volcar actualiza esa pista.
    void bounceCompToAudioTrack(int ti){
        if(ti<0||ti>=proj.tracks.size()) return; Track& t=proj.tracks[ti];
        if(!t.hasTakes || t.comp.isEmpty()){ statusBar()->showMessage("No hay comp que volcar",3500); return; }
        double minS=1e18,maxE=-1e18;
        for(const CompRegion& r:t.comp){ if(r.takeIndex<0||r.takeIndex>=t.takes.size())continue; minS=qMin(minS,qMax(0.0,r.startBeat)); maxE=qMax(maxE,r.endBeat); }
        if(maxE<=minS){ statusBar()->showMessage("El comp est\u00E1 vac\u00EDo",3000); return; }
        double lenB=maxE-minS, fpb=60.0/(proj.bpm>0?proj.bpm:120)*48000.0;
        qint64 totalFrames=(qint64)(lenB*fpb); const int ch=2;
        const qint64 MAXFR=(qint64)48000*60*60;
        if(totalFrames<=0||totalFrames>MAXFR){ statusBar()->showMessage("Comp con longitud inv\u00E1lida",4000); return; }
        QVector<float> buf;
        try{ buf.resize((int)(totalFrames*ch)); }catch(...){ statusBar()->showMessage("Sin memoria para el volcado",4000); return; }
        buf.fill(0.0f); bool any=false;
        for(const CompRegion& r:t.comp){
            if(r.takeIndex<0||r.takeIndex>=t.takes.size())continue; const Take& tk=t.takes[r.takeIndex];
            if(tk.pcm.isEmpty())continue; int tch=tk.pcmCh>0?tk.pcmCh:2; qint64 tfr=tk.pcm.size()/tch;
            double offBeat=r.startBeat-tk.startBeat; qint64 off=(qint64)(offBeat*fpb);
            qint64 n=(qint64)((r.endBeat-r.startBeat)*fpb); qint64 dst=(qint64)((qMax(0.0,r.startBeat)-minS)*fpb);
            if(off<0){ qint64 sk=-off; dst+=sk; n-=sk; off=0; }
            if(off>=tfr||n<=0)continue; if(off+n>tfr)n=tfr-off;
            for(qint64 i=0;i<n;i++){ qint64 d=dst+i; if(d<0||d>=totalFrames)continue; qint64 si=(off+i)*tch;
                if(si+1>=tk.pcm.size())break; buf[(int)(d*ch)]=tk.pcm[si]; buf[(int)(d*ch+1)]=(tch>=2)?tk.pcm[si+1]:tk.pcm[si]; }
            any=true;
        }
        if(!any){ statusBar()->showMessage("Las tomas del comp no tienen audio",3500); return; }
        pushUndo();
        // AJUSTE: warpea el comp resultante a la rejilla (los acordes caen clavados)
        QVector<float> w=novaWarpPcmToGrid(buf, ch, lenB, 4, 4); if(w.size()>=ch) buf=w;
        qint64 frames=buf.size()/ch;
        int NB=qBound(32,(int)(frames/256),3000); QVector<float> pk(NB,0.f);
        for(qint64 i=0;i<frames;i++){ float v=std::fabs(buf[(int)(i*ch)]); int b=(int)qMin((qint64)NB-1,i*NB/qMax((qint64)1,frames)); if(v>pk[b])pk[b]=v; }
        float mx=1e-4f; for(float v:pk)mx=qMax(mx,v); for(float&v:pk)v/=mx;
        Clip c; c.name=t.name+" (comp)"; c.startBeat=minS; c.lenBeat=(double)frames/fpb;
        c.pcm=buf; c.pcmCh=ch; c.peaks=pk; c.srcBeat=0; c.srcLen=c.lenBeat; c.color=QColor(0x3a,0x8a,0xd0);
        // ¿ya existe la pista de audio del volcado? reutilízala; si no, créala tras la pista comp
        QString audioName=t.name+" (audio)"; int dstTrack=-1;
        for(int i=0;i<proj.tracks.size();++i) if(proj.tracks[i].name==audioName){ dstTrack=i; break; }
        if(dstTrack<0){ Track at; at.name=audioName; at.kind=TrackKind::Audio; at.edge=QColor(0x3a,0x8a,0xd0);
            proj.tracks.insert(ti+1, at); dstTrack=ti+1; }
        proj.tracks[dstTrack].clips.clear(); proj.tracks[dstTrack].clips.push_back(c);
        refreshProj(); needEngineRebuild=true; if(m_arr){ m_arr->recomputeGroupCounts(); m_arr->update(); }
        statusBar()->showMessage(QString("Comp volcado y ajustado en la pista de audio \u00AB%1\u00BB").arg(audioName),5000);
    }
    // --- Desinstalar los plugins VST3 de NovaDAW del sistema (carpetas VST3 estándar) ---
    void uninstallPlugins(){
        // carpetas VST3 donde el instalador coloca los plugins
        QStringList dirs;
#ifdef _WIN32
        auto env=[](const char*k){ return QString::fromLocal8Bit(qgetenv(k)); };
        QString cpf=env("CommonProgramFiles"); if(cpf.isEmpty()) cpf=env("ProgramFiles")+"/Common Files";
        dirs << cpf+"/VST3";
        QString cpf32=env("CommonProgramFiles(x86)"); if(!cpf32.isEmpty()) dirs << cpf32+"/VST3";
        QString la=env("LOCALAPPDATA"); if(!la.isEmpty()) dirs << la+"/Programs/Common/VST3";
#else
        QString home=QDir::homePath();
        dirs << home+"/.vst3" << "/usr/lib/vst3" << "/usr/local/lib/vst3";
#endif
        // buscar los .vst3 de NovaDAW (empiezan por "Nova")
        struct Found{ QString path, name; };
        QVector<Found> found;
        for(const QString& dir : dirs){ QDir vd(dir); if(!vd.exists()) continue;
            for(const QFileInfo& fi : vd.entryInfoList(QStringList()<<"*.vst3", QDir::Dirs|QDir::Files|QDir::NoDotAndDotDot)){
                QString nm=fi.fileName();
                if(nm.startsWith("Nova", Qt::CaseInsensitive)){ bool dup=false; for(auto&f:found) if(f.path==fi.absoluteFilePath())dup=true;
                    if(!dup) found.push_back({fi.absoluteFilePath(), nm}); } } }
        if(found.isEmpty()){ QMessageBox::information(this,"Desinstalar plugins",
            "No se han encontrado plugins VST3 de NovaDAW instalados en el sistema.\n\nBuscado en:\n"+dirs.join("\n")); return; }
        // diálogo con casillas
        QDialog d(this); d.setWindowTitle("Desinstalar plugins VST3 de NovaDAW"); d.setMinimumWidth(460);
        QVBoxLayout* V=new QVBoxLayout(&d);
        V->addWidget(new QLabel("Selecciona los plugins que quieres desinstalar (se borran del sistema):"));
        QVector<QCheckBox*> cbs;
        for(const Found& f : found){ QCheckBox* cb=new QCheckBox(f.name+"   —   "+QDir::toNativeSeparators(f.path));
            cb->setChecked(true); V->addWidget(cb); cbs.push_back(cb); }
        QHBoxLayout* bh=new QHBoxLayout(); QPushButton* all=new QPushButton("Marcar todos"); QPushButton* none=new QPushButton("Ninguno");
        bh->addWidget(all); bh->addWidget(none); bh->addStretch(); V->addLayout(bh);
        connect(all,&QPushButton::clicked,[cbs]{ for(auto*c:cbs)c->setChecked(true); });
        connect(none,&QPushButton::clicked,[cbs]{ for(auto*c:cbs)c->setChecked(false); });
        QDialogButtonBox* bb=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        static_cast<QPushButton*>(bb->button(QDialogButtonBox::Ok))->setText("Desinstalar");
        V->addWidget(bb); connect(bb,&QDialogButtonBox::accepted,&d,&QDialog::accept); connect(bb,&QDialogButtonBox::rejected,&d,&QDialog::reject);
        if(d.exec()!=QDialog::Accepted) return;
        // borrar los marcados
        QStringList okList, failList;
        for(int i=0;i<found.size();++i){ if(!cbs[i]->isChecked()) continue;
            QFileInfo fi(found[i].path); bool ok=false;
            if(fi.isDir()){ QDir dd(found[i].path); ok=dd.removeRecursively(); }
            else ok=QFile::remove(found[i].path);
            if(ok) okList<<found[i].name; else failList<<found[i].name; }
        QString msg;
        if(!okList.isEmpty()) msg+=QString("Desinstalados (%1):\n  %2\n\n").arg(okList.size()).arg(okList.join("\n  "));
        if(!failList.isEmpty()) msg+=QString("No se pudieron borrar (%1):\n  %2\n\nEstán en una carpeta protegida del sistema. "
            "Cierra NovaDAW y ejecuta el DESINSTALADOR como administrador, o borra esas carpetas a mano.").arg(failList.size()).arg(failList.join("\n  "));
        if(msg.isEmpty()) msg="No se seleccionó ningún plugin.";
        if(!failList.isEmpty()) QMessageBox::warning(this,"Desinstalar plugins",msg);
        else QMessageBox::information(this,"Desinstalar plugins",msg);
    }
    void showPrefs(){
        QDialog d(this); d.setWindowTitle("Dispositivo de audio"); d.setMinimumWidth(420);
        QFormLayout *fl=new QFormLayout(&d);

        // --- backend ---
        QComboBox *drv=new QComboBox; drv->addItem("MME / waveOut (compatible)"); drv->addItem("ASIO (baja latencia \u2014 Focusrite, etc.)");
        drv->setCurrentIndex(g_backend); fl->addRow("Backend de audio:",drv);

        // --- drivers ASIO detectados ---
        QComboBox *dev=new QComboBox;
        int nd=nova_asio_num_drivers();
        for(int i=0;i<nd;i++){ const char* nm=nova_asio_driver_name(i); dev->addItem(nm?nm:"(driver)"); }
        if(nd==0) dev->addItem("(no se detectaron drivers ASIO)");
        dev->setCurrentIndex(qBound(0,g_asioDrv,qMax(0,dev->count()-1)));
        fl->addRow("Driver ASIO:",dev);

        QComboBox *sr=new QComboBox; sr->addItems({"44100 Hz","48000 Hz","88200 Hz","96000 Hz"}); sr->setCurrentIndex(1); fl->addRow("Frecuencia de muestreo:",sr);

        QLabel *info=new QLabel; info->setStyleSheet("color:#8a8a8a;font-size:10px;"); info->setWordWrap(true);
        info->setText(nd? "Selecciona ASIO + tu Focusrite para usar su driver nativo. El tama\u00F1o de b\u00FAfer (latencia) se ajusta desde el Panel de control del driver."
                        : "No se detectaron drivers ASIO en este equipo. Instala el driver Focusrite (o ASIO4ALL) y vuelve a abrir este di\u00E1logo.");
        fl->addRow(info);

        // botones auxiliares
        QHBoxLayout *aux=new QHBoxLayout;
        QPushButton *cp=new QPushButton("Panel de control ASIO\u2026");
        QPushButton *test=new QPushButton("Probar");
        aux->addWidget(cp); aux->addWidget(test); aux->addStretch();
        connect(cp,&QPushButton::clicked,[dev,this]{ int i=dev->currentIndex();
            if(nova_asio_control_panel(i)) statusBar()->showMessage("Panel de control del driver abierto",3000);
            else statusBar()->showMessage(QString("No se pudo abrir el panel: ")+nova_asio_last_error(),4000); });
        connect(test,&QPushButton::clicked,[drv,dev,sr,this]{
            if(drv->currentIndex()==1){ int rate=sr->currentText().split(' ').first().toInt();
                int lat=0,rs=0; if(nova_asio_start(g_engine,dev->currentIndex(),rate,&lat,&rs)){
                    statusBar()->showMessage(QString("ASIO OK: %1 \u00B7 b\u00FAfer %2 \u00B7 %3 Hz \u00B7 latencia %4 fr").arg(nova_asio_active_name()).arg(nova_asio_buffer_frames()).arg(rs).arg(lat),6000);
                    nova_asio_stop(); }
                else statusBar()->showMessage(QString("Fallo ASIO: ")+nova_asio_last_error(),6000);
            } else statusBar()->showMessage("Backend MME: no requiere prueba",3000); });
        fl->addRow(aux);

        QDialogButtonBox *bb=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        connect(bb,&QDialogButtonBox::accepted,&d,&QDialog::accept); connect(bb,&QDialogButtonBox::rejected,&d,&QDialog::reject);
        fl->addRow(bb);

        if(d.exec()==QDialog::Accepted){
            int newBackend = drv->currentIndex();
            int newDrv = dev->currentIndex();
            bool changed = (newBackend!=g_backend) || (newDrv!=g_asioDrv);
            g_backend=newBackend; g_asioDrv=newDrv;
            if(changed){
                // reiniciar el stream con el nuevo backend
                novaOutStop();
                if(novaOutStart(g_engine, sr->currentText().split(' ').first().toInt()))
                    statusBar()->showMessage("Audio reiniciado \u00B7 "+novaBackendLabel(),5000);
            } else statusBar()->showMessage("Ajustes de audio guardados \u00B7 "+novaBackendLabel(),4000);
            if(g_backendBtn) g_backendBtn->setText("Audio: "+novaBackendLabel());
        }
    }
    void addTrack(bool midi){
        Track t; t.name=QString(midi?"MIDI %1":"Audio %1").arg(proj.tracks.size()+1);
        t.edge = midi? QColor(0x6a,0x8a,0xc8) : QColor(0x8a,0x8a,0x8a);
        t.clips.push_back(Clip{t.name,0,16,t.edge,false,{}});
        proj.tracks.push_back(t);
        if(m_arr){ m_arr->updateGeometry(); m_arr->update(); }
    }
    void addTrackNamed(const QString& sound){
        // Si hay una pista de instrumento seleccionada, ASIGNA el instrumento a ESA pista;
        // si no, crea una pista nueva con ese instrumento y un clip MIDI vacío.
        int sel = m_arr? m_arr->selectedTrack() : -1;
        if(sel>=0 && sel<proj.tracks.size() && proj.tracks[sel].kind==TrackKind::Instrument){
            Track& t=proj.tracks[sel]; t.sound=sound;
            if(t.clips.isEmpty()) t.clips.push_back(Clip{sound,0,8,t.edge,false,{}});
            needEngineRebuild=true; dirty=true;
            if(m_arr) m_arr->update();
            if(DevicesView::instance) DevicesView::instance->showTrack(sel);   // muestra el instrumento en Dispositivos
            statusBar()->showMessage(QString("Instrumento «%1» asignado a «%2» · aparece en Dispositivos · doble clic en el clip = piano roll").arg(sound).arg(t.name),5000);
            return;
        }
        Track t; t.name=sound; t.kind=TrackKind::Instrument; t.sound=sound; t.edge=QColor(0x6a,0x8a,0xc8);
        t.clips.push_back(Clip{sound,0,8,t.edge,false,{}});
        proj.tracks.push_back(t);
        int newIdx=proj.tracks.size()-1;
        needEngineRebuild=true; dirty=true;
        if(m_arr){ m_arr->updateGeometry(); m_arr->setSelectedTrack(newIdx); m_arr->update(); }
        if(DevicesView::instance) DevicesView::instance->showTrack(newIdx);   // muestra el instrumento en Dispositivos
        if(MixerView::instance) MixerView::instance->rebuild();
        statusBar()->showMessage(QString("Pista de instrumento «%1» añadida · doble clic en su clip para dibujar notas").arg(sound),5000);
    }
public:
    MainWindow() : proj(startupProject()) {
        updateTitle(); resize(1500,900); setWindowIcon(QIcon(":/app.png"));
        nova_asio_set_hwnd((void*)winId());   // ventana para el init() del driver ASIO
        // El motor y el mezclador salen del ARREGLO: construye el motor desde proj
        // y arranca el audio antes de montar el transporte y el mezclador.
        g_proj=&proj;
        // arrancar con la Focusrite USB ASIO si está instalada (si no, MME)
        { int nd=nova_asio_num_drivers();
          for(int i=0;i<nd;i++){ const char* n=nova_asio_driver_name(i);
              QString s=n?QString::fromUtf8(n):QString();
              if(s.contains("Focusrite",Qt::CaseInsensitive) && s.contains("USB",Qt::CaseInsensitive)){ g_backend=1; g_asioDrv=i; break; } } }
        buildFromProject(g_engine, proj, &m_claps, &m_fxCtx, &m_groupClaps); novaOutStart(g_engine, 48000);
        QMenuBar *mb=menuBar();
        auto stat=[this](const QString&s){ statusBar()->showMessage(s,3000); };
        novaStatusFn()=[this](QString s){ statusBar()->showMessage(s,2500); };   // feedback global
        // --- barra de progreso global en la barra de estado (procesos de carga) ---
        {
            QWidget* pw=new QWidget; QHBoxLayout* pl=new QHBoxLayout(pw); pl->setContentsMargins(0,0,0,0); pl->setSpacing(6);
            QLabel* plbl=new QLabel; plbl->setStyleSheet("color:#dcdce0;");
            QProgressBar* pbar=new QProgressBar; pbar->setFixedSize(180,12); pbar->setTextVisible(false);
            pbar->setStyleSheet("QProgressBar{background:#111;border:1px solid #333;border-radius:3px;}QProgressBar::chunk{background:#4a9eff;border-radius:3px;}");
            pl->addWidget(plbl); pl->addWidget(pbar); pw->hide();
            statusBar()->addPermanentWidget(pw);
            novaProgFn()=[this,pw,plbl,pbar](QString msg,int pct){
                if(pct==-2){ pw->hide(); statusBar()->clearMessage(); }   // fin
                else {
                    if(!msg.isEmpty()) plbl->setText(msg);
                    if(pct<0){ pbar->setRange(0,0); }                      // indeterminado ("latiendo")
                    else { pbar->setRange(0,100); pbar->setValue(qBound(0,pct,100)); }
                    pw->show();
                }
                QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);  // repinta aunque la operación bloquee
            };
        }
        // despachador de acciones del editor (botones de la barra del editor)
        novaEditFn()=[this](QString id){
            if(!g_arranger){ statusBar()->showMessage("Abre un proyecto primero",2500); return; }
            if(id=="normalizar")      g_arranger->normalizeSelected();
            else if(id=="invertir")   g_arranger->reverseSelected();
            else if(id=="loop")       g_arranger->loopSelected();
            else if(id=="detectar")   g_arranger->toggleWarpSelected("Detección de ataques");
            else if(id=="encajar")    g_arranger->toggleWarpSelected("Encaje de tempo (Warp)");
            else if(id=="warptr")     g_arranger->toggleWarpSelected("Warp");
            else if(id=="cuantataques") g_arranger->quantizeClipStarts();
            else if(id=="grabar"){ toggleRecord(); return; }
            else if(id=="transcribir") audioToMidi();
            else if(id=="stems")      statusBar()->showMessage("Separación de stems: requiere el backend de IA (GPU) en tu PC",4000);
            else statusBar()->showMessage("Acción: "+id,2000);
            needEngineRebuild=true;
        };
        novaOpenAudioFn()=[this]{ showPrefs(); };   // el botón de audio de la barra abre el diálogo
        // un control del editor cambió el clip -> aplicar al motor y refrescar
        // repintado visual en vivo (sin reconstruir el motor): recorte de loop sincronizado con el clip
        novaViewsRepaintFn()=[this]{ if(g_arranger) g_arranger->update();
            if(SessionView::instance) SessionView::instance->update(); dirty=true; };
        novaClipEditedFn()=[this]{ needEngineRebuild=true; dirty=true; if(g_arranger) g_arranger->update();
            if(Clip*c=novaEditClip())
                statusBar()->showMessage(QString("Clip \u00AB%1\u00BB: gan %2 dB \u00B7 transp %3 st \u00B7 afin %4 \u00B7 warp %5")
                    .arg(c->name).arg(c->gainDb,0,'f',0).arg(c->transpose).arg(c->detune).arg(c->warp?"on":"off"),2500);
            // aplicar YA: si está sonando, reconstruir en vivo; si no, en el próximo Play
            if(m_tr && m_tr->playing) rebuildEngineFromProject(); };
        // ---------- PANTALLA DE PLUGIN (cada plugin su gráfica) ----------
        // ---------- EDITOR DEL INSTRUMENTO (BAJO): interfaz con mandos de sonido ----------
        novaOpenInstrumentFn()=[this](int track){
            if(track<0||track>=proj.tracks.size()) return;
            Track& t=proj.tracks[track];
            QDialog* dl=new QDialog(this); dl->setWindowTitle("Instrumento · "+t.name);
            dl->setMinimumWidth(620);
            dl->setStyleSheet("QDialog{background:#17130f;} QLabel{color:#e8dcc8;} "
                "QComboBox{background:#2a2017;color:#f0e6d6;border:1px solid #7a5a2a;border-radius:4px;padding:3px 8px;}");
            QVBoxLayout* V=new QVBoxLayout(dl); V->setContentsMargins(18,16,18,16); V->setSpacing(12);
            // cabecera con estética de bajo
            QFrame* head=new QFrame; head->setStyleSheet("QFrame{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #3a2a18,stop:1 #221a12);border:1px solid #8a6a3a;border-radius:6px;}");
            QHBoxLayout* hh=new QHBoxLayout(head); hh->setContentsMargins(16,12,16,12);
            QLabel* bigt=new QLabel("\xF0\x9F\x8E\xB8  BAJO"); bigt->setStyleSheet("color:#e0b43c;font-size:22px;font-weight:bold;letter-spacing:2px;border:0;");
            hh->addWidget(bigt); hh->addStretch();
            QComboBox* voz=new QComboBox;
            voz->addItems({"Bajo Growly (muestreado)","Bajo Swag (muestreado)","Bajo el\u00E9ctrico p\u00FAa","Bajo el\u00E9ctrico dedos","Bajo el\u00E9ctrico pisado","Bajo el\u00E9ctrico brillante","Bajo sub redondo","Bajo saturado","Reese"});
            int vi=voz->findText(t.sound); if(vi>=0) voz->setCurrentIndex(vi);
            QLabel* vl=new QLabel("Voz:"); vl->setStyleSheet("color:#c8921e;font-weight:bold;border:0;");
            hh->addWidget(vl); hh->addWidget(voz);
            V->addWidget(head);
            // fila de mandos
            QFrame* panel=new QFrame; panel->setStyleSheet("QFrame{background:#1f1813;border:1px solid #4a3a28;border-radius:6px;}");
            QHBoxLayout* kl=new QHBoxLayout(panel); kl->setContentsMargins(16,16,16,16); kl->setSpacing(10);
            auto accent=QColor(0xd0,0x92,0x2a);
            auto mkKnob=[&](const QString&cap,double val,std::function<void(double)> set){
                Knob* k=new Knob(cap, QString::number((int)(val*100))+"%", val); k->setAccent(accent); k->rad=20; k->setFixedSize(84,78);
                k->onChange=[k,set](float n){ k->setVal(QString::number((int)(n*100))+"%"); set(n); };
                kl->addWidget(k); };
            mkKnob("TONO",      t.iTono,       [this,&t](double n){ t.iTono=n; needEngineRebuild=true; dirty=true; if(m_tr&&m_tr->playing) rebuildEngineFromProject(); updateLiveInstrument(); });
            mkKnob("ATAQUE",    t.iAtaque,     [this,&t](double n){ t.iAtaque=n; needEngineRebuild=true; dirty=true; if(m_tr&&m_tr->playing) rebuildEngineFromProject(); updateLiveInstrument(); });
            mkKnob("LIBERACI\u00D3N",t.iLiberacion,[this,&t](double n){ t.iLiberacion=n; needEngineRebuild=true; dirty=true; if(m_tr&&m_tr->playing) rebuildEngineFromProject(); updateLiveInstrument(); });
            mkKnob("PEGADA",    t.iPegada,     [this,&t](double n){ t.iPegada=n; needEngineRebuild=true; dirty=true; if(m_tr&&m_tr->playing) rebuildEngineFromProject(); updateLiveInstrument(); });
            mkKnob("DRIVE",     t.iDrive,      [this,&t](double n){ t.iDrive=n; needEngineRebuild=true; dirty=true; if(m_tr&&m_tr->playing) rebuildEngineFromProject(); updateLiveInstrument(); });
            mkKnob("NIVEL",     t.iNivel,      [this,&t](double n){ t.iNivel=n; needEngineRebuild=true; dirty=true; if(m_tr&&m_tr->playing) rebuildEngineFromProject(); updateLiveInstrument(); });
            V->addWidget(panel);
            QLabel* tip=new QLabel("TONO: brillo \u00B7 ATAQUE/LIBERACI\u00D3N: envolvente \u00B7 PEGADA: p\u00FAa \u00B7 DRIVE: carácter \u00B7 NIVEL: volumen");
            tip->setStyleSheet("color:#9a8a6a;font-size:10px;"); tip->setWordWrap(true); V->addWidget(tip);
            connect(voz,QOverload<int>::of(&QComboBox::currentIndexChanged),[this,&t,voz,track](int){
                t.sound=voz->currentText(); needEngineRebuild=true; dirty=true;
                if(DevicesView::instance) DevicesView::instance->showTrack(track);
                if(m_tr&&m_tr->playing) rebuildEngineFromProject(); });
            dl->show();
        };
        novaOpenPluginUIFn()=[this](int track,int dev,QString name){
            if(track<0||track>=proj.tracks.size()) return;
            if(dev<0||dev>=proj.tracks[track].devices.size()) return;
            Device* dptr=&proj.tracks[track].devices[dev];
            int tt=track, dd=dev;
            // el handle vivo se re-resuelve en cada cambio (seguro ante reconstrucciones del motor)
            auto resolve=[tt,dd]()->NovaVst3*{ return novaLiveVst3At(tt,dd); };
            if(!resolve()){
                // no está sonando: forzar una construcción para poder leer/mapear parámetros
                if(!(m_tr && m_tr->playing)) rebuildEngineFromProject();
            }
            novaShowPluginEditor(this, name, resolve, dptr, [this]{ dirty=true; });
        };
        // ---------- ARCHIVO ----------
        QMenu *arch=mb->addMenu("Archivo");
        arch->addAction("Nuevo proyecto\tCtrl+N", [this](){ doNew(); });
        arch->addAction("Abrir proyecto...\tCtrl+O", [this](){
            QString p=QFileDialog::getOpenFileName(this,"Abrir proyecto","","NovaDAW (*.ndaw);;Todos (*.*)");
            if(p.isEmpty())return;
            NovaProgressScope _prog("Abriendo proyecto\u2026");
            if(openProjectFrom(p)){ dirty=false; statusBar()->showMessage("Proyecto abierto: "+p,4000); }
            else QMessageBox::warning(this,"Abrir proyecto","No se pudo leer el archivo:\n"+p+"\n\nNo contiene pistas en un formato reconocido. Tu proyecto actual no se ha modificado."); });
        m_recentMenu = arch->addMenu("Abrir reciente");   // lista de proyectos abiertos recientemente
        rebuildRecentMenu();
        auto doSave=[this](){ QString p=QFileDialog::getSaveFileName(this,"Guardar proyecto",(m_projPath.isEmpty()? proj.name+".ndaw" : m_projPath),"NovaDAW (*.ndaw)");
            if(p.isEmpty())return; bool ok=saveProjectTo(p); if(ok){ dirty=false; updateTitle(); addRecentFile(m_projPath); } statusBar()->showMessage(ok?("Proyecto guardado: "+m_projPath):"Error al guardar",4000); };
        arch->addAction("Guardar proyecto...\tCtrl+S", this, doSave);
        arch->addAction("Guardar como...", this, doSave);
        arch->addAction("Guardar copia de seguridad ahora", [this]{
            if(m_projPath.isEmpty()){ statusBar()->showMessage("Guarda el proyecto primero para poder hacer copias",3500); return; }
            bool wasDirty=dirty; dirty=true; autoBackup(); dirty=wasDirty; });
        arch->addSeparator();
        arch->addAction("Importar audio...", [this](){ QString p=QFileDialog::getOpenFileName(this,"Importar audio","","Audio WAV (*.wav);;Todos (*.*)");
            if(!p.isEmpty()) importAudio(p); });
        arch->addAction("Exportar audio...", [this](){ showExportAudio(); });
        arch->addAction("Exportar MIDI (Piano Roll)...", [this](){
            QString path=QFileDialog::getSaveFileName(this,"Exportar MIDI","NovaDAW3.mid","MIDI (*.mid)");
            if(path.isEmpty()) return; bool ok = PianoRoll::active && MidiOut::write(path, PianoRoll::active->exportNotes(), proj.bpm);
            statusBar()->showMessage(ok? ("MIDI exportado: "+path) : "No hay notas que exportar", 5000); });
        arch->addAction("Exportar stems (por pista)...", [this,stat](){ stat("Exportar stems (render por pista en Windows)"); });
        arch->addSeparator();
        arch->addAction("Salir\tCtrl+Q", [this](){ close(); });
        // ---------- EDITAR ----------
        QMenu *ed=mb->addMenu("Editar");
        ed->addAction("Deshacer\tCtrl+Z", [this]{ doUndo(); });
        ed->addAction("Rehacer\tCtrl+Shift+Z", [this]{ doRedo(); });
        ed->addAction("Historial...", [this]{ showHistory(); });
        ed->addSeparator();
        ed->addAction("Cortar\tCtrl+X", [this]{ if(m_arr){ pushUndo(); m_arr->cutSel(); } });
        ed->addAction("Copiar\tCtrl+C", [this]{ if(m_arr) m_arr->copySel(); });
        ed->addAction("Pegar\tCtrl+V", [this]{ if(m_arr){ pushUndo(); m_arr->pasteClip(); } });
        ed->addAction("Duplicar\tCtrl+D", [this]{ if(m_arr){ pushUndo(); m_arr->duplicateSelected(); } });
        ed->addAction("Borrar\tSupr", [this]{ if(m_arr){ pushUndo(); m_arr->deleteSelected(); } });
        ed->addSeparator();
        ed->addAction("Seleccionar todo\tCtrl+A", [this]{ if(m_arr) m_arr->selectAll(); });
        // ---------- CREAR ----------
        QMenu *crear=mb->addMenu("Crear");
        crear->addAction("Pista de audio", [this](){ pushUndo(); addTrack(false); });
        crear->addAction("Pista de instrumento (MIDI)", [this](){ pushUndo(); addTrack(true); });
        crear->addAction("Capturar MIDI (lo \u00FAltimo tocado)", [this](){ captureMidi(); });
        crear->addAction("Grabar sesi\u00F3n en el arreglo", [this](){ sessionToArrangement(); });
        crear->addAction("Pista de retorno", [this,stat](){ pushUndo();
            Track t; t.name=QString("Retorno %1").arg(QChar('A'+ (int)std::count_if(proj.tracks.begin(),proj.tracks.end(),[](const Track&x){return x.kind==TrackKind::Return;})));
            t.kind=TrackKind::Return; t.edge=QColor(0x5a,0x9a,0xd0); proj.tracks.push_back(t);
            refreshProj(); stat("Pista de retorno creada"); });
        crear->addAction("Grupo de pistas", [this,stat](){ pushUndo();
            Track g; g.name="Grupo"; g.isGroup=true; g.childCount=0; g.edge=QColor(0x8a,0x8a,0x8a); g.collapsed=false;
            proj.tracks.push_back(g); refreshProj(); stat("Grupo creado (arrastra pistas dentro o usa 'Meter en grupo')"); });
        crear->addSeparator();
        crear->addAction("Insertar silencio", [this,stat](){ if(m_arr){ pushUndo();
            double bar=proj.tsNum>0?proj.tsNum:4; m_arr->insertSilenceAtPlayhead(bar);
            stat("Silencio insertado (1 compás) en el cabezal"); } });
        crear->addAction("A\u00F1adir escena", [this,stat](){ stat("Escena a\u00F1adida"); });
        crear->addAction("A\u00F1adir localizador", [this,stat](){ if(m_arr){ pushUndo(); m_arr->addLocatorAtPlayhead(); } });
        // ---------- VER ----------
        QMenu *vmenu=mb->addMenu("Ver");
        auto setMain=[this](int i){ if(QStackedWidget*s=findChild<QStackedWidget*>("mainStack")){ s->setCurrentIndex(i);
            if(m_tr&&m_tr->viewGroup){ if(QAbstractButton*b=m_tr->viewGroup->button(i)) b->setChecked(true); } } };
        vmenu->addAction("Lanzador (Session)", [setMain]{ setMain(0); });
        vmenu->addAction("Arreglo (Panel)", [setMain]{ setMain(1); });
        vmenu->addAction("Grabador", [setMain]{ setMain(2); });
        vmenu->addSeparator();
        auto setBottom=[this](int i){ if(QTabWidget*t=findChild<QTabWidget*>()) t->setCurrentIndex(i); };
        vmenu->addAction("Dispositivos", [setBottom]{ setBottom(0); });
        vmenu->addAction("Editor", [setBottom]{ setBottom(1); });
        vmenu->addAction("Mezclador", [setBottom]{ setBottom(2); });
        vmenu->addSeparator();
        QAction *browAct=vmenu->addAction("Ocultar navegador");
        browAct->setCheckable(true);
        connect(browAct,&QAction::toggled,[this](bool hide){
            if(QWidget*b=findChild<QWidget*>("mainBrowser")) b->setVisible(!hide); });
        vmenu->addSeparator();
        QAction *fsAct=vmenu->addAction("Pantalla completa\tF11");
        connect(fsAct,&QAction::triggered,[this](){ if(isFullScreen()) showNormal(); else showFullScreen(); });
        new QShortcut(QKeySequence(Qt::Key_F11), this, [this](){ if(isFullScreen()) showNormal(); else showFullScreen(); });
        // ---------- ATAJOS REALES (alineados con Ableton Live) ----------
        // El texto "\tCtrl+D" del menú NO vincula la tecla en Qt; aquí se crean los atajos de verdad.
        auto SC=[this](QKeySequence k, std::function<void()> fn){
            QShortcut* s=new QShortcut(k,this); s->setContext(Qt::ApplicationShortcut);
            connect(s,&QShortcut::activated,this,fn); };
        SC(QKeySequence(Qt::CTRL+Qt::Key_N), [this]{ doNew(); });
        SC(QKeySequence(Qt::CTRL+Qt::Key_S), [this,doSave]{ doSave(); });
        SC(QKeySequence(Qt::CTRL+Qt::Key_Z), [this]{ doUndo(); });
        SC(QKeySequence(Qt::CTRL+Qt::SHIFT+Qt::Key_Z), [this]{ doRedo(); });
        SC(QKeySequence(Qt::CTRL+Qt::Key_D), [this]{ if(m_arr){ pushUndo(); m_arr->duplicateSelected(); } });
        SC(QKeySequence(Qt::CTRL+Qt::Key_X), [this]{ if(m_arr){ pushUndo(); m_arr->cutSel(); } });
        SC(QKeySequence(Qt::CTRL+Qt::Key_C), [this]{ if(m_arr) m_arr->copySel(); });
        SC(QKeySequence(Qt::CTRL+Qt::Key_V), [this]{ if(m_arr){ pushUndo(); m_arr->pasteClip(); } });
        SC(QKeySequence(Qt::Key_Delete),     [this]{ if(m_arr){ pushUndo(); m_arr->deleteSelected(); } });
        SC(QKeySequence(Qt::Key_Backspace),  [this]{ if(m_arr){ pushUndo(); m_arr->deleteSelected(); } });
        SC(QKeySequence(Qt::CTRL+Qt::Key_A), [this]{ if(m_arr) m_arr->selectAll(); });
        SC(QKeySequence(Qt::CTRL+Qt::Key_E), [this]{ if(m_arr){ pushUndo(); m_arr->splitAtPlayhead(); } });   // Partir (Ableton: Ctrl+E)
        SC(QKeySequence(Qt::CTRL+Qt::Key_J), [this]{ if(m_arr){ pushUndo(); m_arr->consolidateSelected(); } }); // Consolidar
        SC(QKeySequence(Qt::CTRL+Qt::Key_L), [this]{ if(m_arr){ pushUndo(); m_arr->loopSelected(); } });        // Bucle sobre selección
        SC(QKeySequence(Qt::CTRL+Qt::Key_R), [this]{ if(m_arr){ pushUndo(); m_arr->reverseSelected(); } });     // Invertir
        SC(QKeySequence(Qt::Key_Space),      [this]{ if(m_tr) m_tr->togglePlay(); });                           // Reproducir/Parar
        SC(QKeySequence(Qt::Key_F2),         [this]{ if(!m_arr) return; int i=m_arr->selectedTrack();          // Renombrar pista (F2)
            if(i<0||i>=proj.tracks.size()){ statusBar()->showMessage("Selecciona una pista para renombrar (F2)",2500); return; }
            bool ok; QString s=QInputDialog::getText(this,"Renombrar pista","Nombre:",QLineEdit::Normal,proj.tracks[i].name,&ok);
            if(ok){ pushUndo(); proj.tracks[i].name=s; refreshProj(); } });
        // rejilla: Ctrl+1 más fina / Ctrl+2 más gruesa / Ctrl+4 encaje on-off (como Ableton)
        auto gi=std::make_shared<int>(2);
        SC(QKeySequence(Qt::CTRL+Qt::Key_1), [this,gi]{ static const double gv[]={1.0,0.5,0.25,0.125,0.0625};
            *gi=qMin(4,*gi+1); if(m_arr){ m_arr->setSnap(gv[*gi]); statusBar()->showMessage("Rejilla más fina",1200);} });
        SC(QKeySequence(Qt::CTRL+Qt::Key_2), [this,gi]{ static const double gv[]={1.0,0.5,0.25,0.125,0.0625};
            *gi=qMax(0,*gi-1); if(m_arr){ m_arr->setSnap(gv[*gi]); statusBar()->showMessage("Rejilla más gruesa",1200);} });
        { auto snapOn=std::make_shared<bool>(true); auto lastSnap=std::make_shared<double>(0.25);
          SC(QKeySequence(Qt::CTRL+Qt::Key_4), [this,snapOn,lastSnap]{ *snapOn=!*snapOn;
            if(m_arr){ m_arr->setSnap(*snapOn?*lastSnap:0.0); statusBar()->showMessage(*snapOn?"Encaje activado":"Encaje desactivado",1200);} }); }
        // ---------- OPCIONES ----------
        QMenu *op=mb->addMenu("Opciones");
        op->addAction("Tempo (BPM)...", [this](){
            bool ok; double b=QInputDialog::getDouble(this,"Tempo","BPM:",proj.bpm,20,300,1,&ok);
            if(ok && m_tr){ m_tr->setBpm(b); proj.bpm=b; } });
        op->addAction("Comp\u00E1s...", [this](){ bool ok;
            int num=QInputDialog::getInt(this,"Comp\u00E1s","Numerador:",proj.tsNum,1,16,1,&ok); if(!ok)return;
            int den=QInputDialog::getInt(this,"Comp\u00E1s","Denominador:",proj.tsDen,1,32,1,&ok); if(!ok)return;
            proj.tsNum=num; proj.tsDen=den; statusBar()->showMessage(QString("Comp\u00E1s %1/%2").arg(num).arg(den),3000); });
        op->addAction("Automatizaci\u00F3n de tempo...", [this](){ showTempoMap(); });
        { QAction* stm=op->addAction("Streaming de disco (proyectos grandes)");
          stm->setCheckable(true); stm->setChecked(g_streamingOn);
          connect(stm,&QAction::triggered,[this](bool on){ g_streamingOn=on;
            statusBar()->showMessage(on? "Streaming de disco activado: los clips grandes se leen del disco (menos RAM). Se aplica al reproducir."
                                        : "Streaming de disco desactivado: todo el audio se carga en RAM.", 5000);
            if(m_tr && m_tr->playing) rebuildEngineFromProject(); }); }
        op->addAction("Compensaci\u00F3n de grabaci\u00F3n (ms)...", [this](){
            bool ok; int v=QInputDialog::getInt(this,"Compensaci\u00F3n de grabaci\u00F3n",
                "Adelanta lo grabado estos ms para que caiga en la rejilla.\n"
                "(Por defecto: la latencia que reporta tu ASIO. Súbelo si grabas tarde,\n"
                " bájalo si queda adelantado. Prueba y ajusta a oído.)",
                g_recCompMs, 0, 2000, 5, &ok);
            if(ok){ g_recCompMs=v; g_recCompUser=true;
                statusBar()->showMessage(QString("Compensaci\u00F3n de grabaci\u00F3n: %1 ms").arg(v),4000); } });
        op->addAction("Auto-warp global (warpear todos los clips)", [this](){ autoWarpAll(); });
        { QMenu *lq=op->addMenu("Cuantizaci\u00F3n de lanzamiento");
          struct LQ{const char*t; double b;}; LQ lqs[]={{"Ninguna",0.0},{"1/16",0.25},{"1/8",0.5},{"1/4",1.0},
            {"1/2 comp\u00E1s",2.0},{"1 comp\u00E1s",4.0},{"2 compases",8.0},{"4 compases",16.0}};
          for(auto&q:lqs){ QString t=q.t; double b=q.b; QAction*ac=lq->addAction(t); ac->setCheckable(true);
            ac->setChecked(qAbs(novaLaunchQuant()-b)<1e-6);
            connect(ac,&QAction::triggered,[this,b,t]{ novaLaunchQuant()=b;
                statusBar()->showMessage("Cuantizaci\u00F3n de lanzamiento: "+t,2500); }); } }
        QMenu *rej=op->addMenu("Rejilla de encaje");
        struct GI{const char*t; double b;}; GI gis[]={{"1/4",1.0},{"1/8",0.5},{"1/16",0.25},{"1/32",0.125},{"Desactivada",0.0}};
        for(auto&gi:gis){ QString t=gi.t; double b=gi.b; rej->addAction(t,[this,b]{ if(m_arr) m_arr->setSnap(b); statusBar()->showMessage("Rejilla fijada",1500); }); }
        op->addSeparator();
        QAction *metA=op->addAction("Metr\u00F3nomo"); metA->setCheckable(true);
        connect(metA,&QAction::toggled,[](bool on){ if(g_engine) nova_set_metro(g_engine,on); });
        QAction *ciA=op->addAction("Cuenta atr\u00E1s al grabar"); ciA->setCheckable(true);
        connect(ciA,&QAction::toggled,[this](bool on){ m_countIn=on; if(g_engine) nova_set_metro(g_engine,on?1:nova_get_metro(g_engine));
            statusBar()->showMessage(on?"Cuenta atr\u00E1s al grabar: ON (1 comp\u00E1s)":"Cuenta atr\u00E1s: OFF",2500); });
        QAction *puA=op->addAction("Punch in/out (grabar solo el bucle)"); puA->setCheckable(true);
        connect(puA,&QAction::toggled,[this](bool on){ m_punch=on;
            statusBar()->showMessage(on?"Punch in/out: ON \u00B7 al grabar, entra en el inicio del bucle y corta al final":"Punch in/out: OFF",3500); });
        QAction *monA=op->addAction("Monitorizar entrada"); monA->setCheckable(true);
        op->addSeparator();
        QAction *themeAct=op->addAction("Tema carb\u00F3n (gris oscuro)");
        themeAct->setCheckable(true); themeAct->setChecked(novaLight());
        connect(themeAct,&QAction::toggled,[](bool on){ novaLight()=on; qApp->setStyleSheet(appStyle());
            for(QWidget*w: qApp->allWidgets()) w->update(); });
        op->addAction("Groove Pool...", [this](){ showGroovePool(); });
        op->addAction("Swing / Groove...", [this](){ bool ok;
            int cur = g_engine? (int)(nova_get_swing(g_engine)/0.66*100.0):0;
            int sw=QInputDialog::getInt(this,"Swing / Groove","Cantidad de swing (%):",cur,0,100,1,&ok);
            if(ok){ proj.swing=sw/100.0*0.66; if(g_engine) nova_set_swing(g_engine, proj.swing); statusBar()->showMessage(QString("Swing fijado al %1%").arg(sw),3000); } });
        op->addAction("Volumen del metr\u00F3nomo...", [this](){ bool ok;
            int v=QInputDialog::getInt(this,"Metr\u00F3nomo","Volumen (%):",70,0,100,1,&ok);
            if(ok) statusBar()->showMessage(QString("Volumen del metr\u00F3nomo: %1%").arg(v),3000); });
        op->addAction("Control remoto MIDI (MIDI learn)...", [this](){ showMidiMap(); });
        { QAction*mc=op->addAction("Enviar MIDI clock (sincronización)"); mc->setCheckable(true);
          connect(mc,&QAction::toggled,[this](bool on){ m_midiClock=on;
            if(on){ if(!nova_midiout_open()){ statusBar()->showMessage("No hay salida MIDI para el clock",4000); }
                else statusBar()->showMessage(QString("MIDI clock ON → «%1» (24 PPQN)").arg(nova_midiout_name()),4000); }
            else { nova_midiout_stop(); statusBar()->showMessage("MIDI clock OFF",2500); } }); }
        { QAction*ms=op->addAction("Sincronizar al tempo externo (MIDI Clock IN / Link)"); ms->setCheckable(true);
          connect(ms,&QAction::toggled,[this](bool on){ m_midiClockIn=on;
            if(on){ if(!nova_midi_is_open()) nova_midi_open();
                statusBar()->showMessage("Sync IN ON · NovaDAW seguirá el tempo y el play/stop del MIDI Clock entrante",5000); }
            else statusBar()->showMessage("Sync IN OFF",2500); }); }
        op->addAction("Dispositivo de audio (ASIO / Focusrite)...", [this](){ showPrefs(); });
        op->addAction("Desinstalar plugins VST3 de NovaDAW...", [this](){ uninstallPlugins(); });
        op->addAction("Preferencias...", [this](){ showPrefs(); });
        // ---------- AYUDA ----------
        QMenu *ayuda=mb->addMenu("Ayuda");
        ayuda->addAction("Atajos de teclado...", [this](){ showShortcuts(); });
        ayuda->addAction("Manual", [this,stat](){ stat("Manual: ver LEEME.txt en la carpeta del programa"); });
        ayuda->addAction("Acerca de NovaDAW3", [this](){
            QMessageBox::about(this,"NovaDAW3",
                QString("NovaDAW3 (Qt) v%1 \u00B7 motor en C\n\nDAW estilo Ableton Live:\n"
                "\u2022 Lanzador, Arreglo y Grabador\n"
                "\u2022 Grupos plegables, ondas reales, automatizaci\u00F3n con curvas\n"
                "\u2022 Mezclador con entradas Maschine, env\u00EDos, retornos y crossfader\n"
                "\u2022 Editor con caja de clip, piano roll y velocidad, partitura y tablatura\n"
                "\u2022 27 sintes, 6 bater\u00EDas, 6 efectos (incl. autotune)\n"
                "\u2022 Exportar WAV/MIDI, guardar/abrir .ndaw\n\n"
                "\u00A9 Eduardo \u00B7 n\u00FAcleo de audio en C, interfaz en C++/Qt").arg(NOVADAW_VERSION));
        });
        QWidget *central=new QWidget; setCentralWidget(central);
        QVBoxLayout *root=new QVBoxLayout(central); root->setContentsMargins(0,0,0,0); root->setSpacing(0);
        m_tr=new Transport(proj); root->addWidget(m_tr);
        // reflejar el backend real (p.ej. Focusrite USB ASIO) en el botón de audio
        QTimer::singleShot(0,this,[]{ if(g_backendBtn) g_backendBtn->setText("Audio: "+novaBackendLabel()); });
        // al pulsar Play, si el arreglo cambio, reconstruye el motor para que suene lo editado
        m_tr->onBeforePlay=[this]{ if(needEngineRebuild) rebuildEngineFromProject(); };
        m_tr->onLive=[this](bool){ updateLiveInstrument(); };
        // COPIA DE SEGURIDAD automática cada 5 minutos (si hay cambios y el proyecto ya está guardado)
        { QTimer* bk=new QTimer(this); QObject::connect(bk,&QTimer::timeout,[this]{ autoBackup(); }); bk->start(5*60*1000); }
        // al cambiar el tempo: actualiza el proyecto y marca para rehacer (warpea los clips)
        m_tr->onBpm=[this](double b){ if(b>0 && std::fabs(proj.bpm-b)>0.001){ proj.bpm=b; needEngineRebuild=true; } };
        m_tr->onRecord=[this]{ toggleRecord(); };

        QFrame *bar=new QFrame; bar->setFixedHeight(26); bar->setObjectName("edTool");
        QHBoxLayout *bh=new QHBoxLayout(bar); bh->setContentsMargins(10,0,10,0); bh->setSpacing(6);
        QLabel *hint=new QLabel("Ctrl+clic: selecci\u00F3n m\u00FAltiple de pistas \u00B7 zoom 100%");
        hint->setStyleSheet("color:#666;font-size:10px;"); bh->addWidget(hint); bh->addStretch();
        QLabel *ec=new QLabel("Editar clip:"); ec->setStyleSheet("color:#888;"); bh->addWidget(ec);
        // barra de edicion de clip: BOTONES REALES conectados al arreglo
        auto toolBtn=[&](const QString&txt,const QString&tip,std::function<void()> fn){
            QPushButton *b=new QPushButton(txt); b->setCursor(Qt::PointingHandCursor); b->setToolTip(tip); b->setFlat(true);
            b->setStyleSheet("QPushButton{color:#b8b8be;border:0;padding:1px 6px;background:transparent;}"
                             "QPushButton:hover{color:#e8b200;}");
            QObject::connect(b,&QPushButton::clicked,fn); bh->addWidget(b); return b; };
        toolBtn("Cortar","Cortar clip seleccionado (Ctrl+X)",[this]{ if(m_arr){ pushUndo(); m_arr->cutSel(); } });
        toolBtn("Copiar","Copiar clip seleccionado (Ctrl+C)",[this]{ if(m_arr) m_arr->copySel(); });
        toolBtn("Pegar","Pegar (Ctrl+V)",[this]{ if(m_arr){ pushUndo(); m_arr->pasteClip(); } });
        toolBtn("Duplicar","Duplicar (Ctrl+D)",[this]{ if(m_arr){ pushUndo(); m_arr->duplicateSelected(); } });
        toolBtn("Partir","Partir en el cabezal (Ctrl+E)",[this]{ if(m_arr){ pushUndo(); m_arr->splitAtPlayhead(); } });
        { QPushButton *tj=new QPushButton("\u2702 Tijera"); tj->setCheckable(true); tj->setCursor(Qt::PointingHandCursor);
          tj->setToolTip("Herramienta tijera: haz clic en un clip para dividirlo (varios cortes)");
          tj->setStyleSheet("QPushButton{color:#b8b8be;border:0;padding:1px 6px;background:transparent;}"
                            "QPushButton:hover{color:#e8b200;}QPushButton:checked{color:#1a1a1a;background:#e8b200;border-radius:3px;}");
          QObject::connect(tj,&QPushButton::toggled,[this](bool on){ if(m_arr) m_arr->setRazor(on); });
          bh->addWidget(tj); }
        toolBtn("Borrar","Borrar (Supr)",[this]{ if(m_arr){ pushUndo(); m_arr->deleteSelected(); } });
        toolBtn("Loop","Bucle sobre el clip seleccionado",[this]{ if(m_arr){ m_arr->loopSelected(); } });
        toolBtn("Consolidar","Fusionar la seleccion en un clip (Ctrl+J)",[this]{ if(m_arr){ pushUndo(); m_arr->consolidateSelected(); } });
        { QLabel*rl=new QLabel("  Rejilla:"); rl->setStyleSheet("color:#888;"); bh->addWidget(rl);
          QComboBox*rc=new QComboBox; rc->addItems({"1/4","1/8","1/16","1/32","Sin rejilla"}); rc->setCurrentText("1/16");
          rc->setToolTip("Rejilla de encaje del arreglo (imanta clips y cortes)");
          QObject::connect(rc,&QComboBox::currentTextChanged,[this](const QString&s){ if(!m_arr)return;
              double b = s=="1/4"?1.0 : s=="1/8"?0.5 : s=="1/32"?0.125 : s=="Sin rejilla"?0.0 : 0.25;
              m_arr->setSnap(b); m_arr->update(); statusBar()->showMessage("Rejilla del arreglo: "+s,2000); });
          bh->addWidget(rc); }
        root->addWidget(bar);

        QSplitter *body=new QSplitter(Qt::Horizontal);
        Browser *br=new Browser; br->setObjectName("mainBrowser"); br->onAddTrack=[this](QString s){ addTrackNamed(s); };
        // doble clic en un plugin -> lo anade a la cadena de la pista seleccionada
        br->onAddPlugin=[this](const QString& name, const QString& path, bool clap){
            int ti = m_arr? m_arr->selectedTrack() : -1;
            // Se puede añadir a una pista normal O a un GRUPO (sus efectos van al bus del grupo).
            if(ti<0 || ti>=proj.tracks.size()){
                ti=-1; for(int i=0;i<proj.tracks.size();++i) if(!proj.tracks[i].isGroup){ ti=i; break; } }
            if(ti<0){ statusBar()->showMessage("Selecciona una pista o un grupo para a\u00F1adir el plugin",3000); return; }
            bool toGroup = proj.tracks[ti].isGroup;
            QString shown=name; QString note;
            if(!path.isEmpty()){
                // cargar y validar el plugin con el host real (obtiene el nombre interno)
                char rn[256]={0};
                bool okp = clap ? nova_clap_probe(path.toLocal8Bit().constData(), rn, sizeof(rn))
                                : nova_vst3_probe(path.toLocal8Bit().constData(), rn, sizeof(rn));
                if(okp){ if(rn[0]) shown=QString::fromUtf8(rn);
                    note=clap?" (CLAP cargado \u2713)":" (VST3 cargado \u2713)"; }
                else note=clap?" (CLAP: no se pudo cargar)":" (VST3: no se pudo cargar)";
            }
            pushUndo();
            Device d; d.name=shown; d.mode=clap?"CLAP":(path.isEmpty()?"Plugin":"VST3");
            d.pluginPath=path; d.pluginClap=clap;
            // Rellenar los parámetros REALES del plugin con sus valores por defecto reales.
            // (Antes: 3 parámetros genéricos falsos {Mezcla,Entrada,Salida} que, al cargarse
            //  por índice, sobrescribían los 3 primeros parámetros reales del plugin con valores
            //  equivocados y dejaban el efecto en seco: no se oía reverb ni nada.)
            d.params.clear();
            bool isInst=false;
            if(!path.isEmpty() && !clap){
                NovaVst3* tmpv = nova_vst3_open(path.toLocal8Bit().constData(), 48000, 8192);
                if(tmpv){
                    isInst = nova_vst3_is_instrument(tmpv);   // ¿instrumento? (para renombrar la pista)
                    int np = nova_vst3_param_count(tmpv);
                    for(int i=0;i<np;i++){
                        char nm[64]="", un[32]=""; double df=0.5;
                        nova_vst3_param_info(tmpv, i, nm, 64, un, 32, &df);
                        Param pr; pr.name=QString::fromUtf8(nm[0]?nm:"Param");
                        pr.value=QString::fromUtf8(un); pr.norm=df;
                        d.params.push_back(pr);
                    }
                    nova_vst3_close(tmpv);
                }
            }
            if(toGroup && isInst){ statusBar()->showMessage("Un grupo es un bus: a\u00F1ade EFECTOS, no instrumentos",4000); return; }
            proj.tracks[ti].devices.push_back(d);
            // Al meter un INSTRUMENTO, la pista toma el nombre del instrumento (como Ableton),
            // salvo que el usuario ya le haya puesto un nombre propio.
            if(isInst && !toGroup){
                // La pista pasa a ser de INSTRUMENTO (así graba MIDI, no audio) y toma su color.
                if(proj.tracks[ti].kind!=TrackKind::Instrument){
                    proj.tracks[ti].kind=TrackKind::Instrument;
                    proj.tracks[ti].edge=QColor(0x6f,0xb0,0x6f);   // verde = instrumento
                }
                QString cur=proj.tracks[ti].name.trimmed(), low=cur.toLower();
                bool defName = cur.isEmpty() || low.startsWith("instrumento") || low.startsWith("audio")
                            || low.startsWith("pista") || low.startsWith("midi") || low.startsWith("track")
                            || low.startsWith("inst ");
                if(defName){ proj.tracks[ti].name = shown; }
                if(g_arranger) g_arranger->update();
            }
            if(DevicesView::instance) DevicesView::instance->showTrack(ti);
            needEngineRebuild=true;
            statusBar()->showMessage(QString("Plugin \u00AB%1\u00BB a\u00F1adido a \u00AB%2\u00BB%3").arg(shown).arg(proj.tracks[ti].name).arg(note),5000);
        };
        body->addWidget(br);
        QStackedWidget *mainStack=new QStackedWidget; mainStack->setObjectName("mainStack");
        // 0 = Lanzador (vista de sesion)
        QScrollArea *ss=new QScrollArea; SessionView* sessView=new SessionView(&proj); ss->setWidget(sessView);
        sessView->onSessionChanged=[this]{ needEngineRebuild=true; dirty=true;
            if(m_tr&&m_tr->playing) rebuildEngineFromProject(); };   // al lanzar/parar clips de sesión
        ss->setWidgetResizable(true); ss->setFrameShape(QFrame::NoFrame); mainStack->addWidget(ss);
        // 1 = Panel (arreglo)
        m_arr=new Arranger(&proj); g_arranger=m_arr;
        QScrollArea *as=new QScrollArea; as->setWidget(m_arr);
        as->setWidgetResizable(true); as->setFrameShape(QFrame::NoFrame); mainStack->addWidget(as);
        // 2 = Grabador
        QScrollArea *gs=new QScrollArea; gs->setWidget(new GrabadorView(&proj));
        gs->setWidgetResizable(true); gs->setFrameShape(QFrame::NoFrame); mainStack->addWidget(gs);
        mainStack->setCurrentIndex(1);
        body->addWidget(mainStack); body->setStretchFactor(1,1);
        if(m_tr && m_tr->viewGroup)
            connect(m_tr->viewGroup, &QButtonGroup::idClicked,
                    [mainStack](int id){ mainStack->setCurrentIndex(id); });

        QSplitter *vert=new QSplitter(Qt::Vertical);
        QTabWidget *btabs=qobject_cast<QTabWidget*>(bottomTabs(proj));
        vert->addWidget(body); vert->addWidget(btabs); vert->setStretchFactor(0,1);
        vert->setHandleWidth(7); vert->setChildrenCollapsible(true);   // arrastra hasta pantalla completa
        vert->setOpaqueResize(true);          // redimensionado en vivo con el raton
        vert->setObjectName("vsplit");
        vert->setSizes(QList<int>()<<560<<360);   // panel inferior: el mezclador (tira de 338) cabe entero
        // divisores arrastrables y visibles (vertical y horizontal del cuerpo)
        QString splitCss="QSplitter::handle{background:#0d0d0d;} "
            "QSplitter::handle:vertical{height:7px;} QSplitter::handle:horizontal{width:7px;} "
            "QSplitter::handle:hover{background:#e8b200;}";
        vert->setStyleSheet(splitCss); body->setStyleSheet(splitCss);
        body->setHandleWidth(7); body->setOpaqueResize(true); body->setChildrenCollapsible(true);
        root->addWidget(vert,1);
        // seleccionar una pista en el arreglo -> el rack muestra SUS dispositivos
        if(m_arr) m_arr->onSelect=[this,btabs](int i){
            if(DevicesView::instance) DevicesView::instance->showTrack(i);
            if(btabs) btabs->setCurrentIndex(0);
            updateLiveInstrument();   // el teclado MIDI toca el instrumento de la pista seleccionada
        };
        // snapshot para deshacer antes de cualquier edicion con el raton
        if(m_arr) m_arr->onBeforeEdit=[this]{ pushUndo(); };
        // atajos de teclado (como Ableton)
        { // atajos ÚNICOS (los comunes -Space, Supr, Ctrl+Z/D/C/X/V/A/L/E/J/N- ya están en el
          //   bloque SC de arriba; duplicarlos hace que Qt los marque "ambiguos" y no dispare ninguno).
          auto SC2=[this](QKeySequence k, std::function<void()> fn){ QShortcut* s=new QShortcut(k,this);
            s->setContext(Qt::ApplicationShortcut); connect(s,&QShortcut::activated,this,fn); };
          SC2(QKeySequence("Ctrl+Y"), [this]{ doRedo(); });
          SC2(QKeySequence(Qt::Key_Home), [this]{ if(g_engine) nova_set_pos_beat(g_engine,0); if(m_arr) m_arr->setPlayhead(0); });
          auto setView=[this](int i){ if(QStackedWidget*s=findChild<QStackedWidget*>("mainStack")){ s->setCurrentIndex(i);
              if(m_tr&&m_tr->viewGroup){ if(QAbstractButton*b=m_tr->viewGroup->button(i)) b->setChecked(true); } } };
          SC2(QKeySequence("1"), [setView]{ setView(0); });
          SC2(QKeySequence("2"), [setView]{ setView(1); });
          SC2(QKeySequence("3"), [setView]{ setView(2); });
          SC2(QKeySequence("M"), [this]{ if(m_arr){ pushUndo(); m_arr->muteSelected(); } });
          SC2(QKeySequence(Qt::Key_Tab), [this,setView]{ if(QStackedWidget*s=findChild<QStackedWidget*>("mainStack")) setView(s->currentIndex()==0?1:0); });
          SC2(QKeySequence(Qt::Key_Left),  [this]{ if(m_arr){ pushUndo(); m_arr->nudge(-m_arr->snap()); } });
          SC2(QKeySequence(Qt::Key_Right), [this]{ if(m_arr){ pushUndo(); m_arr->nudge(m_arr->snap()); } });
          SC2(QKeySequence(Qt::Key_Up),    [this]{ if(m_arr){ pushUndo(); m_arr->nudgeTrack(-1); } });
          SC2(QKeySequence(Qt::Key_Down),  [this]{ if(m_arr){ pushUndo(); m_arr->nudgeTrack(1); } });
          SC2(QKeySequence(Qt::Key_Plus),  [this]{ if(m_tr){ proj.bpm=qBound(20.0,proj.bpm+1,300.0); m_tr->setBpm(proj.bpm);} });
          SC2(QKeySequence(Qt::Key_Minus), [this]{ if(m_tr){ proj.bpm=qBound(20.0,proj.bpm-1,300.0); m_tr->setBpm(proj.bpm);} });
          SC2(QKeySequence("Ctrl+Shift+R"), [this]{ if(m_arr){ pushUndo(); m_arr->reverseSelected(); } });
          SC2(QKeySequence("Ctrl+="), [this]{ if(m_arr)m_arr->zoomIn(); });
          SC2(QKeySequence("Ctrl+-"), [this]{ if(m_arr)m_arr->zoomOut(); });
          SC2(QKeySequence("Ctrl+0"), [this]{ if(m_arr)m_arr->zoomFit(); }); }
        // mover el cabezal al pulsar la regla del arreglo
        if(m_arr) m_arr->onSeek=[this](double b){ if(g_engine) nova_set_pos_beat(g_engine,b); if(m_tr) m_tr->updatePlayhead(b,proj.tsNum); };
        if(m_arr) m_arr->onLoop=[](double a,double b,bool on){ if(g_engine) nova_set_loop(g_engine,a,b,on?1:0); };
        if(m_arr) m_arr->onCompChanged=[this]{ needEngineRebuild=true; dirty=true; if(m_tr&&m_tr->playing) rebuildEngineFromProject();
            // sincronizar paneles (mezclador/dispositivos) con el ruteo tras cambios en el arreglo
            QTimer::singleShot(0, []{ if(MixerView::instance) MixerView::instance->rebuild();
                if(DevicesView::instance) DevicesView::instance->refresh(); }); };
        // volumen de cabecera -> motor en vivo (sin reconstruir): calcula el índice de motor
        if(m_arr) m_arr->onTrackGain=[this](int modelIdx,double vol){ if(!g_engine) return;
            int eidx=0; for(int i=0;i<proj.tracks.size() && i<modelIdx;++i) if(!proj.tracks[i].isGroup) eidx++;
            if(modelIdx>=0 && modelIdx<proj.tracks.size() && !proj.tracks[modelIdx].isGroup)
                nova_track_gain(g_engine,eidx,(float)vol); dirty=true; };
        // M/S de cabecera -> motor en vivo
        if(m_arr) m_arr->onTrackMuteSolo=[this](int modelIdx){ if(!g_engine) return;
            if(modelIdx<0||modelIdx>=proj.tracks.size()||proj.tracks[modelIdx].isGroup) return;
            int eidx=0; for(int i=0;i<modelIdx;++i) if(!proj.tracks[i].isGroup) eidx++;
            nova_track_mute(g_engine,eidx,proj.tracks[modelIdx].mute?1:0);
            nova_track_solo(g_engine,eidx,proj.tracks[modelIdx].solo?1:0); dirty=true; };
        if(m_arr) m_arr->onFreeze=[this](int modelIdx,bool flatten){ freezeTrack(modelIdx,flatten); };
        if(m_arr) m_arr->onCompToClip=[this](int modelIdx){ compToClip(modelIdx); };
        if(m_arr) m_arr->onWarpTake=[this](int ti,int tki){ warpTakeToGrid(ti,tki); };
        if(m_arr) m_arr->onWarpAllTakes=[this](int ti){ warpAllTakesToGrid(ti); };
        if(m_arr) m_arr->onBounceComp=[this](int ti){ bounceCompToAudioTrack(ti); };
        if(m_arr) m_arr->onUnfreeze=[this](int modelIdx){ unfreezeTrack(modelIdx); };
        if(m_arr) m_arr->onOpenEditor=[this](int ti,int ci){
            if(ti<0||ti>=proj.tracks.size()) return;
            Track& t=proj.tracks[ti]; if(ci<0||ci>=t.clips.size()) return;
            Clip& c=t.clips[ci];
            // ¿pista de instrumento (o clip de notas sin audio)? -> PIANO ROLL ligado al clip
            bool midiClip = (t.kind==TrackKind::Instrument) || (c.pcm.isEmpty() && c.wavPath.isEmpty());
            if(QTabWidget*tw=findChild<QTabWidget*>("botTabs")) tw->setCurrentIndex(1);
            if(midiClip){
                novaMidiClip()=&c;
                if(PianoRoll::active) PianoRoll::active->loadFrom(&c);
                if(QStackedWidget*s=findChild<QStackedWidget*>("editorStack")) s->setCurrentIndex(1);
                statusBar()->showMessage(QString("Piano roll \u00B7 \u00AB%1\u00BB \u00B7 instrumento: %2 \u00B7 dibuja notas y pulsa Play")
                    .arg(c.name).arg(t.sound.isEmpty()?QString("(ninguno: arrastra uno del navegador)"):t.sound),5000);
            } else {
                novaEditClip()=&c; novaEditorWave(c.peaks, c.name); novaEditorBind();
                if(QStackedWidget*s=findChild<QStackedWidget*>("editorStack")) s->setCurrentIndex(0);
                statusBar()->showMessage(QString("Editando \u00AB%1\u00BB \u00B7 warp y loop aqu\u00ED").arg(c.name),4000);
            }
        };
        { auto sc=[this](const QString&k,std::function<void()> fn){ QShortcut*s=new QShortcut(QKeySequence(k),this); connect(s,&QShortcut::activated,fn); };
          sc("Ctrl+Alt+U",[this]{ if(m_arr) m_arr->toggleTakeLanes(); });
          sc("Shift+Alt+T",[this]{ if(m_arr){ pushUndo(); m_arr->insertTakeLane(); } });
          sc("Ctrl+Up",   [this]{ if(m_arr){ pushUndo(); m_arr->cycleComp(-1); } });
          sc("Ctrl+Down", [this]{ if(m_arr){ pushUndo(); m_arr->cycleComp(+1); } }); }

        statusBar()->showMessage("Proyecto de ejemplo \u00B7 voz, instrumentos, bajo y bater\u00EDa");
        // Info View: descripcion del control bajo el raton (permanente, no lo tapa showMessage)
        QLabel *info=new QLabel("Pasa el rat\u00F3n sobre un control para ver qu\u00E9 hace");
        info->setStyleSheet("color:#9a9a9a;"); info->setMinimumWidth(360);
        statusBar()->addPermanentWidget(info,1); novaInfoLabel()=info;
        qApp->installEventFilter(new NovaInfoFilter(this));
        QLabel *ver=new QLabel(QString("NovaDAW3 (Qt) v%1 \u00B7 motor C").arg(NOVADAW_VERSION));
        ver->setStyleSheet("color:#777;"); statusBar()->addPermanentWidget(ver);

        // cabezal animado durante la reproduccion
        QTimer *pt=new QTimer(this);
        auto et=std::make_shared<QElapsedTimer>(); et->start();
        auto st=std::make_shared<double>(0.0);      // ultimo pos del motor
        auto ui=std::make_shared<double>(0.0);       // cabezal de UI
        auto lt=std::make_shared<qint64>(0);
        auto wasPlay=std::make_shared<int>(-1);
        auto lastTempo=std::make_shared<double>(0.0);   // ultimo BPM aplicado por la automatizacion de tempo
        connect(pt,&QTimer::timeout,[this,et,st,ui,lt,wasPlay,lastTempo](){ if(!g_engine) return;
            pollMidiCC();   // control remoto MIDI (aprende/aplica CC)
            // --- SINCRONÍA al tempo externo (MIDI Clock IN, tipo Ableton Link) ---
            if(m_midiClockIn){
                double cbpm=nova_midi_clock_bpm();
                if(cbpm>=20.0 && cbpm<=320.0 && fabs(cbpm-m_lastSyncBpm)>0.25){   // sigue el tempo del maestro
                    m_lastSyncBpm=cbpm; proj.bpm=cbpm; nova_set_bpm(g_engine,cbpm); if(m_tr) m_tr->displayBpm(cbpm); }
                int ext=nova_midi_clock_transport();   // sigue el play/stop del maestro
                if(ext && m_tr && !m_tr->playing){ m_tr->startPlay(); }
                else if(!ext && m_tr && m_tr->playing){ nova_stop(g_engine); m_tr->playing=false; }
            }
            double eng=nova_get_pos_beat(g_engine); qint64 now=et->elapsed();
            bool playing=m_tr && m_tr->playing;
            // Play en verde mientras suena (como Ableton), sin tocar la lógica de audio
            if(g_playBtn && *wasPlay!=(int)playing){ *wasPlay=(int)playing;
                g_playBtn->setStyleSheet(playing?
                    "QPushButton#tbtn{background:#2fbf5a;color:#0e0e0e;border:1px solid #2fbf5a;border-radius:3px;padding:4px 9px;font-weight:bold;}":"");
                if(!playing && !proj.tempoMap.isEmpty()){   // al parar: restaurar el tempo base (no dejar el interpolado)
                    nova_set_bpm(g_engine,proj.bpm); if(m_tr) m_tr->displayBpm(proj.bpm); *lastTempo=0.0; }
                if(m_midiClock && nova_midiout_is_open()){ if(playing){ nova_midiout_start(); m_clockLastBeat=-1; m_clockAccum=0; } else nova_midiout_stop(); } }
            if(playing){
                if(qAbs(eng-*st)>1e-6) *ui=eng;              // el motor avanza (audio real)
                else { double dt=(now-*lt)/1000.0; *ui += dt*(proj.bpm/60.0);  // sin audio: reloj de UI
                       if(*ui>8.0) *ui=std::fmod(*ui,8.0); } // dentro del bucle
            } else *ui=eng;
            *st=eng; *lt=now;
            // --- niveles por pista para el VU de las cabeceras (verde/amarillo/rojo) ---
            { int eidx=0; for(int i=0;i<proj.tracks.size();++i){ if(proj.tracks[i].isGroup){ continue; }
                float lv=nova_track_level(g_engine,eidx); eidx++;
                float&m=proj.tracks[i].meter; m = m*0.6f + lv*0.4f; if(m<0)m=0; if(m>1.5f)m=1.5f; } }
            double b=*ui;
            novaSongBeat()=b; novaPlaying()=playing;   // para la cuantización de lanzamiento del Lanzador
            // --- MIDI CLOCK OUT (24 PPQN) sincronizado al tempo/reproducción ---
            if(m_midiClock && nova_midiout_is_open() && playing){
                if(m_clockLastBeat<0) m_clockLastBeat=b;
                double db=b-m_clockLastBeat; if(db<0) db+=8.0;   // el reloj de UI va de 0 a 8
                m_clockLastBeat=b;
                if(db>0 && db<2.0){ m_clockAccum += db*24.0; int n=(int)m_clockAccum; m_clockAccum-=n;
                    for(int k=0;k<n && k<96;k++) nova_midiout_clock(); } }
            // --- PUNCH OUT: si estamos grabando con punch y el cabezal pasa el final del bucle, cortar. ---
            if(m_tr && m_tr->recording && m_punchStopBeat>0 && b>=m_punchStopBeat){ m_punchStopBeat=-1; toggleRecord(); }
            // --- AUTOMATIZACIÓN DE TEMPO (mapa de compás): interpola el BPM en el beat actual
            //     y lo aplica al motor en vivo (como Ableton). ---
            if(playing && !proj.tempoMap.isEmpty()){
                double nb=novaTempoAt(proj.tempoMap,b,proj.bpm);
                if(qAbs(nb-*lastTempo)>0.05){ *lastTempo=nb;
                    nova_set_bpm(g_engine,nb);
                    if(m_tr) m_tr->displayBpm(nb); } }
            // --- AUTOMATIZACIÓN audible (manual: envolventes): evalúa la envolvente de cada
            //     pista en el instante actual y la aplica al motor (volumen/pan). ---
            if(playing){ int eidx=0;
                auto envAt=[](const QVector<QPointF>&p,double x)->double{
                    if(p.isEmpty())return -1; if(x<=p.first().x())return p.first().y();
                    for(int i=1;i<p.size();++i){ if(x<=p[i].x()){ double x0=p[i-1].x(),x1=p[i].x();
                        double t=(x1>x0)?(x-x0)/(x1-x0):0; return p[i-1].y()+t*(p[i].y()-p[i-1].y()); } }
                    return p.last().y(); };
                for(int i=0;i<proj.tracks.size();++i){ if(proj.tracks[i].isGroup) continue; int myE=eidx++;
                    Track&t=proj.tracks[i];
                    if(t.autoPts.size()>=2){ double v=envAt(t.autoPts,b); if(v>=0){
                        float vv=(float)qBound(0.0,v,1.0);
                        if(t.autoParam=="Volumen") nova_track_gain(g_engine,myE,(float)qBound(0.0,v*1.2,1.2));
                        else if(t.autoParam=="Panorama") nova_track_pan(g_engine,myE,vv);
                        else if(t.autoParam=="Env\u00EDo A") nova_track_sends(g_engine,myE,vv,(float)t.sendB);
                        else if(t.autoParam=="Env\u00EDo B") nova_track_sends(g_engine,myE,(float)t.sendA,vv);
                        else if(t.autoParam=="Env\u00EDo C") nova_track_sends_cd(g_engine,myE,vv,(float)t.sendD);
                        else if(t.autoParam=="Env\u00EDo D") nova_track_sends_cd(g_engine,myE,(float)t.sendC,vv);
                    } } } }
            if(m_arr)m_arr->setPlayhead(b);
            if(m_tr){ m_tr->updatePlayhead(b,proj.tsNum); m_tr->setLevel(nova_master_level(g_engine)); }
            for(auto&mm:novaMeters()){ if(!mm.second) continue;
                float lv = mm.first==-1? nova_master_level(g_engine) : (mm.first>=0? nova_track_level(g_engine,mm.first):0.0f);
                float rv = mm.first>=0? nova_track_level_rms(g_engine,mm.first) : -1.0f;
                mm.second->setLevel(lv, rv); } });
        pt->start(33);
    }
};

// --- motor de audio: patron de demostracion para que Play suene ---
// Construye el contenido (pistas, notas, efectos) en un motor dado.
// Lo usan tanto el motor en vivo como la exportacion offline.
static void buildContent(NovaEngine* e) {
    nova_set_bpm(e, 100);
    int base=nova_add_track(e,"BASE");
    int def =nova_add_track(e,"DEFINITIVA"); nova_track_pan(e,def,0.58f);
    int voc =nova_add_track(e,"VOCES");  nova_track_gain(e,voc,0.45f);
    int cor =nova_add_track(e,"COROS");  nova_track_gain(e,cor,0.4f);
    for(int bar=0;bar<2;bar++){ double o=bar*4;
        nova_add_drum(e,base,"Bombo",o+0,0.9f); nova_add_drum(e,base,"Bombo",o+2,0.9f);
        nova_add_drum(e,base,"Caja", o+1,0.7f); nova_add_drum(e,base,"Caja", o+3,0.7f);
        for(int h=0;h<8;h++) nova_add_drum(e,base,"Charles",o+h*0.5,0.3f);
    }
    double bn[8]={110,110,87.31,130.81,110,110,98,130.81};
    for(int i=0;i<8;i++) nova_add_note(e,base,"Reese",bn[i],i,0.5,0.4f);
    double mel[8]={330,392,440,392,330,294,330,0};
    for(int i=0;i<8;i++) if(mel[i]>0) nova_add_note(e,def,"Lead supersierra",mel[i],i,0.45,0.3f);
    nova_add_note(e,voc,"Pad supersierra",220,0,4,0.4f);
    nova_add_note(e,voc,"Pad supersierra",174.61,4,4,0.4f);
    nova_add_note(e,cor,"Pad de cristal",440,0,4,0.3f);
    nova_add_note(e,cor,"Pad de cristal",349.23,4,4,0.3f);
    nova_track_add_fx(e,base,FX_TONO); nova_track_add_fx(e,base,FX_ESP); nova_track_add_fx(e,base,FX_EQ);
    nova_track_add_fx(e,base,FX_GTR);  nova_track_add_fx(e,base,FX_DUCK); nova_track_add_fx(e,base,FX_TUNE);
    nova_track_add_fx(e,def, FX_GTR);  nova_track_add_fx(e,voc, FX_TONO);
    nova_set_loop(e,0,8,0);   // sin bucle por defecto
}
// --- Construye el contenido del motor A PARTIR DEL ARREGLO (lo que ves suena) ---
//     Una pista de motor por cada pista NO-grupo del modelo, en el mismo orden,
//     con su ganancia/pan/mute/solo. Cada clip genera sonido en su beat y por su
//     duracion (los clips del modelo no guardan PCM real: se sintetiza segun el
//     papel de la pista para que la linea de tiempo sea audible y fiel).
// remuestreo lineal: convierte srcRate -> dstRate conservando tono y duración
// (NO es time-stretch). Necesario porque el motor reproduce a su SR fija: un
// WAV a 44.1 kHz sin convertir sonaría ~9% más rápido y se desincroniza.
static float* novaResample(const float* in, int frames, int ch, int srcRate, int dstRate, int* outFrames){
    if(srcRate<=0 || srcRate==dstRate){ *outFrames=frames;
        float* o=(float*)malloc((size_t)frames*ch*sizeof(float));
        for(long i=0;i<(long)frames*ch;i++) o[i]=in[i]; return o; }
    long of=(long)((double)frames*dstRate/srcRate + 0.5); if(of<1) of=1;
    float* o=(float*)malloc((size_t)of*ch*sizeof(float));
    for(long i=0;i<of;i++){
        double sp=(double)i*srcRate/dstRate; long i0=(long)sp; double fr=sp-i0; long i1=i0+1;
        if(i0>=frames) i0=frames-1; if(i1>=frames) i1=frames-1;
        for(int c=0;c<ch;c++) o[i*ch+c]=(float)(in[i0*ch+c]*(1.0-fr)+in[i1*ch+c]*fr);
    }
    *outFrames=(int)of; return o;
}

// aplica al audio del clip: transposición/afinado (pitch, Rubber Band) y ganancia.
// Devuelve un buffer nuevo (malloc) que el llamador debe liberar, o NULL si no hay
// nada que aplicar (entonces se usa el original). outFr = nº de frames resultante.
// aplica solo PITCH (transpose+detune, Rubber Band). La ganancia va aparte, en el
// motor (nova_clip_gain), para que sea en tiempo real. NULL si no hay pitch.
static float* applyClipFx(const float* in, int fr, int ch, int sr, const Clip& c, int* outFr){
    double pitch = std::pow(2.0, (c.transpose + c.detune/100.0)/12.0);
    if(std::fabs(pitch-1.0) <= 1e-4){ *outFr=fr; return nullptr; }
    int of=0; float* w=nova_warp_stretch((float*)in,fr,ch,sr,1.0,pitch,&of);
    if(w && of>0){ *outFr=of; return w; }
    *outFr=fr; return nullptr;
}
static inline float clipGainLin(const Clip& c){ return (float)std::pow(10.0, c.gainDb/20.0); }
// aplica fundidos de entrada/salida (en frames) a un buffer intercalado, in situ
static inline void applyFades(float* buf, int fr, int ch, long fin, long fout){
    if(fin>0){ if(fin>fr)fin=fr; for(long i=0;i<fin;i++){ float g=(float)i/fin; for(int k=0;k<ch;k++) buf[i*ch+k]*=g; } }
    if(fout>0){ if(fout>fr)fout=fr; for(long i=0;i<fout;i++){ float g=(float)i/fout; long idx=fr-1-i; for(int k=0;k<ch;k++) buf[idx*ch+k]*=g; } }
}
// ¿la pista tiene alguna toma con audio real? (para no sintetizar batería falsa)
static inline bool hasRealTakes(const Track& t){ for(const Take& k:t.takes) if(!k.pcm.isEmpty()) return true; return false; }

static void buildFromProject(NovaEngine* e, const Project& P, PluginChains* claps, TrackFxCtx* fxctx, PluginChains* groupClaps){
    std::vector<NovaInstSched> newScheds;   // calendario de notas de los clips por instrumento VST3
    if(e==g_engine){ novaLiveVst3().clear(); novaLiveInstVst3().store(nullptr, std::memory_order_relaxed); nova_clear_bus_sources(e); }  // se repuebla abajo
    // --- streaming desde disco: solo el motor en tiempo real y si está activado ---
    bool rtEngine = (e==g_engine);
    bool doStream = rtEngine && g_streamingOn;
    nova_set_streaming(e, doStream?1:0);
    QString stmDir = QDir::tempPath()+"/novadaw_stream";
    int stmCounter=0;
    if(doStream){ QDir d(stmDir); if(!d.exists()) QDir().mkpath(stmDir);
        else for(const QString&fn: d.entryList(QDir::Files)) QFile::remove(stmDir+"/"+fn); }
    const int STREAM_MIN_FR = 48000*2;        // clips < 2 s se quedan en RAM
    // añade un clip a disco (streaming) si es grande y está activado, si no a RAM.
    auto streamOrRam = [&](int trk, const float* buf, int n, int ch, double s)->int{
        int ci=-1;
        if(doStream && n > STREAM_MIN_FR){
            QString p = QString("%1/clip_%2.wav").arg(stmDir).arg(stmCounter++);
            if(nova_write_wav_f32(p.toLocal8Bit().constData(), buf, n, ch, 48000))  // float32 sin pérdida
                ci = nova_add_clip_stream(e, trk, p.toLocal8Bit().constData(), n, ch, s);
        }
        if(ci<0) ci = nova_add_clip(e, trk, buf, n, ch, s);   // RAM (o respaldo si falló el stream)
        return ci;
    };
    // igual, aplicando además ganancia/panorama del clip
    auto addClipRS = [&](int trk, const float* buf, int n, int ch, double s, const Clip& c){
        int ci=streamOrRam(trk,buf,n,ch,s);
        if(ci>=0){ nova_clip_gain(e,trk,ci,clipGainLin(c)); nova_clip_pan(e,trk,ci,(float)c.pan); }
        return ci;
    };
    nova_set_bpm(e, P.bpm>0?P.bpm:120);
    nova_set_swing(e, (float)P.swing);   // groove/swing del proyecto
    static const double sc[8]={110.00,123.47,130.81,146.83,164.81,196.00,220.00,261.63}; // La menor
    int voice=0;
    double esr = 48000;   // el motor usa 48 kHz
    int retCount=0;
    if(fxctx) fxctx->reset();
    // mapa modelo->motor (salta grupos) para resolver fuentes de sidechain
    QVector<int> m2e(P.tracks.size(),-1); { int eg=0; for(int i=0;i<P.tracks.size();++i) if(!P.tracks[i].isGroup) m2e[i]=eg++; }
    // --- BUSES DE GRUPO: pertenencia (un grupo envuelve a sus childCount pistas siguientes) ---
    QVector<int> parentGrp(P.tracks.size(), -1);   // grupo que envuelve a cada pista (modelo idx)
    QVector<int> gbusOf(P.tracks.size(), -1);      // índice de bus (0..) para cada grupo
    QVector<int> grpOrder;                          // modelo idx de cada grupo, en orden
    QVector<int> grpDepth;                          // profundidad de anidamiento de cada grupo
    { struct GS{int gi,end,depth;}; QVector<GS> st;
      for(int i=0;i<P.tracks.size();++i){
          while(!st.isEmpty() && i>=st.last().end) st.removeLast();
          parentGrp[i] = st.isEmpty()? -1 : st.last().gi;
          if(P.tracks[i].isGroup){ int cc=P.tracks[i].childCount; int dep= st.isEmpty()?0:st.last().depth+1;
              gbusOf[i]=grpOrder.size(); grpOrder.push_back(i); grpDepth.push_back(dep);
              st.push_back({i, i+1+(cc>0?cc:0), dep}); }
      } }
    int ngrp=grpOrder.size();
    nova_set_group_count(e, ngrp);
    for(int gi=0; gi<ngrp; ++gi){ const Track& gt=P.tracks[grpOrder[gi]];
        int pg=parentGrp[grpOrder[gi]];
        int dest = (pg>=0 && gbusOf[pg]>=0)? 10+gbusOf[pg] : 0;      // auto: grupo anidado -> su padre; si no, master
        // Ruteo EXPLÍCITO de la salida del grupo (como una pista): master, retorno A/B/C/D u otro grupo.
        int ot=gt.outTarget;
        if(ot==0) dest=0;                                            // Master
        else if(ot>=1 && ot<=4) dest=ot;                            // Retorno A/B/C/D
        else if(ot>=10 && (ot-10)<ngrp && (ot-10)!=gi) dest=ot;     // otro grupo (no a sí mismo)
        nova_group_setup(e, gi, (float)gt.volume, (float)gt.pan, dest, grpDepth[gi], gt.mute?1:0);
        nova_group_sends(e, gi, (float)gt.sendA, (float)gt.sendB, (float)gt.sendC, (float)gt.sendD);  // reenvíos del grupo
    }
    // resuelve el destino de salida de una pista (modelo idx) a código de motor
    auto resolveOut=[&](int mi)->int{ int ot=P.tracks[mi].outTarget;
        if(ot<0){ int pg=parentGrp[mi]; return (pg>=0 && gbusOf[pg]>=0)? 10+gbusOf[pg] : 0; }  // auto
        if(ot>=100){ int dmi=ot-100; if(dmi>=0&&dmi<P.tracks.size()&&!P.tracks[dmi].isGroup&&m2e[dmi]>=0) return 100+m2e[dmi]; return 0; } // pista destino (modelo->motor)
        if(ot>=10){ int gg=ot-10; return (gg<ngrp)? 10+gg : 0; }                                 // grupo explícito
        return ot; };                                                                            // 0/1/2
    // cadenas de plugin por grupo (para groupFxCb)
    if(groupClaps){ groupClaps->clear(); groupClaps->resize(ngrp); }
    int ti=-1;
    for(const Track& t : P.tracks){
        ti++;
        if(t.isGroup){
            // carga los plugins del grupo en su cadena (VST3/CLAP) para el bus de grupo
            if(groupClaps){ int gi=gbusOf[ti]; if(gi>=0 && gi<groupClaps->size()){
                QVector<LoadedPlugin>& gchain=(*groupClaps)[gi];
                for(const Device& d : t.devices){ if(d.pluginPath.isEmpty()||d.bypass) continue;
                    bool gMain=(e==g_engine);
                    if(d.pluginClap){ NovaClap* h=nullptr; LoadedPlugin pooled;
                        if(gMain && poolTake(d.pluginPath, true, pooled)) h=pooled.clap;
                        if(!h) h=nova_clap_open(d.pluginPath.toLocal8Bit().constData(), esr, 8192);
                        if(h){ LoadedPlugin lp; lp.clap=h; lp.path=d.pluginPath; gchain.push_back(lp);} }
                    else { NovaVst3* v=nullptr; bool reused=false; LoadedPlugin pooled;
                        if(gMain && poolTake(d.pluginPath, false, pooled)){ v=pooled.vst; reused=true; }
                        if(!v){ if(gMain) novaProgressSet(QString("Cargando plugin: %1").arg(QFileInfo(d.pluginPath).fileName()), -1);
                                v=nova_vst3_open(d.pluginPath.toLocal8Bit().constData(), esr, 8192); }
                        if(v){ LoadedPlugin lp; lp.vst=v; lp.path=d.pluginPath; gchain.push_back(lp);
                            if(!reused) for(int pi=0;pi<d.params.size();++pi) nova_vst3_param_set(v, pi, d.params[pi].norm); } } }
            } }
            continue;                                  // los grupos no son pistas de audio (son buses)
        }
        int tr=nova_add_track(e, t.name.toUtf8().constData());
        nova_track_gain(e,tr,(float)t.volume);
        nova_track_pan (e,tr,(float)t.pan);
        nova_track_monitor(e,tr,t.monitor);   // monitorización In/Auto/Off (como Ableton)
        nova_track_arm(e,tr,t.armed?1:0);     // armado (afecta a la monitorización Auto)
        nova_track_tap(e,tr,t.tapPoint);      // punto de toma del ruteo (Post Mixer/Pre FX/Post FX)
        // --- rol de retorno (A/B) y envios de la pista ---
        bool isRet = (t.kind==TrackKind::Return) || t.name.toLower().startsWith("retorno");
        if(isRet){ nova_track_role(e,tr, (retCount<4? retCount+1 : 2)); retCount++; }   // retornos A/B/C/D (role 1..4)
        else { nova_track_sends(e,tr,(float)t.sendA,(float)t.sendB); nova_track_sends_cd(e,tr,(float)t.sendC,(float)t.sendD); nova_track_send_pre(e,tr,t.sendPre?1:0); }
        // NOTA: el enrutado de salida (incl. pista->pista) se aplica en una 2ª pasada más abajo,
        // porque una pista puede rutear a OTRA que todavía no se ha añadido al motor aquí.
        if(t.mute) nova_track_mute(e,tr,1);
        if(t.solo) nova_track_solo(e,tr,1);
        QString n=t.name.toLower();
        // SÍNTESIS DE DEMO DESACTIVADA: solo suena audio REAL (clips grabados/
        // importados y tomas de comp). Antes, cualquier pista vacía llamada
        // "Audio 1" sonaba con batería sintética ("la música antigua").
        bool rhythm = false;
        bool lead   = false;
        for(const Clip& c : t.clips){
            if(!c.active) continue;
            double s=c.startBeat, L=c.lenBeat>0?c.lenBeat:4;
            // --- NOTAS MIDI (clip de instrumento): se reproducen con el sonido de la pista ---
            if(!c.notes.isEmpty() && !t.sound.isEmpty()){
                QByteArray snd=t.sound.toUtf8();
                for(const ClipNote& nt : c.notes){
                    double freq = 440.0*std::pow(2.0,(nt.pitch+nt.bend-69)/12.0);   // MPE: bend por nota (semitonos)
                    double nl = nt.len>0?nt.len:0.25;
                    float amp = qBound(0.05f, (float)nt.vel/127.0f, 1.0f);
                    nova_add_note_sh(e, tr, snd.constData(), freq, s+nt.start, nl, amp,
                                     t.iTono, t.iAtaque, t.iLiberacion, t.iPegada, t.iDrive, t.iNivel);
                }
            }
            if(!c.pcm.isEmpty()){                 // clip con AUDIO REAL (grabado/importado)
                int ch=c.pcmCh>0?c.pcmCh:2; int fr=c.pcm.size()/ch;
                int nf=fr; float* proc=applyClipFx(c.pcm.constData(),fr,ch,48000,c,&nf);  // pitch+ganancia
                const float* src = proc? proc : c.pcm.constData();
                // --- BUCLE estilo Ableton: repite el tramo [loopA,loopB] hasta rellenar lenBeat ---
                if(c.loopOn && c.loopB>c.loopA && c.loopUnitBeats>0.001){
                    long ua=(long)(c.loopA*nf), ub=(long)(c.loopB*nf);
                    if(ua<0)ua=0; if(ub>nf)ub=nf; long unitFrames=ub-ua;
                    if(unitFrames>8){
                        double unitBeats=c.loopUnitBeats, filled=0; int rep=0;
                        while(filled < L-1e-6 && rep<2048){
                            double segBeats=qMin(unitBeats, L-filled);
                            long segFrames=(long)(segBeats/unitBeats*unitFrames);
                            if(segFrames>0) addClipRS(tr, src+(qint64)ua*ch, (int)segFrames, ch, s+filled, c);
                            filled+=unitBeats; rep++;
                        }
                        if(proc) free(proc); continue;
                    }
                }
                // --- ESTIRAR (sin loop): el audio se estira para ocupar lenBeat (warp) ---
                if(c.fitStretch && !c.loopOn && c.srcLen<=0){
                    double spf2=60.0/(P.bpm>0?P.bpm:120)*48000.0; long targetFrames=(long)(L*spf2);
                    if(targetFrames>64 && nf>64){
                        double ratio=(double)targetFrames/(double)nf; if(ratio<0.1)ratio=0.1; if(ratio>10)ratio=10;
                        if(std::fabs(ratio-1.0)>0.01){
                            int of=0; float* w=nova_warp_stretch_mode(src,nf,ch,48000,ratio,1.0,4,&of);
                            if(w && of>0){ addClipRS(tr,w,of,ch,s,c); free(w); if(proc)free(proc); continue; }
                        }
                    }
                }
                int off=0, n=nf;                  // ventana de contenido (trozos divididos/recortados)
                if(c.srcLen>0){ off=(int)((c.srcBeat/c.srcLen)*nf); n=(int)((c.lenBeat/c.srcLen)*nf);
                    if(off<0)off=0; if(off>nf)off=nf; if(off+n>nf)n=nf-off; if(n<0)n=0; }
                if(n>0){
                    double spf=60.0/(P.bpm>0?P.bpm:120)*48000.0;   // frames por beat
                    long fin=(long)(c.fadeIn*spf), fout=(long)(c.fadeOut*spf);
                    const float* add = src+(qint64)off*ch;
                    float* fbuf=nullptr;
                    if(fin>0||fout>0){ fbuf=(float*)malloc((size_t)n*ch*sizeof(float));
                        for(long i=0;i<(long)n*ch;i++) fbuf[i]=add[i]; applyFades(fbuf,n,ch,fin,fout); add=fbuf; }
                    addClipRS(tr,add,n,ch,s,c);
                    if(fbuf) free(fbuf);
                }
                if(proc) free(proc);
                continue;
            }
            if(!c.wavPath.isEmpty()){             // clip de proyecto antiguo: cargar su WAV del disco
                int fr=0,ch=0,rate=0;
                float* pcm=nova_load_wav(c.wavPath.toLocal8Bit().constData(), &fr,&ch,&rate);
                if(pcm && fr>0){ int chh=ch>0?ch:1; int rr=rate>0?rate:48000;
                    // REMUESTREO a la SR del motor (48 kHz): sin esto un WAV a 44.1 kHz
                    // suena ~9% más rápido y se desincroniza del cabezal.
                    if(rr!=48000){ int nf=0; float* rs=novaResample(pcm,fr,chh,rr,48000,&nf);
                        if(rs && nf>0){ free(pcm); pcm=rs; fr=nf; rr=48000; } }
                    // WARP: si el clip esta warpeado y el tempo del proyecto difiere del
                    // tempo base, estirar el audio con Rubber Band (mantiene el tono).
                    if(c.warp && c.warpBpm>0 && std::fabs(P.bpm-c.warpBpm)>0.01){
                        double ratio=c.warpBpm/P.bpm; int of=0;
                        int wmode=4; { const QString&m=c.warpMode;                 // modo de warp (como Ableton)
                            if(m=="Beats")wmode=0; else if(m=="Tones")wmode=1; else if(m=="Texture")wmode=2;
                            else if(m=="Re-Pitch")wmode=3; else if(m=="Complex Pro")wmode=5; else wmode=4; }
                        float* w=nova_warp_stretch_mode(pcm,fr,chh,rr,ratio,1.0,wmode,&of);
                        if(w && of>0){ free(pcm); pcm=w; fr=of; }
                    }
                    { int nf=fr; float* proc=applyClipFx(pcm,fr,chh,rr,c,&nf);   // pitch+ganancia del clip
                      if(proc){ free(pcm); pcm=proc; fr=nf; } }
                    // --- BUCLE DEL CLIP (como Ableton): si está activado y el clip se ha
                    //     estirado más allá de su audio, se repite para rellenar el hueco. ---
                    if(c.loopOn && c.srcLen>0 && c.lenBeat > c.srcLen+1e-6){
                        double unitBeats=c.srcLen; double filled=0; int rep=0;
                        while(filled < c.lenBeat-1e-6 && rep<512){
                            double segBeats=qMin(unitBeats, c.lenBeat-filled);
                            int segFrames=(int)(segBeats/unitBeats*fr);
                            if(segFrames>0){ addClipRS(tr,pcm,segFrames,chh,s+filled,c); }
                            filled+=unitBeats; rep++;
                        }
                        free(pcm); continue;
                    }
                    int off=0, n=fr;              // ventana de contenido (trozos divididos/recortados)
                    if(c.srcLen>0){ off=(int)((c.srcBeat/c.srcLen)*fr); n=(int)((c.lenBeat/c.srcLen)*fr);
                        if(off<0)off=0; if(off>fr)off=fr; if(off+n>fr)n=fr-off; if(n<0)n=0; }
                    if(n>0){ addClipRS(tr,pcm+(qint64)off*chh,n,chh,s,c); }
                    free(pcm); continue; }
                if(pcm) free(pcm);
                continue;                         // si el wav no esta, el clip queda en silencio (no sintetizar)
            }
            // CLIP VACÍO (sin audio real) = SILENCIO. Antes, un clip sin pcm/wav
            // disparaba un "Pad supersierra" sintetizado (las pistas de instrumento
            // del proyecto por defecto traen clips vacíos) -> "seguía sonando el
            // sintetizador" por encima de la guitarra importada. Ya no se sintetiza nada.
            (void)rhythm; (void)lead; (void)sc; (void)voice;
        }
        // --- COMPING: reproduce el audio REAL de las tomas por regiones de comp ---
        bool compPlayed=false;
        if(t.hasTakes){
            double spbv = 60.0/(P.bpm>0?P.bpm:120) * 48000.0;   // frames por beat
            for(const CompRegion& r : t.comp){
                if(r.takeIndex<0||r.takeIndex>=t.takes.size()) continue;
                const Take& tk=t.takes[r.takeIndex];
                if(tk.pcm.isEmpty()) continue;
                int ch=tk.pcmCh>0?tk.pcmCh:2; int tfr=tk.pcm.size()/ch;
                double offBeat = r.startBeat - tk.startBeat;      // dónde cae la región dentro de la toma
                long off=(long)(offBeat*spbv); long n=(long)((r.endBeat-r.startBeat)*spbv);
                if(off<0){ /* región empieza antes que la toma: recorta */ n+= (long)(offBeat*spbv); off=0; }
                if(off>=tfr||n<=0) continue; if(off+n>tfr) n=tfr-off;
                int ci=streamOrRam(tr, tk.pcm.constData()+off*ch, (int)n, ch, r.startBeat);
                if(ci>=0) compPlayed=true;
            }
        }
        // pistas con TAKES/comp sin audio real: (compatibilidad) generar ritmo sobre su tramo
        if(rhythm && t.clips.isEmpty() && !compPlayed && !hasRealTakes(t)){
            double a=0,b2=16;
            if(!t.comp.isEmpty()){ a=1e9; b2=0; for(const CompRegion&r:t.comp){ if(r.startBeat<a)a=r.startBeat; if(r.endBeat>b2)b2=r.endBeat; } }
            for(double x=a;x<b2;x+=1.0){ nova_add_drum(e,tr,"Bombo",x,0.8f); if(((int)(x-a))%2==1) nova_add_drum(e,tr,"Caja",x,0.7f); }
            for(double x=a;x<b2;x+=0.5) nova_add_drum(e,tr,"Charles",x,0.22f);
            for(double x=a;x<b2;x+=1.0) nova_add_note(e,tr,"Reese",sc[0],x,0.5,0.32f);
        }
        int mti = (int)(&t - P.tracks.constData());   // índice de pista en el modelo
        bool mainBuild = (e==g_engine);               // solo el motor principal registra handles vivos
        QVector<LoadedPlugin> chain;                  // plugins externos de esta pista (por orden)
        for(int di=0; di<t.devices.size(); ++di){
            const Device& d = t.devices[di];
            if(!d.pluginPath.isEmpty()){              // --- plugin externo (CLAP o VST3) ---
                if(!d.bypass){
                    if(d.pluginClap){
                        NovaClap* h=nullptr; LoadedPlugin pooled;
                        if(mainBuild && poolTake(d.pluginPath, true, pooled)) h=pooled.clap;   // reutilizar instancia
                        if(!h) h=nova_clap_open(d.pluginPath.toLocal8Bit().constData(), esr, 8192);
                        if(h){ LoadedPlugin lp; lp.clap=h; lp.chain=qBound(0,d.chain,3); lp.path=d.pluginPath; chain.push_back(lp); } }
                    else {
                        NovaVst3* v=nullptr; bool reused=false; LoadedPlugin pooled;
                        if(mainBuild && poolTake(d.pluginPath, false, pooled)){ v=pooled.vst; reused=true; }  // reutilizar (conserva Kontakt)
                        if(!v){ if(mainBuild) novaProgressSet(QString("Cargando plugin: %1").arg(QFileInfo(d.pluginPath).fileName()), -1);
                                v=nova_vst3_open(d.pluginPath.toLocal8Bit().constData(), esr, 8192);
                                // RESTAURA el estado guardado (instrumento cargado: Scarbee en Kontakt, etc.)
                                if(v && !d.state.isEmpty()) nova_vst3_set_state(v, (const unsigned char*)d.state.constData(), d.state.size()); }
                        if(v){ LoadedPlugin lp; lp.vst=v; lp.chain=qBound(0,d.chain,3); lp.path=d.pluginPath; chain.push_back(lp);
                            if(mainBuild){
                                novaLiveVst3().insert(((quint32)mti<<16)|(quint32)(di&0xffff), v);
                                // El teclado en vivo va al instrumento VST3: la pista ARMADA tiene
                                // prioridad; si no hay ninguna armada, el primer instrumento que aparezca.
                                if(nova_vst3_is_instrument(v) &&
                                   (t.armed || novaLiveInstVst3().load(std::memory_order_relaxed)==nullptr))
                                    novaLiveInstVst3().store(v, std::memory_order_relaxed);
                                // Aplanar las notas de los clips de esta pista -> calendario del instrumento
                                if(nova_vst3_is_instrument(v)){
                                    NovaInstSched sch; sch.v=v;
                                    for(const Clip& cl : t.clips){
                                        // CLIP EN BUCLE (modo Ableton): la unidad [loopA,loopB] se repite
                                        // para llenar la longitud del clip (lenBeat) al arrastrarlo en el arreglo.
                                        if(cl.loopOn && cl.loopUnitBeats>0.001 && cl.loopB>cl.loopA){
                                            double unit=cl.loopUnitBeats, regA=cl.loopA;
                                            double total=qMax(unit, cl.lenBeat);
                                            for(double off=0; off<total-1e-6; off+=unit){
                                                for(const ClipNote& nt : cl.notes){
                                                    double ns=nt.start-regA;              // relativo al inicio de la unidad
                                                    if(ns<-1e-6 || ns>=unit-1e-9) continue;  // fuera de la unidad
                                                    double b0=cl.startBeat+off+ns;
                                                    if(off+ns>=total-1e-6) continue;      // no desbordar la longitud del clip
                                                    double nl=(nt.len>0?nt.len:0.25); if(ns+nl>unit) nl=unit-ns;  // recorta a la unidad
                                                    double b1=b0+qMax(0.03,nl);
                                                    float vv=qBound(0,nt.vel,127)/127.0f;
                                                    sch.evs.push_back({b0, nt.pitch, vv, 1});
                                                    sch.evs.push_back({b1, nt.pitch, 0.0f, 0});
                                                }
                                            }
                                        } else {
                                            for(const ClipNote& nt : cl.notes){
                                                double b0 = cl.startBeat + nt.start;
                                                double b1 = b0 + (nt.len>0? nt.len : 0.25);
                                                float vv = qBound(0, nt.vel, 127)/127.0f;
                                                sch.evs.push_back({b0, nt.pitch, vv, 1});
                                                sch.evs.push_back({b1, nt.pitch, 0.0f, 0});
                                            }
                                        }
                                    }
                                    std::sort(sch.evs.begin(), sch.evs.end(),
                                              [](const NovaSeqEvt& a, const NovaSeqEvt& b){ return a.beat<b.beat; });
                                    if(!sch.evs.empty()) newScheds.push_back(std::move(sch));
                                }
                                // Aplicar los valores guardados SOLO al abrir nuevo (no al reutilizar:
                                // reaplicar reiniciaría el plugin y perdería su estado/instrumento).
                                if(!reused){
                                    int realNp = nova_vst3_param_count(v);
                                    if(d.params.size()==realNp && realNp>0)
                                        for(int pi=0;pi<d.params.size();++pi) nova_vst3_param_set(v, pi, d.params[pi].norm);
                                }
                            } } }
                }
                continue;                             // no mapear a FX interno
            }
            QString dn=d.name.toLower(); int fx=FX_EQ; // --- efecto interno de NovaDAW ---
            if(dn.contains("tono")) fx=FX_TONO; else if(dn.contains("espa")) fx=FX_ESP;
            else if(dn.contains("eq")) fx=FX_EQ;  else if(dn.contains("gtr")||dn.contains("gui")) fx=FX_GTR;
            else if(dn.contains("duck")) fx=FX_DUCK; else if(dn.contains("tune")||dn.contains("afin")) fx=FX_TUNE;
            else if(dn.contains("reverb")||dn.contains("sala")||dn.contains("reverberaci")) fx=FX_REVERB;
            else if(dn.contains("delay")||dn.contains("retardo")||dn.contains("eco")) fx=FX_DELAY;
            nova_track_add_fx(e,tr,fx);
            // --- SIDECHAIN: si este procesador de dinámica tiene fuente, registrarla ---
            if(fxctx && d.sidechainSrc>=0 && tr<64 &&
               (dn.contains("compres")||dn.contains("duck")||dn.contains("puerta")||dn.contains("gate")||dn.contains("sidechain"))){
                if(d.sidechainSrc<m2e.size() && m2e[d.sidechainSrc]>=0){
                    fxctx->scSrc[tr]=m2e[d.sidechainSrc]; fxctx->scAmt[tr]=0.7f; }
            }
        }
        if(fxctx && tr<64) fxctx->rackOn[tr] = t.rackOn?1:0;   // RACK: plugins en paralelo si está activo
        // RUTEO MULTISALIDA: esta pista recibe un bus de un instrumento de otra pista
        if(fxctx && tr<64 && t.busSrcTrackMi>=0 && t.busSrcTrackMi<m2e.size() && m2e[t.busSrcTrackMi]>=0){
            fxctx->busSrcTrk[tr]=m2e[t.busSrcTrackMi]; fxctx->busSrcIdx[tr]=t.busSrcIdx;
            // el instrumento fuente debe procesarse SIEMPRE (aunque esté muteado) para llenar sus buses
            if(e==g_engine) nova_set_bus_source(e, m2e[t.busSrcTrackMi], 1); }
        if(claps) claps->push_back(chain);            // alineado al indice de pista del motor
        voice++;
    }
    // --- 2ª PASADA: enrutado de salida, con TODAS las pistas ya creadas (permite pista->pista) ---
    for(int mi=0; mi<P.tracks.size(); ++mi){ const Track& t=P.tracks[mi];
        if(t.isGroup) continue; int tr=m2e[mi]; if(tr<0) continue;
        bool isRet=(t.kind==TrackKind::Return)||t.name.toLower().startsWith("retorno");
        if(!isRet) nova_track_out(e,tr,resolveOut(mi)); }
    double end=0; for(const Track&t:P.tracks) for(const Clip&c:t.clips) end=qMax(end,c.startBeat+c.lenBeat);
    if(end<4) end=8;
    // El bucle solo actúa si el usuario lo activó (línea amarilla); si no, reproducción lineal.
    if(g_arranger && g_arranger->getLoopOn() && g_arranger->getLoopB()>g_arranger->getLoopA())
        nova_set_loop(e, g_arranger->getLoopA(), g_arranger->getLoopB(), 1);
    else
        nova_set_loop(e, 0, end, 0);
    // --- AUDIO DE SESIÓN: inyecta en bucle el audio de los clips de sesión en reproducción ---
    if(!novaSessionCells().isEmpty()){
        double sessEnd=qMax(end,16.0);
        for(auto it=novaSessionCells().begin(); it!=novaSessionCells().end(); ++it){
            int mi=it.key(); if(mi<0||mi>=m2e.size()||m2e[mi]<0) continue; int tr=m2e[mi];
            const SessAudio& sa=it.value(); if(sa.pcm.isEmpty()) continue;
            int ch=sa.ch>0?sa.ch:2; int fr=sa.pcm.size()/ch; double seg=sa.lenBeat>0?sa.lenBeat:4;
            if(seg<0.25) seg=0.25;   // evitar teselado excesivo
            if(fr<=0) continue;
            for(double s=0;s<sessEnd;s+=seg) nova_add_clip(e,tr, sa.pcm.constData(), fr, ch, s);   // tiled (loop)
        }
        end=qMax(end,16.0); nova_set_loop(e,0,end,1);   // ampliar el bucle para la sesión
    }
    if(fxctx){ fxctx->claps=claps; fxctx->eng=e; nova_set_track_fx_cb(e, trackFxCb, fxctx);     // post-FX + sidechain
               fxctx->groupClaps=groupClaps; nova_set_group_fx_cb(e, groupFxCb, fxctx); }       // FX de los buses de grupo
    else if(claps) nova_set_track_fx_cb(e, clapTrackCb, claps);                                 // solo plugins
    if(e==g_engine){   // publicar el calendario de notas para el hilo de audio (intercambio atómico)
        std::lock_guard<std::mutex> lk(g_schedMx);
        g_instScheds.swap(newScheds);
        g_seqWasPlaying=false;
    }
    if(doStream) nova_stream_start(e);   // prellena buffers y arranca el hilo lector de disco
}

static void setupEngine() {
    // motor vacio; MainWindow lo construye desde el proyecto (buildFromProject)
    // y arranca el audio, para que el mezclador y lo que suena salgan del arreglo.
    g_engine = nova_create(48000);
    nova_midi_open();   // abre la entrada MIDI por defecto (si hay) para poder Capturar MIDI
}
// Renderiza el audio REAL de una pista (en solo) y devuelve sus picos 0..1.
static QVector<float> renderTrackPeaks(int trackIdx, int nbuckets){
    NovaEngine *e=nova_create(48000);
    buildContent(e);
    for(int t=0;t<nova_track_count(e);t++) nova_track_solo(e,t, t==trackIdx);
    int frames=(int)(48000.0*8.0*60.0/nova_get_bpm(e));
    float *mix=(float*)malloc(sizeof(float)*frames*2);
    nova_set_pos_beat(e,0); nova_play(e);
    for(int d=0;d<frames;){ int n=(d+1024<=frames)?1024:frames-d; nova_render(e,mix+d*2,n); d+=n; }
    QVector<float> pk; pk.reserve(nbuckets);
    int per=frames/nbuckets; if(per<1)per=1;
    float gmax=0.0001f;
    for(int b=0;b<nbuckets;b++){ float mx=0;
        for(int n=0;n<per;n++){ int idx=b*per+n; if(idx<frames){ float a=std::fabs(mix[idx*2])+std::fabs(mix[idx*2+1]); if(a>mx)mx=a; } }
        pk.push_back(mx); if(mx>gmax)gmax=mx; }
    for(int i=0;i<pk.size();++i) pk[i]/=gmax;
    free(mix); nova_destroy(e);
    return pk;
}
// Exporta el contenido (8 beats) a un WAV. Usa un motor temporal (no toca el audio en marcha).
// Exporta un RANGO del arreglo [startBeat,endBeat) con cola; si endBeat<=startBeat exporta todo.
// normalize=true escala la mezcla a -0.3 dBFS. tailSec = cola tras el final (reverb/delay).
static bool exportWavRange(const char* path, double startBeat, double endBeat, bool normalize, double tailSec=1.0) {
    NovaEngine *ex=nova_create(48000);
    PluginChains claps, gclaps;   // plugins propios del motor de exportacion
    // exporta EL ARREGLO (lo que ves), no el contenido de demo
    TrackFxCtx fxc; if(g_proj) buildFromProject(ex,*g_proj,&claps,&fxc,&gclaps); else buildContent(ex);
    double bpm=nova_get_bpm(ex); if(bpm<=0)bpm=120;
    if(endBeat<=startBeat){   // por defecto: todo el arreglo (final del ultimo clip, minimo 8 beats)
        double eb=8; if(g_proj){ for(const Track&t:g_proj->tracks) for(const Clip&c:t.clips) eb=qMax(eb,c.startBeat+c.lenBeat); }
        startBeat=0; endBeat=eb;
    }
    if(endBeat<=startBeat) endBeat=startBeat+8;
    int frames=int(48000.0*(endBeat-startBeat)*60.0/bpm)+int(48000.0*qMax(0.0,tailSec));
    if(frames<1) frames=48000;
    float *mix=(float*)malloc(sizeof(float)*frames*2);
    nova_set_pos_beat(ex,startBeat); nova_play(ex);
    NovaProgressScope _prog("Exportando audio\u2026");
    int _pstep=qMax(1,frames/50);   // ~50 actualizaciones de la barra
    for(int d=0;d<frames;){ int n=(d+1024<=frames)?1024:frames-d; nova_render(ex,mix+d*2,n); d+=n;
        if((d % _pstep) < 1024) novaProgressSet("Exportando audio\u2026", (int)(100.0*d/frames)); }
    if(normalize){                                   // pico -> -0.3 dBFS (0.966) si hay senal util
        float pk=1e-9f; long N=(long)frames*2;
        for(long i=0;i<N;++i){ float a=fabsf(mix[i]); if(a>pk)pk=a; }
        if(pk>1e-4f){ float g=0.96605f/pk; for(long i=0;i<N;++i) mix[i]*=g; }
    }
    int ok=nova_write_wav(path,mix,frames,2,48000);
    free(mix); nova_destroy(ex); freeClaps(claps); freeClaps(gclaps);
    return ok!=0;
}
static bool exportWav(const char* path){ return exportWavRange(path,0,0,false); }

extern "C" int nova_sampler_load(const char* dir);
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    nova_vst3_logline("=========================================");
    nova_vst3_logline("NovaDAW3 ARRANCADO  v" "5.65");
    if (qEnvironmentVariableIsSet("NOVA_LIGHT")) novaLight()=true;
    // Cargar el banco de muestras del bajo realista (junto al .exe: samples/bass).
    { QString sd=QCoreApplication::applicationDirPath()+"/samples/bass";
      int ns=nova_sampler_load(sd.toLocal8Bit().constData());
      if(ns<=0){ sd=QCoreApplication::applicationDirPath()+"/samples";   // alternativa
                 nova_sampler_load(sd.toLocal8Bit().constData()); } }
    // ---- pantalla de carga con barra de progreso (solo en arranque normal) ----
    QWidget* splash=nullptr; QProgressBar* sbar=nullptr; QLabel* smsg=nullptr;
    bool gui = !qEnvironmentVariableIsSet("NOVA_X");
    auto step=[&](int pct,const char* m){ if(splash){ sbar->setValue(pct); smsg->setText(QString::fromUtf8(m)); app.processEvents(); } };
    if(gui){
        splash=new QWidget(nullptr, Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint|Qt::SplashScreen);
        splash->setFixedSize(480,250); splash->setStyleSheet("background:#0d0d11;border:1px solid #2a2a33;");
        QVBoxLayout* v=new QVBoxLayout(splash); v->setContentsMargins(34,30,34,26);
        QLabel* t=new QLabel("NovaDAW3"); t->setStyleSheet("color:#ffffff;font-size:32px;font-weight:bold;letter-spacing:2px;border:0;");
        QLabel* subt=new QLabel("ESTACI\u00d3N DE AUDIO"); subt->setStyleSheet("color:#5a6b7a;font-size:11px;letter-spacing:4px;border:0;");
        v->addWidget(t); v->addWidget(subt); v->addStretch();
        smsg=new QLabel("Iniciando\u2026"); smsg->setStyleSheet("color:#9a9aa6;font-size:11px;border:0;");
        sbar=new QProgressBar; sbar->setRange(0,100); sbar->setValue(0); sbar->setTextVisible(false); sbar->setFixedHeight(9);
        sbar->setStyleSheet("QProgressBar{background:#1b1b22;border:0;border-radius:4px;} QProgressBar::chunk{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #3a9ad0,stop:1 #5ac8ff);border-radius:4px;}");
        v->addWidget(smsg); v->addWidget(sbar);
        splash->show();
        if(QScreen* sc=QGuiApplication::primaryScreen()) splash->move(sc->geometry().center()-splash->rect().center());
        app.processEvents();
    }
    step(12,"Aplicando tema\u2026");
    app.setStyleSheet(appStyle());
    step(35,"Cargando motor de audio\u2026");
    setupEngine();
    step(68,"Escaneando plugins\u2026");
    MainWindow w;
    step(92,"Preparando interfaz\u2026");
    w.show();
    if(splash){ step(100,"Listo"); splash->close(); splash->deleteLater(); }
    if (qEnvironmentVariableIsSet("NOVA_OPEN")) w.testOpen(qEnvironmentVariable("NOVA_OPEN"));
    if (qEnvironmentVariableIsSet("NOVA_BPM"))  w.testSetBpm(qEnvironmentVariable("NOVA_BPM").toDouble());
    if (qEnvironmentVariableIsSet("NOVA_SELTRK")) w.testSelTrk(qEnvironmentVariable("NOVA_SELTRK").toInt());
    if (qEnvironmentVariableIsSet("NOVA_CLAPADD")) {   // anadir un .clap a la pista 0 (verificacion)
        w.testAddClapToTrack0(qEnvironmentVariable("NOVA_CLAPADD"));
    }
    if (qEnvironmentVariableIsSet("NOVA_WAV")) {   // exportar el arreglo y salir (verificacion)
        bool ok=exportWav(qgetenv("NOVA_WAV").constData());
        fprintf(stderr,"NOVA_WAV export ok=%d\n", ok?1:0); return 0;
    }
    if (qEnvironmentVariableIsSet("NOVA_PLUGTEST")) {  // listar plugins escaneados y salir
        auto ps=novaScanPlugins();
        fprintf(stderr,"PLUGINS encontrados: %d\n", (int)ps.size());
        for(const PluginInfo&p: ps) fprintf(stderr,"  [%s] %s -> %s\n", p.clap?"CLAP":"VST3", p.name.toUtf8().constData(), p.path.toUtf8().constData());
        return 0;
    }
    if (qEnvironmentVariableIsSet("NOVA_COMP2CLIP")) { w.testCompToClip(); return 0; }
    if (qEnvironmentVariableIsSet("NOVA_FLATTEN")) { w.testFlatten(); return 0; }
    if (qEnvironmentVariableIsSet("NOVA_LOOPCOMP")) { w.testLoopComp(); return 0; }
    if (qEnvironmentVariableIsSet("NOVA_EDITEST")) { w.testEditor(); return 0; }
    if (qEnvironmentVariableIsSet("NOVA_SAVELOAD")) { w.testSaveLoad(); return 0; }
    if (qEnvironmentVariableIsSet("NOVA_WARPHELP")) {  // prueba del helper de warp por toma/volcado
        int SR=48000, ch=2; double bpm=120; double lenBeat=4.0;  // 1 compas 4/4 = 2s
        long fr=(long)(lenBeat*60.0/bpm*SR); QVector<float> pcm(fr*ch, 0.f);
        // acordes a destiempo: beats 0.15, 1.10, 1.95, 3.05
        double offb[4]={0.15,1.10,1.95,3.05};
        for(double b:offb){ long c0=(long)(b/lenBeat*fr);
            for(long i=0;i<SR/8 && c0+i<fr;i++){ float e=std::exp(-i/(SR*0.05)); float v=0.5f*e*(float)std::sin(i*0.05);
                pcm[(c0+i)*2]=v; pcm[(c0+i)*2+1]=v; } }
        auto det=[&](const QVector<float>&p){ QVector<double> o=novaDetectOnsets(p.constData(),p.size()/ch,ch);
            QStringList s; for(double u:o) s<<QString::number(u*lenBeat,'f',3); return s.join(", "); };
        fprintf(stderr,"NOVA_WARPHELP antes (beats): %s\n", det(pcm).toUtf8().constData());
        QVector<float> w=novaWarpPcmToGrid(pcm, ch, lenBeat, 4, 0);
        fprintf(stderr,"NOVA_WARPHELP despues (beats): %s  [frames %lld->%lld]\n",
                det(w).toUtf8().constData(), (long long)(pcm.size()/ch), (long long)(w.size()/ch));
        return 0;
    }
    if (qEnvironmentVariableIsSet("NOVA_STREAMTEST")) {  // compara render RAM vs streaming
        int SR=48000, ch=2;
        for(int cs=0; cs<2; ++cs){
            int secs = cs==0?3:10; int fr=SR*secs;
            float* sig=(float*)malloc((size_t)fr*ch*sizeof(float));
            for(int i=0;i<fr;i++){ sig[i*2]=0.6f*(float)std::sin(i*0.02); sig[i*2+1]=0.4f*(float)std::sin(i*0.013); }
            NovaEngine* er=nova_create(SR); int tr=nova_add_track(er,"T"); nova_track_gain(er,tr,1.0f); nova_track_pan(er,tr,0.5f);
            nova_add_clip(er,tr,sig,fr,ch,0.0);
            nova_write_wav_f32("/tmp/stm.wav",sig,fr,ch,SR);
            NovaEngine* es=nova_create(SR); nova_set_streaming(es,1);
            int ts=nova_add_track(es,"T"); nova_track_gain(es,ts,1.0f); nova_track_pan(es,ts,0.5f);
            int rc=nova_add_clip_stream(es,ts,"/tmp/stm.wav",fr,ch,0.0);
            nova_stream_start(es);
            nova_set_pos_beat(er,0); nova_play(er); nova_set_pos_beat(es,0); nova_play(es);
            int block=1024; float br[2048], bs[2048]; double maxd=0; long nz=0;
            for(int d=0; d<fr; d+=block){ int n=(d+block<=fr)?block:fr-d;
                nova_render(er,br,n); nova_render(es,bs,n);
                for(int i=0;i<n*2;i++){ double df=std::fabs(br[i]-bs[i]); if(df>maxd)maxd=df; if(std::fabs(bs[i])>1e-6)nz++; }
                if(cs==1) QThread::usleep(1200);   // deja respirar al hilo lector en el clip largo
            }
            fprintf(stderr,"NOVA_STREAMTEST %2ds: add_stream=%d  maxdiff_RAMvsSTREAM=%.6f  muestras_no_cero=%ld\n", secs, rc, maxd, nz);
            nova_destroy(er); nova_destroy(es); free(sig);
        }
        return 0;
    }
    if (qEnvironmentVariableIsSet("NOVA_PEAKCACHE")) {  // prueba: guardar/abrir picos en el .ndaw
        Project P; Track t; t.name="T";
        Clip c; c.startBeat=0; c.lenBeat=8; c.name="clip"; c.wavPath="x.wav";
        c.peaks.resize(1400); for(int i=0;i<1400;i++) c.peaks[i]=0.5f+0.5f*std::sin(i*0.05);
        t.clips.push_back(c);
        Take tk; tk.name="tk"; tk.peaks.resize(800); for(int i=0;i<800;i++) tk.peaks[i]=(i%100)/100.0f;
        t.takes.push_back(tk); P.tracks.push_back(t);
        ProjIO::save(P, "/tmp/pk_test.ndaw");
        Project Q; bool ok=ProjIO::load(Q, "/tmp/pk_test.ndaw");
        bool hasP=false, hasT=false; { QFile f("/tmp/pk_test.ndaw"); f.open(QIODevice::ReadOnly); QString s=f.readAll();
            hasP=s.contains("\nPEAKS\t"); hasT=s.contains("\nTPEAKS\t"); }
        double errC=1, errK=1; int nC=0,nK=0;
        if(ok && !Q.tracks.isEmpty()){
            if(!Q.tracks[0].clips.isEmpty()){ auto&pk=Q.tracks[0].clips[0].peaks; nC=pk.size();
                double e=0; int m=qMin(nC,1400); for(int i=0;i<m;i++) e=qMax(e,(double)qAbs(pk[i]-(0.5f+0.5f*std::sin(i*0.05)))); errC=e; }
            if(!Q.tracks[0].takes.isEmpty()){ auto&pk=Q.tracks[0].takes[0].peaks; nK=pk.size();
                double e=0; int m=qMin(nK,800); for(int i=0;i<m;i++) e=qMax(e,(double)qAbs(pk[i]-(float)((i%100)/100.0f))); errK=e; }
        }
        fprintf(stderr,"NOVA_PEAKCACHE: ok=%d  linea_PEAKS=%d linea_TPEAKS=%d  clip_picos=%d err=%.4f  take_picos=%d err=%.4f\n",
                ok,hasP,hasT,nC,errC,nK,errK);
        return 0;
    }
    if (qEnvironmentVariableIsSet("NOVA_PLUGINFACE")) {  // render de las 10 graficas (prueba visual)
        QStringList names={"NovaComp","NovaEQ","NovaVerb","NovaDelay","NovaDrive","NovaGate","NovaLimiter","NovaDeEsser","NovaChorus","NovaFlanger"};
        int cols=2, rows=5, cw=360, ch=150; QPixmap big(cols*cw+20, rows*ch+20); big.fill(QColor(0x0e,0x0e,0x10));
        QPainter bp(&big);
        for(int i=0;i<names.size();++i){ PluginFace f(names[i]); f.resize(cw-10,ch-10);
            f.norms.resize(8); for(int k=0;k<8;++k) f.norms[k]=0.3+0.5*((i*7+k*3)%10)/10.0;
            QPixmap p(f.size()); p.fill(Qt::transparent); f.render(&p);
            bp.drawPixmap(10+(i%cols)*cw, 10+(i/cols)*ch, p); }
        bp.end(); QString out=qEnvironmentVariable("NOVA_PLUGINFACE");
        if(!out.isEmpty()&&out!="1") big.save(out);
        fprintf(stderr,"NOVA_PLUGINFACE: %d graficas renderizadas\n",(int)names.size());
        return 0;
    }
    if (qEnvironmentVariableIsSet("NOVA_RECTEST")) {   // simular grabar->clip->exportar
        w.toggleRecord();                      // empezar (stub arranca captura)
        w.toggleRecord();                      // parar (stub entrega tono 440 Hz -> crea clip)
        bool ok=exportWav(qgetenv("NOVA_RECTEST").constData());
        fprintf(stderr,"NOVA_RECTEST export ok=%d\n", ok?1:0); return 0;
    }
    if (qEnvironmentVariableIsSet("NOVA_SHOT")) {
        QTimer::singleShot(600, [&](){
            if (qEnvironmentVariableIsSet("NOVA_TAB"))
                if (QTabWidget *tw = w.findChild<QTabWidget*>())
                    tw->setCurrentIndex(qEnvironmentVariableIntValue("NOVA_TAB"));
            if (qEnvironmentVariableIsSet("NOVA_MAIN"))
                if (QStackedWidget *s = w.findChild<QStackedWidget*>("mainStack"))
                    s->setCurrentIndex(qEnvironmentVariableIntValue("NOVA_MAIN"));
            if (qEnvironmentVariableIsSet("NOVA_PIANO"))
                if (QStackedWidget *s = w.findChild<QStackedWidget*>("editorStack"))
                    s->setCurrentIndex(1);
            if (qEnvironmentVariableIsSet("NOVA_EDIT"))
                if (QStackedWidget *s = w.findChild<QStackedWidget*>("editorStack"))
                    s->setCurrentIndex(qEnvironmentVariableIntValue("NOVA_EDIT"));
            if (qEnvironmentVariableIsSet("NOVA_EXPAND") && g_arranger)
                g_arranger->expandAllGroups();
            if (qEnvironmentVariableIsSet("NOVA_SEL") && DevicesView::instance)
                DevicesView::instance->showTrack(qEnvironmentVariableIntValue("NOVA_SEL"));
            QTimer::singleShot(200, [&](){ w.grab().save(QString::fromLocal8Bit(qgetenv("NOVA_SHOT"))); app.quit(); });
        });
    }
    int rc = app.exec();
    novaOutStop();
    nova_destroy(g_engine);
    return rc;
}
