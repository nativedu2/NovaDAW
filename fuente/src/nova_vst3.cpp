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
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/vstspeaker.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/base/ibstream.h"
#include <string.h>
#include <string>
#include <vector>
#include <mutex>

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

/* ============================================================================
   CORTAFUEGOS DE FALLOS + LOG
   Un plugin mal portado (Kontakt, Komplete Kontrol...) puede provocar un fallo de
   memoria dentro de SU propio código. Sin protección, ese fallo mata TODO NovaDAW.
   MinGW/GCC no admite el __try/__except de MSVC, pero sí la API de Windows
   AddVectoredExceptionHandler, que combinada con setjmp/longjmp permite "atrapar" el
   fallo y volver a un punto seguro: el plugin se descarta, pero el programa sigue vivo.
   Además dejamos un registro en nova_plugin_log.txt (junto al .exe) con la última fase
   alcanzada, para saber DÓNDE falla cada plugin. ============================================================================ */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static thread_local jmp_buf g_pluginJmp;
static thread_local volatile int g_inPlugin=0;   // 1 = estamos dentro de una llamada al plugin

#ifdef _WIN32
static LPTOP_LEVEL_EXCEPTION_FILTER g_prevUef=nullptr;
static LONG WINAPI novaPluginUef(EXCEPTION_POINTERS* ep){
    DWORD code = ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionCode : 0;
    /* Este filtro SOLO se invoca cuando NADIE más gestionó el fallo, o sea cuando el proceso
       iba a morir. Si fue DENTRO de una llamada al plugin, volvemos a un punto seguro. Un
       plugin con su propio __try/__except sigue funcionando porque ese se ejecuta antes.
       NO tocamos excepciones de C++ (aquí no llegan). */
    if(g_inPlugin && (code==EXCEPTION_ACCESS_VIOLATION || code==EXCEPTION_ILLEGAL_INSTRUCTION ||
                      code==EXCEPTION_PRIV_INSTRUCTION  || code==EXCEPTION_IN_PAGE_ERROR)){
        g_inPlugin=0;
        longjmp(g_pluginJmp, (int)(code?code:1));   // salta de vuelta al punto seguro
    }
    return g_prevUef ? g_prevUef(ep) : EXCEPTION_CONTINUE_SEARCH;
}
static void novaInstallVeh(){
    static bool done=false;
    if(!done){ g_prevUef = SetUnhandledExceptionFilter(novaPluginUef); done=true; }
}
#else
static void novaInstallVeh(){}
#endif

/* Ruta del log. En Windows NO lo ponemos junto al exe: si el programa está instalado en
   "C:\Program Files\NovaDAW3" (carpeta protegida), Windows bloquea la escritura ahí. Lo
   ponemos en %LOCALAPPDATA%\NovaDAW3, que siempre es escribible. */
static std::string novaLogPath(){
#ifdef _WIN32
    const char* la=getenv("LOCALAPPDATA");
    if(la && *la){
        std::string dir = std::string(la) + "\\NovaDAW3";
        CreateDirectoryA(dir.c_str(), nullptr);     // crea la carpeta si no existe
        return dir + "\\nova_plugin_log.txt";
    }
    const char* tmp=getenv("TEMP");
    if(tmp && *tmp) return std::string(tmp) + "\\nova_plugin_log.txt";
    return "nova_plugin_log.txt";
#else
    return "/tmp/nova_plugin_log.txt";
#endif
}
static void novaLog(const char* stage, const char* detail=nullptr){
    FILE* f=fopen(novaLogPath().c_str(),"a");
    if(!f) return;
    time_t t=time(nullptr); struct tm* lt=localtime(&t); char ts[32]="";
    if(lt) strftime(ts,sizeof(ts),"%H:%M:%S",lt);
    fprintf(f,"[%s] %s%s%s\n", ts, stage, detail?" : ":"", detail?detail:"");
    fclose(f);
}

/* Macro: ejecuta una interacción con el plugin bajo el cortafuegos.
   Si el plugin provoca un fallo duro, en vez de morir ejecutamos 'onFault'. */
#define NOVA_PLUGIN_TRY()      (setjmp(g_pluginJmp)==0 ? (g_inPlugin=1,1) : (g_inPlugin=0,0))
#define NOVA_PLUGIN_END()      do{ g_inPlugin=0; }while(0)

/* Línea de log accesible desde el resto del programa (p.ej. para marcar el arranque). */
extern "C" void nova_vst3_logline(const char* msg){ novaLog(msg?msg:""); }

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
    void (*resizeCb)(void*,int,int)=nullptr;   // avisa al lado Qt para redimensionar el contenedor
    void* resizeCtx=nullptr;
    tresult PLUGIN_API resizeView(IPlugView* v, ViewRect* r) SMTG_OVERRIDE {
        if(!v || !r) return kResultFalse;
        int w=r->right-r->left, h=r->bottom-r->top;
        // 1) el host redimensiona su ventana contenedora al tamaño que pide el plugin
        if(resizeCb) resizeCb(resizeCtx, w, h);
        // 2) y luego confirma el tamaño a la vista para que se redibuje dentro
        v->onSize(r);
        return kResultTrue; }
    tresult PLUGIN_API queryInterface(const TUID _iid, void** obj) SMTG_OVERRIDE {
        if(FUnknownPrivate::iidEqual(_iid, FUnknown::iid) || FUnknownPrivate::iidEqual(_iid, IPlugFrame::iid)){ *obj=this; return kResultTrue; }
        if(obj)*obj=nullptr; return kResultFalse; }
    uint32 PLUGIN_API addRef() SMTG_OVERRIDE { return 1000; }
    uint32 PLUGIN_API release() SMTG_OVERRIDE { return 1000; }
};

