/* elementdata.c - PORT: what the elements are, see element.h. All of it is invented, but for the options of
 * the original (17..22) and the looks of the monsters. */
#include "game/char/element.h"

#include <stdio.h>

#define T(szName, sKind, nStep) {szName, ELEMENTKIND_##sKind, nStep}
#define M(szName, nLook, bTint) {szName, nLook, ELEMENT_OWN_PALETTE, bTint}
#define GOLEM(szName, bTint)    {szName, 522, -1, bTint} /* the Lunatic Golem, in the colours of its sprite */

static const ELEMENTINFO s_aInfo[ELEMENT_COUNT] = {
    [ELEMENT_FIRE] = {"Fire", "Fire Burst", "burning",
        "Some blows set off a Fire Burst. It hits every enemy around your target for 50% of your normal damage.",
        17, 50, 50, 3, -1, {{0}}, {"Blaze", "Ember", "Forge"},
        {T("Kindle", CHANCE, 2), T("Hot Coals", POWER, 12), T("White Heat", CRIT, 10), T("Wide Blaze", REACH, 1),
         T("Chain Burst", CHAIN, 20), T("Firestorm", NOVA, 12),
         T("Lingering Burn", DOT, 8), T("Feed the Flames", EXPOSE, 5), T("Slow Fire", TIME, 1), T("Smoke", WEAKEN, 8),
         T("Scorched Ground", STUN, 10), T("Wildfire", SPREAD, 1),
         T("Tempered", GUARD, 3), T("Warm Blood", REGEN, 1), T("Searing Skin", THORNS, 15), T("Hearth Fire", PARTY, 1),
         T("Cornered Flame", RAGE, 8), T("Phoenix", SURVIVE, 90)},
        {{"Ember Shard", "A splinter that never cools down. Monsters of the Fire trial drop it. Used at the Fusion Machine."},
         {"Molten Core", "The glowing heart of a boss of the Fire trial. The higher levels of Fire will need it."}},
        {M("Trial Ghostfire", 504, 0), M("Trial Burning Cactus", 478, 0), M("Hell Ghostfire", 456, 0), M("Raging Minotaur", 521, 0)},
        {{0}}},
    [ELEMENT_FREEZE] = {"Freeze", "Frostbite", "frozen",
        "Some blows set off Frostbite: 70% of your normal damage, and the enemy moves and strikes slower.",
        19, 75, 70, 0, 0x3a, {{0}}, {"Shatter", "Winter", "Glacier"},
        {T("Cold Snap", CHANCE, 2), T("Ice Pick", POWER, 12), T("Brittle", EXPOSE, 5), T("Hairline Crack", CRIT, 15),
         T("Flying Shards", SPLASH, 20), T("Absolute Zero", STUN, 60),
         T("Creeping Cold", TIME, 1), T("Frozen Blood", WEAKEN, 5), T("Frost Burn", DOT, 8), T("Avalanche", CHAIN, 20),
         T("First Snow", OPENER, 10), T("Endless Winter", SPREAD, 1),
         T("Ice Armor", GUARD, 3), T("Cold Mirror", THORNS, 15), T("Clear Mind", MANA, 2), T("Frozen Shell", SHIELD, 10),
         T("Permafrost", REGEN, 1), T("Heart of Ice", SURVIVE, 90)},
        {{"Frost Splinter", "Ice that does not melt in your hand. Monsters of the Freeze trial drop it. Used at the Fusion Machine."},
         {"Frozen Core", "The cold heart of a boss of the Freeze trial. The higher levels of Freeze will need it."}},
        {M("Trial Snow Spirit", 481, 0), M("Trial Frost Claw", 397, 1), M("Winter Werewolf", 489, 1), GOLEM("Frost Golem", 1)},
        {{52, 64, 104}, {150, 176, 212}, {240, 248, 255}}},
    [ELEMENT_WIND] = {"Wind", "Gust", "staggered",
        "Some blows set off a Gust: 70% of your normal damage, and the enemy is stunned for 2 seconds.",
        18, 50, 70, 0, 0x39, {{0}}, {"Gale", "Sky", "Breeze"},
        {T("Swift Draft", CHANCE, 1), T("Cutting Air", POWER, 12), T("Crosswind", SPLASH, 15), T("Second Gust", TWICE, 15),
         T("Updraft", CHAIN, 20), T("Hurricane", NOVA, 12),
         T("Open Sky", OPENER, 6), T("Off Balance", EXPOSE, 5), T("Long Gust", TIME, 1), T("Falcon Strike", CRIT, 15),
         T("Giant Feller", BOSS, 6), T("Eye of the Storm", MIGHT, 12),
         T("Light Step", GUARD, 3), T("Fresh Air", REGEN, 1), T("Tailwind", MANA, 2), T("Veil of Air", SHIELD, 10),
         T("Second Breath", LIFEKILL, 2), T("Free as Air", SURVIVE, 90)},
        {{"Gale Feather", "It never falls to the ground by itself. Monsters of the Wind trial drop it. Used at the Fusion Machine."},
         {"Eye of the Gale", "A storm that fits into a hand, from a boss of the Wind trial. The higher levels of Wind will need it."}},
        {M("Trial Blade Bat", 428, 0), M("Trial White Sting", 405, 0), M("Gale Slime", 451, 1), M("Tempest Minotaur", 521, 1)},
        {{40, 70, 72}, {120, 164, 140}, {214, 236, 200}}},
    [ELEMENT_DIVINE] = {"Divine", "Judgement", "judged",
        "Some blows set off a Judgement: 70% of your normal damage, and the armor of the enemy breaks for 5 seconds.",
        20, 50, 70, 0, 0x3b, {{0}}, {"Wrath", "Mercy", "Bulwark"},
        {T("Calling", CHANCE, 2), T("Righteous Blow", POWER, 12), T("Verdict", EXPOSE, 5), T("Final Word", EXECUTE, 10),
         T("Halo", SPLASH, 20), T("Day of Wrath", NOVA, 10),
         T("Healing Light", PARTY, 1), T("Grace", REGEN, 1), T("Blessing", MANA, 2), T("Absolution", LIFEKILL, 2),
         T("Awe", WEAKEN, 7), T("Miracle", SURVIVE, 60),
         T("Faith", GUARD, 3), T("Holy Shield", SHIELD, 6), T("Retribution", THORNS, 15), T("Giant Slayer", BOSS, 9),
         T("Blinding Light", STUN, 12), T("Champion", MIGHT, 12)},
        {{"Light Fragment", "A piece of a star that somebody prayed to. Monsters of the Divine trial drop it. Used at the Fusion Machine."},
         {"Sacred Core", "The warm heart of a boss of the Divine trial. The higher levels of Divine will need it."}},
        {M("Trial Elf Spirit", 437, 1), M("Trial Sun Wasp", 405, 1), M("Temple Watcher", 491, 1), GOLEM("Golden Golem", 1)},
        {{92, 70, 50}, {214, 184, 128}, {255, 246, 212}}},
    [ELEMENT_DARKNESS] = {"Darkness", "Void Strike", "cursed",
        "Now and then a blow becomes a Void Strike. It is rare, but it does 300% of your normal damage.",
        21, 15, 300, 0, 0x3d, {{0}}, {"Void", "Curse", "Shadow"},
        {T("Whisper", CHANCE, 1), T("Deeper Dark", POWER, 12), T("Nightfall", SPLASH, 20), T("Abyss", CRIT, 15),
         T("Echo", TWICE, 12), T("Event Horizon", NOVA, 25),
         T("Withering", DOT, 10), T("Doom", EXPOSE, 6), T("Long Night", TIME, 2), T("Dread", WEAKEN, 8),
         T("Harvest", EXECUTE, 10), T("Creeping Shadow", SPREAD, 1),
         T("Dark Pact", RAGE, 6), T("Shade", GUARD, 3), T("Soul Tax", LEECH, 5), T("Ambush", OPENER, 10),
         T("Feast", LIFEKILL, 2), T("Undying", SURVIVE, 90)},
        {{"Shadow Shard", "No light comes back out of it. Monsters of the Darkness trial drop it. Used at the Fusion Machine."},
         {"Void Core", "It looks back at you. From a boss of the Darkness trial. The higher levels of Darkness will need it."}},
        {M("Trial Black Soul", 446, 0), M("Trial Dark Scripture", 505, 0), M("Spirit of the Void", 552, 0), M("Lord of the Void", 510, 0)},
        {{20, 14, 34}, {72, 54, 100}, {150, 126, 180}}},
    [ELEMENT_POISON] = {"Poison", "Venom", "poisoned",
        "Many blows leave Venom in the enemy. It loses health for 10 seconds, but Venom does no damage at once.",
        22, 100, 0, 0, 0x3c, {{0}}, {"Venom", "Plague", "Antidote"},
        {T("Coated Blade", CHANCE, 3), T("Strong Dose", DOT, 10), T("Weak Point", EXPOSE, 5), T("Slow Poison", TIME, 2),
         T("Toxic Cloud", SPLASH, 20), T("Overdose", STUN, 40),
         T("Infection", WEAKEN, 4), T("Rot", EXECUTE, 6), T("Fever", BOSS, 5), T("Carrier", CHAIN, 20),
         T("Fresh Blood", OPENER, 9), T("Epidemic", SPREAD, 1),
         T("Thick Skin", GUARD, 3), T("Bitter Herbs", REGEN, 1), T("Poisoned Spikes", THORNS, 15), T("Numbness", SHIELD, 10),
         T("Strange Harvest", LIFEKILL, 2), T("Immune System", SURVIVE, 90)},
        {{"Venom Fang", "Do not touch the tip. Monsters of the Poison trial drop it. Used at the Fusion Machine."},
         {"Toxic Gland", "It still works. From a boss of the Poison trial. The higher levels of Poison will need it."}},
        {M("Trial Toxic Slime", 429, 0), M("Trial Sting Maggot", 513, 0), M("Ancient Venom Spider", 533, 0), M("Plague Giant", 471, 0)},
        {{24, 34, 26}, {86, 104, 54}, {176, 190, 104}}},
    [ELEMENT_CALM] = {"Calm", "Stillness", "calmed",
        "Some blows bring Stillness: 80% of your normal damage, and for 4 seconds you take 15% less damage yourself.",
        37, 100, 80, 0, -1, {{ELEMENTKIND_SHIELD, 15}}, {"Stillness", "Focus", "Harmony"},
        {T("Deep Breath", CHANCE, 3), T("Quiet Water", SHIELD, 5), T("Patience", GUARD, 3), T("Empty Mind", MANA, 3),
         T("Stone Garden", THORNS, 20), T("Unmoved", SURVIVE, 90),
         T("One Point", POWER, 12), T("Measured Blow", OPENER, 6), T("Clear Sight", CRIT, 10), T("Single Cut", EXECUTE, 10),
         T("Great Beast", BOSS, 9), T("Perfect Form", NOVA, 8),
         T("Inner Peace", REGEN, 1), T("Shared Calm", PARTY, 1), T("Lull", WEAKEN, 5), T("Hush", STUN, 12),
         T("Clean End", LIFEKILL, 2), T("Balance", MIGHT, 12)},
        {{"Still Pebble", "Hold it, and the noise stops. Monsters of the Calm trial drop it. Used at the Fusion Machine."},
         {"Silent Pearl", "It grew for a thousand years. From a boss of the Calm trial. The higher levels of Calm will need it."}},
        {M("Trial Old Tortoise", 477, 1), M("Trial Spring Watcher", 398, 1), M("Cave Watcher", 491, 1), GOLEM("Silent Golem", 1)},
        {{56, 60, 72}, {150, 156, 168}, {232, 236, 240}}},
    [ELEMENT_BLOOD] = {"Blood", "Deep Wound", "bleeding",
        "Some blows open a Deep Wound: 80% of your normal damage, and a quarter of it comes back to you as health.",
        38, 80, 80, 0, -1, {{ELEMENTKIND_LEECH, 25}}, {"Wound", "Thirst", "Rage"},
        {T("Deep Cut", CHANCE, 2), T("Open Vein", DOT, 8), T("Red Edge", POWER, 12), T("Bad Wound", TIME, 2),
         T("Artery", CRIT, 15), T("Bloodbath", SPREAD, 1),
         T("Thirst", LEECH, 10), T("Fresh Kill", LIFEKILL, 1), T("Blood Scent", EXPOSE, 5), T("Red Mist", WEAKEN, 8),
         T("Feeding Frenzy", CHAIN, 20), T("Vampire", SURVIVE, 90),
         T("Hot Temper", RAGE, 6), T("Scar Tissue", GUARD, 3), T("Pain for Pain", THORNS, 15), T("Butcher", EXECUTE, 10),
         T("Savage", BOSS, 9), T("Berserker", MIGHT, 12)},
        {{"Clotted Crystal", "Blood that has become stone. Monsters of the Blood trial drop it. Used at the Fusion Machine."},
         {"Beating Heart", "It has not noticed yet. From a boss of the Blood trial. The higher levels of Blood will need it."}},
        {M("Trial Succubus", 503, 0), M("Trial Vampire Bat", 512, 0), M("Crimson Agouara", 544, 0), M("Blood Knight", 498, 1)},
        {{34, 10, 18}, {124, 44, 44}, {214, 128, 104}}},
    [ELEMENT_LIGHTNING] = {"Lightning", "Thunderbolt", "shocked",
        "Some blows call a Thunderbolt: 70% of your normal damage. It leaps on to 2 more enemies close by.",
        39, 80, 70, 0, -1, {{ELEMENTKIND_JUMP, 2}}, {"Bolt", "Current", "Tempest"},
        {T("Static", CHANCE, 2), T("High Voltage", POWER, 12), T("Overload", CRIT, 10), T("Paralysis", STUN, 15),
         T("Double Strike", TWICE, 15), T("Thunder God", NOVA, 10),
         T("Forked Bolt", JUMP, 1), T("Conductor", EXPOSE, 5), T("Live Wire", DOT, 7), T("Charged Air", TIME, 2),
         T("Arc", CHAIN, 20), T("Storm Grid", SPREAD, 1),
         T("Grounded", GUARD, 3), T("Static Field", THORNS, 15), T("Battery", MANA, 2), T("First Strike", OPENER, 10),
         T("Storm Front", SHIELD, 10), T("Eye of Thunder", MIGHT, 12)},
        {{"Bolt Splinter", "It was struck out of the sky. Monsters of the Lightning trial drop it. Used at the Fusion Machine."},
         {"Thunder Core", "It hums. From a boss of the Lightning trial. The higher levels of Lightning will need it."}},
        {M("Trial Storm Bat", 428, 1), M("Trial Spark Ghost", 463, 1), M("Storm Guardian", 536, 1), GOLEM("Thunder Golem", 1)},
        {{26, 30, 60}, {84, 96, 140}, {190, 206, 236}}},
    [ELEMENT_MOON] = {"Moonlight", "Moonbeam", "moonlit",
        "Some blows call a Moonbeam: 80% of your normal damage, and you do 10% more damage to that enemy for 4 seconds.",
        40, 100, 80, 0, -1, {{ELEMENTKIND_EXPOSE, 10}}, {"Crescent", "Eclipse", "Tide"},
        {T("Moonrise", CHANCE, 3), T("Silver Edge", POWER, 12), T("Crescent Cut", SPLASH, 15), T("Night Hunter", OPENER, 10),
         T("Silver Bullet", CRIT, 15), T("Full Moon", NOVA, 9),
         T("Pale Light", EXPOSE, 4), T("Eclipse", WEAKEN, 5), T("Long Shadow", TIME, 1), T("Moonstruck", STUN, 15),
         T("Waning", EXECUTE, 10), T("Blood Moon", MIGHT, 12),
         T("Low Tide", REGEN, 1), T("High Tide", MANA, 2), T("Night Veil", GUARD, 3), T("Moonwell", PARTY, 1),
         T("Silver Veil", SHIELD, 10), T("New Moon", SURVIVE, 90)},
        {{"Moon Sliver", "It is brighter on some nights. Monsters of the Moonlight trial drop it. Used at the Fusion Machine."},
         {"Moonstone", "It pulls at the sea. From a boss of the Moonlight trial. The higher levels of Moonlight will need it."}},
        {M("Trial Wolrang", 475, 1), M("Trial Night Wolf", 439, 1), M("Moonlit Werewolf", 476, 1), M("Lord of the Moon", 496, 1)},
        {{22, 28, 62}, {78, 96, 148}, {176, 196, 232}}},
    [ELEMENT_SOUL] = {"Souls", "Soul Rend", "haunted",
        "Some blows set off a Soul Rend: 100% of your normal damage, and it gives back 3% of your mana.",
        41, 60, 100, 0, -1, {{ELEMENTKIND_MANA, 3}}, {"Reaper", "Spirit", "Haunt"},
        {T("Soul Hunger", CHANCE, 2), T("Reaping", POWER, 12), T("Last Breath", EXECUTE, 6), T("Soul Echo", TWICE, 15),
         T("Gathering", CHAIN, 20), T("Grim Harvest", NOVA, 12),
         T("Soul Well", MANA, 1), T("Spirit Feast", MANAKILL, 2), T("Life Thread", LEECH, 6), T("Second Soul", LIFEKILL, 2),
         T("Spirit Guard", SHIELD, 10), T("Beyond the Grave", SURVIVE, 60),
         T("Haunting", DOT, 8), T("Fear of Death", WEAKEN, 5), T("Possession", EXPOSE, 5), T("Unfinished", TIME, 2),
         T("Old Grudge", THORNS, 20), T("Legion", SPREAD, 1)},
        {{"Soul Wisp", "It wants to go home. Monsters of the Souls trial drop it. Used at the Fusion Machine."},
         {"Soul Lantern", "Somebody is in there. From a boss of the Souls trial. The higher levels of Souls will need it."}},
        {M("Trial Drifting Ghost", 464, 1), M("Trial Bone Ghoul", 493, 0), M("Spirit of the Abyss", 552, 1), M("Chief of the Dead", 511, 1)},
        {{16, 36, 44}, {66, 110, 112}, {160, 208, 196}}},
    [ELEMENT_NATURE] = {"Nature", "Thornbloom", "entangled",
        "Some blows make a Thornbloom grow: 60% of your normal damage, and it heals the whole party by 2%.",
        42, 100, 60, 0, -1, {{ELEMENTKIND_PARTY, 2}}, {"Thorn", "Bloom", "Root"},
        {T("Sharp Leaves", CHANCE, 3), T("Green Wrath", POWER, 12), T("Bramble", THORNS, 15), T("Poison Ivy", DOT, 10),
         T("Falling Leaves", SPLASH, 20), T("Wild Growth", NOVA, 9),
         T("Full Bloom", PARTY, 1), T("Sap", REGEN, 1), T("Morning Dew", MANA, 2), T("Harvest Time", LIFEKILL, 2),
         T("Pollen", WEAKEN, 7), T("Tree of Life", SURVIVE, 60),
         T("Bark", GUARD, 3), T("Deep Roots", TIME, 1), T("Entangle", EXPOSE, 5), T("Snare", STUN, 15),
         T("Giant Oak", BOSS, 9), T("Overgrowth", SPREAD, 1)},
        {{"Evergreen Leaf", "Picked long ago and still fresh. Monsters of the Nature trial drop it. Used at the Fusion Machine."},
         {"World Seed", "A whole forest sleeps in it. From a boss of the Nature trial. The higher levels of Nature will need it."}},
        {M("Trial Ruffian Weed", 517, 0), M("Trial Rose of Death", 441, 0), M("Old Grizzly", 515, 0), GOLEM("Moss Golem", 1)},
        {{28, 46, 24}, {96, 134, 62}, {196, 214, 128}}},
    [ELEMENT_HELL] = {"Hellfire", "Hellfire", "doomed",
        "Some blows set off Hellfire. It hits enemies close to your target for 40%, and they burn for 10% each second.",
        43, 50, 40, 2, -1, {{ELEMENTKIND_DOT, 10}}, {"Inferno", "Torment", "Pact"},
        {T("Hellgate", CHANCE, 2), T("Brimstone", DOT, 5), T("Ash and Bone", CRIT, 10), T("Lake of Fire", REACH, 1),
         T("Eruption", CHAIN, 20), T("Apocalypse", NOVA, 12),
         T("Torment", EXPOSE, 5), T("Long Agony", TIME, 1), T("Despair", WEAKEN, 5), T("Executioner", EXECUTE, 10),
         T("Terror", STUN, 15), T("Hell on Earth", SPREAD, 1),
         T("Blood Price", RAGE, 6), T("Devil's Skin", GUARD, 3), T("Soul Trade", LEECH, 8), T("Fallen Kings", BOSS, 9),
         T("Fresh Souls", LIFEKILL, 2), T("Deal with Death", SURVIVE, 90)},
        {{"Brimstone", "It smells of a place that you do not want to see. Monsters of the Hellfire trial drop it. Used at the Fusion Machine."},
         {"Demon Skull", "The eyes still follow you. From a boss of the Hellfire trial. The higher levels of Hellfire will need it."}},
        {M("Trial Hell Offering", 448, 1), M("Trial Hell Ghost", 504, 1), M("Hell Minotaur", 521, 1), M("Dragon of Hell", 523, 0)},
        {{22, 8, 18}, {96, 30, 40}, {236, 112, 70}}},
};

