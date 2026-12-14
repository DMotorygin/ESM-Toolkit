#pragma once

#include <Windows.h>

#include <string>
#include <vector>
#include <algorithm>
#include <cassert>
#include <filesystem>


inline std::filesystem::path GetExecutableDirectory()
{
    wchar_t buffer[MAX_PATH];
    GetModuleFileNameW(nullptr, buffer, MAX_PATH);

    return std::filesystem::path(buffer).parent_path();
}


inline bool ContainsIgnoreCase(
    const std::wstring& text,
    const std::wstring& filter)
{
    std::wstring a = text;
    std::wstring b = filter;

    std::transform(a.begin(), a.end(), a.begin(), towlower);
    std::transform(b.begin(), b.end(), b.begin(), towlower);

    return a.find(b) != std::wstring::npos;
}

/*
* 		long Strength[2]	(Male/Female)
		long Intelligence[2]
		long Willpower[2]
		long Agility[2]
		long Speed[2]
		long Endurance[2]
		long Personality[2]
		long Luck[2]
*/

inline const wchar_t* AttrToStr(int attributeID)
{
    static wchar_t* attrName[] = {
        L"Strength",
        L"Intelligence",
        L"Willpower",
        L"Agility",
        L"Speed",
        L"Endurance",
        L"Personality",
        L"Luck"
    };

    assert(attributeID >= 0 && attributeID < 8);

    return attrName[attributeID];
}

