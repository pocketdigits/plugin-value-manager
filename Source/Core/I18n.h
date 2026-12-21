#pragma once

#include <juce_core/juce_core.h>
#include <atomic>
#include <initializer_list>

/** Einfache Uebersetzung: Der deutsche Originaltext (UTF-8) ist zugleich der Schluessel.
    Fehlt eine Uebersetzung, wird der deutsche Text angezeigt. Platzhalter: %1, %2, ... */
namespace pvm
{

enum class Language { German = 0, English = 1 };

inline std::atomic<int>& languageStorage()
{
    static std::atomic<int> value { 0 };
    return value;
}

inline Language currentLanguage()          { return (Language) languageStorage().load(); }
inline void setLanguage (Language l)       { languageStorage() = (int) l; }
inline bool isEnglish()                    { return currentLanguage() == Language::English; }

/** Einstellung "auto" / "de" / "en" -> Sprache. "auto" folgt der Windows-Anzeigesprache. */
inline Language languageFromSetting (const juce::String& setting)
{
    if (setting == "de") return Language::German;
    if (setting == "en") return Language::English;

    const auto system = juce::SystemStats::getDisplayLanguage().isNotEmpty() ? juce::SystemStats::getDisplayLanguage()
                                                                             : juce::SystemStats::getUserLanguage();
    return system.startsWithIgnoreCase ("de") ? Language::German : Language::English;
}

/** Uebersetzt einen deutschen UTF-8-Text in die aktuelle Sprache. */
juce::String tr (const char* germanUtf8);

/** Wie tr(), ersetzt danach %1, %2, ... durch die Argumente. */
juce::String trf (const char* germanUtf8, std::initializer_list<juce::String> args);

/** Laufzeit-Werte mit deutschem Text (Kategorien, Quellen). Unbekannte Werte bleiben unveraendert. */
juce::String trValue (const juce::String& germanText);
inline juce::String trCategory (const juce::String& germanCategory) { return trValue (germanCategory); }

} // namespace pvm
