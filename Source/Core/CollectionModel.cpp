#include "CollectionModel.h"
#include "TextUtils.h"
#include "BinaryData.h"

#include <map>

namespace pvm
{

namespace
{
    juce::File dataFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("PluginValueManager");
    }

    juce::String csvField (const juce::String& s)
    {
        if (s.containsAnyOf (";,\"\n\r"))
            return "\"" + s.replace ("\"", "\"\"") + "\"";
        return s;
    }

    juce::String csvMoney (double v)
    {
        return v < 0 ? juce::String() : text::formatEditable (v, 2);
    }

    juce::StringArray splitCsvLine (const juce::String& line, juce::juce_wchar delimiter)
    {
        juce::Array<juce::juce_wchar> chars;
        for (auto p = line.getCharPointer(); ! p.isEmpty();)
            chars.add (p.getAndAdvance());

        juce::StringArray fields;
        juce::String current;
        bool quoted = false;

        for (int i = 0; i < chars.size(); ++i)
        {
            const auto c = chars[i];

            if (c == '"')
            {
                if (quoted && i + 1 < chars.size() && chars[i + 1] == '"') { current << "\""; ++i; }
                else quoted = ! quoted;
            }
            else if (c == delimiter && ! quoted)
            {
                fields.add (current.trim());
                current.clear();
            }
            else
            {
                current << juce::String::charToString (c);
            }
        }

        fields.add (current.trim());
        return fields;
    }

    juce::String categoryFromSubCategories (const juce::String& subs, Kind kind)
    {
        static const std::pair<const char*, const char*> map[] = {
            { "Synth", "Synthesizer" }, { "Sampler", "Sampler" }, { "Drum", "Drums" }, { "Piano", "Instrument" },
            { "EQ", "EQ" }, { "Dynamics", "Dynamik" }, { "Reverb", "Reverb" }, { "Delay", "Delay" },
            { "Distortion", "Sättigung" }, { "Modulation", "Modulation" }, { "Mastering", "Mastering" },
            { "Analyzer", "Analyse" }, { "Filter", "Filter" }, { "Pitch Shift", "Pitch/Vocal" },
            { "Spatial", "Stereo/Raum" }, { "Restoration", "Restoration" }, { "Tools", "Tools" } };

        juce::StringArray parts;
        parts.addTokens (subs, "|", {});

        for (auto& [token, category] : map)
            if (parts.contains (token))
                return juce::String::fromUTF8 (category);

        switch (kind)
        {
            case Kind::Instrument: return "Instrument";
            case Kind::Effect:     return "Effekt";
            case Kind::Unknown:    break;
        }
        return "Sonstiges";
    }
}

//==============================================================================
CollectionModel::CollectionModel()
    : juce::Thread ("PVM Plugin Scanner"),
      ledger (dataFolder().getChildFile ("user-data.json"))
{
    ledger.load();
    setLanguage (languageFromSetting (ledger.settings.language));
    updates.onPricesDownloaded = [this] (const juce::String& json) { applyDownloadedPrices (json); };
    reloadDatabase();   // ruft rebuild() auf
    loadCache();
}

CollectionModel::~CollectionModel()
{
    stopThread (5000);
    cancelPendingUpdate();
}

juce::File CollectionModel::getDataFolder() const        { return dataFolder(); }
juce::File CollectionModel::getUserDatabaseFile() const  { return dataFolder().getChildFile ("prices-user.json"); }

juce::File CollectionModel::ensureUserDatabaseFile() const
{
    auto f = getUserDatabaseFile();
    if (! f.existsAsFile())
    {
        f.getParentDirectory().createDirectory();
        f.replaceWithText (R"json({
  "note": "Eigene Preise. Eintraege mit gleicher id ueberschreiben die mitgelieferte Datenbank. Felder: id, vendor, name, aliases, category, kind (instrument/effect), current, original, year, currency (USD/EUR/GBP), free, confidence (high/medium/low)",
  "currency": "EUR",
  "products": [
    { "id": "beispiel-mein-plugin", "vendor": "Beispielhersteller", "name": "Mein Plugin", "aliases": ["Mein Plugin x64"], "category": "Effekt", "kind": "effect", "current": 49, "original": 59, "year": 2021, "currency": "EUR" }
  ]
}
)json");
    }
    return f;
}

