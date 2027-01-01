// NovaDAW3 (Qt) — vistas del panel inferior
#include <cmath>
// Hito 3: Dispositivos (rack de plugins con mandos)
// Hito 4: Editor (onda, warp, envolventes)
// Hito 5: Mezclador (canales, faders, PAN, envios)
#pragma once
#include <QtWidgets>
#include <QPainterPath>
#include <QRandomGenerator>
#include "model.h"
#include "nova_core.h"
#include "nova_warp.h"
#include "midi_out.h"
#include <functional>
extern NovaEngine* g_engine;          // motor (definido en main.cpp)
extern const Project* g_proj;         // proyecto actual (definido en main.cpp) — para sincronizar mezclador/pistas
extern "C" int nova_asio_output_latency_frames(void);   // latencia de salida (compensar el cursor)
extern QVector<float> g_editorPeaks;  // onda real de la pista del editor

// ---------------------------------------------------------------------------
// Mando giratorio (knob) con etiqueta y valor
// ---------------------------------------------------------------------------
class Knob : public QWidget {
    QString cap, val; double norm; int lastY=0;
public:
    std::function<void(float)> onChange;   // llamado al arrastrar (0..1)
    QColor accent=QColor(0xe8,0xb2,0x00);  // color del plugin
    int rad=14;                            // radio (se puede agrandar)
    Knob(const QString &c, const QString &v, double n=0.5, QWidget *p=nullptr)
        : QWidget(p), cap(c), val(v), norm(n) { setFixedSize(66,58); setCursor(Qt::SizeVerCursor); }
    void setVal(const QString&v){ val=v; update(); }
    void setAccent(const QColor&c){ accent=c; update(); }
    void setNorm(double n){ norm=qBound(0.0,n,1.0); update(); }
    double value() const { return norm; }
    void mousePressEvent(QMouseEvent*e) override { lastY=e->y(); }
    void mouseDoubleClickEvent(QMouseEvent*) override { norm=0.5; update(); if(onChange)onChange((float)norm); }
    void mouseMoveEvent(QMouseEvent*e) override {
        if(e->buttons()&Qt::LeftButton){ double sp=(e->modifiers()&Qt::ShiftModifier)?600.0:150.0;
            norm=qBound(0.0, norm-(e->y()-lastY)/sp, 1.0); lastY=e->y();
            update(); if(onChange) onChange((float)norm); }
    }
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.setRenderHint(QPainter::Antialiasing);
        int cx=width()/2, cy=height()/2-4, r=rad;
        g.setPen(T_TEXTDIM()); QFont f=g.font(); f.setPointSize(6); g.setFont(f);
        g.drawText(QRect(0,0,width(),9), Qt::AlignCenter, cap);
        g.setPen(QPen(QColor(0x3a,0x3a,0x3a),2)); g.setBrush(QColor(0x1b,0x1b,0x1e));
        g.drawEllipse(QPoint(cx,cy+2), r, r);
        double a0=-220, a1=a0 - 260*norm;
        g.setPen(QPen(accent,2));
        g.drawArc(cx-r,cy+2-r,2*r,2*r, int(a0*16), int((a1-a0)*16));
        double ang=qDegreesToRadians(a1);
        g.setPen(QPen(QColor(0xe8,0xe8,0xe8),2));
        g.drawLine(cx,cy+2, cx+int(r*0.8*qCos(ang)), cy+2-int(r*0.8*qSin(ang)));
        g.setPen(T_TEXT()); f.setPointSize(6); g.setFont(f);
        g.drawText(QRect(0,height()-11,width(),10), Qt::AlignCenter, val);
    }
};

// ---------------------------------------------------------------------------
// Caja de un plugin/dispositivo
// ---------------------------------------------------------------------------
class PluginBox : public QFrame {
    QPoint dragStart; bool mayDrag=false;
public:
    int myIndex=-1;                               // posición en la cadena (para arrastrar)
    bool isRack=false;                            // es un rack de instrumentos (tiene zonas)
    std::function<void(int,int)> onReorder;       // arrastrar: mover de -> a
    std::function<void()> onRemove, onBypass, onMoveLeft, onMoveRight, onSavePreset, onLoadPreset, onZones, onOpenUI;
    std::function<void(int)> onSidechain;         // seleccionar fuente de sidechain (índice de pista, -1=ninguna)
    void mouseDoubleClickEvent(QMouseEvent*) override { if(onOpenUI) onOpenUI(); }
    void mousePressEvent(QMouseEvent*e) override { if(e->button()==Qt::LeftButton){ dragStart=e->pos(); mayDrag=true; } QFrame::mousePressEvent(e); }
    void mouseMoveEvent(QMouseEvent*e) override {
        if(mayDrag && (e->buttons()&Qt::LeftButton) && (e->pos()-dragStart).manhattanLength()>QApplication::startDragDistance()){
            mayDrag=false;
            QDrag *dr=new QDrag(this); QMimeData *md=new QMimeData();
            md->setData("application/x-novadaw-dev", QByteArray::number(myIndex));
            dr->setMimeData(md); dr->exec(Qt::MoveAction);
        }
        QFrame::mouseMoveEvent(e);
    }
    void contextMenuEvent(QContextMenuEvent*e) override {
        QMenu m;
        QAction*ui = onOpenUI? m.addAction("Abrir pantalla del plugin") : nullptr;
        QAction*byp=m.addAction("Desactivar (bypass)");
        QAction*zn = isRack? m.addAction("Editar zonas de instrumento...") : nullptr;
        m.addSeparator();
        QAction*ml=m.addAction("Mover a la izquierda"); QAction*mr=m.addAction("Mover a la derecha");
        m.addSeparator();
        QAction*sp=m.addAction("Guardar preset..."); QAction*lp=m.addAction("Cargar preset...");
        m.addSeparator();
        QAction*rem=m.addAction("Quitar dispositivo");
        QAction*a=m.exec(e->globalPos());
        if(ui && a==ui && onOpenUI) onOpenUI();
        else if(a==rem && onRemove) onRemove();
        else if(a==byp && onBypass) onBypass();
        else if(zn && a==zn && onZones) onZones();
        else if(a==ml && onMoveLeft) onMoveLeft();
        else if(a==mr && onMoveRight) onMoveRight();
        else if(a==sp && onSavePreset) onSavePreset();
        else if(a==lp && onLoadPreset) onLoadPreset();
    }
    PluginBox(const Device &d, int fxIndex=-1, int engTrack=0, QWidget *p=nullptr) : QFrame(p) {
        setFixedWidth(190);
        setObjectName("devBox");
        { QString ln=d.name.toLower(); isRack = ln.contains("rack") && (ln.contains("instrument")||ln.contains("instr")); }
        QVBoxLayout *v=new QVBoxLayout(this); v->setContentsMargins(0,0,0,0); v->setSpacing(0);
        // barra de titulo
        QFrame *tb=new QFrame; tb->setObjectName("edTool");
        QHBoxLayout *th=new QHBoxLayout(tb); th->setContentsMargins(6,3,6,3); th->setSpacing(4);
        // punto de estado = boton de bypass (clic para activar/desactivar)
        QPushButton *dot=new QPushButton(QChar(0x25CF)); dot->setFlat(true); dot->setFixedSize(16,16);
        dot->setCursor(Qt::PointingHandCursor); dot->setToolTip("Activar/desactivar (bypass)");
        dot->setStyleSheet(QString("QPushButton{border:0;font-size:10px;color:%1;}").arg(d.bypass?"#666":"#e8b200"));
        QObject::connect(dot,&QPushButton::clicked,[this]{ if(onBypass) onBypass(); });
        QLabel *nm=new QLabel(d.name); nm->setStyleSheet(d.bypass?"color:#888;font-weight:bold;font-size:11px;":"color:#e8e8e8;font-weight:bold;font-size:11px;");
        // X = cerrar/quitar el dispositivo (boton real conectado a onRemove)
        QPushButton *x=new QPushButton(QChar(0x00D7)); x->setFlat(true); x->setFixedSize(18,18);
        x->setCursor(Qt::PointingHandCursor); x->setToolTip("Quitar dispositivo");
        x->setStyleSheet("QPushButton{border:0;color:#9a9a9a;font-size:15px;font-weight:bold;}QPushButton:hover{color:#fff;}");
        QObject::connect(x,&QPushButton::clicked,[this]{ if(onRemove) onRemove(); });
        th->addWidget(dot); th->addWidget(nm); th->addStretch(); th->addWidget(x);
        v->addWidget(tb);
        // modo
        QLabel *mode=new QLabel(d.mode); mode->setStyleSheet("color:#8a8a8a;font-size:9px;padding:3px 6px;");
        v->addWidget(mode);
        // selector de SIDECHAIN para procesadores de dinámica (compresor/puerta/duck/sidechain)
        QString ln=d.name.toLower();
        if(ln.contains("compres")||ln.contains("puerta")||ln.contains("duck")||ln.contains("gate")||ln.contains("sidechain")){
            QWidget*scw=new QWidget; QHBoxLayout*sh=new QHBoxLayout(scw); sh->setContentsMargins(6,0,6,2); sh->setSpacing(3);
            QLabel*sl=new QLabel("SC:"); sl->setStyleSheet("color:#8a8a8a;font-size:9px;"); sh->addWidget(sl);
            QComboBox*sc=new QComboBox; sc->addItem("Ninguno"); sc->addItems(novaTrackNamesCache());
            sc->setCurrentIndex(d.sidechainSrc>=0? d.sidechainSrc+1 : 0);
            sc->setStyleSheet("QComboBox{background:#141414;color:#c8c8c8;border:1px solid #333;border-radius:2px;font-size:9px;padding:1px 3px;}");
            sc->setToolTip("Fuente de sidechain: la señal de esta pista dispara el procesador");
            QObject::connect(sc,QOverload<int>::of(&QComboBox::currentIndexChanged),[this](int idx){ if(onSidechain) onSidechain(idx-1); });
            sh->addWidget(sc,1); v->addWidget(scw);
        }
        // rejilla de mandos (4 por fila)
        QWidget *grid=new QWidget; QGridLayout *gl=new QGridLayout(grid);
        gl->setContentsMargins(4,0,4,6); gl->setSpacing(2);
        Knob *first=nullptr;
        for (int i=0;i<d.params.size();++i) {
            const Param &pm=d.params[i];
            Knob *k=new Knob(pm.name, pm.value, pm.norm);
            if(i==0) first=k;
            gl->addWidget(k, i/4, i%4);
        }
        // el primer mando controla la intensidad del efecto real (pista del motor)
        if(first && fxIndex>=0 && engTrack>=0)
            first->onChange=[fxIndex,engTrack](float v){ if(g_engine) nova_track_fx_amount(g_engine,engTrack,fxIndex,v); };
        v->addWidget(grid); v->addStretch();
    }
};

// ---------------------------------------------------------------------------
// Vista Dispositivos: cadena horizontal de plugins de la pista
// ---------------------------------------------------------------------------
class ClickAddLabel : public QLabel { public: std::function<void()> onClick;
    void mousePressEvent(QMouseEvent*) override { if(onClick) onClick(); } };

// --- Presets de dispositivo: guardar/cargar los parametros de un Device a un fichero .nfx ---
inline bool novaSaveDevicePreset(const Device& d, QWidget* parent){
    QString path=QFileDialog::getSaveFileName(parent,"Guardar preset de dispositivo", d.name+".nfx","Preset NovaFX (*.nfx)");
    if(path.isEmpty()) return false;
    if(!path.endsWith(".nfx",Qt::CaseInsensitive)) path+=".nfx";
    QFile f(path); if(!f.open(QIODevice::WriteOnly|QIODevice::Text)) return false;
    QTextStream o(&f); o.setCodec("UTF-8");
    o<<"NOVAFXPRESET\t1\n"; o<<"NAME\t"<<d.name<<"\n"; o<<"MODE\t"<<d.mode<<"\n";
    for(const Param&p:d.params) o<<"PARAM\t"<<p.name<<"\t"<<p.value<<"\t"<<p.norm<<"\n";
    return true;
}
// --- Editor de zonas de un rack de instrumentos (split de teclado/velocity, como Ableton) ---
inline void novaEditZones(Device& d, QWidget* parent){
    QDialog dl(parent); dl.setWindowTitle("Zonas del rack de instrumentos"); dl.setMinimumWidth(520);
    QVBoxLayout*v=new QVBoxLayout(&dl);
    QLabel*info=new QLabel("Cada zona toca un instrumento en un rango de notas (0–127) y de velocidad (1–127). "
        "Las notas que caen en varias zonas suenan en todas (capas).");
    info->setWordWrap(true); info->setStyleSheet("color:#9a9a9a;"); v->addWidget(info);
    QTableWidget*tb=new QTableWidget(0,5,&dl);
    tb->setHorizontalHeaderLabels({"Instrumento","Nota min","Nota max","Vel min","Vel max"});
    tb->horizontalHeader()->setStretchLastSection(true);
    QStringList insts={"NovaSynth","FM 4 op","Supersierra","Bajo mono","Piano eléctrico","Órgano",
        "Caja de ritmos","Sampler","Drum Rack","Wavetable","Cuerdas","Coro"};
    auto addRow=[&](const RackZone&z){ int r=tb->rowCount(); tb->insertRow(r);
        QComboBox*cb=new QComboBox; cb->addItems(insts); cb->setEditable(true); cb->setCurrentText(z.instrument); tb->setCellWidget(r,0,cb);
        tb->setItem(r,1,new QTableWidgetItem(QString::number(z.loKey)));
        tb->setItem(r,2,new QTableWidgetItem(QString::number(z.hiKey)));
        tb->setItem(r,3,new QTableWidgetItem(QString::number(z.loVel)));
        tb->setItem(r,4,new QTableWidgetItem(QString::number(z.hiVel))); };
    if(d.zones.isEmpty()) addRow(RackZone{}); else for(const RackZone&z:d.zones) addRow(z);
    v->addWidget(tb);
    QHBoxLayout*hb=new QHBoxLayout();
    QPushButton*add=new QPushButton("Añadir zona"), *del=new QPushButton("Quitar");
    QObject::connect(add,&QPushButton::clicked,[&]{ addRow(RackZone{}); });
    QObject::connect(del,&QPushButton::clicked,[&]{ int r=tb->currentRow(); if(r>=0) tb->removeRow(r); });
    hb->addWidget(add); hb->addWidget(del); hb->addStretch(); v->addLayout(hb);
    QDialogButtonBox*bb=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    QObject::connect(bb,&QDialogButtonBox::accepted,&dl,&QDialog::accept); QObject::connect(bb,&QDialogButtonBox::rejected,&dl,&QDialog::reject);
    v->addWidget(bb);
    if(dl.exec()!=QDialog::Accepted) return;
    QVector<RackZone> zs;
    for(int r=0;r<tb->rowCount();++r){ RackZone z;
        if(QComboBox*cb=qobject_cast<QComboBox*>(tb->cellWidget(r,0))) z.instrument=cb->currentText();
        z.loKey=qBound(0, tb->item(r,1)?tb->item(r,1)->text().toInt():0, 127);
        z.hiKey=qBound(0, tb->item(r,2)?tb->item(r,2)->text().toInt():127, 127);
        z.loVel=qBound(1, tb->item(r,3)?tb->item(r,3)->text().toInt():1, 127);
        z.hiVel=qBound(1, tb->item(r,4)?tb->item(r,4)->text().toInt():127, 127);
        if(z.hiKey<z.loKey) std::swap(z.hiKey,z.loKey); if(z.hiVel<z.loVel) std::swap(z.hiVel,z.loVel);
        zs.push_back(z); }
    d.zones=zs; novaStatus(QString("Zonas del rack: %1").arg(zs.size()));
}
inline bool novaLoadDevicePreset(Device& d, QWidget* parent){
    QString path=QFileDialog::getOpenFileName(parent,"Cargar preset de dispositivo","","Preset NovaFX (*.nfx)");
    if(path.isEmpty()) return false;
    QFile f(path); if(!f.open(QIODevice::ReadOnly|QIODevice::Text)) return false;
    QTextStream in(&f); in.setCodec("UTF-8");
    Device nd; nd.name=d.name; nd.mode=d.mode; nd.bypass=d.bypass;
    nd.pluginPath=d.pluginPath; nd.pluginClap=d.pluginClap; bool any=false;
    while(!in.atEnd()){ QString line=in.readLine(); QStringList c=line.split('\t');
        if(c.isEmpty()) continue;
        if(c[0]=="NAME" && c.size()>=2) nd.name=c[1];
        else if(c[0]=="MODE" && c.size()>=2) nd.mode=c[1];
        else if(c[0]=="PARAM" && c.size()>=4){ Param p; p.name=c[1]; p.value=c[2]; p.norm=c[3].toDouble(); nd.params.push_back(p); any=true; } }
    if(!any && nd.params.isEmpty()) return false;
    d=nd; return true;
}
// --- Mando de macro: un Knob con menú contextual para asignarlo a un parámetro ---
class MacroKnob : public Knob {
public:
    std::function<void()> onAssign;
    MacroKnob(const QString&c,double n,QWidget*p=nullptr):Knob(c,QString::number(int(n*100))+"%",n,p){}
    void contextMenuEvent(QContextMenuEvent*) override { if(onAssign) onAssign(); }
};
// --- Rack de 8 macros de la pista (como Ableton) ---
class MacroRack : public QFrame {
    Project* P; int trackIdx; int engTrack;
public:
    std::function<void()> onChanged;
    MacroRack(Project*p,int ti,int eng,QWidget*parent=nullptr):QFrame(parent),P(p),trackIdx(ti),engTrack(eng){
        setObjectName("devBox"); setFixedWidth(200);
        if(trackIdx<0||trackIdx>=P->tracks.size()) return;
        Track& t=P->tracks[trackIdx];
        while(t.macros.size()<8){ Macro m; m.name=QString("Macro %1").arg(t.macros.size()+1); t.macros.push_back(m); }
        QVBoxLayout*v=new QVBoxLayout(this); v->setContentsMargins(0,0,0,0); v->setSpacing(0);
        QFrame*tb=new QFrame; tb->setObjectName("edTool"); QHBoxLayout*th=new QHBoxLayout(tb); th->setContentsMargins(6,3,6,3);
        QLabel*nm=new QLabel("Macros"); nm->setStyleSheet("color:#e8e8e8;font-weight:bold;font-size:11px;"); th->addWidget(nm); th->addStretch();
        v->addWidget(tb);
        QWidget*grid=new QWidget; QGridLayout*gl=new QGridLayout(grid); gl->setContentsMargins(4,4,4,6); gl->setSpacing(2);
        for(int i=0;i<8;++i){ Macro&m=t.macros[i];
            MacroKnob*k=new MacroKnob(m.name,m.value); k->setToolTip("Macro "+QString::number(i+1)+" \u00B7 clic derecho para asignar a un parámetro");
            int idx=i; k->onChange=[this,idx](float val){ applyMacro(idx,val); };
            k->onAssign=[this,idx]{ assignMenu(idx); };
            gl->addWidget(k, i/4, i%4); }
        v->addWidget(grid); v->addStretch();
    }
    void applyMacro(int i,float val){ if(trackIdx<0||trackIdx>=P->tracks.size()) return; Track&t=P->tracks[trackIdx];
        if(i<0||i>=t.macros.size()) return; Macro&m=t.macros[i]; m.value=val;
        if(m.devIdx>=0 && m.devIdx<t.devices.size()){ Device&d=t.devices[m.devIdx];
            if(m.paramIdx>=0 && m.paramIdx<d.params.size()){ d.params[m.paramIdx].norm=val;
                if(m.paramIdx==0 && g_engine && engTrack>=0) nova_track_fx_amount(g_engine,engTrack,m.devIdx,val);
                novaStatus(QString("%1 \u2192 %2 / %3 = %4%").arg(m.name,d.name,d.params[m.paramIdx].name).arg(int(val*100))); } } }
    void assignMenu(int i){ if(trackIdx<0||trackIdx>=P->tracks.size()) return; Track&t=P->tracks[trackIdx];
        if(i<0||i>=t.macros.size()) return;
        QMenu menu; QAction*none=menu.addAction("Sin asignar"); menu.addSeparator();
        QVector<QPair<QAction*,QPair<int,int>>> acts;
        for(int di=0;di<t.devices.size();++di){ Device&d=t.devices[di]; QMenu*sm=menu.addMenu(d.name);
            for(int pi=0;pi<d.params.size();++pi){ QAction*a=sm->addAction(d.params[pi].name);
                acts.append(qMakePair(a,qMakePair(di,pi))); } }
        QAction*ch=menu.exec(QCursor::pos()); if(!ch) return;
        if(ch==none){ t.macros[i].devIdx=-1; t.macros[i].paramIdx=-1; novaStatus(t.macros[i].name+": sin asignar"); return; }
        for(auto&pr:acts) if(ch==pr.first){ t.macros[i].devIdx=pr.second.first; t.macros[i].paramIdx=pr.second.second;
            novaStatus(QString("%1 asignada a %2 / %3").arg(t.macros[i].name, t.devices[pr.second.first].name, t.devices[pr.second.first].params[pr.second.second].name)); return; } }
};

class DevicesView : public QWidget {
    QHBoxLayout *h; Project *P; int curTrack=-1;
public:
    inline static DevicesView* instance=nullptr;
    DevicesView(Project *p, QWidget *parent=nullptr) : QWidget(parent), P(p) {
        h=new QHBoxLayout(this); h->setContentsMargins(8,8,8,8); h->setSpacing(8);
        instance=this; setAcceptDrops(true); showTrack(0);
    }
    void dragEnterEvent(QDragEnterEvent*e) override { if(e->mimeData()->hasFormat("application/x-novadaw-dev")) e->acceptProposedAction(); }
    void dragMoveEvent(QDragMoveEvent*e) override { if(e->mimeData()->hasFormat("application/x-novadaw-dev")) e->acceptProposedAction(); }
    void dropEvent(QDropEvent*e) override {
        if(!e->mimeData()->hasFormat("application/x-novadaw-dev")) return;
        if(!P||curTrack<0||curTrack>=P->tracks.size()) return;
        int from=e->mimeData()->data("application/x-novadaw-dev").toInt();
        // destino: la caja de plugin cuyo centro X esté más cerca del punto de soltado
        int dropX=e->pos().x();
        int to=P->tracks[curTrack].devices.size()-1; int bi=0;
        for(int k=0;k<h->count();++k){ QWidget*w=h->itemAt(k)->widget(); if(!dynamic_cast<PluginBox*>(w)) continue;
            int cx=w->x()+w->width()/2; if(dropX<cx){ to=bi; break; } bi++; }
        auto&dev=P->tracks[curTrack].devices;
        if(from>=0&&from<dev.size()&&to>=0&&to<dev.size()&&from!=to){
            dev.move(from,to); novaClipEdited(); showTrack(curTrack); novaStatus("Dispositivo reordenado"); }
        e->acceptProposedAction();
    }
    void clearBoxes(){ QLayoutItem*it; while((it=h->takeAt(0))){ if(it->widget()) it->widget()->deleteLater(); delete it; } }
    void populate(const QString& title, const QVector<Device>& devs, int engTrack, int trackIdx){
        clearBoxes();
        { QWidget* tw=new QWidget; QVBoxLayout* tv=new QVBoxLayout(tw); tv->setContentsMargins(0,0,0,0); tv->setSpacing(4);
          QLabel *tl=new QLabel("Cadena:\n"+title); tl->setStyleSheet("color:#d0d0d0;font-weight:bold;font-size:11px;");
          tl->setAlignment(Qt::AlignTop|Qt::AlignLeft); tv->addWidget(tl);
          if(trackIdx>=0 && trackIdx<P->tracks.size()){ int ti=trackIdx;
            QPushButton* rk=new QPushButton("RACK"); rk->setCheckable(true);
            rk->setChecked(P->tracks[ti].rackOn); rk->setFixedHeight(18);
            rk->setToolTip("Rack de efectos: procesa los plugins en cadenas PARALELAS (asigna cada plugin a una cadena 0-3)");
            rk->setStyleSheet("QPushButton{background:#1a1a1a;border:1px solid #333;border-radius:2px;color:#aaa;font-size:9px;}"
                              "QPushButton:checked{background:#c8921e;color:#111;font-weight:bold;}");
            QObject::connect(rk,&QPushButton::clicked,[this,ti](bool on){ if(ti<P->tracks.size()){ P->tracks[ti].rackOn=on; novaClipEdited(); showTrack(ti);
                novaStatus(on?"Rack ON · los plugins suenan en paralelo por cadenas":"Rack OFF · plugins en serie"); } });
            tv->addWidget(rk); }
          tv->addStretch(); tw->setFixedWidth(78); h->addWidget(tw); }
        if(trackIdx>=0){ MacroRack*mr=new MacroRack(P,trackIdx,engTrack); h->addWidget(mr); }   // rack de macros al principio
        // --- BLOQUE DEL INSTRUMENTO (bajo/sinte): primero en la cadena, doble clic abre su editor ---
        if(trackIdx>=0 && trackIdx<P->tracks.size() && !P->tracks[trackIdx].sound.isEmpty()){
            const QString snd=P->tracks[trackIdx].sound; int ti=trackIdx;
            struct InstBox : QFrame { int ti; InstBox(int t):ti(t){} void mouseDoubleClickEvent(QMouseEvent*) override { novaOpenInstrument(ti); } };
            InstBox* ib=new InstBox(ti); ib->setFixedWidth(150); ib->setCursor(Qt::PointingHandCursor);
            ib->setStyleSheet("QFrame{background:#2a2320;border:1px solid #7a5a2a;border-radius:4px;}");
            QVBoxLayout* iv=new QVBoxLayout(ib); iv->setContentsMargins(8,6,8,6);
            QLabel* cap=new QLabel("INSTRUMENTO"); cap->setStyleSheet("color:#c8921e;font-size:9px;font-weight:bold;letter-spacing:1px;border:0;");
            QLabel* nm=new QLabel(snd); nm->setWordWrap(true); nm->setStyleSheet("color:#f0e6d6;font-size:12px;font-weight:bold;border:0;");
            QLabel* hint=new QLabel("doble clic: editar sonido"); hint->setStyleSheet("color:#9a8a6a;font-size:9px;border:0;");
            iv->addWidget(cap); iv->addWidget(nm); iv->addStretch(); iv->addWidget(hint);
            h->addWidget(ib);
        }
        if(devs.isEmpty()){ QLabel*e=new QLabel(P&&trackIdx>=0&&trackIdx<P->tracks.size()&&!P->tracks[trackIdx].sound.isEmpty()?"  (efectos: pulsa +)":"...sin dispositivos en esta pista."); e->setStyleSheet("color:#777;"); h->addWidget(e); }
        else { int j=0; for(const Device&d:devs){ PluginBox*pb=new PluginBox(d,j,engTrack); pb->myIndex=j;
                if(trackIdx>=0){ int ti=trackIdx, di=j;
                    pb->onRemove=[this,ti,di]{ if(ti<P->tracks.size()&&di<P->tracks[ti].devices.size()){ P->tracks[ti].devices.remove(di); showTrack(ti);} };
                    pb->onBypass=[this,ti,di]{ if(ti<P->tracks.size()&&di<P->tracks[ti].devices.size()){ P->tracks[ti].devices[di].bypass=!P->tracks[ti].devices[di].bypass; showTrack(ti);} };
                    pb->onMoveLeft=[this,ti,di]{ if(ti<P->tracks.size()&&di>0&&di<P->tracks[ti].devices.size()){
                        P->tracks[ti].devices.move(di,di-1); novaClipEdited(); showTrack(ti); novaStatus("Dispositivo movido a la izquierda"); } };
                    pb->onMoveRight=[this,ti,di]{ if(ti<P->tracks.size()&&di>=0&&di+1<P->tracks[ti].devices.size()){
                        P->tracks[ti].devices.move(di,di+1); novaClipEdited(); showTrack(ti); novaStatus("Dispositivo movido a la derecha"); } };
                    pb->onSavePreset=[this,ti,di]{ if(ti<P->tracks.size()&&di<P->tracks[ti].devices.size()){
                        if(novaSaveDevicePreset(P->tracks[ti].devices[di],this)) novaStatus("Preset guardado"); } };
                    pb->onLoadPreset=[this,ti,di]{ if(ti<P->tracks.size()&&di<P->tracks[ti].devices.size()){
                        if(novaLoadDevicePreset(P->tracks[ti].devices[di],this)){ novaClipEdited(); showTrack(ti); novaStatus("Preset cargado"); } } };
                    pb->onSidechain=[this,ti,di](int src){ if(ti<P->tracks.size()&&di<P->tracks[ti].devices.size()){
                        P->tracks[ti].devices[di].sidechainSrc=src;
                        novaStatus(src<0?"Sidechain: ninguno":QString("Sidechain desde: %1").arg(src<P->tracks.size()?P->tracks[src].name:QString::number(src))); } };
                    pb->onZones=[this,ti,di]{ if(ti<P->tracks.size()&&di<P->tracks[ti].devices.size()){
                        novaEditZones(P->tracks[ti].devices[di], this); } };
                    if(!d.pluginPath.isEmpty() && !d.pluginClap){
                        pb->onOpenUI=[this,ti,di]{ if(ti<P->tracks.size()&&di<P->tracks[ti].devices.size()){
                            Device&dd=P->tracks[ti].devices[di];
                            if(!dd.pluginPath.isEmpty()&&!dd.pluginClap) novaOpenPluginUI(ti,di,dd.name); } };
                    } }
                bool rackOn = (trackIdx>=0 && trackIdx<P->tracks.size() && P->tracks[trackIdx].rackOn);
                if(rackOn && !d.pluginPath.isEmpty()){
                    QWidget* wrap=new QWidget; QVBoxLayout* wv=new QVBoxLayout(wrap); wv->setContentsMargins(0,0,0,0); wv->setSpacing(2);
                    wv->addWidget(pb);
                    QComboBox* cc=new QComboBox; cc->addItems({"Cadena 1","Cadena 2","Cadena 3","Cadena 4"});
                    cc->setCurrentIndex(qBound(0,d.chain,3)); cc->setFixedHeight(18);
                    cc->setStyleSheet("QComboBox{background:#141414;color:#c89;border:1px solid #7a5a2a;border-radius:2px;font-size:8px;}");
                    cc->setToolTip("Cadena paralela del rack para este plugin");
                    int ti=trackIdx, di=j;
                    QObject::connect(cc,QOverload<int>::of(&QComboBox::currentIndexChanged),[this,ti,di](int idx){
                        if(ti<P->tracks.size()&&di<P->tracks[ti].devices.size()){ P->tracks[ti].devices[di].chain=qBound(0,idx,3); novaClipEdited(); } });
                    wv->addWidget(cc);
                    h->addWidget(wrap);
                } else h->addWidget(pb);
                ++j; } }
        ClickAddLabel *plus=new ClickAddLabel; plus->setText("+"); plus->setAlignment(Qt::AlignCenter);
        plus->setFixedSize(40,120); plus->setCursor(Qt::PointingHandCursor);
        plus->setStyleSheet("color:#777;border:1px dashed #444;border-radius:3px;font-size:20px;");
        if(trackIdx>=0){ int ti=trackIdx; plus->onClick=[this,ti,plus]{ if(ti>=P->tracks.size()) return;
            QMenu m;
            QAction*afx=m.addAction("Efecto NovaFX");
            QAction*arc=m.addAction("Rack de instrumentos (con zonas)");
            QAction*a=m.exec(plus->mapToGlobal(QPoint(0,plus->height())));
            if(a==arc){ Device nd; nd.name="Rack de instrumentos"; nd.mode="Rack";
                Param p1{"Volumen","100%",1.0}; nd.params={p1}; nd.zones.push_back(RackZone{});
                P->tracks[ti].devices.push_back(nd); showTrack(ti); novaStatus("Rack de instrumentos añadido · clic derecho → Editar zonas"); }
            else if(a==afx){ Device nd; nd.name="NovaFX"; nd.mode="Espectro"; Param p1{"Cantidad","50%",0.5}, p2{"Tono","0",0.5}; nd.params={p1,p2};
                P->tracks[ti].devices.push_back(nd); showTrack(ti); } }; }
        h->addWidget(plus); h->addStretch();
    }
    void showTrack(int idx){ if(!P||idx<0||idx>=P->tracks.size()) return; curTrack=idx; const Track&t=P->tracks[idx];
        QStringList names; for(const Track&tt:P->tracks) names<<tt.name; novaTrackNamesCache()=names;   // caché para selectores de sidechain
        populate(t.name, t.devices, idx==0?0:-1, idx); }
    void showByName(const QString&n){ if(!P) return; for(int i=0;i<P->tracks.size();++i) if(P->tracks[i].name==n){ showTrack(i); return; } }
    void refresh(){ if(curTrack>=0) showTrack(curTrack); }   // re-dibuja la pista actual (tras cambios de ruteo)
    void showDevices(const QString&title,const QVector<Device>&d){ curTrack=-1; populate(title,d,-1,-1); }
};

