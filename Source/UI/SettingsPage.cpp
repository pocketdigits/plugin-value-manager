#include "SettingsPage.h"
#include "../Core/TextUtils.h"

namespace pvm::ui
{

SettingsPage::SettingsPage (CollectionModel& m, Overlay& o) : model (m), overlay (o)
{
    folderList.setModel (this);
    folderList.setRowHeight (30);
    addAndMakeVisible (folderList);

    addFolderButton.setButtonText (T ("Ordner hinzufügen …"));
    addFolderButton.onClick = [this] { addFolder(); };
    addAndMakeVisible (addFolderButton);

    removeFolderButton.setButtonText (T ("Entfernen"));
    removeFolderButton.onClick = [this] { removeSelectedFolder(); };
    addAndMakeVisible (removeFolderButton);

    pathHelpButton.setButtonText (T ("Wo finde ich meine Pfade?"));
    pathHelpButton.onClick = [this] { showPathHelp(); };
    addAndMakeVisible (pathHelpButton);

    updateToggle.setButtonText (T ("Einmal täglich nach Updates und neuen Preisen suchen"));
    updateToggle.setTooltip (T ("Lädt von GitHub nur die neueste Versionsnummer und die aktuelle Preisliste. Es werden keine Daten über dich oder deine Plugins gesendet."));
    updateToggle.onClick = [this]
    {
        model.getSettings().checkForUpdates = updateToggle.getToggleState();
        model.saveSettings();
        model.getUpdates().sendChangeMessage();
        model.getUpdates().checkIfDue();
    };
    addAndMakeVisible (updateToggle);

    updateButton.onClick = [this]
    {
        auto& updates = model.getUpdates();
        if (updates.isUpdateAvailable()) UpdateChecker::downloadPage().launchInDefaultBrowser();
        else                             updates.checkNow();
    };
    addAndMakeVisible (updateButton);

    updateInfoLabel.setFont (font (13.0f));
    addAndMakeVisible (updateInfoLabel);

    useFlToggle.setButtonText (T ("FL-Studio-Plugin-Datenbank einbeziehen (enthält auch FLs eigene Suchpfade)"));
    useFlToggle.onClick = [this]
    {
        model.getSettings().useFlDatabase = useFlToggle.getToggleState();
        model.settingsChanged();
    };
    addAndMakeVisible (useFlToggle);

    showFlToggle.setButtonText (T ("FL Studios eigene Plugins anzeigen"));
    showFlToggle.setTooltip (T ("Fruity- und andere in FL Studio enthaltene Plugins werden automatisch erkannt. Sie haben keinen eigenen Preis und zählen nicht zum Sammlungswert."));
    showFlToggle.onClick = [this]
    {
        model.getSettings().showFlPlugins = showFlToggle.getToggleState();
        model.settingsChanged();
    };
    addAndMakeVisible (showFlToggle);

    flPathLabel.setFont (font (12.5f));
    flPathLabel.setColour (juce::Label::textColourId, colours::textDim);
    addAndMakeVisible (flPathLabel);

    flFolderButton.setButtonText (T ("Pfad ändern …"));
    flFolderButton.onClick = [this] { chooseFlFolder(); };
    addAndMakeVisible (flFolderButton);

    languageLabel.setText (T ("Sprache"), juce::dontSendNotification);
    languageLabel.setFont (font (13.5f));
    addAndMakeVisible (languageLabel);

    languageBox.addItem (T ("Automatisch (Systemsprache)"), 1);
    languageBox.addItem ("Deutsch", 2);
    languageBox.addItem ("English", 3);
    languageBox.onChange = [this]
    {
        const auto id = languageBox.getSelectedId();
        const juce::String value = id == 2 ? "de" : (id == 3 ? "en" : "auto");
        auto& s = model.getSettings();
        if (value == s.language)
            return;

        s.language = value;
        model.settingsChanged();
        if (onLanguageChanged)
            onLanguageChanged();
    };
    addAndMakeVisible (languageBox);

    usdLabel.setText (T ("1 USD in €"), juce::dontSendNotification);
    gbpLabel.setText (T ("1 GBP in €"), juce::dontSendNotification);
    for (auto* l : { &usdLabel, &gbpLabel })
    {
        l->setFont (font (13.5f));
        addAndMakeVisible (l);
    }

    for (auto* e : { &usdEditor, &gbpEditor })
    {
        e->setFont (font (14.0f));
        e->setIndents (10, 7);
        e->setInputRestrictions (8, "0123456789.,");
        e->onReturnKey = [this] { applyRates(); };
        e->onFocusLost = [this] { applyRates(); };
        addAndMakeVisible (e);
    }

    importButton.setButtonText (T ("Kaufbelege importieren (CSV) …"));
    importButton.setColour (juce::TextButton::buttonColourId, colours::accent);
    importButton.onClick = [this] { importReceipts(); };

    exportButton.setButtonText (T ("Sammlung exportieren (CSV) …"));
    exportButton.onClick = [this] { exportCollection(); };

    openUserDbButton.setButtonText (T ("Eigene Preisdatenbank öffnen"));
    openUserDbButton.onClick = [this] { model.ensureUserDatabaseFile().startAsProcess(); };

    reloadDbButton.setButtonText (T ("Preisdatenbank neu laden"));
    reloadDbButton.onClick = [this] { model.reloadDatabase(); };

    openDataFolderButton.setButtonText (T ("Datenordner öffnen"));
    openDataFolderButton.onClick = [this]
    {
        auto f = model.getDataFolder();
        f.createDirectory();
        f.startAsProcess();
    };

    for (auto* b : { &importButton, &exportButton, &openUserDbButton, &reloadDbButton, &openDataFolderButton })
        addAndMakeVisible (b);

    dbInfoLabel.setFont (font (12.5f));
    dbInfoLabel.setColour (juce::Label::textColourId, colours::textDim);
    dbInfoLabel.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (dbInfoLabel);

    refresh();
}

void SettingsPage::refresh()
{
    const auto& s = model.getSettings();

    folderRows.clear();
    for (auto& f : PluginScanner::getDefaultFolders())
        folderRows.push_back ({ f.getFullPathName(), false, true });
    for (auto& f : s.customFolders)
        folderRows.push_back ({ f, true, juce::File::isAbsolutePath (f) && juce::File (f).isDirectory() });

    folderList.updateContent();
    folderList.repaint();

    useFlToggle.setToggleState (s.useFlDatabase, juce::dontSendNotification);
    showFlToggle.setToggleState (s.showFlPlugins, juce::dontSendNotification);
    languageBox.setSelectedId (s.language == "de" ? 2 : (s.language == "en" ? 3 : 1), juce::dontSendNotification);

    const auto flFolder = model.getFlDatabaseFolder();
    flPathLabel.setText ((flFolder.isDirectory() ? T ("✓ ") : T ("✗ nicht gefunden: ")) + flFolder.getFullPathName(),
                         juce::dontSendNotification);

    if (! usdEditor.hasKeyboardFocus (true))
        usdEditor.setText (text::formatEditable (s.usdToEur, 3), false);
    if (! gbpEditor.hasKeyboardFocus (true))
        gbpEditor.setText (text::formatEditable (s.gbpToEur, 3), false);

    refreshUpdateInfo();

    const auto& db = model.getDatabase();
    dbInfoLabel.setText (T ("Preisdatenbank: ") + juce::String ((int) db.getProducts().size()) + T (" Produkte")
                             + (db.getUpdatedLabel().isNotEmpty() ? T (" · Stand ") + db.getUpdatedLabel() : juce::String())
                             + (model.usesOnlinePrices() ? T (" · online aktualisiert") : juce::String())
                             + T ("\nDatenbankpreise sind Richtwerte (reguläre Preise ohne Rabatt) und können veraltet sein. "
                                  "Eigene Werte in der eigenen Preisdatenbank oder direkt in der Liste haben Vorrang.\n"
                                  "Gespeichert in: ") + model.getDataFolder().getFullPathName(),
                         juce::dontSendNotification);
}

void SettingsPage::refreshUpdateInfo()
{
    auto& updates = model.getUpdates();
    const auto state = updates.getState();
    const auto available = updates.isUpdateAvailable();

    auto info = trf ("Installiert: Version %1", { UpdateChecker::currentVersion() });
    if (state == UpdateChecker::State::checking)       info << T ("  ·  Suche läuft …");
    else if (available)                                info << trf ("  ·  Version %1 ist verfügbar", { updates.getLatestVersion() });
    else if (state == UpdateChecker::State::failed)    info << T ("  ·  Prüfung fehlgeschlagen (keine Verbindung?)");
    else if (updates.getLatestVersion().isNotEmpty())  info << T ("  ·  aktuell");

    updateInfoLabel.setText (info, juce::dontSendNotification);
    updateInfoLabel.setColour (juce::Label::textColourId, available ? colours::green : colours::textDim);
    updateToggle.setToggleState (model.getSettings().checkForUpdates, juce::dontSendNotification);
    updateButton.setButtonText (available ? T ("Zum Download …") : T ("Jetzt prüfen"));
    updateButton.setEnabled (state != UpdateChecker::State::checking);
}

void SettingsPage::showPathHelp()
{
    overlay.showMessage (T ("Plugin-Pfade finden und hinzufügen"),
        T ("Meistens musst du nichts tun: Die Standardordner und alles, was FL Studio schon gescannt hat, werden automatisch erfasst.\n\n"
           "Fehlt trotzdem ein Plugin?\n\n"
           "1.  Öffne in FL Studio: Options → Manage plugins.\n"
           "2.  Unter „Plugin search paths“ stehen die Ordner, die FL Studio durchsucht.\n"
           "3.  Klicke dort auf „Find installed plugins“ und warte, bis der Scan fertig ist.\n"
           "4.  Klicke hier im Plugin oben rechts auf „Neu scannen“.\n\n"
           "Immer noch nicht da? Dann klicke auf „Ordner hinzufügen“ und wähle den Ordner, in dem die .dll-, .vst3- oder .clap-Datei liegt. Danach „Neu scannen“.\n\n"
           "Nicht nötig sind der Programmordner von FL Studio und ganz „C:\\Program Files“: FLs eigene Plugins werden automatisch erkannt.\n\n"
           "Steht ein Plugin in der Liste, hat aber keinen Preis, liegt das nicht am Pfad: Dann fehlt es in der Preisdatenbank. "
           "Trage den Preis per Doppelklick in der Spalte „Neupreis“ ein."));
}

void SettingsPage::applyRates()
{
    auto& s = model.getSettings();
    double usd = 0, gbp = 0;
    bool changed = false;

    if (text::parsePrice (usdEditor.getText(), usd) && usd > 0.01 && usd < 100 && std::abs (usd - s.usdToEur) > 1e-6)
    {
        s.usdToEur = usd;
        changed = true;
    }

    if (text::parsePrice (gbpEditor.getText(), gbp) && gbp > 0.01 && gbp < 100 && std::abs (gbp - s.gbpToEur) > 1e-6)
    {
        s.gbpToEur = gbp;
        changed = true;
    }

    if (changed)
        model.settingsChanged();
}

//==============================================================================
int SettingsPage::getNumRows()
{
    return (int) folderRows.size();
}

void SettingsPage::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= (int) folderRows.size())
        return;

    const auto& f = folderRows[(size_t) row];

    if (selected)
    {
        g.setColour (colours::accent.withAlpha (0.2f));
        g.fillRoundedRectangle (juce::Rectangle<int> (width, height).toFloat().reduced (2.0f, 1.0f), 6.0f);
    }

    auto r = juce::Rectangle<int> (width, height).reduced (10, 0);

    auto tag = r.removeFromRight (110).withSizeKeepingCentre (104, 20).toFloat();
    g.setColour ((f.custom ? colours::cyan : colours::textDim).withAlpha (0.15f));
    g.fillRoundedRectangle (tag, 10.0f);
    g.setColour (f.custom ? colours::cyan : colours::textDim);
    g.setFont (font (11.0f, true));
    g.drawText (f.custom ? T ("EIGENER ORDNER") : T ("STANDARD"), tag, juce::Justification::centred);

    g.setColour (f.exists ? colours::text : colours::red);
    g.setFont (font (13.5f));
    g.drawText (f.path + (f.exists ? juce::String() : T ("  (nicht gefunden)")), r, juce::Justification::centredLeft, true);
}

