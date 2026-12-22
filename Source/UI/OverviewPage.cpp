#include "OverviewPage.h"
#include "../Core/TextUtils.h"

namespace pvm::ui
{

OverviewPage::OverviewPage (CollectionModel& m)
    : model (m),
      currentCard (T ("Neupreis heute"), colours::accent),
      originalCard (T ("Ursprünglicher Listenpreis"), colours::cyan),
      spentCard (T ("Tatsächlich ausgegeben"), colours::amber),
      savingsCard (T ("Ersparnis durch Rabatte"), colours::green),
      freeCard (T ("Wert gratis erhaltener Plugins"), colours::pink),
      vendorChart (T ("Wert nach Hersteller")),
      categoryChart (T ("Wert nach Kategorie")),
      collectionCard (T ("Sammlung & Datenqualität"))
{
    for (auto* c : std::initializer_list<juce::Component*> { &currentCard, &originalCard, &spentCard, &savingsCard, &freeCard,
                                                              &vendorChart, &categoryChart, &collectionCard })
        addAndMakeVisible (c);

    vendorChart.onBarClicked = [this] (const juce::String& v) { if (onVendorClicked) onVendorClicked (v); };
    categoryChart.onBarClicked = [this] (const juce::String& c) { if (onCategoryClicked) onCategoryClicked (c); };

    refresh();
}

void OverviewPage::refresh()
{
    const auto& s = model.getSummary();
    using text::formatMoney;

    auto pct = [] (int part, int whole) { return whole > 0 ? (float) part / (float) whole : 0.0f; };

    currentCard.setValue (formatMoney (s.totalCurrent),
                          trf (s.unconfirmed > 0 ? "%1 von %2 Produkten eingerechnet" : "%1 von %2 Produkten mit bekanntem Preis",
                               { juce::String (s.withPrice), juce::String (s.products) }));
    originalCard.setValue (formatMoney (s.totalOriginal), T ("Reguläre Preise zum Release-Zeitpunkt"));
    spentCard.setValue (formatMoney (s.totalSpent),
                        trf ("%1 Käufe mit erfasstem Kaufpreis", { juce::String (s.withPurchase) }));
    savingsCard.setValue (formatMoney (s.savings), T ("Differenz zum regulären Preis bei erfassten Käufen"));
    freeCard.setValue (formatMoney (s.freeValue), trf ("%1 Plugins gratis / Freeware", { juce::String (s.freeCount) }));

    vendorChart.setData (s.byVendor, s.totalCurrent);
    categoryChart.setData (s.byCategory, s.totalCurrent);

    std::vector<InfoCard::Row> rows;
    rows.push_back ({ T ("Produkte"), juce::String (s.products) });
    rows.push_back ({ T ("Installationen (alle Formate)"), juce::String (s.installations) });
    rows.push_back ({ T ("Instrumente / Effekte"), juce::String (s.instruments) + " / " + juce::String (s.effects) });
    rows.push_back ({ T ("Wert Instrumente / Effekte"), formatMoney (s.instrumentValue) + " / " + formatMoney (s.effectValue) });
    rows.push_back ({ T ("Datenbank-Zuordnung"), juce::String (juce::roundToInt (pct (s.matched, s.products) * 100.0f)) + " %",
                      pct (s.matched, s.products), colours::accent });
    rows.push_back ({ T ("Mit Kaufpreis erfasst"), trf ("%1 von %2", { juce::String (s.withPurchase), juce::String (s.products) }),
                      pct (s.withPurchase, s.products), colours::amber });

    if (s.unconfirmed > 0)
        rows.push_back ({ T ("Besitz unbestätigt"), juce::String (s.unconfirmed) + " (" + formatMoney (s.unconfirmedValue) + ")" });

    if (s.flNative > 0)
        rows.push_back ({ T ("In FL Studio enthalten"), juce::String (s.flNative) });

    if (s.hidden > 0)
        rows.push_back ({ T ("Ausgeblendet"), juce::String (s.hidden) });

    collectionCard.setRows (rows, s.unconfirmed > 0
        ? T ("Unbestätigte Plugins sind installiert, zählen aber erst mit, wenn du sie in der Liste als gekauft markierst "
             "(Filter „Besitz unbestätigt“, dann Rechtsklick).")
        : T ("Tipp: In der Plugin-Liste per Rechtsklick Produkte zuordnen, "
                                     "Kaufpreise per Doppelklick eintragen oder Kaufbelege als CSV importieren."));
}

void OverviewPage::resized()
{
    auto r = getLocalBounds();
    const int gap = 14;

    auto top = r.removeFromTop (juce::jlimit (130, 160, r.getHeight() / 4));
    const int cardWidth = (top.getWidth() - gap * 4) / 5;

    for (auto* c : { &currentCard, &originalCard, &spentCard, &savingsCard, &freeCard })
    {
        c->setBounds (top.removeFromLeft (cardWidth));
        top.removeFromLeft (gap);
    }

    r.removeFromTop (gap);

    const int infoWidth = juce::jlimit (260, 340, r.getWidth() / 4);
    collectionCard.setBounds (r.removeFromRight (infoWidth));
    r.removeFromRight (gap);

    const int chartWidth = (r.getWidth() - gap) / 2;
    vendorChart.setBounds (r.removeFromLeft (chartWidth));
    r.removeFromLeft (gap);
    categoryChart.setBounds (r);
}

} // namespace pvm::ui
