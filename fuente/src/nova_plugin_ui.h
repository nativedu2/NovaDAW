#include <QPointer>
/* NovaDAW3 - pantalla propia de los plugins VST3 (diseño original, uno distinto
   por plugin). Lee/escribe los parámetros por la API del host (nova_vst3_param_*)
   sobre el handle VIVO que suena, y además guarda los valores en el Device. */
#ifndef NOVA_PLUGIN_UI_H
#define NOVA_PLUGIN_UI_H
#include <QtWidgets>
#include <QTimer>
#include <functional>
#include <cmath>
#include "model.h"
#include "nova_vst3.h"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
// Biquad propio del editor (fórmulas RBJ idénticas a las del DSP) para dibujar
// la curva de respuesta real sin chocar con el 'Biquad' de nova_fx.h.
struct NovaEqBi {
    double b0=1,b1=0,b2=0,a1=0,a2=0;
    void peaking(double sr,double f,double Q,double gDb){ if(f<10)f=10;if(f>sr*0.49)f=sr*0.49;if(Q<0.05)Q=0.05;
        double A=pow(10.0,gDb/40.0),w=2*M_PI*f/sr,cs=cos(w),sn=sin(w),al=sn/(2*Q),a0=1+al/A;
        b0=(1+al*A)/a0;b1=(-2*cs)/a0;b2=(1-al*A)/a0;a1=(-2*cs)/a0;a2=(1-al/A)/a0; }
    void loShelf(double sr,double f,double gDb){ if(f<10)f=10;if(f>sr*0.49)f=sr*0.49;
        double A=pow(10.0,gDb/40.0),w=2*M_PI*f/sr,cs=cos(w),sn=sin(w),al=sn/2*sqrt((A+1/A)*(1/0.9-1)+2),a0=(A+1)+(A-1)*cs+2*sqrt(A)*al;
        b0=A*((A+1)-(A-1)*cs+2*sqrt(A)*al)/a0;b1=2*A*((A-1)-(A+1)*cs)/a0;b2=A*((A+1)-(A-1)*cs-2*sqrt(A)*al)/a0;
        a1=-2*((A-1)+(A+1)*cs)/a0;a2=((A+1)+(A-1)*cs-2*sqrt(A)*al)/a0; }
    void hiShelf(double sr,double f,double gDb){ if(f<10)f=10;if(f>sr*0.49)f=sr*0.49;
        double A=pow(10.0,gDb/40.0),w=2*M_PI*f/sr,cs=cos(w),sn=sin(w),al=sn/2*sqrt((A+1/A)*(1/0.9-1)+2),a0=(A+1)-(A-1)*cs+2*sqrt(A)*al;
        b0=A*((A+1)+(A-1)*cs+2*sqrt(A)*al)/a0;b1=-2*A*((A-1)+(A+1)*cs)/a0;b2=A*((A+1)+(A-1)*cs-2*sqrt(A)*al)/a0;
        a1=2*((A-1)-(A+1)*cs)/a0;a2=((A+1)-(A-1)*cs-2*sqrt(A)*al)/a0; }
    void lowpass(double sr,double f,double Q){ if(f<10)f=10;if(f>sr*0.49)f=sr*0.49;if(Q<0.05)Q=0.05;
        double w=2*M_PI*f/sr,cs=cos(w),sn=sin(w),al=sn/(2*Q),a0=1+al;
        b0=((1-cs)/2)/a0;b1=(1-cs)/a0;b2=((1-cs)/2)/a0;a1=(-2*cs)/a0;a2=(1-al)/a0; }
    void highpass(double sr,double f,double Q){ if(f<10)f=10;if(f>sr*0.49)f=sr*0.49;if(Q<0.05)Q=0.05;
        double w=2*M_PI*f/sr,cs=cos(w),sn=sin(w),al=sn/(2*Q),a0=1+al;
        b0=((1+cs)/2)/a0;b1=-(1+cs)/a0;b2=((1+cs)/2)/a0;a1=(-2*cs)/a0;a2=(1-al)/a0; }
};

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
    if(s.contains("fet"))      return QColor(0xff,0x6b,0x5a);
    if(s.contains("opto"))     return QColor(0x4f,0xd0,0xb0);
    if(s.contains("pultec"))   return QColor(0xd8,0xc0,0x55);
    if(s.contains("glue"))     return QColor(0x7f,0xa8,0xe0);
    if(s.contains("sidechain"))return QColor(0xe0,0x6a,0xc0);
    if(s.contains("tonalidad")||s.contains("keyfind")) return QColor(0x5a,0xc8,0xff);
    if(s.contains("tune"))     return QColor(0xb0,0x8c,0xff);
    if(s.contains("acust"))    return QColor(0xe6,0xa8,0x55);
    if(s.contains("electr"))   return QColor(0xff,0x7a,0x45);
    if(s.contains("espa"))     return QColor(0xe0,0x5a,0x55);
    if(s.contains("mivoz"))    return QColor(0x3a,0xd0,0xc0);
    if(s.contains("miguitarra"))return QColor(0xf0,0x9a,0x40);
    if(s.contains("vozcoros")) return QColor(0x5a,0xcf,0xd0);
    if(s.contains("voz")||s.contains("vocal")) return QColor(0x56,0xc8,0xe8);
    if(s.contains("raum"))     return QColor(0x8a,0x7a,0xe0);
    if(s.contains("replika"))  return QColor(0x3a,0xc8,0xb0);
    if(s.contains("transient"))return QColor(0xe0,0x8a,0x3a);
    if(s.contains("phasis"))   return QColor(0xc0,0x7a,0xe0);
    if(s.contains("choral"))   return QColor(0x6a,0xb0,0xe0);
    if(s.contains("bite"))     return QColor(0xe0,0xd0,0x3a);
    if(s.contains("dirt"))     return QColor(0xc8,0x6a,0x3a);
    if(s.contains("vc160")||s.contains("v160")) return QColor(0x5a,0xb0,0x8a);
    return QColor(0xe8,0xb2,0x00);
}
// Subtítulo coherente por plugin (para la cabecera del editor).
inline QString novaPluginSubtitle(const QString& n){ QString s=n.toLower();
    if(s.contains("tonalidad")||s.contains("keyfind")) return "DETECTOR DE TONALIDAD \u00b7 CROMAGRAMA + KRUMHANSL";
    if(s.contains("fet"))      return "COMPRESOR FET \u00b7 ESTILO 1176";
    if(s.contains("opto"))     return "COMPRESOR \u00d3PTICO \u00b7 ESTILO LA-2A";
    if(s.contains("pultec"))   return "ECUALIZADOR PASIVO \u00b7 ESTILO PULTEC";
    if(s.contains("glue"))     return "COMPRESOR DE BUS \u00b7 ESTILO SSL";
    if(s.contains("sidechain"))return "COMPRESOR SIDECHAIN \u00b7 DUCKING";
    if(s.contains("tune"))     return "AUTOTUNE \u00b7 CORRECCI\u00d3N DE TONO";
    if(s.contains("mivoz"))    return "CANAL A MEDIDA \u00b7 TU VOZ";
    if(s.contains("miguitarra"))return "CANAL A MEDIDA \u00b7 TU GUITARRA";
    if(s.contains("acust"))    return "CANAL \u00b7 GUITARRA AC\u00daSTICA";
    if(s.contains("electr"))   return "CANAL \u00b7 GUITARRA EL\u00c9CTRICA";
    if(s.contains("espa"))     return "CANAL \u00b7 GUITARRA ESPA\u00d1OLA";
    if(s.contains("vozcoros")) return "CANAL \u00b7 VOCES Y COROS";
    if(s.contains("vozlead")||s.contains("voz")) return "CANAL \u00b7 VOZ PRINCIPAL";
    if(s.contains("comp"))     return "COMPRESOR";
    if(s.contains("verb"))     return "REVERBERACI\u00d3N";
    if(s.contains("delay"))    return "RETARDO / DELAY";
    if(s.contains("drive"))    return "SATURACI\u00d3N";
    if(s.contains("gate"))     return "PUERTA DE RUIDO";
    if(s.contains("limit"))    return "LIMITADOR";
    if(s.contains("deess")||s.contains("esser")) return "DE-ESSER";
    if(s.contains("chorus"))   return "CHORUS";
    if(s.contains("flang"))    return "FLANGER";
    if(s.contains("raum"))     return "REVERB \u00b7 ESTILO RAUM";
    if(s.contains("replika"))  return "DELAY \u00b7 ESTILO REPLIKA";
    if(s.contains("transient"))return "MODELADOR DE TRANSITORIOS";
    if(s.contains("phasis"))   return "PHASER \u00b7 ESTILO PHASIS";
    if(s.contains("choral"))   return "CHORUS / ENSEMBLE \u00b7 ESTILO CHORAL";
    if(s.contains("bite"))     return "BITCRUSHER \u00b7 ESTILO BITE";
    if(s.contains("dirt"))     return "DISTORSI\u00d3N \u00b7 ESTILO DIRT";
    if(s.contains("vc160")||s.contains("v160")) return "COMPRESOR VCA \u00b7 ESTILO VC 160";
    if(s.contains("eq"))       return "ECUALIZADOR";
    return "PROCESADOR DE AUDIO";
}

// --- gráfica característica del plugin (distinta por tipo), responde a los params ---
class PluginFace : public QWidget {
public:
    QString name; QColor accent; QVector<double> norms;
    double animT=0; QTimer animTimer;    // animación continua (~30 fps)
    PluginFace(const QString& n, QWidget* p=nullptr):QWidget(p),name(n),accent(novaPluginAccent(n)){ setMinimumHeight(200);
        QObject::connect(&animTimer,&QTimer::timeout,this,[this]{ animT+=0.033; if(animT>1e6)animT=0; update(); });
        animTimer.start(33); }
    double pn(int i) const { return (i>=0&&i<norms.size())?norms[i]:0.5; }
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.setRenderHint(QPainter::Antialiasing);
        int W=width(), H=height();
        QLinearGradient bg(0,0,0,H); bg.setColorAt(0,QColor(0x18,0x19,0x20)); bg.setColorAt(1,QColor(0x0b,0x0b,0x0f));
        g.fillRect(rect(), bg);
        // marco interno (zona de dibujo)
        QRectF area(12,12,W-24,H-24);
        g.fillRect(area, QColor(0x09,0x0a,0x0e));
        // brillo radial de acento tras el gráfico
        QRadialGradient rg(area.center(), area.width()*0.6);
        rg.setColorAt(0,QColor(accent.red(),accent.green(),accent.blue(),34)); rg.setColorAt(1,QColor(accent.red(),accent.green(),accent.blue(),0));
        g.fillRect(area, rg);
        g.setClipRect(area);
        // partículas flotantes animadas (profundidad)
        for(int i=0;i<16;i++){ double seed=i*0.618; double px=area.left()+fmod(seed+animT*(0.01+0.004*((i%3))),1.0)*area.width();
            double py=area.top()+fmod(seed*1.7+0.5+ -animT*(0.012+0.003*(i%4)),1.0)*area.height();
            double rr=1.0+1.6*fmod(seed*3.1,1.0); int al=(int)(20+34*fabs(sin(seed*6.0+animT*0.5)));
            g.setPen(Qt::NoPen); g.setBrush(QColor(accent.red(),accent.green(),accent.blue(),al)); g.drawEllipse(QPointF(px,py),rr,rr); }
        // rejilla sutil
        g.setPen(QColor(0x20,0x20,0x27));
        for(int i=1;i<4;i++) g.drawLine((int)area.left(),(int)(area.top()+area.height()*i/4),(int)area.right(),(int)(area.top()+area.height()*i/4));
        QString s=name.toLower();
        QColor ac2=accent; QPen ap(ac2,2.2); g.setPen(ap);
        // helper de resplandor para curvas
        auto glow=[&](const QPainterPath& path){ for(int k=0;k<3;k++){ int w[3]={7,4,2}; int a[3]={28,70,255};
            g.setPen(QPen(QColor(accent.red(),accent.green(),accent.blue(),a[k]),w[k])); g.drawPath(path); } };
        double midY=area.center().y();
        if(s.contains("eqgraf")){
            // EQ parametrico multibanda: curva de respuesta en dB (eje X log 20Hz-20kHz)
            g.setPen(QColor(0x30,0x30,0x38));
            for(int d=-12;d<=12;d+=6){ int y=(int)(midY - d/18.0*area.height()*0.45); g.drawLine((int)area.left(),y,(int)area.right(),y); }
            int NBv=norms.size()/4;
            QPainterPath path, fill; fill.moveTo(area.left(),midY);
            for(int x=0;x<=area.width();x++){ double u=(double)x/area.width(); double db=0;
                for(int b=0;b<NBv;b++){ double ty=pn(b*4+0)*5.0+0.5; int t=(int)ty;
                    double fu=pn(b*4+1);                 // centro (0..1 ya es log)
                    double gdb=(pn(b*4+2)-0.5)*36.0;     // -18..18
                    double q=0.3+pn(b*4+3)*7.7; double w=0.12/sqrt(q);
                    if(t==0) continue;                   // Off
                    if(t==3){ double dd=(u-fu)/w; db+=gdb*exp(-dd*dd); }                 // Campana
                    else if(t==2){ db+=gdb*(1.0/(1.0+exp((u-fu)*18.0))); }               // Shelf bajo
                    else if(t==4){ db+=gdb*(1.0/(1.0+exp(-(u-fu)*18.0))); }              // Shelf alto
                    else if(t==1){ db+= (u<fu)? -24.0*(fu-u)*3.0 : 0; }                  // Paso alto
                    else if(t==5){ db+= (u>fu)? -24.0*(u-fu)*3.0 : 0; }                  // Paso bajo
                }
                if(db>18)db=18; if(db<-24)db=-24;
                double py=midY - db/18.0*area.height()*0.45;
                if(x==0){ path.moveTo(area.left(),py);} else path.lineTo(area.left()+x,py);
                fill.lineTo(area.left()+x,py);
            }
            fill.lineTo(area.right(),midY);
            g.fillPath(fill, QColor(accent.red(),accent.green(),accent.blue(),45));
            g.setPen(QPen(accent,2)); g.drawPath(path);
        } else if(s.contains("eq")){
            // respuesta de 3 bandas (humps) segun freq/gain
            QPainterPath path; path.moveTo(area.left(),midY);
            double lf=pn(0),lg=(pn(1)-0.5), mf=pn(2),mg=(pn(3)-0.5), hf=pn(5),hg=(pn(6)-0.5);
            for(int x=0;x<=area.width();x++){ double u=(double)x/area.width();
                double y=0; auto hump=[&](double f,double gdb,double wq){ double d=(u-f)/wq; return gdb*exp(-d*d); };
                y+=hump(lf*0.3,lg,0.18)+hump(0.2+mf*0.6,mg,0.12)+hump(0.6+hf*0.35,hg,0.2);
                path.lineTo(area.left()+x, midY - y*area.height()*0.8); }
            g.drawPath(path);
        } else if(s.contains("pultec")){
            // Pultec: realce de graves (shelf bajo) + pico/shelf de agudos
            double lb=pn(0), hb=pn(3); QPainterPath path, fill; fill.moveTo(area.left(),area.bottom());
            for(int x=0;x<=area.width();x++){ double u=(double)x/area.width();
                double y = lb*1.3*exp(-pow(u/0.22,2.0))            // campana de graves a la izquierda
                         + hb*1.3*exp(-pow((u-0.8)/0.22,2.0));     // agudos a la derecha
                double py = midY - y*area.height()*0.6;
                if(x==0) path.moveTo(area.left(),py); else path.lineTo(area.left()+x,py);
                fill.lineTo(area.left()+x,py); }
            fill.lineTo(area.right(),area.bottom());
            g.setPen(QColor(0x33,0x33,0x3a)); g.drawLine((int)area.left(),(int)midY,(int)area.right(),(int)midY);
            g.fillPath(fill, QColor(accent.red(),accent.green(),accent.blue(),40));
            glow(path);
        } else if(s.contains("tune")){
            // Autotune: escalera de cuantizacion de tono + linea de entrada
            g.setPen(QColor(0x33,0x33,0x3a));
            for(int k=1;k<8;k++){ int yy=(int)(area.top()+area.height()*k/8.0); g.drawLine((int)area.left(),yy,(int)area.right(),yy); }
            double amt=pn(3); QPainterPath glide, steps;
            for(int x=0;x<=area.width();x++){ double u=(double)x/area.width();
                double raw = 0.5 + 0.35*sin(u*M_PI*3.0);                 // tono "crudo" ondulante
                double q = floor(raw*8.0+0.5)/8.0;                        // cuantizado a semitonos
                double y = raw + (q-raw)*amt;                            // Cantidad mezcla crudo/cuantizado
                double py=area.bottom()-y*area.height(), gy=area.bottom()-raw*area.height();
                if(x==0){ glide.moveTo(area.left(),gy); steps.moveTo(area.left(),py); }
                else { glide.lineTo(area.left()+x,gy); steps.lineTo(area.left()+x,py); } }
            g.setPen(QPen(QColor(0x66,0x66,0x70),1)); g.drawPath(glide);
            g.setPen(QPen(accent,2)); g.drawPath(steps);
        } else if(s.contains("comp")||s.contains("limit")||s.contains("gate")||s.contains("fet")||s.contains("opto")||s.contains("glue")||s.contains("sidechain")||s.contains("vc160")||s.contains("transient")){
            // curva de transferencia (entrada->salida) con umbral/ratio
            double thr=s.contains("gate")?pn(0):pn(0), ratio=s.contains("comp")?pn(1):0.6;
            QPainterPath path;
            for(int x=0;x<=area.width();x++){ double in=(double)x/area.width(); double out=in;
                if(s.contains("gate")){ out = in<thr? in*0.15 : in; }
                else { double t=thr*0.8+0.1; out = in<=t? in : t + (in-t)*(1.0-0.7*ratio); }
                path.lineTo(area.left()+x, area.bottom() - out*area.height()); if(x==0)path.moveTo(area.left(),area.bottom()); }
            g.setPen(QColor(0x33,0x33,0x3a)); g.drawLine((int)area.left(),(int)area.bottom(),(int)area.right(),(int)area.top());
            glow(path);
        } else if(s.contains("verb")||s.contains("raum")){
            // arcos de reverberación que se EXPANDEN (animado)
            double size=pn(1)>0?pn(1):pn(0), mix=pn(6)>0?pn(6):pn(3);
            QPointF c(area.center()); double phase=fmod(animT*0.5,1.0);
            for(int i=0;i<7;i++){ double fr=fmod(i+phase,7.0)/7.0; double rr=area.width()*0.46*fr*(0.6+size);
                int al=(int)(170*(1.0-fr)*(0.4+mix)+25); g.setPen(QPen(QColor(accent.red(),accent.green(),accent.blue(),al),2));
                g.drawEllipse(c, rr, rr*0.7); }
        } else if(s.contains("delay")||s.contains("replika")){
            // taps con un PULSO que viaja (animado)
            bool rep=s.contains("replika"); double tm=rep?pn(1)/2000.0:pn(0), fb=rep?pn(2):pn(1); int n=3+(int)(fb*6);
            double pulse=fmod(animT*0.7,1.0)*(n+1);
            for(int i=0;i<n;i++){ double x=area.left()+ (0.08+tm*0.12)*area.width()*(i+1); if(x>area.right())break;
                double dd=fabs(i-pulse); double boost=exp(-dd*dd*1.4);
                double h=area.height()*0.8*pow(0.6+fb*0.35,i)*(0.8+0.5*boost); int al=(int)(fmin(255.0,(255*pow(0.6+fb*0.35,i))*(0.55+0.7*boost)));
                g.setPen(QPen(QColor(accent.red(),accent.green(),accent.blue(),al),3)); g.drawLine((int)x,(int)(midY-h/2),(int)x,(int)(midY+h/2)); }
        } else if(s.contains("drive")||s.contains("bite")||s.contains("dirt")){
            // curva tanh segun drive
            double drv=1.0+(pn(1)>0?pn(1):pn(0))*8.0; QPainterPath path;
            for(int x=0;x<=area.width();x++){ double in=((double)x/area.width()-0.5)*2.0; double out=tanh(in*drv)/tanh(drv);
                double px=area.left()+x, py=midY - out*area.height()*0.42; if(x==0)path.moveTo(px,py); else path.lineTo(px,py); }
            g.setPen(QColor(0x33,0x33,0x3a)); g.drawLine((int)area.left(),(int)midY,(int)area.right(),(int)midY);
            glow(path);
            // bolita que recorre la curva (animado)
            double u=fmod(animT*0.3,1.0); double in=(u-0.5)*2.0, out=tanh(in*drv)/tanh(drv);
            g.setPen(Qt::NoPen); g.setBrush(accent.lighter(150)); g.drawEllipse(QPointF(area.left()+u*area.width(), midY-out*area.height()*0.42),3.2,3.2);
        } else if(s.contains("deess")||s.contains("esser")){
            // espectro con muesca en la frecuencia
            double f=pn(0), red=pn(2); QPainterPath path;
            for(int x=0;x<=area.width();x++){ double u=(double)x/area.width(); double d=(u-(0.4+f*0.5))/0.08;
                double y=1.0 - red*exp(-d*d); path.lineTo(area.left()+x, area.bottom()-y*area.height()*0.8); if(x==0)path.moveTo(area.left(),area.bottom()); }
            g.drawPath(path);
        } else if(s.contains("chorus")||s.contains("flang")||s.contains("choral")||s.contains("phasis")){
            // LFO que CORRE (animado). Modo(0) en Choral desplaza índices, así que leemos rate/depth con tolerancia.
            double rate=pn(1)>0?pn(1):pn(0), depth=pn(2)>0?pn(2):pn(1); QPainterPath p1,p2;
            double ph=animT*(1.5+rate*5.0);
            for(int x=0;x<=area.width();x++){ double u=(double)x/area.width();
                double y1=sin(u*(2+rate*10)*M_PI*2 - ph)*depth*area.height()*0.35;
                double y2=sin(u*(2+rate*10)*M_PI*2 - ph + M_PI*0.5)*depth*area.height()*0.35;
                if(x==0){p1.moveTo(area.left(),midY+y1);p2.moveTo(area.left(),midY+y2);} else {p1.lineTo(area.left()+x,midY+y1);p2.lineTo(area.left()+x,midY+y2);} }
            g.drawPath(p1); g.setPen(QPen(accent.lighter(140),1)); g.drawPath(p2);
        } else if(s.contains("acust")||s.contains("electr")||s.contains("espa")||s.contains("voz")||s.contains("guitar")||s.contains("vocal")){
            // CANAL de guitarra/voz: curva de respuesta (cuerpo-presencia-aire)
            double cuerpo=(pn(1)-0.5), midp=(pn(3)-0.5), bri=(pn(2)-0.5);
            QPainterPath path, fill; fill.moveTo(area.left(),area.bottom());
            for(int x=0;x<=area.width();x++){ double u=(double)x/area.width();
                auto hump=[&](double f,double gdb,double wq){ double d=(u-f)/wq; return gdb*exp(-d*d); };
                double y = hump(0.12,cuerpo*1.4,0.16) + hump(0.55,midp*1.4,0.14) + hump(0.9,bri*1.6,0.18)
                         + 0.10*sin(u*8.0+pn(0)*6.0);   // textura que cambia con el preset
                double py = midY - y*area.height()*0.7;
                if(x==0){ path.moveTo(area.left(),py); } else path.lineTo(area.left()+x,py);
                fill.lineTo(area.left()+x,py);
            }
            fill.lineTo(area.right(),area.bottom());
            g.fillPath(fill, QColor(accent.red(),accent.green(),accent.blue(),40));
            glow(path);
        } else {
            g.setPen(ap); g.drawLine((int)area.left(),(int)midY,(int)area.right(),(int)midY);
        }
        // --- barrido luminoso animado (universal, en todos los plugins) ---
        double sweep = fmod(animT*0.18, 1.0);
        double sx = area.left() + sweep*area.width();
        QLinearGradient sg(sx-28,0,sx+28,0);
        sg.setColorAt(0,QColor(accent.red(),accent.green(),accent.blue(),0));
        sg.setColorAt(0.5,QColor(accent.red(),accent.green(),accent.blue(),46));
        sg.setColorAt(1,QColor(accent.red(),accent.green(),accent.blue(),0));
        g.fillRect(QRectF(sx-28,area.top(),56,area.height()), sg);
        // puntito de "actividad" que recorre la parte superior
        double px = area.left() + fmod(animT*0.33,1.0)*area.width();
        g.setPen(Qt::NoPen); g.setBrush(QColor(accent.red(),accent.green(),accent.blue(),200));
        g.drawEllipse(QPointF(px, area.top()+5), 2.4, 2.4);
        g.setClipping(false);
        // marco de la zona de dibujo
        g.setPen(QColor(0x2c,0x2c,0x34)); g.setBrush(Qt::NoBrush); g.drawRect(area);
    }
};