/* IEventList: la lista de eventos MIDI (notas) que el host le pasa al instrumento en cada
   bloque de proceso. Es como un instrumento VST3 recibe las notas (igual que Ableton/Cubase). */
class NovaEventList : public IEventList {
public:
    std::vector<Event> evs;
    void clear(){ evs.clear(); }
    int32 PLUGIN_API getEventCount() SMTG_OVERRIDE { return (int32)evs.size(); }
    tresult PLUGIN_API getEvent(int32 index, Event& e) SMTG_OVERRIDE {
        if(index<0 || index>=(int32)evs.size()) return kResultFalse; e=evs[index]; return kResultOk; }
    tresult PLUGIN_API addEvent(Event& e) SMTG_OVERRIDE { evs.push_back(e); return kResultOk; }
    tresult PLUGIN_API queryInterface(const TUID _iid, void** obj) SMTG_OVERRIDE {
        if(FUnknownPrivate::iidEqual(_iid, FUnknown::iid) || FUnknownPrivate::iidEqual(_iid, IEventList::iid)){ *obj=this; return kResultTrue; }
        if(obj)*obj=nullptr; return kResultFalse; }
    uint32 PLUGIN_API addRef() SMTG_OVERRIDE { return 1000; }
    uint32 PLUGIN_API release() SMTG_OVERRIDE { return 1000; }
};

/* Una nota pendiente de entregar al plugin (la encola el hilo de MIDI / secuenciador,
   la consume el hilo de audio en el siguiente bloque). */
struct NovaPendNote { int on; int pitch; float vel; int chan; };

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
    // --- MULTISALIDA: cada bus de salida del plugin (Kontakt/Maschine tienen varios) se renderiza
    //     y se guarda aquí, para poder RUTEARLO a distintas pistas de audio del DAW. ---
    std::vector<std::vector<float>> busL, busR;   // último bloque renderizado por cada bus de salida
    int lastN=0;                                  // nº de muestras del último render (para leer buses)
    int multiOut=0;                               // 1 = renderizar TODOS los buses de salida (si el plugin lo admite)
    std::vector<float> busPk;                     // nivel (pico con decaimiento) de cada bus, para ver cuál suena
    long long timeSamples=0;     // posición para el ProcessContext (avanza por bloque)
    // --- cola de notas MIDI para instrumentos ---
    std::mutex       noteMx;
    std::vector<NovaPendNote> noteQ;   // notas encoladas desde el teclado o el secuenciador
    NovaEventList    elist;            // lista de eventos reutilizada por bloque
    bool isInstrument=false;          // true si no tiene entradas de audio (genera sonido desde MIDI)
};

/* ---- Notas MIDI para instrumentos VST3 ----
   Se encolan desde el teclado (tiempo real) o el secuenciador (notas dibujadas) y las
   consume el hilo de audio en el siguiente bloque de proceso. */
extern "C" int  nova_vst3_is_instrument(NovaVst3* h){ return (h && h->isInstrument)?1:0; }
extern "C" void nova_vst3_note_on(NovaVst3* h, int pitch, float vel, int chan){
    if(!h) return; if(pitch<0||pitch>127) return; if(vel<0)vel=0; if(vel>1)vel=1;
    std::lock_guard<std::mutex> lk(h->noteMx);
    if(h->noteQ.size()<4096) h->noteQ.push_back({1,pitch,vel,chan&0x0f});
}
extern "C" void nova_vst3_note_off(NovaVst3* h, int pitch, int chan){
    if(!h) return; if(pitch<0||pitch>127) return;
    std::lock_guard<std::mutex> lk(h->noteMx);
    if(h->noteQ.size()<4096) h->noteQ.push_back({0,pitch,0.0f,chan&0x0f});
}
extern "C" void nova_vst3_all_notes_off(NovaVst3* h){
    if(!h) return;
    std::lock_guard<std::mutex> lk(h->noteMx);
    for(int p=0;p<128;p++) h->noteQ.push_back({0,p,0.0f,0});
}

/* La norma VST3 EXIGE inicializar el módulo antes de pedir la factoría:
   - Windows: InitDll()            (y ExitDll() al descargar)
   - Linux:   ModuleEntry(handle)  (y ModuleExit())
   Plugins como los de Native Instruments montan su estado aquí; sin esta llamada,
   createInstance revienta. Los plugins de NovaDAW no la necesitan, por eso sí cargaban. */
typedef bool (PLUGIN_API *InitDllProc)();            // Windows
typedef bool (PLUGIN_API *ModuleEntryProc)(void*);   // Linux
static void moduleInit(dso_t d){
#ifdef _WIN32
    InitDllProc init=(InitDllProc)dso_sym(d,"InitDll");
    if(init){ if(NOVA_PLUGIN_TRY()){ init(); NOVA_PLUGIN_END(); } }
#else
    ModuleEntryProc init=(ModuleEntryProc)dso_sym(d,"ModuleEntry");
    if(init){ if(NOVA_PLUGIN_TRY()){ init(d); NOVA_PLUGIN_END(); } }
#endif
}
static void moduleExit(dso_t d){
#ifdef _WIN32
    typedef bool (PLUGIN_API *ExitProc)();
    ExitProc ex=(ExitProc)dso_sym(d,"ExitDll");
    if(ex){ if(NOVA_PLUGIN_TRY()){ ex(); NOVA_PLUGIN_END(); } }
#else
    typedef bool (PLUGIN_API *ExitProc)();
    ExitProc ex=(ExitProc)dso_sym(d,"ModuleExit");
    if(ex){ if(NOVA_PLUGIN_TRY()){ ex(); NOVA_PLUGIN_END(); } }
#endif
}
static IPluginFactory* getFactory(dso_t d){
    novaInstallVeh();            // cortafuegos activo
    moduleInit(d);              // <-- InitDll(): el paso que faltaba
    GetFactoryProc gf=(GetFactoryProc)dso_sym(d,"GetPluginFactory");
    if(!gf) return nullptr;
    IPluginFactory* f=nullptr;
    if(NOVA_PLUGIN_TRY()){ f=gf(); NOVA_PLUGIN_END(); }
    return f;
}

