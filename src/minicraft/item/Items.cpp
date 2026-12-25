#include "minicraft/item/Items.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Composter.h"
#include "minicraft/entity/furniture/Crafter.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/BookItem.h"
#include "minicraft/item/BucketItem.h"
#include "minicraft/item/ClothingItem.h"
#include "minicraft/item/DevItem.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/EntitySummonItem.h"
#include "minicraft/item/FishingRodItem.h"
#include "minicraft/item/FoodItem.h"
#include "minicraft/item/FurnitureItem.h"
#include "minicraft/item/HeartItem.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/MissingItem.h"
#include "minicraft/item/PotionItem.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/item/PowerGloveItem.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/item/SummonItem.h"
#include "minicraft/item/TileItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/item/UnknownItem.h"
#include "minicraft/item/WateringCanItem.h"
#include "minicraft/item/WoolItem.h"
#include "minicraft/level/tile/FlowerTile.h"
#include "minicraft/mod/ContentName.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

ArrayList<Item*>* Items::items = nullptr;
HashMap<String, Item*>* Items::itemsByName = nullptr;
Item* Items::arrowItem = nullptr;

void Items::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteLinker::SpriteType::initClass();
	Renderer::initClass();
	Direction::initClass();
	Settings::initClass();
	Cow::initClass();
	Pig::initClass();
	DyeItem::DyeColor::initClass();
	Slime::initClass();
	Zombie::initClass();
	Creeper::initClass();
	Skeleton::initClass();
	Snake::initClass();
	Knight::initClass();
	Crafter::Type::initClass();
	Lantern::Type::initClass();
	Bed::initClass();
	Composter::initClass();
	BucketItem::Fill::initClass();
	TileItem::TileModel::initClass();
	FlowerTile::FlowerVariant::initClass();
	ToolItem::initClass();
	ToolType::initClass();
	Color::initClass();
	PotionType::initClass();
	FishingRodItem::initClass();
	WateringCanItem::initClass();
	Logging::initClass();

	items = new ArrayList<Item*>();
	itemsByName = new HashMap<String, Item*>();

	addVanilla(new PowerGloveItem());
	addAll(FurnitureItem::getAllInstances());
	addAll(BucketItem::getAllInstances());
	addAll(BookItem::getAllInstances());
	addAll(TileItem::getAllInstances());
	addAll(ToolItem::getAllInstances());
	addAll(FoodItem::getAllInstances());
	addAll(StackableItem::getAllInstances());
	addAll(ClothingItem::getAllInstances());
	addAll(ArmorItem::getAllInstances());
	addAll(PotionItem::getAllInstances());
	addAll(FishingRodItem::getAllInstances());
	addAll(SummonItem::getAllInstances());
	addAll(HeartItem::getAllInstances());
	addAll(WateringCanItem::getAllInstances());
	addAll(DyeItem::getAllInstances());
	addAll(WoolItem::getAllInstances());
	addAll(EntitySummonItem::getAllInstances());
	addAll(DevItem::getAllInstances());
	arrowItem = get(u"arrow"_s);
}

void Items::add(Item* item) {
	if (!ContentName::isFromMod(item->getName()) || itemsByName->containsKey(item->getName().toUpperCase())) {
		throw new IllegalArgumentException(u"The name of the item is invalid or already used: "_s + item->getName());
	}
	addVanilla(item);
}

void Items::removeMods() {
	for (int i = items->size() - 1; i >= 0; i--) {
		if (ContentName::isFromMod(items->get(i)->getName())) {
			itemsByName->remove(items->get(i)->getName().toUpperCase());
			items->remove(i);
		}
	}
}

bool Items::contains(String name) {
	return itemsByName->containsKey(name.toUpperCase());
}

void Items::addVanilla(Item* i) {
	items->add(i);
	String name = i->getName().toUpperCase();
	if (!itemsByName->containsKey(name)) { // The first one is the one that a search in the list would find.
		itemsByName->put(name, i);
	}
}

void Items::addAll(ArrayList<Item*>* items) {
	for (Item* i : *items) {
		addVanilla(i);
	}
}

ArrayList<Item*>* Items::getAll() {
	return new ArrayList<Item*>(items);
}

Item* Items::get(String name) {
	Item* i = get(name, false);
	if (i == nullptr) {
		return new UnknownItem(u"NULL"_s);
	} // Technically shouldn't ever happen
	return i;
}

Item* Items::get(String name, bool allowNull) {
	String savedData = name;
	name = name.toUpperCase();
	//System.out.println("fetching name: \"" + name + "\"");
	int data = 1;
	bool hadUnderscore = false;
	String wear = nullptr; // Only armor that was taken off has it.
	if (name.contains(u"~"_s)) {
		wear = name.substring(name.indexOf(u"~"_s) + 1);
		name = name.substring(0, name.indexOf(u"~"_s));
	}
	if (name.contains(u"_"_s)) {
		hadUnderscore = true;
		try {
			data = Integer::parseInt(name.substring(name.indexOf(u"_"_s) + 1));
		} catch (Exception* ex) {
			(void)ex;
			ex->printStackTrace();
		}
		name = name.substring(0, name.indexOf(u"_"_s));
	} else if (name.contains(u";"_s)) {
		hadUnderscore = true;
		try {
			data = Integer::parseInt(name.substring(name.indexOf(u";"_s) + 1));
		} catch (Exception* ex) {
			(void)ex;
			ex->printStackTrace();
		}
		name = name.substring(0, name.indexOf(u";"_s));
	}

	if (name.equalsIgnoreCase(u"NULL"_s)) {
		if (allowNull) {
			return nullptr;
		} else {
			Logging::ITEMS->warn(box(u"Items.get passed argument \"null\" when null is not allowed; returning UnknownItem."_s));
			return new UnknownItem(u"NULL"_s);
		}
	}

	if (name.equals(u"UNKNOWN"_s)) {
		return new UnknownItem(u"BLANK"_s);
	}

	Item* i = itemsByName->get(name);

	if (i != nullptr) {
		i = i->copy();
		if (instanceOf<StackableItem>(i)) {
			cast<StackableItem>(i)->count = data;
		}
		if (wear != nullptr && instanceOf<ArmorItem>(i)) {
			cast<ArmorItem>(i)->readWear(wear);
		}
		if (instanceOf<ToolItem>(i) && hadUnderscore) {
			cast<ToolItem>(i)->dur = data;
		}
		if (instanceOf<WateringCanItem>(i)) {
			cast<WateringCanItem>(i)->content = data;
		}
		return i;
	} else if (ContentName::isFromMod(name)) {
		return new MissingItem(savedData);
	} else {
		Logging::ITEMS->error(u"Requested invalid item with name: '{}'"_s, Array<Object*> {box(name)});
		return new UnknownItem(name);
	}
}

int Items::getCount(Item* item) {
	if (instanceOf<StackableItem>(item)) {
		return cast<StackableItem>(item)->count;
	} else if (item != nullptr) {
		return 1;
	} else {
		return 0;
	}
}

Items::CreativeModeInventory* Items::getCreativeModeInventory() {
	return new Items::CreativeModeInventory();
}

Items::CreativeModeInventory::CreativeModeInventory() {
	unlimited = true;
	Items::items->forEach(lambda<Consumer<Item*>>([=, this](Item* i) {
		if (!(instanceOf<PowerGloveItem>(i))) {
			add(i->copy());
		}
	}));
}

} // namespace minicraft