// ======================================================================
//  PRESETS: estructura + almacén de presets de USUARIO (guardar/cargar)
//  y una barra reutilizable (desplegable + Guardar + Borrar) para ambos
//  editores. Los presets de usuario se guardan en ~/.novadaw/presets_usuario.ini
// ======================================================================
struct NovaPreset { QString name; QVector<QPair<int,double>> set; };

inline QString novaPresetPath(){ QString d=QDir::homePath()+"/.novadaw"; QDir().mkpath(d); return d+"/presets_usuario.ini"; }
inline QString novaPresetGrp(const QString& pn){ QString g=pn; for(QChar& c:g){ if(!c.isLetterOrNumber()) c='_'; } return g; }
inline QVector<NovaPreset> novaUserPresets(const QString& pn){ QVector<NovaPreset> R;
    QSettings st(novaPresetPath(),QSettings::IniFormat); st.beginGroup(novaPresetGrp(pn));
    for(const QString& k: st.childKeys()){ QStringList parts=st.value(k).toString().split(','); NovaPreset p; p.name=k;
        for(int i=0;i<parts.size();i++){ bool ok=false; double d=parts[i].toDouble(&ok); if(ok) p.set.push_back(qMakePair(i,d)); }
        if(!p.set.isEmpty()) R.push_back(p); }
    st.endGroup(); return R; }
inline void novaUserPresetSave(const QString& pn,const QString& name,const QVector<double>& norms){
    QSettings st(novaPresetPath(),QSettings::IniFormat); st.beginGroup(novaPresetGrp(pn));
    QStringList l; for(double d: norms) l<<QString::number(d,'g',6); st.setValue(name,l.join(',')); st.endGroup(); st.sync(); }
inline void novaUserPresetDelete(const QString& pn,const QString& name){
    QSettings st(novaPresetPath(),QSettings::IniFormat); st.beginGroup(novaPresetGrp(pn)); st.remove(name); st.endGroup(); st.sync(); }

// Construye la barra de presets dentro de 'into'. gather() da los valores
// actuales (0..1) de TODOS los parámetros; apply(P) aplica un preset.
inline void novaWirePresetBar(QHBoxLayout* into, QWidget* dlg, const QString& pn, QColor accent,
                              QVector<NovaPreset> factory,
                              std::function<QVector<double>()> gather,
                              std::function<void(const NovaPreset&)> apply){
    QString accCss=QString("rgb(%1,%2,%3)").arg(accent.red()).arg(accent.green()).arg(accent.blue());
    struct Bar { QComboBox* combo; QVector<NovaPreset> items; QVector<bool> isUser; };
    Bar* B=new Bar();
    QLabel* cap=new QLabel("PRESET"); cap->setStyleSheet("color:#6f6f80;font-size:9px;letter-spacing:2px;");
    QComboBox* combo=new QComboBox; combo->setMinimumWidth(200); B->combo=combo;
    combo->setStyleSheet(QString("QComboBox{background:#1b1b22;color:#e8e8ee;border:1px solid %1;border-radius:4px;padding:4px 8px;font-weight:bold;}"
        "QComboBox QAbstractItemView{background:#1b1b22;color:#e8e8ee;selection-background-color:#3a6ea5;}").arg(accCss));
    QPushButton* bSave=new QPushButton("Guardar"); QPushButton* bDel=new QPushButton("Borrar");
    QString btnCss="QPushButton{background:#1b1b22;color:#d8d8de;border:1px solid #33333c;border-radius:4px;padding:4px 10px;}QPushButton:hover{border-color:%1;}";
    bSave->setStyleSheet(btnCss.arg(accCss)); bDel->setStyleSheet(btnCss.arg(accCss));
    auto rebuild=[=](int selectIdx){ QSignalBlocker bl(combo); combo->clear(); B->items.clear(); B->isUser.clear();
        combo->addItem("\u2014 elegir preset \u2014");
        for(const NovaPreset& p: factory){ combo->addItem(p.name); B->items.push_back(p); B->isUser.push_back(false); }
        QVector<NovaPreset> us=novaUserPresets(pn);
        for(const NovaPreset& p: us){ combo->addItem(QString("\u2605 ")+p.name); B->items.push_back(p); B->isUser.push_back(true); }
        combo->setCurrentIndex(qBound(0,selectIdx,combo->count()-1)); };
    rebuild(0);
    QObject::connect(combo,QOverload<int>::of(&QComboBox::currentIndexChanged),[=](int idx){
        if(idx<1 || idx-1>=B->items.size()) return; apply(B->items[idx-1]); });
    QObject::connect(bSave,&QPushButton::clicked,[=](){
        bool ok=false; QString nm=QInputDialog::getText(dlg,"Guardar preset","Nombre del preset:",QLineEdit::Normal,"",&ok);
        nm=nm.trimmed(); if(!ok||nm.isEmpty()) return; nm.replace('/','-').replace('\\','-').replace('=','-');
        novaUserPresetSave(pn,nm,gather());
        // seleccionar el nuevo preset de usuario
        int target=1+factory.size(); QVector<NovaPreset> us=novaUserPresets(pn);
        for(int i=0;i<us.size();i++) if(us[i].name==nm){ target=1+factory.size()+i; break; }
        rebuild(target); });
    QObject::connect(bDel,&QPushButton::clicked,[=](){ int idx=combo->currentIndex();
        if(idx<1 || idx-1>=B->isUser.size() || !B->isUser[idx-1]){ QMessageBox::information(dlg,"Borrar preset","Elige primero uno de tus presets (marcados con \u2605)."); return; }
        novaUserPresetDelete(pn,B->items[idx-1].name); rebuild(0); });
    QVBoxLayout* pv=new QVBoxLayout; pv->setSpacing(1); pv->addWidget(cap); pv->addWidget(combo);
    into->addLayout(pv); into->addSpacing(6); into->addWidget(bSave); into->addWidget(bDel);
}

// ======================================================================
//  EDITOR GRÁFICO PROFESIONAL DEL ECUALIZADOR (NovaEQGrafico)
//  Curva de respuesta real (coeficientes del biquad), rejilla log de
//  frecuencia + dB con etiquetas, y nodos de banda arrastrables.
// ======================================================================
class EQGraph : public QWidget {
public:
    std::function<NovaVst3*()> resolve; Device* dev=nullptr; std::function<void()> onChanged;
    std::function<void(int)> onBandChanged;      // refresca las etiquetas de una banda
    int np=0; QVector<double> norms; int NB=6; double SR=48000.0;
    QColor bandCol[6]; int dragBand=-1, hoverBand=-1;
    double animT=0; QTimer animTimer;

    EQGraph(QWidget* p=nullptr):QWidget(p){
        setMinimumSize(780,340); setMouseTracking(true);
        const char* c[6]={"#ff5d6c","#ff9f45","#ffd23f","#49d67a","#3db6ff","#b07bff"};
        for(int i=0;i<6;i++) bandCol[i]=QColor(c[i]);
        QObject::connect(&animTimer,&QTimer::timeout,this,[this]{ animT+=0.033; if(animT>1e6)animT=0; update(); });
        animTimer.start(33);
    }
    int iType(int b){return b*4+0;} int iFreq(int b){return b*4+1;}
    int iGain(int b){return b*4+2;} int iQ(int b){return b*4+3;} int iOut(){return NB*4;}
    double N(int i) const { return (i>=0 && i<norms.size())?norms[i]:0.0; }   // acceso seguro
    bool ready() const { return norms.size() >= NB*4+1; }
    double freqOf(int b){return 20.0*pow(1000.0,N(iFreq(b)));}
    double gainOf(int b){return -18.0+N(iGain(b))*36.0;}
    double qOf(int b){return 0.3+N(iQ(b))*(8.0-0.3);}
    int    typeOf(int b){return (int)(N(iType(b))*5.0+0.5);}
    double outDb(){return -24.0+N(iOut())*48.0;}
    double normFreq(double hz){if(hz<20)hz=20;if(hz>20000)hz=20000;return log(hz/20.0)/log(1000.0);}
    double normGain(double db){if(db<-18)db=-18;if(db>18)db=18;return (db+18.0)/36.0;}
    bool   flatBand(int b){int t=typeOf(b);return t==0||t==1||t==5;} // Off/HP/LP: nodo sobre 0 dB

    QRectF plot() const { return QRectF(48,16,width()-48-16,height()-16-28); }
    double xFreq(double hz) const { QRectF r=plot(); return r.left()+log(hz/20.0)/log(1000.0)*r.width(); }
    double freqAtX(double x) const { QRectF r=plot(); double n=(x-r.left())/r.width(); n=qBound(0.0,n,1.0); return 20.0*pow(1000.0,n); }
    double yGain(double db) const { QRectF r=plot(); return r.top()+(18.0-db)/36.0*r.height(); }
    double gainAtY(double y) const { QRectF r=plot(); return 18.0-(y-r.top())/r.height()*36.0; }

    double bandDb(int b,double hz){ int t=typeOf(b); if(t==0) return 0.0;
        NovaEqBi bq; double f=freqOf(b),g=gainOf(b),q=qOf(b);
        switch(t){ case 1:bq.highpass(SR,f,q);break; case 2:bq.loShelf(SR,f,g);break;
                   case 3:bq.peaking(SR,f,q,g);break; case 4:bq.hiShelf(SR,f,g);break;
                   case 5:bq.lowpass(SR,f,q);break; default:return 0.0; }
        double w=2*M_PI*hz/SR,c1=cos(w),s1=sin(w),c2=cos(2*w),s2=sin(2*w);
        double nre=bq.b0+bq.b1*c1+bq.b2*c2, nim=-(bq.b1*s1+bq.b2*s2);
        double dre=1+bq.a1*c1+bq.a2*c2,     dim=-(bq.a1*s1+bq.a2*s2);
        return 20.0*log10(sqrt((nre*nre+nim*nim)/(dre*dre+dim*dim)+1e-30)); }
    double totalDb(double hz){ double s=outDb(); for(int b=0;b<NB;b++) s+=bandDb(b,hz); return s; }
    void setNorm(int idx,double v){ if(idx>=0&&idx<norms.size()){norms[idx]=v;update();} }

    int hit(QPointF p){ for(int b=0;b<NB;b++){ double x=xFreq(freqOf(b));
        double y=flatBand(b)?yGain(0):yGain(gainOf(b));
        if(QLineF(p,QPointF(x,y)).length()<=12) return b; } return -1; }
    void commit(int b){ NovaVst3* h=resolve();
        for(int idx:{iType(b),iFreq(b),iGain(b),iQ(b)}){
            if(h) nova_vst3_param_set(h,idx,norms[idx]);
            if(dev && idx<dev->params.size()){ dev->params[idx].norm=norms[idx];
                char t2[64]=""; if(h) nova_vst3_param_text(h,idx,norms[idx],t2,64); dev->params[idx].value=QString::fromUtf8(t2); } }
        if(onBandChanged) onBandChanged(b); if(onChanged) onChanged(); update(); }

    void mousePressEvent(QMouseEvent* e) override { dragBand=hit(e->pos()); if(dragBand>=0){hoverBand=dragBand;update();} }
    void mouseMoveEvent(QMouseEvent* e) override {
        if(dragBand<0){ int h=hit(e->pos()); if(h!=hoverBand){hoverBand=h;update();} return; }
        int b=dragBand; norms[iFreq(b)]=normFreq(freqAtX(e->pos().x()));
        if(!flatBand(b)) norms[iGain(b)]=normGain(gainAtY(e->pos().y()));
        commit(b); }
    void mouseReleaseEvent(QMouseEvent*) override { dragBand=-1; }
    void wheelEvent(QWheelEvent* e) override { int b=dragBand>=0?dragBand:hit(e->position()); if(b<0)b=hoverBand; if(b<0){e->ignore();return;}
        double q=qOf(b)*(e->angleDelta().y()>0?1.12:0.89); q=qBound(0.3,q,8.0);
        norms[iQ(b)]=(q-0.3)/(8.0-0.3); commit(b); e->accept(); }
    void mouseDoubleClickEvent(QMouseEvent* e) override { int b=hit(e->pos()); if(b<0)return;
        norms[iType(b)]=(typeOf(b)==0?3.0:0.0)/5.0; commit(b); }   // doble clic: alterna Off / Campana

    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.setRenderHint(QPainter::Antialiasing);
        int W=width(),H=height(); QRectF r=plot(); (void)W;
        QLinearGradient bg(0,0,0,H); bg.setColorAt(0,QColor(0x16,0x17,0x1d)); bg.setColorAt(1,QColor(0x0d,0x0d,0x11));
        g.fillRect(rect(),bg);
        g.fillRect(r,QColor(0x0a,0x0b,0x0f));
        if(!ready()){ g.setPen(QColor(0x2c,0x2c,0x34)); g.drawRect(r); return; }   // aún sin datos: no dibujar curvas
        // rejilla de frecuencia (log)
        double fg_[]={20,30,50,100,200,300,500,1000,2000,3000,5000,10000,20000};
        QFont fs=g.font(); fs.setPointSize(8); g.setFont(fs);
        for(double f: fg_){ double x=xFreq(f); bool major=(f==100||f==1000||f==10000);
            g.setPen(QColor(255,255,255, major?34:16)); g.drawLine(QPointF(x,r.top()),QPointF(x,r.bottom()));
            if(major){ g.setPen(QColor(0x8a,0x8a,0x98)); QString t=f>=1000?QString::number(f/1000)+"k":QString::number((int)f);
                g.drawText(QRectF(x-24,r.bottom()+4,48,16),Qt::AlignHCenter,t); } }
        // rejilla de dB
        for(int db=-18;db<=18;db+=6){ double y=yGain(db); bool zero=(db==0);
            g.setPen(QColor(255,255,255, zero?60:18)); g.drawLine(QPointF(r.left(),y),QPointF(r.right(),y));
            g.setPen(QColor(0x8a,0x8a,0x98)); g.drawText(QRectF(2,y-8,42,16),Qt::AlignRight|Qt::AlignVCenter, (db>0?"+":"")+QString::number(db)); }
        g.setClipRect(r);
        int step=2;
        // curvas individuales (tenues, color de banda)
        for(int b=0;b<NB;b++){ if(typeOf(b)==0) continue; QPainterPath p;
            for(int x=(int)r.left();x<=r.right();x+=step){ double db=bandDb(b,freqAtX(x)); double y=yGain(qBound(-24.0,db,24.0));
                if(x==(int)r.left()) p.moveTo(x,y); else p.lineTo(x,y); }
            g.setPen(QPen(QColor(bandCol[b].red(),bandCol[b].green(),bandCol[b].blue(),90),1.2)); g.drawPath(p); }
        // curva total (brillante + relleno degradado)
        QPainterPath tot, fill; double y0=yGain(0);
        for(int x=(int)r.left();x<=r.right();x+=step){ double db=totalDb(freqAtX(x)); double y=yGain(qBound(-24.0,db,24.0));
            if(x==(int)r.left()){ tot.moveTo(x,y); fill.moveTo(x,y0); fill.lineTo(x,y);} else { tot.lineTo(x,y); fill.lineTo(x,y);} }
        fill.lineTo(r.right(),y0);
        QLinearGradient fgd(0,r.top(),0,r.bottom()); fgd.setColorAt(0,QColor(0x5a,0xc8,0xff,70)); fgd.setColorAt(0.5,QColor(0x5a,0xc8,0xff,26)); fgd.setColorAt(1,QColor(0x5a,0xc8,0xff,70));
        g.fillPath(fill,fgd);
        g.setPen(QPen(QColor(0xdf,0xef,0xff),2.0)); g.drawPath(tot);
        g.setClipping(false);
        // nodos de banda
        for(int b=0;b<NB;b++){ int t=typeOf(b); double x=xFreq(freqOf(b)); double y=flatBand(b)?yGain(0):yGain(gainOf(b));
            bool act=(b==hoverBand||b==dragBand); double rad=act?9.0:7.0; QColor col=bandCol[b];
            if(t==0) col=QColor(0x55,0x55,0x5e);
            if(act){ g.setPen(Qt::NoPen); g.setBrush(QColor(col.red(),col.green(),col.blue(),60)); g.drawEllipse(QPointF(x,y),rad+6,rad+6); }
            g.setPen(QPen(QColor(10,10,14),2)); g.setBrush(col); g.drawEllipse(QPointF(x,y),rad,rad);
            g.setPen(QColor(10,10,14)); QFont nf=g.font(); nf.setPointSize(8); nf.setBold(true); g.setFont(nf);
            g.drawText(QRectF(x-rad,y-rad,rad*2,rad*2),Qt::AlignCenter,QString::number(b+1)); }
        // luz que recorre la curva de respuesta (animado)
        { double u=fmod(animT*0.12,1.0); double x=r.left()+u*r.width();
          double hz=freqAtX(x); double y=yGain(qBound(-24.0,totalDb(hz),24.0));
          g.setPen(Qt::NoPen); g.setBrush(QColor(0xdf,0xef,0xff,60)); g.drawEllipse(QPointF(x,y),9,9);
          g.setBrush(QColor(0xff,0xff,0xff,230)); g.drawEllipse(QPointF(x,y),3,3); }
        // marco
        g.setPen(QColor(0x2c,0x2c,0x34)); g.setBrush(Qt::NoBrush); g.drawRect(r);
    }
};

