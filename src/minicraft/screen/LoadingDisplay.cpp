#include "minicraft/screen/LoadingDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Ellipsis.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/FontStyle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"

namespace minicraft {

float LoadingDisplay::percentage = 0;
String LoadingDisplay::progressType = u""_s;
bool LoadingDisplay::localizeProgressType = true;

LoadingDisplay::LoadingDisplay() : Display(true, false) {
	ellipsis = new Ellipsis::SmoothEllipsis(new Ellipsis::DotUpdater::TimeUpdater());
	this->t = new platform::Timer(500, lambda<Runnable>([=, this]() {
		(new Thread(lambda<Runnable>([=, this]() {
			// A new thread is required as this blocks the running thread.
			try {
				World::initWorld();
				Game::setDisplay(nullptr);
			} catch (RuntimeException* ex) {
				bool isCancelled = instanceOf<InterruptedException>(ex->getCause());
				if (!isCancelled) {
					Logging::SAVELOAD->error(ex, u"The world could not be loaded"_s);
				}
				World::onWorldExits();
				Game::exitDisplay(); // Exits the loading display and returns to world select display.
				Game::setDisplay(new PopupDisplay((PopupDisplay::PopupConfig*)nullptr,
					Array<String> {isCancelled ? u"minicraft.displays.loading.regeneration_cancellation_popup.display"_s
											   : u"minicraft.displays.loading.damaged_world_popup.display"_s}));
			}
		}),
			 u"World Initialization Thread"_s))
			->start();
	}));
}

void LoadingDisplay::init(Display* parent) {
	if (parent != nullptr && parent->getParent() == this) {
		return;
	} // Undefined behaviour
	Display::init(parent);
	percentage = 0;
	progressType = u"minicraft.displays.loading.message.world"_s;
	localizeProgressType = true;
	if (WorldSelectDisplay::hasLoadedWorld()) {
		msg = u"minicraft.displays.loading.message.loading"_s;
	} else {
		msg = u"minicraft.displays.loading.message.generating"_s;
	}
	t->start();
}

void LoadingDisplay::onExit() {
	percentage = 0;
	if (!WorldSelectDisplay::hasLoadedWorld()) {
		msg = u"minicraft.displays.loading.message.saving"_s;
		progressType = u"minicraft.displays.loading.message.world"_s;
		localizeProgressType = true;
		new Save(WorldSelectDisplay::getWorldName(), false);
		Game::notifications->clear();
	}
}

void LoadingDisplay::setPercentage(float percent) {
	percentage = percent;
}

float LoadingDisplay::getPercentage() {
	return percentage;
}

void LoadingDisplay::setMessage(String progressType) {
	setMessage(progressType, true);
}

void LoadingDisplay::setMessage(String progressType, bool localize) {
	LoadingDisplay::progressType = progressType;
	localizeProgressType = localize;
}

void LoadingDisplay::progress(float amt) {
	percentage = Math::min((float)100, percentage + amt);
}

void LoadingDisplay::render(Screen* screen) {
	Display::render(screen);
	int percent = Math::round(percentage);
	Font::drawParagraph(screen, new FontStyle(Color::RED), 6,
		Array<String> {
			Localization::getLocalized(msg, Array<Object*>())
				+ (progressType.length() > 0
						? u" "_s + (localizeProgressType ? Localization::getLocalized(progressType, Array<Object*>()) : progressType)
						: u""_s)
				+ ellipsis->updateAndGet(),
			percent + u"%"_s});
}

} // namespace minicraft
