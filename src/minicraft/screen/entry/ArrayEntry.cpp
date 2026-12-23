#include "minicraft/screen/entry/ArrayEntry.h"

#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/screen/entry/ChangeListener.h"
#include "minicraft/screen/entry/RangeEntry.h"

namespace minicraft {

ArrayEntry::ArrayEntry(String label, Array<Object*> options) : ArrayEntry(label, true, true, options) {}

ArrayEntry::ArrayEntry(String label, bool wrap, Array<Object*> options) : ArrayEntry(label, wrap, true, options) {}

ArrayEntry::ArrayEntry(String label, bool wrap, bool localize, Array<Object*> options) {
	this->label = label;
	this->options = options;
	this->wrap = wrap;
	this->localize = localize;

	optionVis = newArray<bool>(options.length);
	Arrays::fill(optionVis, true);
}

void ArrayEntry::setSelection(int idx) {
	bool diff = idx != selection;
	if (idx >= 0 && idx < options.length) {
		selection = idx;
		if (diff && changeAction != nullptr) {
			changeAction->onChange(getValue());
		}
	}
}

void ArrayEntry::setValue(Object* value) {
	setSelection(getIndex(value)); // if it is -1, setSelection simply won't set the value.
}

String ArrayEntry::getLabel() {
	return label;
}

String ArrayEntry::getLocalizationOption(Object* option) {
	return option->toString();
}

int ArrayEntry::getSelection() {
	return selection;
}

Object* ArrayEntry::getValue() {
	return options[selection];
}

bool ArrayEntry::valueIs(Object* value) {
	if (isBoxed<String>(value) && options.length > 0 && isBoxed<String>(options[0])) {
		return unbox<String>(value).equalsIgnoreCase(unbox<String>(getValue()));
	} else {
		return getValue()->equals(value);
	}
}

int ArrayEntry::getIndex(Object* value) {
	bool areStrings = isBoxed<String>(value) && options.length > 0 && isBoxed<String>(options[0]);
	for (int i = 0; i < options.length; i++) {
		if ((areStrings && unbox<String>(value).equalsIgnoreCase(unbox<String>(options[i]))) || options[i]->equals(value)) {
			return i;
		}
	}

	return -1;
}

void ArrayEntry::setValueVisibility(Object* value, bool visible) {
	int idx = getIndex(value);
	if (idx >= 0) {
		optionVis[idx] = visible;
		if (idx == selection && !visible) {
			moveSelection(1);
		}
	}
}

bool ArrayEntry::getValueVisibility(Object* value) {
	int idx = getIndex(value);
	if (idx < 0) {
		return false;
	}
	return optionVis[idx];
}

void ArrayEntry::tick(InputHandler* input) {
	int prevSel = this->selection;
	int selection = this->selection;

	if (instanceOf<RangeEntry>(this)) {
		if (input->inputPressed(u"cursor-left"_s)) {
			selection -= input->getMappedKey(u"ALT"_s)->isDown() ? 10 : 1;
		}
		if (input->inputPressed(u"cursor-right"_s)) {
			selection += input->getMappedKey(u"ALT"_s)->isDown() ? 10 : 1;
		}
	} else {
		if (input->inputPressed(u"cursor-left"_s)) {
			selection--;
		}
		if (input->inputPressed(u"cursor-right"_s)) {
			selection++;
		}
	}

	if (prevSel != selection) {
		Sound::play(u"select"_s);
		moveSelection(selection - prevSel);
	}
}

void ArrayEntry::moveSelection(int dir) {
	// stuff for changing the selection, including skipping locked entries
	int prevSel = this->selection;
	int selection = this->selection;
	do {
		selection += dir;

		if (wrap) {
			selection = modulo(selection, options.length);
			if (selection < 0) {
				selection = options.length - 1;
			}
		} else {
			selection = Math::min(selection, options.length - 1);
			selection = Math::max(0, selection);
		}
	} while (!optionVis[selection] && selection != prevSel);

	setSelection(selection);
}

int ArrayEntry::getWidth() {
	return Font::textWidth(toString());
}

String ArrayEntry::toString() {
	String str = Localization::getLocalized(label, Array<Object*>()) + u": "_s;
	String option = options[selection]->toString();

	str += localize ? Localization::getLocalized(option, Array<Object*>()) : option;

	return str;
}

void ArrayEntry::setChangeAction(ChangeListener* l) {
	this->changeAction = l;
	if (l != nullptr) {
		l->onChange(getValue());
	}
}

} // namespace minicraft
