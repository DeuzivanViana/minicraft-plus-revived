#include "minicraft/item/ToolType.h"

namespace minicraft {

ToolType* ToolType::Shovel = nullptr;
ToolType* ToolType::Hoe = nullptr;
ToolType* ToolType::Sword = nullptr;
ToolType* ToolType::Pickaxe = nullptr;
ToolType* ToolType::Axe = nullptr;
ToolType* ToolType::Bow = nullptr;
ToolType* ToolType::Claymore = nullptr;
ToolType* ToolType::Shears = nullptr;

Array<ToolType*> ToolType::values() {
	return {Shovel, Hoe, Sword, Pickaxe, Axe, Bow, Claymore, Shears};
}

ToolType* ToolType::valueOf(String name) {
	return enumValueOf(values(), name);
}

void ToolType::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	Shovel = new ToolType(u"Shovel"_s, 0, 0, 34);
	Hoe = new ToolType(u"Hoe"_s, 1, 1, 30);
	Sword = new ToolType(u"Sword"_s, 2, 2, 52);
	Pickaxe = new ToolType(u"Pickaxe"_s, 3, 3, 38);
	Axe = new ToolType(u"Axe"_s, 4, 4, 34);
	Bow = new ToolType(u"Bow"_s, 5, 5, 30);
	Claymore = new ToolType(u"Claymore"_s, 6, 6, 44);
	Shears = new ToolType(u"Shears"_s, 7, 0, 42, true);
}

ToolType::ToolType(String enumName, int enumOrdinal, int xPos, int dur) : Enum(enumName, enumOrdinal) {
	this->xPos = xPos;
	yPos = 13;
	durability = dur;
	noLevel = false;
}

ToolType::ToolType(String enumName, int enumOrdinal, int xPos, int dur, bool noLevel) : Enum(enumName, enumOrdinal) {
	yPos = 12;
	this->xPos = xPos;
	durability = dur;
	this->noLevel = noLevel;
}

} // namespace minicraft