juce::File CollectionModel::getFlDatabaseFolder() const
{
    const auto& s = ledger.settings;
    return s.flDatabaseFolder.isNotEmpty() ? juce::File (s.flDatabaseFolder) : PluginScanner::getDefaultFlDatabaseFolder();
}

juce::Array<juce::File> CollectionModel::getScanFolders() const
{
    auto folders = PluginScanner::getDefaultFolders();
    for (auto& f : ledger.settings.customFolders)
        if (juce::File::isAbsolutePath (f) && ! folders.contains (juce::File (f)))
            folders.add (juce::File (f));
    return folders;
}

//==============================================================================
void CollectionModel::setStatus (const juce::String& s)
{
    const juce::ScopedLock sl (statusLock);
    status = s;
}

juce::String CollectionModel::getStatusText() const
{
    const juce::ScopedLock sl (statusLock);
    return status;
}

void CollectionModel::startScan()
{
    if (isScanning())
        return;

    pendingOptions.folders = getScanFolders();
    pendingOptions.useFlDatabase = ledger.settings.useFlDatabase;
    pendingOptions.flDatabaseFolder = getFlDatabaseFolder();

    scanning = true;
    setStatus (tr ("Scan gestartet …"));
    sendChangeMessage();
    startThread (juce::Thread::Priority::low);
}

void CollectionModel::run()
{
    auto result = PluginScanner::scan (pendingOptions,
                                       [this] { return threadShouldExit(); },
                                       [this] (const juce::String& s) { setStatus (s); });

    if (threadShouldExit())
    {
        scanning = false;
        return;
    }

    {
        const juce::ScopedLock sl (resultLock);
        pendingResult = std::move (result);
    }

    resultReady = true;
    triggerAsyncUpdate();
}

void CollectionModel::handleAsyncUpdate()
{
    if (resultReady.exchange (false))
    {
        {
            const juce::ScopedLock sl (resultLock);
            binaries = std::move (pendingResult);
            pendingResult.clear();
        }

        lastScan = juce::Time::getCurrentTime();
        hasData = true;
        scanning = false;
        rebuild();
        saveCache();
        setStatus (trf ("%1 Produkte aus %2 Installationen erkannt", { juce::String (summary.products), juce::String (summary.installations) }));
        sendChangeMessage();
    }
}

//==============================================================================
void CollectionModel::saveCache() const
{
    juce::Array<juce::var> list;
    for (auto& b : binaries)
        list.add (b.toVar());

    auto* root = new juce::DynamicObject();
    root->setProperty ("scanTime", lastScan.toMilliseconds());
    root->setProperty ("binaries", list);

    auto f = dataFolder().getChildFile ("scan-cache.json");
    f.getParentDirectory().createDirectory();
    f.replaceWithText (juce::JSON::toString (juce::var (root), true));
}

void CollectionModel::loadCache()
{
    auto f = dataFolder().getChildFile ("scan-cache.json");
    if (! f.existsAsFile())
        return;

    auto root = juce::JSON::parse (f.loadFileAsString());
    if (auto* list = root.getProperty ("binaries", {}).getArray())
    {
        binaries.clear();
        for (auto& v : *list)
            binaries.push_back (InstalledBinary::fromVar (v));

        lastScan = juce::Time ((juce::int64) root.getProperty ("scanTime", 0));
        hasData = true;
        rebuild();
        setIdleStatus();
    }
}

//==============================================================================
void CollectionModel::reloadDatabase()
{
    database.clear();
    juce::String error;

    // Mitgelieferte Preise oder die zuletzt heruntergeladenen, je nachdem was neuer ist
    auto prices = juce::String::fromUTF8 (BinaryData::prices_json, BinaryData::prices_jsonSize);
    priceRevision = PriceDatabase::validRevision (prices);
    onlinePrices = false;

    const auto onlineFile = dataFolder().getChildFile ("prices-online.json");
    if (onlineFile.existsAsFile())
    {
        const auto online = onlineFile.loadFileAsString();
        const auto revision = PriceDatabase::validRevision (online);
        if (revision > priceRevision)
        {
            prices = online;
            priceRevision = revision;
            onlinePrices = true;
        }
    }

    database.loadFromJson (prices, false, error);

    auto userFile = getUserDatabaseFile();
    if (userFile.existsAsFile())
    {
        if (! database.loadFromJson (userFile.loadFileAsString(), true, error))
            setStatus (trf ("Eigene Preisdatenbank fehlerhaft: %1", { error }));
    }

    rebuild();
    sendChangeMessage();
}

