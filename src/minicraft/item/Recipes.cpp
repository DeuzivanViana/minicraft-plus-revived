#include "minicraft/item/Recipes.h"

#include "minicraft/item/Recipe.h"

namespace minicraft {

ArrayList<Recipe*>* Recipes::anvilRecipes = nullptr;
ArrayList<Recipe*>* Recipes::ovenRecipes = nullptr;
ArrayList<Recipe*>* Recipes::furnaceRecipes = nullptr;
ArrayList<Recipe*>* Recipes::workbenchRecipes = nullptr;
ArrayList<Recipe*>* Recipes::enchantRecipes = nullptr;
ArrayList<Recipe*>* Recipes::craftRecipes = nullptr;
ArrayList<Recipe*>* Recipes::loomRecipes = nullptr;
ArrayList<Recipe*>* Recipes::dyeVatRecipes = nullptr;

void Recipes::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	anvilRecipes = new ArrayList<Recipe*>();
	ovenRecipes = new ArrayList<Recipe*>();
	furnaceRecipes = new ArrayList<Recipe*>();
	workbenchRecipes = new ArrayList<Recipe*>();
	enchantRecipes = new ArrayList<Recipe*>();
	craftRecipes = new ArrayList<Recipe*>();
	loomRecipes = new ArrayList<Recipe*>();
	dyeVatRecipes = new ArrayList<Recipe*>();

	craftRecipes->add(new Recipe(u"Workbench_1"_s, Array<String> {u"Wood_10"_s}));
	craftRecipes->add(new Recipe(u"Torch_2"_s, Array<String> {u"Wood_1"_s, u"coal_1"_s}));
	craftRecipes->add(new Recipe(u"plank_2"_s, Array<String> {u"Wood_1"_s}));
	craftRecipes->add(new Recipe(u"Plank Wall_1"_s, Array<String> {u"plank_3"_s}));
	craftRecipes->add(new Recipe(u"Wood Door_1"_s, Array<String> {u"plank_5"_s}));
	craftRecipes->add(new Recipe(u"Wood Fence_1"_s, Array<String> {u"plank_3"_s}));

