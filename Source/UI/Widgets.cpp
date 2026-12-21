#include "Widgets.h"
#include "../Core/TextUtils.h"

namespace pvm::ui
{

//==============================================================================
StatCard::StatCard (juce::String t, juce::Colour a) : title (std::move (t)), accent (a) {}

void StatCard::setValue (const juce::String& v, const juce::String& c)
{
    value = v;
    caption = c;
    repaint();
}

void StatCard::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    drawCard (g, r, accent);

    auto inner = r.reduced (18.0f, 16.0f);

    auto titleRow = inner.removeFromTop (18.0f);
    g.setColour (accent);
    g.fillEllipse (titleRow.getX(), titleRow.getCentreY() - 4.0f, 8.0f, 8.0f);
    g.setColour (colours::textDim);
    g.setFont (font (12.0f, true));
    g.drawText (upper (title), titleRow.withTrimmedLeft (16.0f), juce::Justification::centredLeft, true);

    inner.removeFromTop (6.0f);
    g.setColour (colours::text);
    g.setFont (font (juce::jlimit (20.0f, 34.0f, inner.getHeight() * 0.48f), true));
    g.drawFittedText (value, inner.removeFromTop (inner.getHeight() * 0.62f).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);

    g.setColour (colours::textDim);
    g.setFont (font (12.5f));
    g.drawFittedText (caption, inner.toNearestInt(), juce::Justification::topLeft, 2);
}

//==============================================================================
BarChart::BarChart (juce::String t) : title (std::move (t)) {}

void BarChart::setData (std::vector<std::pair<juce::String, double>> data, double totalValue)
{
    items = std::move (data);
    total = totalValue;
    hovered = -1;
    repaint();
}

int BarChart::visibleRows() const
{
    const int available = getHeight() - 60;
    return juce::jmax (0, juce::jmin ((int) items.size(), available / 30));
}

juce::Rectangle<int> BarChart::rowArea (int index) const
{
    return { 18, 52 + index * 30, getWidth() - 36, 26 };
}

int BarChart::barIndexAt (juce::Point<int> p) const
{
    for (int i = 0; i < visibleRows(); ++i)
        if (rowArea (i).contains (p))
            return i;
    return -1;
}

