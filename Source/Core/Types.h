#pragma once

#include <juce_core/juce_core.h>
#include "I18n.h"

namespace pvm
{

enum class Format { VST2, VST3, CLAP, Native };   // Native = in FL Studio enthalten
enum class Kind { Unknown, Instrument, Effect };
enum class Ownership { Unknown = 0, Purchased, Bundle, Free, Trial };

inline juce::String formatName (Format f)
{
    switch (f)
    {
        case Format::VST2: return "VST2";
        case Format::VST3: return "VST3";
        case Format::CLAP: return "CLAP";
        case Format::Native: return "FL";
    }
    return {};
}

inline Format formatFromName (const juce::String& s)
{
    if (s.equalsIgnoreCase ("VST3")) return Format::VST3;
    if (s.equalsIgnoreCase ("CLAP")) return Format::CLAP;
    if (s.equalsIgnoreCase ("FL"))   return Format::Native;
    return Format::VST2;
}

inline juce::String kindKey (Kind k)
{
    switch (k)
    {
        case Kind::Instrument: return "instrument";
        case Kind::Effect:     return "effect";
        case Kind::Unknown:    break;
    }
    return "unknown";
}

inline juce::String kindName (Kind k)
{
    switch (k)
    {
        case Kind::Instrument: return tr ("Instrument");
        case Kind::Effect:     return tr ("Effekt");
        case Kind::Unknown:    break;
    }
    return tr ("Unbekannt");
}

inline Kind kindFromKey (const juce::String& s)
{
    if (s.equalsIgnoreCase ("instrument")) return Kind::Instrument;
    if (s.equalsIgnoreCase ("effect") || s.equalsIgnoreCase ("effekt")) return Kind::Effect;
    return Kind::Unknown;
}

inline juce::String ownershipKey (Ownership o)
{
    switch (o)
    {
        case Ownership::Purchased: return "purchased";
        case Ownership::Bundle:    return "bundle";
        case Ownership::Free:      return "free";
        case Ownership::Trial:     return "trial";
        case Ownership::Unknown:   break;
    }
    return "unknown";
}

inline juce::String ownershipName (Ownership o)
{
    switch (o)
    {
        case Ownership::Purchased: return tr ("Gekauft");
        case Ownership::Bundle:    return tr ("Bundle");
        case Ownership::Free:      return tr ("Gratis");
        case Ownership::Trial:     return tr ("Demo/Trial");
        case Ownership::Unknown:   break;
    }
    return tr ("Unbekannt");
}

inline Ownership ownershipFromKey (const juce::String& s)
{
    if (s == "purchased") return Ownership::Purchased;
    if (s == "bundle")    return Ownership::Bundle;
    if (s == "free")      return Ownership::Free;
    if (s == "trial")     return Ownership::Trial;
    return Ownership::Unknown;
}

//==============================================================================
/** Eine installierte Plugin-Datei bzw. ein Eintrag aus der FL-Studio-Plugin-Datenbank. */
struct InstalledBinary
{
    juce::String name, vendor, version, path, uniqueId, source, subCategories;
    Format format = Format::VST2;
    Kind kind = Kind::Unknown;
    bool is64Bit = true;

    juce::var toVar() const
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("name", name);
        o->setProperty ("vendor", vendor);
        o->setProperty ("version", version);
        o->setProperty ("path", path);
        o->setProperty ("id", uniqueId);
        o->setProperty ("source", source);
        o->setProperty ("sub", subCategories);
        o->setProperty ("format", formatName (format));
        o->setProperty ("kind", kindKey (kind));
        o->setProperty ("x64", is64Bit);
        return juce::var (o);
    }

    static InstalledBinary fromVar (const juce::var& v)
    {
        InstalledBinary b;
        b.name          = v.getProperty ("name", {}).toString();
        b.vendor        = v.getProperty ("vendor", {}).toString();
        b.version       = v.getProperty ("version", {}).toString();
        b.path          = v.getProperty ("path", {}).toString();
        b.uniqueId      = v.getProperty ("id", {}).toString();
        b.source        = v.getProperty ("source", {}).toString();
        b.subCategories = v.getProperty ("sub", {}).toString();
        b.format        = formatFromName (v.getProperty ("format", "VST2").toString());
        b.kind          = kindFromKey (v.getProperty ("kind", "unknown").toString());
        b.is64Bit       = (bool) v.getProperty ("x64", true);
        return b;
    }
};

