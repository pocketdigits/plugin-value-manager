#include "ValueEngine.h"
#include <algorithm>
#include <map>

namespace pvm
{

Summary ValueEngine::compute (const std::vector<CollectionItem>& items)
{
    Summary s;
    std::map<juce::String, double> vendors, categories;

    for (auto& item : items)
    {
        if (item.user.hidden)
        {
            ++s.hidden;
            continue;
        }

        if (item.includedInFl())
        {
            ++s.flNative;
            continue;
        }

        ++s.products;
        s.installations += item.binaries.size();

        if (item.productIndex >= 0) ++s.matched;
        if (item.kind == Kind::Instrument) ++s.instruments;
        if (item.kind == Kind::Effect)     ++s.effects;

        if (item.awaitingConfirmation())
        {
            ++s.unconfirmed;
            s.unconfirmedValue += juce::jmax (0.0, item.currentPrice);
            continue;
        }

        const auto current = item.currentPrice;
        const auto list = item.listPrice;
        const auto ownership = item.effectiveOwnership();

        if (current >= 0)
        {
            ++s.withPrice;
            s.totalCurrent += current;

            auto vendor = item.vendor.isNotEmpty() ? item.vendor : juce::String ("Unbekannt");
            vendors[vendor] += current;
            categories[item.category.isNotEmpty() ? item.category : juce::String ("Sonstiges")] += current;

            if (item.kind == Kind::Instrument) s.instrumentValue += current;
            if (item.kind == Kind::Effect)     s.effectValue += current;
        }

        if (list >= 0)
            s.totalOriginal += list;

        if (ownership == Ownership::Free)
        {
            ++s.freeCount;
            if (current > 0)
                s.freeValue += current;
        }

        if ((ownership == Ownership::Purchased || ownership == Ownership::Bundle) && item.user.purchasePrice >= 0)
        {
            ++s.withPurchase;
            s.totalSpent += item.user.purchasePrice;

            // Ersparnis gegenueber dem regulaeren Preis (Neupreis, ersatzweise Listenpreis).
            // Bei Bundles wird der Bundle-Anteil als Kaufpreis betrachtet.
            const auto reference = current >= 0 ? current : list;
            if (reference > item.user.purchasePrice)
                s.savings += reference - item.user.purchasePrice;
        }

        if (ownership == Ownership::Purchased || ownership == Ownership::Bundle)
            ++s.purchased;
    }

    auto sorted = [] (const std::map<juce::String, double>& m)
    {
        std::vector<std::pair<juce::String, double>> v (m.begin(), m.end());
        std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.second > b.second; });
        return v;
    };

    s.byVendor = sorted (vendors);
    s.byCategory = sorted (categories);
    return s;
}

} // namespace pvm
