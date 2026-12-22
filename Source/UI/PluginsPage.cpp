#include "PluginsPage.h"
#include "../Core/TextUtils.h"

#include <algorithm>
#include <set>

namespace pvm::ui
{

namespace
{
    //==========================================================================
    /** Kaufpreis-Zelle: Doppelklick zum Bearbeiten. */
    class PriceCell : public juce::Label
    {
    public:
        explicit PriceCell (PluginsPage& o) : owner (o)
        {
            setEditable (false, true, false);
            setJustificationType (juce::Justification::centredRight);
            setFont (pvm::ui::font (13.5f, true));
            setTooltip (T ("Doppelklick: Kaufpreis in € eintragen (leer = unbekannt)"));
            onTextChange = [this] { owner.purchasePriceEdited (key, getText()); };
        }

        void update (int r, const CollectionItem& item)
        {
            row = r;
            key = item.key;
            price = item.user.purchasePrice;

            setText (price >= 0 ? text::formatMoney (price, true) : T ("eintragen …"), juce::dontSendNotification);
            setColour (juce::Label::textColourId, price >= 0 ? colours::amber : colours::textDim.withAlpha (0.7f));
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            owner.selectRowFromCell (row, e);
            if (e.mods.isPopupMenu())
                owner.showRowMenu (row);
        }

    protected:
        void editorShown (juce::TextEditor* editor) override
        {
            editor->setJustification (juce::Justification::centredRight);
            editor->setText (price >= 0 ? text::formatEditable (price) : juce::String(), false);
            editor->selectAll();
        }

    private:
        PluginsPage& owner;
        juce::String key;
        double price = -1.0;
        int row = 0;
    };

    //==========================================================================
    /** Status-Zelle: Gekauft / Bundle / Gratis / Demo / Unbekannt. */
    class StatusCell : public juce::ComboBox
    {
    public:
        explicit StatusCell (PluginsPage& o) : owner (o)
        {
            for (int i = 0; i <= (int) Ownership::Trial; ++i)
                addItem (ownershipName ((Ownership) i), i + 1);

            onChange = [this]
            {
                if (getSelectedId() > 0)
                    owner.ownershipEdited (key, (Ownership) (getSelectedId() - 1));
            };
        }

        void update (int r, const CollectionItem& item)
        {
            row = r;
            key = item.key;
            setSelectedId ((int) item.effectiveOwnership() + 1, juce::dontSendNotification);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            owner.selectRowFromCell (row, e);
            if (e.mods.isPopupMenu()) owner.showRowMenu (row);
            else                      juce::ComboBox::mouseDown (e);
        }

    private:
        PluginsPage& owner;
        juce::String key;
        int row = 0;
    };

