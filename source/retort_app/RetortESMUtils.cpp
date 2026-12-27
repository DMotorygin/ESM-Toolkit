
#include "RetortESMUtils.h"
#include "Record.h"
#include "Reader.h"
#include "Utils.h"

#include <windows.h>
#include <objidl.h>
#include <shellapi.h>
#include <gdiplus.h>
#include <commctrl.h>

#include <map>
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <cwctype>

using namespace Gdiplus;

#pragma comment(lib, "Comctl32.lib")
#pragma comment(lib, "Gdiplus.lib")

void BuildSpellEffectsItems(const RecordsCollection& records_map, MagicEffectItems& items)
{
    using Map = std::map<unsigned int, std::unique_ptr<ESMRecordMagicEffect>>;
    auto& records = std::get<Map>(records_map);

    using GameSettingsMap = std::map<unsigned int, std::unique_ptr<ESMRecordGameSetting>>;
    auto& gameSettings = std::get<GameSettingsMap>(records_map);

    for (auto& record : records)
    {
        const ESMRecordMagicEffect* pMGEF = record.second.get();

        ESMSubrecordDescription* pDesc =
            (ESMSubrecordDescription*)pMGEF->Subrecords().back().get();
        assert(pDesc != nullptr);
        std::string mgefDesc = pDesc->Get();
        std::wstring description(mgefDesc.begin(), mgefDesc.end());

        SubrecordIDValue* pID = (SubrecordIDValue*)pMGEF->Subrecords()[0].get();
        assert(pID != nullptr);

        ESMSubrecordEffectIconStringValue* pIconString =
            (ESMSubrecordEffectIconStringValue*)pMGEF->Subrecords()[2].get();
        assert(pIconString != nullptr);
        std::string iconName = pIconString->Get();
        std::wstring icon(iconName.begin(), iconName.end());
        icon.erase(0, 7);
        icon.erase(icon.length() - 5);
        std::wstring name = icon;
        std::transform(name.begin(), name.end(), name.begin(),
            [](wchar_t c) { return std::towlower(c); });
        icon.insert(0, L"b_tx_s_");
        icon += L".png";
        std::filesystem::path iconPath =
            GetExecutableDirectory() / L"PNG" / icon;
        icon = iconPath;

        int effectID = pID->IntValue();

        std::string fullName = effectIntIdToStr(effectID);
        auto effectNameRecord = gameSettings.find(hashString(fullName));
        assert(effectNameRecord != gameSettings.end());
        const ESMRecordGameSetting* pGMST = effectNameRecord->second.get();
        ESMSubrecordStringValue* pSTRV =
            (ESMSubrecordStringValue*)pGMST->Subrecords().back().get();
        std::wstring name2(pSTRV->Get().begin(), pSTRV->Get().end());

        if (DoesAffectAttribute(effectID)) {
            for (int idx = 0; idx < 8; ++idx)
                items.emplace(effectID2Hash(effectID, idx),
                    MagicEffectItem{ name2 + L" " + AttrToStr<wchar_t>(idx), description, icon, effectID, idx });
            continue;
        }

        items.emplace(effectID2Hash(effectID, 0), MagicEffectItem{ name2, description, icon, effectID, 0 });
    }
}

void GetIngridIconPath(std::wstring& icon)
{
    icon.erase(0, 2);
    icon.erase(icon.length() - 5);
    std::wstring name = icon;
    std::transform(name.begin(), name.end(), name.begin(),
        [](wchar_t c) { return std::towlower(c); });
    //icon.insert(0, L"b_tx_s_");
    icon += L".png";
    std::filesystem::path iconPath =
        GetExecutableDirectory() / L"PNG" / icon;
    icon = iconPath;
}

void BuildIngredients(const RecordsCollection& records_map, 
    IngedientsItems& ingredients_items)
{
    using Map = std::map<unsigned int, std::unique_ptr<ESMRecordGeneral>>;
    auto& records = std::get<Map>(records_map);

    for (auto& record : records)
    {
        if (record.second.get()->GetRecordType() != "INGR")
            continue;

        ESMSubrecordName* pName = dynamic_cast<ESMSubrecordName*>
            (record.second.get()->Subrecords()[0].get());
        assert(pName != nullptr);
        std::wstring id (pName->Name().begin(), pName->Name().end());

        ESMSubrecordFriendlyName* pFName = dynamic_cast<ESMSubrecordFriendlyName*>
            (record.second.get()->Subrecords()[2].get());
        assert(pFName != nullptr);
        std::wstring name (pFName->Name().begin(), pFName->Name().end());

        // effect icon string (last subrecord)
        ESMSubrecordEffectIconStringValue* pIconString = dynamic_cast<ESMSubrecordEffectIconStringValue*>
            (record.second.get()->Subrecords().back().get());
        assert(pIconString != nullptr);
        std::wstring icon(pIconString->Get().begin(), pIconString->Get().end());
        GetIngridIconPath(icon);

        // from Ingridient Data (second to last subrecord)
        ESMSubrecordIngridientData* pData = dynamic_cast<ESMSubrecordIngridientData*>
            (record.second.get()->Subrecords()[3].get());
        assert(pData != nullptr);

        ingredients_items.emplace(id, IngedientsItem{name, icon, pData->EffectID(), pData->AttrID()});
    }
}

int ReadESM(RecordsCollection& records_map)
{
    // parse input
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv == nullptr || argc < 2)
        return 1;

    // read esm
    for (int idx = 1; idx < argc; ++idx)
    {
        std::wstring widePath(argv[idx]);
        std::string filepath(widePath.begin(), widePath.end());
        bool success = ReadBinESMToMap(filepath, records_map);
        assert(success);
        if (!success)
            return 1;
    }

    LocalFree(argv);

    return 0;
}

int GetImageIndex(const std::wstring& imagePath, 
    HIMAGELIST hImageList,
    std::unordered_map<std::wstring, int>& imageCache)
{
    // Already loaded?
    auto it = imageCache.find(imagePath);

    if (it != imageCache.end())
        return it->second;

    // Load image
    Bitmap bitmap(imagePath.c_str());

    if (bitmap.GetLastStatus() != Ok)
        return -1;

    HBITMAP hBitmap = nullptr;

    if (bitmap.GetHBITMAP(Color(0, 0, 0, 0), &hBitmap) != Ok)
        return -1;

    int imageIndex = ImageList_Add(
        hImageList,
        hBitmap,
        nullptr
    );

    DeleteObject(hBitmap);

    if (imageIndex >= 0)
        imageCache.emplace(imagePath, imageIndex);

    return imageIndex;
}