// ---------------------------------------------------------------------------
// Onda del editor
// ---------------------------------------------------------------------------
class Waveform : public QWidget {
    QVector<float> pk;            // envolvente de picos (respaldo si no hay PCM)
    QVector<float> pcm;           // AUDIO REAL del clip (intercalado) para analizar y dibujar
    int    pcmCh=1;
    QString clipName;
    double clipBeats=4.0;         // longitud del clip en beats (para la rejilla musical)
    QVector<double> onsets;       // marcadores de onset/warp en tiempo del clip (0..1)
    int    dragM=-1;              // marcador en arrastre
    bool   snap=true;             // imantar onsets a la rejilla
    int    gridDenom=16;          // rejilla: 4=1/4, 8=1/8, 16=1/16, 32=1/32
    double sens=0.5;              // sensibilidad de detección (0..1)
    int    warpMode=4;           // 0=Beats 1=Tones 2=Texture 3=Re-Pitch 4=Complex 5=Complex Pro
    // --- MARCADORES DE WARP estilo Ableton ---
    QVector<float> origPcm; int origCh=1;          // audio ORIGINAL (sin warpear): fuente del estirado
    QVector<QPair<double,double>> wmarks;          // marcadores: (srcU en origPcm 0..1, tgtU en la línea 0..1)
    int    dragW=-1;             // marcador de warp en arrastre
    int    hoverTrans=-1;        // transitorio bajo el ratón (pseudomarcador gris)
    static constexpr int HANDLE_H=16;              // franja superior para los marcadores
    // --- zoom / desplazamiento horizontal ---
    double zoom=1.0;              // 1 = clip entero; >1 = ampliado (horizontal)
    double vzoom=1.0;             // zoom vertical (amplitud de la onda)
    double scroll=0.0;            // inicio de la vista (0..1-1/zoom)
    bool   panning=false; int panX0=0; double panScroll0=0;
    static constexpr int SR=48000;

    double viewSpan() const { return 1.0/zoom; }
    void   clampScroll(){ double sp=viewSpan(); if(scroll>1.0-sp)scroll=1.0-sp; if(scroll<0)scroll=0; }
    int    uToX(double u) const { double v0=scroll,v1=scroll+viewSpan(); return (int)((u-v0)/(v1-v0)*width()); }
    double xToU(int x) const { double v0=scroll,v1=scroll+viewSpan(); return v0 + (double)x/qMax(1,width())*(v1-v0); }
    double gridStepU() const { double b=qMax(0.25,clipBeats); return (4.0/gridDenom)/b; }  // paso de rejilla en 0..1
public:
    void setSensitivity(double s){ sens=qBound(0.0,s,1.0); if(!pcm.isEmpty()||!pk.isEmpty()) detectOnsets(); }
    double clipStart=0;          // beat de inicio del clip en la línea de tiempo (para el cursor)
    double loopA=-1, loopB=-1;   // región de loop local al clip (0..1); -1 = todo el clip
    bool   loopOn=false, loopSel=false;
    int    dragLoopEdge=0;       // 0=ninguno, 1=borde izquierdo (A), 2=borde derecho (B)
    float  wavNorm=1.0f; long wavNormN=-1;   // normalización de la onda del editor (como el arranger)
    static constexpr int LOOP_GRAB=12;   // radio de agarre de las asas de recorte (px)
    void applyLoopToEngine(){    // reenvía la región actual al motor si el loop está activo
        if(g_engine && loopOn && loopA>=0 && loopB>loopA){
            double a=clipStart+loopA*clipBeats, b=clipStart+loopB*clipBeats;
            nova_set_loop(g_engine,a,b,1); } }
    void persistLoopToClip(){    // guarda el tramo en el modelo del clip (sobrevive a cambios y al proyecto)
        if(Clip* c=novaEditClip()){
            if(loopA>=0 && loopB>loopA && (loopA>1e-4 || loopB<1.0-1e-4)){ c->loopA=loopA; c->loopB=loopB; }
            else { c->loopA=c->loopB=-1; } } }
    // --- DETECTAR TEMPO y CUADRAR a N compases (0 = automático) ---
    // Calcula el tempo que tendría el clip si durase 'bars' compases a la signatura
    // del proyecto, y lo warpea para que encaje exactamente en esos compases al
    // tempo del proyecto (usa el motor de warp: warpBpm -> P.bpm).
    void fitTempoToBars(int bars){
        Clip* c=novaEditClip();
        if(!c){ novaStatus("Selecciona un clip"); return; }
        if(c->pcm.isEmpty()){ novaStatus("El clip no tiene audio para detectar el tempo"); return; }
        int ch=c->pcmCh>0?c->pcmCh:1; long frames=c->pcm.size()/ch;
        double durSec=(double)frames/(double)SR;
        if(durSec<0.05){ novaStatus("Clip demasiado corto"); return; }
        int bpb = g_engine? nova_get_ts_num(g_engine):4; if(bpb<1)bpb=4;
        double projBpm = g_engine? nova_get_bpm(g_engine):120.0; if(projBpm<=0)projBpm=120;
        if(bars<=0){                                   // AUTO: deduce los compases por la duración
            double beats=durSec*projBpm/60.0; bars=(int)qRound(beats/(double)bpb); if(bars<1)bars=1;
        }
        double targetBeats=(double)bars*bpb;
        double clipBpm=targetBeats*60.0/durSec;        // tempo natural del clip para esos compases
        c->warp=true; c->warpBpm=clipBpm;              // el motor estira clipBpm -> P.bpm
        c->lenBeat=targetBeats; c->srcLen=0; c->srcBeat=0;
        clipBeats=targetBeats;
        novaClipEdited();
        novaStatus(QString("Tempo detectado: %1 BPM \u00B7 clip cuadrado a %2 compases (%3 pulsos) al tempo del proyecto")
                   .arg(clipBpm,0,'f',1).arg(bars).arg((int)targetBeats));
        update();
    }
    // --- RECORTE REAL: deja el clip solo con el tramo elegido (edición destructiva de la ventana) ---
    void cropToLoop(){
        Clip* c=novaEditClip();
        if(!c){ novaStatus("Selecciona un clip"); return; }
        if(!(loopA>=0 && loopB>loopA) || (loopA<=1e-4 && loopB>=1.0-1e-4)){
            novaStatus("Ajusta las asas de recorte (izquierda/derecha) antes de recortar"); return; }
        double a=qBound(0.0,loopA,1.0), b=qBound(0.0,loopB,1.0);
        if(!c->pcm.isEmpty()){
            int ch=c->pcmCh>0?c->pcmCh:1; long frames=c->pcm.size()/ch;
            long f0=(long)(a*frames), f1=(long)(b*frames); if(f1<=f0){ novaStatus("Tramo demasiado corto"); return; }
            QVector<float> out; out.reserve((f1-f0)*ch);
            for(long i=f0;i<f1;i++) for(int k=0;k<ch;k++) out.push_back(c->pcm[i*ch+k]);
            c->pcm=out;
            // recalcula los picos del recorte
            long nf=out.size()/ch; int NB=qBound(32,(int)(nf/256),2000); QVector<float> pk2(NB,0.f);
            for(long i=0;i<nf;i++){ float v=std::fabs(out[i*ch]); int bi=(int)qMin((qint64)NB-1,(qint64)i*NB/qMax((long)1,nf)); if(v>pk2[bi])pk2[bi]=v; }
            float mx=1e-4f; for(float v:pk2)mx=qMax(mx,v); for(float&v:pk2)v/=mx; c->peaks=pk2;
        } else if(!c->peaks.isEmpty()){
            int n=c->peaks.size(); int i0=(int)(a*n), i1=(int)(b*n); if(i1<=i0){ novaStatus("Tramo demasiado corto"); return; }
            c->peaks=c->peaks.mid(i0,i1-i0);
        }
        double newLen=qMax(0.25,(b-a)*c->lenBeat);
        c->lenBeat=newLen; c->srcLen=0; c->onsets.clear(); c->warpMarks.clear();
        c->loopA=c->loopB=-1; c->loopOn=false;              // el recorte ya es el contenido: loop limpio
        setClip(c->peaks, clipName);                        // recarga el clip recortado
        novaClipEdited();
        novaStatus(QString("Clip recortado al tramo \u00B7 nueva longitud %1 pulsos").arg(newLen,0,'f',2));
    }
    void toggleLoop(){
        if(!g_engine){ novaStatus("No hay motor de audio"); return; }
        loopOn=!loopOn;
        if(loopOn){ double a,b;
            if(loopA>=0 && loopB>loopA){ a=clipStart+loopA*clipBeats; b=clipStart+loopB*clipBeats; }
            else { a=clipStart; b=clipStart+qMax(0.25,clipBeats); }
            nova_set_loop(g_engine,a,b,1); nova_set_pos_beat(g_engine,a);
            applyEditorLoopToClip();     // deja el clip en modo bucle (Ableton): repite el tramo al estirar
            novaStatus(QString("Loop del clip ON \u00B7 arrastra el borde derecho del clip para repetir el tramo (como Ableton)")); }
        else { nova_set_loop(g_engine,0,0,0);
            if(Clip* c=novaEditClip()){ c->loopOn=false; c->fitStretch=true; c->srcLen=0; c->srcBeat=0; }   // sin loop: estirar al arrastrar
            novaClipEdited();
            novaStatus("Loop del clip OFF \u00B7 al arrastrar el borde, el clip se estira"); }
        update();
    }
    // Configura el clip editado como BUCLE estilo Ableton: el tramo [loopA,loopB] es la
    // unidad que se repetirá al alargar el clip; el clip se ajusta a una unidad.
    // rebuild=true (por defecto): reconstruye el motor (al soltar). rebuild=false: solo actualiza
    // los campos visuales del clip y repinta el arreglo/lanzador, para un recorte EN VIVO mientras
    // se arrastran las asas del loop (sin reconstruir el motor en cada píxel).
    void applyEditorLoopToClip(bool rebuild=true){
        Clip* c=novaEditClip(); if(!c) return;
        double a = (loopA>=0)?loopA:0.0, b=(loopB>loopA)?loopB:1.0;
        if(b-a < 1e-4){ a=0.0; b=1.0; }
        double projBpm = g_engine? nova_get_bpm(g_engine):120.0; if(projBpm<=0)projBpm=120;
        double fullBeats;                           // beats naturales del audio COMPLETO (no de la vista)
        if(!c->pcm.isEmpty()){ int ch=c->pcmCh>0?c->pcmCh:1; long fr=c->pcm.size()/ch;
            fullBeats = (double)fr/(double)SR * projBpm/60.0; }
        else fullBeats = qMax(0.25,clipBeats);
        double unitBeats = (b-a)*fullBeats; if(unitBeats<0.03) unitBeats=0.03;
        c->loopOn=true; c->fitStretch=false;
        c->loopA=a; c->loopB=b; c->loopUnitBeats=unitBeats;
        // NO tocamos srcLen/srcBeat ni clipBeats: loopA/loopB siguen siendo 0..1 del audio
        // completo y el editor mantiene la vista completa para poder reeditar el tramo.
        c->lenBeat=unitBeats;                       // el clip (arreglo/lanzador) se ajusta al tramo
        if(rebuild) novaClipEdited();               // al soltar: reconstruye el motor con el bucle
        else novaViewsRepaint();                    // en vivo: repinta el clip recortándose a la vez
    }
    // Reclama los botones de la barra del editor (Loop / Recortar / Loop todo / Fit) para el
    // editor de AUDIO. Se llama al construir, al cargar un clip y al mostrarse, de modo que el
    // editor que esté activo (audio o MIDI) sea el dueño de esos botones.
    void registerEditorFns(){
        novaEditorWaveFn()=[this](QVector<float> p, QString nm){ setClip(p,nm); };
        novaEditorLoopFn()=[this]{ toggleLoop(); };   // toggleLoop ya configura el clip (applyEditorLoopToClip)
        novaEditorCropFn()=[this]{ cropToLoop(); };
        novaEditorLoopAllFn()=[this]{ loopA=0.0; loopB=1.0; persistLoopToClip(); applyLoopToEngine(); update();
            novaStatus("Tramo = todo el clip \u00B7 arrastra las asas para recortar izquierda/derecha"); };
        novaEditorFitFn()=[this](int bars){ fitTempoToBars(bars); };
    }
    void showEvent(QShowEvent*e) override { QWidget::showEvent(e); registerEditorFns(); }
    Waveform(QWidget *p=nullptr) : QWidget(p) {
        setMinimumHeight(220); setMouseTracking(true); setCursor(Qt::PointingHandCursor); setFocusPolicy(Qt::WheelFocus);
        registerEditorFns();
        // la línea de tiempo pasa por el editor: repinta durante la reproducción
        QTimer* t=new QTimer(this); QObject::connect(t,&QTimer::timeout,[this]{ if(g_engine && nova_is_playing(g_engine)) update(); });
        t->start(33);
    }
    void setClip(const QVector<float>& p, const QString& nm){
        registerEditorFns();   // al abrir un clip de audio, el editor de audio reclama los botones de la barra
        pk=p; clipName=nm; onsets.clear(); zoom=1.0; scroll=0.0; vzoom=1.0;
        origPcm.clear(); wmarks.clear(); dragW=-1; hoverTrans=-1;   // nuevo clip: warp limpio
        loopA=loopB=-1; loopSel=false;                             // y loop limpio
        pcm.clear(); pcmCh=1; clipBeats=4.0; clipStart=0;
        if(Clip* c=novaEditClip()){ pcm=c->pcm; pcmCh=c->pcmCh>0?c->pcmCh:1; clipBeats=qMax(0.25,c->lenBeat); clipStart=c->startBeat;
            if(!c->onsets.isEmpty()) onsets=c->onsets;   // restaura los transitorios guardados en el proyecto
            loopOn=c->loopOn;
            if(c->loopA>=0 && c->loopB>c->loopA){ loopA=c->loopA; loopB=c->loopB; }  // restaura el tramo guardado
            else { loopA=0.0; loopB=1.0; }               // por defecto: todo el clip (asas visibles en los extremos)
            // clip en BUCLE: el editor muestra el audio COMPLETO (la unidad es sólo una parte)
            if(c->loopOn && c->loopUnitBeats>0.001 && c->loopB>c->loopA)
                clipBeats = qMax(0.25, c->loopUnitBeats/(c->loopB-c->loopA));
        }
        update();
    }
    void syncOnsetsToClip(){ if(Clip* c=novaEditClip()) c->onsets=onsets; }   // persiste los transitorios en el clip
    void setSnap(bool s){ snap=s; }
    void setWarpMode(int m){ warpMode=qBound(0,m,5); }
    // --- WARP real: estira el audio para que cada transitorio caiga en la rejilla ---
    // (modelo Ableton: cada marcador ancla un punto del audio a un sitio del compás).
    void warpToGrid(){
        Clip* c=novaEditClip();
        if(!c || c->pcm.isEmpty()){ novaStatus("Selecciona un clip con audio para warpear"); return; }
        if(onsets.isEmpty()) detectOnsets();
        if(onsets.isEmpty()){ novaStatus("No hay transitorios: pulsa 'Detectar ataques' primero"); return; }
        int ch=c->pcmCh>0?c->pcmCh:1; long frames=c->pcm.size()/ch;
        double gBeat=4.0/gridDenom;                    // paso de rejilla en beats
        double cb=qMax(0.25,c->lenBeat);
        // puntos de warp: (muestra origen, muestra destino) con 0 y fin fijos
        QVector<QPair<long,long>> wp; wp.push_back(qMakePair((long)0,(long)0));
        for(double u:onsets){ long src=(long)(u*frames);
            double beat=u*cb; double tb=qRound(beat/gBeat)*gBeat; if(tb<0)tb=0; if(tb>cb)tb=cb;
            long tgt=(long)(tb/cb*frames);
            if(src>wp.last().first+128 && tgt>wp.last().second+128) wp.push_back(qMakePair(src,tgt)); }
        wp.push_back(qMakePair(frames,frames));
        // estira cada segmento y concatena
        QVector<float> out; out.reserve(frames*ch);
        for(int i=0;i+1<wp.size();i++){ long s0=wp[i].first,s1=wp[i+1].first,t0=wp[i].second,t1=wp[i+1].second;
            long sn=s1-s0; if(sn<=0) continue; double ratio=(double)(t1-t0)/(double)sn;
            if(ratio<0.1)ratio=0.1; if(ratio>10)ratio=10;
            int of=0; float* seg=nova_warp_stretch_mode(c->pcm.constData()+s0*ch,(int)sn,ch,SR,ratio,1.0,warpMode,&of);
            if(seg && of>0){ int base=out.size(); out.resize(base+of*ch); for(long k=0;k<(long)of*ch;k++) out[base+k]=seg[k]; }
            if(seg) free(seg); }
        if(out.isEmpty()){ novaStatus("No se pudo warpear"); return; }
        c->pcm=out; c->pcmCh=ch; c->warp=true;
        // recalcula los picos del clip (para el arreglo) desde el audio warpeado
        { long nf=out.size()/ch; int NB=qBound(32,(int)(nf/256),2000); QVector<float> pk2(NB,0.f);
          for(long i=0;i<nf;i++){ float v=std::fabs(out[i*ch]); int b=(int)qMin((qint64)NB-1,(qint64)i*NB/qMax((long)1,nf)); if(v>pk2[b])pk2[b]=v; }
          float mx=1e-4f; for(float v:pk2)mx=qMax(mx,v); for(float&v:pk2)v/=mx; c->peaks=pk2; }
        // recarga la onda nueva y marca el clip para reconstruir el motor
        setClip(c->peaks, clipName);                   // recarga PCM nuevo
        detectOnsets();
        novaClipEdited();
        novaStatus(QString("Audio warpeado a la rejilla (%1 transitorios anclados)").arg(wp.size()-2));
    }
    int  onsetCount() const { return onsets.size(); }          // (inspección / pruebas)
    double onsetAt(int i) const { return (i>=0&&i<onsets.size())?onsets[i]:-1.0; }

