/* NovaDAW3 - host VST3 minimo (SDK pluginterfaces de Steinberg). */
#include "nova_vst3.h"
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsthostapplication.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "pluginterfaces/vst/vstspeaker.h"
#include "pluginterfaces/gui/iplugview.h"
#include <string.h>
#include <string>
#include <vector>

using namespace Steinberg;
using namespace Steinberg::Vst;

#ifdef _WIN32
  #include <windows.h>
  typedef HMODULE dso_t;
  static dso_t dso_open(const char* p){ return LoadLibraryA(p); }
  static void* dso_sym(dso_t d, const char* s){ return (void*)GetProcAddress(d, s); }
  static void  dso_close(dso_t d){ if(d) FreeLibrary(d); }
  #define ARCH_SUBDIR "x86_64-win"
  #define BIN_EXT ".vst3"
#else
  #include <dlfcn.h>
  #include <dirent.h>
  typedef void* dso_t;
  static dso_t dso_open(const char* p){ return dlopen(p, RTLD_NOW|RTLD_LOCAL); }
  static void* dso_sym(dso_t d, const char* s){ return dlsym(d, s); }
  static void  dso_close(dso_t d){ if(d) dlclose(d); }
  #define ARCH_SUBDIR "x86_64-linux"
  #define BIN_EXT ".so"
#endif

typedef IPluginFactory* (PLUGIN_API *GetFactoryProc)();

/* Resuelve el binario real dentro de un bundle .vst3 (carpeta) o usa la ruta tal cual. */
static std::string resolveBinary(const char* path){
    std::string p(path?path:"");
    if(p.empty()) return p;
    /* si ya es un fichero cargable, usalo */
    dso_t t=dso_open(p.c_str()); if(t){ dso_close(t); return p; }
    /* bundle: <path>/Contents/<arch>/<algo><ext> */
    std::string dir = p + "/Contents/" + ARCH_SUBDIR;
#ifdef _WIN32
    WIN32_FIND_DATAA fd; std::string pat=dir+"/*"+BIN_EXT;
    HANDLE hf=FindFirstFileA(pat.c_str(), &fd);
    if(hf!=INVALID_HANDLE_VALUE){ std::string r=dir+"/"+fd.cFileName; FindClose(hf); return r; }
#else
    DIR* d=opendir(dir.c_str());
    if(d){ struct dirent* e; std::string ext=BIN_EXT;
        while((e=readdir(d))){ std::string n=e->d_name; if(n.size()>ext.size() && n.substr(n.size()-ext.size())==ext){ closedir(d); return dir+"/"+n; } }
        closedir(d); }
#endif
    return p;
}

/* IHostApplication minimo (algunos plugins lo piden en initialize). */
class NovaHost : public IHostApplication {
public:
    tresult PLUGIN_API getName(String128 name) SMTG_OVERRIDE {
        static const char16 nm[]={'N','o','v','a','D','A','W','3',0};
        int i=0; for(; nm[i] && i<127; i++) name[i]=nm[i]; name[i]=0; return kResultTrue;
    }
    tresult PLUGIN_API createInstance(TUID, TUID, void** obj) SMTG_OVERRIDE { if(obj)*obj=nullptr; return kResultFalse; }
    tresult PLUGIN_API queryInterface(const TUID _iid, void** obj) SMTG_OVERRIDE {
        if(FUnknownPrivate::iidEqual(_iid, FUnknown::iid) || FUnknownPrivate::iidEqual(_iid, IHostApplication::iid)){
            *obj=this; return kResultTrue; }
        if(obj)*obj=nullptr; return kResultFalse;
    }
    uint32 PLUGIN_API addRef() SMTG_OVERRIDE { return 1000; }
    uint32 PLUGIN_API release() SMTG_OVERRIDE { return 1000; }
};

/* IComponentHandler mínimo: muchos plugins (Native Instruments, Waves...) lo EXIGEN en el
   controlador y petan si no se les da uno al notificar cambios de parámetro. */
