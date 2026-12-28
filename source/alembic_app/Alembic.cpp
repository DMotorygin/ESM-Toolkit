#include "pch.h"

#include <iostream>
#include <assert.h>

#include "Reader.h"
#include "Record.h"
#include "Alembic.h"
#include "xmlUtils.h"
#include "Utils.h"

#include <stdio.h>
#include <chrono>

RecordsCollection records_map;
MagicEffectItems magic_effects;
IngredientsItems ingredients;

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

        SubrecordIDValue* pID = (SubrecordIDValue*)pMGEF->Subrecords()[0].get();
        assert(pID != nullptr);
        int effectID = pID->IntValue();

        std::string fullName = effectIntIdToStr(effectID);
        auto effectNameRecord = gameSettings.find(hashString(fullName));
        assert(effectNameRecord != gameSettings.end());
        const ESMRecordGameSetting* pGMST = effectNameRecord->second.get();
        ESMSubrecordStringValue* pSTRV =
            (ESMSubrecordStringValue*)pGMST->Subrecords().back().get();
        std::string name(pSTRV->Get().begin(), pSTRV->Get().end());

        if (DoesAffectAttribute(effectID)) {
            for (int idx = 0; idx < 8; ++idx)
                items.emplace(effectID2Hash(effectID, idx),
                    MagicEffectItem<std::string>{ name + " " + AttrToStr<char>(idx), effectID, idx });
            continue;
        }

        items.emplace(effectID2Hash(effectID, 0), MagicEffectItem<std::string>{ name, effectID, 0 });
    }
}

void BuildIngredients(const RecordsCollection& records_map,
    IngredientsItems& ingredients_items)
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
        std::string id(pName->Name().begin(), pName->Name().end());

        ESMSubrecordFriendlyName* pFName = dynamic_cast<ESMSubrecordFriendlyName*>
            (record.second.get()->Subrecords()[2].get());
        assert(pFName != nullptr);
        std::string name(pFName->Name().begin(), pFName->Name().end());

        // from Ingridient Data (second to last subrecord)
        ESMSubrecordIngridientData* pData = dynamic_cast<ESMSubrecordIngridientData*>
            (record.second.get()->Subrecords()[3].get());
        assert(pData != nullptr);

        ingredients_items.emplace(id, IngredientItem{ name, pData->EffectID(), pData->AttrID() });
    }
}

bool HasEffect(int effectID, const IngredientItem& item)
{
    bool hasEffect = (
        (effectID == effectID2Hash(item.effectId[0], item.attrId[0])) ||
        (effectID == effectID2Hash(item.effectId[1], item.attrId[1])) ||
        (effectID == effectID2Hash(item.effectId[2], item.attrId[2])) ||
        (effectID == effectID2Hash(item.effectId[3], item.attrId[3]))
        );

    return hasEffect;
}

using Pair = std::pair<std::string, std::string>;

void generate(
    const std::set<std::set<Pair>>& sets,
    std::set<std::set<Pair>>::const_iterator it,
    std::set<std::string> current,
    std::set<Recipe>& out)
{
    if (it == sets.end()) {
        if (current.size() > 4) // recipies with more than 4 ingredients are not allowed
            return;

        out.insert(std::move(current));

        return;
    }

    for (const auto& [first, second] : *it) {
        auto next = current;

        next.insert(first);
        next.insert(second);

        generate(sets, std::next(it), next, out);
    }
}

void GenerateRecipes(const std::vector<int>& potion, const IngredientsItems& ingredients, std::set<Recipe>& out_recipes)
{
    out_recipes.clear();

    std::vector<std::vector<std::string>> candidate_ingredients;
    candidate_ingredients.resize(potion.size());
    
    for (size_t effectIdx = 0; effectIdx < potion.size(); ++effectIdx) {
        for (const auto& item : ingredients) {
            const IngredientItem& ingredient = item.second;

            if (HasEffect(potion[effectIdx], ingredient))
                candidate_ingredients[effectIdx].push_back(item.first);
        }

        if (candidate_ingredients[effectIdx].empty())
            return;
    }

    std::set<std::set<std::pair<std::string, std::string>>> effect_pairs;

    for (const auto& effect_ingredients : candidate_ingredients) {
        std::set<std::pair<std::string, std::string>> pairs;

        for (size_t idx = 0; idx < effect_ingredients.size(); ++idx) {
            for (size_t ii = idx + 1; ii < effect_ingredients.size(); ++ii) {
                pairs.insert({ effect_ingredients[idx], effect_ingredients[ii] });
            }
        }

        effect_pairs.insert(std::move(pairs));
    }

    generate(effect_pairs, effect_pairs.begin(), {}, out_recipes);
}