    int compareNumbers (double a, double b)
    {
        return a < b ? -1 : (a > b ? 1 : 0);
    }
}

//==============================================================================
PluginsPage::PluginsPage (CollectionModel& m, Overlay& o) : model (m), overlay (o)
{
    search.setTextToShowWhenEmpty (T ("Suchen nach Plugin, Hersteller oder Kategorie …"), colours::textDim);
    search.setFont (font (14.5f));
    search.setIndents (12, 9);
    search.onTextChange = [this] { rebuildRows(); };
    search.onEscapeKey = [this] { search.clear(); rebuildRows(); };
    addAndMakeVisible (search);

    filterBox.addItem (T ("Alle Plugins"), filterAll);
    filterBox.addItem (T ("Instrumente"), filterInstruments);
    filterBox.addItem (T ("Effekte"), filterEffects);
    filterBox.addItem (T ("Nicht zugeordnet"), filterUnmatched);
    filterBox.addItem (T ("Ohne Kaufpreis"), filterNoPurchase);
    filterBox.addItem (T ("Gekauft / Bundle"), filterPurchased);
    filterBox.addItem (T ("Gratis / Freeware"), filterFree);
    filterBox.addItem (T ("Besitz unbestätigt"), filterUnconfirmed);
    filterBox.addSeparator();
    filterBox.addItem (T ("Ausgeblendete"), filterHidden);
    filterBox.setSelectedId (filterAll, juce::dontSendNotification);
    filterBox.onChange = [this] { rebuildRows(); };
    addAndMakeVisible (filterBox);

    vendorBox.onChange = [this] { rebuildRows(); };
    addAndMakeVisible (vendorBox);

    countLabel.setFont (font (13.0f));
    countLabel.setColour (juce::Label::textColourId, colours::textDim);
    countLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (countLabel);

    categoryChip.setColour (juce::TextButton::buttonColourId, colours::accent.withAlpha (0.25f));
    categoryChip.onClick = [this] { categoryFilter.clear(); rebuildRows(); };
    addChildComponent (categoryChip);

    table.setModel (this);
    table.setRowHeight (36);
    table.setColour (juce::ListBox::backgroundColourId, colours::panel);
    table.setMultipleSelectionEnabled (false);
    table.getViewport()->setScrollBarThickness (10);

    auto& header = table.getHeader();
    header.setPopupMenuActive (false);
    header.setStretchToFitActive (true);
    const int flags = juce::TableHeaderComponent::defaultFlags;
    header.addColumn (T ("Plugin"),       colName,     240, 140, 600, flags);
    header.addColumn (T ("Hersteller"),   colVendor,   150, 80,  400, flags);
    header.addColumn (T ("Kategorie"),    colCategory, 120, 70,  300, flags);
    header.addColumn (T ("Typ"),          colKind,     90,  60,  160, flags);
    header.addColumn (T ("Formate"),      colFormats,  120, 60,  200, flags);
    header.addColumn (T ("Neupreis"),     colCurrent,  100, 70,  180, flags);
    header.addColumn (T ("Listenpreis"),  colList,     100, 70,  180, flags);
    header.addColumn (T ("Kaufpreis"),    colPaid,     110, 80,  180, flags);
    header.addColumn (T ("Status"),       colStatus,   130, 100, 200, flags);
    header.setSortColumnId (colCurrent, false);
    table.setHeaderHeight (34);

    addAndMakeVisible (table);
    refresh();
}

//==============================================================================
void PluginsPage::refresh()
{
    rebuildVendorList();
    rebuildRows();
}

void PluginsPage::rebuildVendorList()
{
    const auto previous = vendorBox.getSelectedId() > 1 ? vendorBox.getText() : juce::String();

    std::set<juce::String> vendors;
    for (auto& item : model.getItems())
        if (item.vendor.isNotEmpty())
            vendors.insert (item.vendor);

    vendorBox.clear (juce::dontSendNotification);
    vendorBox.addItem (T ("Alle Hersteller"), 1);

    int id = 2, selected = 1;
    for (auto& v : vendors)
    {
        if (v == previous) selected = id;
        vendorBox.addItem (v, id++);
    }

    vendorBox.setSelectedId (selected, juce::dontSendNotification);
}

void PluginsPage::showVendor (const juce::String& vendor)
{
    search.clear();
    categoryFilter.clear();
    filterBox.setSelectedId (filterAll, juce::dontSendNotification);

    for (int i = 0; i < vendorBox.getNumItems(); ++i)
        if (vendorBox.getItemText (i) == vendor)
            vendorBox.setSelectedItemIndex (i, juce::dontSendNotification);

    rebuildRows();
}

void PluginsPage::showCategory (const juce::String& category)
{
    search.clear();
    filterBox.setSelectedId (filterAll, juce::dontSendNotification);
    vendorBox.setSelectedId (1, juce::dontSendNotification);
    categoryFilter = category;
    rebuildRows();
}

void PluginsPage::rebuildRows()
{
    const auto& items = model.getItems();
    const auto query = search.getText().trim().toLowerCase();
    const auto vendor = vendorBox.getSelectedId() > 1 ? vendorBox.getText() : juce::String();
    const int filter = filterBox.getSelectedId();

    rows.clear();
    double sum = 0.0;

    for (int i = 0; i < (int) items.size(); ++i)
    {
        const auto& it = items[(size_t) i];
        const auto own = it.effectiveOwnership();

        if (it.user.hidden != (filter == filterHidden))
            continue;

        bool keep = true;
        switch (filter)
        {
            case filterInstruments: keep = it.kind == Kind::Instrument; break;
            case filterEffects:     keep = it.kind == Kind::Effect; break;
            case filterUnmatched:   keep = it.productIndex < 0 && ! it.flNative; break;
            case filterNoPurchase:  keep = it.user.purchasePrice < 0 && own != Ownership::Free; break;
            case filterUnconfirmed: keep = it.awaitingConfirmation(); break;
            case filterFree:        keep = own == Ownership::Free; break;
            case filterPurchased:   keep = own == Ownership::Purchased || own == Ownership::Bundle; break;
            default: break;
        }

        if (! keep) continue;
        if (vendor.isNotEmpty() && it.vendor != vendor) continue;
        if (categoryFilter.isNotEmpty() && it.category != categoryFilter) continue;

        if (query.isNotEmpty()
            && ! it.name.toLowerCase().contains (query)
            && ! it.vendor.toLowerCase().contains (query)
            && ! it.category.toLowerCase().contains (query))
            continue;

        rows.push_back (i);
        if (it.currentPrice > 0 && ! it.awaitingConfirmation()) sum += it.currentPrice;
    }

    std::stable_sort (rows.begin(), rows.end(), [this, &items] (int ia, int ib)
    {
        const auto& a = items[(size_t) ia];
        const auto& b = items[(size_t) ib];
        int c = 0;

        switch (sortColumn)
        {
            case colName:     c = a.name.compareIgnoreCase (b.name); break;
            case colVendor:   c = a.vendor.compareIgnoreCase (b.vendor); break;
            case colCategory: c = a.category.compareIgnoreCase (b.category); break;
            case colKind:     c = compareNumbers ((double) (int) a.kind, (double) (int) b.kind); break;
            case colFormats:  c = a.formatsString().compare (b.formatsString()); break;
            case colCurrent:  c = compareNumbers (a.currentPrice, b.currentPrice); break;
            case colList:     c = compareNumbers (a.listPrice, b.listPrice); break;
            case colPaid:     c = compareNumbers (a.user.purchasePrice, b.user.purchasePrice); break;
            case colStatus:   c = compareNumbers ((double) (int) a.effectiveOwnership(), (double) (int) b.effectiveOwnership()); break;
            default: break;
        }

        if (c == 0)
            c = a.name.compareIgnoreCase (b.name) * (sortForwards ? 1 : -1);

        return sortForwards ? c < 0 : c > 0;
    });

    categoryChip.setVisible (categoryFilter.isNotEmpty());
    categoryChip.setButtonText (T ("Kategorie: ") + categoryFilter + T ("  ✕"));

    countLabel.setText (trf ("%1 von %2 Produkten  ·  %3 Neupreis",
                             { juce::String ((int) rows.size()), juce::String ((int) items.size()), text::formatMoney (sum) }),
                        juce::dontSendNotification);

    table.updateContent();
    table.repaint();
    resized();
}

const CollectionItem* PluginsPage::itemForRow (int row) const
{
    if (row < 0 || row >= (int) rows.size())
        return nullptr;

    const auto index = rows[(size_t) row];
    const auto& items = model.getItems();
    return index < (int) items.size() ? &items[(size_t) index] : nullptr;
}

//==============================================================================
int PluginsPage::getNumRows()
{
    return (int) rows.size();
}

void PluginsPage::paintRowBackground (juce::Graphics& g, int row, int width, int height, bool selected)
{
    if (selected)
        g.fillAll (colours::accent.withAlpha (0.18f));
    else if (row % 2 == 1)
        g.fillAll (colours::panelHi.withAlpha (0.45f));

    g.setColour (colours::border.withAlpha (0.5f));
    g.fillRect (0, height - 1, width, 1);
}

void PluginsPage::paintCell (juce::Graphics& g, int row, int columnId, int width, int height, bool)
{
    const auto* item = itemForRow (row);
    if (item == nullptr)
        return;

    auto area = juce::Rectangle<int> (width, height).reduced (10, 0);
    const auto textColour = item->user.hidden ? colours::textDim : colours::text;
    g.setColour (textColour);
    g.setFont (font (13.5f));

    auto money = [&] (double value, bool approx)
    {
        if (item->freeware && value <= 0.0)
        {
            g.setColour (colours::green);
            g.drawText (T ("Gratis"), area, juce::Justification::centredRight);
            return;
        }

        g.setColour (value >= 0 && ! item->awaitingConfirmation() ? textColour : colours::textDim);
        g.drawText ((approx && value >= 0 ? T ("≈ ") : juce::String()) + text::formatMoney (value), area, juce::Justification::centredRight);
    };

    switch (columnId)
    {
        case colName:
        {
            g.setFont (font (14.0f, true));

            if (item->productIndex < 0)
            {
                auto badge = area.removeFromRight (86).withSizeKeepingCentre (86, 20).toFloat();
                g.setColour (colours::amber.withAlpha (0.15f));
                g.fillRoundedRectangle (badge, 10.0f);
                g.setColour (colours::amber);
                g.setFont (font (11.0f, true));
                g.drawText (T ("NICHT ZUGEORDNET"), badge, juce::Justification::centred);
                g.setFont (font (14.0f, true));
                g.setColour (textColour);
                area.removeFromRight (6);
            }

            g.drawText (item->name, area, juce::Justification::centredLeft, true);
            break;
        }

        case colVendor:   g.drawText (item->vendor, area, juce::Justification::centredLeft, true); break;
        case colCategory: g.drawText (item->category, area, juce::Justification::centredLeft, true); break;

        case colKind:
            g.setColour (item->kind == Kind::Instrument ? colours::cyan : (item->kind == Kind::Effect ? colours::text : colours::textDim));
            g.drawText (kindName (item->kind), area, juce::Justification::centredLeft, true);
            break;

        case colFormats:
            g.setColour (colours::textDim);
            g.drawText (item->formatsString(), area, juce::Justification::centredLeft, true);
            break;

        case colCurrent: money (item->currentPrice, item->lowConfidencePrice); break;
        case colList:    money (item->listPrice, item->lowConfidencePrice); break;
        default: break;
    }
}

juce::Component* PluginsPage::refreshComponentForCell (int row, int columnId, bool, juce::Component* existing)
{
    const auto* item = itemForRow (row);

    if (item == nullptr || (columnId != colPaid && columnId != colStatus))
    {
        delete existing;
        return nullptr;
    }

    if (columnId == colPaid)
    {
        auto* cell = dynamic_cast<PriceCell*> (existing);
        if (cell == nullptr)
        {
            delete existing;
            cell = new PriceCell (*this);
        }
        cell->update (row, *item);
        return cell;
    }

    auto* cell = dynamic_cast<StatusCell*> (existing);
    if (cell == nullptr)
    {
        delete existing;
        cell = new StatusCell (*this);
    }
    cell->update (row, *item);
    return cell;
}

void PluginsPage::selectRowFromCell (int row, const juce::MouseEvent& e)
{
    table.selectRowsBasedOnModifierKeys (row, e.mods, false);
}

void PluginsPage::cellClicked (int row, int, const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        table.selectRow (row);
        showRowMenu (row);
    }
}

