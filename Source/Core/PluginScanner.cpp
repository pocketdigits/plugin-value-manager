#include "PluginScanner.h"
#include "TextUtils.h"
#include "WinFileInfo.h"

#include <algorithm>
#include <map>
#include <set>

namespace pvm
{

//==============================================================================
namespace
{
    /** Liest die Namen der exportierten Funktionen einer PE-Datei (DLL), ohne sie zu laden. */
    bool readPeExports (const juce::File& f, juce::StringArray& names, bool& is64)
    {
        juce::FileInputStream file (f);
        if (! file.openedOk())
            return false;

        juce::BufferedInputStream in (file, 16384);   // viele kleine Lesezugriffe

        auto u16 = [&in] (juce::int64 pos) -> juce::uint32
        {
            juce::uint8 b[2] {};
            if (! in.setPosition (pos) || in.read (b, 2) != 2) return 0;
            return (juce::uint32) (b[0] | (b[1] << 8));
        };

        auto u32 = [&in] (juce::int64 pos) -> juce::uint32
        {
            juce::uint8 b[4] {};
            if (! in.setPosition (pos) || in.read (b, 4) != 4) return 0;
            return juce::ByteOrder::littleEndianInt (b);
        };

        if (u16 (0) != 0x5A4D) // "MZ"
            return false;

        const auto pe = (juce::int64) u32 (0x3C);
        if (pe <= 0 || u32 (pe) != 0x00004550) // "PE\0\0"
            return false;

        const auto machine = u16 (pe + 4);
        is64 = (machine == 0x8664 || machine == 0xAA64);

        const auto numSections = u16 (pe + 6);
        const auto optSize = (juce::int64) u16 (pe + 20);
        const auto opt = pe + 24;
        const auto magic = u16 (opt);

        const juce::int64 dirOffset = magic == 0x20b ? 112 : (magic == 0x10b ? 96 : -1);
        if (dirOffset < 0 || optSize < dirOffset + 8)
            return false;

        const auto exportRva = u32 (opt + dirOffset);
        if (exportRva == 0)
            return true; // keine Exporte

        const auto sections = opt + optSize;

        auto rvaToOffset = [&] (juce::uint32 rva) -> juce::int64
        {
            for (juce::uint32 i = 0; i < numSections && i < 96; ++i)
            {
                const auto s = sections + (juce::int64) i * 40;
                const auto virtualSize = u32 (s + 8);
                const auto virtualAddress = u32 (s + 12);
                const auto rawSize = u32 (s + 16);
                const auto rawPointer = u32 (s + 20);
                const auto size = juce::jmax (virtualSize, rawSize);

                if (rva >= virtualAddress && rva < virtualAddress + size)
                    return (juce::int64) rawPointer + (juce::int64) (rva - virtualAddress);
            }
            return -1;
        };

        const auto exportDir = rvaToOffset (exportRva);
        if (exportDir < 0)
            return false;

        const auto numNames = juce::jmin ((juce::uint32) 4096, u32 (exportDir + 24));
        const auto namesTable = rvaToOffset (u32 (exportDir + 32));
        if (namesTable < 0)
            return false;

        for (juce::uint32 i = 0; i < numNames; ++i)
        {
            const auto nameOffset = rvaToOffset (u32 (namesTable + (juce::int64) i * 4));
            if (nameOffset < 0 || ! in.setPosition (nameOffset))
                continue;

            char buffer[65] {};
            if (in.read (buffer, 64) <= 0)
                continue;

            buffer[64] = 0;
            names.add (juce::String::fromUTF8 (buffer));
        }

        return true;
    }

    /** Die FL-Datenbankeintraege enthalten Datensaetze der Form [uint32 id][uint64 laenge][daten].
        Wir suchen die Stelle, ab der sich die Datei vollstaendig als solche Kette lesen laesst. */
    bool parseFlRecords (const juce::MemoryBlock& data, std::map<juce::uint32, juce::MemoryBlock>& out)
    {
        const auto* bytes = static_cast<const juce::uint8*> (data.getData());
        const auto n = data.getSize();

        for (size_t start = 0; start + 12 <= n; ++start)
        {
            std::map<juce::uint32, juce::MemoryBlock> records;
            size_t o = start;
            int count = 0;
            bool ok = true;

            while (o < n)
            {
                if (o + 12 > n) { ok = false; break; }

                const auto id = juce::ByteOrder::littleEndianInt (bytes + o);
                const auto len = (juce::uint64) juce::ByteOrder::littleEndianInt64 (bytes + o + 4);

                if (id == 0 || id > 255 || len > (juce::uint64) (n - o - 12)) { ok = false; break; }

                records[id] = juce::MemoryBlock (bytes + o + 12, (size_t) len);
                o += 12 + (size_t) len;
                ++count;
            }

            if (ok && count >= 3 && records.count (54) > 0)
            {
                out = std::move (records);
                return true;
            }
        }

        return false;
    }

