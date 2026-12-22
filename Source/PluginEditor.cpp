#include "PluginEditor.h"
#include "Core/TextUtils.h"

using namespace pvm::ui;

PluginValueManagerEditor::PluginValueManagerEditor (PluginValueManagerProcessor& p)
    : AudioProcessorEditor (p),
      processor (p),
      model (p.getModel())
{
    setLookAndFeel (&theme);

    int index = 0;
    for (auto* b : { &navOverview, &navPlugins, &navSettings })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (1001);
        b->setColour (juce::TextButton::buttonColourId, colours::panel);
        const int page = index++;
        b->onClick = [this, page] { showPage (page); };
        addAndMakeVisible (b);
    }

    scanButton.setColour (juce::TextButton::buttonColourId, colours::accent);
    scanButton.onClick = [this] { model.startScan(); updateStatus(); };
    addAndMakeVisible (scanButton);

    statusLabel.setFont (font (12.5f));
    statusLabel.setColour (juce::Label::textColourId, colours::textDim);
    addAndMakeVisible (statusLabel);
    addChildComponent (progressBar);

    bannerLabel.setFont (font (14.0f, true));
    bannerDownload.setColour (juce::TextButton::buttonColourId, colours::accent);
    bannerDownload.onClick = [] { pvm::UpdateChecker::downloadPage().launchInDefaultBrowser(); };
    bannerLater.onClick = [this] { model.getUpdates().dismissBanner(); };
    addChildComponent (bannerLabel);
    addChildComponent (bannerDownload);
    addChildComponent (bannerLater);

    buildPages();
    model.addChangeListener (this);
    model.getUpdates().addChangeListener (this);

    setResizable (true, true);
    setResizeLimits (980, 640, 2600, 1700);
    setSize (processor.lastWidth, processor.lastHeight);

    showPage (juce::jlimit (0, 2, processor.lastPage));
    updateStatus();

    // Erster Start ohne gespeicherte Daten: automatisch scannen
    if (! model.hasScanData() && ! model.isScanning())
        model.startScan();

    const auto snapEnv = juce::SystemStats::getEnvironmentVariable ("PVM_SNAPSHOT_DIR", {});
    if (snapEnv.isNotEmpty() && juce::JUCEApplicationBase::isStandaloneApp())
        snapshotDir = juce::File (snapEnv);

    if (snapshotDir == juce::File())
        model.getUpdates().checkIfDue();
    else if (juce::SystemStats::getEnvironmentVariable ("PVM_TEST_VERSION", {}).isNotEmpty())
        model.getUpdates().checkNow();

    startTimerHz (4);
}

PluginValueManagerEditor::~PluginValueManagerEditor()
{
    model.getUpdates().removeChangeListener (this);
    model.removeChangeListener (this);
    settingsPage.reset();
    pluginsPage.reset();
    overviewPage.reset();
    overlay.reset();
    setLookAndFeel (nullptr);
}

void PluginValueManagerEditor::buildPages()
{
    // alte Seiten zuerst entfernen (sie halten eine Referenz auf das Overlay)
    settingsPage.reset();
    pluginsPage.reset();
    overviewPage.reset();
    overlay = std::make_unique<Overlay>();

    overviewPage = std::make_unique<OverviewPage> (model);
    pluginsPage  = std::make_unique<PluginsPage> (model, *overlay);
    settingsPage = std::make_unique<SettingsPage> (model, *overlay);

    overviewPage->onVendorClicked = [this] (const juce::String& v) { pluginsPage->showVendor (v); showPage (1); };
    overviewPage->onCategoryClicked = [this] (const juce::String& c) { pluginsPage->showCategory (c); showPage (1); };

    settingsPage->onLanguageChanged = [safe = juce::Component::SafePointer<PluginValueManagerEditor> (this)]
    {
        // asynchron, weil die Einstellungsseite dabei selbst ersetzt wird
        juce::MessageManager::callAsync ([safe]
        {
            if (safe == nullptr) return;
            safe->buildPages();
            safe->showPage (2);
            safe->updateStatus();
            safe->repaint();
        });
    };

    addChildComponent (*overviewPage);
    addChildComponent (*pluginsPage);
    addChildComponent (*settingsPage);
    addChildComponent (*overlay);   // zuletzt, damit es ueber allem liegt
    sendLookAndFeelChange();

    applyTexts();

    if (! getLocalBounds().isEmpty())
    {
        resized();
        showPage (currentPage);
    }
}

void PluginValueManagerEditor::applyTexts()
{
    navOverview.setButtonText (T ("Übersicht"));
    navPlugins.setButtonText (T ("Plugins"));
    navSettings.setButtonText (T ("Einstellungen"));
    scanButton.setTooltip (T ("Durchsucht Plugin-Ordner und FL-Studio-Datenbank. Plugins werden dabei nicht geladen."));
    updateStatus();
    updateBanner();
}