void PluginsPage::cellDoubleClicked (int row, int columnId, const juce::MouseEvent&)
{
    if (const auto* item = itemForRow (row))
    {
        if (columnId == colCurrent)   editPrice (item->key, true);
        else if (columnId == colList) editPrice (item->key, false);
        else                          showInstallations (item->key);
    }
}

void PluginsPage::sortOrderChanged (int columnId, bool forwards)
{
    sortColumn = columnId;
    sortForwards = forwards;
    rebuildRows();
}

juce::String PluginsPage::getCellTooltip (int row, int columnId)
{
    const auto* item = itemForRow (row);
    if (item == nullptr)
        return {};

    if (columnId == colName)
    {
        juce::String tip = item->name;
        if (item->productIndex >= 0)
            tip << T ("\nDatenbank-Treffer: ") << juce::roundToInt (item->matchConfidence * 100.0f) << " %";
        if (item->releaseYear > 0)
            tip << T ("\nErschienen: ") << item->releaseYear;
        tip << "\n" << item->binaries.size() << T (" Installation(en), Doppelklick zeigt Details");
        return tip;
    }

    if ((columnId == colCurrent || columnId == colList) && item->includedInFl())
        return T ("In FL Studio enthalten, deshalb kein eigener Preis. Zählt nicht zum Sammlungswert.");

    if ((columnId == colCurrent || columnId == colList) && item->awaitingConfirmation())
        return T ("Zählt noch nicht zum Sammlungswert: Der Installer dieses Herstellers bringt alle Plugins mit. "
                  "Setze den Status auf Gekauft oder Bundle, wenn du es besitzt.");

    if ((columnId == colCurrent || columnId == colList) && item->lowConfidencePrice)
        return T ("Richtwert mit geringer Sicherheit – per Doppelklick eigenen Preis festlegen");

    if (columnId == colCurrent || columnId == colList)
        return T ("Doppelklick: Preis manuell festlegen");

    return {};
}