/* Abre el primer componente de audio (categoria kVstAudioEffectClass). */
/* ---- Validación defensiva al cargar/procesar un plugin (evita cuelgues por
   punteros/estados inválidos). No captura violaciones de acceso: mingw/GCC no
   tiene __try/__except; el aislamiento total de un plugin que peta se diagnostica
   aparte. Devuelve 1 OK, 0 fallo normal. ---- */
/* Cada llamada al plugin pasa por el cortafuegos: devuelve 1 OK, 0 fallo normal, -1 si
   el plugin PROVOCÓ UN FALLO DURO (y entonces no se le vuelve a llamar). */
static int seh_create(IPluginFactory* fac, const PClassInfo* ci, IComponent** comp){
    if(!fac||!ci||!comp) return 0; *comp=nullptr;
    if(!NOVA_PLUGIN_TRY()) return -1;
    tresult r=fac->createInstance(ci->cid, IComponent::iid,(void**)comp); NOVA_PLUGIN_END();
    return (r==kResultOk && *comp)?1:0; }
static int seh_init(IComponent* c, IHostApplication* host){
    if(!c) return 0;
    if(!NOVA_PLUGIN_TRY()) return -1;
    tresult r=c->initialize(host); NOVA_PLUGIN_END();
    return (r==kResultOk)?1:0; }
static int seh_setup(IAudioProcessor* p, ProcessSetup* s){
    if(!p||!s) return 0;
    if(!NOVA_PLUGIN_TRY()) return -1;
    p->setupProcessing(*s); NOVA_PLUGIN_END(); return 1; }
static int seh_activate(IComponent* c, IAudioProcessor* p){
    if(!c||!p) return 0;
    if(!NOVA_PLUGIN_TRY()) return -1;
    c->setActive(true); p->setProcessing(true); NOVA_PLUGIN_END(); return 1; }
static int seh_proc(IAudioProcessor* p, ProcessData* pd){
    if(!p||!pd) return 0;
    if(!NOVA_PLUGIN_TRY()) return -1;
    p->process(*pd); NOVA_PLUGIN_END(); return 1; }
static int seh_ctrl_create(IPluginFactory* fac, const TUID cid, IEditController** c){
    if(!fac||!c) return 0; *c=nullptr;
    if(!NOVA_PLUGIN_TRY()) return -1;
    tresult r=fac->createInstance(cid, IEditController::iid,(void**)c); NOVA_PLUGIN_END();
    return (r==kResultOk && *c)?1:0; }
static int seh_ctrl_init(IEditController* c, IHostApplication* host){
    if(!c) return 0;
    if(!NOVA_PLUGIN_TRY()) return -1;
    tresult r=c->initialize(host); NOVA_PLUGIN_END();
    return (r==kResultOk)?1:0; }
/* Guarda genérica para llamadas sueltas (queryInterface, buses, setBusArrangements...).
   Ejecuta 'call' bajo el cortafuegos; devuelve 1 OK, -1 si reventó. */
#define SEH_RUN(call)  ( !NOVA_PLUGIN_TRY() ? -1 : ((call), g_inPlugin=0, 1) )

extern "C" NovaVst3* nova_vst3_open(const char* path, double sampleRate, int maxBlock){
    novaInstallVeh();                 // cortafuegos activo antes de tocar ningún plugin
    novaLog("ABRIR", path);
#ifdef _WIN32
    /* Muchos plugins (Native Instruments, iZotope...) usan COM internamente y PETAN al
       cargarse si el hilo no tiene COM inicializado. Lo inicializamos una vez por hilo. */
    { static thread_local bool comInit=false;
      if(!comInit){ CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); comInit=true; } }
