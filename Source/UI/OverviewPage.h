#pragma once

#include "Widgets.h"
#include "../Core/CollectionModel.h"

namespace pvm::ui
{

class OverviewPage : public juce::Component
{
public:
    explicit OverviewPage (CollectionModel& model);

    void refresh();
    void resized() override;

    std::function<void (const juce::String&)> onVendorClicked, onCategoryClicked;

private:
    CollectionModel& model;

    StatCard currentCard, originalCard, spentCard, savingsCard, freeCard;
    BarChart vendorChart, categoryChart;
    InfoCard collectionCard;
};

} // namespace pvm::ui