//==============================================================================
void PluginsPage::purchasePriceEdited (const juce::String& key, const juce::String& newText)
{
    const auto* item = model.findItem (key);
    if (item == nullptr)
        return;

    auto r = item->user;
    double value = 0.0;

    if (newText.trim().isEmpty())
    {
        r.purchasePrice = -1.0;
    }
    else if (text::parsePrice (newText, value))
    {
        r.purchasePrice = juce::jmax (0.0, value);
        if (r.ownership == Ownership::Unknown || r.ownership == Ownership::Free || r.ownership == Ownership::Trial)
            r.ownership = value > 0 ? Ownership::Purchased : Ownership::Free;
    }

    model.updateRecord (key, r);   // loest refresh() ueber den ChangeListener aus
}

void PluginsPage::ownershipEdited (const juce::String& key, Ownership o)
{
    const auto* item = model.findItem (key);
    if (item == nullptr)
        return;

    auto r = item->user;
    r.ownership = o;
    if (o == Ownership::Free && r.purchasePrice < 0)
        r.purchasePrice = 0.0;
    model.updateRecord (key, r);
}

void PluginsPage::editPrice (const juce::String& key, bool currentPrice)
{
    const auto* item = model.findItem (key);
    if (item == nullptr)
        return;

    const auto existing = currentPrice ? item->user.currentPriceOverride : item->user.listPriceOverride;
    const auto shown = currentPrice ? item->currentPrice : item->listPrice;

    overlay.askForText (currentPrice ? T ("Neupreis festlegen – ") + item->name : T ("Listenpreis festlegen – ") + item->name,
                        currentPrice ? T ("Aktueller regulärer Verkaufspreis in €. Leer lassen, um den Datenbankwert zu verwenden.")
                                     : T ("Regulärer Preis zum Release-Zeitpunkt in €. Leer lassen, um den Datenbankwert zu verwenden."),
                        existing >= 0 || shown >= 0 ? text::formatEditable (existing >= 0 ? existing : shown) : juce::String(),
                        [safe = juce::Component::SafePointer<PluginsPage> (this), key, currentPrice] (const juce::String& t)
                        {
                            if (safe == nullptr) return;
                            const auto* it = safe->model.findItem (key);
                            if (it == nullptr) return;

                            auto r = it->user;
                            double v = -1.0;
                            if (t.trim().isNotEmpty() && ! text::parsePrice (t, v))
                                return;

                            if (currentPrice) r.currentPriceOverride = v;
                            else              r.listPriceOverride = v;
                            safe->model.updateRecord (key, r);
                        });
}

