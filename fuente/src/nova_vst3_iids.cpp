/* Definiciones de los IID de las interfaces VST que usamos (el SDK no las trae
   en coreiids.cpp). Se compila en el host y en el plugin de prueba. */
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsthostapplication.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/gui/iplugview.h"

namespace Steinberg {
namespace Vst {
DEF_CLASS_IID (IComponent)
DEF_CLASS_IID (IAudioProcessor)
DEF_CLASS_IID (IHostApplication)
DEF_CLASS_IID (IEditController)
DEF_CLASS_IID (IConnectionPoint)
DEF_CLASS_IID (IComponentHandler)
DEF_CLASS_IID (IEventList)
}
DEF_CLASS_IID (IPlugView)
DEF_CLASS_IID (IPlugFrame)
}
