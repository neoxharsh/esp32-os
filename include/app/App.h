#pragma once
#include <Arduino.h>

class AppContext;

// ---------------------------------------------------------------------------
// Base class every app derives from. Override name() and whatever lifecycle
// hooks you need, then put one REGISTER_APP(YourClass) line at the bottom of
// the .cpp - the launcher picks it up automatically.
// ---------------------------------------------------------------------------
class App {
public:
    virtual ~App() = default;

    // identity (shown in the launcher menu)
    virtual const char* name()     const = 0;              // "Clock"
    virtual const char* version()  const { return "1.0"; }
    virtual const char* author()   const { return ""; }

    // lifecycle - override what you need
    virtual void setup(AppContext& ctx) { (void)ctx; }   // on launch
    virtual void loop(AppContext& ctx)  { (void)ctx; }   // every frame
    virtual void pause()  {}                             // reserved
    virtual void resume() {}                             // reserved
    virtual void stop()   {}                             // before unload

    // set/cleared by the framework
    bool running = false;
};