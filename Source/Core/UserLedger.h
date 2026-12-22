#pragma once

#include "Types.h"
#include <map>

namespace pvm
{

struct Settings
{
    juce::StringArray customFolders;
    bool useFlDatabase = true;
    bool showFlPlugins = false;        ///< in FL Studio enthaltene Plugins anzeigen
    juce::String flDatabaseFolder;     ///< leer = automatisch erkennen
    double usdToEur = 0.90;
    double gbpToEur = 1.17;
    juce::String language { "auto" };  ///< "auto" (Systemsprache), "de" oder "en"

    bool checkForUpdates = true;
    juce::int64 lastUpdateCheck = 0;   ///< Millisekunden seit 1970, letzte erfolgreiche Pruefung
    juce::String latestVersion;        ///< neueste bekannte Version auf GitHub
    juce::String dismissedVersion;     ///< Hinweis fuer diese Version ausgeblendet

    double rateFor (const juce::String& currency) const
    {
        if (currency == "USD") return usdToEur;
        if (currency == "GBP") return gbpToEur;
        return 1.0; // EUR oder unbekannt
    }
};

/** Speichert Kaufpreise, Zuordnungen und Einstellungen dauerhaft in einer JSON-Datei
    (unabhaengig vom FL-Studio-Projekt). Nur vom Message-Thread aus verwenden. */
class UserLedger
{
public:
    explicit UserLedger (juce::File storageFile);

    void load();
    bool save() const;

    Settings settings;

    UserRecord getRecord (const juce::String& key) const;
    bool hasRecord (const juce::String& key) const;
    void setRecord (const juce::String& key, const UserRecord& record);
    void removeRecord (const juce::String& key);

    /** Manuelle Produktzuordnung einer Installation: "" = automatisch, "-" = bewusst keine. */
    juce::String getAssignment (const juce::String& baseKey) const;
    void setAssignment (const juce::String& baseKey, const juce::String& productId);

    juce::File getFile() const { return file; }

private:
    juce::File file;
    std::map<juce::String, UserRecord> records;
    std::map<juce::String, juce::String> assignments;
};

} // namespace pvm
