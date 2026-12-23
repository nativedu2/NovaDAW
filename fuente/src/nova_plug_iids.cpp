/* IIDs de las interfaces VST usadas por los plugins de NovaDAW.
   coreiids.cpp ya trae FUnknown/IPluginBase/IPluginFactory*; aquí las de vst. */
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmessage.h"

namespace Steinberg {
namespace Vst {
DEF_CLASS_IID (IComponent)
DEF_CLASS_IID (IAudioProcessor)
DEF_CLASS_IID (IEditController)
DEF_CLASS_IID (IConnectionPoint)
}
}
