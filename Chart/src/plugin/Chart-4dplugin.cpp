// 4D Chart plugin entry point. The SDK adapter stays thin: lifecycle and dispatch only.
#include "4DPluginAPI.h"

#include "Commands.h"
#include "Plugin.h"

void PluginMain(PA_long32 selector, PA_PluginParameters params) {
    try {
        switch (selector) {
            case kInitPlugin:
            case kServerInitPlugin:
                ct::plugin::markMainThread();
                return;
            case kDeinitPlugin:
            case kServerDeinitPlugin:
                ct::plugin::pluginDeinit();
                return;
            case kCloseProcess:
                ct::plugin::processClosed(PA_GetCurrentProcessNumber());
                return;
            case 1:
                ct::plugin::resolveLanguage();
                ct::plugin::areaEvent(params);
                return;
            default:
                ct::plugin::resolveLanguage();
                ct::plugin::dispatchCommand(selector, params);
                return;
        }
    } catch (...) {
        // Never let a C++ exception cross into the 4D runtime.
    }
}
