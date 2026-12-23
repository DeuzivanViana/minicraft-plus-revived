#include "minicraft/gfx/FontStyle.h"

#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Dimension.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/screen/RelPos.h"

namespace minicraft {

Array<int> FontStyle::shadowPosMap;

void FontStyle::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	shadowPosMap = Array<int> {0, 1, 1, 1, 0, -1, -1, -1, -1, -1, 0, 1, 1, 1, 0, -1};
}

FontStyle::FontStyle() : FontStyle(Color::WHITE) {}

FontStyle::FontStyle(int mainColor) {
	relTextPos = RelPos::CENTER;
	relLinePos = RelPos::CENTER;
	this->mainColor = mainColor;
	shadowColor = Color::get(-1, -1);
	shadowType = u""_s;
	anchor = new Point(Screen::w / 2, Screen::h / 2);

	/// By default, the styling is set so as to center the text in the middle of the screen, with no shadow.
}

void FontStyle::draw(String msg, Screen* screen) {
	/// The field variables should NOT be modified! modify local vars instead.

	/// For centering
	Dimension* size = new Dimension(Font::textWidth(msg), Font::textHeight());

	Rectangle* textBounds = relTextPos->positionRect(size, anchor, new Rectangle());

	if (padX != 0 || padY != 0) {
		size->width += padX;
		size->height += padY;
		Rectangle* textBox = relTextPos->positionRect(size, anchor, new Rectangle());

		relLinePos->positionRect(textBounds->getSize(), textBox, textBounds);
	}

	int xPos = textBounds->getLeft();
	int yPos = textBounds->getTop();

	/// For the shadow
	Array<char16_t> sides = shadowType.toCharArray();
	for (int i = 0; i < 8 && i < sides.length; i++) {
		if (sides[i] == u'1') {
			Font::draw(msg, screen, xPos + shadowPosMap[i], yPos + shadowPosMap[i + 8], shadowColor);
		}
	}

	/// The main drawing of the text:
	Font::draw(msg, screen, xPos, yPos, mainColor);
}

void FontStyle::configureForParagraph(Array<String> para, int spacing) {
	configuredPara = para; // Save the passed in paragraph for later comparison

	// At this point, the main anchor is meant for the whole paragraph block.
	// When drawing a line, there's an anchor, and then a position around that anchor.
	// In a paragraph, it could be the left side, or right, or top... it depends.
	// Either way, the draw method needs to use a different position.

	Dimension* size = new Dimension(Font::textWidth(para), para.length * (Font::textHeight() + spacing));
	paraBounds = relTextPos->positionRect(size, anchor, new Rectangle());
}

void FontStyle::setupParagraphLine(Array<String> para, int line, int spacing) {
	if (para == nullptr || line < 0 || line >= para.length) {
		Logger::tag(u"FontStyle"_s)
			->error(box(u"FontStyle.java: "_s + (para == nullptr ? u"paragraph is null"_s : u"index "_s + line + u" is invalid"_s)
						+ u"; can't draw line."_s));
		return;
	}

	if (configuredPara == nullptr || !Arrays::equals(arrayCast<Object*>(para), arrayCast<Object*>(configuredPara))) {
		configureForParagraph(para, spacing);
	}

	Rectangle* textArea = new Rectangle(paraBounds);
	textArea->setSize(textArea->getWidth(), Font::textHeight() + spacing, RelPos::TOP_LEFT);
	textArea->translate(0, line * textArea->getHeight());

	anchor = textArea->getPosition(relTextPos
			->getOpposite()); // For the relpos to put the rect in the correct pos, the anchor should be fetched using to opposite relpos.

	padX = paraBounds->getWidth() - Font::textWidth(para[line]);
	padY = spacing;
}

void FontStyle::drawParagraphLine(Array<String> para, int line, int spacing, Screen* screen) {
	setupParagraphLine(para, line, spacing);
	draw(para[line], screen);
	padX = 0;
	padY = 0;
}

FontStyle* FontStyle::setColor(int col) {
	mainColor = col;
	return this;
}

FontStyle* FontStyle::setXPos(int pos) {
	return setXPos(pos, true);
}

FontStyle* FontStyle::setXPos(int pos, bool resetAlignment) {
	anchor->x = pos;
	if (resetAlignment) {
		relTextPos = RelPos::getPos(RelPos::RIGHT->xIndex, relTextPos->yIndex);
		relLinePos = RelPos::getPos(RelPos::LEFT->xIndex, relLinePos->yIndex);
	}
	return this;
}

FontStyle* FontStyle::setYPos(int pos) {
	return setYPos(pos, true);
}

FontStyle* FontStyle::setYPos(int pos, bool resetAlignment) {
	anchor->y = pos;
	if (resetAlignment) {
		relTextPos = RelPos::getPos(relTextPos->xIndex, RelPos::BOTTOM->yIndex);
		relLinePos = RelPos::getPos(relLinePos->xIndex, RelPos::TOP->yIndex);
	}
	return this;
}

FontStyle* FontStyle::setAnchor(int x, int y) {
	anchor = new Point(x, y);
	return this;
}

FontStyle* FontStyle::setRelTextPos(RelPos* relPos) {
	return setRelTextPos(relPos, true);
}

FontStyle* FontStyle::setRelTextPos(RelPos* relPos, bool setBoth) {
	this->relTextPos = relPos;
	if (setBoth) {
		relLinePos = relTextPos->getOpposite();
	}
	return this;
}

FontStyle* FontStyle::setRelLinePos(RelPos* relPos) {
	relLinePos = relPos;
	return this;
}

FontStyle* FontStyle::setShadowType(int color, bool full) {
	String type = full ? u"10101010"_s : u"00010000"_s;
	setShadowType(color, type);
	return this;
}

FontStyle* FontStyle::setShadowType(int color, String type) {
	shadowColor = color;
	shadowType = type;
	return this;
}

int FontStyle::getColor() {
	return mainColor;
}

} // namespace minicraft