	workbenchRecipes->add(new Recipe(u"Workbench_1"_s, Array<String> {u"Wood_10"_s}));
	workbenchRecipes->add(new Recipe(u"Torch_2"_s, Array<String> {u"Wood_1"_s, u"coal_1"_s}));
	workbenchRecipes->add(new Recipe(u"plank_2"_s, Array<String> {u"Wood_1"_s}));
	workbenchRecipes->add(new Recipe(u"Ornate Wood_1"_s, Array<String> {u"Wood_1"_s}));
	workbenchRecipes->add(new Recipe(u"Plank Wall_1"_s, Array<String> {u"plank_3"_s}));
	workbenchRecipes->add(new Recipe(u"Wood Door_1"_s, Array<String> {u"plank_5"_s}));
	workbenchRecipes->add(new Recipe(u"Wood Fence_1"_s, Array<String> {u"plank_3"_s}));
	workbenchRecipes->add(new Recipe(u"Lantern_1"_s, Array<String> {u"Wood_8"_s, u"slime_4"_s, u"glass_3"_s}));
	workbenchRecipes->add(new Recipe(u"Stone Brick_1"_s, Array<String> {u"Stone_2"_s}));
	workbenchRecipes->add(new Recipe(u"Ornate Stone_1"_s, Array<String> {u"Stone_2"_s}));
	workbenchRecipes->add(new Recipe(u"Stone Wall_1"_s, Array<String> {u"Stone Brick_3"_s}));
	workbenchRecipes->add(new Recipe(u"Stone Door_1"_s, Array<String> {u"Stone Brick_5"_s}));
	workbenchRecipes->add(new Recipe(u"Stone Fence_1"_s, Array<String> {u"Stone Brick_3"_s}));
	workbenchRecipes->add(new Recipe(u"Obsidian Brick_1"_s, Array<String> {u"Raw Obsidian_2"_s}));
	workbenchRecipes->add(new Recipe(u"Ornate Obsidian_1"_s, Array<String> {u"Raw Obsidian_2"_s}));
	workbenchRecipes->add(new Recipe(u"Obsidian Wall_1"_s, Array<String> {u"Obsidian Brick_3"_s}));
	workbenchRecipes->add(new Recipe(u"Obsidian Door_1"_s, Array<String> {u"Obsidian Brick_5"_s}));
	workbenchRecipes->add(new Recipe(u"Obsidian Fence_1"_s, Array<String> {u"Obsidian Brick_3"_s}));
	workbenchRecipes->add(new Recipe(u"Oven_1"_s, Array<String> {u"Stone_15"_s}));
	workbenchRecipes->add(new Recipe(u"Furnace_1"_s, Array<String> {u"Stone_20"_s}));
	workbenchRecipes->add(new Recipe(u"Enchanter_1"_s, Array<String> {u"Wood_5"_s, u"String_2"_s, u"Lapis_10"_s}));
	workbenchRecipes->add(new Recipe(u"Chest_1"_s, Array<String> {u"Wood_20"_s}));
	workbenchRecipes->add(new Recipe(u"Anvil_1"_s, Array<String> {u"iron_5"_s}));
	workbenchRecipes->add(new Recipe(u"Tnt_1"_s, Array<String> {u"Gunpowder_10"_s, u"Sand_8"_s}));
	workbenchRecipes->add(new Recipe(u"Loom_1"_s, Array<String> {u"Wood_10"_s, u"White Wool_5"_s}));
	workbenchRecipes->add(new Recipe(u"Dye Vat_1"_s, Array<String> {u"Stone_10"_s, u"iron_5"_s}));
	workbenchRecipes->add(new Recipe(u"Boat_1"_s, Array<String> {u"Wood_10"_s, u"Wood Shovel_1"_s}));
	workbenchRecipes->add(new Recipe(u"Wood Fishing Rod_1"_s, Array<String> {u"Wood_10"_s, u"String_3"_s}));
	workbenchRecipes->add(new Recipe(u"Iron Fishing Rod_1"_s, Array<String> {u"Iron_10"_s, u"String_3"_s}));
	workbenchRecipes->add(new Recipe(u"Gold Fishing Rod_1"_s, Array<String> {u"Gold_10"_s, u"String_3"_s}));
	workbenchRecipes->add(new Recipe(u"Gem Fishing Rod_1"_s, Array<String> {u"Gem_10"_s, u"String_3"_s}));

	workbenchRecipes->add(new Recipe(u"Wood Sword_1"_s, Array<String> {u"Wood_5"_s}));
	workbenchRecipes->add(new Recipe(u"Wood Axe_1"_s, Array<String> {u"Wood_5"_s}));
	workbenchRecipes->add(new Recipe(u"Wood Hoe_1"_s, Array<String> {u"Wood_5"_s}));
	workbenchRecipes->add(new Recipe(u"Wood Pickaxe_1"_s, Array<String> {u"Wood_5"_s}));
	workbenchRecipes->add(new Recipe(u"Wood Shovel_1"_s, Array<String> {u"Wood_5"_s}));
	workbenchRecipes->add(new Recipe(u"Wood Bow_1"_s, Array<String> {u"Wood_5"_s, u"string_2"_s}));
	workbenchRecipes->add(new Recipe(u"Rock Sword_1"_s, Array<String> {u"Wood_5"_s, u"Stone_5"_s}));
	workbenchRecipes->add(new Recipe(u"Rock Axe_1"_s, Array<String> {u"Wood_5"_s, u"Stone_5"_s}));
	workbenchRecipes->add(new Recipe(u"Rock Hoe_1"_s, Array<String> {u"Wood_5"_s, u"Stone_5"_s}));
	workbenchRecipes->add(new Recipe(u"Rock Pickaxe_1"_s, Array<String> {u"Wood_5"_s, u"Stone_5"_s}));
	workbenchRecipes->add(new Recipe(u"Rock Shovel_1"_s, Array<String> {u"Wood_5"_s, u"Stone_5"_s}));
	workbenchRecipes->add(new Recipe(u"Rock Bow_1"_s, Array<String> {u"Wood_5"_s, u"Stone_5"_s, u"string_2"_s}));

	workbenchRecipes->add(new Recipe(u"arrow_3"_s, Array<String> {u"Wood_2"_s, u"Stone_2"_s}));
	workbenchRecipes->add(new Recipe(u"Leather Armor_1"_s, Array<String> {u"leather_10"_s}));
	workbenchRecipes->add(new Recipe(u"Snake Armor_1"_s, Array<String> {u"scale_15"_s}));