    // ===== MARCADORES DE WARP (modelo Ableton: pinzas muestra<->compás) =====
    void ensureOrig(){ if(origPcm.isEmpty() && !pcm.isEmpty()){ origPcm=pcm; origCh=pcmCh>0?pcmCh:1; } }
    void sortMarks(){ std::sort(wmarks.begin(),wmarks.end(),
        [](const QPair<double,double>&a,const QPair<double,double>&b){ return a.second<b.second; }); }
    // invierte el warp actual: para una posición de línea u da su posición en el audio original
    double srcFromTimeline(double u) const {
        if(wmarks.isEmpty()) return u;
        QVector<QPair<double,double>> m; m.push_back(qMakePair(0.0,0.0));
        for(const auto&w:wmarks) m.push_back(w); m.push_back(qMakePair(1.0,1.0));
        for(int i=0;i+1<m.size();++i){ double t0=m[i].second,t1=m[i+1].second;
            if(u>=t0 && u<=t1 && t1>t0){ double f=(u-t0)/(t1-t0); return m[i].first+f*(m[i+1].first-m[i].first); } }
        return u;
    }
    int nearestMark(int x,int tol=7) const {
        for(int i=0;i<wmarks.size();++i){ int mx=uToX(wmarks[i].second); if(qAbs(mx-x)<=tol) return i; } return -1;
    }
    // reconstruye el audio warpeado desde el ORIGINAL + los marcadores (estira cada segmento)
    void rebuildWarp(){
        Clip* c=novaEditClip(); if(!c) return; ensureOrig();
        int ch=origCh>0?origCh:1; long frames=origPcm.size()/ch; if(frames<64) return;
        sortMarks();
        QVector<QPair<long,long>> wp; wp.push_back(qMakePair((long)0,(long)0));
        for(const auto&w:wmarks){ long s=(long)(qBound(0.0,w.first,1.0)*frames), t=(long)(qBound(0.0,w.second,1.0)*frames);
            if(s>wp.last().first+64 && t>wp.last().second+64) wp.push_back(qMakePair(s,t)); }
        wp.push_back(qMakePair(frames,frames));
        QVector<float> out; out.reserve(origPcm.size());
        for(int i=0;i+1<wp.size();++i){ long s0=wp[i].first,s1=wp[i+1].first,t0=wp[i].second,t1=wp[i+1].second;
            long sn=s1-s0; if(sn<=0)continue; double ratio=(double)(t1-t0)/(double)sn; if(ratio<0.1)ratio=0.1; if(ratio>10)ratio=10;
            // modo 6 = motor rápido de Rubber Band: edición ágil (no el Finer, que iba lento)
            int of=0; float* seg=nova_warp_stretch_mode(origPcm.constData()+s0*ch,(int)sn,ch,SR,ratio,1.0,6,&of);
            if(seg&&of>0){ int base=out.size(); out.resize(base+of*ch); for(long k=0;k<(long)of*ch;k++) out[base+k]=seg[k]; } if(seg)free(seg); }
        if(out.isEmpty()) return;
        c->pcm=out; c->pcmCh=ch; c->warp=true; pcm=out; pcmCh=ch;
        // que el motor reproduzca el PCM warpeado ENTERO (no una ventana vieja) y sin re-warpear
        c->srcBeat=0; c->srcLen=qMax(0.25,clipBeats); c->warpBpm=0;
        long nf=out.size()/ch; int NB=qBound(32,(int)(nf/256),2000); QVector<float> pk2(NB,0.f);
        for(long i=0;i<nf;i++){ float v=std::fabs(out[i*ch]); int b=(int)qMin((qint64)NB-1,(qint64)i*NB/qMax((long)1,nf)); if(v>pk2[b])pk2[b]=v; }
        float mx=1e-4f; for(float v:pk2)mx=qMax(mx,v); for(float&v:pk2)v/=mx; c->peaks=pk2; pk=pk2;
        novaClipEdited(); update();
    }
    // doble clic en la franja superior -> crea un marcador que fija la muestra de ahí a ese punto del compás
    void addWarpMarkerAtTimeline(double u){ ensureOrig(); double src=srcFromTimeline(qBound(0.0,u,1.0));
        wmarks.push_back(qMakePair(src, qBound(0.0,u,1.0))); sortMarks();
        novaStatus("Marcador de warp creado \u00B7 arr\u00E1stralo a la rejilla (doble clic = borrar)"); update(); }
    // imanta TODOS los marcadores a la rejilla (si no hay, los crea en los transitorios) y estira
    void warpMarkersToGrid(){
        ensureOrig(); if(origPcm.isEmpty()){ novaStatus("Selecciona un clip con audio"); return; }
        if(wmarks.isEmpty()){
            // crea un marcador por transitorio del audio original
            QVector<float> savePcm=pcm; int saveCh=pcmCh; pcm=origPcm; pcmCh=origCh; detectOnsets(); pcm=savePcm; pcmCh=saveCh;
            for(double u:onsets) wmarks.push_back(qMakePair(u,u));
            sortMarks();
        }
        double gBeat=4.0/gridDenom, cb=qMax(0.25,clipBeats);
        for(auto&w:wmarks){ double beat=w.second*cb; double tb=qRound(beat/gBeat)*gBeat; if(tb<0)tb=0; if(tb>cb)tb=cb; w.second=tb/cb; }
        // evita destinos duplicados/invertidos
        sortMarks(); for(int i=1;i<wmarks.size();++i) if(wmarks[i].second<=wmarks[i-1].second) wmarks[i].second=qMin(1.0,wmarks[i-1].second+1e-3);
        rebuildWarp();
        novaStatus(QString("Warp a la rejilla con %1 marcadores (Rubber Band %2)").arg(wmarks.size())
            .arg(warpMode>=5?"Complex Pro":warpMode==4?"Complex":warpMode==2?"Texture":warpMode==1?"Tones":"Beats"));
    }
    void clearWarp(){ if(!origPcm.isEmpty()){ if(Clip*c=novaEditClip()){ c->pcm=origPcm; c->pcmCh=origCh; pcm=origPcm; pcmCh=origCh;
        long nf=origPcm.size()/origCh; int NB=qBound(32,(int)(nf/256),2000); QVector<float> p2(NB,0.f);
        for(long i=0;i<nf;i++){ float v=std::fabs(origPcm[i*origCh]); int b=(int)qMin((qint64)NB-1,(qint64)i*NB/qMax((long)1,nf)); if(v>p2[b])p2[b]=v; }
        float mx=1e-4f; for(float v:p2)mx=qMax(mx,v); for(float&v:p2)v/=mx; c->peaks=p2; pk=p2; novaClipEdited(); } }
        wmarks.clear(); update(); novaStatus("Warp deshecho (audio original)"); }
    void setGrid(int denom){ gridDenom=qBound(1,denom,64); update(); }
    double snapPos(double u) const {
        if(!snap) return qBound(0.0,u,1.0);
        double step=gridStepU(); if(step<=0) return qBound(0.0,u,1.0);
        return qBound(0.0, qRound(u/step)*step, 1.0);
    }
    // --- Detección de transitorios REALES por energía (esquema de Bello et al.):
    //     energía RMS por trama -> función de detección (subida de energía) -> picos adaptativos. ---
    void detectOnsets(){
        onsets.clear();
        int ch=pcmCh>0?pcmCh:1; long frames = pcm.isEmpty()?0:pcm.size()/ch;
        if(frames < 256){
            // RESPALDO: sin PCM real, detecta sobre la envolvente de picos
            int n=pk.size();
            if(n>=8){ float mx=0; for(float v:pk) mx=qMax(mx,v);
                if(mx>0){ float thr=(0.30f-0.26f*(float)sens)*mx, rise=(0.16f-0.13f*(float)sens)*mx;
                    for(int i=2;i<n-1;i++){ float d=pk[i]-pk[i-2];
                        if(pk[i]>thr && d>rise && pk[i]>=pk[i-1] && pk[i]>=pk[i+1]){ double p=(double)i/n;
                            if(onsets.isEmpty()||p-onsets.last()>0.01) onsets.push_back(p); } }
                    novaStatus(QString("Detectados %1 ataques (sobre la envolvente; para precisión real usa un clip con audio)").arg(onsets.size())); update(); return; } }
            novaStatus("No hay audio que analizar (selecciona un clip de audio)"); update(); return; }
        int win=SR/100, hop=win/2; if(win<64){win=64;hop=32;}         // 10 ms / 5 ms
        int m=(int)((frames-win)/hop)+1; if(m<4){ update(); return; }
        QVector<double> en(m);
        for(int i=0;i<m;i++){ long p=(long)i*hop; double e=0; for(int j=0;j<win;j++){ float s=pcm[(p+j)*ch]; e+=(double)s*s; } en[i]=sqrt(e/win); }
        QVector<double> odf(m,0.0);                                   // función de detección = subida de energía
        for(int i=1;i<m;i++){ double d=en[i]-en[i-1]; odf[i]= d>0?d:0.0; }
        double mx=1e-12; for(double v:odf) mx=qMax(mx,v); if(mx<=1e-9){ novaStatus("Señal demasiado plana para detectar transitorios"); update(); return; }
        for(double&v:odf) v/=mx;
        int Wn=qBound(3,(int)(0.05*SR/hop),24);                       // ventana ~50 ms (look-back/ahead)
        double mult=1.3 + 2.6*(1.0-sens), delta=0.02 + 0.12*(1.0-sens);
        int minGap=qMax(1,(int)(0.04*SR/hop));                        // 40 ms mínimo entre onsets
        int last=-minGap;
        for(int i=1;i<m-1;i++){
            if(odf[i]<odf[i-1] || odf[i]<odf[i+1]) continue;          // máximo local
            int a=qMax(0,i-Wn), b=qMin(m-1,i+Wn); double mean=0; for(int j=a;j<=b;j++) mean+=odf[j]; mean/=(b-a+1);
            if(odf[i] >= mean*mult+delta && i-last>=minGap){
                long fr=(long)i*hop+win/2; onsets.push_back((double)fr/frames); last=i;
            }
        }
        novaStatus(QString("Detectados %1 transitorios reales (energía) \u00B7 arrastra para ajustar \u00B7 clic a\u00F1ade, der. quita").arg(onsets.size()));
        syncOnsetsToClip();
        update();
    }
    int nearestOnset(int x, int tol=6) const {
        for(int i=0;i<onsets.size();++i){ int ox=uToX(onsets[i]); if(qAbs(ox-x)<=tol) return i; }
        return -1;
    }
    void wheelEvent(QWheelEvent*e) override {
        if(pcm.isEmpty()&&pk.isEmpty()) return;
        int cx=(int)e->position().x();
        if(e->modifiers()&Qt::ShiftModifier){                        // Shift+rueda = desplazar
            scroll += (e->angleDelta().y()>0?-0.08:0.08)*viewSpan(); clampScroll(); update(); return;
        }
        double uc=xToU(cx);                                          // tiempo bajo el cursor (zoom horizontal hacia el cursor)
        double f=(e->angleDelta().y()>0)?1.3:1.0/1.3;
        zoom=qBound(1.0, zoom*f, 4000.0);
        double sp=viewSpan(); scroll = uc - ((double)cx/qMax(1,width()))*sp; clampScroll();
        novaStatus(QString("Zoom \u00D7%1 \u00B7 rueda: zoom \u00B7 Shift+rueda o arrastre medio: desplazar").arg(zoom,0,'f',1));
        update();
    }
    void mousePressEvent(QMouseEvent*e) override {
        if(pcm.isEmpty()&&pk.isEmpty()) return;
        if(e->button()==Qt::MiddleButton){ panning=true; panX0=e->x(); panScroll0=scroll; setCursor(Qt::ClosedHandCursor); return; }
        // Arrastrar un ASA de recorte (izq=A, der=B) = recortar/estirar el tramo. Directo, sin Shift.
        if(e->button()==Qt::LeftButton && e->y()>=HANDLE_H && loopA>=0 && loopB>loopA
           && !(e->modifiers()&Qt::ShiftModifier)){
            int xa=uToX(loopA), xb=uToX(loopB);
            // si las dos asas quedan juntas, prioriza la más cercana
            int da=qAbs(e->x()-xa), db=qAbs(e->x()-xb);
            if(da<=LOOP_GRAB || db<=LOOP_GRAB){
                dragLoopEdge=(da<=db)?1:2; setCursor(Qt::SizeHorCursor); return; }
        }
        // Shift+arrastre sobre la onda = seleccionar el tramo de loop
        if((e->modifiers()&Qt::ShiftModifier) && e->button()==Qt::LeftButton && e->y()>=HANDLE_H){
            loopSel=true; loopA=loopB=qBound(0.0,xToU(e->x()),1.0); update(); return; }
        // --- FRANJA SUPERIOR = marcadores de WARP (estilo Ableton) ---
        if(e->y() < HANDLE_H){
            if(e->button()==Qt::RightButton){ int wi=nearestMark(e->x(),7); if(wi>=0){ wmarks.remove(wi); rebuildWarp(); } return; }
            int wi=nearestMark(e->x(),7);
            if(wi>=0){ dragW=wi; setCursor(Qt::SizeHorCursor); return; }   // agarrar marcador
            addWarpMarkerAtTimeline(xToU(e->x())); dragW=nearestMark(e->x(),12); setCursor(Qt::SizeHorCursor); return;
        }
        // --- resto = onsets (detección/ajuste de transitorios) ---
        if(e->button()==Qt::RightButton){ int i=nearestOnset(e->x(),7); if(i>=0){ onsets.remove(i); syncOnsetsToClip(); update(); } return; }
        int i=nearestOnset(e->x(),7);
        if(i>=0){ dragM=i; return; }
        double u=snapPos(xToU(e->x()));
        onsets.push_back(u); std::sort(onsets.begin(),onsets.end()); dragM=onsets.indexOf(u);
        syncOnsetsToClip(); novaStatus("Onset a\u00F1adido"); update();
    }
    void mouseMoveEvent(QMouseEvent*e) override {
        if(dragLoopEdge){                                           // estirar el borde del loop
            double u=qBound(0.0,xToU(e->x()),1.0);
            if(dragLoopEdge==1) loopA=qMin(u, loopB-0.002);
            else                loopB=qMax(u, loopA+0.002);
            applyLoopToEngine();
            if(loopOn) applyEditorLoopToClip(false);   // recorte EN VIVO: el clip de la pista se recorta a la vez
            update(); return; }
        if(loopSel){ loopB=qBound(0.0,xToU(e->x()),1.0); update(); return; }
        if(panning){ double dU=(double)(panX0-e->x())/qMax(1,width())*viewSpan(); scroll=panScroll0+dU; clampScroll(); update(); return; }
        if(dragW>=0 && dragW<wmarks.size()){                         // arrastrar marcador de warp
            double u=snapPos(xToU(e->x()));
            double lo=(dragW>0? wmarks[dragW-1].second:0.0)+1e-3, hi=(dragW<wmarks.size()-1? wmarks[dragW+1].second:1.0)-1e-3;
            wmarks[dragW].second=qBound(lo,qMin(u,1.0),hi); update(); return;
        }
        if(dragM>=0 && dragM<onsets.size()){ onsets[dragM]=snapPos(xToU(e->x())); update(); return; }
        // cursor de redimensión al pasar por un asa de recorte
        if(loopA>=0 && loopB>loopA && e->y()>=HANDLE_H){
            int xa=uToX(loopA), xb=uToX(loopB);
            if(qAbs(e->x()-xa)<=LOOP_GRAB || qAbs(e->x()-xb)<=LOOP_GRAB){ setCursor(Qt::SizeHorCursor); }
            else setCursor(Qt::PointingHandCursor);
        }
        // pseudomarcador: resalta el transitorio bajo el ratón en la franja superior
        int nh = (e->y()<HANDLE_H)? nearestOnset(e->x(),6) : -1;
        if(nh!=hoverTrans){ hoverTrans=nh; update(); }
    }
    void mouseReleaseEvent(QMouseEvent*) override {
        if(dragLoopEdge){ dragLoopEdge=0; setCursor(Qt::PointingHandCursor);
            applyLoopToEngine();
            if(loopOn) applyEditorLoopToClip();   // con loop activo, re-ajusta el clip al nuevo tramo
            else persistLoopToClip();
            novaStatus(QString("Tramo: %1 a %2 pulsos \u00B7 arrastra las asas \u00B7 bot\u00F3n \u201cRecortar\u201d deja solo este tramo")
                       .arg(clipStart+loopA*clipBeats,0,'f',2).arg(clipStart+loopB*clipBeats,0,'f',2));
            update(); return; }
        if(loopSel){ loopSel=false; if(loopB<loopA){ double t=loopA; loopA=loopB; loopB=t; }
            if(loopB-loopA<0.002){ loopA=0.0; loopB=1.0; }      // selección mínima: vuelve a todo el clip
            persistLoopToClip();
            if(loopOn && loopA>=0){ double a=clipStart+loopA*clipBeats, b=clipStart+loopB*clipBeats;
                if(g_engine){ nova_set_loop(g_engine,a,b,1); nova_set_pos_beat(g_engine,a); } }
            update(); return; }
        if(dragW>=0){ rebuildWarp(); dragW=-1; setCursor(Qt::PointingHandCursor);
            novaStatus(QString("Marcadores de warp: %1 \u00B7 arrastra en la franja superior \u00B7 doble clic = borrar").arg(wmarks.size())); }
        if(dragM>=0){ syncOnsetsToClip(); }   // persiste el transitorio recién arrastrado
        dragM=-1; if(panning){ panning=false; setCursor(Qt::PointingHandCursor); }
    }
    void mouseDoubleClickEvent(QMouseEvent*e) override {
        if(e->y()<HANDLE_H){                                         // doble clic en la franja = crear/borrar marcador
            int wi=nearestMark(e->x(),7);
            if(wi>=0){ wmarks.remove(wi); rebuildWarp(); } else addWarpMarkerAtTimeline(xToU(e->x()));
            return;
        }
        zoom=1.0; scroll=0.0; vzoom=1.0; update();                   // doble clic en la onda = ver todo
    }
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.fillRect(rect(), T_BG());
        int W=width(), H=height(), mid=H/2;
        bool hasAudio = !pcm.isEmpty() || !pk.isEmpty();
        if(!hasAudio){
            g.setPen(QColor(0x66,0x66,0x66)); g.drawText(rect(),Qt::AlignCenter,
                "Selecciona un clip de audio para ver y editar su onda");
            return;
        }
        // --- rejilla musical: subdivisiones finas + COMPASES numerados con sus TIEMPOS ---
        int bpb = g_engine? nova_get_ts_num(g_engine):4; if(bpb<1)bpb=4;   // pulsos por compás
        double vg0=scroll, vg1=scroll+viewSpan();
        const int RULER=18;                                                // franja superior de regla
        // 1) subdivisiones finas (rejilla de warp), sin pisar los beats
        double stepU=gridStepU();
        if(stepU>0){
            long i0=(long)floor(vg0/stepU), i1=(long)ceil(vg1/stepU);
            if(i1-i0 < 4000){
                for(long k=i0;k<=i1;k++){ double u=k*stepU; if(u<0||u>1) continue;
                    double beat=u*clipBeats; if(qAbs(beat-qRound(beat))<1e-6) continue;  // los enteros se dibujan abajo
                    int x=uToX(u); g.setPen(QColor(0x22,0x22,0x27)); g.drawLine(x,RULER,x,H); }
            }
        }
        // 2) LÍNEAS de beats enteros y compases (alineadas a la canción; números más abajo)
        if(clipBeats>0){
            long b0=(long)ceil(clipStart+vg0*clipBeats-1e-6);
            long b1=(long)floor(clipStart+vg1*clipBeats+1e-6);
            if(b1-b0 < 3000){
                for(long sb=b0; sb<=b1; sb++){
                    double u=((double)sb-clipStart)/clipBeats; if(u<-1e-6||u>1+1e-6) continue;
                    int x=uToX(u);
                    int bar=(int)floor((double)sb/bpb); int beatInBar=sb-bar*bpb;
                    if(beatInBar==0) g.setPen(QPen(QColor(0x55,0x58,0x66),1));   // línea de compás (clara)
                    else             g.setPen(QColor(0x30,0x32,0x3a));           // línea de tiempo (tenue)
                    g.drawLine(x,RULER,x,H);
                }
            }
        }
        // --- onda: min/max por píxel desde el PCM real (respeta zoom/scroll) ---
        double v0=scroll, v1=scroll+viewSpan(); int amp=H/2-16;
        if(!pcm.isEmpty()){
            int ch=pcmCh>0?pcmCh:1; long frames=pcm.size()/ch;
            // normaliza la onda al pico del clip (como el arranger): así se VE aunque el
            // audio esté flojo (una grabación floja ya no sale como una línea plana invisible)
            if(wavNormN != (long)pcm.size()){
                float pk0=1e-4f; long stepN=qMax((long)1,frames/20000);
                for(long f=0;f<frames;f+=stepN){ float a=std::fabs(pcm[f*ch]); if(a>pk0)pk0=a; }
                wavNorm = 0.92f/pk0; wavNormN=(long)pcm.size();
            }
            g.setPen(QColor(0x4a,0xa8,0x9a));
            for(int x=0;x<W;x++){
                double ua=v0+(double)x/W*(v1-v0), ub=v0+(double)(x+1)/W*(v1-v0);
                long fa=(long)(ua*frames), fb=(long)(ub*frames); if(fb<=fa)fb=fa+1; if(fa<0)fa=0; if(fb>frames)fb=frames;
                long step=qMax((long)1,(fb-fa)/48); float mn=0,mx=0; bool any=false;
                for(long f=fa;f<fb;f+=step){ float s=pcm[f*ch]*wavNorm; if(!any){mn=mx=s;any=true;} else { if(s<mn)mn=s; if(s>mx)mx=s; } }
                if(mx>1)mx=1; if(mn<-1)mn=-1;
                if(any) g.drawLine(x, mid-(int)(amp*mx), x, mid-(int)(amp*mn));
            }
        } else {
            g.setPen(QColor(0x4a,0xa8,0x9a));
            for(int x=0;x<W;x++){ double u=v0+(double)x/W*(v1-v0); int idx=qBound(0,(int)(u*pk.size()),pk.size()-1);
                int a=(int)(amp*pk[idx]); g.drawLine(x,mid-a,x,mid+a); }
        }
        // --- franja superior de warp ---
        g.fillRect(0,0,W,HANDLE_H, QColor(0x1b,0x1b,0x20));
        g.setPen(QColor(0x2a,0x2a,0x30)); g.drawLine(0,HANDLE_H,W,HANDLE_H);
        // --- marcadores de onset/transitorios (ticks finos) ---
        for(int i=0;i<onsets.size();++i){ double u=onsets[i]; if(u<v0||u>v1) continue; int x=uToX(u); bool hot=(i==dragM);
            g.setPen(QPen(QColor(0xe8,0xb2,0x00), hot?2:1)); g.drawLine(x,HANDLE_H,x,H);
            // pseudomarcador gris al pasar el ratón sobre un transitorio (como en Live)
            if(i==hoverTrans){ g.setPen(QPen(QColor(0x9a,0x9a,0x9a),1)); g.drawLine(x,2,x,HANDLE_H);
                g.setBrush(QColor(0x9a,0x9a,0x9a)); QPolygon tr; tr<<QPoint(x-4,2)<<QPoint(x+4,2)<<QPoint(x,9); g.drawPolygon(tr); } }
        // --- MARCADORES DE WARP (triángulo amarillo en la franja + línea) ---
        for(int i=0;i<wmarks.size();++i){ double u=wmarks[i].second; if(u<v0||u>v1) continue; int x=uToX(u); bool hot=(i==dragW);
            QColor cm = hot? QColor(0xff,0xd0,0x3a) : QColor(0xe8,0xb2,0x00);
            g.setPen(QPen(cm, hot?2:1)); g.drawLine(x,0,x,H);
            g.setBrush(cm); g.setPen(Qt::NoPen); QPolygon tr; tr<<QPoint(x-5,0)<<QPoint(x+5,0)<<QPoint(x,HANDLE_H-2); g.drawPolygon(tr); }
        // --- NÚMEROS de compás y de tiempo en la regla (sobre la franja superior) ---
        if(clipBeats>0){
            int bpb2 = g_engine? nova_get_ts_num(g_engine):4; if(bpb2<1)bpb2=4;
            long b0=(long)ceil(clipStart+v0*clipBeats-1e-6), b1=(long)floor(clipStart+v1*clipBeats+1e-6);
            if(b1-b0 < 1500){
                for(long sb=b0; sb<=b1; sb++){
                    double u=((double)sb-clipStart)/clipBeats; if(u<-1e-6||u>1+1e-6) continue; int x=uToX(u);
                    int bar=(int)floor((double)sb/bpb2); int beatInBar=sb-bar*bpb2;
                    if(beatInBar==0){
                        g.setPen(QPen(QColor(0x5a,0x5e,0x6c),1)); g.drawLine(x,0,x,HANDLE_H);       // tramo superior del compás
                        g.setFont(QFont("",9,QFont::Bold));
                        g.setPen(QColor(0x10,0x10,0x14)); g.drawText(x+4,13,QString::number(bar+1)); // sombra
                        g.setPen(QColor(0xe6,0xe6,0xee)); g.drawText(x+3,12,QString::number(bar+1)); // número de compás
                    } else {
                        g.setFont(QFont("",7));
                        g.setPen(QColor(0x7e,0x80,0x8c)); g.drawText(x+2,11,QString::number(beatInBar+1)); // tiempo (1..n)
                    }
                }
            }
        }
        // --- REGIÓN DE RECORTE / LOOP del editor (asas visibles izquierda y derecha) ---
        if(loopA>=0 && loopB>loopA){ int xa=uToX(loopA), xb=uToX(loopB);
            QColor lc = loopOn? QColor(0x3a,0xc8,0x84) : QColor(0x4a,0x9e,0xff);
            // oscurece lo que queda FUERA del tramo (lo que se recortaría)
            if(xa>0)   g.fillRect(0,HANDLE_H,xa,H-HANDLE_H, QColor(0,0,0,120));
            if(xb<W)   g.fillRect(xb,HANDLE_H,W-xb,H-HANDLE_H, QColor(0,0,0,120));
            // tinte suave dentro del tramo
            g.fillRect(xa,HANDLE_H,qMax(1,xb-xa),H-HANDLE_H, QColor(lc.red(),lc.green(),lc.blue(),26));
            // líneas de borde
            g.setPen(QPen(lc,2)); g.drawLine(xa,HANDLE_H,xa,H); g.drawLine(xb,HANDLE_H,xb,H);
            // ASAS: pastilla con grip en cada extremo (resaltada al arrastrar)
            auto drawHandle=[&](int x,bool left,bool hot){
                int hw=9, hh=34, y0=HANDLE_H+6;
                QColor hc = hot? lc.lighter(130) : lc;
                g.setBrush(hc); g.setPen(Qt::NoPen);
                int bx = left? x : x-hw;                     // la pastilla "mira" hacia dentro
                QPainterPath pth; pth.addRoundedRect(QRectF(bx,y0,hw,hh),3,3); g.drawPath(pth);
                // dos rayitas de grip
                g.setPen(QPen(QColor(0x10,0x18,0x14,200),1));
                g.drawLine(bx+hw/2-1,y0+8,bx+hw/2-1,y0+hh-8);
                g.drawLine(bx+hw/2+1,y0+8,bx+hw/2+1,y0+hh-8);
                // triángulo indicando el sentido de recorte
                g.setBrush(QColor(0xf2,0xf6,0xf4)); g.setPen(Qt::NoPen);
                int cy=y0+hh+7; QPolygon tr;
                if(left) tr<<QPoint(x+2,cy-5)<<QPoint(x+2,cy+5)<<QPoint(x+8,cy);
                else     tr<<QPoint(x-2,cy-5)<<QPoint(x-2,cy+5)<<QPoint(x-8,cy);
                g.drawPolygon(tr);
            };
            drawHandle(xa,true, dragLoopEdge==1);
            drawHandle(xb,false,dragLoopEdge==2);
            // etiqueta de longitud del tramo
            g.setPen(QColor(0xdf,0xef,0xe6)); g.setFont(QFont("",8,QFont::Bold));
            double lb=(loopB-loopA)*qMax(0.25,clipBeats);
            QString tag=QString("%1 pulsos").arg(lb,0,'f',2);
            int tx=qBound(xa+4, (xa+xb)/2-28, W-70);
            g.drawText(tx,HANDLE_H+18,tag);
        }
        // --- CURSOR DE REPRODUCCIÓN (la línea de tiempo pasa por el editor) ---
        if(g_engine && nova_is_playing(g_engine)){
            double beat=nova_get_pos_beat(g_engine);
            // compensa la latencia de salida: lo que oyes va retrasado, así el cursor cuadra con el sonido
            double bpm=nova_get_bpm(g_engine); if(bpm<=0)bpm=120;
            double latBeats = nova_asio_output_latency_frames() / (48000.0*60.0/bpm);
            double u=((beat-latBeats) - clipStart)/qMax(0.25,clipBeats);
            if(u>=v0 && u<=v1){ int px=uToX(u); g.setPen(QPen(QColor(0xff,0x3a,0x3a),2)); g.drawLine(px,0,px,H); }
        }
        // --- info: nombre + zoom ---
        g.setPen(QColor(0xcf,0xcf,0xcf)); g.setFont(QFont("",9,QFont::Bold)); g.drawText(6,H-8, clipName);
        if(zoom>1.001){ g.setPen(QColor(0x80,0x80,0x88)); g.setFont(QFont("",8));
            g.drawText(W-90,H-8, QString("zoom \u00D7%1").arg(zoom,0,'f',1)); }
    }
};

static QPushButton* ebtn(const QString &t, bool hot=false) {
    QPushButton *b=new QPushButton(t); b->setCursor(Qt::PointingHandCursor);
    b->setStyleSheet(hot
        ? "QPushButton{background:#e8b200;color:#1a1a1a;border:0;border-radius:3px;padding:4px 10px;font-weight:bold;}"
        : "QPushButton{background:#2a2a2a;color:#c8c8c8;border:1px solid #3a3a3a;border-radius:3px;padding:4px 10px;}QPushButton:hover{background:#333;}");
    // feedback por defecto (ningun boton queda mudo); los que tienen accion propia
    // ademas la ejecutan con su connect especifico.
    QObject::connect(b,&QPushButton::clicked,[t]{
        QString m;
        if(t.contains("IA")||t.contains("stems")||t.contains("Transcribir"))
            m="Funci\u00F3n de IA: se procesa en tu PC con la RTX (requiere el servicio de IA de NovaDAW activo).";
        else if(t.contains("Warp")||t.contains("ataques")||t.contains("transcr"))
            m="An\u00E1lisis de warp/transitorios (render en Windows).";
        else if(t=="Normalizar") m="Normalizar: ajusta el nivel del clip del editor al m\u00E1ximo sin recorte.";
        else if(t=="HiQ") m="Modo alta calidad de reproducci\u00F3n/stretch.";
        else if(t=="Loop") m="Bucle del clip del editor activado.";
        else if(t=="Encajar tempo") m="Encajar el clip al tempo del proyecto.";
        else if(t=="Dibujar") m="Herramienta Dibujar: pinta notas en el piano roll.";
        else if(t=="Borrar") m="Herramienta Borrar: elimina notas al pasar.";
        else m="\u00AB"+t+"\u00BB";
        novaStatus(m);
    });
    return b;
}

static QWidget* makePianoRoll();   // definido mas abajo (PianoRoll)

// --- Partitura (pentagrama) ---
// --- PARTITURA: dibuja las notas REALES del clip MIDI en un pentagrama de clave de sol ---
class Score : public QWidget {
    int y0=70;
    // diatónico (0..6) y si lleva sostenido, por cada semitono de la escala
    static int degreeOf(int semi){ static const int d[12]={0,0,1,1,2,3,3,4,4,5,5,6}; return d[semi%12]; }
    static bool sharpOf(int semi){ static const bool s[12]={0,1,0,1,0,0,1,0,1,0,1,0}; return s[semi%12]; }
public:
    Score(QWidget*p=nullptr):QWidget(p){ setMinimumHeight(220);
        QTimer* t=new QTimer(this); QObject::connect(t,&QTimer::timeout,[this]{ if(isVisible()) update(); }); t->start(300); }
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.setRenderHint(QPainter::Antialiasing);
        g.fillRect(rect(), QColor(0xf3,0xf0,0xe6));
        int leftM=70, rightM=20; int staffBottom=y0+48;   // 5 líneas: y0 .. y0+48 (línea inf = E4)
        g.setPen(QColor(0x30,0x30,0x30));
        for(int l=0;l<5;l++){ int y=y0+l*12; g.drawLine(leftM-12,y,width()-rightM,y); }
        // clave de sol (texto) + cabecera
        { QFont cf=g.font(); cf.setPointSize(26); cf.setBold(true); g.setFont(cf); g.setPen(QColor(0x20,0x20,0x20)); g.drawText(leftM-44, y0+40, QString::fromUtf8("\xF0\x9D\x84\x9E")); }
        QFont f=g.font(); f.setPointSize(10); f.setBold(true); g.setFont(f); g.setPen(QColor(0x20,0x20,0x20));
        g.drawText(leftM-6,y0-10,"Partitura \u00B7 notas del clip MIDI (clave de sol, 4/4)");
        Clip* c=novaMidiClip();
        if(!c || c->notes.isEmpty()){ g.setPen(QColor(0x80,0x80,0x80)); g.drawText(leftM, staffBottom+40, "Abre un clip MIDI con notas para verlas aqu\u00ED."); return; }
        double len=0; for(const ClipNote& n:c->notes) len=qMax(len, n.start+n.len); if(len<=0) len=4;
        double usable=width()-leftM-rightM-10;
        int E4=64;                                  // MIDI de la línea inferior
        int e4deg = (E4/12)*7 + degreeOf(E4%12);    // índice diatónico de E4
        for(const ClipNote& n : c->notes){
            int x=leftM + int(usable * (n.start/len));
            int di = (n.pitch/12)*7 + degreeOf(n.pitch%12);
            int y = staffBottom - (di - e4deg)*6;   // cada paso diatónico = 6 px (línea/espacio)
            // líneas adicionales (ledger) por encima/por debajo del pentagrama
            g.setPen(QColor(0x30,0x30,0x30));
            for(int ly=y0+60; ly<=y; ly+=12) g.drawLine(x-10,ly,x+10,ly);      // debajo
            for(int ly=y0-12; ly>=y; ly-=12) g.drawLine(x-10,ly,x+10,ly);      // encima
            if(sharpOf(n.pitch%12)){ g.setPen(QColor(0x20,0x20,0x20)); QFont af=g.font(); af.setPointSize(11); g.setFont(af); g.drawText(x-18,y+5,"\u266F"); }
            g.setBrush(QColor(0x18,0x18,0x18)); g.setPen(QColor(0x18,0x18,0x18));
            g.drawEllipse(QPoint(x,y),6,5);
            g.drawLine(x+6,y,x+6,y-34);             // plica
        }
    }
};
// --- TABLATURA: coloca las notas del clip MIDI en 6 cuerdas (afinación estándar EADGBe) ---
class TabView : public QWidget {
    int y0=40;
    // MIDI de las cuerdas al aire, de aguda (índice 0 = e) a grave (5 = E)
    static const int* openMidi(){ static const int o[6]={64,59,55,50,45,40}; return o; }
public:
    TabView(QWidget*p=nullptr):QWidget(p){ setMinimumHeight(190);
        QTimer* t=new QTimer(this); QObject::connect(t,&QTimer::timeout,[this]{ if(isVisible()) update(); }); t->start(300); }
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.fillRect(rect(), T_BG());
        const char* S[]={"e","B","G","D","A","E"};
        int leftM=70, rightM=20;
        for(int s=0;s<6;s++){ int y=y0+s*24;
            g.setPen(QColor(0x55,0x55,0x55)); g.drawLine(leftM-26,y,width()-rightM,y);
            g.setPen(T_TEXTDIM()); g.drawText(leftM-44,y+4,S[s]); }
        g.setPen(T_TEXTDIM()); g.drawText(leftM-6,y0-16,"Tablatura \u00B7 notas del clip MIDI (afinaci\u00F3n est\u00E1ndar)");
        Clip* c=novaMidiClip();
        if(!c || c->notes.isEmpty()){ g.drawText(leftM, y0+6*24+20, "Abre un clip MIDI con notas para verlas aqu\u00ED."); return; }
        double len=0; for(const ClipNote& n:c->notes) len=qMax(len, n.start+n.len); if(len<=0) len=4;
        double usable=width()-leftM-rightM-10;
        const int* open=openMidi();
        QFont f=g.font(); f.setBold(true); g.setFont(f);
        for(const ClipNote& n : c->notes){
            // elige la cuerda: menor traste posible (0..16); de las válidas, la más aguda que no pase de 16
            int bestS=-1, bestFret=99;
            for(int s=0;s<6;s++){ int fr=n.pitch-open[s]; if(fr>=0 && fr<=16 && fr<bestFret){ bestFret=fr; bestS=s; } }
            if(bestS<0) continue;   // fuera del alcance de la guitarra
            int x=leftM + int(usable * (n.start/len)); int y=y0+bestS*24;
            g.fillRect(x-9,y-9,18,18, novaLight()?QColor(0xf3,0xf0,0xe6):QColor(0x15,0x15,0x15));
            g.setPen(QColor(0xe8,0xb2,0x00)); g.drawText(x-7,y+5, QString::number(bestFret));
        }
    }
};