void BarChart::paint (juce::Graphics& g)
{
    drawCard (g, getLocalBounds().toFloat().reduced (1.0f));

    g.setColour (colours::text);
    g.setFont (font (15.0f, true));
    g.drawText (title, 18, 14, getWidth() - 36, 24, juce::Justification::centredLeft);

    if (items.empty())
    {
        g.setColour (colours::textDim);
        g.setFont (font (13.0f));
        g.drawText (T ("Noch keine Daten – starte einen Scan."), getLocalBounds().withTrimmedTop (40), juce::Justification::centred);
        return;
    }

    const double maxValue = juce::jmax (1.0, items.front().second);
    const int rows = visibleRows();

    for (int i = 0; i < rows; ++i)
    {
        auto area = rowArea (i);
        const auto& [label, value] = items[(size_t) i];

        if (i == hovered && onBarClicked)
        {
            g.setColour (colours::panelHi);
            g.fillRoundedRectangle (area.toFloat().expanded (6.0f, 1.0f), 6.0f);
        }

        auto labelArea = area.removeFromLeft (juce::jmin (170, area.getWidth() / 3));
        auto valueArea = area.removeFromRight (120);

        g.setColour (colours::text);
        g.setFont (font (13.0f));
        g.drawText (label, labelArea, juce::Justification::centredLeft, true);

        auto track = area.reduced (8, 8).toFloat();
        g.setColour (colours::panelHi);
        g.fillRoundedRectangle (track, track.getHeight() * 0.5f);

        auto fill = track.withWidth (juce::jmax (track.getHeight(), track.getWidth() * (float) (value / maxValue)));
        juce::ColourGradient grad (colours::accent, fill.getX(), 0.0f, colours::cyan, track.getRight(), 0.0f, false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (fill, fill.getHeight() * 0.5f);

        g.setColour (colours::text);
        g.setFont (font (13.0f, true));
        auto share = total > 0 ? juce::String (juce::roundToInt (value / total * 100.0)) + " %" : juce::String();
        g.drawText (text::formatMoney (value), valueArea.removeFromLeft (78), juce::Justification::centredRight);
        g.setColour (colours::textDim);
        g.setFont (font (12.0f));
        g.drawText (share, valueArea, juce::Justification::centredRight);
    }

    if ((int) items.size() > rows && rows > 0)
    {
        g.setColour (colours::textDim);
        g.setFont (font (12.0f));
        g.drawText (trf ("+ %1 weitere", { juce::String ((int) items.size() - rows) }),
                    18, getHeight() - 26, getWidth() - 36, 18, juce::Justification::centredLeft);
    }
}

void BarChart::mouseMove (const juce::MouseEvent& e)
{
    auto i = barIndexAt (e.getPosition());
    if (i != hovered)
    {
        hovered = i;
        setMouseCursor (i >= 0 && onBarClicked ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void BarChart::mouseExit (const juce::MouseEvent&)
{
    hovered = -1;
    repaint();
}

void BarChart::mouseUp (const juce::MouseEvent& e)
{
    auto i = barIndexAt (e.getPosition());
    if (i >= 0 && onBarClicked)
        onBarClicked (items[(size_t) i].first);
}

//==============================================================================
InfoCard::InfoCard (juce::String t) : title (std::move (t)) {}

void InfoCard::setRows (std::vector<Row> r, juce::String note)
{
    rows = std::move (r);
    footnote = std::move (note);
    repaint();
}

void InfoCard::paint (juce::Graphics& g)
{
    drawCard (g, getLocalBounds().toFloat().reduced (1.0f));

    g.setColour (colours::text);
    g.setFont (font (15.0f, true));
    g.drawText (title, 18, 14, getWidth() - 36, 24, juce::Justification::centredLeft);

    int y = 50;
    for (auto& row : rows)
    {
        if (y + 22 > getHeight() - 10)
            break;

        auto area = juce::Rectangle<int> (18, y, getWidth() - 36, 22);
        g.setColour (colours::textDim);
        g.setFont (font (13.0f));
        g.drawText (row.label, area, juce::Justification::centredLeft, true);
        g.setColour (colours::text);
        g.setFont (font (13.0f, true));
        g.drawText (row.value, area, juce::Justification::centredRight, true);
        y += 22;

        if (row.fraction >= 0.0f)
        {
            auto bar = juce::Rectangle<float> (18.0f, (float) y, (float) getWidth() - 36.0f, 5.0f);
            g.setColour (colours::panelHi);
            g.fillRoundedRectangle (bar, 2.5f);
            g.setColour (row.colour);
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, row.fraction)), 2.5f);
            y += 12;
        }

        y += 4;
    }

    if (footnote.isNotEmpty() && y + 30 < getHeight())
    {
        g.setColour (colours::textDim);
        g.setFont (font (12.0f));
        g.drawFittedText (footnote, juce::Rectangle<int> (18, y + 4, getWidth() - 36, getHeight() - y - 14),
                          juce::Justification::bottomLeft, 4);
    }
}

//==============================================================================
Overlay::Overlay()
{
    setWantsKeyboardFocus (true);

    titleLabel.setFont (font (17.0f, true));
    promptLabel.setFont (font (13.5f));
    promptLabel.setColour (juce::Label::textColourId, colours::textDim);
    promptLabel.setJustificationType (juce::Justification::topLeft);

    input.setFont (font (15.0f));
    input.setIndents (10, 8);
    input.onReturnKey = [this] { accept(); };
    input.onEscapeKey = [this] { close(); };

    messageText.setMultiLine (true);
    messageText.setReadOnly (true);
    messageText.setScrollbarsShown (true);
    messageText.setCaretVisible (false);
    messageText.setFont (font (13.5f));

    okButton.setColour (juce::TextButton::buttonColourId, colours::accent);
    okButton.onClick = [this] { accept(); };
    cancelButton.setButtonText (T ("Abbrechen"));
    cancelButton.onClick = [this] { close(); };

    for (auto* c : std::initializer_list<juce::Component*> { &titleLabel, &promptLabel, &input, &messageText, &okButton, &cancelButton })
        addChildComponent (c);

    setVisible (false);
}

void Overlay::askForText (const juce::String& title, const juce::String& prompt, const juce::String& initialValue,
                          std::function<void (const juce::String&)> onAccept)
{
    titleLabel.setText (title, juce::dontSendNotification);
    promptLabel.setText (prompt, juce::dontSendNotification);
    input.setText (initialValue, false);
    callback = std::move (onAccept);
    okButton.setButtonText (T ("Übernehmen"));
    open (true);
    input.selectAll();
    input.grabKeyboardFocus();
}

void Overlay::showMessage (const juce::String& title, const juce::String& message)
{
    titleLabel.setText (title, juce::dontSendNotification);
    messageText.setText (message, false);
    callback = nullptr;
    okButton.setButtonText ("OK");
    open (false);
    grabKeyboardFocus();
}

void Overlay::open (bool withInput)
{
    inputMode = withInput;
    titleLabel.setVisible (true);
    promptLabel.setVisible (withInput);
    input.setVisible (withInput);
    messageText.setVisible (! withInput);
    okButton.setVisible (true);
    cancelButton.setVisible (withInput);
    setVisible (true);
    toFront (true);
    resized();
    repaint();
}

void Overlay::close()
{
    setVisible (false);
    callback = nullptr;
}

void Overlay::accept()
{
    auto cb = std::move (callback);
    auto value = input.getText();
    close();
    if (cb)
        cb (value);
}

void Overlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.55f));
    drawCard (g, panel.toFloat(), colours::accent);
}

void Overlay::resized()
{
    const int w = juce::jmin (getWidth() - 40, inputMode ? 480 : 620);
    const int h = juce::jmin (getHeight() - 40, inputMode ? 220 : 420);
    panel = getLocalBounds().withSizeKeepingCentre (w, h);

    auto r = panel.reduced (22, 20);
    titleLabel.setBounds (r.removeFromTop (26));
    r.removeFromTop (6);

    auto buttons = r.removeFromBottom (36);
    okButton.setBounds (buttons.removeFromRight (130));
    buttons.removeFromRight (10);
    cancelButton.setBounds (buttons.removeFromRight (120));
    r.removeFromBottom (14);

    if (inputMode)
    {
        promptLabel.setBounds (r.removeFromTop (juce::jmax (20, r.getHeight() - 44)));
        input.setBounds (r.removeFromBottom (38));
    }
    else
    {
        messageText.setBounds (r);
    }
}

void Overlay::mouseDown (const juce::MouseEvent& e)
{
    if (! panel.contains (e.getPosition()))
        close();
}

bool Overlay::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey) { close(); return true; }
    if (key == juce::KeyPress::returnKey) { accept(); return true; }
    return false;
}

} // namespace pvm::ui