#endif
    std::string bin=resolveBinary(path);
    dso_t d=dso_open(bin.c_str());
    if(!d){ novaLog("FALLO cargar binario (DLL no abre)", bin.c_str()); return nullptr; }
    IPluginFactory* fac=getFactory(d);
    if(!fac){ novaLog("FALLO sin factoria"); dso_close(d); return nullptr; }

    IComponent* comp=nullptr; PClassInfo ci; std::string nm; int32 selIdx=-1;
    int32 nc=fac->countClasses();
    for(int32 i=0;i<nc;i++){
        if(fac->getClassInfo(i,&ci)!=kResultOk) continue;
        if(strcmp(ci.category, kVstAudioEffectClass)!=0) continue;
        novaLog("instanciar componente", ci.name);
        int cr=seh_create(fac,&ci,&comp);
        if(cr==1){ nm=ci.name; selIdx=i; break; }        // instanciado OK
        if(cr==-1) novaLog("  -> REVENTO al instanciar (atrapado), probando siguiente clase");
        comp=nullptr;
    }
    // Subcategoría VST3 ("Instrument" vs "Fx"): es lo FIABLE para saber si genera sonido o procesa.
    std::string subCat;
    { IPluginFactory2* fac2=nullptr;
      if(fac->queryInterface(IPluginFactory2::iid,(void**)&fac2)==kResultOk && fac2){
          if(selIdx>=0){ PClassInfo2 ci2; if(fac2->getClassInfo2(selIdx,&ci2)==kResultOk) subCat=ci2.subCategories; }
          fac2->release();
      }
    }
    for(char& ch:subCat) ch=(char)tolower((unsigned char)ch);   // a minúsculas para comparar
    if(!comp){ novaLog("FALLO sin componente de audio"); fac->release(); dso_close(d); return nullptr; }

    NovaVst3* h=new NovaVst3();
    h->dso=d; h->comp=comp; h->name=nm.empty()?"VST3":nm;
    h->sr=sampleRate>0?sampleRate:48000; h->maxBlock=maxBlock>0?maxBlock:2048;

    novaLog("initialize componente");
    int ir=seh_init(comp,&h->host);
    if(ir!=1){ novaLog(ir==-1?"  -> REVENTO en initialize (atrapado)":"  -> initialize rechazado");
        if(ir==0){ comp->release(); dso_close(d); } delete h; return nullptr; }

    novaLog("queryInterface IAudioProcessor");
    IAudioProcessor* ap=nullptr;
    if(SEH_RUN(comp->queryInterface(IAudioProcessor::iid,(void**)&ap))!=1 || !ap){
        novaLog("  -> sin IAudioProcessor"); comp->terminate(); comp->release(); dso_close(d); delete h; return nullptr; }
    h->proc=ap;

    /* nº de buses de AUDIO: un instrumento (Komplete Kontrol, Massive...) tiene 0 entradas
       de audio. Pasarle una entrada que no existe hace que PETE al procesar. */
    novaLog("getBusCount / activateBus");
    { int32 ain=0, aout=0, ein=0;
      SEH_RUN(ain = comp->getBusCount(kAudio, kInput));
      SEH_RUN(aout= comp->getBusCount(kAudio, kOutput));
      SEH_RUN(ein = comp->getBusCount(kEvent, kInput));   // buses de EVENTO (MIDI) de entrada
      h->audioIn  = ain<0?0:ain;
      h->audioOut = aout<1?1:aout;
      // Decisión FIABLE instrumento/efecto por la SUBCATEGORÍA VST3:
      //  - "Instrument" -> instrumento (genera sonido desde MIDI), aunque declare entradas de audio (Kontakt).
      //  - "Fx"         -> efecto SIEMPRE, aunque declare bus de eventos MIDI (p. ej. Raum, que recibe MIDI
      //                    pero PROCESA el audio de entrada: tratarlo como instrumento lo dejaría mudo).
      //  - sin categoría -> se deduce: sin entradas de audio = instrumento; con entradas = efecto.
      bool hasInstr = subCat.find("instrument")!=std::string::npos;
      bool hasFx    = subCat.find("fx")!=std::string::npos;
      if(hasInstr)      h->isInstrument=true;
      else if(hasFx)    h->isInstrument=false;
      else              h->isInstrument=(h->audioIn<=0);
      h->multiOut = (h->audioOut>1) ? 1 : 0;   // intenta exponer todas las salidas; con fallback si peta
      { char b[160]; snprintf(b,sizeof(b),"audioIn=%d audioOut=%d eventIn=%d subCat=[%s] -> %s%s",
          (int)h->audioIn,(int)h->audioOut,(int)ein, subCat.c_str(), h->isInstrument?"INSTRUMENTO":"efecto", h->multiOut?" (multisalida)":""); novaLog(b); }
      // activa también los buses de evento (MIDI), o algunos instrumentos no reciben notas
      { int32 ne=ein; for(int b=0;b<ne;b++) SEH_RUN(comp->activateBus(kEvent, kInput, b, true)); }
      for(int b=0;b<h->audioIn;b++)  SEH_RUN(comp->activateBus(kAudio, kInput,  b, true));
      for(int b=0;b<h->audioOut;b++) SEH_RUN(comp->activateBus(kAudio, kOutput, b, true)); }

    /* configura las disposiciones de altavoces. Forzar TODAS las salidas a estéreo hace que algunos
       plugins (Kontakt y otros NI) rechacen la carga, así que lo pedimos SOLO para la salida principal
       (como funcionaba). La multisalida se expone igualmente a partir de los buffers del proceso. */
    novaLog("setBusArrangements");
    { SpeakerArrangement in=SpeakerArr::kStereo, out=SpeakerArr::kStereo;
      SEH_RUN(h->proc->setBusArrangements(h->audioIn>0?&in:nullptr, h->audioIn>0?1:0, &out, 1)); }

    novaLog("canProcessSampleSize");
    { int can=0; int r=SEH_RUN(can = (h->proc->canProcessSampleSize(kSample32)==kResultOk)?1:0);
      if(r!=1 || !can){ novaLog("  -> no admite 32 bits"); h->proc->release(); comp->terminate(); comp->release(); dso_close(d); delete h; return nullptr; } }

    ProcessSetup setup; setup.processMode=kRealtime; setup.symbolicSampleSize=kSample32;
    setup.maxSamplesPerBlock=h->maxBlock; setup.sampleRate=h->sr;
    novaLog("setupProcessing");
    { int r=seh_setup(h->proc,&setup); if(r!=1){ novaLog(r==-1?"  -> REVENTO en setupProcessing (atrapado)":"  -> setupProcessing rechazado"); delete h; return nullptr; } }

    /* ---- CONTROLADOR DE EDICIÓN ----
       single-component: el mismo objeto implementa IEditController.
       SEPARADO (Native Instruments, Waves, muchos comerciales): hay que pedir su class-id al
       componente, instanciarlo con la factoría, inicializarlo y CONECTAR ambos por IConnectionPoint,
       o el plugin no funciona (o peta). */
    novaLog("queryInterface IEditController (single)");
    IEditController* ec=nullptr;
    if(SEH_RUN(comp->queryInterface(IEditController::iid,(void**)&ec))==1 && ec) h->ctrl=ec; else h->ctrl=nullptr;
    if(!h->ctrl){
        TUID cid; int gr=0;
        SEH_RUN(gr = (comp->getControllerClassId(cid)==kResultOk)?1:0);
        if(gr==1){
            novaLog("instanciar controlador SEPARADO");
            IEditController* c2=nullptr;
            int cc=seh_ctrl_create(fac,cid,&c2);
            if(cc==1 && c2){
                int ci2=seh_ctrl_init(c2,&h->host);
                if(ci2==1){
                    h->ctrl=c2; h->ctrlSeparate=true;
                    novaLog("conectar componente <-> controlador");
                    IConnectionPoint* a=nullptr; IConnectionPoint* b=nullptr;
                    int qa=SEH_RUN(comp->queryInterface(IConnectionPoint::iid,(void**)&a));
                    int qb=SEH_RUN(c2->queryInterface(IConnectionPoint::iid,(void**)&b));
                    if(qa==1 && a && qb==1 && b){
                        if(SEH_RUN(a->connect(b))==1 && SEH_RUN(b->connect(a))==1){ h->cpComp=a; h->cpCtrl=b; }
                        else { novaLog("  -> REVENTO al conectar (atrapado); sigo sin conexion"); if(a)a->release(); if(b)b->release(); }
                    } else { if(a)a->release(); if(b)b->release(); }
                } else { novaLog(ci2==-1?"  -> REVENTO al iniciar controlador (atrapado)":"  -> controlador rechazo init"); if(c2) c2->release(); }
            } else if(cc==-1) novaLog("  -> REVENTO al instanciar controlador (atrapado)");
        }
    }
    fac->release();   // la factoría ya no hace falta

    /* dar al controlador un IComponentHandler (obligatorio para muchos plugins) */
    if(h->ctrl) SEH_RUN(h->ctrl->setComponentHandler(&h->chandler));

    novaLog("setActive / setProcessing");
    { int r=seh_activate(comp,h->proc); if(r!=1){ novaLog(r==-1?"  -> REVENTO al activar (atrapado)":"  -> activar rechazado"); delete h; return nullptr; } }
    h->active=true; h->processing=true;
    novaLog("CARGADO OK", h->name.c_str());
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

