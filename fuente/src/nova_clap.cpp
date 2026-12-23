/* NovaDAW3 - host CLAP minimo. Usa las cabeceras de CLAP 1.2 (third_party). */
#include "nova_clap.h"
#include <clap/clap.h>
#include <string.h>
#include <stdlib.h>
#include <vector>
#include <string>

#ifdef _WIN32
  #include <windows.h>
  typedef HMODULE dso_t;
  static dso_t dso_open(const char* p){ return LoadLibraryA(p); }
  static void* dso_sym(dso_t d, const char* s){ return (void*)GetProcAddress(d, s); }
  static void  dso_close(dso_t d){ if(d) FreeLibrary(d); }
#else
  #include <dlfcn.h>
  typedef void* dso_t;
  static dso_t dso_open(const char* p){ return dlopen(p, RTLD_NOW|RTLD_LOCAL); }
  static void* dso_sym(dso_t d, const char* s){ return dlsym(d, s); }
  static void  dso_close(dso_t d){ if(d) dlclose(d); }
#endif

/* callbacks de host (minimos) */
static const void* host_get_ext(const clap_host_t*, const char*){ return nullptr; }
static void host_noop(const clap_host_t*){}

/* listas de eventos vacias */
static uint32_t ev_size(const clap_input_events_t*){ return 0; }
static const clap_event_header_t* ev_get(const clap_input_events_t*, uint32_t){ return nullptr; }
static bool ev_push(const clap_output_events_t*, const clap_event_header_t*){ return false; }

struct NovaClap {
    dso_t dso = nullptr;
    const clap_plugin_entry_t* entry = nullptr;
    const clap_plugin_t* plugin = nullptr;
    clap_host_t host;
    std::string name;
    double sr = 48000; int maxBlock = 2048;
    bool processing = false;
    std::vector<float> inL, inR, outL, outR;
};

extern "C" NovaClap* nova_clap_open(const char* path, double sampleRate, int maxBlock){
    dso_t d = dso_open(path);
    if(!d) return nullptr;
    auto* entry = (const clap_plugin_entry_t*)dso_sym(d, "clap_entry");
    if(!entry || !entry->init || !entry->init(path)){ dso_close(d); return nullptr; }
    auto* fac = (const clap_plugin_factory_t*)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
    if(!fac || fac->get_plugin_count(fac) == 0){ if(entry->deinit) entry->deinit(); dso_close(d); return nullptr; }
    const clap_plugin_descriptor_t* desc = fac->get_plugin_descriptor(fac, 0);
    if(!desc || !desc->id){ if(entry->deinit) entry->deinit(); dso_close(d); return nullptr; }

    NovaClap* h = new NovaClap();
    h->dso = d; h->entry = entry;
    h->sr = sampleRate > 0 ? sampleRate : 48000;
    h->maxBlock = maxBlock > 0 ? maxBlock : 2048;
    h->name = desc->name ? desc->name : desc->id;

    memset(&h->host, 0, sizeof(h->host));
    h->host.clap_version = CLAP_VERSION;
    h->host.host_data = h;
    h->host.name = "NovaDAW3"; h->host.vendor = "NovaDAW";
    h->host.url = "https://novadaw.app"; h->host.version = "4.13";
    h->host.get_extension = host_get_ext;
    h->host.request_restart = host_noop;
    h->host.request_process = host_noop;
    h->host.request_callback = host_noop;

    const clap_plugin_t* pl = fac->create_plugin(fac, &h->host, desc->id);
    if(!pl || !pl->init(pl)){
        if(pl) pl->destroy(pl);
        if(entry->deinit) entry->deinit();
        dso_close(d); delete h; return nullptr;
    }
    h->plugin = pl;
    if(!pl->activate(pl, h->sr, 1, (uint32_t)h->maxBlock)){
        pl->destroy(pl); if(entry->deinit) entry->deinit(); dso_close(d); delete h; return nullptr;
    }
    if(pl->start_processing) pl->start_processing(pl);
    h->processing = true;
    h->inL.resize(h->maxBlock); h->inR.resize(h->maxBlock);
    h->outL.resize(h->maxBlock); h->outR.resize(h->maxBlock);
    return h;
}

extern "C" void nova_clap_process(NovaClap* h, const float* inL, const float* inR,
                                  float* outL, float* outR, int n){
    if(n <= 0) return;
    if(!h || !h->plugin){   /* passthrough si no hay plugin */
        if(outL && inL) memcpy(outL, inL, n*sizeof(float));
        if(outR && inR) memcpy(outR, inR, n*sizeof(float));
        return;
    }
    if(n > h->maxBlock) n = h->maxBlock;
    for(int i=0;i<n;i++){ h->inL[i] = inL?inL[i]:0.f; h->inR[i] = inR?inR[i]:0.f; }
    float* ic[2] = { h->inL.data(), h->inR.data() };
    float* oc[2] = { h->outL.data(), h->outR.data() };
    clap_audio_buffer_t ab_in;  memset(&ab_in, 0, sizeof(ab_in));
    ab_in.data32 = ic;  ab_in.channel_count = 2;
    clap_audio_buffer_t ab_out; memset(&ab_out, 0, sizeof(ab_out));
    ab_out.data32 = oc; ab_out.channel_count = 2;
    clap_input_events_t  in_ev  = { nullptr, ev_size, ev_get };
    clap_output_events_t out_ev = { nullptr, ev_push };
    clap_process_t pr; memset(&pr, 0, sizeof(pr));
    pr.steady_time = -1; pr.frames_count = (uint32_t)n; pr.transport = nullptr;
    pr.audio_inputs = &ab_in;   pr.audio_inputs_count = 1;
    pr.audio_outputs = &ab_out; pr.audio_outputs_count = 1;
    pr.in_events = &in_ev; pr.out_events = &out_ev;
    h->plugin->process(h->plugin, &pr);
    for(int i=0;i<n;i++){ if(outL) outL[i] = h->outL[i]; if(outR) outR[i] = h->outR[i]; }
}

extern "C" const char* nova_clap_name(NovaClap* h){ return h ? h->name.c_str() : ""; }

extern "C" void nova_clap_close(NovaClap* h){
    if(!h) return;
    if(h->plugin){
        if(h->processing && h->plugin->stop_processing) h->plugin->stop_processing(h->plugin);
        if(h->plugin->deactivate) h->plugin->deactivate(h->plugin);
        if(h->plugin->destroy) h->plugin->destroy(h->plugin);
    }
    if(h->entry && h->entry->deinit) h->entry->deinit();
    dso_close(h->dso);
    delete h;
}

extern "C" int nova_clap_probe(const char* path, char* nameOut, int cap){
    dso_t d = dso_open(path);
    if(!d) return 0;
    auto* entry = (const clap_plugin_entry_t*)dso_sym(d, "clap_entry");
    int ok = 0;
    if(entry && entry->init && entry->init(path)){
        auto* fac = (const clap_plugin_factory_t*)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
        if(fac && fac->get_plugin_count(fac) > 0){
            const clap_plugin_descriptor_t* desc = fac->get_plugin_descriptor(fac, 0);
            if(desc && desc->name){
                if(nameOut && cap > 0){ strncpy(nameOut, desc->name, cap-1); nameOut[cap-1] = 0; }
                ok = 1;
            }
        }
        if(entry->deinit) entry->deinit();
    }
    dso_close(d);
    return ok;
}