void GeneratePotion(std::set<int>& potion, const Recipe& recipe)
{
    std::set<int> candidate_potion_effects;

    for (const std::string& ingredient_id : recipe) {
        IngredientsItems::iterator item = ingredients.find(ingredient_id);
        if (item == ingredients.end())
            continue;

        for (short idx = 0; idx < 4; ++idx) {
            int hash = effectID2Hash(item->second.effectId[idx], item->second.attrId[idx]);

            if (candidate_potion_effects.find(hash) != candidate_potion_effects.end())
                potion.insert(hash);
        }

        for (short idx = 0; idx < 4; ++idx)
            candidate_potion_effects.insert(effectID2Hash(item->second.effectId[idx], item->second.attrId[idx]));
    }
}

void PrintRecipes(
    const std::set<Recipe>& recipes,
    const IngredientsItems& ingredients)
{
    for (const auto& recipe : recipes) {
        for (const auto& ingredient_id : recipe) {
            auto it = ingredients.find(ingredient_id);

            if (it != ingredients.end())
                std::cout << it->second.name;
            else
                std::cout << ingredient_id;

            std::cout << ", ";
        }

        std::cout << " : ";
        std::set<int> potion;
        GeneratePotion(potion, recipe);
        for (const auto magic_effectid : potion) {
            auto it = magic_effects.find(magic_effectid);

            if (it == magic_effects.end())
                continue;

            std::cout << it->second.name;
            std::cout << ", ";
        }

        std::cout << '\n';
    }
}

typedef std::chrono::high_resolution_clock chrono;
typedef std::chrono::milliseconds ms;
typedef std::chrono::duration<float> fsec;

// Args example:
// "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Morrowind\\Data Files\\Morrowind.esm"  "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Morrowind\\Data Files\\Tribunal.esm" "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Morrowind\\Data Files\\Bloodmoon.esm"
int main(int argc, char* argv[])
{
    if (argc < 3)
        return 1;

    // read esm
    for (int idx = 1; idx < argc; ++idx)
    {
        std::string filepath(argv[idx]);
        bool success = ReadBinESMToMap(filepath, records_map);
        assert(success);
        if (!success)
            return 1;
    }

    // make spell effects and igridients data structures
    BuildSpellEffectsItems(records_map, magic_effects);
    BuildIngredients(records_map, ingredients);

    // purge quest ingridients
    for (auto item = ingredients.begin(); item != ingredients.end(); )
    {
        std::string ingrID = item->first;
        ingrID.pop_back(); // remove '\0'
        if (unique_igr_IDs_s.find(ingrID) != unique_igr_IDs_s.end())
            item = ingredients.erase(item);
        else
            item++;
    }

    // read from input what potion is requested to make
    // - placeholder for now
    std::vector<int> potion = { 0, 1000 };

    // time logging
    chrono::time_point t0 = chrono::now();

    // generate all possible recipes of this potion
    std::set<Recipe> recipes;
    GenerateRecipes(potion, ingredients, recipes);

    // output time log
    chrono::time_point t1 = chrono::now();
    fsec fs = t1 - t0;
    ms d = std::chrono::duration_cast<ms>(fs);
    std::cout << "time spent making recepues: " << std::to_string(d.count()).c_str() << " ms\n";

    // print them into console
    // - both ingredients and spell effects
    PrintRecipes(recipes, ingredients);

    std::cout << "Run Completed!\n";
    return 0;
}