//==============================================================================
/** Ein Produkt aus der Preisdatenbank. Preise in der Waehrung 'currency'. */
struct Product
{
    juce::String id, vendor, name, category, currency { "USD" }, confidence { "medium" }, url;
    juce::StringArray aliases;
    Kind kind = Kind::Unknown;
    double currentPrice = -1.0;   ///< aktueller regulaerer Neupreis
    double originalPrice = -1.0;  ///< regulaerer Listenpreis zum Release
    int releaseYear = 0;
    bool isFree = false;
    bool confirmOwnership = false; ///< Installer bringt alle Plugins mit: Preis zaehlt erst nach Bestaetigung
};

//==============================================================================
/** Alles, was der Nutzer selbst zu einem Produkt erfasst. Betraege immer in EUR. */
struct UserRecord
{
    Ownership ownership = Ownership::Unknown;
    double purchasePrice = -1.0;          ///< < 0 = unbekannt
    double currentPriceOverride = -1.0;   ///< < 0 = aus Datenbank
    double listPriceOverride = -1.0;      ///< < 0 = aus Datenbank
    juce::String purchaseDate, shop, note, categoryOverride;
    bool hidden = false;

    bool isEmpty() const
    {
        return ownership == Ownership::Unknown && purchasePrice < 0 && currentPriceOverride < 0
            && listPriceOverride < 0 && purchaseDate.isEmpty() && shop.isEmpty() && note.isEmpty()
            && categoryOverride.isEmpty() && ! hidden;
    }

    juce::var toVar() const
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("ownership", ownershipKey (ownership));
        if (purchasePrice >= 0)        o->setProperty ("paid", purchasePrice);
        if (currentPriceOverride >= 0) o->setProperty ("current", currentPriceOverride);
        if (listPriceOverride >= 0)    o->setProperty ("list", listPriceOverride);
        if (purchaseDate.isNotEmpty())     o->setProperty ("date", purchaseDate);
        if (shop.isNotEmpty())             o->setProperty ("shop", shop);
        if (note.isNotEmpty())             o->setProperty ("note", note);
        if (categoryOverride.isNotEmpty()) o->setProperty ("category", categoryOverride);
        if (hidden)                        o->setProperty ("hidden", true);
        return juce::var (o);
    }

    static UserRecord fromVar (const juce::var& v)
    {
        UserRecord r;
        r.ownership            = ownershipFromKey (v.getProperty ("ownership", "unknown").toString());
        r.purchasePrice        = (double) v.getProperty ("paid", -1.0);
        r.currentPriceOverride = (double) v.getProperty ("current", -1.0);
        r.listPriceOverride    = (double) v.getProperty ("list", -1.0);
        r.purchaseDate         = v.getProperty ("date", {}).toString();
        r.shop                 = v.getProperty ("shop", {}).toString();
        r.note                 = v.getProperty ("note", {}).toString();
        r.categoryOverride     = v.getProperty ("category", {}).toString();
        r.hidden               = (bool) v.getProperty ("hidden", false);
        return r;
    }
};

//==============================================================================
/** Ein dedupliziertes Produkt der Sammlung (kann mehrere Formate/Dateien umfassen). */
struct CollectionItem
{
    juce::String key;                 ///< "p:<productId>" oder "u:<normalisierter Name>"
    juce::StringArray baseKeys;       ///< Schluessel der einzelnen Installationen (fuer Zuordnungen)
    juce::String name, vendor, category, version;
    Kind kind = Kind::Unknown;
    juce::Array<InstalledBinary> binaries;

    int productIndex = -1;            ///< Index in der Preisdatenbank oder -1
    float matchConfidence = 0.0f;
    int releaseYear = 0;

    // aufgeloeste Werte in EUR (< 0 = unbekannt)
    double currentPrice = -1.0;
    double listPrice = -1.0;
    bool freeware = false;
    bool lowConfidencePrice = false;
    bool confirmOwnership = false;
    bool flNative = false;            ///< gehoert zu FL Studio, hat keinen eigenen Preis

    UserRecord user;

    Ownership effectiveOwnership() const
    {
        if (user.ownership == Ownership::Unknown && freeware)
            return Ownership::Free;
        return user.ownership;
    }

    /** Installiert, aber noch nicht als eigene Lizenz bestaetigt: zaehlt nicht zum Sammlungswert. */
    bool awaitingConfirmation() const
    {
        const auto o = effectiveOwnership();
        return confirmOwnership && (o == Ownership::Unknown || o == Ownership::Trial);
    }

    /** FL-eigenes Plugin ohne selbst eingetragenen Preis: wird angezeigt, aber nirgends mitgezaehlt. */
    bool includedInFl() const
    {
        return flNative && currentPrice < 0 && listPrice < 0 && user.purchasePrice < 0;
    }

    juce::String formatsString() const
    {
        juce::StringArray f;
        for (auto& b : binaries)
            f.addIfNotAlreadyThere (formatName (b.format));
        f.sort (true);
        return f.joinIntoString (" / ");
    }
};

} // namespace pvm
