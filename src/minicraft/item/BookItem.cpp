#include "minicraft/item/BookItem.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/screen/BookDisplay.h"
#include "minicraft/screen/Display.h"
#include "minicraft/util/BookData.h"

namespace minicraft {

ArrayList<Item*>* BookItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();
	items->add(new BookItem(u"Book"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"book"_s),
		lambda<BookItem::BookContent>(
			[=]() -> String { return Localization::getLocalized(u"minicraft.displays.book.default_book"_s, Array<Object*>()); })));
	items->add(new BookItem(u"Antidious"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"antidious_book"_s),
		lambda<BookItem::BookContent>([=]() -> String { return BookData::antVenomBook->collect(); }), true));
	return items;
}

BookItem::BookItem(String title, SpriteLinker::LinkedSprite* sprite, BookItem::BookContent* book) : BookItem(title, sprite, book, false) {}

BookItem::BookItem(String title, SpriteLinker::LinkedSprite* sprite, BookItem::BookContent* book, bool hasTitlePage) : Item(title, sprite) {
	this->book = book;
	this->hasTitlePage = hasTitlePage;
}

bool BookItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	Game::setDisplay(new BookDisplay(book->collect(), hasTitlePage));
	return true;
}

bool BookItem::interactsWithWorld() {
	return false;
}

BookItem* BookItem::copy() {
	return new BookItem(getName(), sprite, book, hasTitlePage);
}

} // namespace minicraft
