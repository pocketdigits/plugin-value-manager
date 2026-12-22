#pragma once

#include "Widgets.h"
#include "../Core/CollectionModel.h"

namespace pvm::ui
{

/** Durchsuch- und filterbare Plugin-Liste mit editierbarem Kaufpreis und Status. */
class PluginsPage : public juce::Component,
                    private juce::TableListBoxModel
{
public:
    PluginsPage (CollectionModel& model, Overlay& overlay);

    void refresh();
    void showVendor (const juce::String& vendor);
    void showCategory (const juce::String& category);

    void resized() override;
    void paint (juce::Graphics&) override;

    // von den Zellen-Komponenten aufgerufen
    void purchasePriceEdited (const juce::String& key, const juce::String& text);
    void ownershipEdited (const juce::String& key, Ownership o);
    void selectRowFromCell (int row, const juce::MouseEvent& e);
    void showRowMenu (int row);

private:
    enum Columns { colName = 1, colVendor, colCategory, colKind, colFormats, colCurrent, colList, colPaid, colStatus };
    enum Filters { filterAll = 1, filterInstruments, filterEffects, filterUnmatched, filterNoPurchase, filterFree, filterPurchased, filterHidden, filterUnconfirmed };

    int getNumRows() override;
    void paintRowBackground (juce::Graphics&, int row, int width, int height, bool selected) override;
    void paintCell (juce::Graphics&, int row, int columnId, int width, int height, bool selected) override;
    juce::Component* refreshComponentForCell (int row, int columnId, bool selected, juce::Component* existing) override;
    void cellClicked (int row, int columnId, const juce::MouseEvent&) override;
    void cellDoubleClicked (int row, int columnId, const juce::MouseEvent&) override;
    void sortOrderChanged (int columnId, bool forwards) override;
    juce::String getCellTooltip (int row, int columnId) override;

    void rebuildRows();
    void rebuildVendorList();
    const CollectionItem* itemForRow (int row) const;
    void editPrice (const juce::String& key, bool currentPrice);
    void showInstallations (const juce::String& key);

    CollectionModel& model;
    Overlay& overlay;

    juce::TextEditor search;
    juce::ComboBox filterBox, vendorBox;
    juce::Label countLabel;
    juce::TextButton categoryChip;
    juce::TableListBox table;

    std::vector<int> rows;
    juce::String categoryFilter;
    int sortColumn = colCurrent;
    bool sortForwards = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginsPage)
};

} // namespace pvm::ui