// ---------------------------------------------------------------------------
// Vista Editor
// ---------------------------------------------------------------------------
// --- Caja de clip (vista de clip de Ableton): transponer, ganancia, loop, warp ---
// Panel de propiedades del clip (estilo Ableton), ligado al clip seleccionado.
class ClipBox : public QFrame {
    QLineEdit *nm; QPushButton *warp,*loop; QSpinBox *tr,*dt; QSlider *g,*pn; QComboBox *wm;
    bool loading=false;   // evita re-aplicar al cargar valores
public:
    ClipBox(QWidget*p=nullptr):QFrame(p){
        setObjectName("edTool"); setFixedWidth(168);
        QVBoxLayout *v=new QVBoxLayout(this); v->setContentsMargins(8,8,8,8); v->setSpacing(5);
        auto hdr=[&](const QString&t){ QLabel*l=new QLabel(t); l->setStyleSheet("color:#e8b200;font-size:9px;font-weight:bold;margin-top:4px;"); return l; };
        auto cap=[&](const QString&t){ QLabel*l=new QLabel(t); l->setStyleSheet("color:#8a8a8a;font-size:8px;"); return l; };
        v->addWidget(hdr("CLIP"));
        nm=new QLineEdit(); v->addWidget(nm);
        QObject::connect(nm,&QLineEdit::editingFinished,[this]{ if(Clip*c=novaEditClip()){ c->name=nm->text(); apply(); } });
        QHBoxLayout *w=new QHBoxLayout; w->setSpacing(4);
        warp=new QPushButton("Warp"); warp->setCheckable(true);
        loop=new QPushButton("Loop"); loop->setCheckable(true);
        for(QPushButton*b:{warp,loop}){ b->setFixedHeight(18);
            b->setStyleSheet("QPushButton{background:#1a1a1a;border:1px solid #333;border-radius:2px;color:#aaa;font-size:9px;}"
                             "QPushButton:checked{background:#e8b200;color:#1a1a1a;font-weight:bold;}"); }
        QObject::connect(warp,&QPushButton::toggled,[this](bool on){ if(Clip*c=novaEditClip()){ c->warp=on; apply(); } });
        QObject::connect(loop,&QPushButton::toggled,[this](bool on){ if(Clip*c=novaEditClip()){ c->loopOn=on; apply(); } });
        w->addWidget(warp); w->addWidget(loop); v->addLayout(w);
        v->addWidget(hdr("TRANSPONER"));
        tr=new QSpinBox; tr->setRange(-48,48); tr->setSuffix(" st"); v->addWidget(tr);
        QObject::connect(tr,QOverload<int>::of(&QSpinBox::valueChanged),[this](int val){ if(Clip*c=novaEditClip()){ c->transpose=val; apply(); } });
        v->addWidget(cap("Afinado (cents)"));
        dt=new QSpinBox; dt->setRange(-50,50); v->addWidget(dt);
        QObject::connect(dt,QOverload<int>::of(&QSpinBox::valueChanged),[this](int val){ if(Clip*c=novaEditClip()){ c->detune=val; apply(); } });
        v->addWidget(hdr("GANANCIA (dB)"));
        g=new QSlider(Qt::Horizontal); g->setRange(-24,24); v->addWidget(g);
        QObject::connect(g,&QSlider::valueChanged,[this](int val){ if(Clip*c=novaEditClip()){ c->gainDb=val; apply(); } });
        v->addWidget(hdr("PANORAMA"));
        pn=new QSlider(Qt::Horizontal); pn->setRange(0,100); pn->setValue(50); v->addWidget(pn);
        QObject::connect(pn,&QSlider::valueChanged,[this](int val){ if(Clip*c=novaEditClip()){ c->pan=val/100.0; apply(); } });
        v->addWidget(hdr("MODO DE WARP"));
        wm=new QComboBox; wm->addItems({"Beats","Tones","Texture","Re-Pitch","Complex","Complex Pro"});
        v->addWidget(wm);
        QObject::connect(wm,&QComboBox::currentTextChanged,[this](const QString&s){ if(Clip*c=novaEditClip()){ c->warpMode=s; apply(); } });
        v->addStretch();
        // recibe el clip seleccionado desde el arreglo
        novaEditorBindFn()=[this]{ load(); };
        load();
    }
    void load(){   // carga los valores del clip en edición en los controles
        loading=true;
        Clip*c=novaEditClip();
        bool on=(c!=nullptr); nm->setEnabled(on); warp->setEnabled(on); loop->setEnabled(on);
        tr->setEnabled(on); dt->setEnabled(on); g->setEnabled(on); pn->setEnabled(on); wm->setEnabled(on);
        if(c){ nm->setText(c->name); warp->setChecked(c->warp); loop->setChecked(c->loopOn);
            tr->setValue(c->transpose); dt->setValue(c->detune); g->setValue((int)c->gainDb);
            pn->setValue((int)(c->pan*100));
            int idx=wm->findText(c->warpMode); if(idx>=0) wm->setCurrentIndex(idx); }
        else { nm->clear(); }
        loading=false;
    }
    void apply(){ if(loading) return; novaClipEdited(); }  // avisa a MainWindow (reconstruye el motor)
};

// herramientas del piano (definidas tras PianoRoll)
void prQuantize(); void prLegato(); void prDoble(); void prSetErase(bool); void prTranspose(int);
void prSetPencil(bool); void prSetProb(bool); void prSetGrid(double); void prSetDefVel(int); double prGridFromText(const QString&);
void prEuclid(QWidget*); void prStrum(QWidget*); void prOrnament(); void prRecombine(); void prStretch(QWidget*); void prVelRandom(QWidget*);
void prFit(); void prFitView(); void prZoomIn(); void prZoomOut(); void prReclaimEditorFns();

// Carril de velocidad bajo el piano roll (definido tras PianoRoll)
class VelocityLane : public QWidget {
public:
    VelocityLane(QWidget*p=nullptr);
    void paintEvent(QPaintEvent*) override;
    void edit(QMouseEvent*e);
    void mousePressEvent(QMouseEvent*e) override { edit(e); }
    void mouseMoveEvent(QMouseEvent*e) override { edit(e); }
};

class EditorView : public QWidget {
public:
    EditorView(QWidget *p=nullptr) : QWidget(p) {
        QVBoxLayout *v=new QVBoxLayout(this); v->setContentsMargins(0,0,0,0); v->setSpacing(0);
        Waveform *wave=new Waveform();   // editor de onda (se crea antes para cablear los botones)
        // barra superior
        QFrame *top=new QFrame; top->setObjectName("edTool");
        QHBoxLayout *th=new QHBoxLayout(top); th->setContentsMargins(8,5,8,5); th->setSpacing(6);
        QLabel *name=new QLabel("DEFINITIVA"); name->setStyleSheet("color:#e8e8e8;font-weight:bold;");
        th->addWidget(name);
        QPushButton *audioB=ebtn("audio",true); QPushButton *pianoB=ebtn("Piano");
        QPushButton *scoreB=ebtn("Partitura"); QPushButton *tabB=ebtn("Tablatura");
        th->addWidget(audioB); th->addWidget(pianoB); th->addWidget(scoreB); th->addWidget(tabB);
        {QPushButton*w=ebtn("Detectar ataques (Warp)", true); w->setToolTip("Detecta los transitorios reales sobre el audio del clip"); th->addWidget(w);
         QObject::connect(w,&QPushButton::clicked,[wave]{ wave->detectOnsets(); });}
        {QPushButton*w=ebtn("Warp \u2192 rejilla"); w->setToolTip("Crea marcadores de warp en los transitorios y los imanta a la rejilla (estira con Rubber Band). Luego puedes arrastrar cada marcador en la franja superior."); th->addWidget(w);
         QObject::connect(w,&QPushButton::clicked,[wave]{ wave->warpMarkersToGrid(); });}
        {QPushButton*w=ebtn("Deshacer warp"); w->setToolTip("Vuelve al audio original y borra los marcadores"); th->addWidget(w);
         QObject::connect(w,&QPushButton::clicked,[wave]{ wave->clearWarp(); });}
        {QPushButton*w=ebtn("Loop"); w->setCheckable(true); w->setToolTip("Reproduce en bucle el clip (o el tramo elegido con Shift+arrastre sobre la onda)"); th->addWidget(w);
         QObject::connect(w,&QPushButton::clicked,[wave]{ wave->toggleLoop(); });}
        {QLabel*sl=new QLabel("Sensib.:"); sl->setStyleSheet("color:#8a8a8a;"); th->addWidget(sl);
         QSlider*ss=new QSlider(Qt::Horizontal); ss->setRange(0,100); ss->setValue(50); ss->setFixedWidth(90);
         ss->setToolTip("Sensibilidad: más = más onsets por golpe");
         QObject::connect(ss,&QSlider::valueChanged,[wave](int v){ wave->setSensitivity(v/100.0); });
         th->addWidget(ss);}
        {QLabel*gl2=new QLabel("Rejilla:"); gl2->setStyleSheet("color:#8a8a8a;"); th->addWidget(gl2);
         QComboBox*grd=new QComboBox; grd->addItems({"1/4","1/8","1/16","1/32"}); grd->setCurrentText("1/16");
         grd->setToolTip("Rejilla visible e imán de onsets del editor");
         auto applyGrid=[wave](const QString&s){ int d= s=="1/4"?4 : s=="1/8"?8 : s=="1/32"?32 : 16; wave->setGrid(d); };
         QObject::connect(grd,&QComboBox::currentTextChanged,[applyGrid](const QString&s){ applyGrid(s); });
         applyGrid("1/16"); th->addWidget(grd);}
        QLabel *modoL=new QLabel("Modo:"); modoL->setStyleSheet("color:#8a8a8a;"); th->addWidget(modoL);
        QComboBox *modo=new QComboBox; modo->addItems({"Beats","Tones","Texture","Re-Pitch","Complex","Complex Pro"});
        modo->setCurrentText("Complex"); modo->setToolTip("Modo de warp (estiramiento temporal)");
        QObject::connect(modo,QOverload<int>::of(&QComboBox::currentIndexChanged),[wave](int idx){ wave->setWarpMode(idx); });
        wave->setWarpMode(modo->currentIndex());
        QObject::connect(modo,&QComboBox::currentTextChanged,[](const QString&s){ novaStatus("Modo de warp: "+s); });
        th->addWidget(modo);
        {QPushButton*hq=ebtn("HiQ"); hq->setCheckable(true); hq->setToolTip("Procesado de warp en alta calidad");
         QObject::connect(hq,&QPushButton::toggled,[](bool on){ novaStatus(on?"HiQ activado (warp en alta calidad)":"HiQ desactivado"); }); th->addWidget(hq);}
        // Seg. BPM + :2 / x2 (tempo original del segmento, estilo Ableton)
        {QLabel*sl=new QLabel("Seg.BPM:"); sl->setStyleSheet("color:#8a8a8a;"); th->addWidget(sl);
         QDoubleSpinBox*seg=new QDoubleSpinBox; seg->setRange(20,999); seg->setDecimals(2); seg->setValue(120);
         seg->setFixedWidth(76); seg->setToolTip("Tempo original del segmento (para el warp)");
         auto setseg=[seg](double v){ if(Clip*c=novaEditClip()){ c->segBpm=v; c->warpBpm=v; c->warp=true; novaClipEdited(); } seg->setValue(v); };
         QObject::connect(seg,QOverload<double>::of(&QDoubleSpinBox::valueChanged),[](double v){ if(Clip*c=novaEditClip()){ c->segBpm=v; c->warpBpm=v; } });
         QPushButton*half=new QPushButton(":2"); half->setFixedWidth(28); QPushButton*dbl=new QPushButton("\u00D72"); dbl->setFixedWidth(28);
         for(QPushButton*b:{half,dbl}) b->setStyleSheet("QPushButton{background:#2a2a2a;color:#c8c8c8;border:1px solid #3a3a3a;border-radius:3px;padding:3px 4px;}QPushButton:hover{color:#e8b200;}");
         QObject::connect(half,&QPushButton::clicked,[seg,setseg]{ setseg(seg->value()/2.0); });
         QObject::connect(dbl,&QPushButton::clicked,[seg,setseg]{ setseg(seg->value()*2.0); });
         th->addWidget(seg); th->addWidget(half); th->addWidget(dbl);}
        th->addStretch();
        {QPushButton*a=ebtn("Transcribir \u2192 MIDI"); a->setToolTip("Audio a MIDI (IA, en tu PC)"); QPushButton*b=ebtn("Separar stems (IA)"); b->setToolTip("Separar en pistas (IA, RTX)"); th->addWidget(a); th->addWidget(b);
         QObject::connect(a,&QPushButton::clicked,[]{ novaEdit("transcribir"); });
         QObject::connect(b,&QPushButton::clicked,[]{ novaEdit("stems"); });}
        v->addWidget(top);
        // contenido: onda (audio) o piano roll (MIDI)
        QStackedWidget *stack=new QStackedWidget; stack->setObjectName("editorStack");
        // pagina audio: caja de clip (izq) + onda, con divisor estirable en vivo
        QSplitter *audioPage=new QSplitter(Qt::Horizontal);
        audioPage->setHandleWidth(6); audioPage->setChildrenCollapsible(true); audioPage->setOpaqueResize(true);
        audioPage->setStyleSheet("QSplitter::handle{background:#0d0d0d;} QSplitter::handle:hover{background:#e8b200;}");
        audioPage->addWidget(new ClipBox()); audioPage->addWidget(wave);   // MISMO wave que cablean los botones
        audioPage->setStretchFactor(1,1);
        stack->addWidget(audioPage);
        // pagina piano roll: barra de herramientas + rejilla
        QWidget *pianoPage=new QWidget; QVBoxLayout *pv=new QVBoxLayout(pianoPage);
        pv->setContentsMargins(0,0,0,0); pv->setSpacing(0);
        QFrame *ptb=new QFrame; ptb->setObjectName("edTool");
        QHBoxLayout *pth=new QHBoxLayout(ptb); pth->setContentsMargins(8,4,8,4); pth->setSpacing(6);
        QPushButton *drawB=ebtn("Dibujar",true), *pencilB=ebtn("L\u00E1piz"), *eraseB=ebtn("Borrar"), *probB=ebtn("Prob");
        pencilB->setToolTip("L\u00E1piz: arrastra para pintar notas siguiendo la rejilla");
        probB->setToolTip("Probabilidad: arrastra arriba/abajo sobre una nota para su chance de sonar");
        pth->addWidget(drawB); pth->addWidget(pencilB); pth->addWidget(eraseB); pth->addWidget(probB);
        auto onSty="QPushButton{background:#e8b200;color:#1a1a1a;border:0;border-radius:3px;padding:4px 10px;font-weight:bold;}";
        auto offSty="QPushButton{background:#2a2a2a;color:#c8c8c8;border:1px solid #3a3a3a;border-radius:3px;padding:4px 10px;}";
        auto setTool=[=](int tool){ /* 0=dibujar 1=lapiz 2=borrar 3=prob */
            prSetErase(tool==2); prSetPencil(tool==1); prSetProb(tool==3);
            drawB->setStyleSheet(tool==0?onSty:offSty); pencilB->setStyleSheet(tool==1?onSty:offSty);
            eraseB->setStyleSheet(tool==2?onSty:offSty); probB->setStyleSheet(tool==3?onSty:offSty); };
        QObject::connect(drawB,&QPushButton::clicked,[setTool]{ setTool(0); });
        QObject::connect(pencilB,&QPushButton::clicked,[setTool]{ setTool(1); });
        QObject::connect(eraseB,&QPushButton::clicked,[setTool]{ setTool(2); });
        QObject::connect(probB,&QPushButton::clicked,[setTool]{ setTool(3); });
        QLabel *glL=new QLabel("Rejilla:"); glL->setStyleSheet("color:#8a8a8a;"); pth->addWidget(glL);
        QComboBox *gl=new QComboBox; gl->addItems({"1/4","1/8","1/8T","1/16","1/16T","1/32","Sin rejilla"});
        gl->setCurrentText("1/16"); gl->setToolTip("Rejilla de encaje del piano roll");
        prSetGrid(0.25);
        QObject::connect(gl,&QComboBox::currentTextChanged,[](const QString&s){ prSetGrid(prGridFromText(s)); novaStatus("Rejilla del piano roll: "+s); });
        pth->addWidget(gl);
        QLabel *vlL=new QLabel("Velocidad:"); vlL->setStyleSheet("color:#8a8a8a;"); pth->addWidget(vlL);
        QSpinBox *vl=new QSpinBox; vl->setRange(1,127); vl->setValue(100); vl->setToolTip("Velocidad por defecto de notas nuevas");
        vl->setStyleSheet("QSpinBox{background:#141414;color:#c8c8c8;border:1px solid #333;border-radius:2px;padding:1px 3px;}");
        QObject::connect(vl,QOverload<int>::of(&QSpinBox::valueChanged),[](int v){ prSetDefVel(v); });
        pth->addWidget(vl);
        pth->addStretch();
        QPushButton *tdn=ebtn("-12"), *tsd=ebtn("-1"), *tsu=ebtn("+1"), *tup=ebtn("+12");
        tdn->setToolTip("Bajar una octava"); tup->setToolTip("Subir una octava");
        tsd->setToolTip("Bajar un semitono"); tsu->setToolTip("Subir un semitono");
        pth->addWidget(tdn); pth->addWidget(tsd); pth->addWidget(tsu); pth->addWidget(tup);
        QObject::connect(tdn,&QPushButton::clicked,[]{ prTranspose(-12); });
        QObject::connect(tsd,&QPushButton::clicked,[]{ prTranspose(-1); });
        QObject::connect(tsu,&QPushButton::clicked,[]{ prTranspose(1); });
        QObject::connect(tup,&QPushButton::clicked,[]{ prTranspose(12); });
        QPushButton *qz=ebtn("Cuantizar"), *lg=ebtn("Legato"), *db=ebtn("Doblar");
        pth->addWidget(qz); pth->addWidget(lg); pth->addWidget(db);
        QObject::connect(qz,&QPushButton::clicked,[]{ prQuantize(); });
        QObject::connect(lg,&QPushButton::clicked,[]{ prLegato(); });
        QObject::connect(db,&QPushButton::clicked,[]{ prDoble(); });
        // --- Encajar / Zoom horizontal del piano roll ---
        {QPushButton*zf=ebtn("Encajar"); zf->setToolTip("Encaja el clip completo en el ancho visible"); pth->addWidget(zf);
         QObject::connect(zf,&QPushButton::clicked,[]{ prFit(); });}
        {QPushButton*zo=ebtn("\u2212"); zo->setToolTip("Alejar (zoom horizontal)"); zo->setFixedWidth(30); pth->addWidget(zo);
         QObject::connect(zo,&QPushButton::clicked,[]{ prZoomOut(); });}
        {QPushButton*zi=ebtn("+"); zi->setToolTip("Acercar (zoom horizontal) \u00B7 tambi\u00E9n con Ctrl+rueda hacia el cursor"); zi->setFixedWidth(30); pth->addWidget(zi);
         QObject::connect(zi,&QPushButton::clicked,[]{ prZoomIn(); });}
        // --- MIDI Tools (Live 12) en un menú desplegable ---
        QToolButton *mt=new QToolButton; mt->setText("MIDI Tools \u25BE"); mt->setPopupMode(QToolButton::InstantPopup);
        mt->setStyleSheet("QToolButton{background:#2a2a2a;color:#c8c8c8;border:1px solid #3a3a3a;border-radius:3px;padding:4px 10px;}");
        QMenu *mtm=new QMenu(mt);
        mtm->addAction("Generar euclídeo...", [ptb]{ prEuclid(ptb); });
        mtm->addAction("Strum (rasgueo)...", [ptb]{ prStrum(ptb); });
        mtm->addAction("Ornamento (notas de adorno)", []{ prOrnament(); });
        mtm->addAction("Recombinar tonos", []{ prRecombine(); });
        mtm->addAction("Estirar selección...", [ptb]{ prStretch(ptb); });
        mtm->addAction("Velocidad aleatoria...", [ptb]{ prVelRandom(ptb); });
        mt->setMenu(mtm); pth->addWidget(mt);
        pv->addWidget(ptb);
        QScrollArea *prs=new QScrollArea; prs->setWidget(makePianoRoll());
        prs->setWidgetResizable(false); prs->setFrameShape(QFrame::NoFrame); pv->addWidget(prs,1);
        // carril de velocidad (debajo del piano)
        QScrollArea *vls=new QScrollArea; vls->setWidget(new VelocityLane());
        vls->setWidgetResizable(false); vls->setFrameShape(QFrame::NoFrame);
        vls->setFixedHeight(92); vls->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        vls->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff); pv->addWidget(vls);
        stack->addWidget(pianoPage);
        { QScrollArea*ss=new QScrollArea; ss->setWidget(new Score); ss->setWidgetResizable(true); ss->setFrameShape(QFrame::NoFrame); stack->addWidget(ss); }
        { QScrollArea*ts=new QScrollArea; ts->setWidget(new TabView); ts->setWidgetResizable(true); ts->setFrameShape(QFrame::NoFrame); stack->addWidget(ts); }
        v->addWidget(stack,1);
        QObject::connect(audioB,&QPushButton::clicked,[stack,wave](){ stack->setCurrentIndex(0); wave->registerEditorFns(); });
        QObject::connect(pianoB,&QPushButton::clicked,[stack](){ stack->setCurrentIndex(1); prReclaimEditorFns(); prFitView(); });
        QObject::connect(scoreB,&QPushButton::clicked,[stack](){ stack->setCurrentIndex(2); });
        QObject::connect(tabB,&QPushButton::clicked,[stack](){ stack->setCurrentIndex(3); });
        // barra inferior
        QFrame *bot=new QFrame; bot->setObjectName("edTool");
        QHBoxLayout *bh=new QHBoxLayout(bot); bh->setContentsMargins(8,5,8,5); bh->setSpacing(6);
        {QPushButton*nm=ebtn("Normalizar"); QObject::connect(nm,&QPushButton::clicked,[]{ novaEdit("normalizar"); }); bh->addWidget(nm);}
        {QPushButton*iv=ebtn("Invertir"); QObject::connect(iv,&QPushButton::clicked,[]{ novaEdit("invertir"); }); bh->addWidget(iv);}
        {QPushButton*lp=ebtn("Loop"); lp->setCheckable(true); lp->setToolTip("Reproduce en bucle el tramo elegido con las asas (loop del editor, no del arreglo)");
         QObject::connect(lp,&QPushButton::clicked,[]{ if(novaEditorLoopFn()) novaEditorLoopFn()(); else novaStatus("Selecciona un clip"); }); bh->addWidget(lp);}
        {QPushButton*cr=ebtn("Recortar al tramo"); cr->setToolTip("Deja el clip solo con el tramo entre las asas (recorte izquierda/derecha)");
         QObject::connect(cr,&QPushButton::clicked,[]{ if(novaEditorCropFn()) novaEditorCropFn()(); else novaStatus("Selecciona un clip"); }); bh->addWidget(cr);}
        {QPushButton*al=ebtn("Todo el clip"); al->setToolTip("Vuelve a poner el tramo en todo el clip");
         QObject::connect(al,&QPushButton::clicked,[]{ if(novaEditorLoopAllFn()) novaEditorLoopAllFn()(); }); bh->addWidget(al);}
        QLabel *env=new QLabel("Arrastra las asas azules (izq/der) para elegir el tramo  \u00B7  Loop lo reproduce  \u00B7  Recortar lo deja fijo");
        env->setStyleSheet("color:#777;"); bh->addWidget(env);
        bh->addStretch();
        {QPushButton*et=ebtn("Encajar tempo"); QObject::connect(et,&QPushButton::clicked,[]{ novaEdit("encajar"); }); bh->addWidget(et);}
        // --- detectar tempo del clip y cuadrarlo a N compases ---
        {QLabel *cl=new QLabel("Compases:"); cl->setStyleSheet("color:#8a8a8a;"); bh->addWidget(cl);
         QComboBox *cmp=new QComboBox; cmp->addItems({"Auto","1","2","4","8","12","16","24","32"}); cmp->setCurrentText("Auto"); cmp->setFixedWidth(72); bh->addWidget(cmp);
         QPushButton*dt=ebtn("Detectar y cuadrar"); dt->setToolTip("Detecta el tempo del clip y lo warpea para que encaje exactamente en los compases elegidos (Auto = los deduce)");
         QObject::connect(dt,&QPushButton::clicked,[cmp]{ if(!novaEditorFitFn()){ novaStatus("Selecciona un clip"); return; }
             QString t=cmp->currentText(); int bars = (t=="Auto")? 0 : t.toInt(); novaEditorFitFn()(bars); }); bh->addWidget(dt);}
        {QPushButton*wt=ebtn("Warp transcr."); QObject::connect(wt,&QPushButton::clicked,[]{ novaEdit("warptr"); }); bh->addWidget(wt);}
        QLabel *rejL=new QLabel("Rejilla:"); rejL->setStyleSheet("color:#8a8a8a;"); bh->addWidget(rejL);
        QComboBox *rej=new QComboBox; rej->addItems({"1/4","1/8","1/16","1/32","Sin rejilla"}); rej->setCurrentText("1/16");
        QObject::connect(rej,&QComboBox::currentTextChanged,[](const QString&s){ novaStatus("Rejilla de warp: "+s); });
        bh->addWidget(rej);
        {QPushButton*ca=ebtn("Cuantizar ataques a la rejilla"); QObject::connect(ca,&QPushButton::clicked,[]{ novaEdit("cuantataques"); }); bh->addWidget(ca);}
        v->addWidget(bot);
    }
};

// ---------------------------------------------------------------------------
// Tira de canal del mezclador
// ---------------------------------------------------------------------------
// Fuentes de entrada: multisalida de Maschine + Focusrite (como "Audio From" de Ableton)
// novaInputSources() y novaOutTargets() ahora viven en model.h (compartidos)

