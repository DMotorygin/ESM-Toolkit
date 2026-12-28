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

    std::vector<int> potion;

    // read from input what potion is requested to make
    std::cout << "Enter potion IDs (comma-separated): ";
    std::string input;
    std::getline(std::cin, input);
    std::stringstream ss(input);
    std::string token;

    while (std::getline(ss, token, ','))
    {
        potion.push_back(std::stoi(token));
    }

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
    PrintRecipes(recipes, ingredients, magic_effects);

    std::cout << "Run Completed!\n";
    return 0;
}

