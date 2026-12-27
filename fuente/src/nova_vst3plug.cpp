/* NovaDAW3 - andamiaje COM de VST3 para plugins originales (single-component).
   Implementa IComponent + IAudioProcessor + IEditController + IConnectionPoint
   alrededor de un NovaPlugDef, y exporta GetPluginFactory. Escrito una vez. */
#include "nova_vst3plug.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include "pluginterfaces/vst/vstspeaker.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include <string.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <atomic>

using namespace Steinberg;
using namespace Steinberg::Vst;

/* -- utf8 -> utf16 (String128) -- */
static void toU16(const char* s, char16* out, int cap){
    int i=0; if(!s){ if(cap>0)out[0]=0; return; }
    for(; s[i] && i<cap-1; i++) out[i]=(unsigned char)s[i];
    out[i]=0;
}

/* -- conversion normalizado <-> plano -- */
static double paramPlain(const NovaParamDef& d, double norm){
    if(norm<0)norm=0; if(norm>1)norm=1;
    if(d.logScale && d.min>0 && d.max>0){
        double lo=log(d.min), hi=log(d.max);
        return exp(lo+(hi-lo)*norm);
    }
    return d.min + (d.max-d.min)*norm;
}
static double paramNorm(const NovaParamDef& d, double plain){
    if(d.logScale && d.min>0 && d.max>0){
        double lo=log(d.min), hi=log(d.max);
        if(plain<d.min)plain=d.min; if(plain>d.max)plain=d.max;
        return (log(plain)-lo)/(hi-lo);
    }
    if(d.max==d.min) return 0;
    double n=(plain-d.min)/(d.max-d.min);
    if(n<0)n=0; if(n>1)n=1; return n;
}

