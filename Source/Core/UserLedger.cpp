#include "UserLedger.h"

namespace pvm
{

UserLedger::UserLedger (juce::File storageFile) : file (std::move (storageFile)) {}

void UserLedger::load()
{
    records.clear();
    assignments.clear();

    if (! file.existsAsFile())
        return;

    auto root = juce::JSON::parse (file.loadFileAsString());
    if (! root.isObject())
        return;

    auto s = root.getProperty ("settings", {});
    if (s.isObject())
    {
        settings.customFolders.clear();
        if (auto* folders = s.getProperty ("customFolders", {}).getArray())
            for (auto& f : *folders)
                settings.customFolders.addIfNotAlreadyThere (f.toString());

        settings.useFlDatabase    = (bool) s.getProperty ("useFlDatabase", true);
        settings.flDatabaseFolder = s.getProperty ("flDatabaseFolder", {}).toString();
        settings.usdToEur         = (double) s.getProperty ("usdToEur", 0.90);
        settings.gbpToEur         = (double) s.getProperty ("gbpToEur", 1.17);
        settings.language         = s.getProperty ("language", "auto").toString();
        settings.showFlPlugins    = (bool) s.getProperty ("showFlPlugins", false);
        settings.checkForUpdates  = (bool) s.getProperty ("checkForUpdates", true);
        settings.lastUpdateCheck  = (juce::int64) s.getProperty ("lastUpdateCheck", 0);
        settings.latestVersion    = s.getProperty ("latestVersion", {}).toString();
        settings.dismissedVersion = s.getProperty ("dismissedVersion", {}).toString();
    }

    if (auto* obj = root.getProperty ("records", {}).getDynamicObject())
        for (auto& prop : obj->getProperties())
            records[prop.name.toString()] = UserRecord::fromVar (prop.value);

    if (auto* obj = root.getProperty ("assignments", {}).getDynamicObject())
        for (auto& prop : obj->getProperties())
            assignments[prop.name.toString()] = prop.value.toString();
}

bool UserLedger::save() const
{
    auto* s = new juce::DynamicObject();
    juce::Array<juce::var> folders;
    for (auto& f : settings.customFolders)
        folders.add (f);
    s->setProperty ("customFolders", folders);
    s->setProperty ("useFlDatabase", settings.useFlDatabase);
    s->setProperty ("flDatabaseFolder", settings.flDatabaseFolder);
    s->setProperty ("usdToEur", settings.usdToEur);
    s->setProperty ("gbpToEur", settings.gbpToEur);
    s->setProperty ("language", settings.language);
    s->setProperty ("showFlPlugins", settings.showFlPlugins);
    s->setProperty ("checkForUpdates", settings.checkForUpdates);
    s->setProperty ("lastUpdateCheck", settings.lastUpdateCheck);
    s->setProperty ("latestVersion", settings.latestVersion);
    s->setProperty ("dismissedVersion", settings.dismissedVersion);

    auto* rec = new juce::DynamicObject();
    for (auto& [key, r] : records)
        if (! r.isEmpty())
            rec->setProperty (juce::Identifier (key), r.toVar());

    auto* asg = new juce::DynamicObject();
    for (auto& [key, id] : assignments)
        asg->setProperty (juce::Identifier (key), id);

    auto* root = new juce::DynamicObject();
    root->setProperty ("version", 1);
    root->setProperty ("settings", juce::var (s));
    root->setProperty ("records", juce::var (rec));
    root->setProperty ("assignments", juce::var (asg));

    file.getParentDirectory().createDirectory();

    // erst in eine temporaere Datei schreiben, damit bei einem Absturz nichts verloren geht
    juce::TemporaryFile temp (file);
    if (! temp.getFile().replaceWithText (juce::JSON::toString (juce::var (root))))
        return false;
    return temp.overwriteTargetFileWithTemporary();
}

UserRecord UserLedger::getRecord (const juce::String& key) const
{
    auto it = records.find (key);
    return it != records.end() ? it->second : UserRecord {};
}

bool UserLedger::hasRecord (const juce::String& key) const
{
    auto it = records.find (key);
    return it != records.end() && ! it->second.isEmpty();
}

void UserLedger::setRecord (const juce::String& key, const UserRecord& record)
{
    if (record.isEmpty()) records.erase (key);
    else                  records[key] = record;
}

void UserLedger::removeRecord (const juce::String& key)
{
    records.erase (key);
}

juce::String UserLedger::getAssignment (const juce::String& baseKey) const
{
    auto it = assignments.find (baseKey);
    return it != assignments.end() ? it->second : juce::String();
}

void UserLedger::setAssignment (const juce::String& baseKey, const juce::String& productId)
{
    if (productId.isEmpty()) assignments.erase (baseKey);
    else                     assignments[baseKey] = productId;
}

} // namespace pvm