void CollectionModel::applyDownloadedPrices (const juce::String& json)
{
    if (PriceDatabase::validRevision (json) <= priceRevision)
        return;   // unbrauchbar oder nicht neuer

    const auto file = dataFolder().getChildFile ("prices-online.json");
    file.getParentDirectory().createDirectory();
    if (file.replaceWithText (json))
        reloadDatabase();
}

void CollectionModel::settingsChanged()
{
    ledger.save();

    const auto newLanguage = languageFromSetting (ledger.settings.language);
    const bool languageChanged = newLanguage != currentLanguage();
    setLanguage (newLanguage);

    rebuild();
    if (languageChanged && ! isScanning() && hasData)
        setIdleStatus();
    sendChangeMessage();
}

void CollectionModel::refreshTexts()
{
    rebuild();
    if (! isScanning() && hasData)
        setIdleStatus();
    sendChangeMessage();
}

void CollectionModel::setIdleStatus()
{
    setStatus (trf ("Letzter Scan: %1", { lastScan.formatted (isEnglish() ? "%Y-%m-%d %H:%M" : "%d.%m.%Y %H:%M") }));
}

juce::String CollectionModel::baseKeyFor (const InstalledBinary& b) const
{
    auto n = text::stripVendor (text::normalise (b.name), text::normalise (b.vendor));
    if (n.isEmpty())
        n = text::normalise (b.path);
    return "u:" + n;
}

void CollectionModel::resolve (CollectionItem& item) const
{
    const auto& s = ledger.settings;
    item.user = ledger.getRecord (item.key);

    const Product* p = item.productIndex >= 0 ? &database.getProducts()[(size_t) item.productIndex] : nullptr;
    const double rate = p != nullptr ? s.rateFor (p->currency) : 1.0;

    item.freeware = p != nullptr && p->isFree;
    item.confirmOwnership = p != nullptr && p->confirmOwnership;
    item.releaseYear = p != nullptr ? p->releaseYear : 0;

    if (item.user.currentPriceOverride >= 0)               item.currentPrice = item.user.currentPriceOverride;
    else if (p != nullptr && p->currentPrice >= 0)         item.currentPrice = p->currentPrice * rate;
    else                                                    item.currentPrice = -1.0;

    if (item.user.listPriceOverride >= 0)                  item.listPrice = item.user.listPriceOverride;
    else if (p != nullptr && p->originalPrice >= 0)        item.listPrice = p->originalPrice * rate;
    else                                                    item.listPrice = -1.0;

    item.lowConfidencePrice = p != nullptr && p->confidence == "low" && item.user.currentPriceOverride < 0;

    if (p != nullptr && item.kind == Kind::Unknown)
        item.kind = p->kind;

    if (item.user.categoryOverride.isNotEmpty())
        item.category = item.user.categoryOverride;
    else if (p != nullptr && p->category.isNotEmpty())
        item.category = trCategory (p->category);
    else
    {
        juce::String subs;
        for (auto& b : item.binaries)
            if (b.subCategories.isNotEmpty())
                subs = b.subCategories;
        item.category = trCategory (categoryFromSubCategories (subs, item.kind));
    }
}

