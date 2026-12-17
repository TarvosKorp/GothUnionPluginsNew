// zMirrorWorld — Gothic II: Night of the Raven mirror-world renderer.
// G2A-only port to the Union Framework.

#include <Windows.h>
#include <d3d.h>
#include <ddraw.h>
#include <d3d11.h>
#include <dxgi.h>
#include <emmintrin.h>
#include <intrin.h>
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace GOTHIC_NAMESPACE {

#include "Modules/RenderBackend.inl"
#include "Modules/Map.inl"
#include "Modules/ScreenMirroring.inl"
#include "Modules/Lifecycle.inl"

} // namespace GOTHIC_NAMESPACE