void novaSetTrackSend(int engIdx, int which, double val);   // definida en main.cpp (envios A/B al motor)
void novaSetTrackOut(int engIdx, int target, const QString& label);  // enruta la salida (Master/Retorno A/B/Grupo)
QVector<NovaGroupInfo> novaGroupList();                               // grupos (buses) del proyecto
void novaSetGroupFader(int gidx, double vol, double pan, int mute);   // fader de grupo en vivo
bool novaToggleSendPre(int engIdx);                          // conmuta pre/post-fader de los envios
bool novaGetSendPre(int engIdx);                             // estado pre/post-fader actual
// Mando pequeno para los envios (azul)
class MiniKnob : public QWidget {
    QString cap; double norm; int lastY=0;
public:
    std::function<void(double)> onChange;   // callback de valor (0..1)
    MiniKnob(const QString&c,double n=0.0,QWidget*p=nullptr):QWidget(p),cap(c),norm(n){ setFixedSize(34,40); setCursor(Qt::SizeVerCursor);}
    void mousePressEvent(QMouseEvent*e)override{lastY=e->y();}
    void mouseMoveEvent(QMouseEvent*e)override{ if(e->buttons()&Qt::LeftButton){norm=qBound(0.0,norm-(e->y()-lastY)/150.0,1.0);lastY=e->y();update(); if(onChange)onChange(norm); novaStatus(QString("Env\u00EDo %1: %2%").arg(cap).arg(int(norm*100)));}}
    void paintEvent(QPaintEvent*)override{ QPainter g(this);g.setRenderHint(QPainter::Antialiasing);
        int cx=width()/2,cy=16,r=9;
        g.setPen(QPen(QColor(0x3a,0x3a,0x3a),2));g.setBrush(QColor(0x20,0x20,0x20));g.drawEllipse(QPoint(cx,cy),r,r);
        double a0=-220,a1=a0-260*norm; g.setPen(QPen(QColor(0x5a,0xc8,0xe8),2));
        g.drawArc(cx-r,cy-r,2*r,2*r,int(a0*16),int((a1-a0)*16));
        double ang=qDegreesToRadians(a1); g.setPen(QPen(QColor(0xe0,0xe0,0xe0),1));
        g.drawLine(cx,cy,cx+int(r*0.8*qCos(ang)),cy-int(r*0.8*qSin(ang)));
        g.setPen(T_TEXTDIM());QFont f=g.font();f.setPointSize(6);g.setFont(f);
        g.drawText(QRect(0,height()-10,width(),9),Qt::AlignCenter,cap); }
};

// Medidor de nivel por canal (barra vertical con degradado)
class ChannelMeter;
inline QVector<QPair<int,ChannelMeter*>>& novaMeters();   // registro global de medidores
class ChannelMeter : public QWidget {
public:
    float level=0, peak=0, peakHold=0, rms=0; bool clip=false;
    ChannelMeter(QWidget*p=nullptr):QWidget(p){ setFixedWidth(9);
        setToolTip("Medidor de canal \u00B7 barra clara = RMS, l\u00EDnea = pico \u00B7 clic para reiniciar"); setCursor(Qt::PointingHandCursor); }
    ~ChannelMeter() override {   // autodesregistro: nunca dejar un puntero colgante en el registro
        QVector<QPair<int,ChannelMeter*>>& v=novaMeters();
        for(int i=v.size()-1;i>=0;--i) if(v[i].second==this) v.removeAt(i);
    }
    void setLevel(float l, float r=-1.0f){ if(l<0)l=0; if(l>1.5f)l=1.5f; level=level*0.55f+l*0.45f;
        if(r>=0){ if(r>1.5f)r=1.5f; rms=rms*0.5f+r*0.5f; }   // RMS (perceptual), suavizado
        if(level>=0.985f) clip=true;                     // saturacion (enganchada hasta reinicio)
        if(level>peak) peak=level; else peak*=0.985f;    // retencion de pico con caida lenta
        if(level>peakHold) peakHold=level;               // pico maximo absoluto (para lectura dB)
        update(); }
    void mousePressEvent(QMouseEvent*) override { clip=false; peakHold=0; peak=0; update(); }  // reiniciar
    void paintEvent(QPaintEvent*) override { QPainter g(this);
        int clipH=4; int top=clipH+1; int barH=height()-top;
        // indicador de clip (arriba)
        g.fillRect(QRect(0,0,width(),clipH), clip?QColor(0xff,0x2a,0x2a):QColor(0x30,0x12,0x12));
        g.fillRect(QRect(0,top,width(),barH), QColor(0x0e,0x0e,0x0e));
        float lv=qMin(1.0f,level);
        int h=int(barH*lv);
        // barra tenue = pico instantáneo; barra clara superpuesta = RMS (perceptual, como Ableton)
        QLinearGradient lg(0,height(),0,top); lg.setColorAt(0,QColor(0x2a,0x8a,0x4c)); lg.setColorAt(0.7,QColor(0xa8,0x82,0x10)); lg.setColorAt(1,QColor(0xb2,0x3a,0x2e));
        g.fillRect(0,height()-h,width(),h, QBrush(lg));
        float rv=qMin(1.0f,rms); int hr=int(barH*rv);
        QLinearGradient rg(0,height(),0,top); rg.setColorAt(0,QColor(0x4a,0xe8,0x82)); rg.setColorAt(0.7,QColor(0xff,0xcf,0x18)); rg.setColorAt(1,QColor(0xff,0x5a,0x48));
        g.fillRect(0,height()-hr,width(),hr, QBrush(rg));
        int py=height()-int(barH*qMin(1.0f,peak)); g.setPen(QColor(0xff,0xff,0xff,220)); g.drawLine(0,py,width(),py); }
};
inline QVector<QPair<int,ChannelMeter*>>& novaMeters(){ static QVector<QPair<int,ChannelMeter*>> v; return v; }

class ChannelStrip : public QFrame {
    int m_eng=-1; bool m_master=false, m_return=false; QString m_name;
public:
    std::function<void()> onSelectDev;                 // clic en la tira -> abrir su rack
    void mousePressEvent(QMouseEvent*e) override { if(e->button()==Qt::LeftButton && onSelectDev) onSelectDev(); }
    void contextMenuEvent(QContextMenuEvent*e) override {
        QMenu m; QAction*mt=m.addAction("Silenciar"); QAction*so=m.addAction("Solo"); QAction*ar=m.addAction("Armar");
        m.addSeparator(); QAction*idv=m.addAction("Insertar dispositivo..."); QAction*rn=m.addAction("Renombrar..."); QAction*cl=m.addAction("Color...");
        QAction*a=m.exec(e->globalPos()); if(!a) return;
        if(a==mt && m_eng>=0 && g_engine) nova_track_mute(g_engine,m_eng,true);
        else if(a==so && m_eng>=0 && g_engine) nova_track_solo(g_engine,m_eng,true);
        else if(a==idv && onSelectDev) onSelectDev();
    }
    // engTrack = indice de pista en el motor (-1 = Master o Retorno). isReturn marca pista de retorno.
    ChannelStrip(const QString &name, QColor edge, int engTrack, bool master,
                 int defaultIn=0, bool isReturn=false, QWidget *p=nullptr,
                 QStringList outTargets={}, int curOut=0, QVector<int> outCodes={},
                 QString inFrom={}, int modelIdx=-1) : QFrame(p) {
        m_eng=engTrack; m_master=master; m_return=isReturn; m_name=name;
        bool live = (!master && g_engine && engTrack>=0);   // retornos con índice de motor también se conectan
        setFixedWidth(118); setMinimumHeight(338);   // compacto: toda la tira (hasta M/S/Armar) cabe en el panel
        setObjectName("chStrip");
        QVBoxLayout *v=new QVBoxLayout(this); v->setContentsMargins(6,5,6,5); v->setSpacing(2);
        QString comboCss="QComboBox{background:#141414;color:#b8b8b8;border:1px solid #333;border-radius:2px;font-size:8px;padding:1px 3px;}"
            "QComboBox::drop-down{width:11px;border:0;}"
            "QComboBox QAbstractItemView{background:#191919;color:#ccc;selection-background-color:#e8b200;selection-color:#111;font-size:9px;}";

        QLabel *n=new QLabel(name); n->setStyleSheet(QString("color:%1;font-weight:bold;font-size:11px;").arg(edge.name()));
        v->addWidget(n);

        auto cap=[&](const QString&t){ QLabel*l=new QLabel(t); l->setStyleSheet("color:#6a6a6a;font-size:8px;margin-top:1px;"); return l; };

        if(!master){
            // --- Entrada (Audio From) ---
            v->addWidget(cap("ENTRADA"));
            QComboBox *in=new QComboBox; in->addItems(novaInputSources()); in->setStyleSheet(comboCss);
            // "Audio From": las DEMÁS pistas como posibles fuentes (de dónde viene el sonido)
            int nFixed=in->count(); QVector<int> srcModel;   // modelIdx por cada item añadido
            if(modelIdx>=0){ for(const auto& pr: novaInputTrackSources(modelIdx)){
                in->addItem(QString("De %1").arg(pr.first)); srcModel.append(pr.second); } }
            int nTrackEnd=in->count();
            // SALIDAS de instrumentos MULTISALIDA (Maschine/Kontakt): rutear un bus concreto a esta pista
            QVector<QPair<int,int>> busSrc;   // (modelIdx del instrumento, nº de bus)
            if(g_proj){ const Project* PP=(const Project*)g_proj; for(int i2=0;i2<PP->tracks.size();++i2){ if(i2==modelIdx) continue;
                int nb=novaTrackOutBusCount(i2); if(nb<=1) continue;
                for(int b=0;b<nb;b++){ in->addItem(QString("De %1 \u00B7 salida %2%3").arg(PP->tracks[i2].name).arg(b+1).arg(novaBusActivityTag(i2,b))); busSrc.append({i2,b}); } } }
            // seleccionar el item que refleje la fuente actual
            if(!inFrom.isEmpty()){ int ix=in->findText(QString("De %1").arg(inFrom.section(',',0,0).trimmed()));
                if(ix>=0) in->setCurrentIndex(ix); else in->setCurrentIndex(qBound(0,defaultIn,nFixed-1)); }
            else in->setCurrentIndex(qBound(0,defaultIn,nFixed-1));
            v->addWidget(in);
            QObject::connect(in,QOverload<int>::of(&QComboBox::currentIndexChanged),[name,nFixed,nTrackEnd,srcModel,busSrc,modelIdx](int idx){
                if(modelIdx<0){ novaStatus(name+" \u2190 entrada"); return; }
                if(idx>=nTrackEnd){ int bi=idx-nTrackEnd; if(bi>=0&&bi<busSrc.size()) novaSetTrackBusSource(modelIdx, busSrc[bi].first, busSrc[bi].second); }
                else if(idx>=nFixed){ int si=idx-nFixed; if(si>=0&&si<srcModel.size()) novaSetTrackInputFrom(modelIdx, srcModel[si]); }
                else novaStatus(name+" \u2190 entrada"); });
            // "de dónde viene el sonido": si otra(s) pista(s) rutean hacia ésta, mostrarlo.
            if(!inFrom.isEmpty()){ QLabel* src=new QLabel(QString("\u2190 de %1").arg(inFrom));
                src->setStyleSheet("color:#e8b200;font-size:8px;"); src->setWordWrap(true);
                src->setToolTip("Esta pista recibe el sonido de: "+inFrom); v->addWidget(src); }
            // --- Monitor In/Auto/Off ---
            QHBoxLayout *mon=new QHBoxLayout; mon->setSpacing(2);
            auto monBtn=[&](const QString&t,bool on)->QPushButton*{ QPushButton*x=new QPushButton(t); x->setCheckable(true); x->setChecked(on);
                x->setFixedHeight(13); x->setStyleSheet("QPushButton{background:#1a1a1a;border:1px solid #333;border-radius:2px;color:#999;font-size:8px;}"
                    "QPushButton:checked{background:#5a5a5a;color:#fff;}"); return x; };
            int curMon = (modelIdx>=0 && g_proj)? ((Project*)g_proj)->tracks[modelIdx].monitor : 1;
            QPushButton *mi=monBtn("In",curMon==0),*ma=monBtn("Auto",curMon==1),*mo=monBtn("Off",curMon==2);
            mi->setToolTip("Monitor In: la pista pasa su ENTRADA y silencia sus clips (aux)");
            ma->setToolTip("Monitor Auto: monitoriza la entrada solo cuando la pista está armada");
            mo->setToolTip("Monitor Off: nunca monitoriza; siempre reproduce los clips");
            QButtonGroup *mg=new QButtonGroup(this); mg->setExclusive(true); mg->addButton(mi);mg->addButton(ma);mg->addButton(mo);
            if(modelIdx>=0){
                QObject::connect(mi,&QPushButton::clicked,[modelIdx]{ novaTrackSetMonitor(modelIdx,0); });
                QObject::connect(ma,&QPushButton::clicked,[modelIdx]{ novaTrackSetMonitor(modelIdx,1); });
                QObject::connect(mo,&QPushButton::clicked,[modelIdx]{ novaTrackSetMonitor(modelIdx,2); });
            } else {
                QObject::connect(mi,&QPushButton::clicked,[name]{ novaStatus(name+" \u00B7 monitor: In"); });
                QObject::connect(ma,&QPushButton::clicked,[name]{ novaStatus(name+" \u00B7 monitor: Auto"); });
                QObject::connect(mo,&QPushButton::clicked,[name]{ novaStatus(name+" \u00B7 monitor: Off"); });
            }
            mon->addWidget(mi);mon->addWidget(ma);mon->addWidget(mo); v->addLayout(mon);
        }

        // --- Salida (Audio To) --- solo en pistas normales; el máster sale al hardware y
        // los retornos van al máster (sin selector, para no ofrecer destinos inexistentes).
        if(!master && !isReturn){
            v->addWidget(cap("SALIDA"));
            QComboBox *out=new QComboBox; out->setStyleSheet(comboCss);
            QStringList tg = outTargets.isEmpty()? QStringList{"Master"} : outTargets;
            out->addItems(tg);
            out->setCurrentIndex(qBound(0,curOut,out->count()-1));
            v->addWidget(out);
            int et=engTrack; QVector<int> codes=outCodes;
            QObject::connect(out,QOverload<int>::of(&QComboBox::currentIndexChanged),[et,tg,codes](int idx){
                QString s = (idx>=0&&idx<tg.size())? tg[idx] : "Master";
                int code = (idx>=0&&idx<codes.size())? codes[idx] : 0;    // 0=Master,1/2=Retornos,10+g=Grupo
                if(et>=0) novaSetTrackOut(et, code, s); });
            // --- Punto de toma del ruteo (como Ableton: Post Mixer / Pre FX / Post FX) ---
            if(modelIdx>=0){
                QComboBox *tap=new QComboBox; tap->setStyleSheet(comboCss);
                tap->addItem("Toma: Post Mixer"); tap->addItem("Toma: Pre FX"); tap->addItem("Toma: Post FX");
                tap->setToolTip("Punto donde se toma la señal al rutear a otra pista:\nPost Mixer (tras fader/pan) · Pre FX (antes de efectos) · Post FX (tras efectos, antes del fader)");
                tap->setCurrentIndex(qBound(0, ((Project*)g_proj)->tracks[modelIdx].tapPoint, 2));
                v->addWidget(tap);
                QObject::connect(tap,QOverload<int>::of(&QComboBox::currentIndexChanged),[modelIdx](int idx){ novaTrackSetTap(modelIdx, idx); });
            }
        } else if(master){
            v->addWidget(cap("SALIDA"));
            QLabel* ms=new QLabel("Salida f\u00EDsica"); ms->setStyleSheet("color:#8a8a8a;font-size:9px;"); v->addWidget(ms);
        }

        // --- Envios: un mando por cada RETORNO existente (A, B, C, D...) ---
        if(!master && !isReturn){
            // cuántos retornos hay en el proyecto (máx 4 con mando dedicado)
            int nRet=0; if(g_proj) for(const Track& rt:((Project*)g_proj)->tracks)
                if(rt.kind==TrackKind::Return || rt.name.toLower().startsWith("retorno")) nRet++;
            if(nRet>4) nRet=4; if(nRet<2) nRet=2;   // siempre al menos A/B
            double sv[4]={0,0,0,0};
            if(modelIdx>=0 && g_proj){ const Track& mt=((Project*)g_proj)->tracks[modelIdx];
                sv[0]=mt.sendA; sv[1]=mt.sendB; sv[2]=mt.sendC; sv[3]=mt.sendD; }
            v->addWidget(cap("ENV\u00CDOS"));
            QHBoxLayout *sl=new QHBoxLayout; sl->setSpacing(4); sl->setContentsMargins(0,0,0,0);
            const char* nm[4]={"A","B","C","D"};
            for(int s=0;s<nRet;s++){ MiniKnob* k=new MiniKnob(nm[s], sv[s]);
                if(live){ int et=engTrack; int si=s; k->onChange=[et,si](double vv){ novaSetTrackSend(et,si,vv); }; }
                sl->addWidget(k); }
            sl->addStretch();
            // conmutador pre/post-fader de los envíos
            QPushButton*pp=new QPushButton(live&&novaGetSendPre(engTrack)?"pre":"post"); pp->setFixedSize(34,16);
            pp->setToolTip("Envíos pre/post-fader (clic para alternar)");
            pp->setStyleSheet("QPushButton{background:#2a2a2a;color:#c8c8c8;border:1px solid #3a3a3a;border-radius:2px;font-size:8px;}");
            if(live){ int et=engTrack; QObject::connect(pp,&QPushButton::clicked,[pp,et]{ bool pre=novaToggleSendPre(et); pp->setText(pre?"pre":"post"); }); }
            sl->addWidget(pp);
            v->addLayout(sl);
        }

        // --- Pan + Fader en una fila --- (sincronizados con la pista del arreglo vía MODELO)
        QHBoxLayout *pf=new QHBoxLayout; pf->setSpacing(4); pf->setContentsMargins(0,0,0,0);
        bool useModel = (modelIdx>=0 && g_proj);
        Project* MP = useModel? (Project*)g_proj : nullptr;
        float pv = useModel? (float)MP->tracks[modelIdx].pan : (live? nova_track_get_pan(g_engine,engTrack):0.5f);
        Knob *pk=new Knob("PAN", pv<0.45?"L":(pv>0.55?"R":"C"), pv);
        if(useModel) pk->onChange=[engTrack,modelIdx,MP](float v){ MP->tracks[modelIdx].pan=v;
            if(g_engine&&engTrack>=0) nova_track_pan(g_engine,engTrack,v); novaRepaintArranger(); };
        else if(live) pk->onChange=[engTrack](float v){ if(g_engine) nova_track_pan(g_engine,engTrack,v); };
        pf->addWidget(pk,0,Qt::AlignTop);
        QSlider *f=new QSlider(Qt::Vertical); f->setRange(0,120); f->setMinimumHeight(96);   // 0..120 -> ganancia 0..1.2 (100 = unidad)
        f->setValue(master?100:(useModel? int(MP->tracks[modelIdx].volume*100+0.5): (live? int(nova_track_get_gain(g_engine,engTrack)*100):70)));
        f->setStyleSheet(QString(
            "QSlider::groove:vertical{width:4px;background:#333;border-radius:2px;}"
            "QSlider::handle:vertical{height:14px;background:%1;border-radius:3px;margin:0 -6px;}")
            .arg(master? "#e8b200" : (isReturn? "#5a9ad0":"#b0b0b0")));
        if(master) QObject::connect(f,&QSlider::valueChanged,[](int val){ if(g_engine) nova_set_master_gain(g_engine,val/100.0f); });
        else if(useModel) QObject::connect(f,&QSlider::valueChanged,[engTrack,modelIdx,MP](int val){
            MP->tracks[modelIdx].volume=val/100.0; if(g_engine&&engTrack>=0) nova_track_gain(g_engine,engTrack,val/100.0f); novaRepaintArranger(); });
        else if(live) QObject::connect(f,&QSlider::valueChanged,[engTrack](int val){ if(g_engine) nova_track_gain(g_engine,engTrack,val/100.0f); });
        pf->addWidget(f,1);
        ChannelMeter *mtr=new ChannelMeter; pf->addWidget(mtr);
        novaMeters().append(qMakePair(master?-1:(engTrack>=0?engTrack:-2), mtr));
        v->addLayout(pf);
        // lectura de ganancia en dB
        QLabel *dbl=new QLabel("0.0 dB"); dbl->setStyleSheet("color:#8a8a8a;font-size:8px;"); dbl->setAlignment(Qt::AlignCenter); v->addWidget(dbl);
        auto updDb=[dbl](int val){ if(val<=0){ dbl->setText("-inf"); return; } double db=20.0*std::log10(val/100.0); dbl->setText(QString::number(db,'f',1)+" dB"); };
        QObject::connect(f,&QSlider::valueChanged,updDb); updDb(f->value());

        // --- Crossfader (master) / asignacion A-B (pistas) ---
        if(master){
            QLabel *cl=new QLabel("CROSSFADER"); cl->setStyleSheet("color:#8a8a8a;font-size:8px;"); v->addWidget(cl);
            QSlider *xf=new QSlider(Qt::Horizontal); xf->setRange(0,100); xf->setValue(50);
            xf->setStyleSheet("QSlider::groove:horizontal{height:4px;background:#333;border-radius:2px;}"
                              "QSlider::handle:horizontal{width:12px;background:#e8b200;border-radius:3px;margin:-5px 0;}");
            QObject::connect(xf,&QSlider::valueChanged,[](int v){ novaStatus(QString("Crossfader: %1").arg(v<48?QString("A %1%").arg(100-v):(v>52?QString("B %1%").arg(v):QString("centro")))); });
            v->addWidget(xf);
            QHBoxLayout *abl=new QHBoxLayout; QLabel*la=new QLabel("A"); QLabel*lb=new QLabel("B");
            la->setStyleSheet("color:#999;font-size:8px;"); lb->setStyleSheet("color:#999;font-size:8px;");
            abl->addWidget(la); abl->addStretch(); abl->addWidget(lb); v->addLayout(abl);
        } else if(!isReturn){
            QPushButton *xa=new QPushButton("X"); xa->setFixedHeight(14);
            xa->setStyleSheet("QPushButton{background:#1a1a1a;border:1px solid #333;border-radius:2px;color:#888;font-size:8px;}");
            int *st=new int(0);
            QObject::connect(xa,&QPushButton::clicked,[xa,st](){ *st=(*st+1)%3; const char* L[]={"X","A","B"}; xa->setText(L[*st]);
                xa->setStyleSheet(QString("QPushButton{background:%1;border:1px solid #333;border-radius:2px;color:%2;font-size:8px;}")
                    .arg(*st? "#e8b200":"#1a1a1a").arg(*st? "#1a1a1a":"#888")); });
            v->addWidget(xa);
        }

        // --- M / S / rec ---
        QHBoxLayout *b=new QHBoxLayout; b->setSpacing(2);
        auto mkBtn=[&](const QString&t)->QPushButton*{ QPushButton*x=new QPushButton(t); x->setCheckable(true); x->setFixedSize(22,15);
            x->setStyleSheet("QPushButton{background:#1a1a1a;border:1px solid #333;border-radius:2px;color:#aaa;font-size:9px;}"
                             "QPushButton:checked{background:#e8b200;color:#1a1a1a;font-weight:bold;}"); return x; };
        QPushButton *mB=mkBtn("M"), *sB=mkBtn("S");
        // Solo en azul (como Ableton); Mute se queda en ámbar
        sB->setStyleSheet("QPushButton{background:#1a1a1a;border:1px solid #333;border-radius:2px;color:#aaa;font-size:9px;}"
                          "QPushButton:checked{background:#5a9ad0;color:#fff;font-weight:bold;}");
        mB->setToolTip("Silenciar pista"); sB->setToolTip("Solo");
        // al silenciar, atenuar el nombre (como el "track off" de Ableton)
        QObject::connect(mB,&QPushButton::toggled,[n,edge](bool on){
            n->setStyleSheet(QString("color:%1;font-weight:bold;font-size:11px;").arg(on?QString("#6a6a6a"):edge.name())); });
        QPushButton *rec=mkBtn(QString(QChar(0x25CF))); rec->setToolTip("Armar para grabar");
        rec->setStyleSheet("QPushButton{background:#1a1a1a;border:1px solid #333;border-radius:2px;color:#e24a3b;font-size:9px;}"
                           "QPushButton:checked{background:#e24a3b;color:#fff;font-weight:bold;}");
        // --- estado inicial desde el MODELO (para que mezclador y pistas coincidan) ---
        if(modelIdx>=0 && g_proj){ const Track& mt=((Project*)g_proj)->tracks[modelIdx];
            mB->setChecked(mt.mute); sB->setChecked(mt.solo); rec->setChecked(mt.armed);
            n->setStyleSheet(QString("color:%1;font-weight:bold;font-size:11px;").arg(mt.mute?QString("#6a6a6a"):edge.name())); }
        b->addWidget(mB); b->addWidget(sB); if(!isReturn) b->addWidget(rec); b->addStretch();
        if(modelIdx>=0){
            QObject::connect(mB,&QPushButton::clicked,[modelIdx](bool on){ novaTrackSetMute(modelIdx,on); });
            QObject::connect(sB,&QPushButton::clicked,[modelIdx](bool on){ novaTrackSetSolo(modelIdx,on); });
            QObject::connect(rec,&QPushButton::clicked,[modelIdx](bool on){ novaTrackSetArm(modelIdx,on); });
        } else if(live){
            QObject::connect(mB,&QPushButton::clicked,[engTrack](bool on){ if(g_engine) nova_track_mute(g_engine,engTrack,on); });
            QObject::connect(sB,&QPushButton::clicked,[engTrack](bool on){ if(g_engine) nova_track_solo(g_engine,engTrack,on); });
        }
        v->addLayout(b);
        v->addStretch();   // el espacio sobrante va ABAJO, no estira el fader (M/S/Armar quedan visibles)
    }
};

// ---------------------------------------------------------------------------
// Vista Mezclador
// ---------------------------------------------------------------------------
// Tira de GRUPO (bus): su propio fader, pan y mute. Controla el bus en vivo.
class GroupStrip : public QFrame {
public:
    GroupStrip(const NovaGroupInfo& gi, QWidget* p=nullptr) : QFrame(p) {
        setFixedWidth(100); setMinimumHeight(300); setObjectName("chStrip");
        setStyleSheet("#chStrip{background:#161616;border:1px solid #2a2a2a;border-radius:3px;}");
        int gidx=gi.gidx;
        QVBoxLayout* v=new QVBoxLayout(this); v->setContentsMargins(6,5,6,5); v->setSpacing(3);
        QLabel* n=new QLabel("▣ "+gi.name); n->setStyleSheet("color:#c8a84a;font-weight:bold;font-size:11px;"); v->addWidget(n);
        QLabel* tag=new QLabel("GRUPO (bus)"); tag->setStyleSheet("color:#6a6a6a;font-size:8px;"); v->addWidget(tag);
        // PAN
        MiniKnob* kp=new MiniKnob("PAN", gi.pan); kp->onChange=[gidx](double x){ novaSetGroupFader(gidx,-1,x,-1); };
        QHBoxLayout* ph=new QHBoxLayout; ph->addStretch(); ph->addWidget(kp); ph->addStretch(); v->addLayout(ph);
        // FADER (volumen)
        QSlider* fader=new QSlider(Qt::Vertical); fader->setRange(0,100); fader->setValue((int)(qBound(0.0,gi.vol,1.0)*100));
        fader->setStyleSheet("QSlider::groove:vertical{width:5px;background:#242424;border-radius:2px;}"
            "QSlider::handle:vertical{height:16px;margin:0 -6px;border-radius:3px;background:#c8a84a;}"
            "QSlider::add-page:vertical{background:#c8a84a;border-radius:2px;}");
        QObject::connect(fader,&QSlider::valueChanged,[gidx](int val){ novaSetGroupFader(gidx, val/100.0, -1, -1); });
        v->addWidget(fader,1,Qt::AlignHCenter);
        // MUTE
        QPushButton* mu=new QPushButton("M"); mu->setCheckable(true); mu->setChecked(gi.mute); mu->setFixedHeight(16);
        mu->setStyleSheet("QPushButton{background:#1a1a1a;border:1px solid #333;border-radius:2px;color:#999;font-size:9px;}"
            "QPushButton:checked{background:#e24a3b;color:#fff;}");
        QObject::connect(mu,&QPushButton::toggled,[gidx](bool on){ novaSetGroupFader(gidx,-1,-1,on?1:0); });
        v->addWidget(mu);
    }
};