const ELEMENTINFO *ELEMENT_GetInfo(int nElement)
{
    return &s_aInfo[nElement];
}

const char *ELEMENT_GetText(int nText)
{
    static char s_aszRecipe[ELEMENT_COUNT][16];
    const int nElement = nText / ELEMENTTEXT_COUNT, nWhich = nText % ELEMENTTEXT_COUNT;
    const ELEMENTINFO *pInfo;

    if (nText < 0 || nElement >= ELEMENT_COUNT) {
        return NULL;
    }
    pInfo = &s_aInfo[nElement];
    if (nWhich >= ELEMENTTEXT_MONSTER) {
        return pInfo->aMonster[nWhich - ELEMENTTEXT_MONSTER].szName;
    }
    if (nWhich >= ELEMENTTEXT_MATERIAL_DESC) {
        return pInfo->aszMaterial[nWhich - ELEMENTTEXT_MATERIAL_DESC][1];
    }
    if (nWhich >= ELEMENTTEXT_MATERIAL) {
        return pInfo->aszMaterial[nWhich - ELEMENTTEXT_MATERIAL][0];
    }
    if (nWhich == ELEMENTTEXT_RECIPE) {
        snprintf(s_aszRecipe[nElement], sizeof s_aszRecipe[0], "%s I", pInfo->szName);
        return s_aszRecipe[nElement];
    }
    return pInfo->szName;
}
