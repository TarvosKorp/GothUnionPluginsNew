struct SliderSpec {
    float minimum;
    float step;
    int count;
    int defaultIndex;
};
static const SliderSpec kHeightSpec = { 8.0f, 1.0f, 7, 3 };      // 8..14, default 11
static const SliderSpec kNeckSpec = { 11.0f, 1.0f, 10, 4 };       // 11..20, default 15
static const SliderSpec kForwardSpec = { 1.0f, 1.0f, 6, 2 };      // 1..6, default 3
static const SliderSpec kFovSpec = { 100.0f, 5.0f, 9, 4 };        // 100..140, default 120
static const SliderSpec kNearSpec = { 1.0f, 1.0f, 10, 4 };        // 1..10, default 5

static float SliderValue(float normalized, const SliderSpec& spec) {
    int index = (int)(normalized * (float)spec.count + 0.5f);
    if (index < 0) index = 0;
    if (index > spec.count - 1) index = spec.count - 1;
    return spec.minimum + (float)index * spec.step;
}

static float SliderFromEntry(zCOptionEntry& entry) {
    return (float)std::atof(entry.varValueTemp.ToChar());
}

static float LoadSlider(const char* key, const SliderSpec& spec) {
    const float stored = zoptions->ReadReal(
        "zFirtsPerson", key,
        (float)spec.defaultIndex / (float)spec.count);
    return SliderValue(stored, spec);
}

static int ChoiceIndex(zCOptionEntry& entry, int count) {
    int index = entry.varValueTemp.ToInt32();
    if (index < 0) index = 0;
    if (index > count - 1) index = count - 1;
    return index;
}

static int LoadChoice(const char* key, int count, int defaultIndex) {
    const int stored = zoptions->ReadInt(
        "zFirtsPerson", key, defaultIndex);
    if (stored < 0) return 0;
    if (stored > count - 1) return count - 1;
    return stored;
}

int Change_Enabled(zCOptionEntry& entry) {
    g_pluginEnabled = entry.varValueTemp.ToInt32() != 0;
    return 0;
}

int Change_CameraHeightOffset(zCOptionEntry& entry) {
    g_cameraHeightOffset = SliderValue(SliderFromEntry(entry), kHeightSpec);
    return 0;
}

int Change_NeckForwardMaximum(zCOptionEntry& entry) {
    g_neckForwardMaximum = SliderValue(SliderFromEntry(entry), kNeckSpec);
    return 0;
}

int Change_CameraForwardOffset(zCOptionEntry& entry) {
    g_cameraForwardOffset = SliderValue(SliderFromEntry(entry), kForwardSpec);
    return 0;
}

int Change_HorizontalFovDegrees(zCOptionEntry& entry) {
    g_horizontalFovDegrees = SliderValue(SliderFromEntry(entry), kFovSpec);
    return 0;
}

int Change_NearClipZ(zCOptionEntry& entry) {
    g_nearClipZ = SliderValue(SliderFromEntry(entry), kNearSpec);
    g_nearClipEnabled = true;
    return 0;
}

int Change_XBipRotation(zCOptionEntry& entry) {
    g_yawInfluenceMovement =
        (float)ChoiceIndex(entry, kYawInfluenceMovementSteps) * 0.1f;
    return 0;
}

int Change_XRotationMobParent(zCOptionEntry& entry) {
    g_mobsiParent = ChoiceIndex(entry, kMobsiParentCount);
    g_yawValid = false;
    return 0;
}

static void ResetLoadState() {
    g_fpPose = FpPose();
    g_fpStats = FpStats();
    g_bodyAlpha = BodyAlphaState();
    g_yawValid = false;
    g_nativeFirstPersonActive = false;
    g_pitchDegrees = 0.0f;
    ResetViewState();
    ResetHeadState();
}
