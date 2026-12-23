#include "minicraft/entity/furniture/Lantern.h"

#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

Lantern::Lantern(Lantern::Type* type)
	: Furniture(type->title,
		  new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, type == Lantern::Type::NORM   ? u"lantern"_s
																		   : type == Lantern::Type::IRON ? u"iron_lantern"_s
																										 : u"gold_lantern"_s),
		  new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, type == Lantern::Type::NORM   ? u"lantern"_s
																		 : type == Lantern::Type::IRON ? u"iron_lantern"_s
																									   : u"gold_lantern"_s),
		  3, 2) {
	this->type = type;
}

Furniture* Lantern::copy() {
	return new Lantern(type);
}

int Lantern::getLightRadius() {
	return type->light;
}

Lantern::Type* Lantern::Type::NORM = nullptr;
Lantern::Type* Lantern::Type::IRON = nullptr;
Lantern::Type* Lantern::Type::GOLD = nullptr;

Array<Lantern::Type*> Lantern::Type::values() {
	return {NORM, IRON, GOLD};
}

Lantern::Type* Lantern::Type::valueOf(String name) {
	return enumValueOf(values(), name);
}

void Lantern::Type::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	NORM = new Lantern::Type(u"NORM"_s, 0, u"Lantern"_s, 9, 0);
	IRON = new Lantern::Type(u"IRON"_s, 1, u"Iron Lantern"_s, 12, 2);
	GOLD = new Lantern::Type(u"GOLD"_s, 2, u"Gold Lantern"_s, 15, 4);
}

Lantern::Type::Type(String enumName, int enumOrdinal, String title, int light, int offset) : Enum(enumName, enumOrdinal) {
	this->title = title;
	this->offset = offset;
	this->light = light;
}

} // namespace minicraft