class NovaCompHandler : public IComponentHandler {
public:
    tresult PLUGIN_API beginEdit(ParamID) SMTG_OVERRIDE { return kResultOk; }
    tresult PLUGIN_API performEdit(ParamID, ParamValue) SMTG_OVERRIDE { return kResultOk; }
    tresult PLUGIN_API endEdit(ParamID) SMTG_OVERRIDE { return kResultOk; }
    tresult PLUGIN_API restartComponent(int32) SMTG_OVERRIDE { return kResultOk; }
    tresult PLUGIN_API queryInterface(const TUID _iid, void** obj) SMTG_OVERRIDE {
        if(FUnknownPrivate::iidEqual(_iid, FUnknown::iid) || FUnknownPrivate::iidEqual(_iid, IComponentHandler::iid)){ *obj=this; return kResultTrue; }
        if(obj)*obj=nullptr; return kResultFalse; }
    uint32 PLUGIN_API addRef() SMTG_OVERRIDE { return 1000; }
    uint32 PLUGIN_API release() SMTG_OVERRIDE { return 1000; }
};

/* IPlugFrame: el host que CONTIENE la vista del plugin. El plugin lo usa para pedir
   redimensionar su ventana. Sin un frame válido, algunos plugins no abren su GUI o petan. */
class NovaPlugFrame : public IPlugFrame {
public:
    void* onResize=nullptr;   // callback opcional (no usado por ahora)
    tresult PLUGIN_API resizeView(IPlugView* v, ViewRect* r) SMTG_OVERRIDE {
        if(v && r) v->onSize(r);   // aceptamos el tamaño que pide el plugin
        return kResultTrue; }
    tresult PLUGIN_API queryInterface(const TUID _iid, void** obj) SMTG_OVERRIDE {
        if(FUnknownPrivate::iidEqual(_iid, FUnknown::iid) || FUnknownPrivate::iidEqual(_iid, IPlugFrame::iid)){ *obj=this; return kResultTrue; }
        if(obj)*obj=nullptr; return kResultFalse; }
    uint32 PLUGIN_API addRef() SMTG_OVERRIDE { return 1000; }
    uint32 PLUGIN_API release() SMTG_OVERRIDE { return 1000; }
};

struct NovaVst3 {
    dso_t dso=nullptr;
    IComponent* comp=nullptr;
    IAudioProcessor* proc=nullptr;
    IEditController* ctrl=nullptr;
    bool ctrlSeparate=false;                 // true = controlador en objeto aparte (Native Instruments, etc.)
    IConnectionPoint* cpComp=nullptr;        // conexión componente <-> controlador
    IConnectionPoint* cpCtrl=nullptr;
    NovaCompHandler chandler;                // handler de parámetros (lo exigen muchos plugins)
    NovaPlugFrame   frame;                   // ventana contenedora de la GUI del plugin
    IPlugView*      view=nullptr;            // vista/GUI nativa del plugin cuando está abierta
    NovaHost host;
    std::string name;
    int maxBlock=2048; double sr=48000;
    bool active=false, processing=false;
    int audioIn=1, audioOut=1;   // nº de buses de audio (0 entradas = instrumento: no se le enruta audio)
    long long timeSamples=0;     // posición para el ProcessContext (avanza por bloque)
};

static IPluginFactory* getFactory(dso_t d){
    GetFactoryProc gf=(GetFactoryProc)dso_sym(d,"GetPluginFactory");
    return gf? gf() : nullptr;
}

/* Abre el primer componente de audio (categoria kVstAudioEffectClass). */
/* ---- Validación defensiva al cargar/procesar un plugin (evita cuelgues por
   punteros/estados inválidos). No captura violaciones de acceso: mingw/GCC no
   tiene __try/__except; el aislamiento total de un plugin que peta se diagnostica
   aparte. Devuelve 1 OK, 0 fallo normal. ---- */
/* Validación defensiva de cada llamada al plugin. Devuelve 1 OK, 0 fallo. */
static int seh_create(IPluginFactory* fac, const PClassInfo* ci, IComponent** comp){
    if(!fac||!ci||!comp) return 0; *comp=nullptr;
    return (fac->createInstance(ci->cid, IComponent::iid,(void**)comp)==kResultOk && *comp)?1:0; }
