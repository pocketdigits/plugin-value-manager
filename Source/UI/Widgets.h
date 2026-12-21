#pragma once

#include "Theme.h"
#include <functional>
#include <utility>
#include <vector>

namespace pvm::ui
{

/** Kennzahl-Karte: Titel, grosser Wert, Erlaeuterung. */
class StatCard : public juce::Component
{
public:
    StatCard (juce::String title, juce::Colour accent);
    void setValue (const juce::String& value, const juce::String& caption);
    void paint (juce::Graphics&) override;

private:
    juce::String title, value, caption;
    juce::Colour accent;
};

//==============================================================================
/** Horizontales Balkendiagramm (z. B. Wert nach Hersteller). Balken sind anklickbar. */
class BarChart : public juce::Component
{
public:
    explicit BarChart (juce::String title);

    void setData (std::vector<std::pair<juce::String, double>> data, double total);
    std::function<void (const juce::String&)> onBarClicked;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    int barIndexAt (juce::Point<int> p) const;
    juce::Rectangle<int> rowArea (int index) const;
    int visibleRows() const;

    juce::String title;
    std::vector<std::pair<juce::String, double>> items;
    double total = 0.0;
    int hovered = -1;
};

//==============================================================================
/** Karte mit Kennzahlzeilen und optionalen Fortschrittsbalken. */
class InfoCard : public juce::Component
{
public:
    struct Row
    {
        juce::String label, value;
        float fraction = -1.0f;   ///< 0..1 zeigt einen Balken, < 0 keinen
        juce::Colour colour = colours::accent;
    };

    explicit InfoCard (juce::String title);
    void setRows (std::vector<Row> rows, juce::String footnote = {});
    void paint (juce::Graphics&) override;

private:
    juce::String title, footnote;
    std::vector<Row> rows;
};

//==============================================================================
/** Ueberlagerung innerhalb des Plugin-Fensters fuer Eingaben und Meldungen
    (sicherer als separate Fenster, die in Hosts oft hinter dem Hauptfenster landen). */
class Overlay : public juce::Component
{
public:
    Overlay();

    void askForText (const juce::String& title, const juce::String& prompt, const juce::String& initialValue,
                     std::function<void (const juce::String&)> onAccept);
    void showMessage (const juce::String& title, const juce::String& message);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void open (bool withInput);
    void close();
    void accept();

    juce::Label titleLabel, promptLabel;
    juce::TextEditor input, messageText;
    juce::TextButton okButton, cancelButton;
    std::function<void (const juce::String&)> callback;
    juce::Rectangle<int> panel;
    bool inputMode = false;
};

} // namespace pvm::ui
