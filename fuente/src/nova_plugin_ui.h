/* NovaDAW3 - pantalla propia de los plugins VST3 (diseño original, uno distinto
   por plugin). Lee/escribe los parámetros por la API del host (nova_vst3_param_*)
   sobre el handle VIVO que suena, y además guarda los valores en el Device. */
#ifndef NOVA_PLUGIN_UI_H
#define NOVA_PLUGIN_UI_H
#include <QtWidgets>
#include <functional>
#include <cmath>
#include "model.h"
#include "nova_vst3.h"

// color de acento por plugin (cada uno distinto)
inline QColor novaPluginAccent(const QString& n){
    QString s=n.toLower();
    if(s.contains("comp"))    return QColor(0x3a,0x8a,0xd0);
    if(s.contains("eq"))      return QColor(0x5a,0xc0,0x6a);
    if(s.contains("verb"))    return QColor(0xa0,0x6a,0xd0);
    if(s.contains("delay"))   return QColor(0x3a,0xc0,0xc0);
    if(s.contains("drive"))   return QColor(0xd0,0x60,0x3a);
    if(s.contains("gate"))    return QColor(0x3a,0xc0,0x8a);
    if(s.contains("limit"))   return QColor(0xc8,0x9a,0x1e);
    if(s.contains("deess")||s.contains("esser")) return QColor(0xd0,0x3a,0x6a);
    if(s.contains("chorus"))  return QColor(0x6a,0x9a,0xd0);
    if(s.contains("flang"))   return QColor(0xc0,0x6a,0xd0);
    return QColor(0xe8,0xb2,0x00);
}

// --- gráfica característica del plugin (distinta por tipo), responde a los params ---
class PluginFace : public QWidget {
public:
    QString name; QColor accent; QVector<double> norms;
    PluginFace(const QString& n, QWidget* p=nullptr):QWidget(p),name(n),accent(novaPluginAccent(n)){ setMinimumHeight(140); }
    double pn(int i) const { return (i>=0&&i<norms.size())?norms[i]:0.5; }
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.setRenderHint(QPainter::Antialiasing);
        int W=width(), H=height();
        g.fillRect(rect(), QColor(0x14,0x14,0x17));
        g.setPen(QColor(0x2a,0x2a,0x30)); g.drawRect(0,0,W-1,H-1);
        // marco interno
        QRectF area(10,10,W-20,H-20);
        g.setPen(QColor(0x22,0x22,0x28));
        for(int i=1;i<4;i++) g.drawLine((int)area.left(),(int)(area.top()+area.height()*i/4),(int)area.right(),(int)(area.top()+area.height()*i/4));
        QString s=name.toLower();
        QPen ap(accent,2); g.setPen(ap);
        double midY=area.center().y();
        if(s.contains("eq")){
            // respuesta de 3 bandas (humps) segun freq/gain
            QPainterPath path; path.moveTo(area.left(),midY);
            double lf=pn(0),lg=(pn(1)-0.5), mf=pn(2),mg=(pn(3)-0.5), hf=pn(5),hg=(pn(6)-0.5);
            for(int x=0;x<=area.width();x++){ double u=(double)x/area.width();
                double y=0; auto hump=[&](double f,double gdb,double wq){ double d=(u-f)/wq; return gdb*exp(-d*d); };
                y+=hump(lf*0.3,lg,0.18)+hump(0.2+mf*0.6,mg,0.12)+hump(0.6+hf*0.35,hg,0.2);
                path.lineTo(area.left()+x, midY - y*area.height()*0.8); }
            g.drawPath(path);
        } else if(s.contains("comp")||s.contains("limit")||s.contains("gate")){
            // curva de transferencia (entrada->salida) con umbral/ratio
            double thr=s.contains("gate")?pn(0):pn(0), ratio=s.contains("comp")?pn(1):1.0;
            QPainterPath path;
            for(int x=0;x<=area.width();x++){ double in=(double)x/area.width(); double out=in;
                if(s.contains("gate")){ out = in<thr? in*0.15 : in; }
                else { double t=thr*0.8+0.1; out = in<=t? in : t + (in-t)*(1.0-0.7*ratio); }
                path.lineTo(area.left()+x, area.bottom() - out*area.height()); if(x==0)path.moveTo(area.left(),area.bottom()); }
            g.setPen(QColor(0x33,0x33,0x3a)); g.drawLine((int)area.left(),(int)area.bottom(),(int)area.right(),(int)area.top());
            g.setPen(ap); g.drawPath(path);
        } else if(s.contains("verb")){
            // arcos de reverberación segun tamaño/mezcla
            double size=pn(0), mix=pn(3);
            QPointF c(area.center()); for(int i=1;i<=6;i++){ double rr=area.width()*0.06*i*(0.6+size);
                int al=(int)(200*(1.0-i/7.0)*mix+40); g.setPen(QPen(QColor(accent.red(),accent.green(),accent.blue(),al),2));
                g.drawEllipse(c, rr, rr*0.7); }
        } else if(s.contains("delay")){
            // taps decayentes segun tiempo/realim.
            double tm=pn(0), fb=pn(1); int n=3+(int)(fb*6);
            for(int i=0;i<n;i++){ double x=area.left()+ (0.08+tm*0.12)*area.width()*(i+1); if(x>area.right())break;
                double h=area.height()*0.8*pow(0.6+fb*0.35,i); int al=(int)(255*pow(0.6+fb*0.35,i));
                g.setPen(QPen(QColor(accent.red(),accent.green(),accent.blue(),al),3)); g.drawLine((int)x,(int)(midY-h/2),(int)x,(int)(midY+h/2)); }
        } else if(s.contains("drive")){
            // curva tanh segun drive
            double drv=1.0+pn(0)*8.0; QPainterPath path;
            for(int x=0;x<=area.width();x++){ double in=((double)x/area.width()-0.5)*2.0; double out=tanh(in*drv)/tanh(drv);
                double px=area.left()+x, py=midY - out*area.height()*0.42; if(x==0)path.moveTo(px,py); else path.lineTo(px,py); }
            g.setPen(QColor(0x33,0x33,0x3a)); g.drawLine((int)area.left(),(int)midY,(int)area.right(),(int)midY);
            g.setPen(ap); g.drawPath(path);
        } else if(s.contains("deess")||s.contains("esser")){
            // espectro con muesca en la frecuencia
            double f=pn(0), red=pn(2); QPainterPath path;
            for(int x=0;x<=area.width();x++){ double u=(double)x/area.width(); double d=(u-(0.4+f*0.5))/0.08;
                double y=1.0 - red*exp(-d*d); path.lineTo(area.left()+x, area.bottom()-y*area.height()*0.8); if(x==0)path.moveTo(area.left(),area.bottom()); }
            g.drawPath(path);
        } else if(s.contains("chorus")||s.contains("flang")){
            // LFO sinusoidal segun velocidad/profundidad
            double rate=pn(0), depth=pn(1); QPainterPath p1,p2;
            for(int x=0;x<=area.width();x++){ double u=(double)x/area.width();
                double y1=sin(u*(2+rate*10)*M_PI*2)*depth*area.height()*0.35;
                double y2=sin(u*(2+rate*10)*M_PI*2 + M_PI*0.5)*depth*area.height()*0.35;
                if(x==0){p1.moveTo(area.left(),midY+y1);p2.moveTo(area.left(),midY+y2);} else {p1.lineTo(area.left()+x,midY+y1);p2.lineTo(area.left()+x,midY+y2);} }
            g.drawPath(p1); g.setPen(QPen(accent.lighter(140),1)); g.drawPath(p2);
        } else {
            g.setPen(ap); g.drawLine((int)area.left(),(int)midY,(int)area.right(),(int)midY);
        }
        // nombre del plugin
        g.setPen(accent); QFont f=g.font(); f.setPointSize(11); f.setBold(true); g.setFont(f);
        g.drawText(QRectF(12,8,W-24,20), Qt::AlignLeft, name);
    }
};

