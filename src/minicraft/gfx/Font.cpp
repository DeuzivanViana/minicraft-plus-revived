#include "minicraft/gfx/Font.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/FontStyle.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

void Font::draw(String msg, Screen* screen, int x, int y) {
	draw(msg, screen, x, y, -1);
}

void Font::draw(String msg, Screen* screen, int x, int y, int whiteTint) {
	for (int i = 0; i < msg.length(); i++) {        // Loops through all the characters that you typed
		int ix = chars.indexOf((int)msg.charAt(i)); // The current letter in the message loop
		if (ix >= 0) {
			// If that character's position is larger than or equal to 0, then render the character on the screen.
			screen->render(x + i * textWidth(msg.substring(i, i + 1)), y, ix % 32, ix / 32, 0,
				Renderer::spriteLinker->getSheet(SpriteLinker::SpriteType::Gui, u"font"_s), whiteTint);
		}
	}
}

void Font::drawColor(String message, Screen* screen, int x, int y) {
	// Set default color message if it doesn't have initially
	if (message.charAt(0) != Color::COLOR_CHAR) {
		message = Color::WHITE_CODE + message;
	}

	int leading = 0;
	for (String data : message.split(String::valueOf(Color::COLOR_CHAR))) {
		if (data.isEmpty()) {
			continue;
		}

		String text;
		String color;

		try {
			text = data.substring(4);
			color = data.substring(0, 4); // ARGB value
		} catch (IndexOutOfBoundsException* ignored) {
			(void)ignored;
			// Bad formatted colored string
			text = data;
			color = Color::WHITE_CODE;
		}

		Font::draw(text, screen, x + leading, y, Color::get(color));
		leading += Font::textWidth(text);
	}
}

void Font::drawBackground(String msg, Screen* screen, int x, int y) {
	drawBackground(msg, screen, x, y, -1);
}

void Font::drawBackground(String msg, Screen* screen, int x, int y, int whiteTint) {
	for (int i = 0; i < msg.length(); i++) { // Renders the black boxes under the text
		screen->render(x + i * textWidth(msg.substring(i, i + 1)), y, 5, 2, 0,
			Renderer::spriteLinker->getSheet(SpriteLinker::SpriteType::Gui, u"hud"_s));
	}

	// Renders the text
	draw(msg, screen, x, y, whiteTint);
}

int Font::textWidth(String text) {
	// Filtering out coloring codes.
	return Math::max(text.length() - countMatches(text, Color::COLOR_CHAR) * 5, 0) * 8;
}

int Font::countMatches(String str, char16_t ch) {
	if (str.length() == 0) {
		return 0;
	}
	int count = 0;
	// We could also call str.toCharArray() for faster lookups but that would generate more garbage.
	for (int i = 0; i < str.length(); i++) {
		if (ch == str.charAt(i)) {
			count++;
		}
	}
	return count;
}

int Font::textWidth(Array<String> para) {
	// This returns the maximum length of all the lines.
	if (para == nullptr || para.length == 0) {
		return 0;
	}

	int max = textWidth(para[0]);

	for (int i = 1; i < para.length; i++) {
		max = Math::max(max, textWidth(para[i]));
	}

	return max;
}

int Font::textHeight() {
	return MinicraftImage::boxWidth;
}

void Font::drawCentered(String msg, Screen* screen, int y, int color) {
	(new FontStyle(color))->setYPos(y)->draw(msg, screen);
}

void Font::drawParagraph(String para, Screen* screen, FontStyle* style, int lineSpacing) {
	drawParagraph(para, screen, Screen::w, Screen::h, style, lineSpacing);
}

void Font::drawParagraph(String para, Screen* screen, int w, int h, FontStyle* style, int lineSpacing) {
	drawParagraph(screen, style, lineSpacing, getLines(para, w, h, lineSpacing));
}

void Font::drawParagraph(List<String>* lines, Screen* screen, FontStyle* style, int lineSpacing) {
	drawParagraph(screen, style, lineSpacing, lines->toArray(newArray<String>(0)));
}

void Font::drawParagraph(Screen* screen, FontStyle* style, int lineSpacing, Array<String> lines) {
	for (int i = 0; i < lines.length; i++) {
		style->drawParagraphLine(lines, i, lineSpacing, screen);
	}
}

Array<String> Font::getLines(String para, int w, int h, int lineSpacing) {
	return getLines(para, w, h, lineSpacing, false);
}

Array<String> Font::getLines(String para, int w, int h, int lineSpacing, bool keepEmptyRemainder) {
	ArrayList<String>* lines = new ArrayList<String>();

	// So, I have a paragraph. I give it to getLine, and it returns an index. Cut the string at that index, and add it to the lines list.
	// check if the index returned by getLine is less than para.length(), and is a space, and if so skip the space character.
	// then I reset the para String at the index, and do it again until para is an empty string.

	int height = textHeight();
	while (para.length() > 0) { // continues to loop as long as there are more characters to parse.

		int splitIndex = getLine(para, w);         // determine how many letters can be fit on to this line.
		lines->add(para.substring(0, splitIndex)); // add the specified number of characters.

		if (splitIndex < para.length() && para.substring(splitIndex, splitIndex + 1).matches(u"[ \n]"_s)) {
			splitIndex++;
		} // if there are more characters to do, and the next character is a space or newline, skip it (because the getLine() method will always break before newlines, and will usually otherwise break before spaces.
		para = para.substring(splitIndex); // remove the characters that have now been added on to the line

		height += lineSpacing + textHeight(); // move y pos down a line
		if (height > h) {
			break;
		} // If we've run out of space to draw lines, then there's no point in parsing more characters, so we should break out of the loop.
	}

	if (para.length() > 0 || keepEmptyRemainder) {
		lines->add(para);
	} // add remainder, but don't add empty lines unintentionally.

	return lines->toArray(newArray<String>(0));
}

int Font::getLine(String text, int maxWidth) {
	if (maxWidth <= 0) {
		return 0;
	} // just to pass the monkey test. :P

	text = text.replaceAll(u" ?\n ?"_s, u" \n "_s);

	Array<String> words = text.split(u" "_s, -1);

	int curWidth = textWidth(words[0]);

	if (curWidth > maxWidth) {
		// we can't even fit the first word on to the line, even by itself. So we'll have to fit what we can.
		int i = 0;
		for (i = 1; i < words[0].length(); i++) {
			// find how many characters do fit
			if (textWidth(words[0].substring(0, i + 1)) > maxWidth) {
				break;
			}
		}

		return i; // stop here and return, because we know we can't fit more so we can ignore all that's below
	}

	int i = 0;
	for (i = 1; i < words.length; i++) {
		if (words[i].equals(u"\n"_s)) {
			break;
		}

		curWidth += textWidth(u" "_s + words[i]);
		if (curWidth > maxWidth) {
			break;
		}
	}
	// i now contains the number of words that fit on the line.

	String line = String::join(u" "_s, Arrays::copyOfRange(words, 0, i));
	return line.length();
}

} // namespace minicraft
