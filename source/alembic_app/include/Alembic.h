#pragma once

#include <string>
#include <unordered_map>
#include <algorithm>

template<typename T>
struct MagicEffectItem
{
    const T name;
    const int effectID;
    const int attrID;
};

using MagicEffectItems = std::unordered_map<unsigned int, MagicEffectItem<std::string>>;

template<typename T>
struct IngedientsItem
{
    const T name;
    int effectId[4];
    int attrId[4];
    // technically need another one for skill ID, 
    // but there are no alchemical ingredients that affect skills

    IngedientsItem(
        const T& _name,
        const int* pEffects,
        const int* pAttrs)
        : name(_name)
    {
        std::copy(pEffects, pEffects + 4, effectId);
        std::copy(pAttrs, pAttrs + 4, attrId);
    };
};

using IngedientsItems = std::unordered_map<std::string, IngedientsItem<std::string>>;

