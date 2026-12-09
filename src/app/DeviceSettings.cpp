// ---------------------------------------------------------------------------
// DeviceSettings - NVS-backed device-wide settings (namespace "m5fw").
// ---------------------------------------------------------------------------
#include "app/AppRegistry.h"
#include <M5Unified.h>
#include <Preferences.h>

static const char* NS = "m5fw";

void DeviceSettings::load() {
    Preferences p;
    if (!p.begin(NS, true)) return;      // first boot: keep defaults

    brightness     = p.getUChar("bright",  brightness);
    volume         = p.getUChar("volume",  volume);
    rotation       = p.getUChar("rot",     rotation) & 3;
    autoSleep      = p.getBool("sleep",    autoSleep);
    idleTimeoutMs  = p.getULong("idlems",  idleTimeoutMs);
    wifiEnabled    = p.getBool("wifi",     wifiEnabled);

    String s = p.getString("ssid", "");
    strlcpy(wifiSsid, s.c_str(), sizeof(wifiSsid));
    s = p.getString("wpass", "");
    strlcpy(wifiPass, s.c_str(), sizeof(wifiPass));
    s = p.getString("dname", deviceName);
    strlcpy(deviceName, s.c_str(), sizeof(deviceName));

    p.end();
}

bool DeviceSettings::save() const {
    Preferences p;
    if (!p.begin(NS, false)) return false;

    p.putUChar("bright",  brightness);
    p.putUChar("volume",  volume);
    p.putUChar("rot",     rotation);
    p.putBool("sleep",    autoSleep);
    p.putULong("idlems",  idleTimeoutMs);
    p.putBool("wifi",     wifiEnabled);
    p.putString("ssid",   String(wifiSsid));
    p.putString("wpass",  String(wifiPass));
    p.putString("dname",  String(deviceName));

    p.end();
    return true;
}

void DeviceSettings::apply() const {
    M5.Display.setRotation(rotation);
    M5.Display.setBrightness(brightness);
    M5.Speaker.setVolume(volume);        // 0..100 on Core2's NS4168 amp
}