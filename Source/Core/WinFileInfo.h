#pragma once

#include <string>

namespace pvm::win
{

/** Versions-Ressource einer Windows-DLL (Hersteller, Produktname, Version). */
struct VersionStrings
{
    std::wstring company, product, description, fileVersion, productVersion;
};

/** Liest die Versions-Ressource, ohne die DLL zu laden. Liefert false, wenn keine vorhanden ist. */
bool readVersionStrings (const std::wstring& path, VersionStrings& out);

} // namespace pvm::win