/* --- TRANSPORTE del host para el ProcessContext: tempo, posición (en negras) y play/stop ---
   El motor lo actualiza cada bloque, así los plugins con sincronía (Maschine, arpegios, delays al
   tempo) siguen el tempo REAL del DAW en vez de un 120 fijo. */
static double g_hostTempo   = 120.0;
static double g_hostBeat    = 0.0;
static int    g_hostPlaying = 1;
extern "C" void nova_vst3_set_transport(double bpm, double beat, int playing){
    if(bpm>0) g_hostTempo=bpm; g_hostBeat=beat; g_hostPlaying=playing?1:0;
}
extern "C" void nova_vst3_process(NovaVst3* h, const float* inL, const float* inR,
                                  float* outL, float* outR, int n){
    if(n<=0) return;
    if(!h || !h->proc){ if(outL&&inL)memcpy(outL,inL,n*sizeof(float)); if(outR&&inR)memcpy(outR,inR,n*sizeof(float)); return; }
    if(n>h->maxBlock) n=h->maxBlock;
    const bool inst = h->isInstrument;   // instrumento: genera audio desde MIDI (no procesa entrada)
    static thread_local std::vector<float> L,R;
    if((int)L.size()<n){ L.resize(n); R.resize(n); }
    for(int i=0;i<n;i++){ L[i]=(!inst&&inL)?inL[i]:0.f; R[i]=(!inst&&inR)?inR[i]:0.f; }
    float* ic[2]={L.data(),R.data()};
    AudioBusBuffers ib; ib.numChannels=2; ib.silenceFlags=0; ib.channelBuffers32=ic;
    // --- SALIDAS: el bus 0 es la salida principal (va a la pista). Si el plugin tiene varias salidas
    //     (Kontakt/Maschine) y multiOut está activo, damos buffers a TODOS los buses (sin tocar la
    //     configuración de carga, que sigue con una salida: esto es solo en el proceso). Cada bus se
    //     guarda en h->busL/busR para poder rutearlo a distintas pistas. ---
    int nob = (h->multiOut && h->audioOut>1) ? h->audioOut : 1; if(nob>64)nob=64;
    if((int)h->busL.size()<nob){ h->busL.resize(nob); h->busR.resize(nob); }
    static thread_local std::vector<AudioBusBuffers> obuf;
    static thread_local std::vector<float*> ochans;
    obuf.resize(nob); ochans.resize(nob*2);
    for(int b=0;b<nob;b++){
        if((int)h->busL[b].size()<n){ h->busL[b].resize(n); h->busR[b].resize(n); }
        for(int i=0;i<n;i++){ h->busL[b][i]=0.f; h->busR[b][i]=0.f; }
        ochans[b*2+0]=h->busL[b].data(); ochans[b*2+1]=h->busR[b].data();
        obuf[b].numChannels=2; obuf[b].silenceFlags=0; obuf[b].channelBuffers32=&ochans[b*2];
    }
    /* --- construir la lista de eventos MIDI de este bloque desde la cola de notas --- */
    h->elist.clear();
    {
        std::lock_guard<std::mutex> lk(h->noteMx);
        for(const NovaPendNote& pn : h->noteQ){
            Event e; memset(&e,0,sizeof(e));
            e.busIndex=0; e.sampleOffset=0; e.ppqPosition=0; e.flags=Event::kIsLive;
            if(pn.on){ e.type=Event::kNoteOnEvent;  e.noteOn.channel=pn.chan;  e.noteOn.pitch=pn.pitch;  e.noteOn.velocity=pn.vel; e.noteOn.noteId=-1; }
            else     { e.type=Event::kNoteOffEvent; e.noteOff.channel=pn.chan; e.noteOff.pitch=pn.pitch; e.noteOff.velocity=0;      e.noteOff.noteId=-1; }
            h->elist.addEvent(e);
        }
        h->noteQ.clear();
    }
    ProcessData pd;
    pd.processMode=kRealtime; pd.symbolicSampleSize=kSample32; pd.numSamples=n;
    // Damos buffers de entrada SEGÚN los buses de audio reales del plugin (para no descuadrar
    // con setBusArrangements). El contenido es silencio si es instrumento (genera desde MIDI),
    // o el audio de la pista si es efecto. Un instrumento con entradas de audio (Kontakt)
    // recibe silencio en ellas y genera su sonido desde las notas.
    if(h->audioIn>0){ pd.numInputs=1; pd.inputs=&ib; } else { pd.numInputs=0; pd.inputs=nullptr; }
    pd.numOutputs=nob; pd.outputs=obuf.data();
    pd.inputParameterChanges=nullptr; pd.outputParameterChanges=nullptr;
    pd.inputEvents = h->elist.getEventCount()>0 ? (IEventList*)&h->elist : nullptr;
    pd.outputEvents=nullptr;
    /* ProcessContext VÁLIDO: tempo, sample rate y posición. Muchos plugins (sobre todo
       instrumentos y efectos con sincronía) lo exigen; con null se portan mal o petan. */
    Steinberg::Vst::ProcessContext ctx; memset(&ctx,0,sizeof(ctx));
    double bpm = g_hostTempo>0? g_hostTempo : 120.0;                 // TEMPO REAL del DAW
    double beat = g_hostBeat;                                        // posición del transporte (negras)
    ctx.state = Steinberg::Vst::ProcessContext::kTempoValid
              | Steinberg::Vst::ProcessContext::kTimeSigValid
              | Steinberg::Vst::ProcessContext::kProjectTimeMusicValid
              | Steinberg::Vst::ProcessContext::kContTimeValid;
    if(g_hostPlaying) ctx.state |= Steinberg::Vst::ProcessContext::kPlaying;  // play/stop real
    ctx.sampleRate = h->sr;
    double spb = (60.0/bpm) * h->sr;                                 // muestras por negra
    ctx.projectTimeSamples   = (Steinberg::int64)(beat * spb);
    ctx.continousTimeSamples = h->timeSamples;
    ctx.tempo = bpm;
    ctx.timeSigNumerator = 4; ctx.timeSigDenominator = 4;
    ctx.projectTimeMusic = beat;                                     // posición en negras (sincroniza arps/delays)
    pd.processContext=&ctx;
    h->timeSamples += n;
    if(seh_proc(h->proc,&pd)!=1){            // el plugin petó al procesar
        if(h->multiOut){                     // FALLBACK: a lo mejor no admite multisalida -> una salida y seguir vivo
            h->multiOut=0; h->lastN=0;
            if(outL&&inL)memcpy(outL,inL,n*sizeof(float)); if(outR&&inR)memcpy(outR,inR,n*sizeof(float)); return; }
        h->proc=nullptr; h->lastN=0;         // ya estaba en una salida: desactivar y pasar el audio sin tocar
        if(outL&&inL)memcpy(outL,inL,n*sizeof(float)); if(outR&&inR)memcpy(outR,inR,n*sizeof(float)); return; }
    h->lastN=n;                               // los buses renderizados quedan en h->busL/busR (para ruteo)
    for(int i=0;i<n;i++){ if(outL)outL[i]=h->busL[0][i]; if(outR)outR[i]=h->busR[0][i]; }   // bus 0 = salida principal -> pista
    // nivel (pico con decaimiento) de cada bus, para indicar en la UI qué salida está sonando
    if((int)h->busPk.size()<nob) h->busPk.resize(nob,0.f);
    for(int b=0;b<nob;b++){ float pk=0; const float* L=h->busL[b].data(); const float* R=h->busR[b].data();
        for(int i=0;i<n;i++){ float a=L[i]<0?-L[i]:L[i]; if(a>pk)pk=a; float b2=R[i]<0?-R[i]:R[i]; if(b2>pk)pk=b2; }
        float cur=h->busPk[b]*0.80f; h->busPk[b]= pk>cur? pk : cur; }   // ataque rápido, caída lenta
}
/* Nivel actual (0..1) de un bus de salida, para que la UI marque qué salida del plugin está sonando. */
extern "C" float nova_vst3_out_bus_level(NovaVst3* h, int bus){
    if(!h || bus<0 || bus>=(int)h->busPk.size()) return 0.f; return h->busPk[bus];
}