class MixerView : public QWidget {
    const Project* m_P=nullptr; QTabWidget* m_tabs=nullptr; QHBoxLayout* m_h=nullptr;
public:
    inline static MixerView* instance=nullptr;   // para reconstruir al cambiar las pistas
    MixerView(const Project *P, QTabWidget *tabs=nullptr, QWidget *p=nullptr) : QWidget(p) {
        instance=this; m_P=P; m_tabs=tabs;
        m_h=new QHBoxLayout(this); m_h->setContentsMargins(0,0,0,0); m_h->setSpacing(0);
        rebuild();
    }
    // Reconstruye todas las tiras desde el estado ACTUAL (motor + modelo). Se llama al
    // mostrar el mezclador o tras importar/añadir pistas, para que no falten canales.
    void rebuild(){
        if(!m_h) return;
        // IMPORTANTE: quitar del registro de medidores los punteros a las tiras que vamos a
        // destruir. Si no, el temporizador de medidores llamaría a setLevel() sobre memoria
        // liberada al abrir/reconstruir el mezclador (crash). Las nuevas tiras se re-registran abajo.
        novaMeters().clear();
        QLayoutItem* it;                                   // vaciar las tiras anteriores
        while((it=m_h->takeAt(0))!=nullptr){ if(it->widget()) it->widget()->deleteLater(); delete it; }
        const Project* P=m_P; QTabWidget* tabs=m_tabs; QHBoxLayout* h=m_h;
        auto DV=[](const QString&nm,const QString&mode,std::initializer_list<std::pair<QString,QString>> ps){
            Device d; d.name=nm; d.mode=mode; double v=0.55; for(auto&pr:ps){ Param q; q.name=pr.first; q.value=pr.second; q.norm=v; d.params.push_back(q);} return d; };
        QVector<Device> revA={ DV("NovaReverb","Sala",{{"Tama\u00F1o","62%"},{"Difusi\u00F3n","48%"},{"Decaimiento","2.4 s"},{"Mezcla","100%"}}) };
        QVector<Device> delB={ DV("NovaDelay","Eco",{{"Tiempo","1/4"},{"Realim.","38%"},{"Filtro","4 kHz"},{"Mezcla","100%"}}) };
        auto toRack=[tabs](std::function<void()> show){ return [tabs,show]{ show(); if(tabs) tabs->setCurrentIndex(0); }; };
        QColor cols[]={QColor(0x9a,0x9a,0x9a),QColor(0xc8,0x9a,0x1e),QColor(0xe2,0x4a,0x3b),QColor(0xe2,0x4a,0x3b),QColor(0xb0,0xb0,0xb0)};
        int n = g_engine? nova_track_count(g_engine):0;
        int retAidx=-1, retBidx=-1;
        for(int i=0;i<n;i++){ QString nm=QString::fromUtf8(nova_track_name(g_engine,i)).toLower();
            if(nm.startsWith("retorno")){ if(retAidx<0) retAidx=i; else if(retBidx<0) retBidx=i; } }
        // Grupos (buses) del proyecto
        QVector<NovaGroupInfo> groups = novaGroupList();
        // --- pertenencia a grupos (para resolver el destino automático de cada pista) ---
        QVector<int> parentGrp(P?P->tracks.size():0,-1), gbusOf(P?P->tracks.size():0,-1);
        if(P){ struct GS{int gi,end;}; QVector<GS> st; int g=0;
            for(int i=0;i<P->tracks.size();++i){ while(!st.isEmpty()&&i>=st.last().end) st.removeLast();
                parentGrp[i]= st.isEmpty()?-1:st.last().gi;
                if(P->tracks[i].isGroup){ gbusOf[i]=g++; int cc=P->tracks[i].childCount; st.push_back({i,i+1+(cc>0?cc:0)}); } } }
        // modelo-idx de la n-ésima pista de motor (saltando grupos)
        auto modelIdxOfEng=[&](int engIdx)->int{ if(!P) return -1; int e=0; for(int k=0;k<P->tracks.size();++k){ if(P->tracks[k].isGroup) continue; if(e==engIdx) return k; e++; } return -1; };
        int col=0;
        for(int i=0;i<n;i++){
            QString nm = QString::fromUtf8(nova_track_name(g_engine,i));
            if(nm.toLower().startsWith("retorno")) continue;   // retornos al final
            int mi=modelIdxOfEng(i);
            // destinos REALES de esta pista (Master + retornos + grupos + otras pistas), estilo Ableton
            QVector<QPair<QString,int>> tgts = novaRoutingTargets(mi);
            QStringList outTargets; QVector<int> outCodes;
            for(const auto& tg: tgts){ outTargets<<tg.first; outCodes<<tg.second; }
            // destino EFECTIVO actual
            int code=0; if(mi>=0){ int ot=P->tracks[mi].outTarget;
                if(ot<0){ int pg=parentGrp[mi]; code=(pg>=0&&gbusOf[pg]>=0)?10+gbusOf[pg]:0; } else code=ot; }
            int curIdx=outCodes.indexOf(code); if(curIdx<0) curIdx=0;
            QString inFrom = (mi>=0)? novaRouteSourceName(mi) : QString();
            ChannelStrip *cs=new ChannelStrip(nm, cols[(col++)%5], i, false, 2+i, false, nullptr, outTargets, curIdx, outCodes, inFrom, mi);
            cs->onSelectDev=toRack([nm]{ if(DevicesView::instance) DevicesView::instance->showByName(nm); });
            h->addWidget(cs);
        }
        // --- TIRAS DE GRUPO (buses): su propio fader, pan y mute ---
        for(const NovaGroupInfo& gi: groups){ h->addWidget(new GroupStrip(gi)); }
        // pistas de retorno (Return A = Reverb, Return B = Delay), conectadas a su índice de motor
        ChannelStrip *ra=new ChannelStrip("Retorno A", QColor(0x5a,0x9a,0xd0), retAidx, false, 0, true);
        ra->onSelectDev=toRack([revA]{ if(DevicesView::instance) DevicesView::instance->showDevices("Retorno A",revA); });
        ChannelStrip *rb=new ChannelStrip("Retorno B", QColor(0x5a,0x9a,0xd0), retBidx, false, 0, true);
        rb->onSelectDev=toRack([delB]{ if(DevicesView::instance) DevicesView::instance->showDevices("Retorno B",delB); });
        h->addWidget(ra); h->addWidget(rb);
        h->addWidget(new ChannelStrip("Master", QColor(0xe8,0xb2,0x00), -1, true));
        h->addStretch();
    }
};

// ---------------------------------------------------------------------------
// Vista de Sesion (Lanzador) estilo Ableton: rejilla de clips
// ---------------------------------------------------------------------------
class SessionView : public QWidget {
    const Project *P;
public:
    inline static SessionView* instance=nullptr;   // para repintado en vivo desde el editor
private:
    int colW=130, hdrH=26, slotH=34, x0=10, y0=10, scenes=6;
    QHash<int,int> playingOf;                 // pista -> escena en reproduccion (-1 si ninguna)
    struct Cell{ bool filled=false; QString name; QColor color=QColor(0x3a,0x9a,0xd0);
                 QVector<float> pcm; int pcmCh=2; double lenBeat=4;
                 int faMode=0; double faBars=0; };   // Follow Action: 0=off,1=siguiente,2=parar · tras faBars compases
    QHash<int,Cell> cells;                     // clips de sesion, clave = track*1000+scene
    QHash<int,double> playStartBeat;           // pista -> beat en que empezó el clip actual (para Follow Actions)
    QHash<int,int> pending;                    // pista -> escena pendiente de lanzar (cuantizado)
    double pendingAtBeat=-1;                   // beat al que se cometen los lanzamientos pendientes
    double lastLaunchBeat=0;                   // beat anterior (para detectar la vuelta del reloj)
    QTimer launchTimer;
    static int K(int i,int s){ return i*1000+s; }
    bool filledAt(int i,int s) const { return cells.value(K(i,s)).filled; }
    int slotRowAt(int y) const { for(int s=0;s<scenes;s++){ int yy=y0+hdrH+4+s*(slotH+3); if(y>=yy&&y<yy+slotH) return s; } return -1; }
    int colAt(int x) const { int c=(x-x0)/colW; return (c>=0&&c<P->tracks.size())?c:-1; }
    bool inSceneCol(int x) const { int xs=x0+P->tracks.size()*colW; return x>=xs && x<xs+colW-6; }
    int stopRowY() const { return y0+hdrH+4+scenes*(slotH+3); }
    // lanzar (cuantizado si procede): si suena y hay cuantización, encola hasta el próximo límite.
    void launch(int i,int s){
        double q=novaLaunchQuant();
        if(q>0 && novaPlaying()){ pending[i]=s;
            double now=novaSongBeat(); pendingAtBeat=(std::floor(now/q)+1.0)*q;   // próximo límite de rejilla
            novaStatus(QString("Clip en cola (lanza en el pulso %1)").arg(pendingAtBeat,0,'f',1)); update(); }
        else { playingOf[i]=s; playStartBeat[i]=novaSongBeat(); novaStatus("Clip lanzado"); syncSessionAudio(); update(); }
    }
    void commitPending(){ double now=novaSongBeat();
        for(auto it=pending.begin();it!=pending.end();++it){ playingOf[it.key()]=it.value(); playStartBeat[it.key()]=now; }
        pending.clear(); pendingAtBeat=-1; syncSessionAudio(); update(); }
    // --- FOLLOW ACTIONS (como Ableton): tras N compases, el clip lanza el siguiente o se para ---
    void checkFollowActions(double b){
        if(!novaPlaying()) return;
        int tsNum = P? P->tsNum : 4;   // compás (beats por compás)
        QVector<int> toNext, toStop;
        for(auto it=playingOf.begin(); it!=playingOf.end(); ++it){ int i=it.key(), s=it.value();
            const Cell& c=cells.value(K(i,s)); if(!c.filled || c.faMode==0 || c.faBars<=0) continue;
            double startB = playStartBeat.value(i, b);
            if(b - startB >= c.faBars*tsNum - 1e-6){
                if(c.faMode==1) toNext.push_back(i); else if(c.faMode==2) toStop.push_back(i);
            }
        }
        for(int i: toStop){ playingOf.remove(i); playStartBeat.remove(i); }
        for(int i: toNext){ int cur=playingOf.value(i,-1); int ns=-1;
            for(int k=1;k<=scenes;k++){ int cand=(cur+k)%scenes; if(filledAt(i,cand)){ ns=cand; break; } }
            if(ns>=0){ playingOf[i]=ns; playStartBeat[i]=b; } else { playingOf.remove(i); playStartBeat.remove(i); }
        }
        if(!toNext.isEmpty()||!toStop.isEmpty()){ syncSessionAudio(); update(); }
    }
    // reconstruye el mapa de audio de sesión del motor a partir de lo que suena, y pide reconstruir
    void syncSessionAudio(){
        novaSessionCells().clear();
        for(auto it=playingOf.begin(); it!=playingOf.end(); ++it){
            const Cell& c=cells.value(K(it.key(),it.value()));
            if(c.filled && !c.pcm.isEmpty()){ SessAudio sa; sa.pcm=c.pcm; sa.ch=c.pcmCh; sa.lenBeat=c.lenBeat; novaSessionCells()[it.key()]=sa; } }
        if(onSessionChanged) onSessionChanged();
    }
    void loadCellAudio(int i,int s){
        if(i<0||i>=P->tracks.size()) return; const Track& t=P->tracks[i];
        const QVector<float>* src=nullptr; int ch=2; double lb=4;
        if(t.hasTakes && !t.takes.isEmpty() && !t.takes.last().pcm.isEmpty()){ src=&t.takes.last().pcm; ch=t.takes.last().pcmCh; lb=qMax(1.0,t.takes.last().lenBeat); }
        else for(const Clip&c:t.clips) if(!c.pcm.isEmpty()){ src=&c.pcm; ch=c.pcmCh; lb=qMax(1.0,c.lenBeat); break; }
        if(!src){ novaStatus("La pista no tiene audio (graba o importa primero en el arreglo)"); return; }
        Cell& c=cells[K(i,s)]; c.pcm=*src; c.pcmCh=ch; c.lenBeat=lb;
        novaStatus(QString("Audio cargado en el clip de sesión (%1 pulsos)").arg(lb,0,'f',1));
    }
public:
    std::function<void()> onSessionChanged;    // al cambiar lo que suena en sesión (reconstruir motor)
    SessionView(const Project *p, QWidget *parent=nullptr): QWidget(parent), P(p){
        instance=this;
        connect(&launchTimer,&QTimer::timeout,[this]{
            double b=novaSongBeat();
            if(pendingAtBeat>=0){
                if(!novaPlaying()) commitPending();                       // si se paró, lanza ya
                else if(b>=pendingAtBeat-1e-3) commitPending();           // llegó al límite de rejilla
                else if(b < lastLaunchBeat-0.5) commitPending();          // el reloj dio la vuelta (bucle): lanzar
            }
            checkFollowActions(b);   // Follow Actions: lanzar siguiente / parar tras N compases
            lastLaunchBeat=b;
        });
        launchTimer.start(25);
    }
    void mousePressEvent(QMouseEvent*e) override {
        int ys=stopRowY();
        // columna de escenas (derecha): lanzar o detener todo
        if(inSceneCol(e->x())){
            if(e->button()==Qt::RightButton){ int s=slotRowAt(e->y());
                QMenu m; QAction*ins=m.addAction("Insertar escena"); m.addAction("Capturar e insertar escena");
                m.addAction("Duplicar escena"); m.addAction("Renombrar escena"); QAction*del=m.addAction("Borrar escena");
                QAction*a=m.exec(e->globalPos());
                if(a==ins && scenes<16){ scenes++; updateGeometry(); update(); }
                else if(a==del && scenes>1){ scenes--; updateGeometry(); update(); } return; }
            if(e->y()>=ys && e->y()<ys+20){ playingOf.clear(); pending.clear(); pendingAtBeat=-1; syncSessionAudio(); update(); return; }   // detener todo
            int s=slotRowAt(e->y()); if(s>=0){ for(int i=0;i<P->tracks.size();++i) if(filledAt(i,s)) launch(i,s); } return; // lanzar escena
        }
        int i=colAt(e->x()); if(i<0) return;
        if(e->y()>=ys && e->y()<ys+20){ playingOf.remove(i); pending.remove(i); syncSessionAudio(); update(); return; }   // fila Detener pista
        int s=slotRowAt(e->y()); if(s<0) return;
        if(e->button()==Qt::RightButton){ slotMenu(i,s,e->globalPos()); return; }
        if(filledAt(i,s)) launch(i,s);                       // lanzar clip (cuantizado)
        else { playingOf.remove(i); pending.remove(i); syncSessionAudio(); update(); }   // slot vacio -> detener pista
    }
    void mouseDoubleClickEvent(QMouseEvent*e) override {
        int i=colAt(e->x()); if(i<0) return; int s=slotRowAt(e->y()); if(s<0) return;
        if(!filledAt(i,s)){ Cell c; c.filled=true; c.name=QString("Clip %1.%2").arg(i+1).arg(s+1);
            if(i<P->tracks.size()) c.color=P->tracks[i].edge;
            cells[K(i,s)]=c; novaStatus("Clip de sesión creado (doble clic)"); update(); }
    }
    void slotMenu(int i,int s,QPoint gp){
        bool f=filledAt(i,s);
        QMenu m; QAction*lau=m.addAction(f?"Lanzar":"Crear clip"); QAction*stp=f?m.addAction("Detener"):nullptr;
        QAction*aud=f?m.addAction("Cargar audio de la pista"):nullptr;
        m.addSeparator();
        QAction*ren=f?m.addAction("Renombrar clip..."):nullptr; QAction*col=f?m.addAction("Color..."):nullptr;
        QAction*del=f?m.addAction("Borrar clip"):nullptr;
        // --- Follow Action (acción de seguimiento, como Ableton) ---
        QAction *faOff=nullptr,*faN1=nullptr,*faN2=nullptr,*faN4=nullptr,*faStop=nullptr;
        if(f){ m.addSeparator(); QMenu* fm=m.addMenu("Follow Action (acci\u00F3n de seguimiento)");
            const Cell& cc=cells[K(i,s)];
            auto mk=[&](QMenu*mn,const QString&t,bool on){ QAction*x=mn->addAction(t); x->setCheckable(true); x->setChecked(on); return x; };
            faOff =mk(fm,"Ninguna", cc.faMode==0);
            fm->addSeparator();
            faN1  =mk(fm,"Siguiente clip tras 1 comp\u00E1s",  cc.faMode==1 && (int)cc.faBars==1);
            faN2  =mk(fm,"Siguiente clip tras 2 compases",   cc.faMode==1 && (int)cc.faBars==2);
            faN4  =mk(fm,"Siguiente clip tras 4 compases",   cc.faMode==1 && (int)cc.faBars==4);
            faStop=mk(fm,"Parar tras 4 compases",            cc.faMode==2 && (int)cc.faBars==4);
        }
        QAction*a=m.exec(gp); if(!a)return;
        if(faOff&&a==faOff){ cells[K(i,s)].faMode=0; cells[K(i,s)].faBars=0; update(); return; }
        if(faN1&&a==faN1){ cells[K(i,s)].faMode=1; cells[K(i,s)].faBars=1; update(); return; }
        if(faN2&&a==faN2){ cells[K(i,s)].faMode=1; cells[K(i,s)].faBars=2; update(); return; }
        if(faN4&&a==faN4){ cells[K(i,s)].faMode=1; cells[K(i,s)].faBars=4; update(); return; }
        if(faStop&&a==faStop){ cells[K(i,s)].faMode=2; cells[K(i,s)].faBars=4; update(); return; }
        if(a==lau){ if(f) launch(i,s); else { Cell c; c.filled=true; c.name=QString("Clip %1.%2").arg(i+1).arg(s+1);
            if(i<P->tracks.size()) c.color=P->tracks[i].edge; cells[K(i,s)]=c; } }
        else if(stp&&a==stp){ playingOf.remove(i); pending.remove(i); syncSessionAudio(); }
        else if(aud&&a==aud){ loadCellAudio(i,s); }
        else if(ren&&a==ren){ bool ok; QString n=QInputDialog::getText(this,"Renombrar clip","Nombre:",QLineEdit::Normal,cells[K(i,s)].name,&ok); if(ok) cells[K(i,s)].name=n; }
        else if(col&&a==col){ QColor c=QColorDialog::getColor(cells[K(i,s)].color,this,"Color del clip"); if(c.isValid()) cells[K(i,s)].color=c; }
        else if(del&&a==del){ cells.remove(K(i,s)); playingOf.remove(i); syncSessionAudio(); }
        update();
    }
    QSize sizeHint() const override { return QSize(x0+(P->tracks.size()+1)*colW+20, 440); }
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.fillRect(rect(), T_BG()); g.setRenderHint(QPainter::Antialiasing);
        const char* clipNames[]={"Intro","Estrofa","Pre","Estribillo","Puente","Outro"};
        int nt=P->tracks.size();
        for(int i=0;i<nt;i++){
            const Track&t=P->tracks[i];
            int x=x0+i*colW;
            g.fillRect(x,y0,colW-6,hdrH, novaLight()?T_HDR():QColor(0x2a,0x2a,0x2a));
            g.fillRect(x,y0,colW-6,2, t.edge);
            g.setPen(T_TEXT()); g.drawText(x+6,y0+17, t.name);
            for(int s=0;s<scenes;s++){
                int y=y0+hdrH+4+s*(slotH+3); QRectF cell(x,y,colW-6,slotH);
                bool filled=filledAt(i,s);
                if(filled){
                    const Cell& cc=cells[K(i,s)]; QColor ce=cc.color;
                    bool playing = playingOf.value(i,-1)==s;
                    bool queued  = pending.value(i,-1)==s;
                    g.setPen(Qt::NoPen); g.setBrush(playing? ce.darker(115): ce.darker(160)); g.drawRoundedRect(cell,4,4);
                    QColor border = queued? QColor(0xe8,0xb2,0x00) : (playing?QColor(0x9a,0xf0,0x6a):ce);
                    g.setPen(QPen(border, (playing||queued)?2:1, queued?Qt::DashLine:Qt::SolidLine)); g.setBrush(Qt::NoBrush); g.drawRoundedRect(cell,4,4);
                    if(playing){ g.setBrush(QColor(0x9a,0xf0,0x6a)); g.drawRect(x+8,y+slotH/2-5,10,10); }  // en reproduccion: stop
                    else { g.setBrush(ce); QPolygon tri; tri<<QPoint(x+8,y+9)<<QPoint(x+8,y+slotH-9)<<QPoint(x+17,y+slotH/2); g.drawPolygon(tri); }
                    g.setBrush(Qt::NoBrush);
                    g.setPen(QColor(0xf2,0xf2,0xf2)); g.drawText(x+23,y+slotH/2+4, cc.name.isEmpty()?clipNames[s%6]:cc.name);
                    if(cc.faMode>0){   // indicador de Follow Action (esquina derecha)
                        g.setPen(QColor(0xe8,0xb2,0x00));
                        g.drawText(QRectF(x+colW-28,y,20,slotH), Qt::AlignRight|Qt::AlignVCenter, cc.faMode==2?"\u25A0":"\u21AA"); }
                } else {
                    g.setPen(QColor(novaLight()?0x80:0x33,novaLight()?0x80:0x33,novaLight()?0x86:0x33));
                    g.setBrush(Qt::NoBrush); g.drawRoundedRect(cell,4,4);
                    g.setPen(T_TEXTDIM()); g.drawRect(x+8,y+slotH/2-5,10,10);   // stop
                }
            }
            int ys=y0+hdrH+4+scenes*(slotH+3);
            g.setPen(Qt::NoPen); g.setBrush(novaLight()?T_HDR().darker(108):QColor(0x22,0x22,0x22)); g.drawRoundedRect(QRectF(x,ys,colW-6,20),3,3);
            g.setPen(T_TEXTDIM()); g.drawText(x+6,ys+15,"\u25A0 Detener");
        }
        // columna Master / Escenas
        int xs=x0+nt*colW;
        g.setPen(QColor(0xe8,0xb2,0x00)); QFont bf=g.font(); bf.setBold(true); g.setFont(bf);
        g.drawText(xs+6,y0+17,"Master"); g.setFont(QFont());
        for(int s=0;s<scenes;s++){
            int y=y0+hdrH+4+s*(slotH+3); QRectF cell(xs,y,colW-6,slotH);
            g.setPen(Qt::NoPen); g.setBrush(novaLight()?QColor(0xbe,0xb6,0x7a):QColor(0x26,0x26,0x1a)); g.drawRoundedRect(cell,4,4);
            g.setBrush(QColor(0xe8,0xb2,0x00)); QPolygon tri; tri<<QPoint(xs+8,y+9)<<QPoint(xs+8,y+slotH-9)<<QPoint(xs+17,y+slotH/2);
            g.drawPolygon(tri); g.setBrush(Qt::NoBrush);
            g.setPen(T_TEXT()); g.drawText(xs+23,y+slotH/2+4, QString("Escena %1").arg(s+1));
        }
        int ys=y0+hdrH+4+scenes*(slotH+3);
        g.setPen(Qt::NoPen); g.setBrush(QColor(0xe8,0xb2,0x00)); g.drawRoundedRect(QRectF(xs,ys,colW-6,20),3,3);
        g.setPen(QColor(0x1a,0x1a,0x1a)); g.drawText(xs+6,ys+15,"\u25A0 Detener todo");
    }
};

