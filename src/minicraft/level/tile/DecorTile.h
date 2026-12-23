#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Player;
class Screen;
class SpriteAnimation;

class DecorTile : public Tile {
public:
	class decorType;

private:
	static SpriteAnimation* stoneSprite;
	static SpriteAnimation* obsidianSprite;
	static SpriteAnimation* woodSprite;
	static SpriteAnimation* sandStoneSprite;
	static SpriteAnimation* rawEtherealSprite; //"raw_ethereal");
	static SpriteAnimation* lavaStoneSprite;

public:
	class decorType : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_ORNATE_OBSIDIAN,
			ORD_ORNATE_STONE,
			ORD_ORNATE_WOOD,
			ORD_SANDSTONE,
			ORD_RAW_ETHEREAL,
			ORD_LAVA_STONE,
		};

		static decorType* ORNATE_OBSIDIAN;
		static decorType* ORNATE_STONE;
		static decorType* ORNATE_WOOD;
		static decorType* SANDSTONE;
		static decorType* RAW_ETHEREAL;
		static decorType* LAVA_STONE;

		static Array<decorType*> values();
		static decorType* valueOf(String name);

		SpriteAnimation* decorSprite = nullptr;
		String name_;
		Tile::Material* mType = nullptr;
		decorType(String enumName, int enumOrdinal, SpriteAnimation* sprite, String name, Tile::Material* mType);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

private:
	DecorTile::decorType* thisType = nullptr;
	Tile::Material* mType = nullptr;

public:
	explicit DecorTile(DecorTile::decorType* type);
	void render(Screen* screen, Level* level, int x, int y) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