    juce::String recordString (const std::map<juce::uint32, juce::MemoryBlock>& recs, juce::uint32 id)
    {
        auto it = recs.find (id);
        if (it == recs.end() || it->second.getSize() == 0)
            return {};

        return juce::String::fromUTF8 (static_cast<const char*> (it->second.getData()), (int) it->second.getSize())
                   .trimCharactersAtEnd (juce::String::charToString (0)).trim();
    }

    Format formatFromPath (const juce::String& path, Format fallback)
    {
        auto lower = path.toLowerCase();
        if (lower.endsWith (".vst3")) return Format::VST3;
        if (lower.endsWith (".clap")) return Format::CLAP;
        if (lower.endsWith (".dll"))  return Format::VST2;
        return fallback;
    }

    juce::String toJuce (const std::wstring& s) { return juce::String (s.c_str()); }

    bool isFlInstallFolder (const juce::File& f)
    {
        return f.getChildFile ("Plugins\\Fruity").isDirectory();
    }
}

//==============================================================================
juce::Array<juce::File> PluginScanner::getDefaultFolders()
{
    juce::Array<juce::File> candidates;

    const auto programFiles = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory);
    const auto programFilesX86 = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectoryX86);

    candidates.add (programFiles.getChildFile ("Common Files\\VST3"));
    candidates.add (programFilesX86.getChildFile ("Common Files\\VST3"));
    candidates.add (programFiles.getChildFile ("Common Files\\CLAP"));
    candidates.add (programFiles.getChildFile ("VstPlugins"));
    candidates.add (programFiles.getChildFile ("VST Plugins"));
    candidates.add (programFiles.getChildFile ("Steinberg\\VstPlugins"));
    candidates.add (programFiles.getChildFile ("Common Files\\VST2"));
    candidates.add (programFilesX86.getChildFile ("VstPlugins"));
    candidates.add (programFilesX86.getChildFile ("Steinberg\\VstPlugins"));

    auto localAppData = juce::SystemStats::getEnvironmentVariable ("LOCALAPPDATA", {});
    if (localAppData.isNotEmpty())
    {
        candidates.add (juce::File (localAppData).getChildFile ("Programs\\Common\\VST3"));
        candidates.add (juce::File (localAppData).getChildFile ("Programs\\Common\\CLAP"));
    }

   #if JUCE_WINDOWS
    // Von vielen Installern gesetzter VST2-Standardpfad
    for (auto key : { "HKEY_LOCAL_MACHINE\\SOFTWARE\\VST\\VSTPluginsPath",
                      "HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\VST\\VSTPluginsPath" })
    {
        auto value = juce::WindowsRegistry::getValue (key, {});
        if (value.isNotEmpty() && juce::File::isAbsolutePath (value))
            candidates.add (juce::File (value));
    }
   #endif

    juce::Array<juce::File> result;
    for (auto& f : candidates)
        if (f.isDirectory() && ! result.contains (f))
            result.add (f);

    return result;
}

juce::File PluginScanner::getDefaultFlDatabaseFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("Image-Line\\FL Studio\\Presets\\Plugin database\\Installed");
}