class NovaPlugClass : public IComponent,
                      public IAudioProcessor,
                      public IEditController,
                      public IConnectionPoint {
public:
    const NovaPlugDef* D;
    std::atomic<int32> refc;
    void* dsp;
    double sr; int maxBlock;
    bool active, processing;
    std::vector<double> pnorm;          /* valor normalizado por parametro */
    std::vector<double> pplainBuf;      /* buffer de valores planos */
    IComponentHandler* handler;

    explicit NovaPlugClass(const NovaPlugDef* d)
        : D(d), refc(1), dsp(nullptr), sr(48000), maxBlock(2048),
          active(false), processing(false), handler(nullptr){
        pnorm.resize(D->nparams);
        pplainBuf.resize(D->nparams);
        for(int i=0;i<D->nparams;i++) pnorm[i]=paramNorm(D->params[i], D->params[i].def);
    }
    ~NovaPlugClass(){ if(dsp && D->destroy) D->destroy(dsp); }

    /* ---------- FUnknown ---------- */
    tresult PLUGIN_API queryInterface(const TUID iid, void** obj) SMTG_OVERRIDE {
        if(!obj) return kInvalidArgument;
        if(FUnknownPrivate::iidEqual(iid, FUnknown::iid) ||
           FUnknownPrivate::iidEqual(iid, IPluginBase::iid) ||
           FUnknownPrivate::iidEqual(iid, IComponent::iid)){
            addRef(); *obj=static_cast<IComponent*>(this); return kResultTrue; }
        if(FUnknownPrivate::iidEqual(iid, IAudioProcessor::iid)){
            addRef(); *obj=static_cast<IAudioProcessor*>(this); return kResultTrue; }
        if(FUnknownPrivate::iidEqual(iid, IEditController::iid)){
            addRef(); *obj=static_cast<IEditController*>(this); return kResultTrue; }
        if(FUnknownPrivate::iidEqual(iid, IConnectionPoint::iid)){
            addRef(); *obj=static_cast<IConnectionPoint*>(this); return kResultTrue; }
        *obj=nullptr; return kNoInterface;
    }
    uint32 PLUGIN_API addRef() SMTG_OVERRIDE { return (uint32)(++refc); }
    uint32 PLUGIN_API release() SMTG_OVERRIDE {
        int32 r=--refc; if(r==0){ delete this; return 0; } return (uint32)r; }

    /* ---------- IPluginBase ---------- */
    tresult PLUGIN_API initialize(FUnknown* /*context*/) SMTG_OVERRIDE {
        if(!dsp && D->create){ dsp=D->create(); if(D->prepare) D->prepare(dsp, sr, maxBlock); }
        return kResultOk;
    }
    tresult PLUGIN_API terminate() SMTG_OVERRIDE { return kResultOk; }

    /* ---------- IComponent ---------- */
    tresult PLUGIN_API getControllerClassId(TUID /*classId*/) SMTG_OVERRIDE { return kResultFalse; }
    tresult PLUGIN_API setIoMode(IoMode /*mode*/) SMTG_OVERRIDE { return kResultOk; }
    int32 PLUGIN_API getBusCount(MediaType type, BusDirection /*dir*/) SMTG_OVERRIDE {
        return (type==kAudio)?1:0;
    }
    tresult PLUGIN_API getBusInfo(MediaType type, BusDirection dir, int32 index, BusInfo& bus) SMTG_OVERRIDE {
        if(type!=kAudio || index!=0) return kInvalidArgument;
        bus.mediaType=kAudio; bus.direction=dir; bus.channelCount=2;
        toU16(dir==kInput?"Stereo In":"Stereo Out", bus.name, 128);
        bus.busType=kMain; bus.flags=BusInfo::kDefaultActive;
        return kResultTrue;
    }
    tresult PLUGIN_API getRoutingInfo(RoutingInfo&, RoutingInfo&) SMTG_OVERRIDE { return kNotImplemented; }
    tresult PLUGIN_API activateBus(MediaType, BusDirection, int32, TBool) SMTG_OVERRIDE { return kResultOk; }
    tresult PLUGIN_API setActive(TBool state) SMTG_OVERRIDE {
        active=(state!=0);
        if(active && dsp && D->reset) D->reset(dsp);
        return kResultOk;
    }
    /* estado = version + nparams + valores normalizados (double LE) */
    tresult PLUGIN_API setState(IBStream* s) SMTG_OVERRIDE {
        if(!s) return kResultFalse;
        int32 ver=0, np=0; int32 nr=0;
        if(s->read(&ver,4,&nr)!=kResultOk||nr!=4) return kResultFalse;
        if(s->read(&np,4,&nr)!=kResultOk||nr!=4) return kResultFalse;
        for(int32 i=0;i<np;i++){
            double v=0; if(s->read(&v,8,&nr)!=kResultOk||nr!=8) break;
            if(i<D->nparams){ if(v<0)v=0; if(v>1)v=1; pnorm[i]=v; }
        }
        return kResultOk;
    }
    tresult PLUGIN_API getState(IBStream* s) SMTG_OVERRIDE {
        if(!s) return kResultFalse;
        int32 ver=1, np=D->nparams, nw=0;
        s->write(&ver,4,&nw); s->write(&np,4,&nw);
        for(int i=0;i<D->nparams;i++){ double v=pnorm[i]; s->write(&v,8,&nw); }
        return kResultOk;
    }

    /* ---------- IAudioProcessor ---------- */
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement* in, int32 ni,
                                          SpeakerArrangement* out, int32 no) SMTG_OVERRIDE {
        if(ni==1 && no==1 && in && out && in[0]==SpeakerArr::kStereo && out[0]==SpeakerArr::kStereo)
            return kResultTrue;
        return kResultFalse;
    }
    tresult PLUGIN_API getBusArrangement(BusDirection, int32 index, SpeakerArrangement& arr) SMTG_OVERRIDE {
        if(index!=0) return kInvalidArgument; arr=SpeakerArr::kStereo; return kResultTrue;
    }
    tresult PLUGIN_API canProcessSampleSize(int32 symb) SMTG_OVERRIDE {
        return (symb==kSample32)?kResultTrue:kResultFalse;
    }
    uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE { return 0; }
    tresult PLUGIN_API setupProcessing(ProcessSetup& s) SMTG_OVERRIDE {
        sr=s.sampleRate>0?s.sampleRate:48000;
        maxBlock=s.maxSamplesPerBlock>0?s.maxSamplesPerBlock:2048;
        if(dsp && D->prepare) D->prepare(dsp, sr, maxBlock);
        return kResultOk;
    }
    tresult PLUGIN_API setProcessing(TBool state) SMTG_OVERRIDE {
        processing=(state!=0);
        if(processing && dsp && D->reset) D->reset(dsp);
        return kResultOk;
    }
    uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE { return 0; }

    tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE {
        /* parametros entrantes (automatizacion): aplica el ultimo punto de cada cola */
        if(data.inputParameterChanges){
            int32 nq=data.inputParameterChanges->getParameterCount();
            for(int32 q=0;q<nq;q++){
                IParamValueQueue* vq=data.inputParameterChanges->getParameterData(q);
                if(!vq) continue;
                int32 pid=vq->getParameterId();
                int32 pts=vq->getPointCount();
                if(pts>0 && pid>=0 && pid<D->nparams){
                    int32 off; ParamValue val;
                    if(vq->getPoint(pts-1,off,val)==kResultTrue){
                        if(val<0)val=0; if(val>1)val=1; pnorm[pid]=val;
                    }
                }
            }
        }
        int32 n=data.numSamples;
        if(n<=0) return kResultOk;
        /* valores planos */
        for(int i=0;i<D->nparams;i++) pplainBuf[i]=paramPlain(D->params[i], pnorm[i]);

        float *iL=nullptr,*iR=nullptr,*oL=nullptr,*oR=nullptr;
        if(data.numOutputs>0 && data.outputs && data.outputs[0].numChannels>=1 && data.outputs[0].channelBuffers32){
            oL=data.outputs[0].channelBuffers32[0];
            oR=(data.outputs[0].numChannels>=2)?data.outputs[0].channelBuffers32[1]:oL;
        }
        if(data.numInputs>0 && data.inputs && data.inputs[0].numChannels>=1 && data.inputs[0].channelBuffers32){
            iL=data.inputs[0].channelBuffers32[0];
            iR=(data.inputs[0].numChannels>=2)?data.inputs[0].channelBuffers32[1]:iL;
        }
        if(!oL) return kResultOk;
        if(!iL){ iL=oL; iR=oR; }
        if(dsp && D->process) D->process(dsp, iL, iR, oL, oR, n, pplainBuf.data());
        else { if(oL!=iL) memcpy(oL,iL,n*sizeof(float)); if(oR!=iR) memcpy(oR,iR,n*sizeof(float)); }
        /* el plugin publica valores de solo lectura (analizadores) en pnorm */
        if(dsp && D->poll) D->poll(dsp, pnorm.data(), D->nparams);
        if(data.outputs) data.outputs[0].silenceFlags=0;
        return kResultOk;
    }

    /* ---------- IEditController ---------- */
    /* IComponent e IEditController declaran setState/getState con la MISMA firma:
       las definiciones de arriba (IComponent) sirven para ambas interfaces. */
    tresult PLUGIN_API setComponentState(IBStream* s) SMTG_OVERRIDE { return setState(s); }
    int32 PLUGIN_API getParameterCount() SMTG_OVERRIDE { return D->nparams; }
    tresult PLUGIN_API getParameterInfo(int32 i, ParameterInfo& info) SMTG_OVERRIDE {
        if(i<0||i>=D->nparams) return kInvalidArgument;
        const NovaParamDef& d=D->params[i];
        info.id=(ParamID)i;
        toU16(d.name, info.title, 128);
        toU16(d.name, info.shortTitle, 128);
        toU16(d.unit?d.unit:"", info.units, 128);
        info.stepCount = d.labels ? (int32)(d.max - d.min) : 0;   /* selector = pasos discretos */
        info.defaultNormalizedValue=paramNorm(d, d.def);
        info.unitId=0; /* kRootUnitId */
        info.flags=ParameterInfo::kCanAutomate;
        if(d.labels) info.flags |= ParameterInfo::kIsList;
        return kResultTrue;
    }
    tresult PLUGIN_API getParamStringByValue(ParamID id, ParamValue norm, String128 str) SMTG_OVERRIDE {
        if(id>=(ParamID)D->nparams) return kInvalidArgument;
        const NovaParamDef& d=D->params[id];
        double plain=paramPlain(d, norm);
        char buf[64];
        if(d.labels){                                   /* selector con nombres (preset/estilo) */
            int n=(int)(d.max-d.min+1); int idx=(int)(plain-d.min+0.5);
            if(idx<0)idx=0; if(idx>=n)idx=n-1;
            toU16(d.labels[idx], str, 128); return kResultTrue;
        }
        if(fabs(plain)>=100) snprintf(buf,sizeof buf,"%.0f",plain);
        else if(fabs(plain)>=10) snprintf(buf,sizeof buf,"%.1f",plain);
        else snprintf(buf,sizeof buf,"%.2f",plain);
        toU16(buf,str,128); return kResultTrue;
    }
    tresult PLUGIN_API getParamValueByString(ParamID id, TChar* str, ParamValue& norm) SMTG_OVERRIDE {
        if(id>=(ParamID)D->nparams||!str) return kInvalidArgument;
        char buf[64]; int i=0; for(;str[i]&&i<63;i++) buf[i]=(char)str[i]; buf[i]=0;
        norm=paramNorm(D->params[id], atof(buf)); return kResultTrue;
    }
    ParamValue PLUGIN_API normalizedParamToPlain(ParamID id, ParamValue norm) SMTG_OVERRIDE {
        if(id>=(ParamID)D->nparams) return norm; return paramPlain(D->params[id], norm);
    }
    ParamValue PLUGIN_API plainParamToNormalized(ParamID id, ParamValue plain) SMTG_OVERRIDE {
        if(id>=(ParamID)D->nparams) return plain; return paramNorm(D->params[id], plain);
    }
    ParamValue PLUGIN_API getParamNormalized(ParamID id) SMTG_OVERRIDE {
        if(id>=(ParamID)D->nparams) return 0; return pnorm[id];
    }
    tresult PLUGIN_API setParamNormalized(ParamID id, ParamValue v) SMTG_OVERRIDE {
        if(id>=(ParamID)D->nparams) return kInvalidArgument;
        if(v<0)v=0; if(v>1)v=1; pnorm[id]=v; return kResultTrue;
    }
    tresult PLUGIN_API setComponentHandler(IComponentHandler* h) SMTG_OVERRIDE { handler=h; return kResultOk; }
    IPlugView* PLUGIN_API createView(FIDString /*name*/) SMTG_OVERRIDE { return nullptr; }

    /* ---------- IConnectionPoint ---------- */
    tresult PLUGIN_API connect(IConnectionPoint*) SMTG_OVERRIDE { return kResultOk; }
    tresult PLUGIN_API disconnect(IConnectionPoint*) SMTG_OVERRIDE { return kResultOk; }
    tresult PLUGIN_API notify(IMessage*) SMTG_OVERRIDE { return kResultOk; }
};

