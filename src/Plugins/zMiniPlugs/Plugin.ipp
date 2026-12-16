// zMiniPlugs — Union Framework port.
// One generated translation unit includes the plugin once per selected engine.

#include <Windows.h>
#include <Union/String.h>
#include <cctype>
#include <cstring>

namespace GOTHIC_NAMESPACE {

#include "Modules/Shared.inl"
#include "Modules/ImmortalOff.inl"
#include "Modules/DelayedRoutines.inl"

#ifdef ENGINE_G1_ACTIVE
#include "Modules/Resurrect_G1.inl"
#else
#include "Modules/Resurrect_G2A.inl"
#endif

#include "Modules/MarvinKeys.inl"
#include "Modules/ConsoleCommands.inl"
#include "Modules/Lifecycle.inl"

} // namespace GOTHIC_NAMESPACE
