#pragma once

#include "PluginProcessor.h"
#include "UI/Theme.h"
#include "UI/Widgets.h"
#include "UI/OverviewPage.h"
#include "UI/PluginsPage.h"
#include "UI/SettingsPage.h"

class PluginValueManagerEditor : public juce::AudioProcessorEditor,
                                 private juce::ChangeListener,
                                 private juce::Timer
{
public:
    explicit PluginValueManagerEditor (PluginValueManagerProcessor&);
    ~PluginValueManagerEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void showPage (int index);
    void refreshAll();
    void updateStatus();

    /** Baut Seiten und Texte neu auf (nach einem Sprachwechsel). */
    void buildPages();
    void applyTexts();

    /** Hinweisleiste "Neue Version verfuegbar" unter der Kopfzeile. */
    void updateBanner();

    void writeSnapshots();   // nur mit Umgebungsvariable PVM_SNAPSHOT_DIR (Marketing-Screenshots)

    juce::File snapshotDir;
    bool snapshotsDone = false;

    PluginValueManagerProcessor& processor;
    pvm::CollectionModel& model;

    pvm::ui::Theme theme;   // muss vor allen Komponenten deklariert sein
    juce::TooltipWindow tooltips { this, 600 };

    juce::TextButton navOverview, navPlugins, navSettings, scanButton;
    juce::Label statusLabel;

    juce::Label bannerLabel;
    juce::TextButton bannerDownload, bannerLater;
    bool bannerVisible = false;
    juce::Rectangle<int> bannerArea;

    double progressValue = -1.0;
    juce::ProgressBar progressBar { progressValue };

    std::unique_ptr<pvm::ui::Overlay> overlay;
    std::unique_ptr<pvm::ui::OverviewPage> overviewPage;
    std::unique_ptr<pvm::ui::PluginsPage> pluginsPage;
    std::unique_ptr<pvm::ui::SettingsPage> settingsPage;

    int currentPage = 0;
    juce::Rectangle<int> headerArea, footerArea, brandArea, totalArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginValueManagerEditor)
};
