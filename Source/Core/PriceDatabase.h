#pragma once

#include "Types.h"
#include <vector>

namespace pvm
{

/** Produkt- und Preisdatenbank. Laedt die mitgelieferte prices.json und optional eine
    eigene Datei des Nutzers, deren Eintraege gleiche IDs ueberschreiben. */
class PriceDatabase
{
public:
    struct Match
    {
        int index = -1;
        float score = 0.0f;
    };

    /** Ab diesem Wert wird automatisch zugeordnet. Bewusst hoch: Bei 0.85 wurden z. B.
        "OldSkoolVerb Plus" (kostenpflichtig) und "OldSkoolVerb" (gratis) verwechselt. */
    static constexpr float acceptThreshold = 0.90f;

    void clear();
    bool loadFromJson (const juce::String& json, bool replaceExisting, juce::String& error);

    const std::vector<Product>& getProducts() const noexcept { return products; }
    int indexOf (const juce::String& id) const;

    Match findBest (const juce::String& name, const juce::String& vendor) const;
    std::vector<Match> rankCandidates (const juce::String& name, const juce::String& vendor, int maxResults) const;

    juce::String getUpdatedLabel() const { return updated; }

    /** Laufende Nummer der Preisdatei. 0, wenn die Datei unbrauchbar oder unplausibel ist
        (kein JSON, fremdes Format, zu wenige Produkte, unsinnige Preise). */
    static juce::int64 validRevision (const juce::String& json);

private:
    float scoreFor (size_t index, const juce::String& qName, const juce::String& qStripped, const juce::String& qVendor) const;
    void rebuildKeys (size_t index);

    std::vector<Product> products;
    std::vector<juce::StringArray> keys;
    std::vector<juce::String> vendorKeys;
    juce::String updated;
};

} // namespace pvm