inline void novaShowEQEditor(QWidget* parent, const QString& pluginName,
                             std::function<NovaVst3*()> resolve, Device* dev, std::function<void()> onChanged){
    NovaVst3* h0=resolve();
    if(!h0){ if(parent) if(QMainWindow*mw=qobject_cast<QMainWindow*>(parent->window())) mw->statusBar()->showMessage("Pon el plugin en una pista y pulsa reproducir para abrir su pantalla",4000); return; }
    int np=nova_vst3_param_count(h0);
    QDialog* dl=new QDialog(parent); dl->setWindowTitle(pluginName+" \u2014 NovaDAW");
    dl->setAttribute(Qt::WA_DeleteOnClose); dl->resize(880,610);
    dl->setStyleSheet("QDialog{background:#0e0e12;} QLabel{color:#cfcfd6;}"
        "QComboBox{background:#1b1b22;color:#e0e0e6;border:1px solid #33333c;border-radius:4px;padding:3px 6px;}"
        "QComboBox QAbstractItemView{background:#1b1b22;color:#e0e0e6;selection-background-color:#3a6ea5;}");
    QVBoxLayout* v=new QVBoxLayout(dl); v->setContentsMargins(14,12,14,12); v->setSpacing(10);
    if(dev && dev->params.size()<np) dev->params.resize(np);

    // ---------- cabecera ----------
    QWidget* hdr=new QWidget; QHBoxLayout* hl=new QHBoxLayout(hdr); hl->setContentsMargins(0,0,0,0);
    QLabel* title=new QLabel("NovaEQGrafico");  title->setStyleSheet("color:#ffffff;font-size:16px;font-weight:bold;letter-spacing:1px;");
    QLabel* sub=new QLabel("ECUALIZADOR PARAM\u00c9TRICO \u00b7 6 BANDAS"); sub->setStyleSheet("color:#6f6f80;font-size:10px;letter-spacing:2px;");
    QVBoxLayout* tv=new QVBoxLayout; tv->setSpacing(1); tv->addWidget(title); tv->addWidget(sub);
    hl->addLayout(tv); hl->addStretch();
    QLabel* outRead=new QLabel; outRead->setStyleSheet("color:#dfeeff;font-size:12px;font-weight:bold;");
    QLabel* outCap=new QLabel("SALIDA"); outCap->setStyleSheet("color:#6f6f80;font-size:9px;letter-spacing:2px;");
    QVBoxLayout* ov=new QVBoxLayout; ov->setSpacing(1); ov->addWidget(outCap,0,Qt::AlignRight); ov->addWidget(outRead,0,Qt::AlignRight);
    hl->addLayout(ov);
    v->addWidget(hdr);

    // ---------- barra de presets (se rellena más abajo) ----------
    QWidget* tb=new QWidget; QHBoxLayout* tbl=new QHBoxLayout(tb); tbl->setContentsMargins(0,0,0,2); tbl->setSpacing(6);
    v->addWidget(tb);

    // ---------- gráfica ----------
    EQGraph* gr=new EQGraph; gr->np=np; gr->norms.resize(np);
    for(int i=0;i<np;i++) gr->norms[i]=nova_vst3_param_get(h0,i);
    gr->resolve=resolve; gr->dev=dev; gr->onChanged=onChanged;
    v->addWidget(gr,1);

    // ---------- fila de 6 bandas ----------
    // punteros estables en heap (las lambdas los capturan por valor, sin colgar)
    struct EQCards { QLabel* hz[6]; QLabel* db[6]; QLabel* q[6]; QComboBox* tipo[6]; QLabel* out; };
    EQCards* C=new EQCards(); C->out=outRead;
    auto bandColCss=[gr](int b){ QColor c=gr->bandCol[b]; return QString("rgb(%1,%2,%3)").arg(c.red()).arg(c.green()).arg(c.blue()); };
    auto refreshBand=[=](int b){
        NovaVst3* h=resolve(); if(!h) return; char t[64];
        t[0]=0; nova_vst3_param_text(h,b*4+1,gr->norms[b*4+1],t,64); C->hz[b]->setText(QString::fromUtf8(t));
        t[0]=0; nova_vst3_param_text(h,b*4+2,gr->norms[b*4+2],t,64); C->db[b]->setText(QString::fromUtf8(t)+" dB");
        t[0]=0; nova_vst3_param_text(h,b*4+3,gr->norms[b*4+3],t,64); C->q[b]->setText(QString("Q ")+QString::fromUtf8(t));
        int idx=qBound(0,(int)(gr->norms[b*4+0]*5.0+0.5),5); if(C->tipo[b]->currentIndex()!=idx){ QSignalBlocker bl(C->tipo[b]); C->tipo[b]->setCurrentIndex(idx); }
    };
    auto refreshOut=[=](){ NovaVst3* h=resolve(); if(!h)return; char t[64]=""; nova_vst3_param_text(h,24,gr->norms[24],t,64); C->out->setText(QString::fromUtf8(t)+" dB"); };
    QWidget* row=new QWidget; QHBoxLayout* rl=new QHBoxLayout(row); rl->setContentsMargins(0,0,0,0); rl->setSpacing(8);
    int tsteps=nova_vst3_param_step(h0,0);
    for(int b=0;b<6;b++){
        QFrame* card=new QFrame; card->setStyleSheet(QString("QFrame{background:#15151b;border:1px solid #26262e;border-top:2px solid %1;border-radius:6px;}").arg(bandColCss(b)));
        QVBoxLayout* cl=new QVBoxLayout(card); cl->setContentsMargins(8,6,8,8); cl->setSpacing(3);
        QLabel* cap=new QLabel(QString("BANDA %1").arg(b+1)); cap->setStyleSheet(QString("color:%1;font-size:10px;font-weight:bold;letter-spacing:1px;border:0;").arg(bandColCss(b)));
        QComboBox* combo=new QComboBox; for(int s=0;s<=tsteps;s++){ char tt[64]=""; nova_vst3_param_text(h0,b*4+0,tsteps>0?(double)s/tsteps:0,tt,64); combo->addItem(QString::fromUtf8(tt)); }
        combo->setStyleSheet("border:1px solid #33333c;");
        QLabel* lf=new QLabel; lf->setStyleSheet("color:#d6d6de;font-size:11px;border:0;");
        QLabel* lg=new QLabel; lg->setStyleSheet("color:#aeb0ba;font-size:11px;border:0;");
        QLabel* lq=new QLabel; lq->setStyleSheet("color:#8f90a0;font-size:10px;border:0;");
        C->hz[b]=lf; C->db[b]=lg; C->q[b]=lq; C->tipo[b]=combo;
        cl->addWidget(cap); cl->addWidget(combo); cl->addWidget(lf); cl->addWidget(lg); cl->addWidget(lq);
        rl->addWidget(card);
        QObject::connect(combo,QOverload<int>::of(&QComboBox::currentIndexChanged),[=](int idx){
            double nv=tsteps>0?(double)idx/tsteps:0; gr->norms[b*4+0]=nv;
            if(NovaVst3* hh=resolve()) nova_vst3_param_set(hh,b*4+0,nv);
            if(dev && b*4+0<dev->params.size()){ dev->params[b*4+0].norm=nv; char tt[64]=""; if(NovaVst3*hr=resolve())nova_vst3_param_text(hr,b*4+0,nv,tt,64); dev->params[b*4+0].value=QString::fromUtf8(tt);} 
            gr->update(); refreshBand(b); if(onChanged) onChanged();
        });
    }
    v->addWidget(row);

    // ---------- PRESETS (sobre todo de voz) ----------
    // t: 0 Off,1 PasoAlto,2 ShelfBajo,3 Campana,4 ShelfAlto,5 PasoBajo
    struct EqPre { const char* name; int t[6]; double f[6]; double g[6]; double q[6]; double out; };
    static const EqPre PRE[]={
      {"Plano (reinicio)",           {0,0,0,0,0,0},        {40,120,500,2500,8000,16000}, {0,0,0,0,0,0},            {0.7,0.7,1,1,0.7,0.7}, 0},
      {"Voz neutra (correcci\xC3\xB3n)", {1,0,3,3,4,0},    {80,120,300,4000,12000,16000},{0,0,-1.5,2,1.5,0},       {0.7,0.7,1.0,1.0,0.7,0.7}, 0},
      {"Voz femenina pop",           {1,0,3,3,4,0},        {100,120,350,4000,12000,16000},{0,0,-2,3,3.5,0},        {0.7,0.7,1.2,1.0,0.7,0.7}, 0},
      {"Voz masculina pop",          {1,0,3,3,4,0},        {80,120,300,3000,11000,16000},{0,0,-2,3,2.5,0},         {0.7,0.7,1.2,1.0,0.7,0.7}, 0},
      {"Soprano",                    {1,0,3,3,4,0},        {120,120,500,5000,12000,16000},{0,0,-2,3,3,0},          {0.7,0.7,1.4,1.0,0.7,0.7}, 0},
      {"Mezzosoprano",               {1,2,0,3,4,0},        {100,200,500,4000,11000,16000},{0,1,0,2.5,2,0},         {0.7,0.7,1,1.0,0.7,0.7}, 0},
      {"Contralto / Alto",           {1,2,3,3,0,0},        {90,180,400,3500,11000,16000},{0,1.5,-1.5,2,0,0},       {0.7,0.7,1.2,1.0,0.7,0.7}, 0},
      {"Tenor",                      {1,2,0,3,4,0},        {90,160,400,3000,10000,16000},{0,1.5,0,2.5,2,0},        {0.7,0.7,1,1.0,0.7,0.7}, 0},
      {"Bar\xC3\xADtono",            {1,2,3,3,0,0},        {70,120,350,2500,10000,16000},{0,2,-2,2,0,0},           {0.7,0.7,1.2,1.0,0.7,0.7}, 0},
      {"Bajo (voz grave)",           {1,2,3,3,0,0},        {60,100,300,2000,10000,16000},{0,2.5,-2,1.5,0,0},       {0.7,0.7,1.2,1.0,0.7,0.7}, 0},
      {"Voz c\xC3\xA1lida",          {1,2,3,0,0,0},        {70,180,2500,4000,10000,16000},{0,2.5,-1.5,0,0,0},      {0.7,0.7,1.2,1,0.7,0.7}, 0},
      {"Voz brillante",              {1,0,0,3,4,0},        {90,120,500,5000,12000,16000},{0,0,0,3,4,0},            {0.7,0.7,1,1.0,0.7,0.7}, 0},
      {"Voz aireada",                {1,0,0,3,4,0},        {90,120,500,6000,12000,16000},{0,0,0,2,5,0},            {0.7,0.7,1,1.0,0.7,0.7}, 0},
      {"Voz con cuerpo",             {1,2,0,3,0,0},        {60,150,500,3000,10000,16000},{0,3,0,1.5,0,0},          {0.7,0.7,1,1.0,0.7,0.7}, 0},
      {"Voz potente (en la cara)",   {1,2,0,3,4,0},        {80,150,500,2000,11000,16000},{0,2,0,3,2,0},            {0.7,0.7,1,1.2,0.7,0.7}, 0},
      {"Voz radiof\xC3\xB3nica",     {1,2,0,3,4,5},        {100,120,500,3000,10000,16000},{0,2,0,2.5,2,0},         {0.7,0.7,1,1.0,0.7,0.7}, 0},
      {"Locutor grave",             {1,2,3,3,0,0},        {50,120,400,2000,10000,16000},{0,3,-2,2,0,0},           {0.7,0.7,1.2,1.1,0.7,0.7}, 0},
      {"Rap / voz hablada",          {1,0,3,3,4,0},        {90,120,400,2500,10000,16000},{0,0,-1.5,3,2,0},         {0.7,0.7,1.2,1.0,0.7,0.7}, 0},
      {"Coros (al fondo)",           {1,0,3,0,4,5},        {120,120,500,4000,10000,15000},{0,0,-2,0,2,0},          {0.7,0.7,1.2,1,0.7,0.7}, 0},
      {"Susurro \xC3\xADntimo",      {1,0,0,3,4,0},        {100,120,500,6000,13000,16000},{0,0,0,3,4,0},           {0.7,0.7,1,1.0,0.7,0.7}, 0},
      {"Voz nasal (corrige)",        {1,0,3,3,0,0},        {90,120,1000,4000,10000,16000},{0,0,-3,2,0,0},          {0.7,0.7,2.5,1.0,0.7,0.7}, 0},
      {"Quitar caja (boxiness)",     {1,0,3,0,0,0},        {80,120,400,2500,10000,16000},{0,0,-4,0,0,0},           {0.7,0.7,2.0,1,0.7,0.7}, 0},
      {"Quitar sibilancia (de-ess)", {0,0,0,3,0,0},        {80,120,500,7000,10000,16000},{0,0,0,-3,0,0},           {0.7,0.7,1,3.0,0.7,0.7}, 0},
      {"Tel\xC3\xA9fono / lo-fi",    {1,0,0,0,0,5},        {400,120,500,2500,10000,3000}, {0,0,0,0,0,0},           {0.7,0.7,1,1,0.7,0.7}, 0},
      {"Voz P13 \u2014 correcci\xC3\xB3n",{1,3,3,3,4,0},   {110,250,900,3500,11000,16000},{0,-3,-2,4,5,0},         {0.7,1.2,1.0,1.2,0.7,0.7}, 0},
      {"Voz P13 \u2014 brillo+aire",  {1,3,0,3,4,0},       {100,250,900,4000,12000,16000},{0,-2,0,3,7,0},          {0.7,1.2,1.0,1.2,0.7,0.7}, 0},
      {"Voz P13 \u2014 presencia",    {1,3,3,3,4,0},       {120,110,300,3000,10000,16000},{0,-3,-3,5,4,0},         {0.7,1.5,1.2,1.3,0.7,0.7}, 0},
      {"Guitarra Mezcla \u2014 cuerpo",{1,3,3,3,4,0},      {90,300,900,3000,10000,16000}, {0,-2,-1,2,4,0},         {0.7,1.0,1.0,1.2,0.7,0.7}, 0},
      {"Guitarra Mezcla \u2014 limpieza",{1,3,3,0,4,0},    {105,250,900,3000,10000,16000},{0,-4,-2,0,3,0},         {0.7,1.4,1.2,1.0,0.7,0.7}, 0},
      {"Guitarra Mezcla \u2014 brillante",{1,3,0,3,4,0},   {95,300,900,3000,10000,16000}, {0,-2,0,3,5,0},          {0.7,1.0,1.0,1.2,0.7,0.7}, 0},
      {"Voz grabaci\xC3\xB3n \u2014 a medida",{1,3,3,3,4,0},{110,105,250,3000,11000,16000},{0,-3,-3,5,6,0},        {0.7,1.4,1.2,1.3,0.7,0.7}, 0},
      {"Voz grabaci\xC3\xB3n \u2014 aire",{1,3,0,3,4,0},   {110,105,250,4000,12000,16000},{0,-3,0,3,7,0},          {0.7,1.4,1.0,1.2,0.7,0.7}, 0},
      {"Guitarra grabaci\xC3\xB3n \u2014 cuerpo",{1,3,3,3,4,0},{85,410,250,3000,10000,16000},{0,-3,-2,3,5,0},     {0.7,1.2,1.0,1.2,0.7,0.7}, 0},
      {"Guitarra grabaci\xC3\xB3n \u2014 limpieza",{1,3,3,0,4,0},{90,410,250,3000,10000,16000},{0,-4,-3,0,4,0},   {0.7,1.4,1.2,1.0,0.7,0.7}, 0},
      {"Guitarra base \u2014 cuerpo",  {1,3,3,3,4,5},{80,182,320,2800,9000,15000},{0,-4,-2,3,2,0},    {0.7,1.4,1.0,1.1,0.7,0.7}, 0},
      {"Guitarra base \u2014 brillante",{1,3,3,3,4,5},{85,182,320,2800,9000,14000},{0,-4,-2,2.5,3,0}, {0.7,1.4,1.0,1.1,0.7,0.7}, 0},
      {"Guitarra base \u2014 limpieza",{1,3,3,0,0,5},{90,182,320,3000,10000,13000},{0,-5,-3,0,0,0},   {0.7,1.5,1.2,1.0,0.7,0.7}, 0},
      {"Guitarra base \u2014 presencia",{1,3,3,3,0,5},{80,182,450,2500,10000,14000},{0,-4,-2,3.5,0,0},{0.7,1.4,1.1,1.2,0.7,0.7}, 0},
    };
    int nPre=(int)(sizeof(PRE)/sizeof(PRE[0]));
    auto nType=[](int t){return t/5.0;};
    // convierte la tabla de fábrica (valores físicos) a presets normalizados
    QVector<NovaPreset> factory;
    for(int pi=0; pi<nPre; pi++){ const EqPre& P=PRE[pi]; NovaPreset np2; np2.name=QString::fromUtf8(P.name);
        for(int b=0;b<6;b++){ np2.set.push_back(qMakePair(b*4+0,nType(P.t[b]))); np2.set.push_back(qMakePair(b*4+1,gr->normFreq(P.f[b])));
            np2.set.push_back(qMakePair(b*4+2,gr->normGain(P.g[b]))); double q=qBound(0.3,P.q[b],8.0); np2.set.push_back(qMakePair(b*4+3,(q-0.3)/(8.0-0.3))); }
        np2.set.push_back(qMakePair(24,qBound(0.0,(P.out+24.0)/48.0,1.0))); factory.push_back(np2); }
    auto applyEQ=[=](const NovaPreset& P){ NovaVst3* h=resolve();
        for(const QPair<int,double>& pr: P.set){ int i=pr.first; double nv=pr.second; if(i<0||i>=25) continue; gr->norms[i]=nv;
            if(h) nova_vst3_param_set(h,i,nv);
            if(dev && i<dev->params.size()){ dev->params[i].norm=nv; char tt[64]=""; if(h) nova_vst3_param_text(h,i,nv,tt,64); dev->params[i].value=QString::fromUtf8(tt); } }
        for(int b=0;b<6;b++) refreshBand(b); refreshOut(); gr->update(); if(onChanged) onChanged(); };
    auto gatherEQ=[=](){ QVector<double> n; n.reserve(25); for(int i=0;i<25;i++) n.push_back(gr->norms[i]); return n; };
    novaWirePresetBar(tbl, dl, pluginName, QColor(0x5a,0xc8,0xff), factory, gatherEQ, applyEQ);
    tbl->addStretch();

    // ---------- salida + pie ----------
    QWidget* foot=new QWidget; QHBoxLayout* fl=new QHBoxLayout(foot); fl->setContentsMargins(2,0,2,0);
    QLabel* hint=new QLabel("Arrastra los nodos (X = frecuencia, Y = ganancia) \u00b7 rueda = Q \u00b7 doble clic = activar/desactivar banda");
    hint->setStyleSheet("color:#6a6a78;font-size:10px;"); fl->addWidget(hint); fl->addStretch();
    Knob* ko=new Knob("Salida","",gr->norms[24]); ko->setAccent(QColor(0x5a,0xc8,0xff)); ko->rad=14; ko->setFixedSize(72,62);
    ko->onChange=[=](float nv){ gr->setNorm(24,nv); if(NovaVst3*hh=resolve())nova_vst3_param_set(hh,24,nv);
        if(dev&&24<dev->params.size()){dev->params[24].norm=nv; char t2[64]="";if(NovaVst3*hr=resolve())nova_vst3_param_text(hr,24,nv,t2,64);dev->params[24].value=QString::fromUtf8(t2);} 
        refreshOut(); if(onChanged)onChanged(); };
    fl->addWidget(ko);
    v->addWidget(foot);

    // sincroniza etiquetas cuando se arrastra un nodo
    gr->onBandChanged=[=](int b){ refreshBand(b); };
    for(int b=0;b<6;b++) refreshBand(b);
    refreshOut();
    // inicializa entradas del Device para todos los parámetros
    if(dev) for(int i=0;i<np&&i<dev->params.size();i++){ char nm[64]="",un[32]=""; double df=0; nova_vst3_param_info(h0,i,nm,64,un,32,&df);
        char tx[64]=""; nova_vst3_param_text(h0,i,gr->norms[i],tx,64); dev->params[i].name=QString::fromUtf8(nm); dev->params[i].norm=gr->norms[i]; dev->params[i].value=QString::fromUtf8(tx); }
    dl->show();
}