// ---------------------------------------------------------------------------
// Piano Roll (editor MIDI)
// ---------------------------------------------------------------------------
class PianoRoll : public QWidget {
    struct N{ int pitch; double start,len; int vel=100; bool sel=false; double prob=1.0; float bend=0; }; // bend = MPE (semitonos)
    QVector<N> notes;
    bool boxing=false; QPoint bx0,bx1;   /* marco de seleccion (Ctrl+arrastrar) */
    int keyW=52, lo=24, hi=96;     /* C1..B6: teclado completo que llena el panel y se desplaza */
    double pxPerBeat=48;
    int rz=-1;                      /* nota en redimension */
    int mv=-1; double grabOff=0;    /* nota en movimiento + desfase de agarre (beats) */
    int vd=-1; int vdY0=0, vdV0=0;  /* nota en ajuste de velocidad (Alt+arrastrar) */
    int pd=-1; int pdY0=0; double pdP0=1.0; /* nota en ajuste de probabilidad (herramienta Prob) */
    bool painting=false; double lastPaintStart=-1; int lastPaintPitch=-999; /* lapiz: pintar notas al arrastrar */
    double m_clipStart=0;           /* beat de inicio del clip en la canción (para mapear el loop al transporte) */
    double m_clipLen=4;             /* longitud del clip en beats (extensión total; tope de las asas) */
    bool   loopOn=false, loopDrag=false;   /* loop en el piano roll, igual que el editor de audio */
    double loopA=0, loopB=4;        /* región de loop en beats relativos al clip (por defecto = todo el clip) */
    int    dragLoopEdge=0;          /* 1=arrastrando asa A (izq), 2=asa B (der) — redimensiona el tramo */
    bool   loopMove=false;          /* arrastrando el CUERPO del brace: mueve todo el tramo (como Ableton) */
    double loopMoveGrab=0;          /* desfase (beats) entre el cursor y loopA al empezar a mover el brace */
    static const int LOOP_GRAB=12;  /* tolerancia en px para agarrar un asa de loop (como el editor de audio) */
    static const int BRACE_H=9;     /* alto del brace de loop en la regla (como el corchete de Ableton) */
    int noteH() const { return 12; }
    int rows() const { return hi-lo; }
    static const int RULER=18;   // franja superior: regla de tiempo (compases/tiempos), como el editor de audio
    int pitchY(int pit) const { return RULER + (hi-pit)*noteH(); }
    int yToPitch(int y) const { return hi - ((y-RULER)/noteH()); }   // inverso (cuenta la regla)
public:
    inline static PianoRoll* active=nullptr;   // el piano roll en uso (para exportar MIDI)
    inline static bool eraseMode=false;         // herramienta Borrar (clic izq. borra)
    inline static bool pencilMode=false;        // herramienta Lapiz (arrastrar pinta notas en la rejilla)
    inline static bool probMode=false;          // herramienta Probabilidad (arrastrar en una nota ajusta su chance)
    inline static double gridBeats=0.25;        // rejilla de encaje del piano roll (1/16 por defecto)
    inline static int defVel=100;               // velocidad por defecto de notas nuevas
    double snapStart(double s) const { if(gridBeats<=0) return qMax(0.0,s); return qMax(0.0,qRound(s/gridBeats)*gridBeats); }
    PianoRoll(QWidget*p=nullptr):QWidget(p){
        active=this; setFocusPolicy(Qt::StrongFocus); setMouseTracking(true);
        // repinta durante la reproducción para que el cabezal (línea de tiempo) avance
        QTimer* t=new QTimer(this); QObject::connect(t,&QTimer::timeout,[this]{ if(g_engine && nova_is_playing(g_engine)) update(); });
        t->start(33);
    }
    // Carga las notas del clip ligado (piano roll <-> clip). Vacío = lienzo en blanco.
    void loadFrom(Clip* c){
        notes.clear();
        m_clipStart = c? c->startBeat : 0.0;   // posición del clip en la canción (para el loop)
        if(c){ for(const ClipNote& m : c->notes){ N n; n.pitch=m.pitch; n.start=m.start; n.len=m.len; n.vel=m.vel; n.bend=m.bend; notes.push_back(n); } }
        // Extensión total mostrada (tope de las asas): el mayor de la longitud del clip y el final
        // de la última nota, para que el editor muestre todo el patrón aunque el clip esté en bucle.
        double maxEnd=0; for(const N&n:notes) maxEnd=qMax(maxEnd,n.start+n.len);
        m_clipLen = qMax(qMax(0.25, c?c->lenBeat:4.0), maxEnd);
        // Restaura el tramo de loop guardado en el clip (en BEATS). Si no hay ninguno guardado, las
        // DOS asas salen en los EXTREMOS: una en el principio (se tira hacia la derecha) y otra en el
        // final (se tira hacia la izquierda); la franja del medio es el tramo de bucle.
        if(c && c->loopA>=0 && c->loopB>c->loopA){ loopA=c->loopA; loopB=c->loopB; }
        else { loopA=0.0; loopB=m_clipLen; }
        loopOn = c? c->loopOn : false;
        registerEditorFns();   // al abrir un clip MIDI, el editor MIDI reclama los botones Loop/Recortar de la barra
        applyWidth(); fitToView();   // encaja el clip COMPLETO en el ancho visible al abrirlo
        update(); scrollToContent();
    }
    // Reclama los botones de la barra del editor (Loop / Recortar al tramo / Loop todo) para el
    // editor MIDI, igual que hace el editor de audio. Así esos botones actúan sobre el clip MIDI.
    void registerEditorFns(){
        novaEditorLoopFn()   = [this]{ toggleLoop(); };
        novaEditorCropFn()   = [this]{ cropToLoop(); };
        novaEditorLoopAllFn()= [this]{ loopA=0.0; loopB=m_clipLen; persistLoopToClip(); applyLoopToTransport(); update();
            novaStatus("Tramo = todo el clip \u00B7 arrastra las asas (izq/der) para elegir el bucle"); };
    }
    // Guarda el tramo [loopA,loopB] en el clip (en BEATS) y la unidad de bucle (su longitud).
    void persistLoopToClip(){
        if(Clip* c=novaMidiClip()){
            if(loopB>loopA){ c->loopA=loopA; c->loopB=loopB; c->loopUnitBeats=loopB-loopA; }
            else { c->loopA=c->loopB=-1; }
            c->loopOn=loopOn;
        }
    }
    // Botón LOOP (estilo Ableton, según pidió el usuario):
    //  1) El clip se RECORTA/CONSOLIDA a la franja elegida con las asas (se queda solo ese tramo).
    //  2) Ese tramo pasa a ser la UNIDAD de bucle del clip: arrastrando el BORDE DERECHO DEL CLIP en
    //     el arreglo hacia la derecha, la secuencia se repite hasta donde quieras.
    //  3) El transporte reproduce ese tramo en bucle en el mezclador.
    // Volver a pulsar Loop lo desactiva (deja de repetir y de hacer bucle en el transporte).
    void toggleLoop(){
        if(!g_engine){ novaStatus("No hay motor de audio"); return; }
        Clip* c=novaMidiClip();
        if(!c){ novaStatus("Selecciona un clip MIDI"); return; }
        if(loopOn){                       // ya estaba en bucle: desactivar
            loopOn=false; c->loopOn=false; nova_set_loop(g_engine,0,0,0); novaClipEdited();
            novaStatus("Bucle MIDI OFF \u00B7 el clip deja de repetirse"); update(); return;
        }
        if(!(loopB>loopA)){ loopA=0; loopB=qMax(0.25,m_clipLen); }
        double a=qBound(0.0,loopA,m_clipLen), b=qBound(0.0,loopB,m_clipLen);
        if(b-a<0.0625){ novaStatus("Ajusta las asas: la franja del bucle es demasiado corta"); return; }
        double unit=b-a;
        // CONSOLIDAR (sin recortar): el tramo [a,b] pasa a ser la UNIDAD de bucle y el clip se ajusta
        // a esa longitud, PERO NO se borra ninguna nota (las de fuera del tramo se conservan en el clip).
        c->lenBeat   = unit;                 // consolida la longitud del clip al tramo
        c->loopOn=true; c->loopA=a; c->loopB=b; c->loopUnitBeats=unit; c->fitStretch=false;
        m_clipLen=qMax(unit,m_clipLen); loopA=a; loopB=b; loopOn=true;   // el editor conserva todas las notas
        novaClipEdited();   // reconstruye el motor: el tramo repite al arrastrar el borde del clip
        // Transporte en bucle sobre la unidad (lo que suena del clip empieza en su inicio).
        nova_set_loop(g_engine, m_clipStart, m_clipStart+unit, 1);
        nova_set_pos_beat(g_engine, m_clipStart);
        update();
        novaStatus(QString("Bucle MIDI ON \u00B7 unidad %1 pulsos (sin borrar notas) \u00B7 arrastra el BORDE DERECHO del clip en el arreglo para repetirlo").arg(unit,0,'f',2));
    }
    // RECORTE REAL: deja el clip solo con el tramo [loopA,loopB]. Conserva las notas de ese tramo
    // (desplazadas a 0), ajusta la longitud del clip y limpia el loop. Igual que "Recortar" en audio.
    void cropToLoop(){
        Clip* c=novaMidiClip();
        if(!c){ novaStatus("Selecciona un clip MIDI"); return; }
        double L=qMax(0.25,m_clipLen);
        if(!(loopB>loopA) || (loopA<=1e-4 && loopB>=L-1e-4)){
            novaStatus("Ajusta las asas (izq/der) antes de recortar"); return; }
        double a=qBound(0.0,loopA,L), b=qBound(0.0,loopB,L);
        if(b-a<0.0625){ novaStatus("Tramo demasiado corto"); return; }
        QVector<N> kept;
        for(const N& n : notes){
            double s=n.start, e=n.start+n.len;
            if(e<=a || s>=b) continue;                     // nota fuera del tramo: se descarta
            N d=n; d.start=qMax(0.0, s-a);                 // desplaza el tramo a 0
            double end=qMin(e,b)-a; d.len=qMax(0.03, end-d.start);  // recorta a los bordes del tramo
            kept.push_back(d);
        }
        notes=kept;
        c->lenBeat=qMax(0.25,b-a);
        c->loopA=c->loopB=-1; c->loopOn=false;             // el recorte ya es el contenido: loop limpio
        m_clipLen=c->lenBeat; loopA=0; loopB=m_clipLen; loopOn=false;
        persist();                                          // guarda notas + reconstruye motor (suenan)
        update(); scrollToContent();
        novaStatus(QString("Clip MIDI recortado al tramo \u00B7 nueva longitud %1 pulsos").arg(c->lenBeat,0,'f',2));
    }
    // Centra el desplazamiento vertical en las notas (o en C3 si está vacío) al abrir.
    void scrollToContent(){
        QWidget* w=parentWidget();
        while(w && !qobject_cast<QAbstractScrollArea*>(w)) w=w->parentWidget();
        QAbstractScrollArea* sa=qobject_cast<QAbstractScrollArea*>(w);
        if(!sa) return;
        int center=48; // C3 por defecto
        if(!notes.isEmpty()){ long s=0; for(const N&n:notes) s+=n.pitch; center=int(s/notes.size()); }
        int y=pitchY(center)+noteH()/2;
        int vh=sa->viewport()->height();
        sa->verticalScrollBar()->setValue(qMax(0, y - vh/2));
    }
    void showEvent(QShowEvent*e) override { QWidget::showEvent(e); registerEditorFns(); applyWidth(); fitToView(); scrollToContent();
        applyLoopToTransport(); }   // al abrir el editor, activa el bucle del tramo si lo hay
    void hideEvent(QHideEvent*e) override { QWidget::hideEvent(e);
        if(g_engine) nova_set_loop(g_engine,0,0,0); }   // al salir del editor, no dejar el bucle del tramo afectando al arreglo
    // ENCAJAR EL CLIP a su contenido: ajusta la longitud del clip (lenBeat) al final de la última
    // nota, redondeado al compás (mínimo 1 compás). Si el clip era más corto que sus notas, crece
    // para contenerlas; si era más largo, se encoge. Luego encaja la vista al clip completo.
    void fitClipToContent(){
        double maxEnd=0; for(const N&n:notes) maxEnd=qMax(maxEnd, n.start+n.len);
        if(maxEnd<=0) maxEnd=4.0;
        double bars=qMax(1.0, std::ceil(maxEnd/4.0 - 1e-6));   // redondea al compás
        double newLen=bars*4.0;
        if(Clip* c=novaMidiClip()){
            c->lenBeat=newLen;
            if(c->loopOn && c->loopB>newLen){ c->loopB=newLen; }   // el tramo no se sale del clip
        }
        m_clipLen=newLen;
        if(loopB>newLen) loopB=newLen;
        novaClipEdited();        // actualiza el clip en el arreglo y reconstruye el motor
        fitToView();             // y encaja la vista al clip ya ajustado
        novaStatus(QString("Clip encajado a su contenido: %1 pulsos (%2 compases)").arg(newLen,0,'f',0).arg((int)bars));
    }
    // Acciones expuestas a los botones de la barra del piano roll (encajar / zoom).
    void doFit(){ fitClipToContent(); }          // botón "Encajar": ajusta el CLIP a su contenido
    void doFitView(){ fitToView(); }             // solo encaja la VISTA (al cambiar de pestaña)
    int viewportCenterX(){ QScrollArea* sa=scrollArea(); if(!sa) return width()/2;
        return sa->horizontalScrollBar()->value() + sa->viewport()->width()/2; }
    void zoomInCenter(){ zoomAt(1.25, viewportCenterX()); }
    void zoomOutCenter(){ zoomAt(1.0/1.25, viewportCenterX()); }
    // Rango vertical (en coords del widget) de lo que se VE ahora mismo en el editor, para que las
    // asas del bucle se dibujen a lo alto de lo visible aunque el teclado sea más alto que la ventana.
    void visibleYBand(int& y0, int& y1) const {
        y0=RULER; y1=RULER+rows()*noteH();
        QWidget* w=parentWidget();
        while(w && !qobject_cast<const QAbstractScrollArea*>(w)) w=w->parentWidget();
        if(const QAbstractScrollArea* sa=qobject_cast<const QAbstractScrollArea*>(w)){
            int sy=sa->verticalScrollBar()->value(); int vh=sa->viewport()->height();
            y0=qMax(RULER, sy); y1=qMin(RULER+rows()*noteH(), sy+vh);
        }
    }
    // Aplica el loop del piano roll al transporte (mapea beats del clip a beats de canción).
    void applyLoopToTransport(){
        if(!g_engine) return;
        // Un TRAMO seleccionado con las asas (aunque no esté "consolidado") hace que el transporte
        // recorra SOLO esa zona: la línea de tiempo del editor corre solo en el loop, no desde el
        // principio. Solo se desactiva el bucle cuando el tramo es TODO el clip.
        bool subRegion = (loopB>loopA) && (loopA>1e-4 || loopB < m_clipLen-1e-4);
        if(loopOn || subRegion) nova_set_loop(g_engine, m_clipStart+loopA, m_clipStart+loopB, 1);
        else nova_set_loop(g_engine, 0, 0, 0);
    }
    // Sitúa el cabezal al inicio del tramo para que la reproducción arranque dentro del loop.
    void moveHeadToLoopStart(){
        if(!g_engine) return;
        if((loopB>loopA) && (loopA>1e-4 || loopB < m_clipLen-1e-4)){
            double pos=nova_get_pos_beat(g_engine);
            if(pos < m_clipStart+loopA-1e-6 || pos > m_clipStart+loopB+1e-6)
                nova_set_pos_beat(g_engine, m_clipStart+loopA);
        }
    }
    // Guarda las notas en el clip ligado y reconstruye el motor (para que SUENEN).
    void persist(){
        Clip* c=novaMidiClip(); if(!c) return;
        c->notes.clear();
        for(const N& n : notes){ ClipNote m; m.pitch=n.pitch; m.start=n.start; m.len=n.len; m.vel=n.vel; m.bend=n.bend; c->notes.push_back(m); }
        novaClipEdited();   // reconstruye el motor: las notas pasan a oírse
    }
    void keyPressEvent(QKeyEvent*e) override {
        bool s=anySel();
        int k=e->key(); Qt::KeyboardModifiers m=e->modifiers();
        // Deshacer/Rehacer son del arreglo: dejarlos pasar al atajo global (no quedárselos).
        if((m&Qt::ControlModifier) && (k==Qt::Key_Z || k==Qt::Key_Y)){ e->ignore(); return; }
        if(k==Qt::Key_Delete || k==Qt::Key_Backspace){ for(int i=notes.size()-1;i>=0;--i) if(notes[i].sel) notes.remove(i); update(); persist(); return; }
        if((m&Qt::ControlModifier) && k==Qt::Key_A){ for(N&n:notes) n.sel=true; update(); return; }
        if((m&Qt::ControlModifier) && k==Qt::Key_D){            // duplicar seleccion a continuacion
            double a=1e9,b=0; for(const N&n:notes) if(n.sel){ a=qMin(a,n.start); b=qMax(b,n.start+n.len); }
            if(b>a){ double sh=b-a; QVector<N> cp; for(N&n:notes){ if(n.sel){ N d=n; d.start+=sh; cp.append(d); n.sel=false; } }
                for(N&d:cp) notes.append(d); update(); persist(); } return; }
        if(k==Qt::Key_Up){   int d=(m&Qt::ShiftModifier)?12:1; for(N&n:notes) if(!s||n.sel) n.pitch=qBound(0,n.pitch+d,127); update(); persist(); return; }
        if(k==Qt::Key_Down){ int d=(m&Qt::ShiftModifier)?12:1; for(N&n:notes) if(!s||n.sel) n.pitch=qBound(0,n.pitch-d,127); update(); persist(); return; }
        if(k==Qt::Key_Left){  for(N&n:notes) if(!s||n.sel) n.start=qMax(0.0,n.start-0.25); update(); persist(); return; }
        if(k==Qt::Key_Right){ for(N&n:notes) if(!s||n.sel) n.start+=0.25; update(); persist(); return; }
        QWidget::keyPressEvent(e);
    }
    QVector<MidiOut::Note> exportNotes() const {
        QVector<MidiOut::Note> r;
        for(const N&n:notes) r.push_back({n.pitch,n.start,n.len,100});
        return r;
    }
    // Carga notas capturadas de la entrada MIDI (beats). replace=true limpia las anteriores.
    struct CapNote{ int pitch; double startBeat, lenBeat; int vel; float bend=0; };
    void loadCaptured(const QVector<CapNote>& cn, bool replace){
        if(replace) notes.clear();
        int lo2=127, hi2=0;
        for(const CapNote&c:cn){ N n{qBound(0,c.pitch,127), qMax(0.0,c.startBeat), qMax(0.0625,c.lenBeat), qBound(1,c.vel,127)};
            n.bend=c.bend; notes.push_back(n);
            lo2=qMin(lo2,c.pitch); hi2=qMax(hi2,c.pitch); }
        if(!cn.isEmpty()){ lo=qBound(0,lo2-2,120); hi=qBound(lo+6,hi2+3,127); }   // encuadrar el rango visible
        update();
    }
    // --- accesores para el carril de velocidad ---
    struct Bar{ double start,len; int vel; };
    QVector<Bar> bars() const { QVector<Bar> r; for(const N&n:notes) r.push_back({n.start,n.len,n.vel}); return r; }
    int keyWidth() const { return keyW; }
    double ppb() const { return pxPerBeat; }
    // fija la velocidad de la nota cuyo inicio esta mas cerca de 'beat'
    void setVelNear(double beat,int vel){ int best=-1; double bd=0.4;
        for(int i=0;i<notes.size();++i){ double d=qAbs(notes[i].start-beat); if(d<bd){bd=d;best=i;} }
        if(best>=0){ notes[best].vel=qBound(1,vel,127); update(); } }
    // herramientas MIDI (como Ableton). Operan sobre la SELECCION si la hay, si no sobre todo.
    bool anySel() const { for(const N&n:notes) if(n.sel) return true; return false; }
    void transpose(int semis){ bool s=anySel(); for(N&n:notes) if(!s||n.sel) n.pitch=qBound(0,n.pitch+semis,127); update();
        novaStatus(QString("Transponer %1%2 semitonos").arg(semis>0?"+":"").arg(semis)); }
    // Cuantiza el INICIO de las notas a la rejilla elegida (gridBeats); si no hay rejilla, a 1/16.
    // Opera sobre la selección si la hay, si no sobre todas. Cuadra también el fin a la rejilla
    // dejando al menos un paso de duración.
    void quantize(){
        double gb = (gridBeats>0)? gridBeats : 0.25;
        bool s=anySel();
        for(N&n:notes) if(!s||n.sel){
            double ns=qRound(n.start/gb)*gb; if(ns<0)ns=0;
            double ne=qRound((n.start+n.len)/gb)*gb;            // cuadra el final a la rejilla
            double nl=ne-ns; if(nl<gb) nl=gb;                   // duración mínima = un paso de rejilla
            n.start=ns; n.len=nl;
        }
        update();
        novaStatus(QString("Cuantizado a la rejilla (%1 pulsos)").arg(gb,0,'f',3));
    }
    void legato(){ std::sort(notes.begin(),notes.end(),[](const N&a,const N&b){return a.start<b.start;});
        for(int i=0;i+1<notes.size();++i){ double L=notes[i+1].start-notes[i].start; if(L>0.01) notes[i].len=L; } update(); }
    void doble(){ double mx=0; for(const N&n:notes) mx=qMax(mx,n.start+n.len); int c=notes.size();
        for(int i=0;i<c;++i){ N n=notes[i]; n.start+=mx; notes.push_back(n); } update(); }
    // ---------------- MIDI Tools (estilo Live 12) ----------------
    // Generador EUCLÍDEO: reparte `pulses` golpes en `steps` pasos (Bjorklund) sobre un tono.
    void euclidean(int steps,int pulses,int pitch,double stepLen){
        if(steps<1) steps=8; pulses=qBound(0,pulses,steps); if(stepLen<=0) stepLen=gridBeats>0?gridBeats:0.25;
        // patrón de Bresenham (equivalente a Bjorklund para repartir uniforme)
        QVector<int> pat(steps,0); int bucket=0;
        for(int i=0;i<steps;++i){ bucket+=pulses; if(bucket>=steps){ bucket-=steps; pat[i]=1; } }
        double base=0; if(anySel()){ base=1e9; for(const N&n:notes) if(n.sel) base=qMin(base,n.start); if(base>1e8)base=0; }
        for(int i=0;i<steps;++i) if(pat[i]) notes.push_back({pitch,base+i*stepLen,stepLen*0.9,defVel});
        update(); novaStatus(QString("Euclídeo %1/%2 generado").arg(pulses).arg(steps)); }
    // STRUM: desplaza en el tiempo las notas que empiezan juntas (acorde), de grave a agudo.
    void strum(double spread){ if(spread==0) spread=0.03;
        // agrupa por inicio aproximado
        QVector<int> idx; for(int i=0;i<notes.size();++i) if(!anySel()||notes[i].sel) idx.push_back(i);
        std::sort(idx.begin(),idx.end(),[&](int a,int b){ if(qAbs(notes[a].start-notes[b].start)>1e-3) return notes[a].start<notes[b].start; return notes[a].pitch<notes[b].pitch; });
        for(int k=0;k<idx.size();){ int j=k; double s0=notes[idx[k]].start;
            while(j<idx.size() && qAbs(notes[idx[j]].start-s0)<1e-3) j++;
            int cnt=j-k; for(int o=0;o<cnt;++o) notes[idx[k+o]].start = s0 + o*spread;   // ya ordenado por tono
            k=j; }
        update(); novaStatus("Strum aplicado"); }
    // ORNAMENTO: añade una nota de adorno breve justo antes de cada nota (un tono arriba).
    void ornament(){ QVector<N> add; for(const N&n:notes){ if(anySel()&&!n.sel) continue;
            double gl=qMin(0.12, n.len*0.4); if(gl<=0) continue;
            N g; g.pitch=qBound(0,n.pitch+2,127); g.start=qMax(0.0,n.start-gl); g.len=gl; g.vel=qBound(1,n.vel-10,127); add.push_back(g); }
        for(const N&g:add) notes.push_back(g); update(); novaStatus(QString("%1 ornamentos añadidos").arg(add.size())); }
    // RECOMBINAR: permuta aleatoriamente los tonos entre las notas seleccionadas (mantiene el ritmo).
    void recombine(){ QVector<int> idx; for(int i=0;i<notes.size();++i) if(!anySel()||notes[i].sel) idx.push_back(i);
        if(idx.size()<2){ novaStatus("Selecciona 2+ notas para recombinar"); return; }
        QVector<int> pit; for(int i:idx) pit.push_back(notes[i].pitch);
        for(int i=pit.size()-1;i>0;--i){ int j=QRandomGenerator::global()->bounded(i+1); std::swap(pit[i],pit[j]); }
        for(int k=0;k<idx.size();++k) notes[idx[k]].pitch=pit[k];
        update(); novaStatus("Tonos recombinados"); }
    // ESTIRAR (Span): escala en el tiempo el tramo seleccionado por un factor.
    void stretchSel(double factor){ if(factor<=0) return;
        double a=1e9; for(const N&n:notes) if(!anySel()||n.sel) a=qMin(a,n.start); if(a>1e8)a=0;
        for(N&n:notes) if(!anySel()||n.sel){ n.start=a+(n.start-a)*factor; n.len*=factor; }
        update(); novaStatus(QString("Estirado x%1").arg(factor,0,'f',2)); }
    // VELOCIDAD ALEATORIA: humaniza la velocidad de las notas (±amt).
    void velRandom(int amt){ if(amt<=0)amt=20; for(N&n:notes) if(!anySel()||n.sel){
            int d=QRandomGenerator::global()->bounded(-amt,amt+1); n.vel=qBound(1,n.vel+d,127); }
        update(); novaStatus("Velocidad aleatoria aplicada"); }
    // Longitud en pulsos que debe mostrar el editor: el mayor de la longitud del clip y el final de
    // la última nota (más un pequeño margen), para que SIEMPRE se vea el clip completo.
    double contentBeats() const {
        double e=m_clipLen; for(const N&n:notes) e=qMax(e, n.start+n.len);
        e=qMax(e, loopB);
        return qMax(1.0, e);
    }
    QSize sizeHint() const override { return QSize(keyW+int(contentBeats()*pxPerBeat)+24, RULER+rows()*noteH()); }
    QScrollArea* scrollArea() const {
        QWidget* w=parentWidget(); while(w && !qobject_cast<QScrollArea*>(w)) w=w->parentWidget();
        return qobject_cast<QScrollArea*>(w);
    }
    // Reajusta el tamaño del widget a la longitud del clip (para que el scroll horizontal cubra todo).
    void applyWidth(){ resize(sizeHint()); updateGeometry(); }
    // ENCAJAR: ajusta pxPerBeat para que el clip COMPLETO quepa en el ancho visible del editor.
    void fitToView(){
        QScrollArea* sa=scrollArea(); if(!sa) return;
        int vw=sa->viewport()->width(); double cb=contentBeats();
        double pp=(vw - keyW - 16)/qMax(0.25,cb);
        pxPerBeat=qBound(2.0, pp, 400.0);
        applyWidth(); if(sa->horizontalScrollBar()) sa->horizontalScrollBar()->setValue(0);
        update();
    }
    // ZOOM horizontal manteniendo fijo el pulso que hay bajo 'anchorX' (px en coords del widget):
    // permite ampliar por la izquierda, el centro o la derecha según dónde esté el ratón.
    void zoomAt(double factor, int anchorX){
        QScrollArea* sa=scrollArea();
        int oldScroll = (sa && sa->horizontalScrollBar())? sa->horizontalScrollBar()->value() : 0;
        int viewportX = anchorX - oldScroll;                   // posición del cursor DENTRO de la ventana visible
        double beatAt=(anchorX-keyW)/pxPerBeat;                 // pulso bajo el cursor
        double np=qBound(2.0, pxPerBeat*factor, 400.0); if(np==pxPerBeat) return;
        pxPerBeat=np; applyWidth();
        if(sa && sa->horizontalScrollBar()){                    // fija ese pulso bajo el cursor tras el zoom
            int newWidgetX = keyW + int(beatAt*pxPerBeat);
            sa->horizontalScrollBar()->setValue(qMax(0, newWidgetX - viewportX));
        }
        update();
    }
    void wheelEvent(QWheelEvent* e) override {
        if(e->modifiers() & Qt::ControlModifier){               // Ctrl+rueda = zoom horizontal hacia el cursor
            double f = e->angleDelta().y()>0 ? 1.15 : 1.0/1.15;
            int ax = int(e->position().x());
            zoomAt(f, ax); e->accept(); return;
        }
        QWidget::wheelEvent(e);   // sin Ctrl: desplazamiento normal (lo gestiona el scroll area)
    }
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.fillRect(rect(), T_BG());
        int H=RULER + rows()*noteH();
        bool L=novaLight();
        QColor laneLo = L? QColor(0xbc,0xbc,0xc0):QColor(0x18,0x18,0x18);   // fila tecla negra
        QColor laneHi = L? QColor(0xc6,0xc6,0xca):QColor(0x1c,0x1c,0x1c);   // fila tecla blanca
        for(int pit=lo;pit<hi;pit++){
            int y=pitchY(pit); int n=pit%12; bool blk=(n==1||n==3||n==6||n==8||n==10);
            g.fillRect(0,y,keyW,noteH(), blk?QColor(0x1a,0x1a,0x1a):QColor(0xdd,0xdd,0xdd));
            g.setPen(L?QColor(0xa6,0xa6,0xac):QColor(0x2a,0x2a,0x2a)); g.drawLine(0,y,width(),y);
            g.fillRect(keyW,y,width()-keyW,noteH(), blk?laneLo:laneHi);
            if(!blk){ // nombre de nota + octava en cada tecla blanca (para ver siempre la octava)
                static const char* NM[12]={"C","","D","","E","F","","G","","A","","B"};
                int oct=pit/12-1; QString lbl=QString("%1%2").arg(NM[n]).arg(oct);
                if(n==0){ QFont f=g.font(); f.setBold(true); g.setFont(f);
                    g.setPen(QColor(0x30,0x30,0x30)); g.drawText(4,y+noteH()-2, lbl);
                    f.setBold(false); g.setFont(f); }
                else { g.setPen(QColor(0x66,0x66,0x66)); g.drawText(4,y+noteH()-2, lbl); }
            }
        }
        int totB=(int)std::ceil(contentBeats());   // pulsos totales a dibujar (según la longitud del clip)
        // subdivisiones FINAS de la rejilla (según la denominación elegida), tenues y por debajo
        if(gridBeats>0 && gridBeats<1.0){
            g.setPen(L?QColor(0xb6,0xb6,0xba):QColor(0x1f,0x1f,0x23));
            for(double bb=0; bb<=totB+1e-6; bb+=gridBeats){ int x=keyW+int(bb*pxPerBeat); if(x>width())break; g.drawLine(x,RULER,x,H); }
        }
        for(int b=0;b<=totB;b++){ int x=keyW+int(b*pxPerBeat); if(x>width())break;
            bool isBar=(b%4==0);   // línea de COMPÁS: bien marcada; línea de TIEMPO: media
            if(isBar) g.setPen(QPen(L?QColor(0x5a,0x5a,0x66):QColor(0x6c,0x72,0x80), 2));
            else      g.setPen(QPen(L?QColor(0x9a,0x9a,0xa4):QColor(0x3a,0x3c,0x44), 1));
            g.drawLine(x,RULER,x,H); }
        // --- REGLA DE TIEMPO arriba (compases/tiempos), como el editor de audio ---
        g.fillRect(0,0,width(),RULER, L?QColor(0xd2,0xd2,0xd6):QColor(0x20,0x20,0x24));
        g.fillRect(0,0,keyW,RULER, L?QColor(0xc4,0xc4,0xc8):QColor(0x18,0x18,0x1c));
        { int bar=4;   // 4 tiempos por compás (4/4)
          QFont f=g.font(); f.setPointSize(8); g.setFont(f);
          for(int b=0;b<=totB;b++){ int x=keyW+int(b*pxPerBeat); if(x>width()) break;
            bool isBar=(b%bar==0);
            g.setPen(isBar?(L?QColor(0x40,0x40,0x48):QColor(0x90,0x90,0x98))
                          :(L?QColor(0x90,0x90,0x98):QColor(0x50,0x50,0x58)));
            g.drawLine(x, isBar?2:RULER-6, x, RULER);
            if(isBar){ g.setPen(L?QColor(0x30,0x30,0x38):QColor(0xc0,0xc0,0xc8));
                       g.drawText(x+2, RULER-5, QString::number(b/bar+1)); }   // nº de compás (1,2,3…)
          } }
        // --- REGIÓN DE RECORTE / LOOP del editor (EXACTAMENTE igual que el editor de audio) ---
        // Las DOS asas se ven SIEMPRE, aunque el loop esté apagado, para tirar de ellas hacia el
        // centro y elegir el tramo. Mismos gráficos que el editor de audio: sombreado de lo que
        // queda fuera, tinte del tramo, asas con pastilla + grip + triángulo, y etiqueta de pulsos.
        if(loopB>loopA){
            int xa=keyW+int(loopA*pxPerBeat), xb=keyW+int(loopB*pxPerBeat);
            int W=width();
            QColor lc = loopOn? QColor(0x3a,0xc8,0x84) : QColor(0x4a,0x9e,0xff);
            // oscurece lo que queda FUERA del tramo (lo que se recortaría)
            if(xa>keyW) g.fillRect(keyW,RULER,xa-keyW,H-RULER, QColor(0,0,0,120));
            if(xb<W)    g.fillRect(xb,RULER,W-xb,H-RULER, QColor(0,0,0,120));
            // tinte suave dentro del tramo
            g.fillRect(xa,RULER,qMax(1,xb-xa),H-RULER, QColor(lc.red(),lc.green(),lc.blue(),26));
            // líneas de borde
            g.setPen(QPen(lc,2)); g.drawLine(xa,RULER,xa,H); g.drawLine(xb,RULER,xb,H);
            // --- BRACE DE LOOP arriba (corchete estilo Ableton): barra horizontal que une los dos
            //     extremos; arrastrando su CUERPO se mueve todo el tramo, los extremos lo redimensionan.
            g.setBrush(lc); g.setPen(Qt::NoPen);
            g.fillRect(QRect(xa, 0, qMax(1,xb-xa), BRACE_H), QColor(lc.red(),lc.green(),lc.blue(), loopOn?200:150));
            g.fillRect(QRect(xa,0,2,RULER), lc); g.fillRect(QRect(xb-2,0,2,RULER), lc);   // patitas del corchete
            // ASAS (tiradores): tira vertical A LO ALTO de lo que se ve, con grip, en cada extremo.
            // Miran HACIA FUERA: el izquierdo se tira de derecha a izquierda, el derecho de izquierda a
            // derecha; la franja entre ambos es la que hace el loop.
            int vy0, vy1; visibleYBand(vy0,vy1); if(vy1<=vy0){ vy0=RULER; vy1=H; }
            auto drawHandle=[&](int x,bool left,bool hot){
                int hw=9, y0=vy0+4, hh=qMax(40, vy1-vy0-8);   // ocupa casi toda la altura visible
                QColor hc = hot? lc.lighter(130) : lc;
                g.setBrush(hc); g.setPen(Qt::NoPen);
                int bx = left? x : x-hw;                      // la tira queda POR DENTRO del tramo
                QPainterPath pth; pth.addRoundedRect(QRectF(bx,y0,hw,hh),3,3); g.drawPath(pth);
                // rayitas de grip repartidas a lo alto
                g.setPen(QPen(QColor(0x10,0x18,0x14,200),1));
                for(int gy=y0+10; gy<=y0+hh-10; gy+=14){ g.drawLine(bx+hw/2-1,gy,bx+hw/2-1,gy+8); g.drawLine(bx+hw/2+1,gy,bx+hw/2+1,gy+8); }
                // flecha HACIA DENTRO (al centro del tramo): el asa del principio apunta a la derecha,
                // la del final apunta a la izquierda.
                g.setBrush(QColor(0xf2,0xf6,0xf4)); g.setPen(Qt::NoPen);
                int cy=(vy0+vy1)/2; QPolygon tr;
                if(left) tr<<QPoint(bx+hw+2,cy-6)<<QPoint(bx+hw+2,cy+6)<<QPoint(bx+hw+9,cy);
                else     tr<<QPoint(bx-2,cy-6)<<QPoint(bx-2,cy+6)<<QPoint(bx-9,cy);
                g.drawPolygon(tr);
            };
            drawHandle(xa,true, dragLoopEdge==1);
            drawHandle(xb,false,dragLoopEdge==2);
            // etiqueta de longitud del tramo (en la regla superior)
            g.setPen(QColor(0xdf,0xef,0xe6)); g.setFont(QFont("",8,QFont::Bold));
            QString tag=QString("%1 pulsos").arg(loopB-loopA,0,'f',2);
            int tx=qBound(xa+4, (xa+xb)/2-28, W-70);
            g.drawText(tx,RULER-5,tag);
            g.setBrush(Qt::NoBrush);
        }
        for(const N&nt:notes){
            int x=keyW+int(nt.start*pxPerBeat), w=int(nt.len*pxPerBeat), y=pitchY(nt.pitch);
            QRect r(x,y+1,w-2,noteH()-2);
            QColor nc; nc.setHsv(14,205,150+int(105*nt.vel/127.0));   // nota rojo/naranja (como Ableton), brillo=velocidad
            if(nt.prob<0.999) nc.setAlpha(90+int(165*nt.prob));        // probabilidad < 100% -> nota mas tenue
            g.fillRect(r, nc);
            if(nt.prob<0.999){                                         // barra de "chance" (como Ableton): ancho = probabilidad
                int pw=qMax(1,int((w-2)*nt.prob));
                g.fillRect(QRect(x,y+noteH()-3,pw,2), QColor(0x7a,0xe0,0xff)); // franja cian proporcional
            }
            if(std::fabs(nt.bend)>0.1f){                                // MPE: marca de pitch-bend por nota
                g.setPen(QPen(QColor(0xc0,0x7a,0xff),1)); g.drawText(x+2,y+noteH()-2, nt.bend>0?"\u2197":"\u2198"); }
            if(nt.sel){ g.setPen(QPen(QColor(0xff,0xff,0xff),2)); } else { g.setPen(QColor(0x40,0x18,0x10)); }
            g.drawRect(r);
        }
        if(boxing){ QRect br=QRect(bx0,bx1).normalized();   // marco de seleccion
            g.setPen(QPen(QColor(0xff,0xff,0xff,180),1,Qt::DashLine)); g.setBrush(QColor(0xff,0xff,0xff,30));
            g.drawRect(br); g.setBrush(Qt::NoBrush); }
        // --- CABEZAL DE REPRODUCCIÓN (la línea de tiempo pasa por el piano roll) ---
        if(g_engine && nova_is_playing(g_engine)){
            double beat=nova_get_pos_beat(g_engine);
            double bpm=nova_get_bpm(g_engine); if(bpm<=0)bpm=120;
            double latBeats = nova_asio_output_latency_frames() / (48000.0*60.0/bpm);  // compensa latencia de salida
            double rel=(beat-latBeats) - m_clipStart;   // posición relativa al clip
            if(rel>=0){ int px=keyW+int(rel*pxPerBeat);
                if(px>=keyW && px<=width()){ g.setPen(QPen(QColor(0xff,0x3a,0x3a),2)); g.drawLine(px,RULER,px,H); } }
        }
    }
    void mousePressEvent(QMouseEvent*e) override {
        setFocus(Qt::MouseFocusReason);
        // --- LOOP en la regla (igual que el editor de audio): asas arrastrables + crear nuevo ---
        if(e->y()<RULER && e->x()>=keyW){
            if(e->button()==Qt::RightButton){ loopOn=false; persistLoopToClip(); applyLoopToTransport(); update(); return; }  // botón derecho: quitar loop
            if(loopB>loopA){
                int xa=keyW+int(loopA*pxPerBeat), xb=keyW+int(loopB*pxPerBeat);
                int da=qAbs(e->x()-xa), db=qAbs(e->x()-xb);
                // extremos: redimensionan el tramo (asas que miran hacia fuera)
                if(da<=LOOP_GRAB || db<=LOOP_GRAB){ dragLoopEdge=(da<=db)?1:2; setCursor(Qt::SizeHorCursor); return; }
                // cuerpo del brace: MUEVE todo el tramo (como arrastrar el corchete de Ableton)
                if(e->x()>xa+LOOP_GRAB && e->x()<xb-LOOP_GRAB){
                    loopMove=true; loopMoveGrab=(e->x()-keyW)/pxPerBeat - loopA; setCursor(Qt::ClosedHandCursor); return; }
            }
            // fuera del tramo: crear uno nuevo arrastrando desde aquí
            double b=(e->x()-keyW)/pxPerBeat; if(b<0)b=0; b=snapStart(b);
            loopA=b; loopB=b; loopDrag=true; update(); return;
        }
        // Las asas son ALTAS: también se pueden agarrar por debajo de la regla, pegando al borde.
        if(e->button()==Qt::LeftButton && e->x()>=keyW && loopB>loopA){
            int xa=keyW+int(loopA*pxPerBeat), xb=keyW+int(loopB*pxPerBeat);
            int da=qAbs(e->x()-xa), db=qAbs(e->x()-xb);
            if(da<=LOOP_GRAB || db<=LOOP_GRAB){ dragLoopEdge=(da<=db)?1:2; setCursor(Qt::SizeHorCursor); return; }
        }
        if(e->x()<keyW) return;
        // nota bajo el cursor?
        for(int i=0;i<notes.size();++i){ int x=keyW+int(notes[i].start*pxPerBeat),w=int(notes[i].len*pxPerBeat),y=pitchY(notes[i].pitch);
            if(e->x()>=x&&e->x()<x+w&&e->y()>=y&&e->y()<y+noteH()){
                if(e->button()==Qt::RightButton || eraseMode){            // borrar (grupo si esta en seleccion)
                    if(notes[i].sel){ for(int k=notes.size()-1;k>=0;--k) if(notes[k].sel) notes.remove(k); }
                    else notes.remove(i); update(); return; }
                if(probMode){ pd=i; pdY0=e->y(); pdP0=notes[i].prob;      // herramienta Prob -> ajustar chance
                    setCursor(Qt::SizeVerCursor); return; }
                if(e->modifiers()&Qt::AltModifier){ vd=i; vdY0=e->y(); vdV0=notes[i].vel;   // Alt -> velocidad
                    setCursor(Qt::SizeVerCursor); return; }
                if(e->x()>x+w-6){ rz=i; return; }      // borde derecho -> redimensionar
                if(!notes[i].sel && !(e->modifiers()&Qt::ShiftModifier)){ for(N&n:notes) n.sel=false; }
                notes[i].sel=true;                      // la nota agarrada queda seleccionada
                mv=i; grabOff=(e->x()-keyW)/pxPerBeat - notes[i].start;   // cuerpo -> mover
                setCursor(Qt::ClosedHandCursor); return;
            } }
        if(e->modifiers()&Qt::ControlModifier){          // Ctrl+arrastrar en vacio -> marco de seleccion
            boxing=true; bx0=bx1=e->pos();
            if(!(e->modifiers()&Qt::ShiftModifier)) for(N&n:notes) n.sel=false;
            update(); return; }
        if(e->button()==Qt::RightButton || eraseMode) return;   // en modo Borrar no se crean notas
        for(N&n:notes) n.sel=false;                      // clic en vacio limpia seleccion
        int pit=yToPitch(e->y()); if(pit<lo||pit>=hi){ update(); return; }
        double start=snapStart((e->x()-keyW)/pxPerBeat);
        double len=gridBeats>0?gridBeats:0.5;
        notes.push_back({pit,start,len,defVel}); update();
        if(pencilMode){ painting=true; lastPaintStart=start; lastPaintPitch=pit; } // lapiz: seguir pintando al arrastrar
    }
    void mouseMoveEvent(QMouseEvent*e) override {
        if(dragLoopEdge){ double b=(e->x()-keyW)/pxPerBeat; if(b<0)b=0; b=snapStart(b);   // arrastrar un asa del loop
            if(b>m_clipLen) b=m_clipLen;
            if(dragLoopEdge==1) loopA=qBound(0.0, qMin(b, loopB-0.0625), m_clipLen); else loopB=qBound(0.0, qMax(b, loopA+0.0625), m_clipLen);
            if(loopOn) applyLoopToTransport(); update(); return; }   // recorte EN VIVO del bucle si está activo
        if(loopMove){ double len=loopB-loopA;                        // MOVER todo el tramo (brace de Ableton)
            double na=snapStart((e->x()-keyW)/pxPerBeat - loopMoveGrab);
            na=qBound(0.0, na, qMax(0.0,m_clipLen-len)); loopA=na; loopB=na+len;
            if(loopOn) applyLoopToTransport(); update(); return; }
        if(loopDrag){ double b=(e->x()-keyW)/pxPerBeat; if(b<0)b=0; if(b>m_clipLen)b=m_clipLen; b=snapStart(b);
            loopB=qMax(loopA,b); update(); return; }
        if(loopB>loopA && e->y()<RULER && e->x()>=keyW){   // cursor de asa al pasar por los bordes (siempre visibles)
            int xa=keyW+int(loopA*pxPerBeat), xb=keyW+int(loopB*pxPerBeat);
            if(qAbs(e->x()-xa)<=LOOP_GRAB || qAbs(e->x()-xb)<=LOOP_GRAB) setCursor(Qt::SizeHorCursor);
        }
        if(rz>=0 && rz<notes.size()){ double len=(e->x()-keyW)/pxPerBeat-notes[rz].start;
            if(len<0.125)len=0.125; notes[rz].len=qRound(len*4)/4.0; update(); return; }
        if(mv>=0 && mv<notes.size()){                                  // mover nota/grupo (tono + tiempo, imantado)
            double ns=(e->x()-keyW)/pxPerBeat - grabOff; ns=qRound(ns*4)/4.0; if(ns<0)ns=0;
            int np=yToPitch(e->y()); np=qBound(lo,np,hi-1);
            double dS=ns-notes[mv].start; int dP=np-notes[mv].pitch;      // delta respecto a la agarrada
            int nsel=0; for(const N&n:notes) if(n.sel) nsel++;
            if(nsel>1){ for(N&n:notes) if(n.sel){ n.start=qMax(0.0,n.start+dS); n.pitch=qBound(lo,n.pitch+dP,hi-1); } }
            else { notes[mv].start=ns; notes[mv].pitch=np; }
            update(); return; }
        if(vd>=0 && vd<notes.size()){                                  // Alt+arrastrar -> velocidad
            int nv=vdV0 + (vdY0-e->y());                               // arriba = mas fuerte
            notes[vd].vel=qBound(1,nv,127); novaStatus(QString("Velocidad: %1").arg(notes[vd].vel)); update(); return; }
        if(pd>=0 && pd<notes.size()){                                  // herramienta Prob -> ajustar chance (arriba = mas)
            double np=pdP0 + (pdY0-e->y())/100.0; np=qBound(0.0,np,1.0);
            notes[pd].prob=np; novaStatus(QString("Probabilidad: %1%").arg(int(np*100+0.5))); update(); return; }
        if(painting){                                                  // lapiz: pintar una nota por celda de rejilla
            int pit=yToPitch(e->y()); if(pit<lo||pit>=hi) return;
            double start=snapStart((e->x()-keyW)/pxPerBeat);
            if(start!=lastPaintStart || pit!=lastPaintPitch){
                bool dup=false; for(const N&n:notes) if(n.pitch==pit && qAbs(n.start-start)<1e-6){ dup=true; break; }
                if(!dup){ double len=gridBeats>0?gridBeats:0.5; notes.push_back({pit,start,len,defVel}); }
                lastPaintStart=start; lastPaintPitch=pit; update(); }
            return; }
        if(boxing){ bx1=e->pos(); update(); }
    }
    void mouseReleaseEvent(QMouseEvent*) override {
        if(loopMove){ loopMove=false; setCursor(Qt::ArrowCursor); persistLoopToClip(); applyLoopToTransport(); moveHeadToLoopStart();
            if(loopOn) novaClipEdited();   // la unidad del bucle cambió de sitio: re-aplana para repetir desde ahí
            novaStatus(QString("Bucle movido a [%1 \u2013 %2] pulsos").arg(loopA,0,'f',2).arg(loopB,0,'f',2));
            update(); return; }
        if(dragLoopEdge){ dragLoopEdge=0; setCursor(Qt::ArrowCursor); persistLoopToClip(); applyLoopToTransport(); moveHeadToLoopStart();
            if(loopOn) novaClipEdited();   // cambió la unidad del bucle: re-aplana para repetir el nuevo tramo
            novaStatus(QString("Tramo: [%1 \u2013 %2] pulsos \u00B7 la l\u00EDnea de tiempo corre solo aqu\u00ED").arg(loopA,0,'f',2).arg(loopB,0,'f',2));
            update(); return; }  // soltar asa
        if(loopDrag){ loopDrag=false;
            if(loopB<=loopA+1e-6){ loopA=0; loopB=m_clipLen; }   // click sin arrastre: restaura las dos asas en los extremos
            persistLoopToClip(); applyLoopToTransport(); moveHeadToLoopStart();
            novaStatus(QString("Tramo: [%1 \u2013 %2] pulsos \u00B7 la l\u00EDnea de tiempo corre solo aqu\u00ED").arg(loopA,0,'f',2).arg(loopB,0,'f',2));
            update(); return; }
        if(boxing){ QRect br=QRect(bx0,bx1).normalized();              // selecciona lo que toca el marco
            for(N&n:notes){ int x=keyW+int(n.start*pxPerBeat),w=int(n.len*pxPerBeat),y=pitchY(n.pitch);
                if(br.intersects(QRect(x,y,qMax(2,w),noteH()))) n.sel=true; }
            boxing=false; int c=0; for(const N&n:notes) if(n.sel)c++; novaStatus(QString("%1 notas seleccionadas").arg(c)); update(); }
        rz=-1; mv=-1; vd=-1; pd=-1; painting=false; lastPaintStart=-1; lastPaintPitch=-999; setCursor(Qt::ArrowCursor);
        persist(); }   // guarda las notas en el clip tras cualquier edición con ratón
};

