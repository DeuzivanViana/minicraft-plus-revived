#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/StackableItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Player;
class Tile;

class TileItem : public StackableItem {
public:
	class TileModel;

	static ArrayList<Item*>* getAllInstances();
	TileItem::TileModel* model = nullptr;
	List<String>* validTiles = nullptr;
	TileItem(String name, SpriteLinker::LinkedSprite* sprite, TileItem::TileModel* model, Array<String> validTiles);
	TileItem(String name, SpriteLinker::LinkedSprite* sprite, int count, TileItem::TileModel* model, Array<String> validTiles);
	TileItem(String name, SpriteLinker::LinkedSprite* sprite, int count, TileItem::TileModel* model, List<String>* validTiles);
	class TileModel : public Object {
	public:
		class TileDataGetter;

		static TileItem::TileModel::TileDataGetter* DEFAULT_DATA;
		static TileItem::TileModel::TileDataGetter* KEEP_DATA;
		String tile;
		TileItem::TileModel::TileDataGetter* data = nullptr;
		class TileDataGetter : public Interface {
		public:
			virtual int getTileData(Tile* model, Tile* target, Level* level, int xt, int yt, Player* player, Direction* attackDir) = 0;

			/** Implements this interface by calling a lambda. */
			template <class F, class Base = TileDataGetter> class Lambda : public Base {
				F function;

			public:
				explicit Lambda(F function) : function(function) {}
				int getTileData(Tile* model, Tile* target, Level* level, int xt, int yt, Player* player, Direction* attackDir) override {
					return function(model, target, level, xt, yt, player, attackDir);
				}
			};
		};

		explicit TileModel(String tile);
		TileModel(String tile, TileItem::TileModel::TileDataGetter* data);
		static Tile* getTile(TileItem::TileModel* model);
		static int getTileData(
			TileItem::TileModel* model, Tile* tile, Tile* target, Level* level, int xt, int yt, Player* player, Direction* attackDir);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	bool equals(Item* other) override;
	int hashCode() override;
	TileItem* copy() override;
	using StackableItem::interactOn;
};

} // namespace minicraft
