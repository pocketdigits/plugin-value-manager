#include "PriceDatabase.h"
#include "TextUtils.h"

namespace pvm
{

void PriceDatabase::clear()
{
    products.clear();
    keys.clear();
    vendorKeys.clear();
    updated.clear();
}

bool PriceDatabase::loadFromJson (const juce::String& json, bool replaceExisting, juce::String& error)
{
    auto root = juce::JSON::parse (text::sanitiseJson (json));

    if (! root.isObject())
    {
        error = "Die Preisdatenbank ist kein gueltiges JSON.";
        return false;
    }

    auto defaultCurrency = root.getProperty ("currency", "USD").toString();
    auto* list = root.getProperty ("products", {}).getArray();

    if (list == nullptr)
    {
        error = "Die Preisdatenbank enthaelt kein Feld \"products\".";
        return false;
    }

    if (root.hasProperty ("updated"))
        updated = root.getProperty ("updated", {}).toString();

    for (auto& v : *list)
    {
        Product p;
        p.vendor        = v.getProperty ("vendor", {}).toString().trim();
        p.name          = v.getProperty ("name", {}).toString().trim();
        p.id            = v.getProperty ("id", {}).toString().trim();
        p.category      = v.getProperty ("category", "Sonstiges").toString();
        p.currency      = v.getProperty ("currency", defaultCurrency).toString().toUpperCase();
        p.confidence    = v.getProperty ("confidence", "medium").toString();
        p.url           = v.getProperty ("url", {}).toString();
        p.kind          = kindFromKey (v.getProperty ("kind", "unknown").toString());
        p.currentPrice  = (double) v.getProperty ("current", -1.0);
        p.originalPrice = (double) v.getProperty ("original", -1.0);
        p.releaseYear   = (int) v.getProperty ("year", 0);
        p.isFree        = (bool) v.getProperty ("free", false);

        p.confirmOwnership = (bool) v.getProperty ("confirmOwnership", false);

        if (auto* aliases = v.getProperty ("aliases", {}).getArray())
            for (auto& a : *aliases)
                p.aliases.add (a.toString());

        if (p.name.isEmpty())
            continue;

        if (p.isFree)
        {
            if (p.currentPrice < 0)  p.currentPrice = 0.0;
            if (p.originalPrice < 0) p.originalPrice = 0.0;
        }

        if (p.id.isEmpty())
            p.id = text::normalise (p.vendor + " " + p.name);

        auto existing = indexOf (p.id);

        if (existing >= 0)
        {
            if (replaceExisting)
            {
                products[(size_t) existing] = p;
                rebuildKeys ((size_t) existing);
            }
            continue;
        }

        products.push_back (p);
        keys.emplace_back();
        vendorKeys.emplace_back();
        rebuildKeys (products.size() - 1);
    }

    return true;
}

juce::int64 PriceDatabase::validRevision (const juce::String& json)
{
    const auto root = juce::JSON::parse (text::sanitiseJson (json));
    if (! root.isObject() || (int) root.getProperty ("version", 0) != 1)
        return 0;

    const auto* list = root.getProperty ("products", {}).getArray();
    if (list == nullptr || list->size() < 100 || list->size() > 50000)
        return 0;

    for (auto& v : *list)
    {
        if (v.getProperty ("id", {}).toString().isEmpty() || v.getProperty ("name", {}).toString().isEmpty())
            return 0;

        for (auto key : { "current", "original" })
        {
            const auto price = (double) v.getProperty (key, 0.0);
            if (! (price >= 0.0 && price <= 20000.0))
                return 0;
        }
    }

    return (juce::int64) root.getProperty ("revision", 0);
}

int PriceDatabase::indexOf (const juce::String& id) const
{
    for (size_t i = 0; i < products.size(); ++i)
        if (products[i].id == id)
            return (int) i;
    return -1;
}

void PriceDatabase::rebuildKeys (size_t i)
{
    const auto& p = products[i];
    auto v = text::normalise (p.vendor);
    auto n = text::normalise (p.name);

    juce::StringArray k;
    k.add (n);
    k.addIfNotAlreadyThere (text::stripVendor (n, v));
    k.addIfNotAlreadyThere (text::normalise (p.vendor + " " + p.name));

    for (auto& a : p.aliases)
        k.addIfNotAlreadyThere (text::normalise (a));

    k.removeEmptyStrings();
    keys[i] = k;
    vendorKeys[i] = v;
}

/** Wie text::similarity, aber "MLimiter"/"MLimiterX" oder "Limiter G2"/"Limiter G3" sind verschiedene
    Produkte: solche Paare bleiben Vorschlaege und werden nie automatisch zugeordnet. */
static float productSimilarity (const juce::String& a, const juce::String& b)
{
    const auto s = text::similarity (a, b);
    if (a == b || s < PriceDatabase::acceptThreshold)
        return s;

    const char* digits = "0123456789";
    const bool differentProduct = a.startsWith (b) || b.startsWith (a)
                               || a.retainCharacters (digits) != b.retainCharacters (digits);
    return differentProduct ? PriceDatabase::acceptThreshold - 0.05f : s;
}

float PriceDatabase::scoreFor (size_t i, const juce::String& qName, const juce::String& qStripped, const juce::String& qVendor) const
{
    float s = 0.0f;

    for (auto& k : keys[i])
    {
        if (k == qName || k == qStripped)
        {
            s = 1.0f;
            break;
        }

        s = juce::jmax (s, productSimilarity (k, qName), productSimilarity (k, qStripped));
    }

    const auto& v = vendorKeys[i];

    if (qVendor.isNotEmpty() && v.isNotEmpty())
    {
        const bool vendorOk = qVendor.contains (v) || v.contains (qVendor)
                           || qVendor.startsWith (v.substring (0, 5)) || text::similarity (v, qVendor) > 0.6f;
        if (! vendorOk)
            s *= 0.8f;
    }

    return s;
}

PriceDatabase::Match PriceDatabase::findBest (const juce::String& name, const juce::String& vendor) const
{
    auto ranked = rankCandidates (name, vendor, 1);
    return ranked.empty() ? Match {} : ranked.front();
}

std::vector<PriceDatabase::Match> PriceDatabase::rankCandidates (const juce::String& name, const juce::String& vendor, int maxResults) const
{
    auto qName = text::normalise (name);
    auto qVendor = text::normalise (vendor);
    auto qStripped = text::stripVendor (qName, qVendor);

    std::vector<Match> all;
    if (qName.isEmpty())
        return all;

    for (size_t i = 0; i < products.size(); ++i)
    {
        auto s = scoreFor (i, qName, qStripped, qVendor);
        if (s > 0.35f)
            all.push_back ({ (int) i, s });
    }

    std::sort (all.begin(), all.end(), [] (const Match& a, const Match& b) { return a.score > b.score; });

    if ((int) all.size() > maxResults)
        all.resize ((size_t) maxResults);

    return all;
}

} // namespace pvm
