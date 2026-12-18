#pragma once

#include "Retort.h"
#include "Record.h"

#include <windows.h>
#include <commctrl.h>

void BuildSpellEffectsItems(const RecordsCollection& records_map, MagicEffectItems& items);

void BuildIngredients(const RecordsCollection& records_map, IngedientsItems& ingredients_items);

int ReadESM(RecordsCollection& records_map);

int GetImageIndex(const std::wstring& imagePath, HIMAGELIST hImageList, std::unordered_map<std::wstring, int>& imageCache);