// ======================================================================
//  REGISTRO DE PRESETS POR PLUGIN (valores normalizados 0..1)
//  Cada preset: nombre + lista de (índice de parámetro -> valor normalizado).
//  Los parámetros no listados conservan su valor actual.
// ======================================================================
inline QVector<NovaPreset> novaPresetsFor(const QString& pn){
    QString s=pn.toLower(); QVector<NovaPreset> R;
    auto P=[&](const char* nm, std::initializer_list<QPair<int,double>> v){ NovaPreset p; p.name=QString::fromUtf8(nm); p.set=QVector<QPair<int,double>>(v); R.push_back(p); };
    auto sel=[](int i,int n){ return n>1? (double)i/(n-1):0.0; };
    auto pct=[](double v){ return v/100.0; };
    auto lin=[](double v,double lo,double hi){ return (v-lo)/(hi-lo); };
    auto logf=[](double v,double lo,double hi){ return log(v/lo)/log(hi/lo); };
    if(s.contains("fet")){ // Entrada0-24,Salida-12..12,Ataque%,Release%,Ratio(0-4),Mezcla%
        auto E=[&](double v){return lin(v,0,24);}; auto S=[&](double v){return lin(v,-12,12);};
        P("Voz suave",        {{0,E(11)},{1,S(-3)},{2,pct(25)},{3,pct(45)},{4,sel(0,5)},{5,pct(100)}});
        P("Voz agresiva",     {{0,E(18)},{1,S(-5)},{2,pct(12)},{3,pct(30)},{4,sel(1,5)},{5,pct(100)}});
        P("Bajo s\xC3\xB3lido",{{0,E(12)},{1,S(-2)},{2,pct(35)},{3,pct(55)},{4,sel(0,5)},{5,pct(100)}});
        P("Bater\xC3\xADa punch",{{0,E(14)},{1,S(-2)},{2,pct(65)},{3,pct(20)},{4,sel(0,5)},{5,pct(60)}});
        P("Aplastar (Todos)", {{0,E(20)},{1,S(-6)},{2,pct(10)},{3,pct(45)},{4,sel(4,5)},{5,pct(100)}});
        P("Pump paralelo",    {{0,E(16)},{1,S(-2)},{2,pct(5)}, {3,pct(35)},{4,sel(3,5)},{5,pct(40)}});
        P("Voz P13 \u2014 a medida",{{0,E(14)},{1,S(-3)},{2,pct(20)},{3,pct(45)},{4,sel(0,5)},{5,pct(100)}});
        P("Guitarra Mezcla \u2014 a medida",{{0,E(15)},{1,S(-3)},{2,pct(15)},{3,pct(35)},{4,sel(1,5)},{5,pct(70)}});
    } else if(s.contains("opto")){ // Reduccion%,Ganancia-6..24,Modo(0-1),Enfasis%,Mezcla%
        auto G=[&](double v){return lin(v,-6,24);};
        P("Voz suave",   {{0,pct(45)},{1,G(6)},{2,sel(0,2)},{3,pct(0)}, {4,pct(100)}});
        P("Voz pegada",  {{0,pct(65)},{1,G(8)},{2,sel(0,2)},{3,pct(30)},{4,pct(100)}});
        P("Ac\xC3\xBAstica dulce",{{0,pct(40)},{1,G(5)},{2,sel(0,2)},{3,pct(20)},{4,pct(100)}});
        P("Bus glue",    {{0,pct(30)},{1,G(3)},{2,sel(0,2)},{3,pct(0)}, {4,pct(100)}});
        P("Limitar picos",{{0,pct(55)},{1,G(4)},{2,sel(1,2)},{3,pct(0)},{4,pct(100)}});
        P("Voz P13 \u2014 a medida",{{0,pct(50)},{1,G(6)},{2,sel(0,2)},{3,pct(25)},{4,pct(100)}});
        P("Guitarra Mezcla \u2014 a medida",{{0,pct(40)},{1,G(4)},{2,sel(0,2)},{3,pct(10)},{4,pct(100)}});
    } else if(s.contains("pultec")){ // LB0-14,LA0-14,FGraves(0-3),HB0-16,FAgudos(0-6),Ancho%,HC0-16,FCorte(0-2),Salida-12..12
        auto Lb=[&](double v){return lin(v,0,14);}; auto Hb=[&](double v){return lin(v,0,16);}; auto O=[&](double v){return lin(v,-12,12);};
        P("Brillo de voz",     {{0,Lb(2)},{1,Lb(1)},{2,sel(2,4)},{3,Hb(6)},{4,sel(2,7)},{5,pct(40)},{6,Hb(0)},{7,sel(1,3)},{8,O(0)}});
        P("Aire masterizado",  {{0,Lb(3)},{1,Lb(2)},{2,sel(1,4)},{3,Hb(4)},{4,sel(5,7)},{5,pct(30)},{6,Hb(0)},{7,sel(1,3)},{8,O(0)}});
        P("Graves gordos",     {{0,Lb(5)},{1,Lb(3)},{2,sel(2,4)},{3,Hb(2)},{4,sel(3,7)},{5,pct(50)},{6,Hb(0)},{7,sel(1,3)},{8,O(0)}});
        P("Truco Pultec graves",{{0,Lb(7)},{1,Lb(6)},{2,sel(2,4)},{3,Hb(0)},{4,sel(2,7)},{5,pct(50)},{6,Hb(0)},{7,sel(1,3)},{8,O(0)}});
        P("Presencia guitarra",{{0,Lb(1)},{1,Lb(0)},{2,sel(3,4)},{3,Hb(5)},{4,sel(2,7)},{5,pct(50)},{6,Hb(0)},{7,sel(1,3)},{8,O(0)}});
        P("Suavizar agudos",   {{0,Lb(0)},{1,Lb(0)},{2,sel(2,4)},{3,Hb(0)},{4,sel(2,7)},{5,pct(40)},{6,Hb(5)},{7,sel(2,3)},{8,O(0)}});
        P("Voz P13 \u2014 brillo", {{0,Lb(1)},{1,Lb(2)},{2,sel(2,4)},{3,Hb(6)},{4,sel(4,7)},{5,pct(40)},{6,Hb(0)},{7,sel(1,3)},{8,O(0)}});
        P("Guitarra Mezcla \u2014 aire",{{0,Lb(2)},{1,Lb(2)},{2,sel(2,4)},{3,Hb(4)},{4,sel(3,7)},{5,pct(40)},{6,Hb(0)},{7,sel(1,3)},{8,O(0)}});
    } else if(s.contains("glue")){ // Umbral-40..0,Ratio(0-2),Ataque(0-4),Release(0-4),Makeup0-20,Mezcla%
        auto T=[&](double v){return lin(v,-40,0);}; auto M=[&](double v){return lin(v,0,20);};
        P("Pegamento de mezcla",{{0,T(-18)},{1,sel(0,3)},{2,sel(4,5)},{3,sel(4,5)},{4,M(2)},{5,pct(100)}});
        P("Bus de bater\xC3\xADa",{{0,T(-20)},{1,sel(1,3)},{2,sel(3,5)},{3,sel(1,5)},{4,M(4)},{5,pct(100)}});
        P("Master suave",       {{0,T(-14)},{1,sel(0,3)},{2,sel(4,5)},{3,sel(4,5)},{4,M(1)},{5,pct(100)}});
        P("Aplastar bus",       {{0,T(-24)},{1,sel(2,3)},{2,sel(1,5)},{3,sel(0,5)},{4,M(6)},{5,pct(100)}});
        P("Paralelo (NY)",      {{0,T(-26)},{1,sel(2,3)},{2,sel(2,5)},{3,sel(1,5)},{4,M(3)},{5,pct(40)}});
    } else if(s.contains("sidechain")){ // Umbral-48..0,Ratio1-20,Ataque%,Release%,KeyHP20-2000,KeyLP200-20000,Escuchar(0-1),Makeup0-20,Mezcla%
        auto T=[&](double v){return lin(v,-48,0);}; auto Ra=[&](double v){return lin(v,1,20);}; auto M=[&](double v){return lin(v,0,20);};
        P("Ducking EDM (bombo)",{{0,T(-30)},{1,Ra(6)}, {2,pct(5)}, {3,pct(30)},{4,logf(80,20,2000)}, {5,logf(16000,200,20000)},{6,sel(0,2)},{7,M(0)},{8,pct(100)}});
        P("Bombeo fuerte",      {{0,T(-36)},{1,Ra(10)},{2,pct(2)}, {3,pct(25)},{4,logf(60,20,2000)}, {5,logf(16000,200,20000)},{6,sel(0,2)},{7,M(0)},{8,pct(100)}});
        P("De-ess lateral",     {{0,T(-28)},{1,Ra(8)}, {2,pct(1)}, {3,pct(15)},{4,logf(4000,20,2000)},{5,logf(12000,200,20000)},{6,sel(0,2)},{7,M(0)},{8,pct(100)}});
        P("Sutil pop",          {{0,T(-24)},{1,Ra(4)}, {2,pct(10)},{3,pct(35)},{4,logf(100,20,2000)},{5,logf(16000,200,20000)},{6,sel(0,2)},{7,M(0)},{8,pct(80)}});
    } else if(s.contains("tune")){ // Escala(0-4),Tonica(0-11),Velocidad%,Cantidad%,Formante%,Mezcla%
        P("Afinaci\xC3\xB3n natural",{{0,sel(0,5)},{2,pct(60)},{3,pct(100)},{4,pct(50)},{5,pct(100)}});
        P("Rob\xC3\xB3tico (T-Pain)",{{0,sel(0,5)},{2,pct(100)},{3,pct(100)},{4,pct(50)},{5,pct(100)}});
        P("Correcci\xC3\xB3n sutil", {{0,sel(1,5)},{2,pct(40)},{3,pct(80)},{4,pct(50)},{5,pct(100)}});
        P("Voz grave (hombre)",      {{0,sel(0,5)},{2,pct(70)},{3,pct(100)},{4,pct(35)},{5,pct(100)}});
        P("Voz aguda (mujer)",       {{0,sel(0,5)},{2,pct(70)},{3,pct(100)},{4,pct(65)},{5,pct(100)}});
        P("Coros duros",             {{0,sel(0,5)},{2,pct(100)},{3,pct(100)},{4,pct(50)},{5,pct(100)}});
        P("Escala Mayor",            {{0,sel(1,5)},{2,pct(70)},{3,pct(100)},{4,pct(50)},{5,pct(100)}});
        P("Escala menor",            {{0,sel(2,5)},{2,pct(70)},{3,pct(100)},{4,pct(50)},{5,pct(100)}});
    } else if(s.contains("acust")){ // Estilo(0-5),Cuerpo dB-6..6,Brillo%,Presencia%,Comp%,Espacio%,Mezcla%
        auto C=[&](double v){return lin(v,-6,6);};
        P("Rasgueo brillante",{{0,sel(0,6)},{1,C(0)},{2,pct(60)},{3,pct(55)},{4,pct(40)},{5,pct(35)},{6,pct(100)}});
        P("Punteo c\xC3\xA1lido",{{0,sel(1,6)},{1,C(2)},{2,pct(35)},{3,pct(50)},{4,pct(35)},{5,pct(30)},{6,pct(100)}});
        P("Fingerstyle \xC3\xADntimo",{{0,sel(2,6)},{1,C(1)},{2,pct(45)},{3,pct(55)},{4,pct(45)},{5,pct(40)},{6,pct(100)}});
        P("Brillante aire",   {{0,sel(3,6)},{1,C(-1)},{2,pct(70)},{3,pct(55)},{4,pct(35)},{5,pct(35)},{6,pct(100)}});
        P("C\xC3\xA1lido cuerpo",{{0,sel(4,6)},{1,C(3)},{2,pct(30)},{3,pct(45)},{4,pct(40)},{5,pct(30)},{6,pct(100)}});
        P("Directo seco",     {{0,sel(5,6)},{1,C(0)},{2,pct(45)},{3,pct(50)},{4,pct(30)},{5,pct(10)},{6,pct(100)}});
        P("Folk brillante",   {{0,sel(0,6)},{1,C(1)},{2,pct(70)},{3,pct(55)},{4,pct(40)},{5,pct(35)},{6,pct(100)}});
        P("Bossa c\xC3\xA1lida",{{0,sel(2,6)},{1,C(2)},{2,pct(35)},{3,pct(50)},{4,pct(40)},{5,pct(40)},{6,pct(100)}});
        P("Country twang",    {{0,sel(1,6)},{1,C(0)},{2,pct(65)},{3,pct(60)},{4,pct(40)},{5,pct(25)},{6,pct(100)}});
        P("Balada \xC3\xADntima",{{0,sel(2,6)},{1,C(1)},{2,pct(40)},{3,pct(50)},{4,pct(45)},{5,pct(45)},{6,pct(100)}});
        P("Strumming pop",    {{0,sel(0,6)},{1,C(0)},{2,pct(55)},{3,pct(55)},{4,pct(45)},{5,pct(30)},{6,pct(100)}});
        P("Capo brillante",   {{0,sel(3,6)},{1,C(-1)},{2,pct(75)},{3,pct(55)},{4,pct(35)},{5,pct(30)},{6,pct(100)}});
        P("12 cuerdas",       {{0,sel(0,6)},{1,C(1)},{2,pct(65)},{3,pct(55)},{4,pct(40)},{5,pct(40)},{6,pct(100)}});
        P("Flamenca suave",   {{0,sel(2,6)},{1,C(0)},{2,pct(55)},{3,pct(55)},{4,pct(35)},{5,pct(30)},{6,pct(100)}});
        P("Guitarra Mezcla \u2014 cuerpo",{{0,sel(0,6)},{1,C(-1)},{2,pct(60)},{3,pct(55)},{4,pct(45)},{5,pct(30)},{6,pct(100)}});
        P("Guitarra Mezcla \u2014 brillante",{{0,sel(3,6)},{1,C(-2)},{2,pct(70)},{3,pct(55)},{4,pct(40)},{5,pct(30)},{6,pct(100)}});
        P("Guitarra grabaci\u00f3n \u2014 cuerpo",{{0,sel(0,6)},{1,C(-1)},{2,pct(62)},{3,pct(58)},{4,pct(45)},{5,pct(30)},{6,pct(100)}});
        P("Guitarra grabaci\u00f3n \u2014 brillante",{{0,sel(3,6)},{1,C(-2)},{2,pct(72)},{3,pct(58)},{4,pct(40)},{5,pct(30)},{6,pct(100)}});
        P("Guitarra base \u2014 cuerpo",{{0,sel(3,6)},{1,C(-2)},{2,pct(65)},{3,pct(60)},{4,pct(50)},{5,pct(25)},{6,pct(100)}});
        P("Guitarra base \u2014 brillante",{{0,sel(3,6)},{1,C(-3)},{2,pct(62)},{3,pct(58)},{4,pct(45)},{5,pct(25)},{6,pct(100)}});
        // --- por técnica y estilo ---
        P("Rasgueo \u2014 Pop",        {{0,sel(0,6)},{1,C(0)}, {2,pct(60)},{3,pct(55)},{4,pct(45)},{5,pct(30)},{6,pct(100)}});
        P("Rasgueo \u2014 Folk",       {{0,sel(0,6)},{1,C(1)}, {2,pct(68)},{3,pct(55)},{4,pct(40)},{5,pct(35)},{6,pct(100)}});
        P("Rasgueo \u2014 Country",    {{0,sel(1,6)},{1,C(0)}, {2,pct(65)},{3,pct(60)},{4,pct(40)},{5,pct(20)},{6,pct(100)}});
        P("Rasgueo \u2014 Rock ac\u00fastico",{{0,sel(0,6)},{1,C(1)}, {2,pct(58)},{3,pct(58)},{4,pct(55)},{5,pct(25)},{6,pct(100)}});
        P("Punteo \u2014 Fingerstyle", {{0,sel(2,6)},{1,C(1)}, {2,pct(45)},{3,pct(52)},{4,pct(40)},{5,pct(35)},{6,pct(100)}});
        P("Punteo \u2014 Celta",       {{0,sel(2,6)},{1,C(0)}, {2,pct(58)},{3,pct(55)},{4,pct(35)},{5,pct(40)},{6,pct(100)}});
        P("Punteo \u2014 Travis",      {{0,sel(1,6)},{1,C(1)}, {2,pct(50)},{3,pct(52)},{4,pct(45)},{5,pct(30)},{6,pct(100)}});
        P("Arpegio \u2014 Balada",     {{0,sel(2,6)},{1,C(1)}, {2,pct(42)},{3,pct(50)},{4,pct(45)},{5,pct(45)},{6,pct(100)}});
        P("Arpegio \u2014 Cine",       {{0,sel(2,6)},{1,C(0)}, {2,pct(50)},{3,pct(50)},{4,pct(40)},{5,pct(55)},{6,pct(100)}});
        P("R\u00edtmica \u2014 Funk ac\u00fastico",{{0,sel(5,6)},{1,C(-1)},{2,pct(60)},{3,pct(55)},{4,pct(55)},{5,pct(15)},{6,pct(100)}});
        P("R\u00edtmica \u2014 Reggae", {{0,sel(5,6)},{1,C(0)}, {2,pct(50)},{3,pct(50)},{4,pct(50)},{5,pct(25)},{6,pct(100)}});
        P("Bossa \u2014 Punteo",       {{0,sel(2,6)},{1,C(2)}, {2,pct(38)},{3,pct(50)},{4,pct(45)},{5,pct(40)},{6,pct(100)}});
        P("Percusiva \u2014 Golpe",    {{0,sel(5,6)},{1,C(0)}, {2,pct(55)},{3,pct(60)},{4,pct(50)},{5,pct(20)},{6,pct(100)}});
    } else if(s.contains("electr")){ // Estilo(0-5),Drive%,Tono%,Presencia%,Cuerpo%,Espacio%,Mezcla%
        P("Limpio cristalino",{{0,sel(0,6)},{1,pct(20)},{2,pct(60)},{3,pct(55)},{4,pct(45)},{5,pct(30)},{6,pct(100)}});
        P("Crunch r\xC3\xADtmico",{{0,sel(1,6)},{1,pct(50)},{2,pct(50)},{3,pct(55)},{4,pct(50)},{5,pct(25)},{6,pct(100)}});
        P("Lead cantante",    {{0,sel(2,6)},{1,pct(65)},{2,pct(55)},{3,pct(65)},{4,pct(45)},{5,pct(40)},{6,pct(100)}});
        P("Blues c\xC3\xA1lido",{{0,sel(3,6)},{1,pct(45)},{2,pct(45)},{3,pct(50)},{4,pct(55)},{5,pct(30)},{6,pct(100)}});
        P("Funk brillante",   {{0,sel(4,6)},{1,pct(30)},{2,pct(65)},{3,pct(60)},{4,pct(40)},{5,pct(20)},{6,pct(100)}});
        P("Metal apretado",   {{0,sel(5,6)},{1,pct(80)},{2,pct(45)},{3,pct(60)},{4,pct(45)},{5,pct(20)},{6,pct(100)}});
        P("Surf limpio",      {{0,sel(0,6)},{1,pct(20)},{2,pct(60)},{3,pct(55)},{4,pct(45)},{5,pct(40)},{6,pct(100)}});
        P("Indie jangly",     {{0,sel(0,6)},{1,pct(25)},{2,pct(65)},{3,pct(60)},{4,pct(45)},{5,pct(35)},{6,pct(100)}});
        P("Hard rock",        {{0,sel(1,6)},{1,pct(60)},{2,pct(50)},{3,pct(60)},{4,pct(50)},{5,pct(25)},{6,pct(100)}});
        P("Shred lead",       {{0,sel(2,6)},{1,pct(75)},{2,pct(55)},{3,pct(65)},{4,pct(45)},{5,pct(45)},{6,pct(100)}});
        P("Stoner fuzz",      {{0,sel(5,6)},{1,pct(85)},{2,pct(40)},{3,pct(55)},{4,pct(55)},{5,pct(25)},{6,pct(100)}});
        P("Jazz c\xC3\xA1lido",{{0,sel(0,6)},{1,pct(15)},{2,pct(40)},{3,pct(45)},{4,pct(60)},{5,pct(35)},{6,pct(100)}});
        P("Country clean",    {{0,sel(0,6)},{1,pct(25)},{2,pct(60)},{3,pct(60)},{4,pct(45)},{5,pct(25)},{6,pct(100)}});
        P("Blues lead",       {{0,sel(3,6)},{1,pct(55)},{2,pct(50)},{3,pct(55)},{4,pct(55)},{5,pct(35)},{6,pct(100)}});
        P("Rhythm crunch",    {{0,sel(1,6)},{1,pct(45)},{2,pct(50)},{3,pct(50)},{4,pct(50)},{5,pct(20)},{6,pct(100)}});
        P("Guitarra grabaci\u00f3n \u2014 limpio",{{0,sel(0,6)},{1,pct(25)},{2,pct(62)},{3,pct(58)},{4,pct(45)},{5,pct(30)},{6,pct(100)}});
        P("Guitarra grabaci\u00f3n \u2014 crunch",{{0,sel(1,6)},{1,pct(50)},{2,pct(55)},{3,pct(58)},{4,pct(50)},{5,pct(25)},{6,pct(100)}});
        P("Guitarra base \u2014 limpio",{{0,sel(0,6)},{1,pct(0)},{2,pct(62)},{3,pct(62)},{4,pct(45)},{5,pct(25)},{6,pct(100)}});
        P("Guitarra base \u2014 brillante",{{0,sel(0,6)},{1,pct(0)},{2,pct(68)},{3,pct(62)},{4,pct(45)},{5,pct(25)},{6,pct(100)}});
        // --- por técnica y estilo ---
        P("R\u00edtmica \u2014 Rock",   {{0,sel(1,6)},{1,pct(55)},{2,pct(50)},{3,pct(55)},{4,pct(50)},{5,pct(20)},{6,pct(100)}});
        P("R\u00edtmica \u2014 Funk",   {{0,sel(4,6)},{1,pct(30)},{2,pct(65)},{3,pct(62)},{4,pct(40)},{5,pct(15)},{6,pct(100)}});
        P("R\u00edtmica \u2014 Ska/Reggae",{{0,sel(0,6)},{1,pct(20)},{2,pct(60)},{3,pct(58)},{4,pct(45)},{5,pct(20)},{6,pct(100)}});
        P("R\u00edtmica \u2014 Metal (palm mute)",{{0,sel(5,6)},{1,pct(82)},{2,pct(48)},{3,pct(60)},{4,pct(48)},{5,pct(15)},{6,pct(100)}});
        P("Punteo \u2014 Blues",       {{0,sel(3,6)},{1,pct(50)},{2,pct(48)},{3,pct(55)},{4,pct(55)},{5,pct(35)},{6,pct(100)}});
        P("Punteo \u2014 Rock (lead)", {{0,sel(2,6)},{1,pct(68)},{2,pct(55)},{3,pct(65)},{4,pct(45)},{5,pct(40)},{6,pct(100)}});
        P("Punteo \u2014 Shred",       {{0,sel(2,6)},{1,pct(78)},{2,pct(58)},{3,pct(66)},{4,pct(42)},{5,pct(45)},{6,pct(100)}});
        P("Arpegio \u2014 Limpio",     {{0,sel(0,6)},{1,pct(15)},{2,pct(58)},{3,pct(55)},{4,pct(48)},{5,pct(45)},{6,pct(100)}});
        P("Rasgueo \u2014 Pop el\u00e9ctrico",{{0,sel(0,6)},{1,pct(28)},{2,pct(58)},{3,pct(58)},{4,pct(45)},{5,pct(30)},{6,pct(100)}});
        P("Chicken pickin \u2014 Country",{{0,sel(4,6)},{1,pct(25)},{2,pct(68)},{3,pct(62)},{4,pct(40)},{5,pct(20)},{6,pct(100)}});
        P("Comping \u2014 Jazz",       {{0,sel(0,6)},{1,pct(12)},{2,pct(38)},{3,pct(45)},{4,pct(62)},{5,pct(35)},{6,pct(100)}});
        P("Ambiente \u2014 Shoegaze",  {{0,sel(3,6)},{1,pct(45)},{2,pct(55)},{3,pct(50)},{4,pct(50)},{5,pct(60)},{6,pct(100)}});
    } else if(s.contains("espa")){
        // NovaEspanola (layout nuevo, 21 params) AFINADO a la guitarra de referencia.
        // 0 Estilo(0-17) 1 Puerta% 2 Red.ruido% 3 Anti-retumbo(40-180Hz) 4 High-cut(6000-20000Hz)
        // 5 Caja% 6 Cuerpo% 7 Calidez% 8 Definicion% 9 Ataque% 10 Unas% 11 Presencia% 12 Brillo%
        // 13 Aire% 14 Compresion% 15 Madera% 16 Espacio% 17 Tamano% 18 Anchura% 19 Salida(dB) 20 Mezcla%
        auto E=[&](int i){ return sel(i,18); };
        auto Hp=[&](double v){ return lin(v,40,180); };
        auto Hc=[&](double v){ return lin(v,6000,20000); };
        // base "esta guitarra": limpia y equilibrada
        #define ESPBASE {1,pct(72)},{2,pct(60)},{3,Hp(75)},{4,Hc(13000)},{5,pct(55)},{6,pct(50)},{7,pct(45)},{8,pct(52)},{10,pct(52)},{11,pct(55)},{12,pct(42)},{13,pct(35)},{14,pct(25)},{15,pct(12)},{17,pct(45)},{18,pct(50)},{19,lin(0,-18,18)},{20,pct(100)}
        P("Esta guitarra \u2014 Natural",   {{0,E(0)}, ESPBASE,{9,pct(45)},{16,pct(25)}});
        P("Esta guitarra \u2014 Cl\u00e1sica",  {{0,E(1)}, ESPBASE,{9,pct(35)},{16,pct(32)}});
        P("Esta guitarra \u2014 Flamenca",  {{0,E(2)}, {1,pct(72)},{2,pct(62)},{3,Hp(80)},{4,Hc(14000)},{5,pct(62)},{6,pct(45)},{8,pct(60)},{9,pct(80)},{10,pct(70)},{11,pct(62)},{12,pct(50)},{13,pct(40)},{14,pct(30)},{16,pct(18)},{20,pct(100)}});
        P("Esta guitarra \u2014 Rumba",     {{0,E(3)}, ESPBASE,{9,pct(70)},{14,pct(45)},{16,pct(16)}});
        P("Esta guitarra \u2014 Bolero",    {{0,E(4)}, ESPBASE,{6,pct(58)},{9,pct(28)},{16,pct(34)}});
        P("Esta guitarra \u2014 Buler\u00eda",  {{0,E(6)}, {1,pct(74)},{2,pct(62)},{4,Hc(14000)},{5,pct(68)},{8,pct(62)},{9,pct(92)},{10,pct(74)},{11,pct(62)},{12,pct(52)},{14,pct(35)},{16,pct(12)},{20,pct(100)}});
        P("Esta guitarra \u2014 Tr\u00e9molo",  {{0,E(8)}, ESPBASE,{9,pct(22)},{16,pct(40)},{17,pct(60)}});
        P("Esta guitarra \u2014 Punteo",    {{0,E(9)}, ESPBASE,{9,pct(32)},{11,pct(58)},{16,pct(16)}});
        P("Esta guitarra \u2014 Rasgueo",   {{0,E(10)},ESPBASE,{9,pct(78)},{10,pct(62)},{16,pct(18)}});
        P("Esta guitarra \u2014 Picado",    {{0,E(11)},ESPBASE,{9,pct(92)},{10,pct(72)},{12,pct(55)},{16,pct(12)}});
        P("Esta guitarra \u2014 Concierto", {{0,E(12)},ESPBASE,{9,pct(35)},{13,pct(45)},{16,pct(36)},{17,pct(60)}});
        P("Esta guitarra \u2014 C\u00e1lida",   {{0,E(13)},ESPBASE,{6,pct(62)},{7,pct(60)},{11,pct(45)},{12,pct(28)},{13,pct(18)},{16,pct(26)}});
        P("Esta guitarra \u2014 Brillante", {{0,E(14)},{1,pct(70)},{2,pct(55)},{4,Hc(16000)},{5,pct(55)},{8,pct(60)},{10,pct(62)},{11,pct(62)},{12,pct(58)},{13,pct(55)},{16,pct(20)},{20,pct(100)}});
        P("Esta guitarra \u2014 \u00cdntima",   {{0,E(15)},ESPBASE,{9,pct(28)},{12,pct(35)},{13,pct(22)},{16,pct(10)}});
        P("Esta guitarra \u2014 Moderna",   {{0,E(16)},ESPBASE,{9,pct(45)},{14,pct(42)},{16,pct(20)}});
        P("Esta guitarra \u2014 Cercana",   {{0,E(17)},ESPBASE,{5,pct(70)},{9,pct(60)},{16,pct(8)}});
        P("Esta guitarra \u2014 M\u00e1x. limpieza",{{0,E(0)},{1,pct(82)},{2,pct(80)},{3,Hp(90)},{4,Hc(11000)},{5,pct(58)},{8,pct(50)},{9,pct(40)},{11,pct(48)},{12,pct(30)},{13,pct(18)},{16,pct(18)},{20,pct(100)}});
        #undef ESPBASE
    } else if(s.contains("vozlead")||s.contains("voz lead")){ // Voz(0-6),Cuerpo%,Presencia%,Aire%,DeEss%,Comp%,Espacio%,Mezcla%
        P("Nasal corregida",  {{0,sel(0,7)},{1,pct(55)},{2,pct(45)},{3,pct(45)},{4,pct(50)},{5,pct(50)},{6,pct(25)},{7,pct(100)}});
        P("Voz grave",        {{0,sel(1,7)},{1,pct(60)},{2,pct(50)},{3,pct(40)},{4,pct(45)},{5,pct(50)},{6,pct(25)},{7,pct(100)}});
        P("Tenor brillante",  {{0,sel(2,7)},{1,pct(50)},{2,pct(60)},{3,pct(55)},{4,pct(50)},{5,pct(50)},{6,pct(30)},{7,pct(100)}});
        P("Aire pop",         {{0,sel(3,7)},{1,pct(45)},{2,pct(60)},{3,pct(70)},{4,pct(55)},{5,pct(55)},{6,pct(35)},{7,pct(100)}});
        P("Locutor radio",    {{0,sel(4,7)},{1,pct(60)},{2,pct(60)},{3,pct(45)},{4,pct(50)},{5,pct(60)},{6,pct(15)},{7,pct(100)}});
        P("Potente rock",     {{0,sel(5,7)},{1,pct(55)},{2,pct(65)},{3,pct(50)},{4,pct(50)},{5,pct(65)},{6,pct(30)},{7,pct(100)}});
        P("Suave balada",     {{0,sel(6,7)},{1,pct(55)},{2,pct(50)},{3,pct(55)},{4,pct(45)},{5,pct(45)},{6,pct(45)},{7,pct(100)}});
        P("Pop femenino",     {{0,sel(3,7)},{1,pct(45)},{2,pct(60)},{3,pct(65)},{4,pct(60)},{5,pct(55)},{6,pct(35)},{7,pct(100)}});
        P("Pop masculino",    {{0,sel(2,7)},{1,pct(55)},{2,pct(58)},{3,pct(50)},{4,pct(50)},{5,pct(55)},{6,pct(30)},{7,pct(100)}});
        P("Rap seco",         {{0,sel(4,7)},{1,pct(55)},{2,pct(60)},{3,pct(40)},{4,pct(50)},{5,pct(55)},{6,pct(10)},{7,pct(100)}});
        P("Susurro \xC3\xADntimo",{{0,sel(6,7)},{1,pct(50)},{2,pct(55)},{3,pct(65)},{4,pct(55)},{5,pct(40)},{6,pct(40)},{7,pct(100)}});
        P("Voz potente radio",{{0,sel(4,7)},{1,pct(60)},{2,pct(65)},{3,pct(50)},{4,pct(55)},{5,pct(65)},{6,pct(20)},{7,pct(100)}});
        P("Balada \xC3\xADntima", {{0,sel(6,7)},{1,pct(55)},{2,pct(45)},{3,pct(55)},{4,pct(45)},{5,pct(40)},{6,pct(50)},{7,pct(100)}});
        P("Rock potente",     {{0,sel(5,7)},{1,pct(55)},{2,pct(65)},{3,pct(45)},{4,pct(50)},{5,pct(65)},{6,pct(25)},{7,pct(100)}});
        P("Trap autotune",    {{0,sel(0,7)},{1,pct(50)},{2,pct(55)},{3,pct(50)},{4,pct(55)},{5,pct(55)},{6,pct(20)},{7,pct(100)}});
        P("Jazz c\xC3\xA1lido",{{0,sel(1,7)},{1,pct(60)},{2,pct(45)},{3,pct(40)},{4,pct(45)},{5,pct(45)},{6,pct(40)},{7,pct(100)}});
        P("Gospel potente",   {{0,sel(5,7)},{1,pct(55)},{2,pct(60)},{3,pct(55)},{4,pct(50)},{5,pct(60)},{6,pct(45)},{7,pct(100)}});
        P("Indie aireada",    {{0,sel(3,7)},{1,pct(45)},{2,pct(50)},{3,pct(65)},{4,pct(50)},{5,pct(45)},{6,pct(40)},{7,pct(100)}});
        P("Narraci\xC3\xB3n / audiolibro",{{0,sel(4,7)},{1,pct(55)},{2,pct(55)},{3,pct(40)},{4,pct(50)},{5,pct(55)},{6,pct(10)},{7,pct(100)}});
        P("Metal gritado",    {{0,sel(5,7)},{1,pct(55)},{2,pct(70)},{3,pct(40)},{4,pct(50)},{5,pct(70)},{6,pct(20)},{7,pct(100)}});
        P("Soul suave",       {{0,sel(6,7)},{1,pct(55)},{2,pct(50)},{3,pct(55)},{4,pct(45)},{5,pct(45)},{6,pct(45)},{7,pct(100)}});
        P("Voz telef\xC3\xB3nica",{{0,sel(0,7)},{1,pct(40)},{2,pct(55)},{3,pct(35)},{4,pct(50)},{5,pct(50)},{6,pct(10)},{7,pct(100)}});
        P("Country twang",    {{0,sel(2,7)},{1,pct(50)},{2,pct(60)},{3,pct(55)},{4,pct(55)},{5,pct(50)},{6,pct(30)},{7,pct(100)}});
        P("Reggaeton",        {{0,sel(5,7)},{1,pct(55)},{2,pct(60)},{3,pct(45)},{4,pct(55)},{5,pct(60)},{6,pct(25)},{7,pct(100)}});
        P("Voz P13 \u2014 correcci\u00f3n",{{0,sel(3,7)},{1,pct(42)},{2,pct(65)},{3,pct(65)},{4,pct(50)},{5,pct(55)},{6,pct(25)},{7,pct(100)}});
        P("Voz P13 \u2014 presencia",{{0,sel(2,7)},{1,pct(45)},{2,pct(70)},{3,pct(60)},{4,pct(50)},{5,pct(55)},{6,pct(25)},{7,pct(100)}});
        P("Voz P13 \u2014 radio/claridad",{{0,sel(4,7)},{1,pct(48)},{2,pct(65)},{3,pct(55)},{4,pct(50)},{5,pct(60)},{6,pct(15)},{7,pct(100)}});
        P("Voz grabaci\u00f3n \u2014 correcci\u00f3n",{{0,sel(3,7)},{1,pct(40)},{2,pct(68)},{3,pct(68)},{4,pct(50)},{5,pct(58)},{6,pct(25)},{7,pct(100)}});
        P("Voz grabaci\u00f3n \u2014 presencia",{{0,sel(2,7)},{1,pct(42)},{2,pct(72)},{3,pct(62)},{4,pct(50)},{5,pct(58)},{6,pct(25)},{7,pct(100)}});
        P("Voz grabaci\u00f3n \u2014 aire pop",{{0,sel(3,7)},{1,pct(40)},{2,pct(65)},{3,pct(75)},{4,pct(55)},{5,pct(55)},{6,pct(30)},{7,pct(100)}});
    } else if(s.contains("vozcoros")||s.contains("voz coros")||s.contains("coros")){ // Voz(0-6),Cuerpo%,Presencia%,Aire%,DeEss%,Espacio%,Ancho%,Mezcla%
        P("Coros aireados",   {{0,sel(0,7)},{1,pct(45)},{2,pct(50)},{3,pct(60)},{4,pct(45)},{5,pct(45)},{6,pct(60)},{7,pct(100)}});
        P("Coros graves",     {{0,sel(1,7)},{1,pct(60)},{2,pct(45)},{3,pct(40)},{4,pct(45)},{5,pct(45)},{6,pct(55)},{7,pct(100)}});
        P("Coros nasales",    {{0,sel(2,7)},{1,pct(50)},{2,pct(45)},{3,pct(45)},{4,pct(50)},{5,pct(45)},{6,pct(55)},{7,pct(100)}});
        P("Coros tenor",      {{0,sel(3,7)},{1,pct(50)},{2,pct(55)},{3,pct(50)},{4,pct(45)},{5,pct(45)},{6,pct(55)},{7,pct(100)}});
        P("Doblaje ancho",    {{0,sel(4,7)},{1,pct(50)},{2,pct(50)},{3,pct(50)},{4,pct(45)},{5,pct(40)},{6,pct(80)},{7,pct(100)}});
        P("Susurros \xC3\xADntimos",{{0,sel(5,7)},{1,pct(45)},{2,pct(50)},{3,pct(60)},{4,pct(50)},{5,pct(45)},{6,pct(60)},{7,pct(100)}});
        P("Coros potentes",   {{0,sel(6,7)},{1,pct(55)},{2,pct(60)},{3,pct(50)},{4,pct(45)},{5,pct(45)},{6,pct(55)},{7,pct(100)}});
        P("Armon\xC3\xADas anchas",{{0,sel(0,7)},{1,pct(45)},{2,pct(50)},{3,pct(55)},{4,pct(45)},{5,pct(50)},{6,pct(90)},{7,pct(100)}});
        P("Coros pop anchos", {{0,sel(0,7)},{1,pct(45)},{2,pct(55)},{3,pct(60)},{4,pct(45)},{5,pct(45)},{6,pct(85)},{7,pct(100)}});
        P("Coros gospel",     {{0,sel(6,7)},{1,pct(55)},{2,pct(60)},{3,pct(50)},{4,pct(45)},{5,pct(55)},{6,pct(70)},{7,pct(100)}});
        P("Coros rock",       {{0,sel(3,7)},{1,pct(55)},{2,pct(60)},{3,pct(45)},{4,pct(50)},{5,pct(40)},{6,pct(60)},{7,pct(100)}});
        P("Oohs y aahs",      {{0,sel(0,7)},{1,pct(45)},{2,pct(45)},{3,pct(65)},{4,pct(45)},{5,pct(55)},{6,pct(75)},{7,pct(100)}});
        P("Coro grave masculino",{{0,sel(1,7)},{1,pct(60)},{2,pct(45)},{3,pct(40)},{4,pct(45)},{5,pct(45)},{6,pct(55)},{7,pct(100)}});
        P("Et\xC3\xA9reo (ambiente)",{{0,sel(5,7)},{1,pct(45)},{2,pct(45)},{3,pct(65)},{4,pct(50)},{5,pct(60)},{6,pct(70)},{7,pct(100)}});
        P("Coros 80s amplios",{{0,sel(3,7)},{1,pct(50)},{2,pct(55)},{3,pct(55)},{4,pct(45)},{5,pct(55)},{6,pct(80)},{7,pct(100)}});
    } else if(s.contains("comp")){ // NovaComp: Umbral-48..0,Ratio1-20,Ataque0.1-100ms,Release5-1000ms,Makeup0-24,Mezcla%
        auto T=[&](double v){return lin(v,-48,0);}; auto Ra=[&](double v){return lin(v,1,20);};
        auto At=[&](double v){return lin(v,0.1,100);}; auto Re=[&](double v){return lin(v,5,1000);}; auto Mk=[&](double v){return lin(v,0,24);};
        P("Voz \u2014 suave",       {{0,T(-20)},{1,Ra(3)}, {2,At(15)},{3,Re(120)},{4,Mk(3)},{5,pct(100)}});
        P("Voz \u2014 pegada",      {{0,T(-24)},{1,Ra(4)}, {2,At(8)}, {3,Re(90)}, {4,Mk(5)},{5,pct(100)}});
        P("Voz \u2014 locuci\u00f3n",{{0,T(-22)},{1,Ra(3.5)},{2,At(12)},{3,Re(150)},{4,Mk(4)},{5,pct(100)}});
        P("Guitarra \u2014 control",{{0,T(-24)},{1,Ra(4)}, {2,At(25)},{3,Re(150)},{4,Mk(4)},{5,pct(100)}});
        P("Guitarra \u2014 punteo", {{0,T(-20)},{1,Ra(3)}, {2,At(28)},{3,Re(120)},{4,Mk(3)},{5,pct(100)}});
        P("Guitarra \u2014 paralela",{{0,T(-28)},{1,Ra(8)},{2,At(5)}, {3,Re(100)},{4,Mk(3)},{5,pct(40)}});
    } else if(s.contains("deess")||s.contains("esser")){ // NovaDeEsser: Frec2000-12000,Umbral-40..0,Reduccion0-24
        auto F=[&](double v){return logf(v,2000,12000);}; auto T=[&](double v){return lin(v,-40,0);}; auto Rd=[&](double v){return lin(v,0,24);};
        P("Voz \u2014 de-ess suave", {{0,F(6500)},{1,T(-26)},{2,Rd(6)}});
        P("Voz \u2014 de-ess medio", {{0,F(7000)},{1,T(-24)},{2,Rd(10)}});
        P("Voz \u2014 brillo controlado",{{0,F(8000)},{1,T(-22)},{2,Rd(8)}});
        P("Voz \u2014 sibilancia dura",{{0,F(7500)},{1,T(-28)},{2,Rd(14)}});
    } else if(s.contains("eq")){ // NovaEQ: GravesHz30-500,Graves,MediosHz200-6000,Medios,MediosQ0.3-4,AgudosHz2000-18000,Agudos,Salida-12..12
        auto Gh=[&](double v){return logf(v,30,500);}; auto Mh=[&](double v){return logf(v,200,6000);};
        auto Ah=[&](double v){return logf(v,2000,18000);}; auto dB=[&](double v){return lin(v,-18,18);}; auto Q=[&](double v){return lin(v,0.3,4);}; auto O=[&](double v){return lin(v,-12,12);};
        P("Voz \u2014 correcci\u00f3n",{{0,Gh(110)},{1,dB(-4)},{2,Mh(300)}, {3,dB(-3)},{4,Q(1.2)},{5,Ah(10000)},{6,dB(5)},{7,O(0)}});
        P("Voz \u2014 presencia",     {{0,Gh(120)},{1,dB(-4)},{2,Mh(3000)},{3,dB(4)}, {4,Q(1.5)},{5,Ah(11000)},{6,dB(4)},{7,O(0)}});
        P("Voz \u2014 brillo",        {{0,Gh(100)},{1,dB(-3)},{2,Mh(1000)},{3,dB(0)}, {4,Q(1.0)},{5,Ah(9000)}, {6,dB(7)},{7,O(0)}});
        P("Guitarra \u2014 cuerpo",   {{0,Gh(90)}, {1,dB(-2)},{2,Mh(300)}, {3,dB(-2)},{4,Q(1.0)},{5,Ah(9000)}, {6,dB(4)},{7,O(0)}});
        P("Guitarra \u2014 limpieza", {{0,Gh(105)},{1,dB(-5)},{2,Mh(250)}, {3,dB(-3)},{4,Q(1.5)},{5,Ah(10000)},{6,dB(3)},{7,O(0)}});
        P("Guitarra \u2014 brillante",{{0,Gh(90)}, {1,dB(-2)},{2,Mh(3000)},{3,dB(2)}, {4,Q(1.2)},{5,Ah(10000)},{6,dB(5)},{7,O(0)}});
        // --- A MEDIDA de la guitarra espanola de referencia (caja ~182Hz, medios huecos, agudos que caen) ---
        P("Guitarra espa\u00f1ola (esta) \u2014 equilibrada",{{0,Gh(90)}, {1,dB(-1)},{2,Mh(182)}, {3,dB(-3)},{4,Q(1.6)},{5,Ah(4500)}, {6,dB(4)},{7,O(0)}});
        P("Guitarra espa\u00f1ola (esta) \u2014 anti-retumbo",{{0,Gh(110)},{1,dB(-4)},{2,Mh(182)}, {3,dB(-4)},{4,Q(2.0)},{5,Ah(5000)}, {6,dB(3)},{7,O(0)}});
        P("Guitarra espa\u00f1ola (esta) \u2014 presencia",  {{0,Gh(100)},{1,dB(-2)},{2,Mh(182)}, {3,dB(-2)},{4,Q(1.5)},{5,Ah(4000)}, {6,dB(6)},{7,O(0)}});
        P("Guitarra espa\u00f1ola (esta) \u2014 c\u00e1lida",    {{0,Gh(90)}, {1,dB(1)}, {2,Mh(182)}, {3,dB(-2)},{4,Q(1.4)},{5,Ah(6000)}, {6,dB(2)},{7,O(0)}});
        P("Guitarra espa\u00f1ola (esta) \u2014 definici\u00f3n", {{0,Gh(95)}, {1,dB(-2)},{2,Mh(950)}, {3,dB(3)}, {4,Q(0.9)},{5,Ah(5000)}, {6,dB(4)},{7,O(0)}});
        P("Guitarra espa\u00f1ola (esta) \u2014 brillante",  {{0,Gh(90)}, {1,dB(-2)},{2,Mh(182)}, {3,dB(-2)},{4,Q(1.5)},{5,Ah(6500)}, {6,dB(7)},{7,O(-1)}});
    } else if(s.contains("verb")){ // NovaVerb: Tamaño0-1,Amortig0-1,Anchura0-1,Mezcla%
        P("Voz \u2014 plate corta", {{0,0.40},{1,0.50},{2,1.0},{3,pct(18)}});
        P("Voz \u2014 sala",        {{0,0.60},{1,0.50},{2,1.0},{3,pct(22)}});
        P("Guitarra \u2014 ambiente",{{0,0.70},{1,0.40},{2,1.0},{3,pct(25)}});
        P("Guitarra \u2014 sala grande",{{0,0.85},{1,0.35},{2,1.0},{3,pct(30)}});
    } else if(s.contains("delay")){ // NovaDelay: Tiempo1-2000,Realim0-98,Tono200-18000,PingPong0-1,Mezcla%
        auto Tm=[&](double v){return lin(v,1,2000);}; auto Fb=[&](double v){return lin(v,0,98);}; auto Tn=[&](double v){return logf(v,200,18000);};
        P("Voz \u2014 slapback",    {{0,Tm(110)},{1,Fb(15)},{2,Tn(8000)}, {3,sel(0,2)},{4,pct(20)}});
        P("Voz \u2014 eco 1/4",     {{0,Tm(300)},{1,Fb(30)},{2,Tn(9000)}, {3,sel(0,2)},{4,pct(22)}});
        P("Guitarra \u2014 ping-pong",{{0,Tm(350)},{1,Fb(40)},{2,Tn(8000)},{3,sel(1,2)},{4,pct(28)}});
        P("Guitarra \u2014 slap",   {{0,Tm(90)}, {1,Fb(20)},{2,Tn(10000)},{3,sel(0,2)},{4,pct(22)}});
    } else if(s.contains("drive")){ // NovaDrive: Drive0-48,Tono500-18000,Mezcla%,Salida-24..12
        auto Dr=[&](double v){return lin(v,0,48);}; auto Tn=[&](double v){return logf(v,500,18000);}; auto O=[&](double v){return lin(v,-24,12);};
        P("Guitarra \u2014 calor",  {{0,Dr(10)},{1,Tn(10000)},{2,pct(100)},{3,O(0)}});
        P("Guitarra \u2014 crunch", {{0,Dr(22)},{1,Tn(8000)}, {2,pct(100)},{3,O(-2)}});
        P("Guitarra \u2014 fuzz",   {{0,Dr(36)},{1,Tn(6000)}, {2,pct(100)},{3,O(-4)}});
        P("Voz \u2014 calidez sutil",{{0,Dr(6)}, {1,Tn(9000)}, {2,pct(40)}, {3,O(0)}});
    } else if(s.contains("gate")){ // NovaGate: Umbral-60..0,Ataque0.1-50,Hold0-500,Release5-1000,Rango-80..0
        auto T=[&](double v){return lin(v,-60,0);}; auto At=[&](double v){return lin(v,0.1,50);}; auto Ho=[&](double v){return lin(v,0,500);}; auto Re=[&](double v){return lin(v,5,1000);}; auto Rg=[&](double v){return lin(v,-80,0);};
        P("Voz \u2014 quitar ruido",{{0,T(-42)},{1,At(1)},  {2,Ho(60)},{3,Re(150)},{4,Rg(-50)}});
        P("Guitarra \u2014 apretada",{{0,T(-38)},{1,At(0.5)},{2,Ho(40)},{3,Re(120)},{4,Rg(-60)}});
        P("Guitarra \u2014 palm mute",{{0,T(-35)},{1,At(1)}, {2,Ho(30)},{3,Re(100)},{4,Rg(-70)}});
    } else if(s.contains("limit")){ // NovaLimiter: Ganancia0-24,Techo-24..0,Release5-500
        auto G=[&](double v){return lin(v,0,24);}; auto C=[&](double v){return lin(v,-24,0);}; auto Re=[&](double v){return lin(v,5,500);};
        P("Voz \u2014 nivelar",     {{0,G(4)},{1,C(-0.5)},{2,Re(100)}});
        P("Guitarra \u2014 pico",   {{0,G(3)},{1,C(-0.3)},{2,Re(80)}});
        P("Master \u2014 suave",    {{0,G(2)},{1,C(-0.3)},{2,Re(120)}});
    } else if(s.contains("chorus")){ // NovaChorus: Velocidad0.05-5,Profund1-15,Mezcla%
        auto Ve=[&](double v){return logf(v,0.05,5);}; auto Pr=[&](double v){return lin(v,1,15);};
        P("Guitarra \u2014 amplio", {{0,Ve(0.5)},{1,Pr(6)},{2,pct(40)}});
        P("Guitarra \u2014 80s",    {{0,Ve(0.8)},{1,Pr(9)},{2,pct(50)}});
        P("Coros \u2014 voz",       {{0,Ve(0.4)},{1,Pr(4)},{2,pct(30)}});
    } else if(s.contains("flang")){ // NovaFlanger: Velocidad0.05-5,Profund0.5-8,Realim-95..95,Mezcla%
        auto Ve=[&](double v){return logf(v,0.05,5);}; auto Pr=[&](double v){return lin(v,0.5,8);}; auto Fb=[&](double v){return lin(v,-95,95);};
        P("Guitarra \u2014 jet",    {{0,Ve(0.3)},{1,Pr(4)},{2,Fb(50)},{3,pct(50)}});
        P("Guitarra \u2014 suave",  {{0,Ve(0.2)},{1,Pr(3)},{2,Fb(30)},{3,pct(35)}});
    } else if(s.contains("raum")){ // Modo(0-2),Tamaño%,Decay%,Predelay0-200,Amortig%,Modulacion%,Mezcla%,Difusion%,Anchura%,Congelar(0-1)
        auto Pd=[&](double v){return lin(v,0,200);};
        P("Voz \u2014 plate corta", {{0,sel(1,3)},{1,pct(40)},{2,pct(45)},{3,Pd(15)},{4,pct(50)},{5,pct(20)},{6,pct(20)},{7,pct(60)},{8,pct(70)},{9,sel(0,2)}});
        P("Voz \u2014 sala",        {{0,sel(0,3)},{1,pct(55)},{2,pct(50)},{3,Pd(20)},{4,pct(45)},{5,pct(25)},{6,pct(22)},{7,pct(55)},{8,pct(65)},{9,sel(0,2)}});
        P("Voz \u2014 vocal booth", {{0,sel(0,3)},{1,pct(35)},{2,pct(35)},{3,Pd(8)}, {4,pct(55)},{5,pct(15)},{6,pct(16)},{7,pct(70)},{8,pct(50)},{9,sel(0,2)}});
        P("Voz \u2014 catedral",    {{0,sel(2,3)},{1,pct(92)},{2,pct(85)},{3,Pd(35)},{4,pct(35)},{5,pct(40)},{6,pct(32)},{7,pct(80)},{8,pct(85)},{9,sel(0,2)}});
        P("Guitarra \u2014 ambiente",{{0,sel(1,3)},{1,pct(65)},{2,pct(55)},{3,Pd(10)},{4,pct(40)},{5,pct(30)},{6,pct(25)},{7,pct(60)},{8,pct(80)},{9,sel(0,2)}});
        P("Guitarra \u2014 espacial",{{0,sel(2,3)},{1,pct(80)},{2,pct(70)},{3,Pd(25)},{4,pct(35)},{5,pct(50)},{6,pct(30)},{7,pct(75)},{8,pct(90)},{9,sel(0,2)}});
        P("Guitarra \u2014 sala c\u00e1lida",{{0,sel(0,3)},{1,pct(60)},{2,pct(50)},{3,Pd(15)},{4,pct(55)},{5,pct(25)},{6,pct(26)},{7,pct(55)},{8,pct(70)},{9,sel(0,2)}});
        P("Placa brillante",        {{0,sel(1,3)},{1,pct(70)},{2,pct(60)},{3,Pd(12)},{4,pct(25)},{5,pct(30)},{6,pct(28)},{7,pct(65)},{8,pct(80)},{9,sel(0,2)}});
        P("Cola larga (pad)",       {{0,sel(2,3)},{1,pct(90)},{2,pct(85)},{3,Pd(30)},{4,pct(30)},{5,pct(60)},{6,pct(40)},{7,pct(80)},{8,pct(95)},{9,sel(0,2)}});
        P("C\u00f3smico modulado",  {{0,sel(2,3)},{1,pct(95)},{2,pct(90)},{3,Pd(20)},{4,pct(30)},{5,pct(85)},{6,pct(45)},{7,pct(85)},{8,pct(100)},{9,sel(0,2)}});
        P("Congelado (drone)",      {{0,sel(2,3)},{1,pct(90)},{2,pct(100)},{3,Pd(0)},{4,pct(30)},{5,pct(50)},{6,pct(60)},{7,pct(80)},{8,pct(100)},{9,sel(1,2)}});
        P("Congelado oscuro",       {{0,sel(0,3)},{1,pct(80)},{2,pct(100)},{3,Pd(0)},{4,pct(70)},{5,pct(30)},{6,pct(55)},{7,pct(70)},{8,pct(80)},{9,sel(1,2)}});
        P("Habitaci\u00f3n peque\u00f1a",{{0,sel(0,3)},{1,pct(30)},{2,pct(30)},{3,Pd(5)},{4,pct(50)},{5,pct(15)},{6,pct(18)},{7,pct(50)},{8,pct(55)},{9,sel(0,2)}});
        P("Slap ambiente",          {{0,sel(1,3)},{1,pct(45)},{2,pct(40)},{3,Pd(40)},{4,pct(45)},{5,pct(20)},{6,pct(24)},{7,pct(60)},{8,pct(70)},{9,sel(0,2)}});
    } else if(s.contains("replika")){ // Modo(0-2),Tiempo1-2000,Realim%,Difusion%,Modulacion%,Tono(500-18000),Mezcla%
        auto Tm=[&](double v){return lin(v,1,2000);}; auto Tn=[&](double v){return logf(v,500,18000);};
        P("Voz \u2014 slapback",    {{0,sel(1,3)},{1,Tm(110)},{2,pct(18)},{3,pct(10)},{4,pct(15)},{5,Tn(7000)},{6,pct(20)}});
        P("Voz \u2014 eco 1/4",     {{0,sel(0,3)},{1,Tm(300)},{2,pct(30)},{3,pct(20)},{4,pct(15)},{5,Tn(9000)},{6,pct(22)}});
        P("Guitarra \u2014 ping difuso",{{0,sel(2,3)},{1,Tm(350)},{2,pct(45)},{3,pct(70)},{4,pct(25)},{5,Tn(8000)},{6,pct(28)}});
        P("Guitarra \u2014 dub",    {{0,sel(1,3)},{1,Tm(420)},{2,pct(55)},{3,pct(40)},{4,pct(30)},{5,Tn(6000)},{6,pct(30)}});
        P("Ambiente difuso",        {{0,sel(2,3)},{1,Tm(250)},{2,pct(50)},{3,pct(80)},{4,pct(35)},{5,Tn(9000)},{6,pct(30)}});
        P("Voz \u2014 doblado corto",{{0,sel(0,3)},{1,Tm(45)}, {2,pct(10)},{3,pct(15)},{4,pct(10)},{5,Tn(9000)},{6,pct(30)}});
        P("Voz \u2014 eco 1/8",      {{0,sel(0,3)},{1,Tm(180)},{2,pct(28)},{3,pct(15)},{4,pct(15)},{5,Tn(9000)},{6,pct(20)}});
        P("Guitarra \u2014 eco cinta",{{0,sel(1,3)},{1,Tm(330)},{2,pct(45)},{3,pct(30)},{4,pct(40)},{5,Tn(5500)},{6,pct(26)}});
        P("Guitarra \u2014 rockabilly",{{0,sel(1,3)},{1,Tm(120)},{2,pct(25)},{3,pct(15)},{4,pct(20)},{5,Tn(7000)},{6,pct(24)}});
        P("Dub eco largo",          {{0,sel(1,3)},{1,Tm(500)},{2,pct(65)},{3,pct(45)},{4,pct(40)},{5,Tn(5000)},{6,pct(32)}});
        P("Ping-pong amplio",       {{0,sel(2,3)},{1,Tm(400)},{2,pct(42)},{3,pct(60)},{4,pct(30)},{5,Tn(8500)},{6,pct(30)}});
        P("Ambiente shimmer",       {{0,sel(2,3)},{1,Tm(280)},{2,pct(60)},{3,pct(90)},{4,pct(50)},{5,Tn(11000)},{6,pct(28)}});
        P("Modulado (coro-delay)",  {{0,sel(0,3)},{1,Tm(260)},{2,pct(35)},{3,pct(30)},{4,pct(60)},{5,Tn(9000)},{6,pct(28)}});
    } else if(s.contains("transient")){ // Ataque-100..100,Sostenido-100..100,Ganancia-12..12,Mezcla%
        auto A=[&](double v){return lin(v,-100,100);}; auto G=[&](double v){return lin(v,-12,12);};
        P("Guitarra \u2014 m\u00e1s pegada",{{0,A(40)},{1,A(0)},{2,G(0)},{3,pct(100)}});
        P("Guitarra \u2014 m\u00e1s cuerpo",{{0,A(0)},{1,A(35)},{2,G(0)},{3,pct(100)}});
        P("Bater\u00eda punch",     {{0,A(60)},{1,A(-20)},{2,G(0)},{3,pct(100)}});
        P("Suavizar ataque",        {{0,A(-40)},{1,A(0)},{2,G(0)},{3,pct(100)}});
        P("Voz \u2014 domar sonoras",{{0,A(-20)},{1,A(15)},{2,G(0)},{3,pct(100)}});
        P("Bajo \u2014 pegada",      {{0,A(45)},{1,A(-10)},{2,G(0)},{3,pct(100)}});
        P("Ac\u00fastica \u2014 pu\u00f1eta",{{0,A(35)},{1,A(10)},{2,G(0)},{3,pct(100)}});
        P("Piano \u2014 claridad",   {{0,A(30)},{1,A(-15)},{2,G(0)},{3,pct(100)}});
        P("Secar (menos sala)",     {{0,A(10)},{1,A(-60)},{2,G(0)},{3,pct(100)}});
        P("M\u00e1s sustain",        {{0,A(0)},{1,A(60)},{2,G(0)},{3,pct(100)}});
        P("Pegada extrema",         {{0,A(80)},{1,A(-30)},{2,G(-1)},{3,pct(100)}});
        P("Bater\u00eda \u2014 room boost",{{0,A(-10)},{1,A(50)},{2,G(0)},{3,pct(100)}});
    } else if(s.contains("phasis")){ // Velocidad%,Profundidad%,Realim%,Muescas(0-3),Centro(100-6000),Mezcla%
        auto Ce=[&](double v){return logf(v,100,6000);};
        P("Guitarra \u2014 cl\u00e1sico",{{0,pct(30)},{1,pct(60)},{2,pct(40)},{3,sel(2,4)},{4,Ce(800)},{5,pct(50)}});
        P("Guitarra \u2014 jet lento",{{0,pct(15)},{1,pct(80)},{2,pct(60)},{3,sel(3,4)},{4,Ce(600)},{5,pct(55)}});
        P("Voz \u2014 sutil",       {{0,pct(20)},{1,pct(40)},{2,pct(20)},{3,sel(0,4)},{4,Ce(1200)},{5,pct(30)}});
        P("Amplio psicod\u00e9lico",{{0,pct(45)},{1,pct(90)},{2,pct(70)},{3,sel(3,4)},{4,Ce(500)},{5,pct(60)}});
        P("Guitarra \u2014 funky",   {{0,pct(55)},{1,pct(55)},{2,pct(30)},{3,sel(1,4)},{4,Ce(1000)},{5,pct(45)}});
        P("Rhodes/teclado",          {{0,pct(25)},{1,pct(55)},{2,pct(35)},{3,sel(1,4)},{4,Ce(900)},{5,pct(45)}});
        P("Pad en movimiento",       {{0,pct(10)},{1,pct(75)},{2,pct(50)},{3,sel(2,4)},{4,Ce(700)},{5,pct(55)}});
        P("Barrido lento",           {{0,pct(8)}, {1,pct(85)},{2,pct(65)},{3,sel(3,4)},{4,Ce(500)},{5,pct(50)}});
        P("Est\u00e9reo sutil",      {{0,pct(25)},{1,pct(45)},{2,pct(25)},{3,sel(0,4)},{4,Ce(1500)},{5,pct(35)}});
        P("Voz \u2014 movimiento",   {{0,pct(18)},{1,pct(35)},{2,pct(20)},{3,sel(0,4)},{4,Ce(1800)},{5,pct(28)}});
        P("Bajo \u2014 fase ancha",  {{0,pct(12)},{1,pct(60)},{2,pct(40)},{3,sel(1,4)},{4,Ce(400)},{5,pct(40)}});
    } else if(s.contains("choral")){ // Modo(0-2),Velocidad%,Profundidad%,Anchura%,Mezcla%
        P("Guitarra \u2014 amplio", {{0,sel(0,3)},{1,pct(35)},{2,pct(50)},{3,pct(70)},{4,pct(40)}});
        P("Guitarra \u2014 80s",    {{0,sel(1,3)},{1,pct(50)},{2,pct(70)},{3,pct(80)},{4,pct(50)}});
        P("Voz \u2014 doblado sutil",{{0,sel(2,3)},{1,pct(30)},{2,pct(30)},{3,pct(60)},{4,pct(25)}});
        P("Coros anchos",           {{0,sel(0,3)},{1,pct(40)},{2,pct(55)},{3,pct(90)},{4,pct(45)}});
        P("Guitarra \u2014 jangle",  {{0,sel(0,3)},{1,pct(45)},{2,pct(40)},{3,pct(65)},{4,pct(35)}});
        P("Rhodes/teclado",          {{0,sel(0,3)},{1,pct(30)},{2,pct(45)},{3,pct(60)},{4,pct(35)}});
        P("Synth \u2014 ancho",      {{0,sel(1,3)},{1,pct(45)},{2,pct(65)},{3,pct(85)},{4,pct(50)}});
        P("Dimensi\u00f3n sutil",    {{0,sel(2,3)},{1,pct(25)},{2,pct(25)},{3,pct(55)},{4,pct(20)}});
        P("Lush profundo",           {{0,sel(1,3)},{1,pct(55)},{2,pct(80)},{3,pct(90)},{4,pct(55)}});
        P("Bajo \u2014 leve",        {{0,sel(2,3)},{1,pct(20)},{2,pct(25)},{3,pct(45)},{4,pct(20)}});
        P("Voz \u2014 engordar",     {{0,sel(2,3)},{1,pct(30)},{2,pct(35)},{3,pct(55)},{4,pct(30)}});
    } else if(s.contains("bite")){ // Bits%,Submuestreo%,Jitter%,Tono(500-18000),Mezcla%
        auto Tn=[&](double v){return logf(v,500,18000);};
        P("Guitarra \u2014 lo-fi",  {{0,pct(40)},{1,pct(30)},{2,pct(10)},{3,Tn(8000)},{4,pct(60)}});
        P("Crush fuerte",           {{0,pct(20)},{1,pct(50)},{2,pct(20)},{3,Tn(6000)},{4,pct(100)}});
        P("Voz \u2014 robot sutil", {{0,pct(55)},{1,pct(20)},{2,pct(5)}, {3,Tn(9000)},{4,pct(40)}});
        P("8-bit",                  {{0,pct(25)},{1,pct(40)},{2,pct(0)}, {3,Tn(10000)},{4,pct(100)}});
        P("Telefono",               {{0,pct(45)},{1,pct(35)},{2,pct(10)},{3,Tn(3500)},{4,pct(100)}});
        P("Vinilo sucio",           {{0,pct(50)},{1,pct(25)},{2,pct(30)},{3,Tn(7000)},{4,pct(70)}});
        P("Destruir (noise)",       {{0,pct(10)},{1,pct(70)},{2,pct(50)},{3,Tn(9000)},{4,pct(100)}});
        P("Guitarra \u2014 crujido", {{0,pct(55)},{1,pct(25)},{2,pct(15)},{3,Tn(7000)},{4,pct(50)}});
        P("Bater\u00eda \u2014 crush",{{0,pct(35)},{1,pct(35)},{2,pct(15)},{3,Tn(9000)},{4,pct(60)}});
        P("Synth \u2014 retro",      {{0,pct(30)},{1,pct(30)},{2,pct(5)}, {3,Tn(10000)},{4,pct(100)}});
        P("Grano fino",             {{0,pct(60)},{1,pct(15)},{2,pct(8)}, {3,Tn(12000)},{4,pct(40)}});
    } else if(s.contains("dirt")){ // Modo(0-3),Cantidad%,Tono(500-18000),Nivel(-24..12),Mezcla%
        auto Tn=[&](double v){return logf(v,500,18000);}; auto Lv=[&](double v){return lin(v,-24,12);};
        P("Guitarra \u2014 v\u00e1lvula",{{0,sel(0,4)},{1,pct(40)},{2,Tn(10000)},{3,Lv(0)}, {4,pct(100)}});
        P("Guitarra \u2014 crunch", {{0,sel(0,4)},{1,pct(60)},{2,Tn(8000)}, {3,Lv(-2)},{4,pct(100)}});
        P("Guitarra \u2014 fuzz",   {{0,sel(1,4)},{1,pct(70)},{2,Tn(6000)}, {3,Lv(-3)},{4,pct(100)}});
        P("Guitarra \u2014 diodo",  {{0,sel(2,4)},{1,pct(55)},{2,Tn(7000)}, {3,Lv(-2)},{4,pct(100)}});
        P("Voz \u2014 calidez cinta",{{0,sel(3,4)},{1,pct(30)},{2,Tn(9000)},{3,Lv(0)}, {4,pct(50)}});
        P("Bajo saturado",          {{0,sel(0,4)},{1,pct(45)},{2,Tn(5000)}, {3,Lv(-1)},{4,pct(80)}});
        P("Guitarra \u2014 stoner",  {{0,sel(1,4)},{1,pct(85)},{2,Tn(5500)},{3,Lv(-4)},{4,pct(100)}});
        P("Guitarra \u2014 overdrive",{{0,sel(0,4)},{1,pct(55)},{2,Tn(8500)},{3,Lv(-2)},{4,pct(100)}});
        P("Voz \u2014 radio sucia",  {{0,sel(2,4)},{1,pct(45)},{2,Tn(6000)},{3,Lv(-2)},{4,pct(60)}});
        P("Bater\u00eda \u2014 color",{{0,sel(3,4)},{1,pct(35)},{2,Tn(10000)},{3,Lv(0)},{4,pct(45)}});
        P("Bus \u2014 cinta",        {{0,sel(3,4)},{1,pct(25)},{2,Tn(12000)},{3,Lv(0)},{4,pct(40)}});
        P("Sintetizador \u2014 grueso",{{0,sel(0,4)},{1,pct(50)},{2,Tn(7000)},{3,Lv(-2)},{4,pct(100)}});
        P("Lead \u2014 agresivo",    {{0,sel(1,4)},{1,pct(75)},{2,Tn(7000)},{3,Lv(-3)},{4,pct(100)}});
    } else if(s.contains("vc160")||s.contains("v160")){ // Umbral-40..0,Ratio1-20,Salida-12..12,Mezcla%
        auto T=[&](double v){return lin(v,-40,0);}; auto Ra=[&](double v){return lin(v,1,20);}; auto O=[&](double v){return lin(v,-12,12);};
        P("Guitarra \u2014 pegada", {{0,T(-16)},{1,Ra(4)}, {2,O(2)},{3,pct(100)}});
        P("Bater\u00eda punch",     {{0,T(-18)},{1,Ra(6)}, {2,O(3)},{3,pct(100)}});
        P("Voz \u2014 control",     {{0,T(-14)},{1,Ra(4)}, {2,O(2)},{3,pct(100)}});
        P("Bus apretado",           {{0,T(-20)},{1,Ra(8)}, {2,O(3)},{3,pct(100)}});
        P("Paralelo NY",            {{0,T(-24)},{1,Ra(10)},{2,O(2)},{3,pct(40)}});
    } else if(s.contains("mivoz")){ // Caracter(0-3),Graves%,Presencia%,Aire%,DeEss%,Comp%,Mezcla%
        P("Correcci\u00f3n base",   {{0,sel(0,4)},{1,pct(30)},{2,pct(55)},{3,pct(55)},{4,pct(45)},{5,pct(50)},{6,pct(100)}});
        P("M\u00e1s presencia",     {{0,sel(0,4)},{1,pct(30)},{2,pct(72)},{3,pct(55)},{4,pct(50)},{5,pct(55)},{6,pct(100)}});
        P("Brillante / pop",        {{0,sel(1,4)},{1,pct(25)},{2,pct(65)},{3,pct(72)},{4,pct(55)},{5,pct(55)},{6,pct(100)}});
        P("Radio / locutor",        {{0,sel(2,4)},{1,pct(35)},{2,pct(65)},{3,pct(45)},{4,pct(50)},{5,pct(62)},{6,pct(100)}});
        P("C\u00e1lida / \u00edntima",{{0,sel(3,4)},{1,pct(45)},{2,pct(50)},{3,pct(45)},{4,pct(40)},{5,pct(45)},{6,pct(100)}});
        P("Susurro aireado",        {{0,sel(1,4)},{1,pct(20)},{2,pct(55)},{3,pct(78)},{4,pct(55)},{5,pct(40)},{6,pct(100)}});
        P("Potente",                {{0,sel(0,4)},{1,pct(35)},{2,pct(72)},{3,pct(55)},{4,pct(50)},{5,pct(68)},{6,pct(100)}});
        P("Natural suave",          {{0,sel(0,4)},{1,pct(35)},{2,pct(50)},{3,pct(50)},{4,pct(40)},{5,pct(45)},{6,pct(100)}});
        P("Rap / hablada",          {{0,sel(2,4)},{1,pct(32)},{2,pct(62)},{3,pct(48)},{4,pct(50)},{5,pct(58)},{6,pct(100)}});
        P("De-ess fuerte",          {{0,sel(0,4)},{1,pct(30)},{2,pct(58)},{3,pct(58)},{4,pct(75)},{5,pct(50)},{6,pct(100)}});
    } else if(s.contains("miguitarra")){ // Estilo(0-3),Cuerpo%,Presencia%,Aire%,Drive%,Comp%,Mezcla%
        P("Correcci\u00f3n base",   {{0,sel(0,4)},{1,pct(50)},{2,pct(55)},{3,pct(55)},{4,pct(0)}, {5,pct(50)},{6,pct(100)}});
        P("Brillante",              {{0,sel(1,4)},{1,pct(45)},{2,pct(60)},{3,pct(70)},{4,pct(0)}, {5,pct(50)},{6,pct(100)}});
        P("C\u00e1lida",            {{0,sel(2,4)},{1,pct(60)},{2,pct(45)},{3,pct(40)},{4,pct(0)}, {5,pct(50)},{6,pct(100)}});
        P("Directa seca",           {{0,sel(3,4)},{1,pct(50)},{2,pct(55)},{3,pct(55)},{4,pct(0)}, {5,pct(45)},{6,pct(100)}});
        P("Con drive suave",        {{0,sel(0,4)},{1,pct(50)},{2,pct(55)},{3,pct(55)},{4,pct(30)},{5,pct(50)},{6,pct(100)}});
        P("R\u00edtmica apretada",  {{0,sel(3,4)},{1,pct(45)},{2,pct(55)},{3,pct(50)},{4,pct(15)},{5,pct(65)},{6,pct(100)}});
        P("Cuerpo pleno",           {{0,sel(2,4)},{1,pct(70)},{2,pct(45)},{3,pct(45)},{4,pct(0)}, {5,pct(50)},{6,pct(100)}});
        P("Punteo brillante",       {{0,sel(1,4)},{1,pct(45)},{2,pct(65)},{3,pct(70)},{4,pct(10)},{5,pct(55)},{6,pct(100)}});
        P("Crunch con cuerpo",      {{0,sel(2,4)},{1,pct(60)},{2,pct(55)},{3,pct(50)},{4,pct(45)},{5,pct(55)},{6,pct(100)}});
        P("Limpia natural",         {{0,sel(0,4)},{1,pct(50)},{2,pct(50)},{3,pct(50)},{4,pct(0)}, {5,pct(45)},{6,pct(100)}});
        P("Guitarra base \u2014 cuerpo",{{0,sel(0,4)},{1,pct(55)},{2,pct(55)},{3,pct(35)},{4,pct(0)},{5,pct(55)},{6,pct(100)}});
        P("Guitarra base \u2014 brillante",{{0,sel(1,4)},{1,pct(50)},{2,pct(58)},{3,pct(42)},{4,pct(0)},{5,pct(55)},{6,pct(100)}});
        P("Guitarra base \u2014 c\u00e1lida",{{0,sel(2,4)},{1,pct(60)},{2,pct(48)},{3,pct(28)},{4,pct(0)},{5,pct(55)},{6,pct(100)}});
    }
    return R;
}