//==============================================================================
bool PluginScanner::readFlDatabaseEntry (const juce::File& fstFile, InstalledBinary& b)
{
    if (fstFile.getSize() > (1 << 20))
        return false;

    const auto formatFolder = fstFile.getParentDirectory().getFileName();
    const auto kindFolder = fstFile.getParentDirectory().getParentDirectory().getFileName();

    if (formatFolder.equalsIgnoreCase ("Fruity"))
        return false; // FL-eigene Plugins

    juce::MemoryBlock data;
    if (! fstFile.loadFileAsData (data))
        return false;

    std::map<juce::uint32, juce::MemoryBlock> recs;
    if (! parseFlRecords (data, recs))
        return false;

    b.name   = recordString (recs, 54);
    b.path   = recordString (recs, 55);
    b.vendor = recordString (recs, 56);

    if (b.name.isEmpty())
        return false;

    // Veraltete Eintraege (Plugin wurde deinstalliert) ueberspringen
    if (b.path.isNotEmpty() && juce::File::isAbsolutePath (b.path) && ! juce::File (b.path).exists())
        return false;

    if (kindFolder.equalsIgnoreCase ("Generators")) b.kind = Kind::Instrument;
    else if (kindFolder.equalsIgnoreCase ("Effects")) b.kind = Kind::Effect;

    Format fallback = Format::VST2;
    if (formatFolder.equalsIgnoreCase ("VST3"))      fallback = Format::VST3;
    else if (formatFolder.equalsIgnoreCase ("CLAP")) fallback = Format::CLAP;
    else if (formatFolder.equalsIgnoreCase ("VST"))  fallback = Format::VST2;
    else if (recs.count (52) > 0)                    fallback = Format::VST3;

    b.format = formatFromPath (b.path, fallback);

    if (auto it = recs.find (52); it != recs.end() && it->second.getSize() == 16)
        b.uniqueId = juce::String::toHexString (it->second.getData(), 16, 0).toUpperCase();
    else if (auto clapId = recordString (recs, 58); clapId.isNotEmpty())
        b.uniqueId = clapId;
    else
        b.uniqueId = recordString (recs, 51);

    b.source = "FL Studio";
    return true;
}

//==============================================================================
void PluginScanner::applyVersionInfo (const juce::File& file, InstalledBinary& b)
{
    win::VersionStrings v;
    if (! win::readVersionStrings (file.getFullPathName().toWideCharPointer(), v))
        return;

    if (b.vendor.isEmpty())
        b.vendor = toJuce (v.company).trim();

    if (b.version.isEmpty())
    {
        auto version = toJuce (v.productVersion.empty() ? v.fileVersion : v.productVersion).trim();
        b.version = version.replace (", ", ".").replaceCharacter (',', '.');
    }
}

void PluginScanner::readVst3Bundle (const juce::File& bundle, std::vector<InstalledBinary>& out)
{
    InstalledBinary base;
    base.format = Format::VST3;
    base.path = bundle.getFullPathName();
    base.name = bundle.getFileNameWithoutExtension();
    base.source = "Dateisystem";

    for (auto arch : { "x86_64-win", "arm64x-win", "arm64ec-win", "x86-win" })
    {
        auto dir = bundle.getChildFile ("Contents").getChildFile (arch);
        auto binaries = dir.findChildFiles (juce::File::findFiles, false, "*.vst3");
        if (! binaries.isEmpty())
        {
            base.is64Bit = juce::String (arch) != "x86-win";
            applyVersionInfo (binaries.getFirst(), base);
            break;
        }
    }

    auto moduleInfo = bundle.getChildFile ("Contents\\Resources\\moduleinfo.json");

    if (moduleInfo.existsAsFile())
    {
        auto v = juce::JSON::parse (text::sanitiseJson (moduleInfo.loadFileAsString()));

        if (v.isObject())
        {
            const auto factoryVendor = v["Factory Info"]["Vendor"].toString();
            const auto moduleVersion = v["Version"].toString();
            bool added = false;

            if (auto* classes = v["Classes"].getArray())
            {
                for (auto& c : *classes)
                {
                    if (c["Category"].toString() != "Audio Module Class")
                        continue;

                    InstalledBinary b = base;
                    if (c["Name"].toString().isNotEmpty())   b.name = c["Name"].toString();
                    b.vendor = c["Vendor"].toString().isNotEmpty() ? c["Vendor"].toString()
                                                                   : (factoryVendor.isNotEmpty() ? factoryVendor : base.vendor);
                    b.version = c["Version"].toString().isNotEmpty() ? c["Version"].toString()
                                                                     : (moduleVersion.isNotEmpty() ? moduleVersion : base.version);
                    b.uniqueId = c["CID"].toString();

                    juce::StringArray subs;
                    if (auto* s = c["Sub Categories"].getArray())
                        for (auto& x : *s)
                            subs.add (x.toString());

                    b.subCategories = subs.joinIntoString ("|");
                    b.kind = subs.contains ("Instrument") ? Kind::Instrument
                           : (subs.contains ("Fx") ? Kind::Effect : Kind::Unknown);

                    out.push_back (b);
                    added = true;
                }
            }

            if (added)
                return;
        }
    }

    out.push_back (base);
}

