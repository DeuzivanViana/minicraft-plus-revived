#include "minicraft/screen/TutorialDisplayHandler.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Items.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/Logging.h"
#include "minicraft/util/TutorialElement.h"

namespace minicraft {

ArrayList<TutorialElement*>* TutorialDisplayHandler::tutorialElements = nullptr;
TutorialElement* TutorialDisplayHandler::currentOngoingElement = nullptr;
ArrayList<TutorialDisplayHandler::ControlGuide*>* TutorialDisplayHandler::controlGuides = nullptr;
TutorialDisplayHandler::ControlGuide* TutorialDisplayHandler::currentGuide = nullptr;

void TutorialDisplayHandler::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Load::initClass();
	AdvancementElement::AdvancementTrigger::initClass();
	AdvancementElement::AdvancementTrigger::ImpossibleTrigger::initClass();
	AdvancementElement::initClass();
	Items::initClass();
	Logging::initClass();
	SpriteLinker::SpriteType::initClass();
	Renderer::initClass();

	tutorialElements = new ArrayList<TutorialElement*>();

	try {
		loadTutorialFile(u"/resources/tutorials.json"_s);
	} catch (IOException* e) {
		(void)e;
		e->printStackTrace();
		Logging::TUTORIAL->error(box(u"Failed to load tutorials."_s));
	}
	controlGuides = new ArrayList<TutorialDisplayHandler::ControlGuide*>();

	controlGuides->add(new TutorialDisplayHandler::ControlGuide(
		300, u"move-up|move-down|move-left|move-right"_s, lambda<Supplier<String>>([=]() -> String {
			return Localization::getLocalized(u"minicraft.control_guide.move"_s,
				Array<Object*> {box(String::format(u"%s|%s|%s|%s"_s,
					Array<Object*> {box(Game::input->getMapping(u"move-up"_s)), box(Game::input->getMapping(u"move-left"_s)),
						box(Game::input->getMapping(u"move-down"_s)), box(Game::input->getMapping(u"move-right"_s))}))});
		})));
	controlGuides->add(new TutorialDisplayHandler::ControlGuide(1, u"attack"_s, lambda<Supplier<String>>([=]() -> String {
		return Localization::getLocalized(u"minicraft.control_guide.attack"_s, Array<Object*> {box(Game::input->getMapping(u"attack"_s))});
	})));
	controlGuides->add(new TutorialDisplayHandler::ControlGuide(1, u"menu"_s, lambda<Supplier<String>>([=]() -> String {
		return Localization::getLocalized(u"minicraft.control_guide.menu"_s, Array<Object*> {box(Game::input->getMapping(u"menu"_s))});
	})));
	controlGuides->add(new TutorialDisplayHandler::ControlGuide(1, u"craft"_s, lambda<Supplier<String>>([=]() -> String {
		return Localization::getLocalized(u"minicraft.control_guide.craft"_s, Array<Object*> {box(Game::input->getMapping(u"craft"_s))});
	})));
}

void TutorialDisplayHandler::loadTutorialFile(String filename) {
	JSONObject* json = new JSONObject(String::join(u""_s, Load::loadFile(filename)));
	for (int i = 0; i < json->length(); i++) {
		tutorialElements->add((TutorialElement*)nullptr);
	}
	for (String key : *json->keySet()) {
		loadTutorialElement(key, json->getJSONObject(key));
	}
}

void TutorialDisplayHandler::loadTutorialElement(String criterionName, JSONObject* json) {
	HashMap<String, AdvancementElement::ElementCriterion*>* criteria = new HashMap<String, AdvancementElement::ElementCriterion*>();
	JSONObject* criteriaJson = json->getJSONObject(u"criteria"_s);
	if (criteriaJson->isEmpty()) {
		throw new IndexOutOfBoundsException(u"criteria is empty."_s);
	}
	for (String key : *criteriaJson->keySet()) {
		JSONObject* criterion = criteriaJson->getJSONObject(key);
		criteria->put(
			key, new AdvancementElement::ElementCriterion(criterion->getString(u"trigger"_s), criterion->getJSONObject(u"conditions"_s)));
	}

	AdvancementElement::ElementRewards* rewards = AdvancementElement::loadRewards(json->optJSONObject(u"rewards"_s));
	// Index is required as the JSONObject is using unordered map.
	tutorialElements->set(
		json->getInt(u"index"_s), new TutorialElement(criterionName, json->getString(u"description"_s), criteria, rewards));
}

void TutorialDisplayHandler::updateCompletedElement(TutorialElement* element) {
	if (!element->isCompleted()) {
		return;
	}
	if (!unbox<bool>(Settings::get(u"tutorials"_s))) {
		return;
	}
	refreshAll();
}

