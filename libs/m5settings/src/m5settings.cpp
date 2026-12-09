#include <m5settings.h>
#include <Preferences.h>

// ---------------------------------------------------------------------------
// All keys are stored as "<ns>/<key>" inside a single NVS namespace so that
// Preferences' 15-char key limit is not a problem for longer app keys.
// ---------------------------------------------------------------------------
static String fullKey(const String& ns, const char* key) {
    return ns + "/" + key;
}

String SettingsStore::getString(const char* key, const String& fallback) const {
    Preferences p;
    if (!p.begin("m5settings", true)) return fallback;
    String v = p.getString(fullKey(_ns, key).c_str(), fallback);
    p.end();
    return v;
}

bool SettingsStore::putString(const char* key, const String& value) {
    Preferences p;
    if (!p.begin("m5settings", false)) return false;
    bool ok = p.putString(fullKey(_ns, key).c_str(), value);
    p.end();
    return ok;
}

int32_t SettingsStore::getInt(const char* key, int32_t fallback) const {
    Preferences p;
    if (!p.begin("m5settings", true)) return fallback;
    int32_t v = p.getLong(fullKey(_ns, key).c_str(), fallback);
    p.end();
    return v;
}

bool SettingsStore::putInt(const char* key, int32_t value) {
    Preferences p;
    if (!p.begin("m5settings", false)) return false;
    bool ok = p.putLong(fullKey(_ns, key).c_str(), value);
    p.end();
    return ok;
}

float SettingsStore::getFloat(const char* key, float fallback) const {
    Preferences p;
    if (!p.begin("m5settings", true)) return fallback;
    float v = p.getFloat(fullKey(_ns, key).c_str(), fallback);
    p.end();
    return v;
}

bool SettingsStore::putFloat(const char* key, float value) {
    Preferences p;
    if (!p.begin("m5settings", false)) return false;
    bool ok = p.putFloat(fullKey(_ns, key).c_str(), value);
    p.end();
    return ok;
}

bool SettingsStore::getBool(const char* key, bool fallback) const {
    return getInt(key, fallback ? 1 : 0) != 0;
}

bool SettingsStore::putBool(const char* key, bool value) {
    return putInt(key, value ? 1 : 0);
}

size_t SettingsStore::getBytes(const char* key, void* out, size_t maxLen) const {
    Preferences p;
    if (!p.begin("m5settings", true)) return 0;
    size_t n = p.getBytes(fullKey(_ns, key).c_str(), out, maxLen);
    p.end();
    return n;
}

bool SettingsStore::putBytes(const char* key, const void* data, size_t len) {
    Preferences p;
    if (!p.begin("m5settings", false)) return false;
    bool ok = p.putBytes(fullKey(_ns, key).c_str(), data, len);
    p.end();
    return ok;
}

bool SettingsStore::remove(const char* key) {
    Preferences p;
    if (!p.begin("m5settings", false)) return false;
    bool ok = p.remove(fullKey(_ns, key).c_str());
    p.end();
    return ok;
}

bool SettingsStore::clear() {
    Preferences p;
    if (!p.begin("m5settings", false)) return false;
    // Preferences can't enumerate keys, so clear() wipes the whole NVS
    // namespace. Apps that share the namespace should prefer remove(key).
    bool ok = p.clear();
    p.end();
    return ok;
}

bool SettingsStore::exists(const char* key) const {
    Preferences p;
    if (!p.begin("m5settings", true)) return false;
    bool ok = p.isKey(fullKey(_ns, key).c_str());
    p.end();
    return ok;
}