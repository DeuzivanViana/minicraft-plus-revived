#include "minicraft/util/BookData.h"

#include "minicraft/item/BookItem.h"

namespace minicraft {

BookItem::BookContent* BookData::about = nullptr;
BookItem::BookContent* BookData::credits = nullptr;
BookItem::BookContent* BookData::instructions = nullptr;
BookItem::BookContent* BookData::antVenomBook = nullptr;
BookItem::BookContent* BookData::storylineGuide = nullptr;

void BookData::resetBooks() {
	about = nullptr;
	credits = nullptr;
	instructions = nullptr;
	antVenomBook = nullptr;
	storylineGuide = nullptr;
}

String BookData::loadBook(String content) {
	return content.replaceAll(u"\\\\0"_s, u"\0"_s);
}

void BookData::saveBook(String bookTitle) {}

} // namespace minicraft
