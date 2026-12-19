#include "Strings.h"

#include "Document.h"
#include "Json.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <map>
#include <mutex>

namespace ct::i18n {

namespace {

// One JSON object per language, in kEnglish..kSpanish order.
const char* const kData[kLanguageCount] = {
#include "StringsData.inc"
};

using Table = std::map<std::string, std::string>;

const std::vector<Table>& tables() {
    static std::vector<Table> all;
    static std::once_flag once;
    std::call_once(once, [] {
        all.resize(kLanguageCount);
        for (int i = 0; i < kLanguageCount; ++i) {
            json::Value v;
            if (!json::Value::parse(kData[i], v)) continue;
            for (const auto& [k, x] : v.members()) all[size_t(i)][k] = x.asString();
        }
    });
    return all;
}

std::atomic<int32_t> g4D{kEnglish};

int32_t valid(int32_t lang) { return lang >= kEnglish && lang <= kSpanish ? lang : kEnglish; }

}  // namespace

const char* code(int32_t lang) {
    static const char* const codes[] = {"en", "ja", "fr", "de", "es"};
    return codes[valid(lang) - 1];
}

int32_t fromCode(const std::string& c) {
    std::string base;
    for (char ch : c) {
        if (ch == '-' || ch == '_') break;
        base += char(std::tolower(static_cast<unsigned char>(ch)));
    }
    for (int32_t lang = kEnglish; lang <= kSpanish; ++lang)
        if (base == code(lang)) return lang;
    return kEnglish;
}

void set4DLanguage(int32_t lang) { g4D = valid(lang); }
int32_t language4D() { return g4D; }

int32_t languageFor(const Document& doc) {
    auto it = doc.settings.areaProperties.find(kLanguageProperty);
    if (it != doc.settings.areaProperties.end() && it->second >= kEnglish && it->second <= kSpanish) return it->second;
    return g4D;
}

bool has(const std::string& key) { return tables()[0].count(key) != 0; }

std::string text(const std::string& key, int32_t lang) {
    const Table& t = tables()[size_t(valid(lang) - 1)];
    auto it = t.find(key);
    return it == t.end() ? std::string() : it->second;
}

std::string tr(const std::string& key, int32_t lang) {
    std::string s = text(key, lang);
    if (s.empty()) s = text(key, kEnglish);
    return s.empty() ? key : s;
}

std::string tr(const std::string& key, int32_t lang, const std::string& name, const std::string& value) {
    std::string s = tr(key, lang), token = "{" + name + "}";
    for (size_t at = s.find(token); at != std::string::npos; at = s.find(token, at + value.size()))
        s.replace(at, token.size(), value);
    return s;
}

std::vector<std::string> keys(int32_t lang) {
    std::vector<std::string> out;
    for (const auto& [k, v] : tables()[size_t(valid(lang) - 1)]) out.push_back(k);
    return out;
}

}  // namespace ct::i18n
