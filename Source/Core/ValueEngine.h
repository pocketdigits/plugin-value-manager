#pragma once

#include "Types.h"
#include <utility>
#include <vector>

namespace pvm
{

struct Summary
{
    double totalCurrent = 0.0;   ///< Summe aktueller Neupreise
    double totalOriginal = 0.0;  ///< Summe urspruenglicher Listenpreise
    double totalSpent = 0.0;     ///< tatsaechlich bezahlte Betraege
    double savings = 0.0;        ///< regulaerer Preis minus bezahlter Preis (nur Kaeufe mit Preis)
    double freeValue = 0.0;      ///< Neupreis aller gratis erhaltenen Plugins
    double instrumentValue = 0.0, effectValue = 0.0;

    int products = 0, installations = 0, hidden = 0;
    int instruments = 0, effects = 0;
    int matched = 0, withPrice = 0, withPurchase = 0, purchased = 0, freeCount = 0;
    int unconfirmed = 0;            ///< installiert, Besitz noch nicht bestaetigt (zaehlt nicht mit)
    double unconfirmedValue = 0.0;
    int flNative = 0;               ///< in FL Studio enthaltene Plugins (zaehlen nirgends mit)

    std::vector<std::pair<juce::String, double>> byVendor, byCategory;
};

/** Berechnet alle Summen. Ausgeblendete Eintraege werden nicht mitgezaehlt. */
struct ValueEngine
{
    static Summary compute (const std::vector<CollectionItem>& items);
};

} // namespace pvm
