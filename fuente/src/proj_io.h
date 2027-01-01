// NovaDAW3 — guardar/abrir proyecto (.ndaw, formato de texto)
#pragma once
#include "model.h"
#include "peaks.h"
#include <QFile>
#include <QTextStream>
#include <QRegExp>
#include <QStringList>

namespace ProjIO {
inline QString col(const QColor&c){ return QString("%1,%2,%3").arg(c.red()).arg(c.green()).arg(c.blue()); }
inline QColor  pcol(const QString&s){ auto p=s.split(','); return QColor(p.value(0).toInt(),p.value(1).toInt(),p.value(2).toInt()); }

// --- cache de picos de onda en disco (compacto: 1 byte/pico, base64) ---
// Evita releer y decimar los WAV al abrir un proyecto grande: la onda se dibuja
// al instante. Los picos (0..1) se cuantizan a 8 bits; precision de sobra para
// dibujar. Si no estan en el .ndaw (proyectos viejos), se recalculan como antes.
inline QString peaksEncode(const QVector<float>&pk){
    QByteArray b; b.resize(pk.size());
    for(int i=0;i<pk.size();++i){ float v=pk[i]; if(v<0)v=0; if(v>1)v=1;
        b[i]=(char)(unsigned char)(int)(v*255.0f+0.5f); }
    return QString::fromLatin1(b.toBase64());
}
inline void peaksDecode(QVector<float>&pk, int count, const QString&b64){
    QByteArray b=QByteArray::fromBase64(b64.toLatin1());
    int n = count>0? count : b.size(); if(n>b.size()) n=b.size();
    pk.resize(n);
    for(int i=0;i<n;++i) pk[i]=(unsigned char)b[i]/255.0f;
}

inline bool save(const Project&P, const QString&path){
    QFile f(path); if(!f.open(QIODevice::WriteOnly|QIODevice::Text)) return false;
    QTextStream o(&f);
    o<<"NDAW 1\n"<<"BPM "<<P.bpm<<"\n"<<"NAME "<<P.name<<"\n"<<"SWING "<<P.swing<<"\n";
    for(const Track&t:P.tracks){
        o<<"TRACK\t"<<t.name<<"\t"<<col(t.edge)<<"\t"<<(t.isGroup?1:0)<<"\t"<<t.childCount
         <<"\t"<<(t.hasTakes?1:0)<<"\t"<<(t.autoShown?1:0)<<"\t"<<t.autoParam
         <<"\t"<<t.indent<<"\t"<<t.inputSrc<<"\t"<<t.monitor<<"\t"<<t.sendA<<"\t"<<t.sendB<<"\t"<<(t.sendPre?1:0)<<"\t"<<t.outTarget
         <<"\t"<<t.sendC<<"\t"<<t.sendD<<"\t"<<t.tapPoint<<"\t"<<(t.rackOn?1:0)
         <<"\t"<<(int)t.kind<<"\t"<<t.busSrcTrackMi<<"\t"<<t.busSrcIdx<<"\t"<<t.rowH<<"\n";   // tipo, ruteo de bus y altura (compat)
        if(!t.sound.isEmpty()) o<<"SND\t"<<t.sound<<"\t"<<t.iTono<<"\t"<<t.iAtaque<<"\t"<<t.iLiberacion<<"\t"<<t.iPegada<<"\t"<<t.iDrive<<"\t"<<t.iNivel<<"\n";
        for(const Device&d:t.devices){   // plugins/efectos de la pista
            o<<"DEV\t"<<d.name<<"\t"<<(d.pluginClap?1:0)<<"\t"<<d.pluginPath<<"\t"<<d.sidechainSrc<<"\t"<<d.chain<<"\n";   // chain al final (compat)
            // ESTADO del plugin (instrumento cargado): base64 en su propia línea, tras el DEV
            if(!d.state.isEmpty()) o<<"PSTATE\t"<<QString::fromLatin1(d.state.toBase64())<<"\n";
            for(const RackZone&z:d.zones) o<<"ZONE\t"<<z.instrument<<"\t"<<z.loKey<<"\t"<<z.hiKey<<"\t"<<z.loVel<<"\t"<<z.hiVel<<"\n";
        }
        for(const Take&tk:t.takes){ o<<"TAKE\t"<<tk.name<<"\t"<<col(tk.color)<<"\t"<<(tk.warp?1:0)
            <<"\t"<<tk.wavFile<<"\t"<<tk.startBeat<<"\t"<<tk.lenBeat<<"\t"<<tk.pcmCh<<"\n";
            if(!tk.peaks.isEmpty()) o<<"TPEAKS\t"<<tk.peaks.size()<<"\t"<<peaksEncode(tk.peaks)<<"\n"; }
        for(const Clip&c:t.clips){
            o<<"CLIP\t"<<c.startBeat<<"\t"<<c.lenBeat<<"\t"<<c.name<<"\t"<<(c.warp?1:0)<<"\t"<<col(c.color)<<"\t"<<c.fadeIn<<"\t"<<c.fadeOut<<"\t"<<(c.active?1:0)<<"\t"<<c.wavPath<<"\t"<<c.warpBpm<<"\t"<<c.srcBeat<<"\t"<<c.srcLen<<"\t"<<c.gainDb<<"\t"<<c.transpose<<"\t"<<c.detune<<"\t"<<(c.loopOn?1:0)<<"\t"<<c.warpMode<<"\t"<<c.pan<<"\t"<<c.loopA<<"\t"<<c.loopB<<"\t"<<c.loopUnitBeats<<"\t"<<(c.fitStretch?1:0)<<"\n";
            if(!c.peaks.isEmpty()) o<<"PEAKS\t"<<c.peaks.size()<<"\t"<<peaksEncode(c.peaks)<<"\n";
            if(!c.onsets.isEmpty()){ o<<"ONSETS\t"<<c.onsets.size(); for(double v:c.onsets)o<<"\t"<<v; o<<"\n"; }
            if(!c.warpMarks.isEmpty()){ o<<"WMARKS\t"<<c.warpMarks.size(); for(double v:c.warpMarks)o<<"\t"<<v; o<<"\n"; }
            if(!c.notes.isEmpty()){ o<<"NOTES\t"<<c.notes.size(); for(const ClipNote&m:c.notes) o<<"\t"<<m.pitch<<"\t"<<m.start<<"\t"<<m.len<<"\t"<<m.vel; o<<"\n";
                bool anyBend=false; for(const ClipNote&m:c.notes) if(m.bend!=0){ anyBend=true; break; }
                if(anyBend){ o<<"NBEND\t"<<c.notes.size(); for(const ClipNote&m:c.notes) o<<"\t"<<m.bend; o<<"\n"; } } }   // MPE (compatible: línea aparte)
        for(const CompRegion&r:t.comp) o<<"COMP\t"<<r.startBeat<<"\t"<<r.endBeat<<"\t"<<r.takeIndex<<"\n";
        for(int i=0;i<t.autoPts.size();++i)
            o<<"AUTO\t"<<t.autoPts[i].x()<<"\t"<<t.autoPts[i].y()<<"\t"<<(i<t.autoCurve.size()?t.autoCurve[i]:0)<<"\n";
        for(const Macro&mc:t.macros)
            o<<"MACRO\t"<<mc.name<<"\t"<<mc.value<<"\t"<<mc.devIdx<<"\t"<<mc.paramIdx<<"\n";
        o<<"ENDTRACK\n";
    }
    for(const Locator&L:P.locators) o<<"LOCATOR\t"<<L.beat<<"\t"<<L.name<<"\n";
    for(const QPointF&p:P.tempoMap) o<<"TEMPOPT\t"<<p.x()<<"\t"<<p.y()<<"\n";
    return true;
}

// Divide una linea en campos: por tabulador si lo hay; si no, por comas-tab mixtas.
inline QStringList fields(const QString&line){
    if(line.contains('\t')) return line.split('\t');
    // formato antiguo tolerante: separar por 2+ espacios o por '|'
    if(line.contains('|')) return line.split('|');
    return line.split(QRegExp("\\s{2,}"));
}
// color en hex de 6 digitos (formato antiguo), p.ej. "1ea0e6" o "aaaaaa"
inline QColor hexcol(const QString&s){ QColor c("#"+s.trimmed()); return c.isValid()? c : QColor(0x9a,0x9a,0x9a); }

// --- Lector del formato ANTIGUO de NovaDAW2 / original (cabecera "NOVADAW 1") ---
//     Esquema en minusculas: track/clip/fx/wav/endtrack, colores en hex, rutas
//     Windows, plugins "clap:<ruta>|<id>". Mapea a las pistas de NovaDAW3 para
//     que el proyecto ABRA y muestre su estructura; el audio (wav) se carga al
//     reproducir si las rutas existen en el equipo.
inline bool loadOld(Project&P, const QStringList&lines){
    Project tmp; Track cur; bool inT=false, inMaster=false; int lastClip=-1;
    auto flush=[&](){ if(inT){ tmp.tracks.push_back(cur); inT=false; } lastClip=-1; };
    for(const QString&raw:lines){
        QString u=raw.trimmed(); if(u.isEmpty()) continue;
        QStringList t=u.split(QRegExp("\\s+"));
        QString key=t.value(0).toLower();
        if(key=="bpm") tmp.bpm=t.value(1).toDouble();
        else if(key=="timesig"){ tmp.tsNum=t.value(1).toInt(); tmp.tsDen=t.value(2).toInt(); }
        else if(key=="mastertrack"){ flush(); inMaster=true; }
        else if(key=="track"){
            flush(); inMaster=false; cur=Track(); inT=true;
            int A=t.value(1).toInt(); int F1=t.value(4).toInt();
            cur.volume=t.value(2).toDouble(); cur.pan=t.value(3).toDouble();
            cur.edge=hexcol(t.value(6));
            cur.name=QStringList(t.mid(7)).join(" "); if(cur.name.isEmpty()) cur.name="Pista";
            if(A>=3){ cur.isGroup=true; cur.childCount=0; }   // bus / grupo
            if(F1==1) cur.indent=1;                            // toma: anidar visualmente
        }
        else if(inMaster){ /* ignorar el bloque mastertrack (solo su fin) */ if(key=="endtrack") inMaster=false; }
        else if(key=="clip" && inT){
            // formato antiguo: clip <color> <activo> <srcBeat> <startBeat> <lenBeat> <fadeIn> <fadeOut> <?> <nombre>
            // (antes se leían startBeat/lenBeat desplazados una columna -> clips mal colocados y mudos)
            Clip c; c.color=cur.edge;
            c.active=(t.value(2).toInt()!=0);
            c.startBeat=t.value(4).toDouble();
            c.lenBeat =t.value(5).toDouble(); if(c.lenBeat<=0)c.lenBeat=4;
            // srcBeat/srcLen se quedan a 0: se reproduce el WAV completo desde startBeat (recuperación segura)
            c.fadeIn=t.value(6).toDouble(); c.fadeOut=t.value(7).toDouble();
            c.name=QStringList(t.mid(9)).join(" ");
            cur.clips.push_back(c); lastClip=cur.clips.size()-1;
        }
        else if(key=="color" && inT && lastClip>=0) cur.clips[lastClip].color=hexcol(t.value(1));
        else if(key=="warp"  && inT && lastClip>=0){ cur.clips[lastClip].warp=(t.value(1).toInt()!=0);
            cur.clips[lastClip].warpBpm=t.value(2).toDouble(); }
        else if(key=="wav"   && inT && lastClip>=0) cur.clips[lastClip].wavPath=u.mid(4).trimmed();
        else if(key=="fx" && inT){
            int sp1=u.indexOf(' '); int sp2=u.indexOf(' ', sp1+1);
            QString ref = sp2>=0? u.mid(sp2+1).trimmed() : QString();
            bool clap=ref.startsWith("clap:",Qt::CaseInsensitive);
            bool vst = ref.startsWith("vst3:",Qt::CaseInsensitive);
            if(clap||vst){
                QString pathid = ref.mid(ref.indexOf(':')+1);
                QString path = pathid.section('|',0,0);
                QString base = path.section('\\',-1).section('/',-1);
                base.remove(".clap",Qt::CaseInsensitive).remove(".vst3",Qt::CaseInsensitive);
                Device d; d.pluginPath=path; d.pluginClap=clap; d.name=base; d.mode=clap?"CLAP":"VST3";
                d.params={ {"Mezcla","100%",1.0} };
                cur.devices.push_back(d);
            }
        }
        else if(key=="endtrack") flush();
    }
    flush();
    if(tmp.tracks.isEmpty()) return false;
    P=tmp; return true;
}

inline bool load(Project&P, const QString&path){
    QFile f(path); if(!f.open(QIODevice::ReadOnly|QIODevice::Text)) return false;
    QTextStream in(&f);
    // leer todo y detectar el formato por la cabecera
    QStringList allLines; while(!in.atEnd()) allLines<<in.readLine();
    for(const QString&l:allLines){ QString u=l.trimmed(); if(u.isEmpty()) continue;
        if(u.startsWith("NOVADAW",Qt::CaseInsensitive)) return loadOld(P, allLines);  // formato antiguo
        break; }
    Project tmp;                     // parsear a un proyecto TEMPORAL (no destructivo)
    Track cur; bool inT=false;
    auto flush=[&](){ if(inT){ tmp.tracks.push_back(cur); inT=false; } };
    for(const QString&line : allLines){
        QString u=line.trimmed();
        if(u.startsWith("BPM ")) tmp.bpm=u.mid(4).toDouble();
        else if(u.startsWith("SWING ")) tmp.swing=u.mid(6).toDouble();   // groove/swing global
        else if(u.startsWith("TEMPO ")) tmp.bpm=u.mid(6).toDouble();     // alias antiguo
        else if(u.startsWith("NAME ")) tmp.name=line.mid(line.indexOf("NAME ")+5);
        else if(u.startsWith("TRACK")){ flush(); cur=Track(); inT=true; auto p=fields(line);
            cur.name=p.value(1); cur.edge=pcol(p.value(2)); cur.isGroup=p.value(3).toInt();
            cur.childCount=p.value(4).toInt(); cur.hasTakes=p.value(5).toInt();
            cur.autoShown=p.value(6).toInt(); if(p.size()>7) cur.autoParam=p.value(7);
            // campos nuevos (retrocompatibles: los .ndaw viejos no los traen)
            if(p.size()>8)  cur.indent=p.value(8).toInt();
            if(p.size()>9)  cur.inputSrc=p.value(9);
            if(p.size()>10) cur.monitor=p.value(10).toInt();
            if(p.size()>11) cur.sendA=p.value(11).toDouble();
            if(p.size()>12) cur.sendB=p.value(12).toDouble();
            if(p.size()>13) cur.sendPre=p.value(13).toInt();
            if(p.size()>14) cur.outTarget=p.value(14).toInt();
            if(p.size()>15) cur.sendC=p.value(15).toDouble();
            if(p.size()>16) cur.sendD=p.value(16).toDouble();
            if(p.size()>17) cur.tapPoint=p.value(17).toInt();
            if(p.size()>18) cur.rackOn=(p.value(18).toInt()!=0);
            if(p.size()>19) cur.kind=(TrackKind)p.value(19).toInt();   // tipo de pista (audio/instrumento/retorno)
            if(p.size()>20) cur.busSrcTrackMi=p.value(20).toInt();     // ruteo: recibe bus de un instrumento
            if(p.size()>21) cur.busSrcIdx=p.value(21).toInt();
            if(p.size()>22) cur.rowH=p.value(22).toInt();              // altura de la pista en el arreglo
            if(cur.name.isEmpty()) cur.name="Pista"; }
        else if(u.startsWith("DEV")){ if(!inT){cur=Track();inT=true;} auto p=fields(line);
            Device d; d.name=p.value(1); d.pluginClap=p.value(2).toInt(); d.pluginPath=p.value(3);
            d.sidechainSrc = p.value(4).isEmpty()? -1 : p.value(4).toInt();
            if(p.size()>5) d.chain=p.value(5).toInt();
            d.mode=d.pluginPath.isEmpty()?"Plugin":(d.pluginClap?"CLAP":"VST3");
            d.params={ {"Mezcla","100%",1.0} }; cur.devices.push_back(d); }
        else if(u.startsWith("PSTATE")){ auto p=fields(line);   // estado del plugin -> al último DEV
            if(!cur.devices.isEmpty()) cur.devices.last().state=QByteArray::fromBase64(p.value(1).toLatin1()); }
        else if(u.startsWith("ZONE")){ auto p=fields(line); if(!cur.devices.isEmpty()){ RackZone z;
            z.instrument=p.value(1); z.loKey=p.value(2).toInt(); z.hiKey=p.value(3).toInt();
            z.loVel=p.value(4).toInt(); z.hiVel=p.value(5).toInt(); cur.devices.last().zones.push_back(z); } }
        else if(u.startsWith("TAKE")){ if(!inT){cur=Track();inT=true;} auto p=fields(line); Take tk; tk.name=p.value(1);
            tk.color=pcol(p.value(2)); tk.warp=p.value(3).toInt();
            tk.wavFile=p.value(4).trimmed(); tk.startBeat=p.value(5).toDouble(); tk.lenBeat=p.value(6).toDouble();
            if(!p.value(7).isEmpty()) tk.pcmCh=p.value(7).toInt();
            cur.takes.push_back(tk); cur.hasTakes=true; }
        else if(u.startsWith("CLIP")){ if(!inT){cur=Track();inT=true;} auto p=fields(line); Clip c; c.startBeat=p.value(1).toDouble();
            c.lenBeat=p.value(2).toDouble(); c.name=p.value(3); c.warp=p.value(4).toInt(); c.color=pcol(p.value(5));
            c.fadeIn=p.value(6).toDouble(); c.fadeOut=p.value(7).toDouble(); if(p.size()>8)c.active=p.value(8).toInt();
            if(p.size()>9) c.wavPath=p.value(9);
            if(p.size()>10) c.warpBpm=p.value(10).toDouble();
            if(p.size()>11) c.srcBeat=p.value(11).toDouble();
            if(p.size()>12) c.srcLen=p.value(12).toDouble();
            if(p.size()>13) c.gainDb=p.value(13).toDouble();
            if(p.size()>14) c.transpose=p.value(14).toInt();
            if(p.size()>15) c.detune=p.value(15).toInt();
            if(p.size()>16) c.loopOn=p.value(16).toInt()!=0;
            if(p.size()>17) c.warpMode=p.value(17);
            if(p.size()>18) c.pan=p.value(18).toDouble();
            if(p.size()>20){ c.loopA=p.value(19).toDouble(); c.loopB=p.value(20).toDouble(); }
            if(p.size()>22){ c.loopUnitBeats=p.value(21).toDouble(); c.fitStretch=p.value(22).toInt()!=0; }
            if(c.lenBeat<=0) c.lenBeat=4; cur.clips.push_back(c); }
        else if(u.startsWith("PEAKS")){ auto p=fields(line);   // cache de onda del ultimo CLIP
            if(!cur.clips.isEmpty()) peaksDecode(cur.clips.last().peaks, p.value(1).toInt(), p.value(2)); }
        else if(u.startsWith("ONSETS")){ auto p=fields(line);  // transitorios del editor del ultimo CLIP
            if(!cur.clips.isEmpty()){ QVector<double> os; for(int i=2;i<p.size();++i) os.push_back(p.value(i).toDouble()); cur.clips.last().onsets=os; } }
        else if(u.startsWith("WMARKS")){ auto p=fields(line);  // marcadores de warp del ultimo CLIP
            if(!cur.clips.isEmpty()){ QVector<double> ms; for(int i=2;i<p.size();++i) ms.push_back(p.value(i).toDouble()); cur.clips.last().warpMarks=ms; } }
        else if(u.startsWith("NBEND")){ auto p=fields(line);   // MPE: bend por nota del último CLIP
            if(!cur.clips.isEmpty()){ QVector<ClipNote>& ns=cur.clips.last().notes;
                for(int i=2;i<p.size();++i){ int ni=i-2; if(ni<ns.size()) ns[ni].bend=p.value(i).toFloat(); } } }
        else if(u.startsWith("NOTES")){ auto p=fields(line);   // notas MIDI del ultimo CLIP (instrumento)
            if(!cur.clips.isEmpty()){ QVector<ClipNote> ns; for(int i=2;i+3<p.size();i+=4){ ClipNote m; m.pitch=p.value(i).toInt(); m.start=p.value(i+1).toDouble(); m.len=p.value(i+2).toDouble(); m.vel=p.value(i+3).toInt(); ns.push_back(m); } cur.clips.last().notes=ns; } }
        else if(u.startsWith("SND")){ auto p=fields(line); if(inT){ cur.sound=p.value(1);   // instrumento de la pista + parámetros
            if(p.size()>7){ cur.iTono=p.value(2).toDouble(); cur.iAtaque=p.value(3).toDouble(); cur.iLiberacion=p.value(4).toDouble();
                cur.iPegada=p.value(5).toDouble(); cur.iDrive=p.value(6).toDouble(); cur.iNivel=p.value(7).toDouble(); } } }
        else if(u.startsWith("TPEAKS")){ auto p=fields(line);  // cache de onda de la ultima TOMA
            if(!cur.takes.isEmpty()) peaksDecode(cur.takes.last().peaks, p.value(1).toInt(), p.value(2)); }
        else if(u.startsWith("COMP")){ auto p=fields(line);
            cur.comp.push_back(CompRegion{p.value(1).toDouble(),p.value(2).toDouble(),p.value(3).toInt()}); }
        else if(u.startsWith("AUTO")){ auto p=fields(line);
            cur.autoPts.push_back(QPointF(p.value(1).toDouble(),p.value(2).toDouble()));
            cur.autoCurve.push_back(p.value(3).toInt()); }
        else if(u.startsWith("MACRO")){ if(!inT){cur=Track();inT=true;} auto p=fields(line);
            Macro mc; mc.name=p.value(1); mc.value=p.value(2).toDouble(); mc.devIdx=p.value(3).toInt(); mc.paramIdx=p.value(4).toInt();
            cur.macros.push_back(mc); }
        else if(u.startsWith("ENDTRACK")) flush();
        else if(u.startsWith("LOCATOR")){ auto p=fields(line); Locator L; L.beat=p.value(1).toDouble(); L.name=p.value(2).trimmed(); tmp.locators.append(L); }
        else if(u.startsWith("TEMPOPT")){ auto p=fields(line); tmp.tempoMap.append(QPointF(p.value(1).toDouble(), p.value(2).toDouble())); }
    }
    flush();
    if(tmp.tracks.isEmpty()) return false;        // formato no reconocido: NO toca el proyecto actual
    P = tmp; return true;
}
} // namespace ProjIO
