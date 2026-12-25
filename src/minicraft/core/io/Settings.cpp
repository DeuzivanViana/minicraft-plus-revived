#include "minicraft/core/io/Settings.h"

#include "minicraft/core/io/FileHandler.h"
#include "minicraft/screen/entry/ArrayEntry.h"
#include "minicraft/screen/entry/BooleanEntry.h"
#include "minicraft/screen/entry/ChangeListener.h"
#include "minicraft/screen/entry/RangeEntry.h"
#include "platform/Platform.h"

namespace minicraft {

HashMap<String, ArrayEntry*>* Settings::options = nullptr;

void Settings::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	FileHandler::initClass();

	options = new HashMap<String, ArrayEntry*>();

	options->put(
		u"fps"_s, new RangeEntry(u"minicraft.settings.fps"_s, 10, 300,
					  getDefaultRefreshRate())); // Has to check if the game is running in a headless mode. If it doesn't set the fps to 60
	options->put(u"diff"_s, new ArrayEntry(u"minicraft.settings.difficulty"_s,
								Array<Object*> {box(u"minicraft.settings.difficulty.easy"_s),
									box(u"minicraft.settings.difficulty.normal"_s), box(u"minicraft.settings.difficulty.hard"_s)}));
	options->get(u"diff"_s)->setSelection(1);
	options->put(u"mode"_s, new ArrayEntry(u"minicraft.settings.mode"_s,
								Array<Object*> {box(u"minicraft.settings.mode.survival"_s), box(u"minicraft.settings.mode.creative"_s),
									box(u"minicraft.settings.mode.hardcore"_s), box(u"minicraft.settings.mode.score"_s)}));

	options->put(
		u"scoretime"_s, new ArrayEntry(u"minicraft.settings.scoretime"_s, Array<Object*> {box(10), box(20), box(40), box(60), box(120)}));
	options->get(u"scoretime"_s)->setValueVisibility(box(10), false);
	options->get(u"scoretime"_s)->setValueVisibility(box(120), false);

	options->put(u"sound"_s, new BooleanEntry(u"minicraft.settings.sound"_s, true));
	options->put(u"autosave"_s, new BooleanEntry(u"minicraft.settings.autosave"_s, true));
	// For Windows, OpenGL hardware acceleration is disabled by default
	options->put(u"hwa"_s, new BooleanEntry(u"minicraft.settings.opengl_hwa"_s, !FileHandler::OS.contains(u"windows"_s)));

	options->put(u"size"_s, new ArrayEntry(u"minicraft.settings.size"_s, Array<Object*> {box(128), box(256), box(512)}));
	options->put(u"theme"_s, new ArrayEntry(u"minicraft.settings.theme"_s,
								 Array<Object*> {box(u"minicraft.settings.theme.normal"_s), box(u"minicraft.settings.theme.forest"_s),
									 box(u"minicraft.settings.theme.desert"_s), box(u"minicraft.settings.theme.plain"_s),
									 box(u"minicraft.settings.theme.hell"_s)}));
	options->put(u"type"_s, new ArrayEntry(u"minicraft.settings.type"_s,
								Array<Object*> {box(u"minicraft.settings.type.island"_s), box(u"minicraft.settings.type.box"_s),
									box(u"minicraft.settings.type.mountain"_s), box(u"minicraft.settings.type.irregular"_s)}));

	// TODO localize these labels
	options->put(u"tutorials"_s, new BooleanEntry(u"minicraft.settings.tutorials"_s, false));
	options->put(u"quests"_s, new BooleanEntry(u"minicraft.settings.quests"_s, false));
	options->put(u"showquests"_s, new BooleanEntry(u"minicraft.settings.show_quests"_s, true));

	// Only shown on devices with a touch screen
	options->put(u"touchlayout"_s, new ArrayEntry(u"minicraft.settings.touch_layout"_s,
									   Array<Object*> {box(u"minicraft.settings.touch_layout.side_panels"_s),
										   box(u"minicraft.settings.touch_layout.full_screen"_s)}));
	options->get(u"touchlayout"_s)->setSelection(1); // The game fills the screen, without black areas at its sides.
	Array<Object*> margins = newArray<Object*>(21);
	for (int i = 0; i < margins.length; i++) {
		margins[i] = box(i * 2);
	}
	options->put(u"touchmargin"_s, new ArrayEntry(u"minicraft.settings.touch_margin"_s, false, false, margins));
	options->get(u"touchmargin"_s)->setValue(box(4));

	options->get(u"mode"_s)->setChangeAction(lambda<ChangeListener>(
		[=](Object* value) { options->get(u"scoretime"_s)->setVisible(u"minicraft.settings.mode.score"_s.equals(unbox<String>(value))); }));
}

Object* Settings::get(String option) {
	return options->get(option.toLowerCase())->getValue();
}

int Settings::getIdx(String option) {
	return options->get(option.toLowerCase())->getSelection();
}

ArrayEntry* Settings::getEntry(String option) {
	return options->get(option.toLowerCase());
}

void Settings::set(String option, Object* value) {
	options->get(option.toLowerCase())->setValue(value);
}

void Settings::setIdx(String option, int idx) {
	options->get(option.toLowerCase())->setSelection(idx);
}

int Settings::getDefaultRefreshRate() {
	int hz = platform::Window::getRefreshRate();
	if (hz > 300 || 10 >= hz) {
		return 60;
	}
	return hz;
}

} // namespace minicraft
