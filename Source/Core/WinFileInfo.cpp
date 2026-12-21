#include "WinFileInfo.h"

#ifdef _WIN32

#ifndef NOMINMAX
 #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
 #define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <cwchar>
#include <vector>

#pragma comment (lib, "version.lib")

namespace pvm::win
{

static std::wstring queryString (const std::vector<unsigned char>& buffer, WORD lang, WORD codePage, const wchar_t* key)
{
    wchar_t subBlock[128] {};
    swprintf (subBlock, 128, L"\\StringFileInfo\\%04x%04x\\%ls", lang, codePage, key);

    LPVOID ptr = nullptr;
    UINT len = 0;

    if (VerQueryValueW (buffer.data(), subBlock, &ptr, &len) && ptr != nullptr && len > 0)
        return std::wstring (static_cast<const wchar_t*> (ptr));

    return {};
}

bool readVersionStrings (const std::wstring& path, VersionStrings& out)
{
    DWORD dummy = 0;
    const DWORD size = GetFileVersionInfoSizeW (path.c_str(), &dummy);
    if (size == 0)
        return false;

    std::vector<unsigned char> buffer (size);
    if (! GetFileVersionInfoW (path.c_str(), 0, size, buffer.data()))
        return false;

    struct LangCodePage { WORD lang; WORD codePage; };
    std::vector<LangCodePage> pairs;

    LangCodePage* translations = nullptr;
    UINT translationBytes = 0;

    if (VerQueryValueW (buffer.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<LPVOID*> (&translations), &translationBytes)
        && translations != nullptr)
    {
        for (UINT i = 0; i < translationBytes / sizeof (LangCodePage); ++i)
            pairs.push_back (translations[i]);
    }

    pairs.push_back ({ 0x0409, 0x04b0 });
    pairs.push_back ({ 0x0409, 0x04e4 });
    pairs.push_back ({ 0x0000, 0x04b0 });

    for (auto& p : pairs)
    {
        out.company        = queryString (buffer, p.lang, p.codePage, L"CompanyName");
        out.product        = queryString (buffer, p.lang, p.codePage, L"ProductName");
        out.description    = queryString (buffer, p.lang, p.codePage, L"FileDescription");
        out.fileVersion    = queryString (buffer, p.lang, p.codePage, L"FileVersion");
        out.productVersion = queryString (buffer, p.lang, p.codePage, L"ProductVersion");

        if (! out.company.empty() || ! out.product.empty() || ! out.fileVersion.empty())
            return true;
    }

    VS_FIXEDFILEINFO* fixed = nullptr;
    UINT fixedLen = 0;

    if (VerQueryValueW (buffer.data(), L"\\", reinterpret_cast<LPVOID*> (&fixed), &fixedLen) && fixed != nullptr)
    {
        wchar_t v[64] {};
        swprintf (v, 64, L"%u.%u.%u",
                  (unsigned) HIWORD (fixed->dwFileVersionMS),
                  (unsigned) LOWORD (fixed->dwFileVersionMS),
                  (unsigned) HIWORD (fixed->dwFileVersionLS));
        out.fileVersion = v;
        return true;
    }

    return false;
}

} // namespace pvm::win

#else

bool pvm::win::readVersionStrings (const std::wstring&, VersionStrings&) { return false; }

#endif
