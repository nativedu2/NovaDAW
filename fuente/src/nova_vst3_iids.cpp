/* Definiciones de los IID de las interfaces VST que usamos (el SDK no las trae
   en coreiids.cpp). Se compila en el host y en el plugin de prueba. */
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsthostapplication.h"

namespace Steinberg {
namespace Vst {
DEF_CLASS_IID (IComponent)
DEF_CLASS_IID (IAudioProcessor)
DEF_CLASS_IID (IHostApplication)
}
}