void CollectionModel::rebuild()
{
    items.clear();
    std::map<juce::String, size_t> index;
    const auto& products = database.getProducts();

    for (auto& b : binaries)
    {
        if (PluginScanner::isHelperFile (b))
            continue;   // auch aus aelteren Scans entfernen

        const bool native = PluginScanner::belongsToFlStudio (b);
        if (native && ! ledger.settings.showFlPlugins)
            continue;

        // eigener Schluesselbereich, damit z. B. ein FL-Plugin nicht mit einem gleichnamigen Fremd-Plugin verschmilzt
        const auto base = native ? "fl:" + text::normalise (b.name) : baseKeyFor (b);
        const auto assigned = ledger.getAssignment (base);

        int productIndex = -1;
        float confidence = 0.0f;

        if (assigned.isNotEmpty() && assigned != "-")
        {
            productIndex = database.indexOf (assigned);
            confidence = 1.0f;
        }

        if (productIndex < 0 && assigned != "-" && ! native)
        {
            auto m = database.findBest (b.name, b.vendor);
            if (m.score >= PriceDatabase::acceptThreshold)
            {
                productIndex = m.index;
                confidence = m.score;
            }
        }

        const auto key = productIndex >= 0 ? "p:" + products[(size_t) productIndex].id : base;
        auto it = index.find (key);

        if (it == index.end())
        {
            CollectionItem item;
            item.key = key;
            item.productIndex = productIndex;
            item.matchConfidence = confidence;
            item.flNative = native && productIndex < 0;

            if (productIndex >= 0)
            {
                item.name = products[(size_t) productIndex].name;
                item.vendor = products[(size_t) productIndex].vendor;
            }
            else
            {
                item.name = b.name;
                item.vendor = b.vendor;
            }

            it = index.emplace (key, items.size()).first;
            items.push_back (std::move (item));
        }

        auto& item = items[it->second];
        item.baseKeys.addIfNotAlreadyThere (base);

        // Duplikate innerhalb eines Produkts: gleicher Pfad oder pfadloser FL-Eintrag im gleichen Format
        bool duplicate = false;
        for (auto& existing : item.binaries)
        {
            const bool samePath = b.path.isNotEmpty() && existing.path.equalsIgnoreCase (b.path)
                               && text::normalise (existing.name) == text::normalise (b.name);
            const bool pathless = existing.format == b.format && (b.path.isEmpty() || existing.path.isEmpty());

            if (samePath || pathless)
            {
                if (existing.path.isEmpty() && b.path.isNotEmpty())
                {
                    existing.path = b.path;
                    existing.source = b.source;
                }
                if (existing.version.isEmpty()) existing.version = b.version;
                duplicate = true;
                break;
            }
        }

        if (! duplicate)
            item.binaries.add (b);

        // Gibt es Instrument- und Effekt-Variante (z. B. Serum + SerumFX), zaehlt das Produkt als Instrument
        if (item.kind == Kind::Unknown || b.kind == Kind::Instrument)  item.kind = b.kind;
        if (item.vendor.isEmpty())       item.vendor = b.vendor;
        if (item.version.isEmpty())      item.version = b.version;
    }

    for (auto& item : items)
        resolve (item);

    summary = ValueEngine::compute (items);
}

//==============================================================================
int CollectionModel::indexOfKey (const juce::String& key) const
{
    for (size_t i = 0; i < items.size(); ++i)
        if (items[i].key == key)
            return (int) i;
    return -1;
}

const CollectionItem* CollectionModel::findItem (const juce::String& key) const
{
    auto i = indexOfKey (key);
    return i >= 0 ? &items[(size_t) i] : nullptr;
}

void CollectionModel::updateRecord (const juce::String& key, const UserRecord& record)
{
    ledger.setRecord (key, record);
    ledger.save();

    auto i = indexOfKey (key);
    if (i >= 0)
        resolve (items[(size_t) i]);

    summary = ValueEngine::compute (items);
    sendChangeMessage();
}

void CollectionModel::setOwnershipForUnset (const juce::StringArray& keys, Ownership ownership)
{
    for (auto& key : keys)
    {
        const auto* item = findItem (key);
        if (item == nullptr || item->effectiveOwnership() != Ownership::Unknown)
            continue;

        auto r = item->user;
        r.ownership = ownership;
        ledger.setRecord (key, r);
    }

    ledger.save();
    rebuild();
    sendChangeMessage();
}

