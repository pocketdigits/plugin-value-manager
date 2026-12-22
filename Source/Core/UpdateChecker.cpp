#include "UpdateChecker.h"

namespace pvm
{

namespace
{
    const char* const releaseApi  = "https://api.github.com/repos/pocketdigits/plugin-value-manager/releases/latest";
    const char* const releasePage = "https://github.com/pocketdigits/plugin-value-manager/releases/latest";
    constexpr juce::int64 checkIntervalMs = 24 * 60 * 60 * 1000;
}

UpdateChecker::UpdateChecker (Settings& s, std::function<void()> saveSettings)
    : juce::Thread ("PVM Update Check"), settings (s), save (std::move (saveSettings))
{
}

UpdateChecker::~UpdateChecker()
{
    signalThreadShouldExit();
    {
        const juce::ScopedLock sl (lock);
        if (stream != nullptr)
            stream->cancel();   // laufende Verbindung sofort abbrechen
    }
    stopThread (8000);
    cancelPendingUpdate();
}

juce::String UpdateChecker::currentVersion()
{
    // nur zum Testen in der Standalone-Version
    if (juce::JUCEApplicationBase::isStandaloneApp())
    {
        auto test = cleanVersion (juce::SystemStats::getEnvironmentVariable ("PVM_TEST_VERSION", {}));
        if (test.isNotEmpty())
            return test;
    }
    return PVM_VERSION;
}

juce::URL UpdateChecker::downloadPage()   { return juce::URL (releasePage); }

juce::String UpdateChecker::cleanVersion (const juce::String& tag)
{
    auto v = tag.trim();
    if (v.startsWithIgnoreCase ("v"))
        v = v.substring (1);

    const bool valid = v.isNotEmpty() && v.length() <= 20 && v.containsOnly ("0123456789.")
                    && juce::CharacterFunctions::isDigit (v[0]);
    return valid ? v : juce::String();
}

int UpdateChecker::compareVersions (const juce::String& a, const juce::String& b)
{
    auto x = juce::StringArray::fromTokens (a, ".", {});
    auto y = juce::StringArray::fromTokens (b, ".", {});

    for (int i = 0; i < juce::jmax (x.size(), y.size()); ++i)
    {
        const int d = x[i].getIntValue() - y[i].getIntValue();   // fehlende Stellen zaehlen als 0
        if (d != 0)
            return d < 0 ? -1 : 1;
    }
    return 0;
}

bool UpdateChecker::isUpdateAvailable() const
{
    return settings.latestVersion.isNotEmpty() && compareVersions (currentVersion(), settings.latestVersion) < 0;
}

bool UpdateChecker::shouldShowBanner() const
{
    return settings.checkForUpdates && isUpdateAvailable() && settings.dismissedVersion != settings.latestVersion;
}

void UpdateChecker::dismissBanner()
{
    settings.dismissedVersion = settings.latestVersion;
    save();
    sendChangeMessage();
}

void UpdateChecker::checkIfDue()
{
    const auto elapsed = juce::Time::currentTimeMillis() - settings.lastUpdateCheck;
    if (settings.checkForUpdates && (elapsed < 0 || elapsed >= checkIntervalMs))
        checkNow();
}

void UpdateChecker::checkNow()
{
    if (isThreadRunning())
        return;

    state = State::checking;
    sendChangeMessage();
    startThread (juce::Thread::Priority::low);
}

void UpdateChecker::run()
{
    auto s = std::make_shared<juce::WebInputStream> (juce::URL (releaseApi), false);
    s->withExtraHeaders ("User-Agent: PluginValueManager\r\nAccept: application/vnd.github+json");
    s->withConnectionTimeout (6000);

    {
        const juce::ScopedLock sl (lock);
        if (threadShouldExit())
            return;
        stream = s;
    }

    juce::String version;
    if (s->connect (nullptr) && s->getStatusCode() == 200)
    {
        juce::MemoryOutputStream body;
        body.writeFromInputStream (*s, 512 * 1024);
        version = cleanVersion (juce::JSON::parse (body.toUTF8()).getProperty ("tag_name", {}).toString());
    }

    {
        const juce::ScopedLock sl (lock);
        stream.reset();
        result = version;
    }

    if (! threadShouldExit())
        triggerAsyncUpdate();
}

void UpdateChecker::handleAsyncUpdate()
{
    juce::String version;
    {
        const juce::ScopedLock sl (lock);
        version = result;
    }

    state = version.isNotEmpty() ? State::done : State::failed;

    if (version.isNotEmpty())
    {
        settings.latestVersion = version;
        settings.lastUpdateCheck = juce::Time::currentTimeMillis();
        save();
    }

    sendChangeMessage();
}

} // namespace pvm