static int seh_init(IComponent* c, IHostApplication* host){ return (c && c->initialize(host)==kResultOk)?1:0; }
static int seh_setup(IAudioProcessor* p, ProcessSetup* s){ if(!p||!s) return 0; p->setupProcessing(*s); return 1; }
static int seh_activate(IComponent* c, IAudioProcessor* p){ if(!c||!p) return 0; c->setActive(true); p->setProcessing(true); return 1; }
static int seh_proc(IAudioProcessor* p, ProcessData* pd){ if(!p||!pd) return 0; p->process(*pd); return 1; }
static int seh_ctrl_create(IPluginFactory* fac, const TUID cid, IEditController** c){
    if(!fac||!c) return 0; *c=nullptr;
    return (fac->createInstance(cid, IEditController::iid,(void**)c)==kResultOk && *c)?1:0; }
static int seh_ctrl_init(IEditController* c, IHostApplication* host){ return (c && c->initialize(host)==kResultOk)?1:0; }

extern "C" NovaVst3* nova_vst3_open(const char* path, double sampleRate, int maxBlock){
#ifdef _WIN32
    /* Muchos plugins (Native Instruments, iZotope...) usan COM internamente y PETAN al
       cargarse si el hilo no tiene COM inicializado. Lo inicializamos una vez por hilo. */
    { static thread_local bool comInit=false;
      if(!comInit){ CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); comInit=true; } }
#endif
    std::string bin=resolveBinary(path);
    dso_t d=dso_open(bin.c_str());
    if(!d) return nullptr;
    IPluginFactory* fac=getFactory(d);
    if(!fac){ dso_close(d); return nullptr; }

    IComponent* comp=nullptr; PClassInfo ci; std::string nm; TUID ctrlCid; bool haveCtrlCid=false;
    int32 nc=fac->countClasses();
    for(int32 i=0;i<nc;i++){
        if(fac->getClassInfo(i,&ci)!=kResultOk) continue;
        if(strcmp(ci.category, kVstAudioEffectClass)!=0) continue;
        int cr=seh_create(fac,&ci,&comp);
        if(cr==1){ nm=ci.name; break; }                 // instanciado OK
        comp=nullptr;                                    // cr==0 fallo normal, cr==-1 petó: probar siguiente clase
    }
    if(!comp){ fac->release(); dso_close(d); return nullptr; }

    NovaVst3* h=new NovaVst3();
    h->dso=d; h->comp=comp; h->name=nm.empty()?"VST3":nm;
    h->sr=sampleRate>0?sampleRate:48000; h->maxBlock=maxBlock>0?maxBlock:2048;

    int ir=seh_init(comp,&h->host);
    if(ir!=1){ // 0 = rechazó init; -1 = petó. Si petó, NO llamamos más métodos del plugin (estado corrupto).
        if(ir==0){ comp->release(); dso_close(d); } delete h; return nullptr; }
    if(comp->queryInterface(IAudioProcessor::iid,(void**)&h->proc)!=kResultOk || !h->proc){
        comp->terminate(); comp->release(); dso_close(d); delete h; return nullptr; }

    /* nº de buses de AUDIO: un instrumento (Komplete Kontrol, Massive...) tiene 0 entradas
       de audio. Pasarle una entrada que no existe hace que PETE al procesar. */
    h->audioIn  = comp->getBusCount(kAudio, kInput);
    h->audioOut = comp->getBusCount(kAudio, kOutput);
    if(h->audioIn<0)  h->audioIn=0;
    if(h->audioOut<1) h->audioOut=1;
    /* activa los buses que existan */
    for(int b=0;b<h->audioIn;b++)  comp->activateBus(kAudio, kInput,  b, true);
    for(int b=0;b<h->audioOut;b++) comp->activateBus(kAudio, kOutput, b, true);
    /* configura las disposiciones de altavoces solo para los buses presentes */
    SpeakerArrangement in=SpeakerArr::kStereo, out=SpeakerArr::kStereo;
    h->proc->setBusArrangements(h->audioIn>0?&in:nullptr, h->audioIn>0?1:0, &out, 1);
    if(h->proc->canProcessSampleSize(kSample32)!=kResultOk){
        h->proc->release(); comp->terminate(); comp->release(); dso_close(d); delete h; return nullptr; }

    ProcessSetup setup; setup.processMode=kRealtime; setup.symbolicSampleSize=kSample32;
    setup.maxSamplesPerBlock=h->maxBlock; setup.sampleRate=h->sr;
    if(seh_setup(h->proc,&setup)!=1){ delete h; return nullptr; }  // petó en setupProcessing

    /* ---- CONTROLADOR DE EDICIÓN ----
       single-component: el mismo objeto implementa IEditController.
       SEPARADO (Native Instruments, Waves, muchos comerciales): hay que pedir su class-id al
       componente, instanciarlo con la factoría, inicializarlo y CONECTAR ambos por IConnectionPoint,
       o el plugin no funciona (o peta). */
    if(comp->queryInterface(IEditController::iid,(void**)&h->ctrl)!=kResultOk) h->ctrl=nullptr;
    if(!h->ctrl){
        TUID cid;
        if(comp->getControllerClassId(cid)==kResultOk){
            IEditController* c2=nullptr;
            if(seh_ctrl_create(fac,cid,&c2)==1 && c2){
                if(seh_ctrl_init(c2,&h->host)==1){
                    h->ctrl=c2; h->ctrlSeparate=true;
                    IConnectionPoint* a=nullptr; IConnectionPoint* b=nullptr;
                    if(comp->queryInterface(IConnectionPoint::iid,(void**)&a)==kResultOk && a &&
                       c2->queryInterface(IConnectionPoint::iid,(void**)&b)==kResultOk && b){
                        a->connect(b); b->connect(a); h->cpComp=a; h->cpCtrl=b;
                    } else { if(a)a->release(); if(b)b->release(); }
                } else { /* el controlador petó al iniciar: seguimos sin él (el audio funciona) */ if(c2) c2->release(); }
            }
        }
    }
    fac->release();   // la factoría ya no hace falta

    /* dar al controlador un IComponentHandler (obligatorio para muchos plugins) */
    if(h->ctrl) h->ctrl->setComponentHandler(&h->chandler);

    if(seh_activate(comp,h->proc)!=1){ delete h; return nullptr; }  // petó al activar
    h->active=true; h->processing=true;
    return h;
}

