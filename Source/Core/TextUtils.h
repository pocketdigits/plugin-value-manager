#pragma once

#include <juce_core/juce_core.h>
#include "I18n.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>
#include <vector>

namespace pvm::text
{

/** Vereinheitlicht Plugin-Namen fuer den Vergleich: Kleinbuchstaben, nur Buchstaben/Ziffern,
    typische Zusaetze wie "(x64)", "VST3" oder "Stereo" werden entfernt. */
inline juce::String normalise (const juce::String& input)
{
    auto s = " " + input.toLowerCase() + " ";

    static const char* noise[] = { "(x64)", "(x86)", "(64 bit)", "(32 bit)", "64-bit", "32-bit", " x64 ", " x86 ",
                                   "_x64 ", "-x64 ", "_x86 ", "_64 ", "-64 ", "_32 ",
                                   "(vst3)", "(vst2)", "(vst)", "(clap)", " vst3 ", " vst2 ", " vst ", " clap ",
                                   "(stereo)", "(mono)", "(m)", "(s)", "(mono/stereo)", " stereo ", " mono " };
    for (auto* n : noise)
        s = s.replace (n, " ");

    juce::String out;
    auto p = s.getCharPointer();
    while (! p.isEmpty())
    {
        auto c = p.getAndAdvance();
        if (juce::CharacterFunctions::isLetterOrDigit (c))
            out << juce::String::charToString (c);
    }
    return out;
}

/** Entfernt einen vorangestellten Herstellernamen ("fabfilterproq3" -> "proq3"). */
inline juce::String stripVendor (const juce::String& normName, const juce::String& normVendor)
{
    if (normVendor.length() >= 3 && normName.startsWith (normVendor) && normName.length() > normVendor.length() + 1)
        return normName.substring (normVendor.length());

    // "Valhalla DSP, LLC" -> auch erstes Wort des Herstellers probieren
    return normName;
}

inline std::vector<juce::uint64> bigrams (const juce::String& s)
{
    std::vector<juce::uint64> r;
    auto p = s.getCharPointer();
    juce::juce_wchar prev = 0;
    bool first = true;

    while (! p.isEmpty())
    {
        auto c = p.getAndAdvance();
        if (! first)
            r.push_back ((((juce::uint64) (juce::uint32) prev) << 32) | (juce::uint32) c);
        prev = c;
        first = false;
    }

    std::sort (r.begin(), r.end());
    return r;
}

/** Dice-Koeffizient ueber Zeichen-Bigramme (0..1). */
inline float similarity (const juce::String& a, const juce::String& b)
{
    if (a.isEmpty() || b.isEmpty()) return 0.0f;
    if (a == b) return 1.0f;
    if (a.length() < 4 || b.length() < 4) return 0.0f;

    auto x = bigrams (a), y = bigrams (b);
    size_t i = 0, j = 0, common = 0;

    while (i < x.size() && j < y.size())
    {
        if (x[i] == y[j])      { ++common; ++i; ++j; }
        else if (x[i] < y[j])  ++i;
        else                   ++j;
    }

    return 2.0f * (float) common / (float) (x.size() + y.size());
}

/** Liest "12,50", "1.234,56", "€ 99", "$49.99" usw. Gibt false zurueck, wenn keine Zahl gefunden wurde. */
inline bool parsePrice (const juce::String& input, double& result)
{
    auto s = input.retainCharacters ("0123456789.,-");
    if (s.isEmpty() || s.containsOnly ("-.,"))
        return false;

    auto lastDot = s.lastIndexOfChar ('.');
    auto lastComma = s.lastIndexOfChar (',');

    if (lastDot >= 0 && lastComma >= 0)
    {
        if (lastComma > lastDot) s = s.removeCharacters (".").replaceCharacter (',', '.');
        else                     s = s.removeCharacters (",");
    }
    else if (lastComma >= 0)
    {
        s = s.replaceCharacter (',', '.');
    }
    else if (lastDot >= 0)
    {
        // "1.234" = Tausendertrennzeichen, "12.50" = Dezimalpunkt
        auto decimals = s.length() - lastDot - 1;
        const auto intPart = s.substring (0, lastDot).removeCharacters ("-");
        if (decimals == 3 && s.indexOfChar ('.') == lastDot && lastDot > 0 && intPart != "0")
            s = s.removeCharacters (".");
    }

    result = s.getDoubleValue();
    return true;
}

/** Formatiert einen Euro-Betrag passend zur Sprache:
    Deutsch "12.345 €" / "49,90 €", Englisch "€12,345" / "€49.90". */
inline juce::String formatMoney (double value, bool withDecimals = false)
{
    if (value < 0)
        return juce::String::fromUTF8 ("\xe2\x80\x93"); // Gedankenstrich

    const bool en = isEnglish();
    auto cents = (juce::int64) std::llround (value * 100.0);
    auto whole = withDecimals ? cents / 100 : (juce::int64) std::llround (value);
    auto digits = juce::String (whole);

    juce::String grouped;
    for (int i = 0; i < digits.length(); ++i)
    {
        if (i > 0 && (digits.length() - i) % 3 == 0)
            grouped << (en ? "," : ".");
        grouped << digits.substring (i, i + 1);
    }

    if (withDecimals)
        grouped << (en ? "." : ",") << juce::String ((int) (cents % 100)).paddedLeft ('0', 2);

    const auto euro = juce::String::fromUTF8 ("\xe2\x82\xac");
    return en ? euro + grouped : grouped + " " + euro;
}

/** Zahl zum Bearbeiten in einem Textfeld (Dezimalkomma im Deutschen, Punkt im Englischen). */
inline juce::String formatEditable (double value, int decimals = 2)
{
    auto s = juce::String (value, decimals);
    return isEnglish() ? s : s.replaceCharacter ('.', ',');
}

/** Entfernt nachgestellte Kommas vor '}' oder ']' (kommt z. B. in VST3-moduleinfo.json vor). */
inline juce::String sanitiseJson (const juce::String& in)
{
    auto s = in.toStdString();
    if (s.size() >= 3 && (unsigned char) s[0] == 0xEF && (unsigned char) s[1] == 0xBB && (unsigned char) s[2] == 0xBF)
        s.erase (0, 3);

    std::string o;
    o.reserve (s.size());
    bool inString = false, escaped = false;

    for (size_t i = 0; i < s.size(); ++i)
    {
        auto c = s[i];

        if (inString)
        {
            o += c;
            if (escaped)          escaped = false;
            else if (c == '\\')   escaped = true;
            else if (c == '"')    inString = false;
            continue;
        }

        if (c == '"')
        {
            inString = true;
            o += c;
            continue;
        }

        if (c == ',')
        {
            auto j = i + 1;
            while (j < s.size() && std::isspace ((unsigned char) s[j]))
                ++j;
            if (j < s.size() && (s[j] == '}' || s[j] == ']'))
                continue;
        }

        o += c;
    }

    return juce::String::fromUTF8 (o.c_str(), (int) o.size());
}

} // namespace pvm::text