/* ======================= FABRICA ======================= */
static const NovaPlugDef* gDef(){ return nova_plug_def(); }

class NovaFactory : public IPluginFactory3 {
    std::atomic<int32> refc;
public:
    NovaFactory():refc(1){}
    tresult PLUGIN_API queryInterface(const TUID iid, void** obj) SMTG_OVERRIDE {
        if(FUnknownPrivate::iidEqual(iid,FUnknown::iid)||
           FUnknownPrivate::iidEqual(iid,IPluginFactory::iid)||
           FUnknownPrivate::iidEqual(iid,IPluginFactory2::iid)||
           FUnknownPrivate::iidEqual(iid,IPluginFactory3::iid)){
            addRef(); *obj=this; return kResultTrue; }
        *obj=nullptr; return kNoInterface;
    }
    uint32 PLUGIN_API addRef() SMTG_OVERRIDE { return (uint32)(++refc); }
    uint32 PLUGIN_API release() SMTG_OVERRIDE { int32 r=--refc; if(r==0){ delete this; return 0;} return (uint32)r; }

    tresult PLUGIN_API getFactoryInfo(PFactoryInfo* info) SMTG_OVERRIDE {
        if(!info) return kInvalidArgument;
        memset(info,0,sizeof(*info));
        strncpy(info->vendor, gDef()->vendor, sizeof(info->vendor)-1);
        strncpy(info->url, "https://novadaw.local", sizeof(info->url)-1);
        strncpy(info->email, "info@novadaw.local", sizeof(info->email)-1);
        info->flags=PFactoryInfo::kUnicode;
        return kResultOk;
    }
    int32 PLUGIN_API countClasses() SMTG_OVERRIDE { return 1; }
    tresult PLUGIN_API getClassInfo(int32 i, PClassInfo* info) SMTG_OVERRIDE {
        if(i!=0||!info) return kInvalidArgument;
        memset(info,0,sizeof(*info));
        memcpy(info->cid, gDef()->cid, 16);
        info->cardinality=PClassInfo::kManyInstances;
        strncpy(info->category, kVstAudioEffectClass, sizeof(info->category)-1);
        strncpy(info->name, gDef()->name, sizeof(info->name)-1);
        return kResultOk;
    }
    tresult PLUGIN_API createInstance(FIDString cid, FIDString iid, void** obj) SMTG_OVERRIDE {
        if(!obj) return kInvalidArgument;
        if(memcmp(cid, gDef()->cid, 16)!=0){ *obj=nullptr; return kNoInterface; }
        NovaPlugClass* p=new NovaPlugClass(gDef());
        tresult r=p->queryInterface(iid, obj);
        p->release();
        return r;
    }
    tresult PLUGIN_API getClassInfo2(int32 i, PClassInfo2* info) SMTG_OVERRIDE {
        if(i!=0||!info) return kInvalidArgument;
        memset(info,0,sizeof(*info));
        memcpy(info->cid, gDef()->cid, 16);
        info->cardinality=PClassInfo::kManyInstances;
        strncpy(info->category, kVstAudioEffectClass, sizeof(info->category)-1);
        strncpy(info->name, gDef()->name, sizeof(info->name)-1);
        info->classFlags=0;
        strncpy(info->subCategories, gDef()->category, sizeof(info->subCategories)-1);
        strncpy(info->vendor, gDef()->vendor, sizeof(info->vendor)-1);
        strncpy(info->version, "1.0.0", sizeof(info->version)-1);
        strncpy(info->sdkVersion, "VST 3.7", sizeof(info->sdkVersion)-1);
        return kResultOk;
    }
    tresult PLUGIN_API getClassInfoUnicode(int32 i, PClassInfoW* info) SMTG_OVERRIDE {
        if(i!=0||!info) return kInvalidArgument;
        memset(info,0,sizeof(*info));
        memcpy(info->cid, gDef()->cid, 16);
        info->cardinality=PClassInfo::kManyInstances;
        strncpy(info->category, kVstAudioEffectClass, sizeof(info->category)-1);
        toU16(gDef()->name, info->name, 64);
        info->classFlags=0;
        strncpy(info->subCategories, gDef()->category, sizeof(info->subCategories)-1);
        toU16(gDef()->vendor, info->vendor, 64);
        toU16("1.0.0", info->version, 64);
        toU16("VST 3.7", info->sdkVersion, 64);
        return kResultOk;
    }
    tresult PLUGIN_API setHostContext(FUnknown* /*context*/) SMTG_OVERRIDE { return kResultOk; }
};

/* ======================= EXPORTS ======================= */
#if defined(_WIN32)
  #define NOVA_EXPORT extern "C" __declspec(dllexport)
#else
  #define NOVA_EXPORT extern "C" __attribute__((visibility("default")))
#endif

NOVA_EXPORT IPluginFactory* PLUGIN_API GetPluginFactory(){ return new NovaFactory(); }

#if defined(_WIN32)
NOVA_EXPORT bool InitDll(){ return true; }
NOVA_EXPORT bool ExitDll(){ return true; }
#else
NOVA_EXPORT bool ModuleEntry(void*){ return true; }
NOVA_EXPORT bool ModuleExit(){ return true; }
#endif