void CollectionModel::assignProduct (const juce::String& itemKey, const juce::String& productId)
{
    const auto* item = findItem (itemKey);
    if (item == nullptr)
        return;

    const auto baseKeys = item->baseKeys;
    const auto oldRecord = ledger.getRecord (itemKey);
    const bool hadRecord = ledger.hasRecord (itemKey);

    for (auto& base : baseKeys)
        ledger.setAssignment (base, productId);

    rebuild();

    // Eingetragene Kaufdaten auf den neuen Schluessel uebertragen
    if (hadRecord && ! baseKeys.isEmpty())
    {
        for (auto& it : items)
        {
            if (! it.baseKeys.contains (baseKeys[0]) || it.key == itemKey)
                continue;

            if (! ledger.hasRecord (it.key))
                ledger.setRecord (it.key, oldRecord);

            if (indexOfKey (itemKey) < 0)
                ledger.removeRecord (itemKey);

            rebuild();
            break;
        }
    }

    ledger.save();
    sendChangeMessage();
}

std::vector<PriceDatabase::Match> CollectionModel::candidatesFor (const juce::String& itemKey, int maxResults) const
{
    const auto* item = findItem (itemKey);
    if (item == nullptr)
        return {};

    // Mit dem Originalnamen der Installation suchen, nicht mit dem zugeordneten Produktnamen
    InstalledBinary b;
    if (! item->binaries.isEmpty())
        b = item->binaries.getFirst();

    auto name = b.name.isNotEmpty() ? b.name : item->name;
    auto vendor = b.vendor.isNotEmpty() ? b.vendor : item->vendor;
    return database.rankCandidates (name, vendor, maxResults);
}

std::vector<PriceDatabase::Match> CollectionModel::searchProducts (const juce::String& query, int maxResults) const
{
    return database.rankCandidates (query, {}, maxResults);
}

//==============================================================================
int CollectionModel::importReceipts (const juce::File& csvFile, juce::String& report)
{
    juce::StringArray lines;
    lines.addLines (csvFile.loadFileAsString());
    lines.removeEmptyStrings (true);

    if (lines.size() < 2)
    {
        report = tr ("Die Datei enthält keine Daten. Erwartet wird eine Kopfzeile und mindestens eine Zeile.");
        return 0;
    }

    const auto header = lines[0];
    const auto semicolons = header.length() - header.removeCharacters (";").length();
    const auto commas = header.length() - header.removeCharacters (",").length();
    const auto tabs = header.length() - header.removeCharacters ("\t").length();
    const juce::juce_wchar delimiter = tabs > semicolons && tabs > commas ? '\t' : (semicolons >= commas ? ';' : ',');

    auto columns = splitCsvLine (header, delimiter);
    for (auto& c : columns)
        c = c.toLowerCase().trim();

    auto findColumn = [&columns] (std::initializer_list<const char*> names)
    {
        for (int i = 0; i < columns.size(); ++i)
            for (auto* n : names)
                if (columns[i].contains (n))
                    return i;
        return -1;
    };

    const int colProduct = findColumn ({ "produkt", "product", "plugin", "artikel", "item", "name" });
    const int colVendor  = findColumn ({ "hersteller", "vendor", "manufacturer", "developer", "marke", "brand" });
    const int colPrice   = findColumn ({ "preis", "price", "betrag", "amount", "paid", "bezahlt", "summe", "total" });
    const int colDate    = findColumn ({ "datum", "date" });
    const int colShop    = findColumn ({ "shop", "haendler", "ndler", "store", "seller", "quelle" });

    if (colProduct < 0 || colPrice < 0)
    {
        report = tr ("Spalten nicht erkannt. Benötigt werden mindestens \"Produkt\" und \"Preis\" in der Kopfzeile.");
        return 0;
    }

    struct Accumulated { double sum = 0; int count = 0; juce::String date, shop; };
    std::map<juce::String, Accumulated> perItem;
    juce::StringArray unmatched;
    int rows = 0;

    for (int li = 1; li < lines.size(); ++li)
    {
        auto f = splitCsvLine (lines[li], delimiter);
        const auto product = f[colProduct];
        const auto vendor = colVendor >= 0 ? f[colVendor] : juce::String();
        double price = 0;

        if (product.isEmpty() || ! text::parsePrice (f[colPrice], price))
            continue;

        ++rows;
        juce::String targetKey;

        auto m = database.findBest (product, vendor);
        if (m.score >= PriceDatabase::acceptThreshold)
        {
            auto key = "p:" + database.getProducts()[(size_t) m.index].id;
            if (indexOfKey (key) >= 0)
                targetKey = key;
        }

        if (targetKey.isEmpty())
        {
            const auto q = text::stripVendor (text::normalise (product), text::normalise (vendor));
            float best = 0.0f;

            for (auto& item : items)
            {
                auto score = juce::jmax (text::similarity (q, text::normalise (item.name)),
                                         text::similarity (text::normalise (product), text::normalise (item.vendor + " " + item.name)));
                if (score > best) { best = score; targetKey = item.key; }
            }

            if (best < 0.86f)
                targetKey.clear();
        }

        if (targetKey.isEmpty())
        {
            unmatched.add (product);
            continue;
        }

        auto& acc = perItem[targetKey];
        acc.sum += price;
        ++acc.count;
        if (colDate >= 0 && f[colDate].isNotEmpty()) acc.date = f[colDate];
        if (colShop >= 0 && f[colShop].isNotEmpty()) acc.shop = f[colShop];
    }

    for (auto& [key, acc] : perItem)
    {
        auto r = ledger.getRecord (key);
        r.purchasePrice = acc.sum;
        r.ownership = acc.sum > 0 ? (r.ownership == Ownership::Bundle ? Ownership::Bundle : Ownership::Purchased) : Ownership::Free;
        if (acc.date.isNotEmpty()) r.purchaseDate = acc.date;
        if (acc.shop.isNotEmpty()) r.shop = acc.shop;
        r.note = acc.count > 1 ? trf ("Import: Summe aus %1 Belegen", { juce::String (acc.count) }) : tr ("Import aus Kaufbeleg");
        ledger.setRecord (key, r);
    }

    ledger.save();
    rebuild();
    sendChangeMessage();

    report = trf ("%1 Belegzeilen gelesen, %2 Plugins aktualisiert.", { juce::String (rows), juce::String ((int) perItem.size()) });
    if (! unmatched.isEmpty())
        report << "\n\n" << trf ("Nicht zugeordnet (%1):", { juce::String (unmatched.size()) }) << "\n" << unmatched.joinIntoString ("\n");

    return (int) perItem.size();
}