/* ---- Parámetros (para la pantalla propia del plugin en NovaDAW) ---- */
static void u16toU8(const Steinberg::char16* s, char* out, int cap){
    int i=0; if(!s||cap<=0){ if(cap>0)out[0]=0; return; }
    for(; s[i] && i<cap-1; i++) out[i]=(s[i]<128)?(char)s[i]:'?'; out[i]=0;
}
extern "C" int nova_vst3_param_count(NovaVst3* h){ return (h&&h->ctrl)? h->ctrl->getParameterCount():0; }
extern "C" int nova_vst3_param_info(NovaVst3* h, int idx, char* name, int ncap, char* unit, int ucap, double* defNorm){
    if(!h||!h->ctrl) return -1;
    Steinberg::Vst::ParameterInfo pi;
    if(h->ctrl->getParameterInfo(idx,pi)!=kResultTrue) return -1;
    if(name) u16toU8(pi.title,name,ncap);
    if(unit) u16toU8(pi.units,unit,ucap);
    if(defNorm) *defNorm=pi.defaultNormalizedValue;
    return (int)pi.id;
}
/* nº de pasos del parámetro: 0 = mando continuo; >0 = selector con (step+1) opciones (preset). */
extern "C" int nova_vst3_param_step(NovaVst3* h, int idx){
    if(!h||!h->ctrl) return 0;
    Steinberg::Vst::ParameterInfo pi;
    if(h->ctrl->getParameterInfo(idx,pi)!=kResultTrue) return 0;
    return (int)pi.stepCount;
}
extern "C" double nova_vst3_param_get(NovaVst3* h, int idx){ return (h&&h->ctrl)? h->ctrl->getParamNormalized(idx):0.0; }
extern "C" void nova_vst3_param_set(NovaVst3* h, int idx, double norm){ if(h&&h->ctrl) h->ctrl->setParamNormalized(idx, norm); }
extern "C" int nova_vst3_param_text(NovaVst3* h, int idx, double norm, char* out, int cap){
    if(!h||!h->ctrl||!out){ if(out&&cap>0)out[0]=0; return -1; }
    Steinberg::Vst::String128 s; if(h->ctrl->getParamStringByValue(idx,norm,s)!=kResultTrue){ out[0]=0; return -1; }
    u16toU8(s,out,cap); return 0;
}