void PluginScanner::readBinaryFile (const juce::File& file, Format format, std::vector<InstalledBinary>& out)
{
    juce::StringArray exports;
    bool is64 = true;
    const bool parsed = readPeExports (file, exports, is64);

    if (format == Format::VST2)
    {
        // Nur echte VST2-Plugins zaehlen, keine Hilfs-DLLs
        if (! parsed)
            return;

        const bool isVst2 = exports.contains ("VSTPluginMain") || exports.contains ("main") || exports.contains ("VstPluginMain");
        if (! isVst2)
            return;
    }

    InstalledBinary b;
    b.format = format;
    b.path = file.getFullPathName();
    b.name = file.getFileNameWithoutExtension();
    b.is64Bit = is64;
    b.source = "Dateisystem";
    applyVersionInfo (file, b);
    out.push_back (b);
}

bool PluginScanner::isHelperFile (const InstalledBinary& b)
{
    if (b.format != Format::VST2 || b.path.isEmpty())
        return false;

    const auto path = b.path.toLowerCase();
    if (path.contains ("\\image-line\\fl studio ") || path.contains ("\\plugins\\fruity\\"))
        return true;    // Programmordner von FL Studio, eigene Plugins kommen aus findFlNativePlugins()

    // DLLs ohne Herstellerangabe im VST3-Ordner sind Bibliotheken der VST3-Plugins (z. B. iZotope\iZTrash.dll)
    if (path.contains ("\\common files\\vst3\\") && b.vendor.isEmpty())
        return true;

    auto name = juce::File (b.path).getFileNameWithoutExtension().toLowerCase();
    for (auto suffix : { "_x64", "_x86", "_64", "_32" })
        if (name.endsWith (suffix))
        {
            name = name.dropLastCharacters ((int) juce::String (suffix).length());
            break;
        }

    return name == "engine" || name.endsWith ("_engine");
}

bool PluginScanner::belongsToFlStudio (const InstalledBinary& b)
{
    return b.format == Format::Native || b.name.startsWithIgnoreCase ("FL Studio VSTi");
}

void PluginScanner::findFlNativePlugins (const juce::Array<juce::File>& folders, std::vector<InstalledBinary>& out)
{
    juce::Array<juce::File> installs;
    auto addIfFl = [&installs] (const juce::File& f)
    {
        if (isFlInstallFolder (f))
            installs.addIfNotAlreadyThere (f);
    };

    // laufendes FL Studio, Standardinstallation und eigene Ordner (auch wenn sie tiefer im FL-Ordner liegen)
    addIfFl (juce::File::getSpecialLocation (juce::File::hostApplicationPath).getParentDirectory());

    for (auto type : { juce::File::globalApplicationsDirectory, juce::File::globalApplicationsDirectoryX86 })
        for (auto& f : juce::File::getSpecialLocation (type).getChildFile ("Image-Line").findChildFiles (juce::File::findDirectories, false))
            addIfFl (f);

    for (auto& folder : folders)
    {
        auto f = folder;
        for (int i = 0; i < 5; ++i, f = f.getParentDirectory())
            addIfFl (f);
        for (auto& child : folder.findChildFiles (juce::File::findDirectories, false))
            addIfFl (child);
    }

    for (auto& install : installs)
        for (auto kind : { Kind::Effect, Kind::Instrument })
        {
            auto dir = install.getChildFile ("Plugins\\Fruity").getChildFile (kind == Kind::Effect ? "Effects" : "Generators");

            for (auto& plugin : dir.findChildFiles (juce::File::findDirectories, false))
            {
                InstalledBinary b;
                b.name = plugin.getFileName();
                if (b.name.equalsIgnoreCase ("Fruity Wrapper"))
                    continue;   // Huelle fuer Fremd-Plugins

                auto dll = plugin.getChildFile (b.name + "_x64.dll");
                b.is64Bit = dll.existsAsFile();
                if (! b.is64Bit)
                    dll = plugin.getChildFile (b.name + ".dll");
                if (! dll.existsAsFile())
                    continue;

                b.vendor = "Image-Line";
                b.path = dll.getFullPathName();
                b.format = Format::Native;
                b.kind = kind;
                b.source = install.getFileName();
                out.push_back (b);
            }
        }
}

