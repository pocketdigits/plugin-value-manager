#pragma once

#include "Widgets.h"
#include "../Core/CollectionModel.h"

namespace pvm::ui
{

class SettingsPage : public juce::Component,
                     private juce::ListBoxModel
{
public:
    SettingsPage (CollectionModel& model, Overlay& overlay);

    void refresh();
    void showPathHelp();   ///< Kurzanleitung zu den Plugin-Pfaden
    void paint (juce::Graphics&) override;

    /** Wird nach einer Sprachaenderung aufgerufen (der Editor baut dann die Oberflaeche neu auf). */
    std::function<void()> onLanguageChanged;
    void resized() override;

private:
    int getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;

    void addFolder();
    void removeSelectedFolder();
    void chooseFlFolder();
    void importReceipts();
    void exportCollection();
    void applyRates();
    void refreshUpdateInfo();

    CollectionModel& model;
    Overlay& overlay;
    std::unique_ptr<juce::FileChooser> chooser;

    struct FolderRow { juce::String path; bool custom = false; bool exists = true; };
    std::vector<FolderRow> folderRows;

    juce::ListBox folderList;
    juce::TextButton addFolderButton, removeFolderButton, pathHelpButton;
    juce::ToggleButton useFlToggle;
    juce::Label flPathLabel;
    juce::TextButton flFolderButton;

    juce::Label languageLabel;
    juce::ComboBox languageBox;

    juce::Label usdLabel, gbpLabel;
    juce::TextEditor usdEditor, gbpEditor;

    juce::TextButton importButton, exportButton, openUserDbButton, reloadDbButton, openDataFolderButton;
    juce::Label dbInfoLabel;

    juce::ToggleButton updateToggle, showFlToggle;
    juce::TextButton updateButton;
    juce::Label updateInfoLabel;

    juce::Rectangle<int> foldersCard, updatesCard, sourcesCard, dataCard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SettingsPage)
};

} // namespace pvm::ui