bool CollectionModel::exportCsv (const juce::File& target) const
{
    juce::String out;
    // Deutsch: Semikolon + Dezimalkomma (Excel DE), Englisch: Komma + Dezimalpunkt
    const juce::String d = isEnglish() ? "," : ";";
    out << (isEnglish() ? "Plugin,Vendor,Category,Type,Formats,Version,Current price EUR,List price EUR,Paid EUR,Status,Purchase date,Shop,Release year,Matched,Paths"
                        : "Plugin;Hersteller;Kategorie;Typ;Formate;Version;Neupreis EUR;Listenpreis EUR;Kaufpreis EUR;Status;Kaufdatum;Shop;Erscheinungsjahr;Zugeordnet;Pfade")
        << "\r\n";

    for (auto& item : items)
    {
        juce::StringArray paths;
        for (auto& b : item.binaries)
            if (b.path.isNotEmpty())
                paths.add (b.path);

        out << csvField (item.name) << d << csvField (item.vendor) << d << csvField (item.category) << d
            << kindName (item.kind) << d << csvField (item.formatsString()) << d << csvField (item.version) << d
            << csvMoney (item.currentPrice) << d << csvMoney (item.listPrice) << d << csvMoney (item.user.purchasePrice) << d
            << ownershipName (item.effectiveOwnership()) << d << csvField (item.user.purchaseDate) << d << csvField (item.user.shop) << d
            << (item.releaseYear > 0 ? juce::String (item.releaseYear) : juce::String()) << d
            << (item.productIndex >= 0 ? tr ("ja") : tr ("nein")) << d << csvField (paths.joinIntoString (" | ")) << "\r\n";
    }

    // UTF-8 mit BOM, damit Excel Umlaute korrekt anzeigt
    juce::MemoryOutputStream mo;
    mo.writeByte ((char) 0xEF); mo.writeByte ((char) 0xBB); mo.writeByte ((char) 0xBF);
    mo << out;
    return target.replaceWithData (mo.getData(), mo.getDataSize());
}

} // namespace pvm