// ====== Editor dedicado del detector de tonalidad (NovaTonalidad) ======
// Vista de analizador: lee en vivo P_KEY(2), P_CONF(3) y el cromagrama C0..C11(4..15),
// que la DSP publica via poll(). Controles de entrada: Estabilidad y Reiniciar.
class KeyFace : public QWidget {
public:
    QColor accent; QString keyText="\u2014"; QString keyAlt=""; double conf=0; double ch[12];
    double animT=0; QTimer animTimer;
    KeyFace(QColor a,QWidget* p=nullptr):QWidget(p),accent(a){
        for(int i=0;i<12;i++)ch[i]=0;
        setMinimumHeight(320);
        QObject::connect(&animTimer,&QTimer::timeout,this,[this]{ animT+=0.033; if(animT>1e6)animT=0; update(); });
        animTimer.start(33);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.setRenderHint(QPainter::Antialiasing);
        int W=width(),H=height();
        // fondo con leve degradado
        QLinearGradient bg(0,0,0,H); bg.setColorAt(0,QColor(0x14,0x16,0x1c)); bg.setColorAt(1,QColor(0x0d,0x0e,0x12));
        g.fillRect(rect(),bg);
        // --- panel izquierdo: tonalidad grande + confianza ---
        int lw=W*0.46; QRectF lp(14,14,lw-20,H-28);
        g.setPen(QPen(QColor(accent.red(),accent.green(),accent.blue(),80),1));
        g.setBrush(QColor(0x10,0x12,0x18)); g.drawRoundedRect(lp,12,12);
        g.setPen(QColor(0x7a,0x7a,0x88)); g.setFont(QFont("",9,QFont::Bold));
        g.drawText(QRectF(lp.x()+16,lp.y()+12,lp.width()-32,16),Qt::AlignLeft,"TONALIDAD DETECTADA");
        // texto grande
        QFont big("",40,QFont::Black); g.setFont(big);
        QColor glow=accent.lighter(120);
        g.setPen(glow);
        g.drawText(QRectF(lp.x()+16,lp.y()+30,lp.width()-32,70),Qt::AlignLeft|Qt::AlignVCenter,keyText);
        // relativo / Camelot
        g.setFont(QFont("",11)); g.setPen(QColor(0x9a,0x9a,0xa8));
        g.drawText(QRectF(lp.x()+16,lp.y()+104,lp.width()-32,20),Qt::AlignLeft,keyAlt);
        // barra de confianza
        double cy=lp.bottom()-54;
        g.setFont(QFont("",9,QFont::Bold)); g.setPen(QColor(0x7a,0x7a,0x88));
        g.drawText(QRectF(lp.x()+16,cy-18,200,16),Qt::AlignLeft,QString("CONFIANZA  %1%").arg((int)(conf*100)));
        QRectF cb(lp.x()+16,cy,lp.width()-32,14);
        g.setBrush(QColor(0x22,0x24,0x2c)); g.setPen(Qt::NoPen); g.drawRoundedRect(cb,7,7);
        QRectF cf(cb.x(),cb.y(),cb.width()*qBound(0.0,conf,1.0),cb.height());
        QLinearGradient cg(cf.topLeft(),cf.topRight()); cg.setColorAt(0,accent.darker(120)); cg.setColorAt(1,accent.lighter(130));
        g.setBrush(cg); g.drawRoundedRect(cf,7,7);
        // --- panel derecho: cromagrama (12 barras) ---
        int rx=lw+6, rw=W-rx-14; QRectF rp(rx,14,rw,H-28);
        g.setPen(QPen(QColor(accent.red(),accent.green(),accent.blue(),60),1));
        g.setBrush(QColor(0x10,0x12,0x18)); g.drawRoundedRect(rp,12,12);
        g.setPen(QColor(0x7a,0x7a,0x88)); g.setFont(QFont("",9,QFont::Bold));
        g.drawText(QRectF(rp.x()+14,rp.y()+10,rp.width()-28,16),Qt::AlignLeft,"CROMAGRAMA");
        const char* nn[12]={"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
        // resalta la tonica detectada
        int tonic=-1; { // deducir tonica del texto
            for(int i=0;i<12;i++){ QString t=QString::fromUtf8(nn[i]); if(keyText.startsWith(t+" ")) tonic=i; }
        }
        double bx0=rp.x()+16, bw=(rp.width()-32); double barW=bw/12.0;
        double baseY=rp.bottom()-30, topY=rp.y()+40; double hgt=baseY-topY;
        for(int i=0;i<12;i++){
            double v=qBound(0.0,ch[i],1.0);
            double bh=hgt*v;
            QRectF br(bx0+i*barW+3, baseY-bh, barW-6, bh);
            bool hot=(i==tonic);
            QColor c = hot? accent.lighter(130) : QColor(accent.red(),accent.green(),accent.blue(),150);
            if(!hot && v<0.25) c=QColor(0x44,0x48,0x52);
            g.setBrush(c); g.setPen(Qt::NoPen); g.drawRoundedRect(br,3,3);
            // pequeño brillo animado en la tonica
            if(hot){ double pulse=0.5+0.5*sin(animT*3.0);
                g.setBrush(QColor(255,255,255,(int)(40*pulse))); g.drawRoundedRect(br,3,3); }
            g.setPen(hot?accent.lighter(140):QColor(0x8a,0x8a,0x96));
            g.setFont(QFont("",8,hot?QFont::Bold:QFont::Normal));
            g.drawText(QRectF(bx0+i*barW,baseY+4,barW,16),Qt::AlignHCenter,QString::fromUtf8(nn[i]));
        }
        g.setPen(QColor(0x30,0x32,0x3a)); g.drawLine(bx0,baseY,bx0+bw,baseY);
    }
};

inline void novaShowKeyEditor(QWidget* parent, const QString& pluginName,
                              std::function<NovaVst3*()> resolve, Device* dev,
                              std::function<void()> onChanged);
inline void novaShowTuneEditor(QWidget* parent, const QString& pluginName,
                               std::function<NovaVst3*()> resolve, Device* dev,
                               std::function<void()> onChanged);

// Abre la pantalla del plugin. resolve() devuelve el handle vivo (o null).
inline void novaShowPluginEditor(QWidget* parent, const QString& pluginName,
                                 std::function<NovaVst3*()> resolve, Device* dev,
                                 std::function<void()> onChanged){
    // Editor dedicado y profesional para el ecualizador gráfico.
    if(pluginName.toLower().contains("eqgraf")){ novaShowEQEditor(parent,pluginName,resolve,dev,onChanged); return; }
    if(pluginName.toLower().contains("tonalidad")||pluginName.toLower().contains("keyfind")){ novaShowKeyEditor(parent,pluginName,resolve,dev,onChanged); return; }
    if(pluginName.toLower().contains("tune")){ novaShowTuneEditor(parent,pluginName,resolve,dev,onChanged); return; }
    NovaVst3* h0=resolve();
    if(!h0){ if(parent) if(QMainWindow*mw=qobject_cast<QMainWindow*>(parent->window())) mw->statusBar()->showMessage("Pon el plugin en una pista y pulsa reproducir para abrir su pantalla",4000); return; }
    // --- GUI NATIVA del plugin (Kontakt, Komplete Kontrol, Massive...) ---
    // Si el plugin trae su propia ventana, se la damos incrustada en un contenedor nativo
    // en vez del panel de mandos genérico (que esos plugins ni siquiera pueden exponer).
    if(nova_vst3_has_editor(h0)){
        QDialog* dl=new QDialog(parent); dl->setWindowTitle(pluginName+" \u2014 NovaDAW");
        dl->setAttribute(Qt::WA_DeleteOnClose);
        QWidget* holder=new QWidget(dl);
        holder->setAttribute(Qt::WA_NativeWindow, true);   // fuerza una ventana nativa (HWND) para incrustar
        holder->setAttribute(Qt::WA_NoSystemBackground, true); // Qt no borra el fondo sobre la zona del plugin
        holder->setAttribute(Qt::WA_OpaquePaintEvent, true);
        QVBoxLayout* vv=new QVBoxLayout(dl); vv->setContentsMargins(0,0,0,0); vv->setSpacing(0); vv->addWidget(holder);
        // IMPORTANTE: muchos plugins (Native Instruments) exigen que la ventana contenedora ya
        // esté CREADA Y VISIBLE antes de incrustarse. Mostramos el diálogo primero.
        int w=800, hgt=520;
        holder->resize(w,hgt); dl->resize(w,hgt);
        dl->show(); dl->raise();
        holder->winId();                                   // realiza el HWND
        nova_vst3_prepare_container((void*)holder->winId()); // WS_CLIPCHILDREN: no pintar encima del plugin
        if(parent) QCoreApplication::processEvents();       // deja que Qt cree la ventana de verdad
        if(nova_vst3_open_editor(h0,(void*)holder->winId(),&w,&hgt)){
            if(w<80)w=800; if(hgt<60)hgt=520;
            holder->setFixedSize(w,hgt); dl->setFixedSize(w,hgt);
            nova_vst3_repaint((void*)holder->winId());      // repintado completo inicial
            // --- redimensionado dirigido por el plugin ---
            // Cuando el plugin pide agrandar/encoger su ventana (p.ej. Komplete Kontrol al abrir
            // el navegador de presets), redimensionamos de verdad el contenedor; si no, el
            // contenido nuevo (los presets) se queda recortado y no se ve.
            struct EdCtx { QPointer<QWidget> holder; QPointer<QDialog> dl; };
            EdCtx* ctx=new EdCtx{ QPointer<QWidget>(holder), QPointer<QDialog>(dl) };
            auto rcb=[](void* c,int nw,int nh){
                EdCtx* e=(EdCtx*)c; if(!e) return; if(nw<80||nh<60) return;
                if(e->holder){ e->holder->setFixedSize(nw,nh); }
                if(e->dl)     e->dl->setFixedSize(nw,nh);
                if(e->holder) nova_vst3_repaint((void*)e->holder->winId());  // repinta tras cambiar tamaño
            };
            nova_vst3_set_resize_cb(h0, rcb, ctx);
            // --- pump por fotograma: mantiene viva y repintada la GUI del plugin ---
            QTimer* pump=new QTimer(dl); pump->setInterval(33);   // ~30 fps
            QObject::connect(pump,&QTimer::timeout,[holder](){
                if(holder) nova_vst3_pump((void*)holder->winId());
            });
            pump->start();
            std::function<NovaVst3*()> res=resolve;
            QObject::connect(dl,&QObject::destroyed,[res,ctx](){
                if(NovaVst3* x=res()){ nova_vst3_set_resize_cb(x,nullptr,nullptr); nova_vst3_close_editor(x); }
                delete ctx;
            });
            dl->raise();
            return;
        }
        dl->close(); dl->deleteLater();   // no se pudo incrustar: usar el panel genérico
    }
    int np=nova_vst3_param_count(h0);
    QColor accent=novaPluginAccent(pluginName);
    QString accCss=QString("rgb(%1,%2,%3)").arg(accent.red()).arg(accent.green()).arg(accent.blue());
    if(dev && dev->params.size()<np){ dev->params.resize(np); }
    QDialog* dl=new QDialog(parent); dl->setWindowTitle(pluginName+" \u2014 NovaDAW");
    dl->setAttribute(Qt::WA_DeleteOnClose); dl->setMinimumWidth(qMax(520, 96*qMin(np,6)+40));
    dl->setStyleSheet("QDialog{background:#0e0e12;} QLabel{color:#cfcfd6;}"
        "QComboBox{background:#1b1b22;color:#e0e0e6;border:1px solid #33333c;border-radius:4px;padding:3px 6px;}"
        "QComboBox QAbstractItemView{background:#1b1b22;color:#e0e0e6;selection-background-color:#3a6ea5;}");
    QVBoxLayout* v=new QVBoxLayout(dl); v->setContentsMargins(14,12,14,12); v->setSpacing(10);

    // estructura estable en heap para refrescar controles al aplicar presets
    struct GenCtl { QVector<std::function<void(double)>> refr; }; GenCtl* C=new GenCtl(); C->refr.resize(np);

    PluginFace* face=new PluginFace(pluginName); face->norms.resize(np);
    for(int i=0;i<np;i++) face->norms[i]=nova_vst3_param_get(h0,i);

    // ---------- cabecera ----------
    QWidget* hdr=new QWidget; QHBoxLayout* hl=new QHBoxLayout(hdr); hl->setContentsMargins(0,0,0,0);
    QLabel* title=new QLabel(pluginName); title->setStyleSheet("color:#ffffff;font-size:16px;font-weight:bold;letter-spacing:1px;");
    QLabel* sub=new QLabel(novaPluginSubtitle(pluginName)); sub->setStyleSheet("color:#6f6f80;font-size:10px;letter-spacing:2px;");
    QVBoxLayout* tv=new QVBoxLayout; tv->setSpacing(1); tv->addWidget(title); tv->addWidget(sub);
    QFrame* acc=new QFrame; acc->setFixedWidth(4); acc->setStyleSheet(QString("background:%1;border-radius:2px;").arg(accCss));
    hl->addWidget(acc); hl->addSpacing(8); hl->addLayout(tv); hl->addStretch();
    v->addWidget(hdr);

    // ---------- lienzo ----------
    v->addWidget(face);

    // ---------- controles (tarjetas con estilo) ----------
    QWidget* grid=new QWidget; QGridLayout* gl=new QGridLayout(grid); gl->setSpacing(8); gl->setContentsMargins(0,2,0,2);
    for(int i=0;i<np;i++){
        char nm[64]="", un[32]=""; double df=0.5; nova_vst3_param_info(h0,i,nm,64,un,32,&df);
        double cur=nova_vst3_param_get(h0,i);
        char tx[64]=""; nova_vst3_param_text(h0,i,cur,tx,64);
        QString label=QString::fromUtf8(nm); QString unit=QString::fromUtf8(un);
        int steps=nova_vst3_param_step(h0,i);
        if(dev && i<dev->params.size()){ dev->params[i].name=label; dev->params[i].value=QString::fromUtf8(tx); dev->params[i].norm=cur; }
        if(steps>0){   // SELECTOR -> desplegable
            QFrame* box=new QFrame; box->setStyleSheet("QFrame{background:#15151b;border:1px solid #26262e;border-radius:6px;}");
            QVBoxLayout* bl=new QVBoxLayout(box); bl->setContentsMargins(8,6,8,8); bl->setSpacing(3);
            QLabel* cap=new QLabel(label); cap->setStyleSheet(QString("color:%1;font-size:10px;font-weight:bold;letter-spacing:1px;border:0;").arg(accCss));
            QComboBox* combo=new QComboBox; combo->setStyleSheet("border:1px solid #33333c;");
            for(int s=0;s<=steps;s++){ double nv=(double)s/steps; char t3[64]=""; nova_vst3_param_text(h0,i,nv,t3,64); combo->addItem(QString::fromUtf8(t3)); }
            combo->setCurrentIndex(qBound(0,(int)(cur*steps+0.5),steps));
            QObject::connect(combo,QOverload<int>::of(&QComboBox::currentIndexChanged),[=](int idx){
                double nv=steps>0?(double)idx/steps:0;
                if(NovaVst3* hh=resolve()) nova_vst3_param_set(hh,i,nv);
                if(i<face->norms.size()){ face->norms[i]=nv; face->update(); }
                char t2[64]=""; if(NovaVst3* hr=resolve()) nova_vst3_param_text(hr,i,nv,t2,64);
                if(dev && i<dev->params.size()){ dev->params[i].norm=nv; dev->params[i].value=QString::fromUtf8(t2); }
                if(onChanged) onChanged();
            });
            C->refr[i]=[=](double nv){ QSignalBlocker b(combo); combo->setCurrentIndex(qBound(0,(int)(nv*steps+0.5),steps)); };
            bl->addWidget(cap); bl->addWidget(combo);
            gl->addWidget(box, i/6, i%6);
        } else {       // MANDO
            QFrame* box=new QFrame; box->setStyleSheet("QFrame{background:#15151b;border:1px solid #26262e;border-radius:6px;}");
            QVBoxLayout* bl=new QVBoxLayout(box); bl->setContentsMargins(4,4,4,2); bl->setSpacing(0); bl->setAlignment(Qt::AlignHCenter);
            Knob* k=new Knob(label, QString::fromUtf8(tx)+(unit.isEmpty()?"":" "+unit), cur);
            k->setAccent(accent); k->rad=17; k->setFixedSize(88,66);
            k->onChange=[=](float nv){
                if(NovaVst3* hh=resolve()) nova_vst3_param_set(hh, i, nv);
                char t2[64]=""; NovaVst3* hr=resolve(); if(hr) nova_vst3_param_text(hr,i,nv,t2,64);
                k->setVal(QString::fromUtf8(t2)+(unit.isEmpty()?"":" "+unit));
                if(i<face->norms.size()){ face->norms[i]=nv; face->update(); }
                if(dev && i<dev->params.size()){ dev->params[i].norm=nv; dev->params[i].value=QString::fromUtf8(t2); }
                if(onChanged) onChanged();
            };
            C->refr[i]=[=](double nv){ k->setNorm(nv); char t2[64]=""; if(NovaVst3* hr=resolve()) nova_vst3_param_text(hr,i,nv,t2,64); k->setVal(QString::fromUtf8(t2)+(unit.isEmpty()?"":" "+unit)); };
            bl->addWidget(k,0,Qt::AlignHCenter);
            gl->addWidget(box, i/6, i%6);
        }
    }
    v->addWidget(grid);

    // ---------- presets (fábrica + usuario, con guardar/cargar) ----------
    {
        auto applyP=[=](const NovaPreset& P){ NovaVst3* h=resolve();
            for(const QPair<int,double>& pr: P.set){ int i=pr.first; double nv=pr.second; if(i<0||i>=np) continue;
                if(h) nova_vst3_param_set(h,i,nv); if(i<face->norms.size()) face->norms[i]=nv;
                char t2[64]=""; if(h) nova_vst3_param_text(h,i,nv,t2,64);
                if(dev && i<dev->params.size()){ dev->params[i].norm=nv; dev->params[i].value=QString::fromUtf8(t2); }
                if(i<C->refr.size() && C->refr[i]) C->refr[i](nv); }
            face->update(); if(onChanged) onChanged(); };
        auto gatherP=[=](){ QVector<double> n; n.reserve(np); for(int i=0;i<np;i++) n.push_back(i<face->norms.size()?face->norms[i]:0.5); return n; };
        novaWirePresetBar(hl, dl, pluginName, accent, novaPresetsFor(pluginName), gatherP, applyP);
    }

    // ---------- pie ----------
    QLabel* hint=new QLabel("Arrastra los mandos (Shift = fino, doble clic = centro) \u00b7 Guardar crea tu propio preset");
    hint->setStyleSheet("color:#6a6a78;font-size:10px;"); v->addWidget(hint);
    dl->show();
}

// ====== Implementación del editor del detector de tonalidad ======
inline void novaShowKeyEditor(QWidget* parent, const QString& pluginName,
                              std::function<NovaVst3*()> resolve, Device* dev,
                              std::function<void()> onChanged){
    (void)dev;(void)onChanged;
    static const char* KEYS[24]={
      "Do mayor","Do# mayor","Re mayor","Re# mayor","Mi mayor","Fa mayor",
      "Fa# mayor","Sol mayor","Sol# mayor","La mayor","La# mayor","Si mayor",
      "Do menor","Do# menor","Re menor","Re# menor","Mi menor","Fa menor",
      "Fa# menor","Sol menor","Sol# menor","La menor","La# menor","Si menor"};
    // Camelot (rueda armónica) por índice de tonalidad
    static const char* CAM[24]={
      "8B","3B","10B","5B","12B","7B","2B","9B","4B","11B","6B","1B",      // mayores Do..Si
      "5A","12A","7A","2A","9A","4A","11A","6A","1A","8A","3A","10A"};     // menores Do..Si
    QColor accent=novaPluginAccent(pluginName);
    QString accCss=QString("rgb(%1,%2,%3)").arg(accent.red()).arg(accent.green()).arg(accent.blue());

    QDialog* dl=new QDialog(parent); dl->setWindowTitle(pluginName+" \u2014 NovaDAW");
    dl->setAttribute(Qt::WA_DeleteOnClose); dl->resize(760,470);
    dl->setStyleSheet("QDialog{background:#0e0e12;} QLabel{color:#cfcfd6;}");
    QVBoxLayout* v=new QVBoxLayout(dl); v->setContentsMargins(14,12,14,12); v->setSpacing(10);

    // cabecera
    QWidget* hdr=new QWidget; QHBoxLayout* hl=new QHBoxLayout(hdr); hl->setContentsMargins(0,0,0,0);
    QLabel* nm=new QLabel(pluginName); nm->setStyleSheet(QString("color:%1;font-size:18px;font-weight:800;").arg(accCss));
    QVBoxLayout* tv=new QVBoxLayout; tv->setSpacing(1);
    QLabel* sub=new QLabel(novaPluginSubtitle(pluginName)); sub->setStyleSheet("color:#6f6f80;font-size:10px;letter-spacing:2px;");
    tv->addWidget(nm); tv->addWidget(sub); hl->addLayout(tv); hl->addStretch();
    v->addWidget(hdr);

    KeyFace* face=new KeyFace(accent); v->addWidget(face,1);

    // controles de entrada
    QWidget* row=new QWidget; QHBoxLayout* rl=new QHBoxLayout(row); rl->setContentsMargins(2,0,2,0); rl->setSpacing(14);
    QLabel* el=new QLabel("Estabilidad"); el->setStyleSheet("color:#9a9aa8;font-size:11px;"); rl->addWidget(el);
    QSlider* est=new QSlider(Qt::Horizontal); est->setRange(0,100);
    { NovaVst3* h=resolve(); double cur = h? nova_vst3_param_get(h,0):0.7; est->setValue((int)(cur*100)); }
    est->setFixedWidth(180);
    est->setStyleSheet(QString("QSlider::groove:horizontal{height:5px;background:#24242c;border-radius:2px;}"
        "QSlider::handle:horizontal{width:14px;margin:-6px 0;border-radius:7px;background:%1;}"
        "QSlider::sub-page:horizontal{background:%1;border-radius:2px;}").arg(accCss));
    QObject::connect(est,&QSlider::valueChanged,[=](int val){ if(NovaVst3* h=resolve()) nova_vst3_param_set(h,0,val/100.0);
        if(dev && dev->params.size()>0){ dev->params[0].norm=val/100.0; } });
    rl->addWidget(est);
    QLabel* eh=new QLabel("más alta = lectura más estable"); eh->setStyleSheet("color:#5f5f6c;font-size:10px;"); rl->addWidget(eh);
    rl->addStretch();
    QPushButton* rb=new QPushButton("Reiniciar análisis");
    rb->setStyleSheet(QString("QPushButton{background:#1b1b22;color:#e0e0e6;border:1px solid %1;border-radius:6px;padding:6px 14px;}"
        "QPushButton:hover{background:#24242c;}").arg(accCss));
    QObject::connect(rb,&QPushButton::clicked,[=](){ if(NovaVst3* h=resolve()){ nova_vst3_param_set(h,1,1.0);
        QTimer::singleShot(120,[resolve]{ if(NovaVst3* h2=resolve()) nova_vst3_param_set(h2,1,0.0); }); } });
    rl->addWidget(rb);
    v->addWidget(row);

    QLabel* foot=new QLabel("Reproduce la canción con el plugin en la pista: la tonalidad se afina sola en unos segundos.");
    foot->setStyleSheet("color:#6a6a78;font-size:10px;"); v->addWidget(foot);

    // sondeo en vivo del resultado
    QTimer* poll=new QTimer(dl); QObject::connect(poll,&QTimer::timeout,[=](){
        NovaVst3* h=resolve();
        if(!h){ face->keyText="\u2014"; face->keyAlt="Pulsa reproducir para analizar"; face->conf=0; for(int i=0;i<12;i++)face->ch[i]=0; face->update(); return; }
        int key=(int)lround(nova_vst3_param_get(h,2)*23.0); if(key<0)key=0; if(key>23)key=23;
        double conf=nova_vst3_param_get(h,3);
        for(int i=0;i<12;i++) face->ch[i]=nova_vst3_param_get(h,4+i);
        face->keyText=QString::fromUtf8(KEYS[key]);
        // relativa
        int rel = (key<12)? 12+((key+9)%12) : ((key-12)+3)%12;
        face->keyAlt=QString("relativa: %1   \u00b7   Camelot %2").arg(QString::fromUtf8(KEYS[rel])).arg(CAM[key]);
        face->conf=conf; face->update();
    });
    poll->start(120);
    dl->show();
}

// ====== Editor dedicado del autotune (NovaTune) — estilo nuevos plugins + animación ======
class TuneFace : public QWidget {
public:
    QColor accent; double det=0, cents=0, tgt=0, voiced=0;
    static const int HN=220;
    double hdet[HN], htgt[HN], hvo[HN]; int hpos=0;
    double animT=0; QTimer animTimer;
    TuneFace(QColor a,QWidget* p=nullptr):QWidget(p),accent(a){
        for(int i=0;i<HN;i++){hdet[i]=0;htgt[i]=0;hvo[i]=0;}
        setMinimumHeight(300);
        QObject::connect(&animTimer,&QTimer::timeout,this,[this]{ animT+=0.033; if(animT>1e6)animT=0; update(); });
        animTimer.start(33);
    }
    void push(double d,double c,double t,double v){ det=d;cents=c;tgt=t;voiced=v;
        hpos=(hpos+1)%HN; hdet[hpos]=d; htgt[hpos]=t; hvo[hpos]=v; }
    static QString noteName(double midi,bool withOct=true){
        static const char* NN[12]={"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
        int m=(int)lround(midi); int pc=((m%12)+12)%12; int oct=m/12-1;
        return withOct? QString("%1%2").arg(QString::fromUtf8(NN[pc])).arg(oct) : QString::fromUtf8(NN[pc]);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter g(this); g.setRenderHint(QPainter::Antialiasing);
        int W=width(),H=height();
        QLinearGradient bg(0,0,0,H); bg.setColorAt(0,QColor(0x14,0x16,0x1c)); bg.setColorAt(1,QColor(0x0d,0x0e,0x12));
        g.fillRect(rect(),bg);
        bool on = voiced>0.15;
        QColor acc=accent, accG=accent.lighter(135);
        // ================= panel izquierdo: nota + cents + teclado =================
        int lw=W*0.40; QRectF lp(14,14,lw-20,H-28);
        g.setPen(QPen(QColor(acc.red(),acc.green(),acc.blue(),80),1));
        g.setBrush(QColor(0x10,0x12,0x18)); g.drawRoundedRect(lp,12,12);
        g.setPen(QColor(0x7a,0x7a,0x88)); g.setFont(QFont("",9,QFont::Bold));
        g.drawText(QRectF(lp.x()+16,lp.y()+12,lp.width()-32,16),Qt::AlignLeft,"TONO DETECTADO");
        // nota grande
        QString nt = on? noteName(det) : "\u2014";
        g.setFont(QFont("",46,QFont::Black)); g.setPen(on?accG:QColor(0x40,0x44,0x4e));
        g.drawText(QRectF(lp.x()+16,lp.y()+26,lp.width()-32,72),Qt::AlignLeft|Qt::AlignVCenter,nt);
        // Hz
        double hz = on? 440.0*pow(2.0,(det-69.0)/12.0):0;
        g.setFont(QFont("",11)); g.setPen(QColor(0x9a,0x9a,0xa8));
        g.drawText(QRectF(lp.x()+16,lp.y()+100,lp.width()-32,18),Qt::AlignLeft, on?QString("%1 Hz").arg(hz,0,'f',1):"sin voz");
        // medidor de cents (-50..+50)
        double my=lp.y()+140; QRectF mb(lp.x()+16,my,lp.width()-32,10);
        g.setBrush(QColor(0x22,0x24,0x2c)); g.setPen(Qt::NoPen); g.drawRoundedRect(mb,5,5);
        // marca central y ticks
        g.setPen(QColor(0x45,0x48,0x52)); double cx=mb.center().x();
        g.drawLine(QPointF(cx,mb.top()-3),QPointF(cx,mb.bottom()+3));
        if(on){ double frac=qBound(-1.0,cents/50.0,1.0); double nx=cx+frac*(mb.width()/2-4);
            QColor cc = fabs(cents)<8? QColor(0x4f,0xd3,0x8a) : (fabs(cents)<22?QColor(0xd8,0xc0,0x55):QColor(0xe0,0x6a,0x5a));
            g.setBrush(cc); g.setPen(Qt::NoPen);
            double pulse=0.6+0.4*sin(animT*5.0);
            g.drawEllipse(QPointF(nx,mb.center().y()),6,6);
            g.setBrush(QColor(cc.red(),cc.green(),cc.blue(),(int)(70*pulse))); g.drawEllipse(QPointF(nx,mb.center().y()),10,10);
        }
        g.setFont(QFont("",8)); g.setPen(QColor(0x6a,0x6a,0x78));
        g.drawText(QRectF(mb.x(),mb.bottom()+4,60,14),Qt::AlignLeft,"-50");
        g.drawText(QRectF(mb.right()-60,mb.bottom()+4,60,14),Qt::AlignRight,"+50");
        g.setPen(on?QColor(0xcf,0xcf,0xd6):QColor(0x5a,0x5a,0x66)); g.setFont(QFont("",10,QFont::Bold));
        g.drawText(QRectF(mb.x(),mb.bottom()+2,mb.width(),16),Qt::AlignHCenter, on?QString("%1%2 cents").arg(cents>=0?"+":"").arg((int)lround(cents)):"");
        // teclado de una octava con la nota objetivo resaltada
        double ky=lp.bottom()-70, kh=54, kx=lp.x()+16, kw=lp.width()-32;
        int wk[7]={0,2,4,5,7,9,11}; const char* wl[7]={"Do","Re","Mi","Fa","Sol","La","Si"};
        int tgtpc = on? (((int)lround(tgt)%12)+12)%12 : -1;
        double wkw=kw/7.0;
        for(int i=0;i<7;i++){ QRectF wr(kx+i*wkw,ky,wkw-2,kh);
            bool hot=(wk[i]==tgtpc);
            g.setBrush(hot?acc:QColor(0xe8,0xe8,0xee)); g.setPen(QColor(0x20,0x22,0x28));
            g.drawRoundedRect(wr,3,3);
            if(hot){ double pulse=0.5+0.5*sin(animT*4.0); g.setBrush(QColor(255,255,255,(int)(60*pulse))); g.setPen(Qt::NoPen); g.drawRoundedRect(wr,3,3); }
            g.setPen(hot?QColor(0xf4,0xf6,0xf4):QColor(0x44,0x48,0x52)); g.setFont(QFont("",8,hot?QFont::Bold:QFont::Normal));
            g.drawText(QRectF(wr.x(),wr.bottom()-15,wr.width(),14),Qt::AlignHCenter,QString::fromUtf8(wl[i]));
        }
        // teclas negras
        int bkpos[5]={0,1,3,4,5}; int bkpc[5]={1,3,6,8,10};
        for(int j=0;j<5;j++){ double bxp=kx+(bkpos[j]+1)*wkw-wkw*0.3; QRectF br(bxp,ky,wkw*0.6,kh*0.62);
            bool hot=(bkpc[j]==tgtpc); g.setBrush(hot?acc.darker(110):QColor(0x14,0x16,0x1c)); g.setPen(QColor(0x08,0x09,0x0c));
            g.drawRoundedRect(br,2,2); }
        // ================= panel derecho: gráfica de tono (desplazándose) =================
        int rx=lw+6, rw=W-rx-14; QRectF rp(rx,14,rw,H-28);
        g.setPen(QPen(QColor(acc.red(),acc.green(),acc.blue(),60),1));
        g.setBrush(QColor(0x0d,0x0f,0x14)); g.drawRoundedRect(rp,12,12);
        g.setPen(QColor(0x7a,0x7a,0x88)); g.setFont(QFont("",9,QFont::Bold));
        g.drawText(QRectF(rp.x()+14,rp.y()+10,rp.width()-28,16),Qt::AlignLeft,"CURVA DE TONO");
        g.drawText(QRectF(rp.x()+14,rp.y()+10,rp.width()-28,16),Qt::AlignRight,"entrada \u00b7 corregido");
        // centro vertical: nota actual (o objetivo)
        double center = on? tgt : 60; int lo=(int)center-7, hi=(int)center+7;
        QRectF gr(rp.x()+42,rp.y()+34,rp.width()-56,rp.height()-50);
        auto y4=[&](double midi){ double f=(midi-lo)/(double)(hi-lo); return gr.bottom()-f*gr.height(); };
        // rejilla de semitonos
        for(int m=lo;m<=hi;m++){ double yy=y4(m); bool isC=(((m%12)+12)%12==0);
            g.setPen(QColor(isC?0x33:0x22, isC?0x36:0x24, isC?0x40:0x2c)); g.drawLine(QPointF(gr.left(),yy),QPointF(gr.right(),yy));
            if(m%2==0||isC){ g.setPen(QColor(0x60,0x62,0x70)); g.setFont(QFont("",7));
                g.drawText(QRectF(rp.x()+6,yy-7,34,14),Qt::AlignRight|Qt::AlignVCenter,noteName(m)); } }
        // trazos: entrada (gris) y objetivo (acento, escalonado)
        auto drawTrace=[&](bool target,QColor col,double wdt){
            QPainterPath path; bool started=false;
            for(int k=0;k<HN;k++){ int idx=(hpos+1+k)%HN; double v=hvo[idx]; if(v<=0.1){ started=false; continue; }
                double midi=target?htgt[idx]:hdet[idx]; if(midi<lo-2||midi>hi+2){ started=false; continue; }
                double xx=gr.left()+ (double)k/(HN-1)*gr.width(); double yy=y4(midi);
                if(!started){ path.moveTo(xx,yy); started=true; } else path.lineTo(xx,yy); }
            g.setPen(QPen(col,wdt)); g.setBrush(Qt::NoBrush); g.drawPath(path);
        };
        drawTrace(false,QColor(0x7a,0x7e,0x8a),1.6);          // entrada
        // brillo del objetivo
        QColor glow(acc.red(),acc.green(),acc.blue(),90); drawTrace(true,glow,5.0); drawTrace(true,accG,2.2);
        // cursor vivo en el borde derecho
        if(on){ double yy=y4(det); g.setBrush(accG); g.setPen(Qt::NoPen);
            g.drawEllipse(QPointF(gr.right(),yy),4,4);
            double pulse=0.5+0.5*sin(animT*6.0); g.setBrush(QColor(accG.red(),accG.green(),accG.blue(),(int)(80*pulse)));
            g.drawEllipse(QPointF(gr.right(),yy),8,8); }
        // barrido sutil
        double sweep=fmod(animT*0.12,1.0)*gr.width();
        g.setPen(QPen(QColor(acc.red(),acc.green(),acc.blue(),30),1)); g.drawLine(QPointF(gr.left()+sweep,gr.top()),QPointF(gr.left()+sweep,gr.bottom()));
        g.setFont(QFont("",8)); g.setPen(QColor(0x6a,0x6a,0x78));
        g.drawText(QRectF(rp.x()+14,rp.bottom()-16,rp.width()-28,14),Qt::AlignRight,"velocidad y latencia según los mandos");
    }
};

inline void novaShowTuneEditor(QWidget* parent, const QString& pluginName,
                               std::function<NovaVst3*()> resolve, Device* dev,
                               std::function<void()> onChanged){
    NovaVst3* h0=resolve();
    if(!h0){ if(parent) if(QMainWindow*mw=qobject_cast<QMainWindow*>(parent->window())) mw->statusBar()->showMessage("Pon el plugin en una pista y pulsa reproducir para abrir su pantalla",4000); return; }
    QColor accent=novaPluginAccent(pluginName);
    QString accCss=QString("rgb(%1,%2,%3)").arg(accent.red()).arg(accent.green()).arg(accent.blue());
    QDialog* dl=new QDialog(parent); dl->setWindowTitle(pluginName+" \u2014 NovaDAW");
    dl->setAttribute(Qt::WA_DeleteOnClose); dl->resize(820,560);
    dl->setStyleSheet("QDialog{background:#0e0e12;} QLabel{color:#cfcfd6;}"
        "QComboBox{background:#1b1b22;color:#e0e0e6;border:1px solid #33333c;border-radius:4px;padding:3px 6px;}"
        "QComboBox QAbstractItemView{background:#1b1b22;color:#e0e0e6;selection-background-color:#3a6ea5;}");
    QVBoxLayout* v=new QVBoxLayout(dl); v->setContentsMargins(14,12,14,12); v->setSpacing(10);

    // ---- cabecera + barra de presets (línea de los nuevos plugins) ----
    QWidget* hdr=new QWidget; QHBoxLayout* hl=new QHBoxLayout(hdr); hl->setContentsMargins(0,0,0,0);
    QVBoxLayout* tv=new QVBoxLayout; tv->setSpacing(1);
    QLabel* nm=new QLabel(pluginName); nm->setStyleSheet(QString("color:%1;font-size:18px;font-weight:800;").arg(accCss));
    QLabel* sub=new QLabel(novaPluginSubtitle(pluginName).isEmpty()?"AUTOTUNE \u00b7 CORRECCI\u00d3N DE TONO EN TIEMPO REAL":novaPluginSubtitle(pluginName));
    sub->setStyleSheet("color:#6f6f80;font-size:10px;letter-spacing:2px;");
    tv->addWidget(nm); tv->addWidget(sub); hl->addLayout(tv); hl->addStretch();

    TuneFace* face=new TuneFace(accent);

    // controles (solo parámetros de ENTRADA 0..5)
    struct Refr { QVector<std::function<void(double)>> f; }; Refr* C=new Refr(); C->f.resize(6);
    QWidget* grid=new QWidget; QGridLayout* gl=new QGridLayout(grid); gl->setContentsMargins(0,0,0,0); gl->setSpacing(8);
    for(int i=0;i<6;i++){
        char nmc[64]="",un[32]=""; double df=0.5; nova_vst3_param_info(h0,i,nmc,64,un,32,&df);
        double cur=nova_vst3_param_get(h0,i); char tx[64]=""; nova_vst3_param_text(h0,i,cur,tx,64);
        QString label=QString::fromUtf8(nmc), unit=QString::fromUtf8(un);
        int steps=nova_vst3_param_step(h0,i);
        QFrame* box=new QFrame; box->setStyleSheet("QFrame{background:#15151b;border:1px solid #26262e;border-radius:6px;}");
        QVBoxLayout* bl=new QVBoxLayout(box); bl->setContentsMargins(6,5,6,6); bl->setSpacing(3); bl->setAlignment(Qt::AlignHCenter);
        if(steps>0){
            QLabel* cap=new QLabel(label); cap->setStyleSheet(QString("color:%1;font-size:10px;font-weight:bold;letter-spacing:1px;border:0;").arg(accCss));
            QComboBox* combo=new QComboBox; combo->setStyleSheet("border:1px solid #33333c;");
            for(int s=0;s<=steps;s++){ double nv=(double)s/steps; char t3[64]=""; nova_vst3_param_text(h0,i,nv,t3,64); combo->addItem(QString::fromUtf8(t3)); }
            combo->setCurrentIndex(qBound(0,(int)(cur*steps+0.5),steps));
            QObject::connect(combo,QOverload<int>::of(&QComboBox::currentIndexChanged),[=](int idx){ double nv=steps>0?(double)idx/steps:0;
                if(NovaVst3* hh=resolve()) nova_vst3_param_set(hh,i,nv);
                char t2[64]=""; if(NovaVst3*hr=resolve()) nova_vst3_param_text(hr,i,nv,t2,64);
                if(dev&&i<dev->params.size()){dev->params[i].norm=nv;dev->params[i].value=QString::fromUtf8(t2);} if(onChanged)onChanged(); });
            C->f[i]=[=](double nv){ QSignalBlocker b(combo); combo->setCurrentIndex(qBound(0,(int)(nv*steps+0.5),steps)); };
            bl->addWidget(cap); bl->addWidget(combo);
        } else {
            Knob* k=new Knob(label, QString::fromUtf8(tx)+(unit.isEmpty()?"":" "+unit), cur);
            k->setAccent(accent); k->rad=18; k->setFixedSize(96,70);
            k->onChange=[=](float nv){ if(NovaVst3* hh=resolve()) nova_vst3_param_set(hh,i,nv);
                char t2[64]=""; NovaVst3*hr=resolve(); if(hr) nova_vst3_param_text(hr,i,nv,t2,64);
                k->setVal(QString::fromUtf8(t2)+(unit.isEmpty()?"":" "+unit));
                if(dev&&i<dev->params.size()){dev->params[i].norm=nv;dev->params[i].value=QString::fromUtf8(t2);} if(onChanged)onChanged(); };
            C->f[i]=[=](double nv){ k->setNorm(nv); char t2[64]=""; if(NovaVst3*hr=resolve()) nova_vst3_param_text(hr,i,nv,t2,64); k->setVal(QString::fromUtf8(t2)+(unit.isEmpty()?"":" "+unit)); };
            bl->addWidget(k,0,Qt::AlignHCenter);
        }
        gl->addWidget(box,0,i);
    }

    // preset bar (fábrica + usuario) sobre los 6 parámetros de entrada
    auto applyP=[=](const NovaPreset& P){ NovaVst3* h=resolve();
        for(const QPair<int,double>& prp: P.set){ int i=prp.first; double nv=prp.second; if(i<0||i>=6) continue;
            if(h) nova_vst3_param_set(h,i,nv);
            if(dev&&i<dev->params.size()){ dev->params[i].norm=nv; char t2[64]=""; if(h)nova_vst3_param_text(h,i,nv,t2,64); dev->params[i].value=QString::fromUtf8(t2);} 
            if(i<C->f.size()&&C->f[i]) C->f[i](nv); }
        if(onChanged) onChanged(); };
    auto gatherP=[=](){ QVector<double> n; NovaVst3* h=resolve(); for(int i=0;i<6;i++) n.push_back(h?nova_vst3_param_get(h,i):0.5); return n; };
    novaWirePresetBar(hl, dl, pluginName, accent, novaPresetsFor(pluginName), gatherP, applyP);

    v->addWidget(hdr);
    v->addWidget(face,1);
    v->addWidget(grid);
    QLabel* hint=new QLabel("Canta con el plugin en la pista: el tono detectado y el corregido se dibujan en vivo \u00b7 Guardar crea tu preset");
    hint->setStyleSheet("color:#6a6a78;font-size:10px;"); v->addWidget(hint);

    // sondeo en vivo
    QTimer* poll=new QTimer(dl); QObject::connect(poll,&QTimer::timeout,[=](){
        NovaVst3* h=resolve(); if(!h){ face->push(0,0,0,0); return; }
        double det=nova_vst3_param_get(h,6)*127.0;
        double cents=nova_vst3_param_get(h,7)*100.0-50.0;
        double tgt=nova_vst3_param_get(h,8)*127.0;
        double vo=nova_vst3_param_get(h,9);
        face->push(det,cents,tgt,vo);
    });
    poll->start(60);
    dl->show();
}

#endif