/* ---- ESTADO del plugin (instrumento cargado en Kontakt/Maschine/KK) ----
   IBStream en memoria para llamar a IComponent::getState/setState y guardar/restaurar el estado. */
class NovaMemStream : public Steinberg::IBStream {
public:
    std::vector<char> buf; Steinberg::int64 pos=0;
    NovaMemStream(){} NovaMemStream(const char* d,int n){ buf.assign(d,d+n); }
    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID iid, void** obj) override {
        if(Steinberg::FUnknownPrivate::iidEqual(iid, Steinberg::IBStream::iid) ||
           Steinberg::FUnknownPrivate::iidEqual(iid, Steinberg::FUnknown::iid)){ *obj=this; return Steinberg::kResultOk; }
        *obj=nullptr; return Steinberg::kNoInterface;
    }
    Steinberg::uint32 PLUGIN_API addRef() override { return 1; }
    Steinberg::uint32 PLUGIN_API release() override { return 1; }
    Steinberg::tresult PLUGIN_API read(void* b,Steinberg::int32 n,Steinberg::int32* nr) override {
        Steinberg::int64 avail=(Steinberg::int64)buf.size()-pos; if(avail<0)avail=0;
        Steinberg::int32 k=(n<avail)?n:(Steinberg::int32)avail;
        if(k>0){ memcpy(b, buf.data()+pos, k); pos+=k; } if(nr)*nr=k; return Steinberg::kResultOk;
    }
    Steinberg::tresult PLUGIN_API write(void* b,Steinberg::int32 n,Steinberg::int32* nw) override {
        if(pos+n > (Steinberg::int64)buf.size()) buf.resize(pos+n);
        if(n>0){ memcpy(buf.data()+pos, b, n); pos+=n; } if(nw)*nw=n; return Steinberg::kResultOk;
    }
    Steinberg::tresult PLUGIN_API seek(Steinberg::int64 p,Steinberg::int32 mode,Steinberg::int64* result) override {
        if(mode==kIBSeekSet) pos=p; else if(mode==kIBSeekCur) pos+=p; else pos=(Steinberg::int64)buf.size()+p;
        if(pos<0)pos=0; if(result)*result=pos; return Steinberg::kResultOk;
    }
    Steinberg::tresult PLUGIN_API tell(Steinberg::int64* p) override { if(p)*p=pos; return Steinberg::kResultOk; }
};
/* Guarda el estado: [4 bytes lenComp][estado del componente][4 bytes lenCtrl][estado del controlador].
   Devuelve un bloque malloc() que el llamante libera con free(). *len recibe el tamaño. */
