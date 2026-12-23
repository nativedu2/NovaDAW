// NovaDAW3 — exportar notas a Standard MIDI File (tipo 0)
#pragma once
#include <QFile>
#include <QVector>
#include <QByteArray>

namespace MidiOut {
struct Note { int pitch; double startBeat, lenBeat; int vel; };

inline void vlq(QByteArray&b, unsigned v){           // variable-length quantity
    unsigned char buf[4]; int n=0; buf[n++]=v&0x7F;
    while(v>>=7) buf[n++]=0x80|(v&0x7F);
    for(int i=n-1;i>=0;--i) b.append((char)buf[i]);
}
inline void be16(QByteArray&b,unsigned v){ b.append((char)(v>>8)); b.append((char)(v&0xFF)); }
inline void be32(QByteArray&b,unsigned v){ b.append((char)(v>>24)); b.append((char)(v>>16)); b.append((char)(v>>8)); b.append((char)(v&0xFF)); }

inline bool write(const QString&path, const QVector<Note>&notes, double bpm){
    const int TPQ=480;   // ticks por negra
    // eventos (tick, on?, pitch, vel)
    struct Ev{ long t; int on; int pitch; int vel; };
    QVector<Ev> evs;
    for(const Note&n:notes){
        long on=(long)(n.startBeat*TPQ), off=(long)((n.startBeat+n.lenBeat)*TPQ);
        evs.push_back({on,1,n.pitch,n.vel>0?n.vel:100});
        evs.push_back({off,0,n.pitch,0});
    }
    std::sort(evs.begin(),evs.end(),[](const Ev&a,const Ev&b){ return a.t<b.t || (a.t==b.t && a.on<b.on); });
    QByteArray trk;
    // tempo meta (FF 51 03 ususeg)
    unsigned uspq=(unsigned)(60000000.0/bpm);
    vlq(trk,0); trk.append((char)0xFF); trk.append((char)0x51); trk.append((char)0x03);
    trk.append((char)(uspq>>16)); trk.append((char)(uspq>>8)); trk.append((char)(uspq&0xFF));
    long last=0;
    for(const Ev&e:evs){
        vlq(trk,(unsigned)(e.t-last)); last=e.t;
        trk.append((char)(e.on?0x90:0x80)); trk.append((char)(e.pitch&0x7F)); trk.append((char)(e.vel&0x7F));
    }
    vlq(trk,0); trk.append((char)0xFF); trk.append((char)0x2F); trk.append((char)0x00); // fin de pista
    QByteArray out;
    out.append("MThd"); be32(out,6); be16(out,0); be16(out,1); be16(out,TPQ);
    out.append("MTrk"); be32(out,trk.size()); out.append(trk);
    QFile f(path); if(!f.open(QIODevice::WriteOnly)) return false;
    f.write(out); f.close(); return true;
}
} // namespace MidiOut