void SettingsPage::addFolder()
{
    chooser = std::make_unique<juce::FileChooser> (T ("Plugin-Ordner auswählen"),
                                                   juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory));

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
    {
        auto dir = fc.getResult();
        if (! dir.isDirectory())
            return;

        model.getSettings().customFolders.addIfNotAlreadyThere (dir.getFullPathName());
        model.settingsChanged();
        refresh();

        overlay.showMessage (T ("Ordner hinzugefügt"),
                             dir.getFullPathName() + T ("\n\nStarte oben rechts „Neu scannen“, um die Plugins in diesem Ordner zu erfassen."));
    });
}

void SettingsPage::removeSelectedFolder()
{
    auto row = folderList.getSelectedRow();
    if (row < 0 || row >= (int) folderRows.size())
        return;

    if (! folderRows[(size_t) row].custom)
    {
        overlay.showMessage (T ("Standardordner"),
                             T ("Standardordner werden immer durchsucht und können nicht entfernt werden. "
                                "Nicht benötigte Plugins kannst du in der Plugin-Liste per Rechtsklick ausblenden."));
        return;
    }

    model.getSettings().customFolders.removeString (folderRows[(size_t) row].path);
    model.settingsChanged();
    refresh();
}

void SettingsPage::chooseFlFolder()
{
    chooser = std::make_unique<juce::FileChooser> (T ("FL-Studio-Ordner \"Plugin database\\Installed\" auswählen"),
                                                   model.getFlDatabaseFolder());

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
    {
        auto dir = fc.getResult();
        if (! dir.isDirectory())
            return;

        model.getSettings().flDatabaseFolder = dir == PluginScanner::getDefaultFlDatabaseFolder() ? juce::String() : dir.getFullPathName();
        model.settingsChanged();
        refresh();
    });
}