// Abre la pantalla del plugin. resolve() devuelve el handle vivo (o null).
inline void novaShowPluginEditor(QWidget* parent, const QString& pluginName,
                                 std::function<NovaVst3*()> resolve, Device* dev,
                                 std::function<void()> onChanged){
    NovaVst3* h0=resolve();
    if(!h0){ if(parent) if(QMainWindow*mw=qobject_cast<QMainWindow*>(parent->window())) mw->statusBar()->showMessage("Pon el plugin en una pista y pulsa reproducir para abrir su pantalla",4000); return; }
    int np=nova_vst3_param_count(h0);
    QColor accent=novaPluginAccent(pluginName);
    QDialog* dl=new QDialog(parent); dl->setWindowTitle(pluginName+" \u2014 NovaDAW");
    dl->setAttribute(Qt::WA_DeleteOnClose); dl->setMinimumWidth(qMax(360, 90*qMin(np,6)+40));
    dl->setStyleSheet(QString("QDialog{background:#161619;} QLabel{color:#c8c8c8;}"));
    QVBoxLayout* v=new QVBoxLayout(dl); v->setContentsMargins(10,10,10,10); v->setSpacing(8);
    PluginFace* face=new PluginFace(pluginName); face->norms.resize(np);
    for(int i=0;i<np;i++) face->norms[i]=nova_vst3_param_get(h0,i);
    v->addWidget(face);
    // rejilla de mandos (máx 6 por fila)
    QWidget* grid=new QWidget; QGridLayout* gl=new QGridLayout(grid); gl->setSpacing(4);
    // asegura que el Device tiene params para persistir
    if(dev && dev->params.size()<np){ dev->params.resize(np); }
    for(int i=0;i<np;i++){
        char nm[64]="", un[32]=""; double df=0.5; nova_vst3_param_info(h0,i,nm,64,un,32,&df);
        double cur=nova_vst3_param_get(h0,i);
        char tx[64]=""; nova_vst3_param_text(h0,i,cur,tx,64);
        QString label=QString::fromUtf8(nm); QString unit=QString::fromUtf8(un);
        Knob* k=new Knob(label, QString::fromUtf8(tx)+(unit.isEmpty()?"":" "+unit), cur);
        k->setAccent(accent); k->rad=16; k->setFixedSize(84,70);
        if(dev){ Param pr; pr.name=label; pr.value=QString::fromUtf8(tx); pr.norm=cur; if(i<dev->params.size()) dev->params[i]=pr; }
        k->onChange=[=](float nv){
            if(NovaVst3* hh=resolve()) nova_vst3_param_set(hh, i, nv);        // audio en vivo
            char t2[64]=""; NovaVst3* hr=resolve(); if(hr) nova_vst3_param_text(hr,i,nv,t2,64);
            k->setVal(QString::fromUtf8(t2)+(unit.isEmpty()?"":" "+unit));
            if(i<face->norms.size()){ face->norms[i]=nv; face->update(); }
            if(dev && i<dev->params.size()){ dev->params[i].norm=nv; dev->params[i].value=QString::fromUtf8(t2); }
            if(onChanged) onChanged();
        };
        gl->addWidget(k, i/6, i%6);
    }
    v->addWidget(grid);
    QLabel* hint=new QLabel("Arrastra los mandos (Shift = fino, doble clic = centro). Diseño original de NovaDAW.");
    hint->setStyleSheet("color:#777;font-size:10px;"); v->addWidget(hint);
    dl->show();
}

#endif