extern "C" void nova_vst3_process(NovaVst3* h, const float* inL, const float* inR,
                                  float* outL, float* outR, int n){
    if(n<=0) return;
    if(!h || !h->proc){ if(outL&&inL)memcpy(outL,inL,n*sizeof(float)); if(outR&&inR)memcpy(outR,inR,n*sizeof(float)); return; }
    /* Instrumento (0 entradas de audio, p.ej. Komplete Kontrol): genera sonido desde MIDI,
       no procesa audio. En una pista de audio lo dejamos en bypass -> no peta y la guitarra
       se sigue oyendo. (Antes: pasarle una entrada inexistente tiraba el DAW al reproducir.) */
    if(h->audioIn<=0){ if(outL&&inL)memcpy(outL,inL,n*sizeof(float)); if(outR&&inR)memcpy(outR,inR,n*sizeof(float)); return; }
    if(n>h->maxBlock) n=h->maxBlock;
    static thread_local std::vector<float> L,R,OL,OR;
    if((int)L.size()<n){ L.resize(n); R.resize(n); OL.resize(n); OR.resize(n); }
    for(int i=0;i<n;i++){ L[i]=inL?inL[i]:0.f; R[i]=inR?inR[i]:0.f; }
    float* ic[2]={L.data(),R.data()};
    float* oc[2]={OL.data(),OR.data()};
    AudioBusBuffers ib; ib.numChannels=2; ib.silenceFlags=0; ib.channelBuffers32=ic;
    AudioBusBuffers ob; ob.numChannels=2; ob.silenceFlags=0; ob.channelBuffers32=oc;
    ProcessData pd;
    pd.processMode=kRealtime; pd.symbolicSampleSize=kSample32; pd.numSamples=n;
    pd.numInputs=1; pd.numOutputs=1; pd.inputs=&ib; pd.outputs=&ob;
    pd.inputParameterChanges=nullptr; pd.outputParameterChanges=nullptr;
    pd.inputEvents=nullptr; pd.outputEvents=nullptr;
    /* ProcessContext VÁLIDO: tempo, sample rate y posición. Muchos plugins (sobre todo
       instrumentos y efectos con sincronía) lo exigen; con null se portan mal o petan. */
    Steinberg::Vst::ProcessContext ctx; memset(&ctx,0,sizeof(ctx));
    double bpm=120.0;
    ctx.state = Steinberg::Vst::ProcessContext::kPlaying
              | Steinberg::Vst::ProcessContext::kTempoValid
              | Steinberg::Vst::ProcessContext::kTimeSigValid
              | Steinberg::Vst::ProcessContext::kProjectTimeMusicValid
              | Steinberg::Vst::ProcessContext::kContTimeValid;
    ctx.sampleRate = h->sr;
    ctx.projectTimeSamples = h->timeSamples;
    ctx.continousTimeSamples = h->timeSamples;
    ctx.tempo = bpm;
    ctx.timeSigNumerator = 4; ctx.timeSigDenominator = 4;
    ctx.projectTimeMusic = (double)h->timeSamples / h->sr * (bpm/60.0);   // en negras
    pd.processContext=&ctx;
    h->timeSamples += n;
    if(seh_proc(h->proc,&pd)!=1){            // el plugin petó al procesar: lo desactivo y paso el audio sin tocar
        h->proc=nullptr;
        if(outL&&inL)memcpy(outL,inL,n*sizeof(float)); if(outR&&inR)memcpy(outR,inR,n*sizeof(float)); return; }
    for(int i=0;i<n;i++){ if(outL)outL[i]=OL[i]; if(outR)outR[i]=OR[i]; }
}

extern "C" const char* nova_vst3_name(NovaVst3* h){ return h? h->name.c_str():""; }