static QWidget* makePianoRoll(){ return new PianoRoll; }
inline void prQuantize(){ if(PianoRoll::active){ PianoRoll::active->quantize(); PianoRoll::active->persist(); } }
inline void prLegato(){ if(PianoRoll::active){ PianoRoll::active->legato(); PianoRoll::active->persist(); } }
inline void prDoble(){ if(PianoRoll::active){ PianoRoll::active->doble(); PianoRoll::active->persist(); } }
inline void prTranspose(int s){ if(PianoRoll::active){ PianoRoll::active->transpose(s); PianoRoll::active->persist(); } }
inline PianoRoll* prA(){ return PianoRoll::active; }
inline void prFit(){ if(PianoRoll::active) PianoRoll::active->doFit(); }
inline void prFitView(){ if(PianoRoll::active) PianoRoll::active->doFitView(); }
inline void prZoomIn(){ if(PianoRoll::active) PianoRoll::active->zoomInCenter(); }
inline void prZoomOut(){ if(PianoRoll::active) PianoRoll::active->zoomOutCenter(); }
inline void prReclaimEditorFns(){ if(PianoRoll::active) PianoRoll::active->registerEditorFns(); }
inline void prEuclid(QWidget*par){ if(!prA())return; bool ok;
    int steps=QInputDialog::getInt(par,"Euclídeo","Pasos:",8,1,64,1,&ok); if(!ok)return;
    int puls=QInputDialog::getInt(par,"Euclídeo","Golpes:",qMax(1,steps/2),0,steps,1,&ok); if(!ok)return;
    int pit=QInputDialog::getInt(par,"Euclídeo","Tono MIDI (0-127):",60,0,127,1,&ok); if(!ok)return;
    prA()->euclidean(steps,puls,pit,0); }
inline void prStrum(QWidget*par){ if(!prA())return; bool ok;
    double sp=QInputDialog::getDouble(par,"Strum","Separación por nota (beats):",0.03,0.0,1.0,3,&ok); if(ok) prA()->strum(sp); }
inline void prOrnament(){ if(prA()) prA()->ornament(); }
inline void prRecombine(){ if(prA()) prA()->recombine(); }
inline void prStretch(QWidget*par){ if(!prA())return; bool ok;
    double f=QInputDialog::getDouble(par,"Estirar","Factor (p.ej. 2 = doble de largo):",2.0,0.1,8.0,2,&ok); if(ok) prA()->stretchSel(f); }
inline void prVelRandom(QWidget*par){ if(!prA())return; bool ok;
    int a=QInputDialog::getInt(par,"Velocidad aleatoria","Rango ±:",20,1,64,1,&ok); if(ok) prA()->velRandom(a); }
inline void prSetErase(bool e){ PianoRoll::eraseMode=e; if(e){ PianoRoll::pencilMode=false; PianoRoll::probMode=false; } novaStatus(e?"Herramienta Borrar: clic izquierdo borra notas":"Herramienta Dibujar: clic crea notas"); }
inline void prSetPencil(bool e){ PianoRoll::pencilMode=e; if(e){ PianoRoll::eraseMode=false; PianoRoll::probMode=false; } novaStatus(e?"Herramienta L\u00E1piz: arrastra para pintar notas en la rejilla":"Herramienta Dibujar"); }
inline void prSetProb(bool e){ PianoRoll::probMode=e; if(e){ PianoRoll::eraseMode=false; PianoRoll::pencilMode=false; } novaStatus(e?"Herramienta Probabilidad: arrastra arriba/abajo sobre una nota para su chance":"Herramienta Dibujar"); }
inline void prSetGrid(double b){ PianoRoll::gridBeats=b; }
inline void prSetDefVel(int v){ PianoRoll::defVel=qBound(1,v,127); }
inline double prGridFromText(const QString&s){ if(s=="1/4")return 1.0; if(s=="1/8")return 0.5; if(s=="1/8T")return 1.0/3; if(s=="1/16")return 0.25; if(s=="1/16T")return 1.0/6; if(s=="1/32")return 0.125; return 0.0; }

inline VelocityLane::VelocityLane(QWidget*p):QWidget(p){ setFixedHeight(86); setMinimumWidth(46+int(32*48)); }
inline void VelocityLane::edit(QMouseEvent*e){
    PianoRoll* pr=PianoRoll::active; if(!pr) return;
    int kw=pr->keyWidth(); double ppb=pr->ppb(); if(e->x()<kw) return;
    double beat=(e->x()-kw)/ppb;
    int vel=qBound(1, int(127.0*(height()-4-e->y())/(height()-10)), 127);
    pr->setVelNear(beat,vel); update();
}
inline void VelocityLane::paintEvent(QPaintEvent*){
    QPainter g(this); g.fillRect(rect(), novaLight()?T_BG().darker(108):QColor(0x14,0x14,0x14));
    PianoRoll* pr=PianoRoll::active; if(!pr) return;
    int kw=pr->keyWidth(); double ppb=pr->ppb();
    g.setPen(T_TEXTDIM()); QFont f=g.font(); f.setPointSize(7); g.setFont(f);
    g.drawText(5,height()/2+3,"Vel");
    g.setPen(QColor(0x3a,0x3a,0x3a)); g.drawLine(kw,0,kw,height());
    for(int b=0;b<32;b++){ int x=kw+int(b*ppb); g.setPen(QColor(b%4==0?0x44:0x26,0x26,0x26)); g.drawLine(x,0,x,height()); }
    for(const auto&bar:pr->bars()){
        int x=kw+int(bar.start*ppb); int h=int((height()-10)*(bar.vel/127.0));
        g.setPen(QColor(0xe8,0xb2,0x00)); g.drawLine(x,height()-4,x,height()-4-h);
        g.setBrush(QColor(0xe8,0xb2,0x00)); g.setPen(QColor(0x7a,0x5e,0x00));
        g.drawEllipse(QPoint(x,height()-4-h),3,3); g.setBrush(Qt::NoBrush);
    }
}

// ---------------------------------------------------------------------------
// Vista Grabador (grabación con la interfaz de audio)
// ---------------------------------------------------------------------------
class GrabadorView : public QWidget {
public:
    GrabadorView(const Project *P, QWidget *parent=nullptr) : QWidget(parent) {
        QVBoxLayout *v=new QVBoxLayout(this); v->setContentsMargins(16,16,16,16); v->setSpacing(10);
        QLabel *t=new QLabel("Grabador"); t->setStyleSheet("color:#e8e8e8;font-size:16px;font-weight:bold;"); v->addWidget(t);

        // entrada
        QHBoxLayout *inRow=new QHBoxLayout;
        QLabel *il=new QLabel("Entrada:"); il->setStyleSheet("color:#aaa;"); inRow->addWidget(il);
        QComboBox *in=new QComboBox; in->addItem("Focusrite Scarlett 4i4 \u00B7 Entradas 1-2");
        in->addItem("WASAPI \u00B7 Micr\u00F3fono"); in->setFixedWidth(280); inRow->addWidget(in);
        QObject::connect(in,&QComboBox::currentTextChanged,[](const QString&s){ novaStatus("Entrada de grabaci\u00F3n: "+s); });
        QLabel *fmt=new QLabel("48 kHz \u00B7 24 bit"); fmt->setStyleSheet("color:#777;"); inRow->addWidget(fmt);
        inRow->addStretch(); v->addLayout(inRow);

        // medidores de entrada (2 canales, para captar 2 micros a la vez)
        for(const char* ch : {"Canal 1 (voz)","Canal 2 (guitarra)"}){
            QHBoxLayout *m=new QHBoxLayout;
            QLabel *l=new QLabel(ch); l->setStyleSheet("color:#bbb;"); l->setFixedWidth(130); m->addWidget(l);
            QProgressBar *bar=new QProgressBar; bar->setRange(0,100); bar->setValue(QString(ch).contains("1")?42:18);
            bar->setTextVisible(false); bar->setFixedHeight(14);
            bar->setStyleSheet("QProgressBar{background:#111;border:1px solid #333;border-radius:3px;}QProgressBar::chunk{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #3a7,stop:0.8 #e8b200,stop:1 #e24a3b);}");
            m->addWidget(bar); v->addLayout(m);
        }

        // monitor + armado
        QHBoxLayout *opt=new QHBoxLayout;
        QCheckBox *mon=new QCheckBox("Monitorizar entrada"); mon->setStyleSheet("color:#bbb;");
        QCheckBox *met=new QCheckBox("Metr\u00F3nomo con cuenta atr\u00E1s"); met->setStyleSheet("color:#bbb;");
        QObject::connect(mon,&QCheckBox::toggled,[](bool o){ novaStatus(o?"Monitor de entrada: ON":"Monitor de entrada: OFF"); });
        QObject::connect(met,&QCheckBox::toggled,[](bool o){ novaStatus(o?"Metr\u00F3nomo: ON":"Metr\u00F3nomo: OFF"); });
        opt->addWidget(mon); opt->addWidget(met); opt->addStretch(); v->addLayout(opt);

        // cuenta atras
        QHBoxLayout *ci=new QHBoxLayout;
        QLabel *cil=new QLabel("Cuenta atr\u00E1s:"); cil->setStyleSheet("color:#aaa;"); ci->addWidget(cil);
        QComboBox *cic=new QComboBox; cic->addItems({"Ninguna","1 comp\u00E1s","2 compases","4 compases"}); cic->setCurrentIndex(1); cic->setFixedWidth(130); ci->addWidget(cic);
        QObject::connect(cic,&QComboBox::currentTextChanged,[](const QString&s){ novaStatus("Cuenta atr\u00E1s: "+s); });
        QLabel *pil=new QLabel("Punch:"); pil->setStyleSheet("color:#aaa;margin-left:12px;"); ci->addWidget(pil);
        QCheckBox *pin=new QCheckBox("In"); QCheckBox *pout=new QCheckBox("Out");
        pin->setStyleSheet("color:#bbb;"); pout->setStyleSheet("color:#bbb;"); ci->addWidget(pin); ci->addWidget(pout);
        QObject::connect(pin,&QCheckBox::toggled,[](bool o){ novaStatus(o?"Punch In: ON":"Punch In: OFF"); });
        QObject::connect(pout,&QCheckBox::toggled,[](bool o){ novaStatus(o?"Punch Out: ON":"Punch Out: OFF"); });
        ci->addStretch(); v->addLayout(ci);

        QLabel *arm=new QLabel("Armar pistas para grabar (entrada + monitor por pista):"); arm->setStyleSheet("color:#999;margin-top:6px;"); v->addWidget(arm);
        QStringList inopts=novaInputSources();
        for(const Track &tr:P->tracks){
            if(tr.indent>0) continue;                       // solo pistas principales/grupos
            QHBoxLayout *row=new QHBoxLayout; row->setSpacing(6);
            QPushButton *a=new QPushButton("\u25CF Armar"); a->setCheckable(true); a->setFixedWidth(84); a->setCursor(Qt::PointingHandCursor);
            a->setStyleSheet("QPushButton{background:#222;border:1px solid #3a3a3a;border-radius:4px;padding:4px 8px;color:#bbb;}"
                             "QPushButton:checked{background:#e24a3b;color:#fff;border:0;}");
            QLabel *nm=new QLabel(tr.name); nm->setFixedWidth(120); nm->setStyleSheet(QString("color:%1;font-weight:bold;").arg(tr.edge.name()));
            QComboBox *in=new QComboBox; in->addItems(inopts); in->setFixedWidth(150);
            QComboBox *mon=new QComboBox; mon->addItems({"Monitor: Auto","Monitor: In","Monitor: Off"}); mon->setFixedWidth(130);
            QString tn=tr.name;
            QObject::connect(a,&QPushButton::toggled,[tn](bool on){ novaStatus(on?("Armada para grabar: "+tn):("Desarmada: "+tn)); });
            QObject::connect(in,&QComboBox::currentTextChanged,[tn](const QString&s){ novaStatus(tn+" \u2190 "+s); });
            QObject::connect(mon,&QComboBox::currentTextChanged,[tn](const QString&s){ novaStatus(tn+" \u00B7 "+s); });
            row->addWidget(a); row->addWidget(nm); row->addWidget(in); row->addWidget(mon); row->addStretch();
            v->addLayout(row);
        }

        // boton grabar
        QPushButton *rec=new QPushButton("\u25CF  GRABAR"); rec->setCursor(Qt::PointingHandCursor);
        rec->setStyleSheet("QPushButton{background:#e24a3b;color:#fff;font-size:15px;font-weight:bold;border:0;border-radius:6px;padding:12px 28px;}"
                           "QPushButton:hover{background:#f05a4a;}");
        QObject::connect(rec,&QPushButton::clicked,[]{ novaEdit("grabar"); });
        QHBoxLayout *rr=new QHBoxLayout; rr->addWidget(rec); rr->addStretch(); v->addLayout(rr);
        QLabel *note=new QLabel("La grabación captura la entrada de la interfaz a la pista armada (prueba en Windows).");
        note->setStyleSheet("color:#666;font-size:10px;"); v->addWidget(note);
        v->addStretch();
    }
};
