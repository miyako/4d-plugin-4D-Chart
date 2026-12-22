#include "Plugin.h"

#include "core/Format.h"
#include "core/Strings.h"

#include <atomic>
#include <cstring>
#include <mutex>
#include <thread>

namespace ct::plugin {

std::string utf8(const PA_Unichar* s, PA_long32 length) {
    std::string out;
    if (!s) return out;
    out.reserve(size_t(length));
    for (PA_long32 i = 0; i < length; ++i) {
        uint32_t c = s[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < length && s[i + 1] >= 0xDC00 && s[i + 1] < 0xE000) {
            c = 0x10000 + ((c - 0xD800) << 10) + (uint32_t(s[i + 1]) - 0xDC00);
            ++i;
        }
        if (c < 0x80) out += char(c);
        else if (c < 0x800) { out += char(0xC0 | (c >> 6)); out += char(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { out += char(0xE0 | (c >> 12)); out += char(0x80 | ((c >> 6) & 0x3F)); out += char(0x80 | (c & 0x3F)); }
        else { out += char(0xF0 | (c >> 18)); out += char(0x80 | ((c >> 12) & 0x3F)); out += char(0x80 | ((c >> 6) & 0x3F)); out += char(0x80 | (c & 0x3F)); }
    }
    return out;
}

std::u16string utf16(const std::string& s) {
    std::u16string out;
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = (unsigned char)s[i];
        uint32_t cp;
        size_t n;
        if (c < 0x80) { cp = c; n = 1; }
        else if ((c >> 5) == 6) { cp = c & 0x1F; n = 2; }
        else if ((c >> 4) == 14) { cp = c & 0x0F; n = 3; }
        else if ((c >> 3) == 30) { cp = c & 0x07; n = 4; }
        else { cp = 0xFFFD; n = 1; }
        for (size_t k = 1; k < n && i + k < s.size(); ++k) cp = (cp << 6) | (uint32_t(s[i + k]) & 0x3F);
        i += n;
        if (cp >= 0x10000) {
            cp -= 0x10000;
            out += char16_t(0xD800 + (cp >> 10));
            out += char16_t(0xDC00 + (cp & 0x3FF));
        } else {
            out += char16_t(cp);
        }
    }
    return out;
}

std::string argT(PA_PluginParameters p, short i) {
    PA_Unistring* u = PA_GetStringParameter(p, i);
    if (!u) return {};
    return utf8(PA_GetUnistring(u), PA_GetUnistringLength(u));
}

double argDate(PA_PluginParameters p, short i) {
    short d = 0, m = 0, y = 0;
    PA_GetDateParameter(p, i, &d, &m, &y);
    if (d == 0 && m == 0 && y == 0) return 0;
    return double(dayNumber(y, m, d));
}

void outT(PA_PluginParameters p, short i, const std::string& v) {
    std::u16string s = utf16(v);
    PA_Unistring* u = PA_GetStringParameter(p, i);
    if (u) PA_SetUnistring(u, reinterpret_cast<PA_Unichar*>(const_cast<char16_t*>(s.c_str())));
}

void outDate(PA_PluginParameters p, short i, double day) {
    if (day <= 0) {
        PA_SetDateParameter(p, i, 0, 0, 0);
        return;
    }
    int32_t y, m, d;
    dayToDate(int64_t(day), y, m, d);
    PA_SetDateParameter(p, i, short(d), short(m), short(y));
}

void returnT(PA_PluginParameters p, const std::string& v) {
    std::u16string s = utf16(v);
    PA_ReturnString(p, reinterpret_cast<PA_Unichar*>(const_cast<char16_t*>(s.c_str())));
}

bool argArray(PA_PluginParameters p, short i, ArrayValues& out) {
    PA_Variable v = PA_GetVariableParameter(p, i);
    PA_VariableKind kind = PA_GetVariableKind(v);
    PA_long32 n = PA_GetArrayNbElements(v);
    if (n < 0) n = 0;
    switch (kind) {
        case eVK_ArrayUnicode:
            out.kind = ArrayValues::Kind::Text;
            for (PA_long32 k = 1; k <= n; ++k) {
                PA_Unistring u = PA_GetStringInArray(v, k);
                out.text.push_back(utf8(PA_GetUnistring(&u), PA_GetUnistringLength(&u)));
            }
            return true;
        case eVK_ArrayReal:
            out.kind = ArrayValues::Kind::Number;
            for (PA_long32 k = 1; k <= n; ++k) out.numbers.push_back(PA_GetRealInArray(v, k));
            return true;
        case eVK_ArrayLongint:
            out.kind = ArrayValues::Kind::Number;
            for (PA_long32 k = 1; k <= n; ++k) out.numbers.push_back(PA_GetLongintInArray(v, k));
            return true;
        case eVK_ArrayInteger:
            out.kind = ArrayValues::Kind::Number;
            for (PA_long32 k = 1; k <= n; ++k) out.numbers.push_back(PA_GetIntegerInArray(v, k));
            return true;
        case eVK_ArrayTime:
            out.kind = ArrayValues::Kind::Number;
            for (PA_long32 k = 1; k <= n; ++k) out.numbers.push_back(PA_GetTimeInArray(v, k) / 1000.0);
            return true;
        case eVK_ArrayBoolean:
            out.kind = ArrayValues::Kind::Boolean;
            for (PA_long32 k = 1; k <= n; ++k) out.numbers.push_back(PA_GetBooleanInArray(v, k) ? 1 : 0);
            return true;
        case eVK_ArrayDate:
            out.kind = ArrayValues::Kind::Date;
            for (PA_long32 k = 1; k <= n; ++k) {
                short d = 0, m = 0, y = 0;
                PA_GetDateInArray(v, k, &d, &m, &y);
                out.numbers.push_back((d || m || y) ? double(dayNumber(y, m, d)) : 0.0);
            }
            return true;
        default:
            return false;
    }
}

void outIntegerArray(PA_PluginParameters p, short i, const std::vector<int32_t>& values) {
    PA_Variable v = PA_GetVariableParameter(p, i);
    PA_VariableKind kind = PA_GetVariableKind(v);
    if (kind != eVK_ArrayInteger && kind != eVK_ArrayLongint && kind != eVK_ArrayReal) {
        v = PA_CreateVariable(eVK_ArrayLongint);
        kind = eVK_ArrayLongint;
    }
    PA_ResizeArray(&v, PA_long32(values.size()));
    for (size_t k = 0; k < values.size(); ++k) {
        if (kind == eVK_ArrayInteger) PA_SetIntegerInArray(v, PA_long32(k + 1), short(values[k]));
        else if (kind == eVK_ArrayReal) PA_SetRealInArray(v, PA_long32(k + 1), values[k]);
        else PA_SetLongintInArray(v, PA_long32(k + 1), values[k]);
    }
    PA_SetVariableParameter(p, i, v, 0);
}

static bool startsWith(const std::string& s, const char* prefix) { return s.rfind(prefix, 0) == 0; }

static bool readRepresentation(PA_Picture picture, PA_long32 index, std::vector<uint8_t>& out) {
    PA_Handle h = PA_NewHandle(0);
    PA_Unistring type = PA_GetPictureData(picture, index, h);
    bool ok = PA_GetLastError() == eER_NoErr;
    if (ok) {
        PA_long32 size = PA_GetHandleSize(h);
        if (size > 0) {
            char* data = PA_LockHandle(h);
            out.assign(reinterpret_cast<uint8_t*>(data), reinterpret_cast<uint8_t*>(data) + size);
            PA_UnlockHandle(h);
        } else {
            ok = false;
        }
    }
    PA_DisposeUnistring(&type);
    PA_DisposeHandle(h);
    return ok;
}

bool pictureBytes(PA_Picture picture, std::vector<uint8_t>& out) {
    out.clear();
    if (!picture) return false;
    PA_long32 best = 0;
    for (PA_long32 index = 1; index < 64; ++index) {
        PA_Unistring u = PA_GetPictureData(picture, index, nullptr);
        if (PA_GetLastError() != eER_NoErr) break;
        std::string type = utf8(PA_GetUnistring(&u), PA_GetUnistringLength(&u));
        PA_DisposeUnistring(&u);
        if (startsWith(type, ".png")) {
            best = index;
            break;
        }
        if (startsWith(type, ".jpg") || startsWith(type, ".jpeg")) best = index;
        if (startsWith(type, ".svg") && !best) best = -index;
    }
    if (best > 0) return readRepresentation(picture, best, out);
    if (best < 0 && readRepresentation(picture, -best, out)) return true;  // SVG (may carry a document)
    // Convert any other representation to PNG with CONVERT PICTURE (command 1002).
    PA_Variable args[2];
    args[0] = PA_CreateVariable(eVK_Picture);
    PA_SetPictureVariable(&args[0], PA_DuplicatePicture(picture, 0));
    std::u16string codec = utf16(".png");
    PA_Unistring u = PA_CreateUnistring(reinterpret_cast<PA_Unichar*>(const_cast<char16_t*>(codec.c_str())));
    args[1] = PA_CreateVariable(eVK_Unistring);
    PA_SetStringVariable(&args[1], &u);
    PA_Variable result = PA_ExecuteCommandByID(1002, args, 2);
    PA_ClearVariable(&result);
    bool ok = false;
    PA_Picture converted = PA_GetPictureVariable(args[0]);
    if (converted) {
        for (PA_long32 index = 1; index < 16 && !ok; ++index) {
            PA_Unistring t = PA_GetPictureData(converted, index, nullptr);
            if (PA_GetLastError() != eER_NoErr) break;
            std::string type = utf8(PA_GetUnistring(&t), PA_GetUnistringLength(&t));
            PA_DisposeUnistring(&t);
            if (startsWith(type, ".png")) ok = readRepresentation(converted, index, out);
        }
    }
    PA_ClearVariable(&args[0]);
    PA_ClearVariable(&args[1]);
    PA_DisposeUnistring(&u);
    return ok;
}

PA_Picture makePicture(const std::vector<uint8_t>& bytes) {
    if (bytes.empty()) return nullptr;
    return PA_CreatePicture(const_cast<uint8_t*>(bytes.data()), PA_long32(bytes.size()));
}

// --- Errors -------------------------------------------------------------------------------------

namespace {
std::mutex gMethodMutex;
std::string gErrorMethod, gEventMethod;
thread_local bool gInErrorMethod = false;
}  // namespace

int32_t currentProcess() { return PA_GetCurrentProcessNumber(); }

void setErrorMethod(const std::string& m) {
    std::lock_guard<std::mutex> lock(gMethodMutex);
    gErrorMethod = m;
}

void setEventMethod(const std::string& m) {
    std::lock_guard<std::mutex> lock(gMethodMutex);
    gEventMethod = m;
}

std::string eventMethod() {
    std::lock_guard<std::mutex> lock(gMethodMutex);
    return gEventMethod;
}

bool callMethod(const std::string& name, const std::vector<int32_t>& args) {
    if (name.empty()) return false;
    std::u16string n = utf16(name);
    PA_long32 id = PA_GetMethodID(reinterpret_cast<PA_Unichar*>(const_cast<char16_t*>(n.c_str())));
    if (id <= 0) return false;
    std::vector<PA_Variable> params(args.size());
    for (size_t k = 0; k < args.size(); ++k) {
        params[k] = PA_CreateVariable(eVK_Longint);
        PA_SetLongintVariable(&params[k], args[k]);
    }
    PA_Variable result = PA_ExecuteMethodByID(id, params.empty() ? nullptr : params.data(), short(params.size()));
    PA_ClearVariable(&result);
    for (auto& v : params) PA_ClearVariable(&v);
    return true;
}

namespace {
std::thread::id gMainThread;
}

void markMainThread() { gMainThread = std::this_thread::get_id(); }
bool onMainThread() { return std::this_thread::get_id() == gMainThread; }

bool inCooperativeProcess() {
    if (onMainThread()) return true;
    constexpr PA_long32 kProcessInfo = 1843;  // thread-safe
    PA_Variable arg = PA_CreateVariable(eVK_Longint);
    PA_SetLongintVariable(&arg, currentProcess());
    PA_Variable result = PA_ExecuteCommandByID(kProcessInfo, &arg, 1);
    bool cooperative = false;  // unknown: refuse, as for a preemptive process
    if (PA_GetVariableKind(result) == eVK_Object) {
        PA_ObjectRef info = PA_GetObjectVariable(result);
        PA_Unistring key = PA_CreateUnistring(reinterpret_cast<PA_Unichar*>(const_cast<char16_t*>(u"preemptive")));
        if (info) {
            // Not PA_HasObjectProperty: it passes 4D uninitialized variables, which can crash.
            PA_Variable preemptive = PA_GetObjectProperty(info, &key);
            if (PA_GetLastError() == eER_NoErr && PA_GetVariableKind(preemptive) == eVK_Boolean)
                cooperative = !PA_GetBooleanVariable(preemptive);
        }
        PA_DisposeUnistring(&key);
    }
    PA_ClearVariable(&result);
    PA_ClearVariable(&arg);
    return cooperative;
}

bool runOnMainThread(const std::function<void()>& fn) {
    if (onMainThread()) {
        fn();
        return true;
    }
    struct Call {
        const std::function<void()>& fn;
        bool ran;
    } call{fn, false};
    PA_RunInMainProcess(
        [](void* p) {
            auto* c = static_cast<Call*>(p);
            try {
                c->fn();
                c->ran = true;
            } catch (...) {
                // 4D called this: an exception must not cross it.
            }
        },
        &call);
    return call.ran;
}

void resolveLanguage() {
    static std::atomic<bool> done{false};
    if (done.exchange(true)) return;
    constexpr PA_long32 kGetDatabaseLocalization = 1009;
    constexpr PA_long32 kCurrentLocalization = 1;
    PA_Variable arg = PA_CreateVariable(eVK_Longint);
    PA_SetLongintVariable(&arg, kCurrentLocalization);
    PA_Variable result = PA_ExecuteCommandByID(kGetDatabaseLocalization, &arg, 1);
    if (PA_GetVariableKind(result) == eVK_Unistring) {
        PA_Unistring u = PA_GetStringVariable(result);
        i18n::set4DLanguage(i18n::fromCode(utf8(PA_GetUnistring(&u), PA_GetUnistringLength(&u))));
    }
    PA_ClearVariable(&result);
    PA_ClearVariable(&arg);
}

void reportError(int32_t code) {
    api::setError(currentProcess(), code);
    if (code == 0 || gInErrorMethod) return;
    std::string method;
    {
        std::lock_guard<std::mutex> lock(gMethodMutex);
        method = gErrorMethod;
    }
    if (method.empty()) return;
    gInErrorMethod = true;
    callMethod(method, {code});
    gInErrorMethod = false;
}

// --- Areas -----------------------------------------------------------------------------------------

int32_t withArea(int32_t id, const std::function<int32_t(api::Area&)>& fn) {
    std::shared_ptr<api::Area> area = api::Registry::shared().get(id);
    if (!area) return kErrArea;
    std::lock_guard<std::mutex> lock(area->mutex);
    return fn(*area);
}

int32_t withDocument(int32_t id, const std::function<int32_t(Document&)>& fn) {
    if (id == -1) {
        int32_t result = kOK;
        api::Registry::shared().updateDefaults([&](Document& d) { result = fn(d); });
        return result;
    }
    return withArea(id, [&](api::Area& a) { return fn(a.doc); });
}

}  // namespace ct::plugin
