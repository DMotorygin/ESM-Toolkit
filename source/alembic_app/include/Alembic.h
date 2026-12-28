#pragma once

#include <string>
#include <array>
#include <vector>
#include <set>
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

struct IngredientItem
{
    const std::string name;
    int effectId[4];
    int attrId[4];
    // technically need another one for skill ID, 
    // but there are no alchemical ingredients that affect skills

    IngredientItem(
        const std::string& _name,
        const int* pEffects,
        const int* pAttrs)
        : name(_name)
    {
        std::copy(pEffects, pEffects + 4, effectId);
        std::copy(pAttrs, pAttrs + 4, attrId);
    };
};

using Recipe = std::set<std::string>;

using IngredientsItems = std::unordered_map<std::string, IngredientItem>;

void BuildSpellEffectsItems(const RecordsCollection& records_map, MagicEffectItems& items);

void BuildIngredients(const RecordsCollection& records_map, IngredientsItems& ingredients_items);

void GenerateRecipes(const std::vector<int>& potion, const IngredientsItems& ingredients, std::set<Recipe>& out_recipes);

void GeneratePotion(std::set<int>& potion, const IngredientsItems& ingredients, const Recipe& recipe);

bool HasEffect(int effectID, const IngredientItem& item);

void PrintRecipes(
    const std::set<Recipe>& recipes,
    const IngredientsItems& ingredients,
    const MagicEffectItems& magic_effects);
