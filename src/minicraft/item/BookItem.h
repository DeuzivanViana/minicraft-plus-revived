#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Level;
class Player;
class Tile;

class BookItem : public Item {
public:
	class BookContent;

	static ArrayList<Item*>* getAllInstances();
	class BookContent : public Interface {
	public:
		virtual String collect() = 0;

		/** Implements this interface by calling a lambda. */
		template <class F, class Base = BookContent> class Lambda : public Base {
			F function;

		public:
			explicit Lambda(F function) : function(function) {}
			String collect() override { return function(); }
		};
	};

protected:
	BookItem::BookContent* book = nullptr; // TODO this is not saved yet; it could be, for editable books.

private:
	bool hasTitlePage = false;
	BookItem(String title, SpriteLinker::LinkedSprite* sprite, BookItem::BookContent* book);
	BookItem(String title, SpriteLinker::LinkedSprite* sprite, BookItem::BookContent* book, bool hasTitlePage);

public:
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	bool interactsWithWorld() override;
	BookItem* copy() override;
};

} // namespace minicraft