void PluginValueManagerEditor::updateBanner()
{
    auto& updates = model.getUpdates();
    const bool show = updates.shouldShowBanner();

    bannerLabel.setText (pvm::trf ("Version %1 ist verfügbar (du hast %2).",
                              { updates.getLatestVersion(), pvm::UpdateChecker::currentVersion() }),
                         juce::dontSendNotification);
    bannerDownload.setButtonText (T ("Zum Download …"));
    bannerLater.setButtonText (T ("Ausblenden"));

    bannerLabel.setVisible (show);
    bannerDownload.setVisible (show);
    bannerLater.setVisible (show);

    if (show != bannerVisible)
    {
        bannerVisible = show;
        resized();
        repaint();
    }
}

void PluginValueManagerEditor::writeSnapshots()
{
    snapshotsDone = true;
    snapshotDir.createDirectory();

    // optional andere Sprache nur fuer die Screenshots (wird nicht gespeichert)
    const auto lang = juce::SystemStats::getEnvironmentVariable ("PVM_SNAPSHOT_LANG", {});
    if (lang == "de" || lang == "en")
    {
        pvm::setLanguage (pvm::languageFromSetting (lang));
        model.refreshTexts();
        buildPages();
    }

    const float scale = (float) juce::SystemStats::getEnvironmentVariable ("PVM_SNAPSHOT_SCALE", "2.4").getDoubleValue();
    auto save = [this, scale] (const juce::String& name)
    {
        refreshAll();
        auto img = createComponentSnapshot (getLocalBounds(), true, scale);
        juce::FileOutputStream out (snapshotDir.getChildFile (name + ".png"));
        if (out.openedOk())
        {
            out.setPosition (0);
            out.truncate();
            juce::PNGImageFormat().writeImageToStream (img, out);
        }
    };

    setSize (1600, 900);
    refreshAll();

    showPage (0);                          save ("01_overview");
    pluginsPage->showCategory ({});        // alle Filter zuruecksetzen
    showPage (1);                          save ("02_plugins");

    const auto& s = model.getSummary();
    if (! s.byVendor.empty())
    {
        pluginsPage->showVendor (s.byVendor.front().first);
        showPage (1);                      save ("03_plugins_vendor");
    }
    if (! s.byCategory.empty())
    {
        pluginsPage->showCategory (s.byCategory.front().first);
        showPage (1);                      save ("04_plugins_category");
    }
    showPage (2);                          save ("05_settings");
    settingsPage->showPathHelp();          save ("06_path_help");

    juce::JUCEApplicationBase::quit();
}

void PluginValueManagerEditor::showPage (int index)
{
    currentPage = index;
    processor.lastPage = index;

    juce::TextButton* nav[] = { &navOverview, &navPlugins, &navSettings };
    juce::Component* pages[] = { overviewPage.get(), pluginsPage.get(), settingsPage.get() };

    for (int i = 0; i < 3; ++i)
    {
        nav[i]->setToggleState (i == index, juce::dontSendNotification);
        pages[i]->setVisible (i == index);
    }

    if (index == 2)
        settingsPage->refresh();
}

void PluginValueManagerEditor::refreshAll()
{
    overviewPage->refresh();
    pluginsPage->refresh();
    settingsPage->refresh();
    updateStatus();
    repaint (headerArea);
}

void PluginValueManagerEditor::changeListenerCallback (juce::ChangeBroadcaster* source)
{
    if (source == &model.getUpdates())
    {
        updateBanner();
        settingsPage->refresh();
        return;
    }

    refreshAll();
}

void PluginValueManagerEditor::updateStatus()
{
    const bool scanning = model.isScanning();
    scanButton.setEnabled (! scanning);
    scanButton.setButtonText (scanning ? T ("Scanne …") : T ("Neu scannen"));
    progressBar.setVisible (scanning);

    auto text = model.getStatusText();
    if (text.isEmpty() && ! model.hasScanData())
        text = T ("Noch kein Scan vorhanden");
    statusLabel.setText (text, juce::dontSendNotification);
}

void PluginValueManagerEditor::timerCallback()
{
    if (snapshotDir != juce::File() && ! snapshotsDone && model.hasScanData() && ! model.isScanning()
        && model.getUpdates().getState() != pvm::UpdateChecker::State::checking)
    {
        writeSnapshots();
        return;
    }

    if (model.isScanning() || progressBar.isVisible())
        updateStatus();

    if (getWidth() != processor.lastWidth || getHeight() != processor.lastHeight)
    {
        processor.lastWidth = getWidth();
        processor.lastHeight = getHeight();
    }
}

void PluginValueManagerEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);

    // dezenter Farbverlauf oben
    juce::ColourGradient glow (colours::accent.withAlpha (0.12f), 0.0f, 0.0f,
                               colours::background.withAlpha (0.0f), 0.0f, 260.0f, false);
    g.setGradientFill (glow);
    g.fillRect (getLocalBounds().removeFromTop (260));

    auto h = brandArea;

    // Logo
    auto logo = h.removeFromLeft (44).withSizeKeepingCentre (40, 40).toFloat();
    juce::ColourGradient logoGrad (colours::accent, logo.getX(), logo.getY(), colours::cyan, logo.getRight(), logo.getBottom(), false);
    g.setGradientFill (logoGrad);
    g.fillRoundedRectangle (logo, 11.0f);
    g.setColour (juce::Colours::white);
    g.setFont (font (21.0f, true));
    g.drawText (juce::String::fromUTF8 ("€"), logo, juce::Justification::centred);

    h.removeFromLeft (14);
    auto titleArea = h;
    g.setColour (colours::text);
    g.setFont (font (19.0f, true));
    g.drawText ("Plugin Value Manager", titleArea.withTrimmedBottom (titleArea.getHeight() / 2).withTrimmedTop (8),
                juce::Justification::bottomLeft);
    g.setColour (colours::textDim);
    g.setFont (font (12.5f));
    g.drawText (T ("Wert deiner Audio-Software-Sammlung"), titleArea.withTrimmedTop (titleArea.getHeight() / 2 + 2),
                juce::Justification::topLeft);

    // Gesamtwert zwischen Navigation und Scan-Button (nur wenn genug Platz)
    const auto& s = model.getSummary();
    auto valueArea = totalArea;
    if (! valueArea.isEmpty())
    {
        g.setColour (colours::textDim);
        g.setFont (font (11.5f, true));
        g.drawText (T ("SAMMLUNGSWERT (NEUPREIS)"), valueArea.withTrimmedBottom (valueArea.getHeight() / 2).withTrimmedTop (10),
                    juce::Justification::bottomRight);
        g.setColour (colours::text);
        g.setFont (font (22.0f, true));
        g.drawText (pvm::text::formatMoney (s.totalCurrent), valueArea.withTrimmedTop (valueArea.getHeight() / 2),
                    juce::Justification::topRight);
    }

    if (bannerVisible)
    {
        g.setColour (colours::accent.withAlpha (0.18f));
        g.fillRoundedRectangle (bannerArea.toFloat(), 10.0f);
        g.setColour (colours::accent.withAlpha (0.6f));
        g.drawRoundedRectangle (bannerArea.toFloat().reduced (0.5f), 10.0f, 1.0f);
    }

    // Fusszeile
    g.setColour (colours::border);
    g.fillRect (footerArea.getX(), footerArea.getY(), footerArea.getWidth(), 1);
}

void PluginValueManagerEditor::resized()
{
    auto r = getLocalBounds();
    headerArea = r.removeFromTop (78);
    footerArea = r.removeFromBottom (30);

    // Kopfzeile: Logo + Titel | Navigation | Gesamtwert | Scan-Button
    auto h = headerArea.reduced (24, 0);
    brandArea = h.removeFromLeft (44 + 14 + 250);
    scanButton.setBounds (h.removeFromRight (150).withSizeKeepingCentre (150, 38));
    h.removeFromRight (16);

    auto nav = h.removeFromLeft (390).withSizeKeepingCentre (390, 38);
    navOverview.setBounds (nav.removeFromLeft (130).reduced (3, 0));
    navPlugins.setBounds (nav.removeFromLeft (130).reduced (3, 0));
    navSettings.setBounds (nav.removeFromLeft (130).reduced (3, 0));

    h.removeFromLeft (16);
    totalArea = h.getWidth() >= 150 ? h : juce::Rectangle<int>();

    auto footer = footerArea.reduced (24, 0);
    progressBar.setBounds (footer.removeFromRight (180).withSizeKeepingCentre (180, 8));
    statusLabel.setBounds (footer);

    bannerArea = {};
    if (bannerVisible)
    {
        bannerArea = r.removeFromTop (46).reduced (24, 0);
        auto b = bannerArea.reduced (12, 7);
        bannerLater.setBounds (b.removeFromRight (120));
        b.removeFromRight (8);
        bannerDownload.setBounds (b.removeFromRight (150));
        b.removeFromRight (8);
        bannerLabel.setBounds (b);
    }

    auto content = r.reduced (24, 10);
    if (overviewPage != nullptr)
    {
        overviewPage->setBounds (content);
        pluginsPage->setBounds (content);
        settingsPage->setBounds (content);
        overlay->setBounds (getLocalBounds());
    }
}
