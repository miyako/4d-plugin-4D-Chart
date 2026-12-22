// SDK adapter helpers: parameter marshalling, Unicode conversion, pictures and area access.
// No chart semantics live here.
#pragma once

#include "4DPluginAPI.h"

#include "core/Api.h"

#include <functional>
#include <string>
#include <vector>

namespace ct::plugin {

// --- Unicode -----------------------------------------------------------------------------------
std::string utf8(const PA_Unichar* s, PA_long32 length);
std::u16string utf16(const std::string& s);

// --- Parameters (1-based) ------------------------------------------------------------------------
inline int32_t argL(PA_PluginParameters p, short i) { return PA_GetLongParameter(p, i); }
inline double argR(PA_PluginParameters p, short i) { return PA_GetDoubleParameter(p, i); }
std::string argT(PA_PluginParameters p, short i);
double argDate(PA_PluginParameters p, short i);  // day number, 0 for a null date

inline void outL(PA_PluginParameters p, short i, int32_t v) { PA_SetLongParameter(p, i, v); }
inline void outR(PA_PluginParameters p, short i, double v) { PA_SetDoubleParameter(p, i, v); }
void outT(PA_PluginParameters p, short i, const std::string& v);
void outDate(PA_PluginParameters p, short i, double day);
void returnT(PA_PluginParameters p, const std::string& v);

// Arrays
struct ArrayValues {
    enum class Kind { None, Text, Number, Date, Boolean } kind = Kind::None;
    std::vector<std::string> text;
    std::vector<double> numbers;  // numbers, booleans (0/1) or day numbers
    size_t size() const { return kind == Kind::Text ? text.size() : numbers.size(); }
};
bool argArray(PA_PluginParameters p, short i, ArrayValues& out);
void outIntegerArray(PA_PluginParameters p, short i, const std::vector<int32_t>& values);

// Pictures
bool pictureBytes(PA_Picture picture, std::vector<uint8_t>& out);
PA_Picture makePicture(const std::vector<uint8_t>& bytes);

// --- Errors ----------------------------------------------------------------------------------------
int32_t currentProcess();
void reportError(int32_t code);

// The thread that initialized the plugin: the main process runs on it, and the other processes,
// cooperative ones included, each on a thread of their own.
void markMainThread();
bool onMainThread();
// Whether the current process is cooperative, so that dialogs, records and other commands that
// are not thread-safe may be used. False in a preemptive process.
bool inCooperativeProcess();
// Runs fn on the main thread and waits for it: the system's own dialogs and printing need it.
// Returns false if 4D did not run it. Call from cooperative processes only, with no lock held.
bool runOnMainThread(const std::function<void()>& fn);
// Reads 4D's current language (Get database localization, thread-safe) once, for the interface
// strings. Cheap after the first call.
void resolveLanguage();
void setErrorMethod(const std::string& method);
void setEventMethod(const std::string& method);
std::string eventMethod();

// Calls a project method with longint parameters (in the current process). Returns false if
// the method does not exist.
bool callMethod(const std::string& name, const std::vector<int32_t>& args);

// --- Area access ---------------------------------------------------------------------------------
// Runs fn with the area locked; reports error 1 when the area does not exist.
// Returns the code returned by fn (or kErrArea).
int32_t withArea(int32_t id, const std::function<int32_t(api::Area&)>& fn);
int32_t withDocument(int32_t id, const std::function<int32_t(Document&)>& fn);  // -1 = default area

}  // namespace ct::plugin