void TutorialDisplayHandler::refreshAll() {
	if (currentOngoingElement == nullptr) {
		Settings::set(u"tutorials"_s, box(false));
	} else {
		ArrayList<TutorialElement*>* revertedElements = new ArrayList<TutorialElement*>(tutorialElements);
		Collections::reverse(revertedElements);
		TutorialElement* completed =
			revertedElements->stream()
				->filter(lambda<Predicate<TutorialElement*>>([=](TutorialElement* arg) -> bool { return arg->isCompleted(); }))
				->findFirst()
				->orElse(nullptr);
		if (completed != nullptr && currentOngoingElement != nullptr) {
			if (tutorialElements->indexOf(completed) > tutorialElements->indexOf(currentOngoingElement)) {
				currentOngoingElement = completed;
			}
		}
		if (currentOngoingElement != nullptr && currentOngoingElement->isCompleted()) {
			getNextTutorial();
		}
	}
}

void TutorialDisplayHandler::getNextTutorial() {
	currentOngoingElement->deregisterCriteria(); // Completely disable the element.
	if (tutorialElements->indexOf(currentOngoingElement) < tutorialElements->size() - 1) {
		currentOngoingElement = tutorialElements->get(tutorialElements->indexOf(currentOngoingElement) + 1);
		currentOngoingElement->update();
	} else {
		turnOffTutorials(); // Completed tutorials.
	}
}

void TutorialDisplayHandler::skipCurrent() {
	if (currentOngoingElement != nullptr) {
		getNextTutorial();
	}
}

bool TutorialDisplayHandler::inTutorial() {
	return currentOngoingElement != nullptr;
}

bool TutorialDisplayHandler::inQuests() {
	return unbox<bool>(Settings::get(u"quests"_s)) && currentGuide == nullptr && currentOngoingElement == nullptr;
}

void TutorialDisplayHandler::turnOffTutorials() {
	currentOngoingElement = nullptr;
	Settings::set(u"tutorials"_s, box(false));
	Logging::TUTORIAL->debug(box(u"Tutorial completed."_s));
	Game::notifications->add(Localization::getLocalized(u"minicraft.notification.tutorials_completed"_s, Array<Object*>()));
}

void TutorialDisplayHandler::turnOffGuides() {
	currentGuide = nullptr; // Completed guide.
	if (unbox<bool>(Settings::get(u"tutorials"_s))) {
		currentOngoingElement = tutorialElements->get(0);
		currentOngoingElement->update();
	}
}

void TutorialDisplayHandler::tick(InputHandler* input) {
	ControlGuide* guide = currentGuide; // While a world is loading, another thread can take it away at any moment.
	if (guide != nullptr) {
		if (TutorialDisplayHandler::ControlGuide::animation > 0) {
			TutorialDisplayHandler::ControlGuide::animation--;
		}
		if (input->getMappedKey(u"expandQuestDisplay"_s)->isClicked()) {
			Logging::TUTORIAL->debug(box(u"Force-completed the guides."_s));
			turnOffGuides();
			return;
		}

		if (guide->interactedDuration >= guide->duration) {
			if (controlGuides->indexOf(guide) < controlGuides->size() - 1) {
				currentGuide = controlGuides->get(controlGuides->indexOf(guide) + 1);
				TutorialDisplayHandler::ControlGuide::animation = 60;
			} else {
				turnOffGuides(); // Completed guide.
			}

			return;
		}

		if (Game::getDisplay() == nullptr) {
			guide->tick();
		}
	}

	if (currentOngoingElement != nullptr) {
		if (input->getMappedKey(u"expandQuestDisplay"_s)->isClicked() && Game::getDisplay() == nullptr) {
			Game::setDisplay(new PopupDisplay(
				new PopupDisplay::PopupConfig(currentOngoingElement->key, nullptr, 4), Array<String> {currentOngoingElement->description}));
		}
	}
}

