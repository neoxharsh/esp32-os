#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------------------
// m5settings: typed persistent key/value storage (NVS-backed).
// Usage:
//   SettingsStore store("myapp");          // namespace, usually the app name
//   store.put("volume", 42);
//   int v = store.get("volume", 0);
// ---------------------------------------------------------------------------
class SettingsStore {
public:
    explicit SettingsStore(const char* ns) : _ns(ns) {}

    // --- strings ------------------------------------------------------------
    String getString(const char* key, const String& fallback = "") const;
    bool   putString(const char* key, const String& value);

    // --- numbers ------------------------------------------------------------
    int32_t getInt(const char* key, int32_t fallback = 0) const;
    bool    putInt(const char* key, int32_t value);
    float   getFloat(const char* key, float fallback = 0.f) const;
    bool    putFloat(const char* key, float value);
    bool    getBool(const char* key, bool fallback = false) const;
    bool    putBool(const char* key, bool value);

    // --- blobs --------------------------------------------------------------
    size_t getBytes(const char* key, void* out, size_t maxLen) const;
    bool   putBytes(const char* key, const void* data, size_t len);

    bool remove(const char* key);
    bool clear();                       // wipe this namespace
    bool exists(const char* key) const;

private:
    String _ns;
};