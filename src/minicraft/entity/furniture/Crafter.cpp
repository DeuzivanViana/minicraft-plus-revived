#include "minicraft/entity/furniture/Crafter.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/Display.h"

namespace minicraft {

ArrayList<String>* Crafter::names = nullptr;

void Crafter::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	names = new ArrayList<String>();
}

Crafter::Crafter(Crafter::Type* type)
	: Furniture(
		  type->name().equalsIgnoreCase(u"DyeVat"_s) ? u"Dye Vat"_s : type->name(), type->sprite, type->itemSprite, type->xr, type->yr) {
	this->type = type;
}

bool Crafter::use(Player* player) {
	Game::setDisplay(new CraftingDisplay(type->recipes, type->name().equalsIgnoreCase(u"DyeVat"_s) ? u"Dye Vat"_s : type->name(), player));
	return true;
}

Furniture* Crafter::copy() {
	return new Crafter(type);
}

String Crafter::toString() {
	return (type->name().equalsIgnoreCase(u"DyeVat"_s) ? u"Dye Vat"_s : type->name()) + getDataPrints();
}

Crafter::Type* Crafter::Type::Workbench = nullptr;
Crafter::Type* Crafter::Type::Oven = nullptr;
Crafter::Type* Crafter::Type::Furnace = nullptr;
Crafter::Type* Crafter::Type::Anvil = nullptr;
Crafter::Type* Crafter::Type::Enchanter = nullptr;
Crafter::Type* Crafter::Type::Loom = nullptr;
Crafter::Type* Crafter::Type::DyeVat = nullptr;

Array<Crafter::Type*> Crafter::Type::values() {
	return {Workbench, Oven, Furnace, Anvil, Enchanter, Loom, DyeVat};
}

Crafter::Type* Crafter::Type::valueOf(String name) {
	return enumValueOf(values(), name);
}

void Crafter::Type::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Crafter::initClass();
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();
	Recipes::initClass();

	Workbench = new Crafter::Type(u"Workbench"_s, 0, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"workbench"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"workbench"_s), 3, 2, Recipes::workbenchRecipes);
	Oven = new Crafter::Type(u"Oven"_s, 1, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"oven"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"oven"_s), 3, 2, Recipes::ovenRecipes);
	Furnace = new Crafter::Type(u"Furnace"_s, 2, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"furnace"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"furnace"_s), 3, 2, Recipes::furnaceRecipes);
	Anvil = new Crafter::Type(u"Anvil"_s, 3, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"anvil"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"anvil"_s), 3, 2, Recipes::anvilRecipes);
	Enchanter = new Crafter::Type(u"Enchanter"_s, 4, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"enchanter"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"enchanter"_s), 7, 2, Recipes::enchantRecipes);
	Loom = new Crafter::Type(u"Loom"_s, 5, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"loom"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"loom"_s), 7, 2, Recipes::loomRecipes);
	DyeVat = new Crafter::Type(u"DyeVat"_s, 6, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"dyevat"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"dyevat"_s), 0, 0, Recipes::dyeVatRecipes);
}

Crafter::Type::Type(String enumName, int enumOrdinal, SpriteLinker::LinkedSprite* sprite, SpriteLinker::LinkedSprite* itemSprite, int xr,
	int yr, ArrayList<Recipe*>* list)
	: Enum(enumName, enumOrdinal) {
	this->sprite = sprite;
	this->itemSprite = itemSprite;
	this->xr = xr;
	this->yr = yr;
	recipes = list;
	names->add(this->name());
}

} // namespace minicraft
