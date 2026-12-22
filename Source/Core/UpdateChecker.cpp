#include "UpdateChecker.h"

namespace pvm
{

namespace
{
    const char* const releaseApi  = "https://api.github.com/repos/pocketdigits/plugin-value-manager/releases/latest";
    const char* const releasePage = "https://github.com/pocketdigits/plugin-value-manager/releases/latest";
    const char* const pricesFile  = "https://raw.githubusercontent.com/pocketdigits/plugin-value-manager/main/Resources/prices.json";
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

juce::String UpdateChecker::download (const juce::String& url, int maxBytes)
{
    auto s = std::make_shared<juce::WebInputStream> (juce::URL (url), false);
    s->withExtraHeaders ("User-Agent: PluginValueManager");
    s->withConnectionTimeout (6000);

    {
        const juce::ScopedLock sl (lock);
        if (threadShouldExit())
            return {};
        stream = s;
    }

    juce::MemoryOutputStream body;
    bool ok = s->connect (nullptr) && s->getStatusCode() == 200;

    if (ok)
    {
        body.writeFromInputStream (*s, maxBytes + 1);
        ok = ! s->isError() && (int) body.getDataSize() <= maxBytes;
    }

    {
        const juce::ScopedLock sl (lock);
        stream.reset();
    }

    return ok && ! threadShouldExit() ? body.toUTF8() : juce::String();
}

void UpdateChecker::run()
{
    const auto release = download (releaseApi, 512 * 1024);
    const auto version = cleanVersion (juce::JSON::parse (release).getProperty ("tag_name", {}).toString());

    juce::String pricesUrl (pricesFile);
    if (juce::JUCEApplicationBase::isStandaloneApp())   // nur zum Testen in der Standalone-Version
        pricesUrl = juce::SystemStats::getEnvironmentVariable ("PVM_TEST_PRICES_URL", pricesUrl);

    const auto json = download (pricesUrl, 8 * 1024 * 1024);

    if (threadShouldExit())
        return;

    {
        const juce::ScopedLock sl (lock);
        result = version;
        prices = json;
    }

    triggerAsyncUpdate();
}

void UpdateChecker::handleAsyncUpdate()
{
    juce::String version, json;
    {
        const juce::ScopedLock sl (lock);
        version = result;
        std::swap (json, prices);
    }

    if (json.isNotEmpty() && onPricesDownloaded != nullptr)
        onPricesDownloaded (json);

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
