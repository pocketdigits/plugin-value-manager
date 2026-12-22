#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include "UserLedger.h"
#include <functional>
#include <memory>

namespace pvm
{

/** Fragt hoechstens einmal am Tag bei GitHub nach der neuesten Version.
    Es wird nur die oeffentliche Release-Seite gelesen, es werden keine Nutzerdaten gesendet
    und nichts automatisch heruntergeladen oder installiert.

    Alle oeffentlichen Methoden nur vom Message-Thread aufrufen. */
class UpdateChecker : public juce::ChangeBroadcaster,
                      private juce::Thread,
                      private juce::AsyncUpdater
{
public:
    enum class State { idle, checking, done, failed };

    UpdateChecker (Settings& settings, std::function<void()> saveSettings);
    ~UpdateChecker() override;

    void checkIfDue();   ///< beim Oeffnen des Plugins, beachtet Einstellung und Tagesabstand
    void checkNow();     ///< Klick auf "Jetzt pruefen"

    State getState() const noexcept { return state; }
    bool isUpdateAvailable() const;
    bool shouldShowBanner() const;        ///< verfuegbar und fuer diese Version nicht weggeklickt
    void dismissBanner();
    juce::String getLatestVersion() const { return settings.latestVersion; }

    static juce::String currentVersion();
    static juce::URL downloadPage();

    /** Vergleicht "1.10.0" und "1.9.2" zahlenweise. < 0: a ist aelter als b */
    static int compareVersions (const juce::String& a, const juce::String& b);
    /** "v1.2.0" -> "1.2.0", ungueltige Angaben -> leer */
    static juce::String cleanVersion (const juce::String& tag);

private:
    void run() override;
    void handleAsyncUpdate() override;

    Settings& settings;
    std::function<void()> save;
    State state = State::idle;

    juce::CriticalSection lock;
    std::shared_ptr<juce::WebInputStream> stream;
    juce::String result;   ///< leer = fehlgeschlagen

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdateChecker)
};

} // namespace pvm
