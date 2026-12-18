#pragma once

#include "resource.h"

#include <string>
#include <unordered_map>

struct MagicEffectItem
{
    const std::wstring name;
    const std::wstring description;
    const std::wstring icon;
    const int effectID;
    const int attrID;
};

using MagicEffectItems = std::unordered_map<unsigned int, MagicEffectItem>;

struct IngedientsItem
{
    const std::wstring name;
    const std::wstring icon;
    int effectId[4];
    int attrId[4];
    // technically need another one for skill ID, 
    // but there are no alchemical ingredients that affect skills

    IngedientsItem(
        const std::wstring& _name,
        const std::wstring& _icon,
        const int* pEffects,
        const int* pAttrs)
        : name(_name), icon(_icon)
    {
        std::copy(pEffects, pEffects + 4, effectId);
        std::copy(pAttrs, pAttrs + 4, attrId);
    };
};

using IngedientsItems = std::unordered_map<std::wstring, IngedientsItem>;