extern "C" unsigned char* nova_vst3_get_state(NovaVst3* h, int* len){
    if(len)*len=0; if(!h || !h->comp) return nullptr;
    NovaMemStream cs, ks;
    int okc=0, okk=0;
    if(NOVA_PLUGIN_TRY()){ if(h->comp->getState(&cs)==kResultOk) okc=1; NOVA_PLUGIN_END(); }
    if(h->ctrl){ if(NOVA_PLUGIN_TRY()){ if(h->ctrl->getState(&ks)==kResultOk) okk=1; NOVA_PLUGIN_END(); } }
    if(!okc && !okk) return nullptr;
    int lc=okc?(int)cs.buf.size():0, lk=okk?(int)ks.buf.size():0;
    int total=8+lc+lk; unsigned char* out=(unsigned char*)malloc(total); if(!out) return nullptr;
    memcpy(out,   &lc,4); if(lc) memcpy(out+4, cs.buf.data(), lc);
    memcpy(out+4+lc, &lk,4); if(lk) memcpy(out+8+lc, ks.buf.data(), lk);
    if(len)*len=total; return out;
}
/* Restaura el estado guardado por nova_vst3_get_state. */
extern "C" void nova_vst3_set_state(NovaVst3* h, const unsigned char* data, int len){
    if(!h || !h->comp || !data || len<8) return;
    int lc=0, lk=0; memcpy(&lc, data, 4);
    if(lc<0 || 4+lc+4 > len) return;
    memcpy(&lk, data+4+lc, 4); if(lk<0 || 8+lc+lk > len) lk=0;
    if(lc>0){ NovaMemStream cs((const char*)data+4, lc);
        if(NOVA_PLUGIN_TRY()){ h->comp->setState(&cs); NOVA_PLUGIN_END(); }
        if(h->ctrl){ cs.pos=0; if(NOVA_PLUGIN_TRY()){ h->ctrl->setComponentState(&cs); NOVA_PLUGIN_END(); } } }
    if(lk>0 && h->ctrl){ NovaMemStream ks((const char*)data+8+lc, lk);
        if(NOVA_PLUGIN_TRY()){ h->ctrl->setState(&ks); NOVA_PLUGIN_END(); } }
    novaLog("estado del plugin restaurado", h->name.c_str());
}

extern "C" const char* nova_vst3_name(NovaVst3* h){ return h? h->name.c_str():""; }

/* ---- MULTISALIDA: nº de buses de salida, su nombre, y lectura del último bloque de un bus ----
   Permite rutear cada salida del plugin (Kontakt/Maschine) a una pista de audio distinta. */
/* Nº de salidas que exponemos para el ruteo: todas las del plugin si la multisalida sigue activa
   (no se descartó por fallback), si no solo la principal. */