void PluginsPage::showInstallations (const juce::String& key)
{
    const auto* item = model.findItem (key);
    if (item == nullptr)
        return;

    juce::String msg;
    if (item->productIndex >= 0)
    {
        const auto& p = model.getDatabase().getProducts()[(size_t) item->productIndex];
        msg << T ("Datenbank-Produkt: ") << p.vendor << " " << p.name << "  (ID " << p.id << ")\n";
        msg << T ("Preise in Datenbank: ") << p.currentPrice << " / " << p.originalPrice << " " << p.currency
            << T ("  ·  Sicherheit: ") << p.confidence << "\n\n";
    }
    else
    {
        msg << T ("Kein Datenbank-Produkt zugeordnet (Rechtsklick → Produkt zuordnen).\n\n");
    }

    for (auto& b : item->binaries)
    {
        msg << formatName (b.format) << T ("  ·  ") << b.name << T ("  ·  ") << (b.vendor.isNotEmpty() ? b.vendor : T ("Hersteller unbekannt")) << "\n";
        msg << (b.path.isNotEmpty() ? b.path : T ("(Pfad nicht bekannt)")) << "\n";
        msg << "Version: " << (b.version.isNotEmpty() ? b.version : T ("–")) << T ("  ·  Quelle: ") << trValue (b.source)
            << (b.uniqueId.isNotEmpty() ? T ("  ·  ID: ") + b.uniqueId : juce::String())
            << (b.is64Bit ? juce::String() : T ("  ·  32 Bit")) << "\n\n";
    }

    overlay.showMessage (item->name + T (" – Installationen"), msg.trimEnd());
}

