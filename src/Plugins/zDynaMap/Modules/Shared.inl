// Shared state and map-document discovery.

static constexpr DWORD MAP_MARKER_UPDATE_MS = 40;
static constexpr DWORD MAP_FADE_DURATION_MS = 300;
static constexpr DWORD MAP_OPEN_GRACE_MS = 1200;
static constexpr float MAP_MOUSE_DEGREES_PER_UNIT = 0.30f;

static volatile bool g_docOpen = false;
static DWORD g_mapOpenedAt = 0;
static oCViewDocumentMap* g_mapView = nullptr;
static float g_frameDx = 0.0f;

static bool g_pluginEnabled = true;
static bool g_mapAlphaEnabled = true;
static int g_mapTransparency = 50;
static int g_mapCurrentAlpha = 255;

static oCViewDocumentMap* g_arrowPreparedMap = nullptr;
static zCTexture* g_smoothArrowTexture = nullptr;
static int g_smoothArrowWidth = 0;
static int g_smoothArrowHeight = 0;
static float g_smoothArrowAngle = 1.57079632679f;
static DWORD g_lastSmoothArrowAngleUpdate = 0;
static bool g_smoothArrowTextureReady = false;

static oCViewDocumentMap* g_nativeAnchorMap = nullptr;
static bool g_nativeAnchorCaptured = false;
static bool g_nativeAnchorCorrectionReady = false;
static int g_nativeAnchorX = 0;
static int g_nativeAnchorY = 0;
static int g_nativeAnchorCorrectionX = 0;
static int g_nativeAnchorCorrectionY = 0;

// The Framework Gothic API exposes the actual class hierarchy. Use RTTI
// instead of comparing engine-specific vtable addresses.
static oCViewDocumentMap* FindMapView() {
    oCDocumentManager& manager = oCDocumentManager::GetDocumentManager();
    zCListSort<oCViewDocument>* node = manager.ListDocuments;
    oCViewDocumentMap* found = nullptr;

    for (int guard = 0; node && guard < 32; node = node->next, ++guard) {
        if (auto* map = dynamic_cast<oCViewDocumentMap*>(node->data))
            found = map;
    }

    return found;
}

static void ResetSmoothArrow() {
    if (g_smoothArrowTexture) {
        g_smoothArrowTexture->Release();
        g_smoothArrowTexture = nullptr;
    }

    g_arrowPreparedMap = nullptr;
    g_smoothArrowWidth = 0;
    g_smoothArrowHeight = 0;
    g_smoothArrowTextureReady = false;
    g_smoothArrowAngle = 1.57079632679f;
    g_lastSmoothArrowAngleUpdate = 0;
}
