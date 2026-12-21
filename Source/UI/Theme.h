#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Core/I18n.h"

namespace pvm::ui
{

/** Oberflaechentext: deutsches UTF-8-Literal -> juce::String in der eingestellten Sprache. */
inline juce::String T (const char* germanUtf8) { return pvm::tr (germanUtf8); }

/** Grossschreibung inkl. deutscher Umlaute (juce::String::toUpperCase laesst ae/oe/ue im C-Locale klein). */
inline juce::String upper (const juce::String& s)
{
    return s.toUpperCase()
            .replace (juce::String::charToString ((juce::juce_wchar) 0xe4), juce::String::charToString ((juce::juce_wchar) 0xc4))
            .replace (juce::String::charToString ((juce::juce_wchar) 0xf6), juce::String::charToString ((juce::juce_wchar) 0xd6))
            .replace (juce::String::charToString ((juce::juce_wchar) 0xfc), juce::String::charToString ((juce::juce_wchar) 0xdc));
}

namespace colours
{
    inline const juce::Colour background { 0xff0d0f13 };
    inline const juce::Colour panel      { 0xff151820 };
    inline const juce::Colour panelHi    { 0xff1c2029 };
    inline const juce::Colour border     { 0xff262b36 };
    inline const juce::Colour text       { 0xffe9ebf1 };
    inline const juce::Colour textDim    { 0xff8a91a1 };
    inline const juce::Colour accent     { 0xff7c5cff };
    inline const juce::Colour cyan       { 0xff22d3ee };
    inline const juce::Colour green      { 0xff34d399 };
    inline const juce::Colour amber      { 0xfff5a524 };
    inline const juce::Colour pink       { 0xfff472b6 };
    inline const juce::Colour red        { 0xfff87171 };
}

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

/** Dunkles, modernes Erscheinungsbild fuer alle Standard-Komponenten. */
class Theme : public juce::LookAndFeel_V4
{
public:
    Theme()
    {
        using namespace colours;

        setColour (juce::ResizableWindow::backgroundColourId, background);
        setColour (juce::Label::textColourId, text);

        setColour (juce::TextEditor::backgroundColourId, panelHi);
        setColour (juce::TextEditor::textColourId, text);
        setColour (juce::TextEditor::outlineColourId, border);
        setColour (juce::TextEditor::focusedOutlineColourId, accent);
        setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.4f));
        setColour (juce::CaretComponent::caretColourId, text);

        setColour (juce::Label::backgroundWhenEditingColourId, panelHi);
        setColour (juce::Label::textWhenEditingColourId, text);
        setColour (juce::Label::outlineWhenEditingColourId, accent);

