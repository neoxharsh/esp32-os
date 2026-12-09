#pragma once
#include <Arduino.h>
#include <vector>
#include "App.h"

// ---------------------------------------------------------------------------
// DeviceSettings: base settings shared by the whole device, editable from the
// launcher's "Settings" menu and persisted to NVS.
// ---------------------------------------------------------------------------
struct DeviceSettings {
    uint8_t  brightness    = 180;     // 0..255 LCD backlight
    uint8_t  volume        = 60;      // 0..100 speaker volume
    uint8_t  rotation      = 1;       // 0..3 screen rotation
    bool     autoSleep     = true;    // dim + light sleep after idleTimeoutMs
    uint32_t idleTimeoutMs = 30000;
    bool     wifiEnabled   = false;
    char     wifiSsid[33]  = "";
    char     wifiPass[65]  = "";
    char     deviceName[24]= "M5Core2";

    void load();                    // read from NVS (or defaults)
    bool save() const;              // write to NVS
    void apply() const;             // push hardware-relevant values to HW
};

// One row of the launcher menu.
struct AppEntry {
    const char* name;               // display name
    const char* version;
    App*        (*create)();        // factory - framework owns the instance
};

// Registry filled by each app's REGISTER_APP macro at static-init time.
class AppRegistry {
public:
    static AppRegistry& instance();
    void add(const AppEntry& e);
    const std::vector<AppEntry>& all() const { return _apps; }
private:
    std::vector<AppEntry> _apps;
};

// Put this in a .cpp file of your app (after the class definition):
//   REGISTER_APP(MyClockApp)
#define REGISTER_APP(CLASS)                                                  \
    static App* CLASS##_create() { return new CLASS(); }                     \
    static const AppEntry CLASS##_entry =                                   \
        { #CLASS, "1.0", &CLASS##_create };                                 \
    struct CLASS##_Registrar {                                              \
        CLASS##_Registrar() { AppRegistry::instance().add(CLASS##_entry); } \
    } static CLASS##_registrar;