void PluginScanner::scanFolder (const juce::File& folder, int depth, std::vector<InstalledBinary>& out, std::set<juce::String>& visited,
                                const StopCheck& shouldStop, const Progress& progress)
{
    if (depth > 8 || shouldStop() || isFlInstallFolder (folder))
        return;

    // ueberlappende Ordner (z. B. "C:\Program Files" als eigener Ordner) nur einmal durchsuchen
    if (! visited.insert (folder.getFullPathName().toLowerCase()).second)
        return;

    if (depth <= 1)
        progress (trf ("Durchsuche %1 …", { folder.getFullPathName() }));

    for (auto& child : folder.findChildFiles (juce::File::findFilesAndDirectories | juce::File::ignoreHiddenFiles, false))
    {
        if (shouldStop())
            return;

        const auto ext = child.getFileExtension().toLowerCase();

        if (child.isDirectory())
        {
            if (ext == ".vst3") readVst3Bundle (child, out);
            else                scanFolder (child, depth + 1, out, visited, shouldStop, progress);
        }
        else if (ext == ".vst3") readBinaryFile (child, Format::VST3, out);
        else if (ext == ".clap") readBinaryFile (child, Format::CLAP, out);
        else if (ext == ".dll")  readBinaryFile (child, Format::VST2, out);
    }
}

//==============================================================================
std::vector<InstalledBinary> PluginScanner::scan (const ScanOptions& options, const StopCheck& shouldStop, const Progress& progress)
{
    // 1. Dateisystem
    std::vector<InstalledBinary> fileSystem;
    std::set<juce::String> visited;
    for (auto& folder : options.folders)
    {
        if (shouldStop()) break;
        scanFolder (folder, 0, fileSystem, visited, shouldStop, progress);
    }

    // Doppelte Treffer (ueberlappende Ordner) entfernen
    {
        std::set<juce::String> seen;
        std::vector<InstalledBinary> unique;
        for (auto& b : fileSystem)
            if (seen.insert (b.path.toLowerCase() + "|" + b.name + "|" + b.uniqueId).second)
                unique.push_back (b);
        fileSystem = std::move (unique);
    }

    std::map<juce::String, std::vector<size_t>> byPath;
    for (size_t i = 0; i < fileSystem.size(); ++i)
        byPath[fileSystem[i].path.toLowerCase()].push_back (i);

    std::vector<InstalledBinary> result;

    // 2. FL-Studio-Datenbank: ergaenzt Dateisystem-Treffer und liefert Plugins aus FLs eigenen Suchpfaden
    if (options.useFlDatabase && options.flDatabaseFolder.isDirectory())
    {
        progress (tr ("Lese FL-Studio-Plugin-Datenbank …"));

        for (const auto& entry : juce::RangedDirectoryIterator (options.flDatabaseFolder, true, "*.fst", juce::File::findFiles))
        {
            if (shouldStop()) break;

            InstalledBinary fl;
            if (! readFlDatabaseEntry (entry.getFile(), fl))
                continue;

            bool merged = false;

            if (fl.path.isNotEmpty())
            {
                auto it = byPath.find (fl.path.toLowerCase());
                if (it != byPath.end())
                {
                    size_t target = it->second.front();
                    for (auto idx : it->second)
                        if (text::normalise (fileSystem[idx].name) == text::normalise (fl.name))
                            target = idx;

                    auto& fs = fileSystem[target];
                    fs.name = fl.name;                                  // so heisst es in FL
                    if (fl.vendor.isNotEmpty()) fs.vendor = fl.vendor;
                    if (fl.kind != Kind::Unknown) fs.kind = fl.kind;
                    if (fs.uniqueId.isEmpty()) fs.uniqueId = fl.uniqueId;
                    fs.source = "FL Studio + Dateisystem";
                    merged = true;
                }
            }

            if (! merged)
                result.push_back (fl);
        }
    }

    for (auto& b : fileSystem)
        result.push_back (b);

    result.erase (std::remove_if (result.begin(), result.end(), isHelperFile), result.end());

    // 3. FL-eigene Plugins. Ob sie angezeigt werden, entscheidet die Einstellung erst bei der Auswertung.
    if (! shouldStop())
        findFlNativePlugins (options.folders, result);

    progress (tr ("Scan abgeschlossen"));
    return result;
}

} // namespace pvm