extern "C" int nova_vst3_out_bus_count(NovaVst3* h){
    if(!h||!h->proc) return 0;
    return (h->multiOut && h->audioOut>1) ? h->audioOut : 1;
}
extern "C" void nova_vst3_out_bus_name(NovaVst3* h, int bus, char* out, int cap){
    if(!out||cap<=0) return; out[0]=0;
    if(!h||!h->comp||bus<0||bus>=h->audioOut) return;
    Steinberg::Vst::BusInfo bi;
    if(h->comp->getBusInfo(kAudio, kOutput, bus, bi)==kResultOk) u16toU8(bi.name,out,cap);
    if(out[0]==0) snprintf(out,cap,"Salida %d",bus+1);
}
/* Copia el último bloque renderizado del bus 'bus' en L/R (n muestras). Devuelve 1 si hubo señal. */
extern "C" int nova_vst3_read_out_bus(NovaVst3* h, int bus, float* L, float* R, int n){
    if(!h||bus<0||bus>=(int)h->busL.size()||h->lastN<=0){ return 0; }
    int m=n<h->lastN?n:h->lastN;
    for(int i=0;i<m;i++){ if(L)L[i]=h->busL[bus][i]; if(R)R[i]=h->busR[bus][i]; }
    for(int i=m;i<n;i++){ if(L)L[i]=0.f; if(R)R[i]=0.f; }
    return 1;
}

/* ---- GUI NATIVA del plugin (Kontakt, Komplete Kontrol, etc.) ----
   El plugin dibuja su propia ventana; el host solo le da una ventana CONTENEDORA (HWND en
   Windows) donde incrustarla. Sin esto, un plugin como Kontakt no es usable. */
extern "C" void nova_vst3_set_resize_cb(NovaVst3* h, void(*cb)(void*,int,int), void* ctx){
    if(!h) return; h->frame.resizeCb=cb; h->frame.resizeCtx=ctx;
}
/* Prepara la ventana contenedora (HWND) para alojar la GUI de un plugin:
   le pone WS_CLIPCHILDREN | WS_CLIPSIBLINGS para que el padre NO pinte su fondo encima de la
   ventana del plugin (esa es la causa de las "zonas grises" sin pintar en Windows). */
extern "C" void nova_vst3_prepare_container(void* hwnd){
#ifdef _WIN32
    if(!hwnd) return;
    LONG_PTR st=GetWindowLongPtr((HWND)hwnd, GWL_STYLE);
    SetWindowLongPtr((HWND)hwnd, GWL_STYLE, st | WS_CLIPCHILDREN | WS_CLIPSIBLINGS);
#else
    (void)hwnd;
#endif
}
/* Repintado FUERTE (tras abrir o redimensionar): invalida marco, fondo e hijos y pinta ya. */
extern "C" void nova_vst3_repaint(void* hwnd){
#ifdef _WIN32
    if(!hwnd) return;
    RedrawWindow((HWND)hwnd, NULL, NULL,
                 RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW);
#else
    (void)hwnd;
#endif
}
/* Pump por fotograma (ligero): invalida hijos y los pinta, sin borrar fondo (sin parpadeo).
   Mantiene viva la GUI del plugin (navegador, medidores, animaciones). */
extern "C" void nova_vst3_pump(void* hwnd){
#ifdef _WIN32
    if(!hwnd) return;
    RedrawWindow((HWND)hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
#else
    (void)hwnd;
#endif
}
extern "C" int nova_vst3_has_editor(NovaVst3* h){
    if(!h||!h->ctrl) return 0;
    novaInstallVeh();
    IPlugView* v=nullptr;
    if(SEH_RUN(v=h->ctrl->createView(ViewType::kEditor))!=1 || !v){ novaLog("has_editor: sin vista"); return 0; }
#ifdef _WIN32
    const FIDString pt=kPlatformTypeHWND;
#else
    const FIDString pt=kPlatformTypeX11EmbedWindowID;
#endif
    int ok=0; SEH_RUN(ok=(v->isPlatformTypeSupported(pt)==kResultTrue)?1:0);
    SEH_RUN(v->release());
    return ok;
}
/* Abre la GUI del plugin incrustada en 'parent' (HWND en Windows). Devuelve 1 y el tamaño. */
extern "C" int nova_vst3_open_editor(NovaVst3* h, void* parent, int* wOut, int* hOut){
    if(!h||!h->ctrl||!parent) return 0;
    if(h->view) return 1;   // ya abierta
    novaInstallVeh();
    novaLog("abrir editor: createView");
    IPlugView* v=nullptr;
    if(SEH_RUN(v=h->ctrl->createView(ViewType::kEditor))!=1 || !v){ novaLog("  -> sin vista/REVENTO (atrapado)"); return 0; }
#ifdef _WIN32
    const FIDString pt=kPlatformTypeHWND;
#else
    const FIDString pt=kPlatformTypeX11EmbedWindowID;
#endif
    int sup=0; SEH_RUN(sup=(v->isPlatformTypeSupported(pt)==kResultTrue)?1:0);
    if(!sup){ novaLog("  -> plataforma HWND no soportada"); SEH_RUN(v->release()); return 0; }
    SEH_RUN(v->setFrame(&h->frame));
    novaLog("abrir editor: attached");
    int at=0; SEH_RUN(at=(v->attached(parent, pt)==kResultOk)?1:0);
    if(!at){ novaLog("  -> attached fallo/REVENTO (atrapado)"); SEH_RUN(v->setFrame(nullptr)); SEH_RUN(v->release()); return 0; }
    ViewRect r; int gs=0; SEH_RUN(gs=(v->getSize(&r)==kResultOk)?1:0);
    if(gs){ if(wOut)*wOut=r.right-r.left; if(hOut)*hOut=r.bottom-r.top; }
    h->view=v;
    novaLog("editor ABIERTO OK");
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
    moduleExit(h->dso);          // ExitDll(): equilibra el InitDll() de la carga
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
