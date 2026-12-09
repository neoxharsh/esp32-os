#include <M5Unified.h>
#include <app/Framework.h>

// ---------------------------------------------------------------------------
// Entry point: the framework owns everything. To add an app, drop a .cpp in
// apps/ with a class deriving from App and a REGISTER_APP(MyApp) line - it
// appears in the launcher menu automatically.
// ---------------------------------------------------------------------------
extern void settingsMenu();   // Builtins.cpp (referenced by Framework)

void setup() {
    Serial.begin(115200);
    Framework::instance().begin();
}

void loop() {
    Framework::instance().run();   // never returns
}