void TutorialDisplayHandler::render(Screen* screen) {
	if (currentGuide != nullptr) { // Is ongoing.
		Array<String> lines = Font::getLines(currentGuide->display->get(), Screen::w, Screen::h, 0);
		if (TutorialDisplayHandler::ControlGuide::animation > 0) {
			int textWidth = Font::textWidth(lines);
			int xPadding = Screen::w / 2 - (textWidth + 8) / 2;
			int yPadding = Screen::h / 2 - (lines.length * 8 + 8) / 2;
			screen->fillRect(xPadding + 1, yPadding + 1, textWidth + 6, lines.length * 8 + 6, Color::BLUE);
			screen->drawAxisLine(xPadding, yPadding, 0, textWidth + 8, Color::WHITE);                               // left border
			screen->drawAxisLine(xPadding, yPadding + lines.length * 8 + 7, 0, textWidth + 8, Color::WHITE);        // right border
			screen->drawAxisLine(xPadding, yPadding, 1, lines.length * 8 + 8, Color::WHITE);                        // top border
			screen->drawAxisLine(xPadding + lines.length * 8 + 7, yPadding, 1, lines.length * 8 + 8, Color::WHITE); // bottom border

			int yPad = Screen::h / 2 - (lines.length * 8) / 2;
			for (int i = 0; i < lines.length; i++) {
				Font::drawCentered(lines[i], screen, yPad + 8 * i, Color::WHITE);
			}
		} else {
			Menu* menu = (new Menu::Builder(true, 0, RelPos::RIGHT, Array<ListEntry*>()))
							 ->setPositioning(new Point(Screen::w - 9 - Renderer::getTopRightInset(), 9), RelPos::BOTTOM_LEFT)
							 ->setSelectable(false)
							 ->setEntries(arrayCast<ListEntry*>(StringEntry::useLines(Color::WHITE, false, lines)))
							 ->createMenu();
			menu->render(screen);
			Rectangle* bounds = menu->getBounds();
			int length = bounds->getWidth() - 4;
			int bottom = bounds->getBottom() - 2;
			int left = bounds->getLeft() + 2;
			screen->drawAxisLine(left, bottom, 0, divide(length * currentGuide->interactedDuration, currentGuide->duration), Color::WHITE);
			screen->drawAxisLine(
				left, bottom - 1, 0, divide(length * currentGuide->interactedDuration, currentGuide->duration), Color::WHITE);
		}
	} else if (currentOngoingElement != nullptr) { // Is ongoing.
		Menu* menu =
			(new Menu::Builder(true, 0, RelPos::RIGHT, Array<ListEntry*>()))
				->setPositioning(new Point(Screen::w - 9 - Renderer::getTopRightInset(), 9), RelPos::BOTTOM_LEFT)
				->setSelectable(false)
				->setEntries(arrayCast<ListEntry*>(StringEntry::useLines(Color::WHITE, true, Array<String> {currentOngoingElement->key})))
				->createMenu();
		menu->render(screen);
		Rectangle* bounds = menu->getBounds();
		String text = Localization::getLocalized(u"minicraft.displays.tutorial_display_handler.display.element_examine_help"_s,
			Array<Object*> {box(Game::input->getMapping(u"expandQuestDisplay"_s))});
		Array<String> lines = Font::getLines(text, Screen::w * 2 / 3, Screen::h, 0);
		for (int i = 0; i < lines.length; i++) {
			Font::draw(lines[i], screen, bounds->getRight() - Font::textWidth(lines[i]), bounds->getBottom() + 8 * (1 + i), Color::GRAY);
		}
	}
}

void TutorialDisplayHandler::reset(bool initial) {
	currentOngoingElement = nullptr;
	tutorialElements->forEach(lambda<Consumer<TutorialElement*>>([=](TutorialElement* arg) { arg->reset(); }));
	if (initial) { // The guide is shown only when the world is first created.
		controlGuides->forEach(lambda<Consumer<TutorialDisplayHandler::ControlGuide*>>(
			[=](TutorialDisplayHandler::ControlGuide* c) { c->interactedDuration = 0; }));
		currentGuide = controlGuides->get(0);
		TutorialDisplayHandler::ControlGuide::animation = 60;
	} else {
		currentGuide = nullptr;
	}
}

void TutorialDisplayHandler::load(JSONObject* json) {
	reset(false);
	String tutorialKey = json->optString(u"CurrentOngoingTutorial"_s, (String) nullptr);
	currentOngoingElement = tutorialKey == nullptr
								? (TutorialElement*)nullptr
								: tutorialElements->stream()
									  ->filter(lambda<Predicate<TutorialElement*>>(
										  [=](TutorialElement* element) -> bool { return element->key.equals(tutorialKey); }))
									  ->findFirst()
									  ->orElse(nullptr);
	for (String k : *json->keySet()) {
		tutorialElements->stream()
			->filter(lambda<Predicate<TutorialElement*>>([=](TutorialElement* e) -> bool { return e->key.equals(k); }))
			->findFirst()
			->ifPresent(lambda<Consumer<TutorialElement*>>([=](TutorialElement* element) { element->load(json->getJSONObject(k)); }));
	}

	if (currentOngoingElement != nullptr) {
		currentOngoingElement->update();
	}
}

void TutorialDisplayHandler::save(JSONObject* json) {
	if (currentOngoingElement != nullptr) {
		json->put(u"CurrentOngoingTutorial"_s, box(currentOngoingElement->key));
	}
	tutorialElements->forEach(lambda<Consumer<TutorialElement*>>([=](TutorialElement* element) { element->save(json); }));
}

int TutorialDisplayHandler::ControlGuide::animation = 60;

TutorialDisplayHandler::ControlGuide::ControlGuide(int duration, String key, Supplier<String>* display) {
	this->duration = duration;
	this->key = key;
	this->display = display;
}

void TutorialDisplayHandler::ControlGuide::tick() {
	if (key.contains(u"|"_s)) {
		for (String k : key.split(u"\\|"_s)) {
			if (Game::input->inputDown(k)) {
				interactedDuration++;
			}
		}
	} else if (Game::input->inputDown(key)) {
		interactedDuration++;
	}
}

} // namespace minicraft
