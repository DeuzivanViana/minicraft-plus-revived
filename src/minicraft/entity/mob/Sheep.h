#pragma once

#include "minicraft/entity/mob/PassiveMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/DyeItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Player;
class Screen;

class Sheep : public PassiveMob {
	static HashMap<DyeItem::DyeColor*, Array<Array<SpriteLinker::LinkedSprite*>>>* sprites;
	static HashMap<DyeItem::DyeColor*, Array<Array<SpriteLinker::LinkedSprite*>>>* cutSprites;

public:
	bool cut = false;
	DyeItem::DyeColor* color = nullptr;

	/**
	 * Creates a sheep entity.
	 */
	Sheep();
	explicit Sheep(DyeItem::DyeColor* color);
	void render(Screen* screen) override;
	void tick() override;
	bool interact(Player* player, Item* item, Direction* attackDir) override;
	void die() override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