void SettingsPage::importReceipts()
{
    chooser = std::make_unique<juce::FileChooser> (T ("Kaufbelege (CSV) auswählen"),
                                                   juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                                                   "*.csv;*.txt");

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (! file.existsAsFile())
            return;

        juce::String report;
        model.importReceipts (file, report);
        overlay.showMessage (T ("Import der Kaufbelege"), report);
    });
}

void SettingsPage::exportCollection()
{
    chooser = std::make_unique<juce::FileChooser> (T ("Sammlung exportieren"),
                                                   juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                                       .getChildFile (T ("Plugin-Sammlung ") + juce::Time::getCurrentTime().formatted ("%Y-%m-%d") + ".csv"),
                                                   "*.csv");

    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file == juce::File())
            return;

        if (! file.hasFileExtension ("csv"))
            file = file.withFileExtension ("csv");

        if (model.exportCsv (file))
            overlay.showMessage (T ("Export abgeschlossen"), file.getFullPathName());
        else
            overlay.showMessage (T ("Export fehlgeschlagen"), T ("Die Datei konnte nicht geschrieben werden:\n") + file.getFullPathName());
    });
}

//==============================================================================
void SettingsPage::paint (juce::Graphics& g)
{
    auto drawSection = [&g] (juce::Rectangle<int> card, const juce::String& title, const juce::String& subtitle)
    {
        drawCard (g, card.toFloat());
        g.setColour (colours::text);
        g.setFont (font (15.0f, true));
        g.drawText (title, card.getX() + 18, card.getY() + 14, card.getWidth() - 36, 22, juce::Justification::centredLeft);
        g.setColour (colours::textDim);
        g.setFont (font (12.5f));
        g.drawText (subtitle, card.getX() + 18, card.getY() + 36, card.getWidth() - 36, 18, juce::Justification::centredLeft, true);
    };

    drawSection (foldersCard, T ("Plugin-Ordner"),
                 T ("Diese Ordner werden beim Scan durchsucht (VST2, VST3, CLAP). Plugins werden dabei nicht geladen."));
    drawSection (updatesCard, T ("Updates"), {});
    drawSection (sourcesCard, T ("Sprache, Quellen & Währung"),
                 T ("Datenbankpreise in USD/GBP werden mit diesen Kursen in Euro umgerechnet."));
    drawSection (dataCard, T ("Kaufbelege & Daten"),
                 T ("CSV mit Spalten wie Produkt; Hersteller; Preis; Datum; Shop – Trennzeichen ; oder ,"));
}