/* ---- GUI NATIVA del plugin (Kontakt, Komplete Kontrol, etc.) ----
   El plugin dibuja su propia ventana; el host solo le da una ventana CONTENEDORA (HWND en
   Windows) donde incrustarla. Sin esto, un plugin como Kontakt no es usable. */
extern "C" int nova_vst3_has_editor(NovaVst3* h){
    if(!h||!h->ctrl) return 0;
    IPlugView* v=h->ctrl->createView(ViewType::kEditor);
    if(!v) return 0;
#ifdef _WIN32
    int ok = (v->isPlatformTypeSupported(kPlatformTypeHWND)==kResultTrue)?1:0;
#else
    int ok = (v->isPlatformTypeSupported(kPlatformTypeX11EmbedWindowID)==kResultTrue)?1:0;
#endif
    v->release();
    return ok;
}
/* Abre la GUI del plugin incrustada en 'parent' (HWND en Windows). Devuelve 1 y el tamaño. */
extern "C" int nova_vst3_open_editor(NovaVst3* h, void* parent, int* wOut, int* hOut){
    if(!h||!h->ctrl||!parent) return 0;
    if(h->view) return 1;   // ya abierta
    IPlugView* v=h->ctrl->createView(ViewType::kEditor);
    if(!v) return 0;
#ifdef _WIN32
    const FIDString pt=kPlatformTypeHWND;
#else
    const FIDString pt=kPlatformTypeX11EmbedWindowID;
#endif
    if(v->isPlatformTypeSupported(pt)!=kResultTrue){ v->release(); return 0; }
    v->setFrame(&h->frame);
    if(v->attached(parent, pt)!=kResultOk){ v->setFrame(nullptr); v->release(); return 0; }
    ViewRect r; if(v->getSize(&r)==kResultOk){ if(wOut)*wOut=r.right-r.left; if(hOut)*hOut=r.bottom-r.top; }
    h->view=v;
    return 1;
}
extern "C" void nova_vst3_editor_size(NovaVst3* h, int* wOut, int* hOut){
    if(!h||!h->view) return; ViewRect r; if(h->view->getSize(&r)==kResultOk){ if(wOut)*wOut=r.right-r.left; if(hOut)*hOut=r.bottom-r.top; }
}
extern "C" void nova_vst3_close_editor(NovaVst3* h){
    if(!h||!h->view) return;
    h->view->setFrame(nullptr); h->view->removed(); h->view->release(); h->view=nullptr;
}

extern "C" void nova_vst3_close(NovaVst3* h){
    if(!h) return;
    if(h->view){ h->view->setFrame(nullptr); h->view->removed(); h->view->release(); h->view=nullptr; }
    if(h->proc){ if(h->processing) h->proc->setProcessing(false); }
    if(h->comp && h->active) h->comp->setActive(false);
    /* desconectar componente <-> controlador (plugins con controlador separado) */
    if(h->cpComp){ h->cpComp->disconnect(h->cpCtrl); }
    if(h->cpCtrl){ h->cpCtrl->disconnect(h->cpComp); }
    if(h->cpCtrl) h->cpCtrl->release();
    if(h->cpComp) h->cpComp->release();
    if(h->ctrl){ if(h->ctrlSeparate) h->ctrl->terminate(); h->ctrl->release(); }
    if(h->proc) h->proc->release();
    if(h->comp){ h->comp->terminate(); h->comp->release(); }
    dso_close(h->dso);
    delete h;
}

extern "C" int nova_vst3_probe(const char* path, char* nameOut, int cap){
    std::string bin=resolveBinary(path);
    dso_t d=dso_open(bin.c_str());
    if(!d) return 0;
    IPluginFactory* fac=getFactory(d);
    int ok=0;
    if(fac){ PClassInfo ci; int32 nc=fac->countClasses();
        for(int32 i=0;i<nc;i++){ if(fac->getClassInfo(i,&ci)!=kResultOk) continue;
            if(strcmp(ci.category, kVstAudioEffectClass)==0){
                if(nameOut&&cap>0){ strncpy(nameOut,ci.name,cap-1); nameOut[cap-1]=0; } ok=1; break; } }
        fac->release();
    }
    dso_close(d);
    return ok;
}
