#pragma once

#include "Types.h"
#include <functional>
#include <vector>

namespace pvm
{

struct ScanOptions
{
    juce::Array<juce::File> folders;
    bool useFlDatabase = true;
    juce::File flDatabaseFolder;
};

/** Ermittelt installierte Plugins, OHNE sie zu laden (kein Absturzrisiko fuer FL Studio):

    1. FL-Studio-Plugin-Datenbank (Documents\Image-Line\FL Studio\Presets\Plugin database\Installed):
       Jede .fst-Datei enthaelt Name, Hersteller, Pfad und Plugin-ID. Dadurch werden auch FLs
       eigene, benutzerdefinierte Suchpfade automatisch beruecksichtigt.
    2. Dateisystem-Scan der Standard- und eigenen Ordner:
       - VST3-Bundles: Contents\Resources\moduleinfo.json (Name, Hersteller, Version, CID, Kategorie)
       - DLL/VST3/CLAP-Dateien: Windows-Versionsressource + PE-Exporttabelle
         (nur DLLs mit VSTPluginMain/main werden als VST2 gezaehlt).
*/
class PluginScanner
{
public:
    using StopCheck = std::function<bool()>;
    using Progress = std::function<void (const juce::String&)>;

    static juce::Array<juce::File> getDefaultFolders();
    static juce::File getDefaultFlDatabaseFolder();

    static std::vector<InstalledBinary> scan (const ScanOptions& options, const StopCheck& shouldStop, const Progress& progress);

    /** Liest einen Eintrag der FL-Studio-Plugin-Datenbank (.fst). */
    static bool readFlDatabaseEntry (const juce::File& fstFile, InstalledBinary& result);

private:
    static void scanFolder (const juce::File& folder, int depth, std::vector<InstalledBinary>& out, const StopCheck& shouldStop);
    static void readVst3Bundle (const juce::File& bundle, std::vector<InstalledBinary>& out);
    static void readBinaryFile (const juce::File& file, Format format, std::vector<InstalledBinary>& out);
    static void applyVersionInfo (const juce::File& file, InstalledBinary& b);
};

} // namespace pvm
