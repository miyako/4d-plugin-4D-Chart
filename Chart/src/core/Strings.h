// Interface strings in English, Japanese, French, German and Spanish (resources/strings/*.json,
// embedded at build time). Read-only after first use, so safe from any thread.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ct {
class Document;
}

namespace ct::i18n {

// Languages, numbered as the values of the area property below.
enum : int32_t { kFollow4D = 0, kEnglish = 1, kJapanese = 2, kFrench = 3, kGerman = 4, kSpanish = 5 };
constexpr int32_t kLanguageCount = 5;

// CT SET AREA PROPERTY(area; 100; language): the interface language of an area (0 follows 4D).
// An extension: the 2004 reference defines properties 0 and 1 only. Area -1 sets it for the areas
// created afterwards, as for the other properties.
constexpr int32_t kLanguageProperty = 100;

const char* code(int32_t lang);             // "en", "ja", "fr", "de", "es"
int32_t fromCode(const std::string& code);  // "ja", "fr-FR", "de_CH"...; anything else is English

// The language 4D reports (Get database localization), set by the plugin layer.
void set4DLanguage(int32_t lang);
int32_t language4D();
// An area's language: its property if set, otherwise 4D's.
int32_t languageFor(const Document& doc);

bool has(const std::string& key);
// The text for `key` in `lang`, falling back to English, then to the key itself.
std::string tr(const std::string& key, int32_t lang);
// Same, with "{name}" replaced by `value`.
std::string tr(const std::string& key, int32_t lang, const std::string& name, const std::string& value);

std::vector<std::string> keys(int32_t lang);
std::string text(const std::string& key, int32_t lang);  // the entry itself, empty when missing

}  // namespace ct::i18n