        setColour (juce::ComboBox::backgroundColourId, panelHi);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::outlineColourId, border);
        setColour (juce::ComboBox::arrowColourId, textDim);
        setColour (juce::ComboBox::focusedOutlineColourId, accent);

        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::headerTextColourId, textDim);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.35f));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

        setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);

        setColour (juce::TableHeaderComponent::backgroundColourId, panel);
        setColour (juce::TableHeaderComponent::textColourId, textDim);
        setColour (juce::TableHeaderComponent::outlineColourId, border);
        setColour (juce::TableHeaderComponent::highlightColourId, panelHi);

        setColour (juce::ScrollBar::thumbColourId, border.brighter (0.3f));
        setColour (juce::ScrollBar::trackColourId, juce::Colours::transparentBlack);

        setColour (juce::TextButton::buttonColourId, panelHi);
        setColour (juce::TextButton::buttonOnColourId, accent);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);

        setColour (juce::ToggleButton::textColourId, text);
        setColour (juce::ToggleButton::tickColourId, accent);
        setColour (juce::ToggleButton::tickDisabledColourId, textDim);

        setColour (juce::ProgressBar::backgroundColourId, panelHi);
        setColour (juce::ProgressBar::foregroundColourId, accent);

        setColour (juce::TooltipWindow::backgroundColourId, panelHi);
        setColour (juce::TooltipWindow::textColourId, text);
        setColour (juce::TooltipWindow::outlineColourId, border);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                               bool isHighlighted, bool isDown) override
    {
        auto r = button.getLocalBounds().toFloat().reduced (0.5f);
        auto c = backgroundColour;

        if (isDown)             c = c.darker (0.15f);
        else if (isHighlighted) c = c.brighter (0.10f);

        g.setColour (c);
        g.fillRoundedRectangle (r, 8.0f);

        if (! button.getToggleState() && backgroundColour == colours::panelHi)
        {
            g.setColour (colours::border);
            g.drawRoundedRectangle (r, 8.0f, 1.0f);
        }
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return font (juce::jmin (14.5f, (float) buttonHeight * 0.48f), true);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override       { return font (14.0f); }
    juce::Font getPopupMenuFont() override                       { return font (14.5f); }
    juce::Font getLabelFont (juce::Label& l) override            { return l.getFont(); }

    void fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor& ed) override
    {
        g.setColour (ed.findColour (juce::TextEditor::backgroundColourId));
        g.fillRoundedRectangle (juce::Rectangle<int> (w, h).toFloat(), 8.0f);
    }

    void drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& ed) override
    {
        if (! ed.isEnabled()) return;
        g.setColour (ed.hasKeyboardFocus (true) && ! ed.isReadOnly() ? colours::accent : colours::border);
        g.drawRoundedRectangle (juce::Rectangle<int> (w, h).toFloat().reduced (0.5f), 8.0f, 1.0f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<int> (w, h).toFloat().reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (box.hasKeyboardFocus (true) ? colours::accent : colours::border);
        g.drawRoundedRectangle (r, 8.0f, 1.0f);

        juce::Path arrow;
        auto cx = (float) w - 16.0f, cy = (float) h * 0.5f;
        arrow.startNewSubPath (cx - 4.0f, cy - 2.0f);
        arrow.lineTo (cx, cy + 2.5f);
        arrow.lineTo (cx + 4.0f, cy - 2.0f);
        g.setColour (colours::textDim);
        g.strokePath (arrow, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    void drawTableHeaderBackground (juce::Graphics& g, juce::TableHeaderComponent& header) override
    {
        g.fillAll (colours::panel);
        g.setColour (colours::border);
        g.fillRect (0, header.getHeight() - 1, header.getWidth(), 1);
    }

    void drawTableHeaderColumn (juce::Graphics& g, juce::TableHeaderComponent&, const juce::String& columnName, int,
                                int width, int height, bool isMouseOver, bool, int columnFlags) override
    {
        auto area = juce::Rectangle<int> (width, height).reduced (10, 0);

        if (isMouseOver)
        {
            g.setColour (colours::panelHi);
            g.fillRect (0, 0, width, height - 1);
        }

        if ((columnFlags & (juce::TableHeaderComponent::sortedForwards | juce::TableHeaderComponent::sortedBackwards)) != 0)
        {
            juce::Path p;
            auto up = (columnFlags & juce::TableHeaderComponent::sortedForwards) != 0;
            auto r = area.removeFromRight (10).toFloat().withSizeKeepingCentre (8.0f, 5.0f);
            p.addTriangle (r.getX(), up ? r.getBottom() : r.getY(), r.getRight(), up ? r.getBottom() : r.getY(),
                           r.getCentreX(), up ? r.getY() : r.getBottom());
            g.setColour (colours::accent);
            g.fillPath (p);
        }

        g.setColour (colours::textDim);
        g.setFont (font (12.5f, true));
        g.drawFittedText (upper (columnName), area, juce::Justification::centredLeft, 1);
    }

    void drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height, bool isVertical,
                        int thumbStart, int thumbSize, bool isMouseOver, bool isMouseDown) override
    {
        juce::Rectangle<int> thumb = isVertical ? juce::Rectangle<int> (x + 3, thumbStart, width - 6, thumbSize)
                                                : juce::Rectangle<int> (thumbStart, y + 3, thumbSize, height - 6);
        g.setColour (colours::border.brighter (isMouseDown ? 0.8f : (isMouseOver ? 0.5f : 0.25f)));
        g.fillRoundedRectangle (thumb.toFloat(), 3.0f);
    }
};

/** Zeichnet eine Karte mit runden Ecken (Hintergrund aller Dashboard-Elemente). */
inline void drawCard (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour glow = juce::Colours::transparentBlack)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 14.0f);

    if (! glow.isTransparent())
    {
        juce::ColourGradient grad (glow.withAlpha (0.16f), r.getX(), r.getY(),
                                   glow.withAlpha (0.0f), r.getX() + r.getWidth() * 0.7f, r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 14.0f);
    }

    g.setColour (colours::border);
    g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, 1.0f);
}

} // namespace pvm::ui
