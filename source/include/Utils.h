#pragma once

#include <Windows.h>

#include <string>
#include <vector>
#include <set>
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

template<typename T>
inline const T* AttrToStr(int attributeID);

template<>
inline const wchar_t* AttrToStr(int attributeID)
{
    static const wchar_t* attrName[] = {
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

template<>
inline const char* AttrToStr(int attributeID)
{
    static const char* attrName[] = {
        "Strength",
        "Intelligence",
        "Willpower",
        "Agility",
        "Speed",
        "Endurance",
        "Personality",
        "Luck"
    };

    assert(attributeID >= 0 && attributeID < 8);

    return attrName[attributeID];
}


// is effect id of effect that affects attributes
inline bool DoesAffectAttribute(int effectID)
{
    return (effectID == 17 || effectID == 22 || effectID == 74 || effectID == 79);
}


inline int effectID2Hash(int effectID, int attrID)
{
    // need to check because sadly some ingredient records have non-zero attrID for effects that are not attr-affecting
    if (DoesAffectAttribute(effectID))
        return (effectID * 1000 + attrID);

    return (effectID * 1000);
}

// id of spell effect name is hardcoded in Morrowind engine
inline const char* effectIntIdToStr(int effectID)
{
    static const char* sEffectNames[] = {
        /* 0   */ "sEffectWaterBreathing",
        /* 1   */ "sEffectSwiftSwim",
        /* 2   */ "sEffectWaterWalking",
        /* 3   */ "sEffectShield",
        /* 4   */ "sEffectFireShield",
        /* 5   */ "sEffectLightningShield",
        /* 6   */ "sEffectFrostShield",
        /* 7   */ "sEffectBurden",
        /* 8   */ "sEffectFeather",
        /* 9   */ "sEffectJump",
        /* 10  */ "sEffectLevitate",
        /* 11  */ "sEffectSlowFall",
        /* 12  */ "sEffectLock",
        /* 13  */ "sEffectOpen",
        /* 14  */ "sEffectFireDamage",
        /* 15  */ "sEffectShockDamage",
        /* 16  */ "sEffectFrostDamage",
        /* 17  */ "sEffectDrainAttribute",
        /* 18  */ "sEffectDrainHealth",
        /* 19  */ "sEffectDrainSpellpoints",
        /* 20  */ "sEffectDrainFatigue",
        /* 21  */ "sEffectDrainSkill",
        /* 22  */ "sEffectDamageAttribute",
        /* 23  */ "sEffectDamageHealth",
        /* 24  */ "sEffectDamageMagicka",
        /* 25  */ "sEffectDamageFatigue",
        /* 26  */ "sEffectDamageSkill",
        /* 27  */ "sEffectPoison",
        /* 28  */ "sEffectWeaknessToFire",
        /* 29  */ "sEffectWeaknessToFrost",
        /* 30  */ "sEffectWeaknessToShock",
        /* 31  */ "sEffectWeaknessToMagicka",
        /* 32  */ "sEffectWeaknessToCommonDisease",
        /* 33  */ "sEffectWeaknessToBlightDisease",
        /* 34  */ "sEffectWeaknessToCorprusDisease",
        /* 35  */ "sEffectWeaknessToPoison",
        /* 36  */ "sEffectWeaknessToNormalWeapons",
        /* 37  */ "sEffectDisintegrateWeapon",
        /* 38  */ "sEffectDisintegrateArmor",
        /* 39  */ "sEffectInvisibility",
        /* 40  */ "sEffectChameleon",
        /* 41  */ "sEffectLight",
        /* 42  */ "sEffectSanctuary",
        /* 43  */ "sEffectNightEye",
        /* 44  */ "sEffectCharm",
        /* 45  */ "sEffectParalyze",
        /* 46  */ "sEffectSilence",
        /* 47  */ "sEffectBlind",
        /* 48  */ "sEffectSound",
        /* 49  */ "sEffectCalmHumanoid",
        /* 50  */ "sEffectCalmCreature",
        /* 51  */ "sEffectFrenzyHumanoid",
        /* 52  */ "sEffectFrenzyCreature",
        /* 53  */ "sEffectDemoralizeHumanoid",
        /* 54  */ "sEffectDemoralizeCreature",
        /* 55  */ "sEffectRallyHumanoid",
        /* 56  */ "sEffectRallyCreature",
        /* 57  */ "sEffectDispel",
        /* 58  */ "sEffectSoultrap",
        /* 59  */ "sEffectTelekinesis",
        /* 60  */ "sEffectMark",
        /* 61  */ "sEffectRecall",
        /* 62  */ "sEffectDivineIntervention",
        /* 63  */ "sEffectAlmsiviIntervention",
        /* 64  */ "sEffectDetectAnimal",
        /* 65  */ "sEffectDetectEnchantment",
        /* 66  */ "sEffectDetectKey",
        /* 67  */ "sEffectSpellAbsorption",
        /* 68  */ "sEffectReflect",
        /* 69  */ "sEffectCureCommonDisease",
        /* 70  */ "sEffectCureBlightDisease",
        /* 71  */ "sEffectCureCorprusDisease",
        /* 72  */ "sEffectCurePoison",
        /* 73  */ "sEffectCureParalyzation",
        /* 74  */ "sEffectRestoreAttribute",
        /* 75  */ "sEffectRestoreHealth",
        /* 76  */ "sEffectRestoreSpellPoints",
        /* 77  */ "sEffectRestoreFatigue",
        /* 78  */ "sEffectRestoreSkill",
        /* 79  */ "sEffectFortifyAttribute",
        /* 80  */ "sEffectFortifyHealth",
        /* 81  */ "sEffectFortifySpellpoints",
        /* 82  */ "sEffectFortifyFatigue",
        /* 83  */ "sEffectFortifySkill",
        /* 84  */ "sEffectFortifyMagickaMultiplier",
        /* 85  */ "sEffectAbsorbAttribute",
        /* 86  */ "sEffectAbsorbHealth",
        /* 87  */ "sEffectAbsorbSpellPoints",
        /* 88  */ "sEffectAbsorbFatigue",
        /* 89  */ "sEffectAbsorbSkill",
        /* 90  */ "sEffectResistFire",
        /* 91  */ "sEffectResistFrost",
        /* 92  */ "sEffectResistShock",
        /* 93  */ "sEffectResistMagicka",
        /* 94  */ "sEffectResistCommonDisease",
        /* 95  */ "sEffectResistBlightDisease",
        /* 96  */ "sEffectResistCorprusDisease",
        /* 97  */ "sEffectResistPoison",
        /* 98  */ "sEffectResistNormalWeapons",
        /* 99  */ "sEffectResistParalysis",
        /* 100 */ "sEffectRemoveCurse",
        /* 101 */ "sEffectTurnUndead",
        /* 102 */ "sEffectSummonScamp",
        /* 103 */ "sEffectSummonClannfear",
        /* 104 */ "sEffectSummonDaedroth",
        /* 105 */ "sEffectSummonDremora",
        /* 106 */ "sEffectSummonAncestralGhost",
        /* 107 */ "sEffectSummonSkeletalMinion",
        /* 108 */ "sEffectSummonLeastBonewalker",
        /* 109 */ "sEffectSummonGreaterBonewalker",
        /* 110 */ "sEffectSummonBonelord",
        /* 111 */ "sEffectSummonWingedTwilight",
        /* 112 */ "sEffectSummonHunger",
        /* 113 */ "sEffectSummonGoldensaint",
        /* 114 */ "sEffectSummonFlameAtronach",
        /* 115 */ "sEffectSummonFrostAtronach",
        /* 116 */ "sEffectSummonStormAtronach",
        /* 117 */ "sEffectFortifyAttackBonus",
        /* 118 */ "sEffectCommandCreatures",
        /* 119 */ "sEffectCommandHumanoids",
        /* 120 */ "sEffectBoundDagger",
        /* 121 */ "sEffectBoundLongsword",
        /* 122 */ "sEffectBoundMace",
        /* 123 */ "sEffectBoundBattleAxe",
        /* 124 */ "sEffectBoundSpear",
        /* 125 */ "sEffectBoundLongbow",
        /* 126 */ "sEffectExtraSpell",
        /* 127 */ "sEffectBoundCuirass",
        /* 128 */ "sEffectBoundHelm",
        /* 129 */ "sEffectBoundBoots",
        /* 130 */ "sEffectBoundShield",
        /* 131 */ "sEffectBoundGloves",
        /* 132 */ "sEffectCorpus",
        /* 133 */ "sEffectVampirism",
        /* 134 */ "sEffectSummonCenturionSphere",
        /* 135 */ "sEffectSunDamage",
        /* 136 */ "sEffectStuntedMagicka",
        /* 137 */ "sEffectSummonFabricant",
        /* 138 */ "sEffectSummonCreature01",
        /* 139 */ "sEffectSummonCreature02",
        /* 140 */ "sEffectSummonCreature03",
        /* 141 */ "sEffectSummonCreature04",
        /* 142 */ "sEffectSummonCreature05",
    };

    assert(effectID >= 0 && effectID <= 142);

    return sEffectNames[effectID];
}

static const std::set<std::wstring> unique_igr_IDs = {
    L"ingred_bread_01_UNI2",
    L"ingred_cursed_daedras_heart_01",
    L"ingred_Dae_cursed_diamond_01",
    L"ingred_Dae_cursed_emerald_01",
    L"ingred_guar_hide_girith",
    L"ingred_human_meat_01",
    L"ingred_guar_hide_marsus",
    L"ingred_scrib_jelly_02",
    L"ingred_bread_01_UNI3",
    L"ingred_Dae_cursed_pearl_01",
    L"poison_goop00",
    L"ingred_Dae_cursed_raw_ebony_01",
    L"ingred_raw_glass_tinos",
    L"ingred_gold_kanet_unique",
    L"ingred_Dae_cursed_ruby_01",
    L"ingred_treated_bittergreen_uniq",
    L"ingred_blood_innocent_unique",
    L"ingred_eyeball_unique",
    L"ingred_innocent_heart",
    L"ingred_udyrfrykte_heart",
    L"ingred_wolf_heart",
    L"ingred_emerald_pinetear",
};

static const std::set<std::string> unique_igr_IDs_s = {
    "ingred_bread_01_UNI2",
    "ingred_cursed_daedras_heart_01",
    "ingred_Dae_cursed_diamond_01",
    "ingred_Dae_cursed_emerald_01",
    "ingred_guar_hide_girith",
    "ingred_human_meat_01",
    "ingred_guar_hide_marsus",
    "ingred_scrib_jelly_02",
    "ingred_bread_01_UNI3",
    "ingred_Dae_cursed_pearl_01",
    "poison_goop00",
    "ingred_Dae_cursed_raw_ebony_01",
    "ingred_raw_glass_tinos",
    "ingred_gold_kanet_unique",
    "ingred_Dae_cursed_ruby_01",
    "ingred_treated_bittergreen_uniq",
    "ingred_blood_innocent_unique",
    "ingred_eyeball_unique",
    "ingred_innocent_heart",
    "ingred_udyrfrykte_heart",
    "ingred_wolf_heart",
    "ingred_emerald_pinetear",
};
