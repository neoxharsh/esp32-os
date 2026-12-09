// ---------------------------------------------------------------------------
// AppRegistry - every app's REGISTER_APP macro lands here at static-init time.
// ---------------------------------------------------------------------------
#include "app/AppRegistry.h"
#include <Arduino.h>

AppRegistry& AppRegistry::instance() {
    static AppRegistry r;
    return r;
}

void AppRegistry::add(const AppEntry& e) {
    _apps.push_back(e);
    Serial.printf("[M5FW] registered app: %s v%s\n", e.name, e.version);
}