void PluginsPage::showRowMenu (int row)
{
    const auto* item = itemForRow (row);
    if (item == nullptr)
        return;

    const auto key = item->key;
    const auto candidates = model.candidatesFor (key, 10);
    const auto& products = model.getDatabase().getProducts();

    juce::PopupMenu assign;
    for (size_t i = 0; i < candidates.size(); ++i)
    {
        const auto& p = products[(size_t) candidates[i].index];
        assign.addItem (1000 + (int) i, p.vendor + T (" – ") + p.name + "   (" + juce::String (juce::roundToInt (candidates[i].score * 100.0f)) + " %)",
                        true, candidates[i].index == item->productIndex);
    }
    if (candidates.empty())
        assign.addItem (-1, T ("Keine passenden Kandidaten"), false);
    assign.addSeparator();
    assign.addItem (20, T ("In Datenbank suchen …"));

    // Sammelaktion fuer alle gerade gefilterten Zeilen, z. B. ein ganzes Hersteller-Bundle
    juce::StringArray unsetKeys;
    for (int i = 0; i < getNumRows(); ++i)
        if (const auto* other = itemForRow (i))
            if (other->effectiveOwnership() == Ownership::Unknown)
                unsetKeys.add (other->key);

    juce::PopupMenu bulk;
    for (auto o : { Ownership::Purchased, Ownership::Bundle, Ownership::Free, Ownership::Trial })
        bulk.addItem (100 + (int) o, ownershipName (o));

    juce::PopupMenu menu;
    menu.addSectionHeader (item->name);
    menu.addSubMenu (T ("Produkt zuordnen"), assign);
    menu.addItem (2, T ("Zuordnung entfernen"), item->productIndex >= 0);
    menu.addItem (3, T ("Automatische Zuordnung wiederherstellen"));
    menu.addSeparator();
    menu.addItem (4, T ("Neupreis manuell festlegen …"));
    menu.addItem (5, T ("Listenpreis manuell festlegen …"));
    menu.addItem (6, T ("Kategorie ändern …"));
    menu.addItem (7, T ("Notiz bearbeiten …"));
    menu.addSeparator();
    menu.addSubMenu (trf ("Angezeigte ohne Status (%1) markieren als", { juce::String (unsetKeys.size()) }), bulk, ! unsetKeys.isEmpty());
    menu.addItem (8, item->user.hidden ? T ("Wieder einblenden") : T ("Ausblenden (nicht mitrechnen)"));
    menu.addItem (9, T ("Installationen anzeigen …"));
    menu.addItem (10, T ("Im Explorer zeigen"), ! item->binaries.isEmpty() && item->binaries.getFirst().path.isNotEmpty());

    juce::Component::SafePointer<PluginsPage> safe (this);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&table).withMousePosition(),
                        [safe, key, candidates, unsetKeys] (int result)
    {
        if (safe == nullptr || result == 0)
            return;

        auto& self = *safe;
        const auto* it = self.model.findItem (key);
        if (it == nullptr)
            return;

        const auto& prods = self.model.getDatabase().getProducts();

        if (result >= 1000)
        {
            const auto idx = (size_t) (result - 1000);
            if (idx < candidates.size())
                self.model.assignProduct (key, prods[(size_t) candidates[idx].index].id);
            return;
        }

        if (result >= 100)
        {
            self.model.setOwnershipForUnset (unsetKeys, (Ownership) (result - 100));
            return;
        }

        switch (result)
        {
            case 2: self.model.assignProduct (key, "-"); break;
            case 3: self.model.assignProduct (key, {}); break;
            case 4: self.editPrice (key, true); break;
            case 5: self.editPrice (key, false); break;

            case 6:
                self.overlay.askForText (T ("Kategorie ändern – ") + it->name,
                                         T ("z. B. Synthesizer, EQ, Kompressor, Reverb, Mastering. Leer = automatisch."),
                                         it->user.categoryOverride,
                                         [safe, key] (const juce::String& t)
                                         {
                                             if (safe == nullptr) return;
                                             if (const auto* i = safe->model.findItem (key))
                                             {
                                                 auto r = i->user;
                                                 r.categoryOverride = t.trim();
                                                 safe->model.updateRecord (key, r);
                                             }
                                         });
                break;

            case 7:
                self.overlay.askForText (T ("Notiz – ") + it->name, T ("Freitext, z. B. Lizenzinfo, Bundle-Name oder Kaufquelle."),
                                         it->user.note,
                                         [safe, key] (const juce::String& t)
                                         {
                                             if (safe == nullptr) return;
                                             if (const auto* i = safe->model.findItem (key))
                                             {
                                                 auto r = i->user;
                                                 r.note = t.trim();
                                                 safe->model.updateRecord (key, r);
                                             }
                                         });
                break;

            case 8:
            {
                auto r = it->user;
                r.hidden = ! r.hidden;
                self.model.updateRecord (key, r);
                break;
            }

            case 9: self.showInstallations (key); break;

            case 10:
                juce::File (it->binaries.getFirst().path).revealToUser();
                break;

            case 20:
                self.overlay.askForText (T ("Produkt in Datenbank suchen"), T ("Produktname eingeben (z. B. \"Pro-Q 3\" oder \"Diva\")."),
                                         it->name,
                                         [safe, key] (const juce::String& query)
                                         {
                                             if (safe == nullptr) return;
                                             auto results = safe->model.searchProducts (query, 12);
                                             if (results.empty())
                                             {
                                                 safe->overlay.showMessage (T ("Keine Treffer"),
                                                     T ("Kein Produkt gefunden. Du kannst eigene Produkte in der eigenen Preisdatenbank "
                                                        "anlegen (Einstellungen → Eigene Preisdatenbank öffnen)."));
                                                 return;
                                             }

                                             juce::PopupMenu m;
                                             const auto& ps = safe->model.getDatabase().getProducts();
                                             for (size_t i = 0; i < results.size(); ++i)
                                                 m.addItem ((int) i + 1, ps[(size_t) results[i].index].vendor + T (" – ") + ps[(size_t) results[i].index].name);

                                             m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&safe->table),
                                                              [safe, key, results] (int r)
                                             {
                                                 if (safe == nullptr || r <= 0 || r > (int) results.size()) return;
                                                 const auto& all = safe->model.getDatabase().getProducts();
                                                 safe->model.assignProduct (key, all[(size_t) results[(size_t) r - 1].index].id);
                                             });
                                         });
                break;

            default: break;
        }
    });
}

//==============================================================================
void PluginsPage::paint (juce::Graphics& g)
{
    drawCard (g, table.getBounds().toFloat().expanded (1.0f));
}

void PluginsPage::resized()
{
    auto r = getLocalBounds();
    auto bar = r.removeFromTop (40);

    search.setBounds (bar.removeFromLeft (juce::jmin (420, bar.getWidth() / 3)));
    bar.removeFromLeft (10);
    filterBox.setBounds (bar.removeFromLeft (190));
    bar.removeFromLeft (10);
    vendorBox.setBounds (bar.removeFromLeft (200));
    bar.removeFromLeft (10);

    if (categoryChip.isVisible())
    {
        categoryChip.setBounds (bar.removeFromLeft (juce::jmin (220, bar.getWidth() / 2)));
        bar.removeFromLeft (10);
    }

    countLabel.setBounds (bar);

    r.removeFromTop (12);
    table.setBounds (r.reduced (1));
}

} // namespace pvm::ui
