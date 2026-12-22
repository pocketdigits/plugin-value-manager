#pragma once

#include <juce_events/juce_events.h>
#include "PluginScanner.h"
#include "PriceDatabase.h"
#include "UserLedger.h"
#include "UpdateChecker.h"
#include "ValueEngine.h"
#include <atomic>

namespace pvm
{

/** Zentrales Datenmodell. Wird ueber juce::SharedResourcePointer von allen
    Plugin-Instanzen im selben Prozess gemeinsam genutzt (nur ein Scan, eine Datei).

    Alle oeffentlichen Methoden ausser isScanning()/getStatusText() nur vom Message-Thread aufrufen. */
class CollectionModel : public juce::ChangeBroadcaster,
                        private juce::Thread,
                        private juce::AsyncUpdater
{
public:
    CollectionModel();
    ~CollectionModel() override;

    //== Scan ======================================================================
    void startScan();
    bool isScanning() const noexcept { return scanning.load(); }
    bool hasScanData() const noexcept { return hasData; }
    juce::String getStatusText() const;
    juce::Time getLastScanTime() const noexcept { return lastScan; }

    //== Daten =====================================================================
    const std::vector<CollectionItem>& getItems() const noexcept { return items; }
    const Summary& getSummary() const noexcept { return summary; }
    const PriceDatabase& getDatabase() const noexcept { return database; }
    int indexOfKey (const juce::String& key) const;
    const CollectionItem* findItem (const juce::String& key) const;

    //== Bearbeitung ===============================================================
    void updateRecord (const juce::String& key, const UserRecord& record);
    /** Setzt den Status fuer mehrere Produkte. Bereits gesetzte Status bleiben unveraendert. */
    void setOwnershipForUnset (const juce::StringArray& keys, Ownership ownership);
    /** productId: Produkt-ID, "" = automatische Zuordnung, "-" = bewusst keine Zuordnung */
    void assignProduct (const juce::String& itemKey, const juce::String& productId);
    std::vector<PriceDatabase::Match> candidatesFor (const juce::String& itemKey, int maxResults) const;
    std::vector<PriceDatabase::Match> searchProducts (const juce::String& query, int maxResults) const;

    //== Einstellungen & Dateien ===================================================
    Settings& getSettings() noexcept { return ledger.settings; }
    void settingsChanged();          ///< speichert, uebernimmt die Sprache und berechnet neu (ohne Scan)
    void refreshTexts();             ///< nach Sprachwechsel: Kategorien und Status neu erzeugen
    void saveSettings() { ledger.save(); }
    UpdateChecker& getUpdates() noexcept { return updates; }
    void reloadDatabase();
    bool usesOnlinePrices() const noexcept { return onlinePrices; }
    juce::File getDataFolder() const;
    juce::File getUserDatabaseFile() const;
    juce::File ensureUserDatabaseFile() const;
    juce::Array<juce::File> getScanFolders() const;
    juce::File getFlDatabaseFolder() const;

    int importReceipts (const juce::File& csvFile, juce::String& report);
    bool exportCsv (const juce::File& target) const;

private:
    void run() override;
    void handleAsyncUpdate() override;

    void rebuild();
    void resolve (CollectionItem& item) const;
    juce::String baseKeyFor (const InstalledBinary& b) const;
    void saveCache() const;
    void loadCache();
    void setStatus (const juce::String& s);
    void setIdleStatus();

    UserLedger ledger;
    void applyDownloadedPrices (const juce::String& json);
    juce::int64 priceRevision = 0;
    bool onlinePrices = false;
    UpdateChecker updates { ledger.settings, [this] { ledger.save(); } };
    PriceDatabase database;

    std::vector<InstalledBinary> binaries;
    std::vector<CollectionItem> items;
    Summary summary;
    juce::Time lastScan;
    bool hasData = false;

    std::atomic<bool> scanning { false };
    std::atomic<bool> resultReady { false };
    juce::CriticalSection resultLock;
    std::vector<InstalledBinary> pendingResult;
    ScanOptions pendingOptions;

    mutable juce::CriticalSection statusLock;
    juce::String status;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CollectionModel)
};

} // namespace pvm