void SettingsPage::resized()
{
    auto r = getLocalBounds();
    const int gap = 14;

    auto right = r.removeFromRight (juce::jlimit (320, 440, r.getWidth() * 2 / 5));
    r.removeFromRight (gap);

    // Ordner (links)
    updatesCard = r.removeFromBottom (112);
    r.removeFromBottom (gap);
    auto u = updatesCard.reduced (18, 0).withTrimmedTop (42).withTrimmedBottom (12);
    updateButton.setBounds (u.removeFromRight (140).withSizeKeepingCentre (140, 36));
    u.removeFromRight (10);
    updateInfoLabel.setBounds (u.removeFromTop (26));
    updateToggle.setBounds (u);

    foldersCard = r;
    auto f = foldersCard.reduced (18, 0).withTrimmedTop (64).withTrimmedBottom (16);
    auto buttons = f.removeFromBottom (36);
    addFolderButton.setBounds (buttons.removeFromLeft (180));
    buttons.removeFromLeft (10);
    removeFolderButton.setBounds (buttons.removeFromLeft (100));
    buttons.removeFromLeft (10);
    pathHelpButton.setBounds (buttons.removeFromLeft (juce::jmin (220, buttons.getWidth())));
    f.removeFromBottom (12);
    folderList.setBounds (f);

    // Quellen (rechts oben)
    sourcesCard = right.removeFromTop (juce::jmin (296, right.getHeight() / 2 - gap / 2));
    auto s = sourcesCard.reduced (18, 0).withTrimmedTop (64);

    auto langRow = s.removeFromTop (34);
    languageLabel.setBounds (langRow.removeFromLeft (90));
    languageBox.setBounds (langRow.removeFromLeft (juce::jmin (260, langRow.getWidth())));
    s.removeFromTop (8);
    useFlToggle.setBounds (s.removeFromTop (34));
    auto flRow = s.removeFromTop (30);
    flFolderButton.setBounds (flRow.removeFromRight (120));
    flPathLabel.setBounds (flRow.withTrimmedRight (8));
    showFlToggle.setBounds (s.removeFromTop (34));
    s.removeFromTop (6);

    auto usdRow = s.removeFromTop (34);
    usdLabel.setBounds (usdRow.removeFromLeft (90));
    usdEditor.setBounds (usdRow.removeFromLeft (90));
    usdRow.removeFromLeft (20);
    gbpLabel.setBounds (usdRow.removeFromLeft (90));
    gbpEditor.setBounds (usdRow.removeFromLeft (90));

    right.removeFromTop (gap);

    // Daten (rechts unten)
    dataCard = right;
    auto d = dataCard.reduced (18, 0).withTrimmedTop (64).withTrimmedBottom (16);
    importButton.setBounds (d.removeFromTop (36));
    d.removeFromTop (8);
    exportButton.setBounds (d.removeFromTop (36));
    d.removeFromTop (8);
    auto row = d.removeFromTop (36);
    openUserDbButton.setBounds (row.removeFromLeft (row.getWidth() / 2 - 4));
    row.removeFromLeft (8);
    reloadDbButton.setBounds (row);
    d.removeFromTop (8);
    openDataFolderButton.setBounds (d.removeFromTop (36));
    d.removeFromTop (10);
    dbInfoLabel.setBounds (d);
}

} // namespace pvm::ui