	dyeVatRecipes->add(new Recipe(u"white dye_1"_s, Array<String> {u"White Lily_1"_s}));
	dyeVatRecipes->add(new Recipe(u"light gray dye_1"_s, Array<String> {u"Oxeye Daisy_1"_s}));
	dyeVatRecipes->add(new Recipe(u"light gray dye_1"_s, Array<String> {u"Hydrangea_1"_s}));
	dyeVatRecipes->add(new Recipe(u"light gray dye_1"_s, Array<String> {u"White Tulip_1"_s}));
	dyeVatRecipes->add(new Recipe(u"blue dye_1"_s, Array<String> {u"Lapis_1"_s}));
	dyeVatRecipes->add(new Recipe(u"blue dye_1"_s, Array<String> {u"Cornflower_1"_s}));
	dyeVatRecipes->add(new Recipe(u"blue dye_1"_s, Array<String> {u"Iris_1"_s}));
	dyeVatRecipes->add(new Recipe(u"green dye_1"_s, Array<String> {u"Cactus_1"_s}));
	dyeVatRecipes->add(new Recipe(u"yellow dye_1"_s, Array<String> {u"Sunflower_1"_s}));
	dyeVatRecipes->add(new Recipe(u"yellow dye_1"_s, Array<String> {u"Dandelion_1"_s}));
	dyeVatRecipes->add(new Recipe(u"light blue dye_1"_s, Array<String> {u"Blue Orchid_1"_s}));
	dyeVatRecipes->add(new Recipe(u"light blue dye_1"_s, Array<String> {u"Periwinkle_1"_s}));
	dyeVatRecipes->add(new Recipe(u"black dye_1"_s, Array<String> {u"Coal_1"_s}));
	dyeVatRecipes->add(new Recipe(u"red dye_1"_s, Array<String> {u"Rose_1"_s}));
	dyeVatRecipes->add(new Recipe(u"red dye_1"_s, Array<String> {u"Red Tulip_1"_s}));
	dyeVatRecipes->add(new Recipe(u"red dye_1"_s, Array<String> {u"Poppy_1"_s}));
	dyeVatRecipes->add(new Recipe(u"magenta dye_1"_s, Array<String> {u"Allium_1"_s}));
	dyeVatRecipes->add(new Recipe(u"orange dye_1"_s, Array<String> {u"Orange Tulip_1"_s}));
	dyeVatRecipes->add(new Recipe(u"pink dye_1"_s, Array<String> {u"Pink Tulip_1"_s}));
	dyeVatRecipes->add(new Recipe(u"pink dye_1"_s, Array<String> {u"Peony_1"_s}));
	dyeVatRecipes->add(new Recipe(u"pink dye_1"_s, Array<String> {u"Pink Lily_1"_s}));
	dyeVatRecipes->add(new Recipe(u"purple dye_1"_s, Array<String> {u"Violet_1"_s}));
	dyeVatRecipes->add(new Recipe(u"orange dye_2"_s, Array<String> {u"red dye_1"_s, u"yellow dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"purple dye_2"_s, Array<String> {u"blue dye_1"_s, u"red dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"cyan dye_2"_s, Array<String> {u"blue dye_1"_s, u"green dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"brown dye_2"_s, Array<String> {u"green dye_1"_s, u"red dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"pink dye_2"_s, Array<String> {u"white dye_1"_s, u"red dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"light blue dye_2"_s, Array<String> {u"white dye_1"_s, u"blue dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"lime dye_2"_s, Array<String> {u"white dye_1"_s, u"green dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"gray dye_2"_s, Array<String> {u"white dye_1"_s, u"black dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"light gray dye_2"_s, Array<String> {u"white dye_1"_s, u"gray dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"light gray dye_3"_s, Array<String> {u"white dye_2"_s, u"black dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"magenta dye_2"_s, Array<String> {u"purple dye_1"_s, u"pink dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"magenta dye_4"_s, Array<String> {u"red dye_2"_s, u"white dye_1"_s, u"blue dye_1"_s}));
	dyeVatRecipes->add(new Recipe(u"magenta dye_4"_s, Array<String> {u"pink dye_1"_s, u"red dye_1"_s, u"blue dye_1"_s}));

	loomRecipes->add(new Recipe(u"String_2"_s, Array<String> {u"white wool_1"_s}));
	loomRecipes->add(new Recipe(u"white wool_1"_s, Array<String> {u"String_3"_s}));
	loomRecipes->add(new Recipe(u"black wool_1"_s, Array<String> {u"white wool_1"_s, u"black dye_1"_s}));
	loomRecipes->add(new Recipe(u"red wool_1"_s, Array<String> {u"white wool_1"_s, u"red dye_1"_s}));
	loomRecipes->add(new Recipe(u"green wool_1"_s, Array<String> {u"white wool_1"_s, u"green dye_1"_s}));
	loomRecipes->add(new Recipe(u"brown wool_1"_s, Array<String> {u"white wool_1"_s, u"brown dye_1"_s}));
	loomRecipes->add(new Recipe(u"blue wool_1"_s, Array<String> {u"white wool_1"_s, u"blue dye_1"_s}));
	loomRecipes->add(new Recipe(u"purple wool_1"_s, Array<String> {u"white wool_1"_s, u"purple dye_1"_s}));
	loomRecipes->add(new Recipe(u"cyan wool_1"_s, Array<String> {u"white wool_1"_s, u"cyan dye_1"_s}));
	loomRecipes->add(new Recipe(u"light gray wool_1"_s, Array<String> {u"white wool_1"_s, u"light gray dye_1"_s}));
	loomRecipes->add(new Recipe(u"gray wool_1"_s, Array<String> {u"white wool_1"_s, u"gray dye_1"_s}));
	loomRecipes->add(new Recipe(u"pink wool_1"_s, Array<String> {u"white wool_1"_s, u"pink dye_1"_s}));
	loomRecipes->add(new Recipe(u"lime wool_1"_s, Array<String> {u"white wool_1"_s, u"lime dye_1"_s}));
	loomRecipes->add(new Recipe(u"yellow wool_1"_s, Array<String> {u"white wool_1"_s, u"yellow dye_1"_s}));
	loomRecipes->add(new Recipe(u"light blue wool_1"_s, Array<String> {u"white wool_1"_s, u"light blue dye_1"_s}));
	loomRecipes->add(new Recipe(u"magenta wool_1"_s, Array<String> {u"white wool_1"_s, u"magenta dye_1"_s}));
	loomRecipes->add(new Recipe(u"orange wool_1"_s, Array<String> {u"white wool_1"_s, u"orange dye_1"_s}));

	loomRecipes->add(new Recipe(u"white Bed_1"_s, Array<String> {u"Wood_5"_s, u"white wool_3"_s}));
	loomRecipes->add(new Recipe(u"black Bed_1"_s, Array<String> {u"Wood_5"_s, u"black wool_3"_s}));
	loomRecipes->add(new Recipe(u"red Bed_1"_s, Array<String> {u"Wood_5"_s, u"red wool_3"_s}));
	loomRecipes->add(new Recipe(u"green Bed_1"_s, Array<String> {u"Wood_5"_s, u"green wool_3"_s}));
	loomRecipes->add(new Recipe(u"brown Bed_1"_s, Array<String> {u"Wood_5"_s, u"brown wool_3"_s}));
	loomRecipes->add(new Recipe(u"blue Bed_1"_s, Array<String> {u"Wood_5"_s, u"blue wool_3"_s}));
	loomRecipes->add(new Recipe(u"purple Bed_1"_s, Array<String> {u"Wood_5"_s, u"purple wool_3"_s}));
	loomRecipes->add(new Recipe(u"cyan Bed_1"_s, Array<String> {u"Wood_5"_s, u"cyan wool_3"_s}));
	loomRecipes->add(new Recipe(u"light gray Bed_1"_s, Array<String> {u"Wood_5"_s, u"light gray wool_3"_s}));
	loomRecipes->add(new Recipe(u"gray Bed_1"_s, Array<String> {u"Wood_5"_s, u"gray wool_3"_s}));
	loomRecipes->add(new Recipe(u"pink Bed_1"_s, Array<String> {u"Wood_5"_s, u"pink wool_3"_s}));
	loomRecipes->add(new Recipe(u"lime Bed_1"_s, Array<String> {u"Wood_5"_s, u"lime wool_3"_s}));
	loomRecipes->add(new Recipe(u"yellow Bed_1"_s, Array<String> {u"Wood_5"_s, u"yellow wool_3"_s}));
	loomRecipes->add(new Recipe(u"light blue Bed_1"_s, Array<String> {u"Wood_5"_s, u"light blue wool_3"_s}));
	loomRecipes->add(new Recipe(u"magenta Bed_1"_s, Array<String> {u"Wood_5"_s, u"magenta wool_3"_s}));
	loomRecipes->add(new Recipe(u"orange Bed_1"_s, Array<String> {u"Wood_5"_s, u"orange wool_3"_s}));

	loomRecipes->add(new Recipe(u"black Bed_1"_s, Array<String> {u"White Bed_1"_s, u"black dye_1"_s}));
	loomRecipes->add(new Recipe(u"red Bed_1"_s, Array<String> {u"White Bed_1"_s, u"red dye_1"_s}));
	loomRecipes->add(new Recipe(u"green Bed_1"_s, Array<String> {u"White Bed_1"_s, u"green dye_1"_s}));
	loomRecipes->add(new Recipe(u"brown Bed_1"_s, Array<String> {u"White Bed_1"_s, u"brown dye_1"_s}));
	loomRecipes->add(new Recipe(u"blue Bed_1"_s, Array<String> {u"White Bed_1"_s, u"blue dye_1"_s}));
	loomRecipes->add(new Recipe(u"purple Bed_1"_s, Array<String> {u"White Bed_1"_s, u"purple dye_1"_s}));
	loomRecipes->add(new Recipe(u"cyan Bed_1"_s, Array<String> {u"White Bed_1"_s, u"cyan dye_1"_s}));
	loomRecipes->add(new Recipe(u"light gray Bed_1"_s, Array<String> {u"White Bed_1"_s, u"light gray dye_1"_s}));
	loomRecipes->add(new Recipe(u"gray Bed_1"_s, Array<String> {u"White Bed_1"_s, u"gray dye_1"_s}));
	loomRecipes->add(new Recipe(u"pink Bed_1"_s, Array<String> {u"White Bed_1"_s, u"pink dye_1"_s}));
	loomRecipes->add(new Recipe(u"lime Bed_1"_s, Array<String> {u"White Bed_1"_s, u"lime dye_1"_s}));
	loomRecipes->add(new Recipe(u"yellow Bed_1"_s, Array<String> {u"White Bed_1"_s, u"yellow dye_1"_s}));
	loomRecipes->add(new Recipe(u"light blue Bed_1"_s, Array<String> {u"White Bed_1"_s, u"light blue dye_1"_s}));
	loomRecipes->add(new Recipe(u"magenta Bed_1"_s, Array<String> {u"White Bed_1"_s, u"magenta dye_1"_s}));
	loomRecipes->add(new Recipe(u"orange Bed_1"_s, Array<String> {u"White Bed_1"_s, u"orange dye_1"_s}));

	loomRecipes->add(new Recipe(u"blue clothes_1"_s, Array<String> {u"cloth_5"_s, u"blue dye_1"_s}));
	loomRecipes->add(new Recipe(u"green clothes_1"_s, Array<String> {u"cloth_5"_s, u"green dye_1"_s}));
	loomRecipes->add(new Recipe(u"yellow clothes_1"_s, Array<String> {u"cloth_5"_s, u"yellow dye_1"_s}));
	loomRecipes->add(new Recipe(u"black clothes_1"_s, Array<String> {u"cloth_5"_s, u"black dye_1"_s}));
	loomRecipes->add(new Recipe(u"orange clothes_1"_s, Array<String> {u"cloth_5"_s, u"orange dye_1"_s}));
	loomRecipes->add(new Recipe(u"purple clothes_1"_s, Array<String> {u"cloth_5"_s, u"purple dye_1"_s}));
	loomRecipes->add(new Recipe(u"cyan clothes_1"_s, Array<String> {u"cloth_5"_s, u"cyan dye_1"_s}));
	loomRecipes->add(new Recipe(u"reg clothes_1"_s, Array<String> {u"cloth_5"_s}));

	loomRecipes->add(new Recipe(u"Leather Armor_1"_s, Array<String> {u"leather_10"_s}));

	anvilRecipes->add(new Recipe(u"Iron Armor_1"_s, Array<String> {u"iron_10"_s}));
	anvilRecipes->add(new Recipe(u"Gold Armor_1"_s, Array<String> {u"gold_10"_s}));
	anvilRecipes->add(new Recipe(u"Gem Armor_1"_s, Array<String> {u"gem_65"_s}));
	anvilRecipes->add(new Recipe(u"Empty Bucket_1"_s, Array<String> {u"iron_5"_s}));
	anvilRecipes->add(new Recipe(u"Iron Lantern_1"_s, Array<String> {u"iron_8"_s, u"slime_5"_s, u"glass_4"_s}));
	anvilRecipes->add(new Recipe(u"Gold Lantern_1"_s, Array<String> {u"gold_10"_s, u"slime_5"_s, u"glass_4"_s}));
	anvilRecipes->add(new Recipe(u"Iron Sword_1"_s, Array<String> {u"Wood_5"_s, u"iron_5"_s}));
	anvilRecipes->add(new Recipe(u"Iron Claymore_1"_s, Array<String> {u"Iron Sword_1"_s, u"shard_15"_s}));
	anvilRecipes->add(new Recipe(u"Iron Axe_1"_s, Array<String> {u"Wood_5"_s, u"iron_5"_s}));
	anvilRecipes->add(new Recipe(u"Iron Hoe_1"_s, Array<String> {u"Wood_5"_s, u"iron_5"_s}));
	anvilRecipes->add(new Recipe(u"Iron Pickaxe_1"_s, Array<String> {u"Wood_5"_s, u"iron_5"_s}));
	anvilRecipes->add(new Recipe(u"Iron Shovel_1"_s, Array<String> {u"Wood_5"_s, u"iron_5"_s}));
	anvilRecipes->add(new Recipe(u"Iron Bow_1"_s, Array<String> {u"Wood_5"_s, u"iron_5"_s, u"string_2"_s}));
	anvilRecipes->add(new Recipe(u"Gold Sword_1"_s, Array<String> {u"Wood_5"_s, u"gold_5"_s}));
	anvilRecipes->add(new Recipe(u"Gold Claymore_1"_s, Array<String> {u"Gold Sword_1"_s, u"shard_15"_s}));
	anvilRecipes->add(new Recipe(u"Gold Axe_1"_s, Array<String> {u"Wood_5"_s, u"gold_5"_s}));
	anvilRecipes->add(new Recipe(u"Gold Hoe_1"_s, Array<String> {u"Wood_5"_s, u"gold_5"_s}));
	anvilRecipes->add(new Recipe(u"Gold Pickaxe_1"_s, Array<String> {u"Wood_5"_s, u"gold_5"_s}));
	anvilRecipes->add(new Recipe(u"Gold Shovel_1"_s, Array<String> {u"Wood_5"_s, u"gold_5"_s}));
	anvilRecipes->add(new Recipe(u"Gold Bow_1"_s, Array<String> {u"Wood_5"_s, u"gold_5"_s, u"string_2"_s}));
	anvilRecipes->add(new Recipe(u"Gem Sword_1"_s, Array<String> {u"Wood_5"_s, u"gem_50"_s}));
	anvilRecipes->add(new Recipe(u"Gem Claymore_1"_s, Array<String> {u"Gem Sword_1"_s, u"shard_15"_s}));
	anvilRecipes->add(new Recipe(u"Gem Axe_1"_s, Array<String> {u"Wood_5"_s, u"gem_50"_s}));
	anvilRecipes->add(new Recipe(u"Gem Hoe_1"_s, Array<String> {u"Wood_5"_s, u"gem_50"_s}));
	anvilRecipes->add(new Recipe(u"Gem Pickaxe_1"_s, Array<String> {u"Wood_5"_s, u"gem_50"_s}));
	anvilRecipes->add(new Recipe(u"Gem Shovel_1"_s, Array<String> {u"Wood_5"_s, u"gem_50"_s}));
	anvilRecipes->add(new Recipe(u"Gem Bow_1"_s, Array<String> {u"Wood_5"_s, u"gem_50"_s, u"string_2"_s}));
	anvilRecipes->add(new Recipe(u"Shears_1"_s, Array<String> {u"Iron_4"_s}));
	anvilRecipes->add(new Recipe(u"Watering Can_1"_s, Array<String> {u"Iron_3"_s}));

	furnaceRecipes->add(new Recipe(u"iron_1"_s, Array<String> {u"iron Ore_3"_s, u"coal_1"_s}));
	furnaceRecipes->add(new Recipe(u"gold_1"_s, Array<String> {u"gold Ore_3"_s, u"coal_1"_s}));
	furnaceRecipes->add(new Recipe(u"glass_1"_s, Array<String> {u"sand_4"_s, u"coal_1"_s}));
	furnaceRecipes->add(new Recipe(u"glass bottle_1"_s, Array<String> {u"glass_3"_s}));

	ovenRecipes->add(new Recipe(u"cooked pork_1"_s, Array<String> {u"raw pork_1"_s, u"coal_1"_s}));
	ovenRecipes->add(new Recipe(u"steak_1"_s, Array<String> {u"raw beef_1"_s, u"coal_1"_s}));
	ovenRecipes->add(new Recipe(u"cooked fish_1"_s, Array<String> {u"raw fish_1"_s, u"coal_1"_s}));
	ovenRecipes->add(new Recipe(u"bread_1"_s, Array<String> {u"wheat_4"_s}));
	ovenRecipes->add(new Recipe(u"Baked Potato_1"_s, Array<String> {u"Potato_1"_s}));

	enchantRecipes->add(new Recipe(u"Gold Apple_1"_s, Array<String> {u"apple_1"_s, u"gold_8"_s}));
	enchantRecipes->add(new Recipe(u"awkward potion_1"_s, Array<String> {u"glass bottle_1"_s, u"Lapis_3"_s}));
	enchantRecipes->add(new Recipe(u"speed potion_1"_s, Array<String> {u"awkward potion_1"_s, u"Cactus_5"_s}));
	enchantRecipes->add(new Recipe(u"light potion_1"_s, Array<String> {u"awkward potion_1"_s, u"slime_5"_s}));
	enchantRecipes->add(new Recipe(u"swim potion_1"_s, Array<String> {u"awkward potion_1"_s, u"raw fish_5"_s}));
	enchantRecipes->add(new Recipe(u"haste potion_1"_s, Array<String> {u"awkward potion_1"_s, u"Wood_5"_s, u"Stone_5"_s}));
	enchantRecipes->add(new Recipe(u"lava potion_1"_s, Array<String> {u"awkward potion_1"_s, u"Lava Bucket_1"_s}));
	enchantRecipes->add(new Recipe(u"energy potion_1"_s, Array<String> {u"awkward potion_1"_s, u"gem_25"_s}));
	enchantRecipes->add(new Recipe(u"regen potion_1"_s, Array<String> {u"awkward potion_1"_s, u"Gold Apple_1"_s}));
	enchantRecipes->add(new Recipe(u"Health Potion_1"_s, Array<String> {u"awkward potion_1"_s, u"Gunpowder_2"_s, u"Leather Armor_1"_s}));
	enchantRecipes->add(new Recipe(u"Escape Potion_1"_s, Array<String> {u"awkward potion_1"_s, u"Gunpowder_3"_s, u"Lapis_7"_s}));
	enchantRecipes->add(new Recipe(u"Totem of Air_1"_s, Array<String> {u"gold_10"_s, u"gem_10"_s, u"Lapis_5"_s, u"Cloud Ore_5"_s}));
	enchantRecipes->add(new Recipe(u"Obsidian Poppet_1"_s, Array<String> {u"gold_10"_s, u"gem_10"_s, u"Lapis_5"_s, u"Shard_15"_s}));
}

ArrayList<Recipe*>* Recipes::getStation(String name) {
	switch (indexOfString(name, {u"hands"_s, u"workbench"_s, u"oven"_s, u"furnace"_s, u"anvil"_s, u"enchanter"_s, u"loom"_s, u"dye vat"_s})) {
		case 0:
			return craftRecipes;
		case 1:
			return workbenchRecipes;
		case 2:
			return ovenRecipes;
		case 3:
			return furnaceRecipes;
		case 4:
			return anvilRecipes;
		case 5:
			return enchantRecipes;
		case 6:
			return loomRecipes;
		case 7:
			return dyeVatRecipes;
		default:
			return nullptr;
	}
}

} // namespace minicraft
