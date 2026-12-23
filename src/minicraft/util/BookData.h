#pragma once

#include "minicraft/item/BookItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class BookData : public Object {
public:
	static BookItem::BookContent* about;
	static BookItem::BookContent* credits;
	static BookItem::BookContent* instructions;
	static BookItem::BookContent* antVenomBook;
	static BookItem::BookContent* storylineGuide;
	static void resetBooks();
	static String loadBook(String content);
	static void saveBook(String bookTitle);
};

} // namespace minicraft
