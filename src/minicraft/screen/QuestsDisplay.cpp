#include "minicraft/screen/QuestsDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Items.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ArrayEntry.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/Logging.h"
#include "minicraft/util/Quest.h"
#include "platform/Platform.h"

namespace minicraft {

HashSet<Quest*>* QuestsDisplay::displayableQuests = nullptr;
HashSet<Quest::QuestSeries*>* QuestsDisplay::series = nullptr;

void QuestsDisplay::initClass() {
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

	displayableQuests = new HashSet<Quest*>();
	series = new HashSet<Quest::QuestSeries*>();

	try { // TODO Data pack support.
		loadQuestFile(u"/resources/quests.json"_s);
	} catch (IOException* e) {
		(void)e;
		e->printStackTrace();
		Logging::QUEST->error(box(u"Failed to load quests."_s));
	}
}

void QuestsDisplay::loadQuestFile(String filename) {
	JSONObject* json = new JSONObject(String::join(u""_s, Load::loadFile(filename)));
	for (String key : *json->keySet()) {
		loadSeries(key, json->getJSONObject(key));
	}
}

void QuestsDisplay::loadSeries(String key, JSONObject* json) {
	HashMap<String, AdvancementElement::ElementCriterion*>* criteria = new HashMap<String, AdvancementElement::ElementCriterion*>();
	JSONObject* criteriaJson = json->optJSONObject(u"criteria"_s); // Optional
	if (criteriaJson != nullptr) {
		for (String k : *criteriaJson->keySet()) {
			JSONObject* criterion = criteriaJson->getJSONObject(k);
			criteria->put(
				k, new AdvancementElement::ElementCriterion(criterion->getString(u"trigger"_s), criterion->getJSONObject(u"conditions"_s)));
		}
	}

	HashSet<HashSet<String>*>* requirements = new HashSet<HashSet<String>*>();
	JSONArray* requirementsJson = json->optJSONArray(u"requirements"_s);
	if (requirementsJson != nullptr) {
		for (int i = 0; i < requirementsJson->length(); i++) {
			HashSet<String>* req = new HashSet<String>();
			JSONArray* reqJson = requirementsJson->getJSONArray(i);
			for (int j = 0; j < reqJson->length(); j++) {
				req->add(reqJson->getString(j));
			}
			requirements->add(req);
		}
	}

	HashMap<String, AdvancementElement::ElementCriterion*>* unlockingCriteria =
		new HashMap<String, AdvancementElement::ElementCriterion*>();
	JSONObject* unlockingCriteriaJson = json->getJSONObject(u"unlocking_criteria"_s);
	for (String k : *unlockingCriteriaJson->keySet()) {
		JSONObject* criterion = unlockingCriteriaJson->getJSONObject(k);
		unlockingCriteria->put(
			k, new AdvancementElement::ElementCriterion(criterion->getString(u"trigger"_s), criterion->getJSONObject(u"conditions"_s)));
	}

	HashSet<HashSet<String>*>* unlockingRequirements = new HashSet<HashSet<String>*>();
	JSONArray* unlockingRequirementsJson = json->optJSONArray(u"unlocking_requirements"_s);
	if (requirementsJson != nullptr) {
		for (int i = 0; i < unlockingRequirementsJson->length(); i++) {
			HashSet<String>* req = new HashSet<String>();
			JSONArray* reqJson = unlockingRequirementsJson->getJSONArray(i);
			for (int j = 0; j < reqJson->length(); j++) {
				req->add(reqJson->getString(j));
			}
			unlockingRequirements->add(req);
		}
	}

	HashMap<String, Quest*>* quests = new HashMap<String, Quest*>();
	JSONObject* questsJson = json->getJSONObject(u"quests"_s);
	for (String k : *questsJson->keySet()) {
		Quest* quest = loadQuest(k, questsJson->getJSONObject(k));
		quests->put(quest->key, quest);
	}

	AdvancementElement::ElementRewards* rewards = AdvancementElement::loadRewards(json->optJSONObject(u"rewards"_s));
	series->add(new Quest::QuestSeries(
		key, json->getString(u"description"_s), criteria, rewards, requirements, quests, unlockingCriteria, unlockingRequirements));
}

Quest* QuestsDisplay::loadQuest(String key, JSONObject* json) {
	HashMap<String, AdvancementElement::ElementCriterion*>* criteria = new HashMap<String, AdvancementElement::ElementCriterion*>();
	JSONObject* criteriaJson = json->getJSONObject(u"criteria"_s);
	if (criteriaJson->isEmpty()) {
		throw new IndexOutOfBoundsException(u"criteria is empty."_s);
	}
	for (String k : *criteriaJson->keySet()) {
		JSONObject* criterion = criteriaJson->getJSONObject(k);
		criteria->put(
			k, new AdvancementElement::ElementCriterion(criterion->getString(u"trigger"_s), criterion->getJSONObject(u"conditions"_s)));
	}

	HashSet<HashSet<String>*>* requirements = new HashSet<HashSet<String>*>();
	JSONArray* requirementsJson = json->optJSONArray(u"requirements"_s);
	if (requirementsJson != nullptr) {
		for (int i = 0; i < requirementsJson->length(); i++) {
			HashSet<String>* req = new HashSet<String>();
			JSONArray* reqJson = requirementsJson->getJSONArray(i);
			for (int j = 0; j < reqJson->length(); j++) {
				req->add(reqJson->getString(j));
			}
			requirements->add(req);
		}
	}

	HashMap<String, AdvancementElement::ElementCriterion*>* unlockingCriteria =
		new HashMap<String, AdvancementElement::ElementCriterion*>();
	JSONObject* unlockingCriteriaJson = json->optJSONObject(u"unlocking_criteria"_s);
	if (unlockingCriteriaJson != nullptr) {
		for (String k : *unlockingCriteriaJson->keySet()) {
			JSONObject* criterion = unlockingCriteriaJson->getJSONObject(k);
			unlockingCriteria->put(
				k, new AdvancementElement::ElementCriterion(criterion->getString(u"trigger"_s), criterion->getJSONObject(u"conditions"_s)));
		}
	}

	HashSet<HashSet<String>*>* unlockingRequirements = new HashSet<HashSet<String>*>();
	JSONArray* unlockingRequirementsJson = json->optJSONArray(u"unlocking_requirements"_s);
	if (requirementsJson != nullptr) {
		for (int i = 0; i < unlockingRequirementsJson->length(); i++) {
			HashSet<String>* req = new HashSet<String>();
			JSONArray* reqJson = unlockingRequirementsJson->getJSONArray(i);
			for (int j = 0; j < reqJson->length(); j++) {
				req->add(reqJson->getString(j));
			}
			unlockingRequirements->add(req);
		}
	}

	AdvancementElement::ElementRewards* rewards = AdvancementElement::loadRewards(json->optJSONObject(u"rewards"_s));
	return new Quest(key, json->getString(u"description"_s), criteria, rewards, requirements,
		json->optString(u"parent"_s, (String) nullptr), unlockingCriteria, unlockingRequirements);
}

void QuestsDisplay::refreshDisplayableQuests() {
	displayableQuests->clear();
	QuestsDisplay::series->forEach(lambda<Consumer<Quest::QuestSeries*>>([=](Quest::QuestSeries* series) {
		if (series->isDisplayableAtStatus()) {
			series->getSeriesQuests()->values()->forEach(lambda<Consumer<Quest*>>([=](Quest* quest) {
				if (quest->isDisplayableAtStatus()) {
					displayableQuests->add(quest);
				}
			}));
		}
	}));
}

void QuestsDisplay::reloadEntries() {
	ArrayList<SelectEntry*>* completed = new ArrayList<SelectEntry*>();
	ArrayList<SelectEntry*>* unlocked = new ArrayList<SelectEntry*>();
	ArrayList<Quest::QuestSeries*>* completedSeries = new ArrayList<Quest::QuestSeries*>();
	ArrayList<Quest::QuestSeries*>* unlockedSeries = new ArrayList<Quest::QuestSeries*>();
	for (Quest::QuestSeries* questSeries : *series) {
		bool isCompleted = questSeries->isCompleted();
		bool isUnlocked = questSeries->isUnlocked();
		SelectEntry* select =
			new CustomSelectEntry(this, isCompleted, isUnlocked, Localization::getLocalized(questSeries->key, Array<Object*>()),
				lambda<Action>([=, this]() { Game::setDisplay(new QuestsDisplay::SeriesInformationDisplay(questSeries)); }), true);

		if (isCompleted) {
			completed->add(select);
			completedSeries->add(questSeries);
		}

		if (isUnlocked) {
			unlocked->add(select);
			unlockedSeries->add(questSeries);
		}
	}

	seriesEntries =
		Array<Array<SelectEntry*>> {unlocked->toArray(newArray<SelectEntry*>(0)), completed->toArray(newArray<SelectEntry*>(0))};

	entrySeries = Array<Array<Quest::QuestSeries*>> {
		unlockedSeries->toArray(newArray<Quest::QuestSeries*>(0)), completedSeries->toArray(newArray<Quest::QuestSeries*>(0))};
}

QuestsDisplay::QuestsDisplay() : Display(true, true) {
	reloadEntries();

	menus = Array<Menu*> {(new Menu::Builder(false, 1, RelPos::CENTER, Array<ListEntry*>()))
							  ->setPositioning(new Point(Screen::w / 2, Screen::h / 2 - 20), RelPos::CENTER)
							  ->setDisplayLength(5)
							  ->setSelectable(true)
							  ->createMenu(),
		(new Menu::Builder(false, 0, RelPos::LEFT, Array<ListEntry*>()))
			->setPositioning(new Point(Screen::w / 2
										   - 8
												 * (2
													 + Localization::getLocalized(
														 u"minicraft.displays.quests.display.header.unlocked"_s, Array<Object*>())
														 .length()),
								 30),
				RelPos::RIGHT)
			->setEntries(Array<ListEntry*> {new StringEntry(u"minicraft.displays.quests.display.header.unlocked"_s, Color::GRAY)})
			->setSelectable(false)
			->createMenu(),
		(new Menu::Builder(false, 0, RelPos::LEFT, Array<ListEntry*>()))
			->setPositioning(new Point(Screen::w / 2 + 8 * 2, 30), RelPos::RIGHT)
			->setEntries(Array<ListEntry*> {new StringEntry(u"minicraft.displays.quests.display.header.completed"_s, Color::GRAY)})
			->setSelectable(false)
			->createMenu(),
		(new Menu::Builder(false, 0, RelPos::CENTER, Array<ListEntry*>()))
			->setPositioning(new Point(Screen::w / 2, Screen::h / 2 + 35), RelPos::CENTER)
			->setEntries(Array<ListEntry*> {
				new StringEntry(Localization::getLocalized(u"minicraft.displays.quests.display.no_quest_desc"_s, Array<Object*>()))})
			->setSelectable(false)
			->createMenu(),
		(new Menu::Builder(false, 0, RelPos::CENTER, Array<ListEntry*>()))
			->setPositioning(new Point(Screen::w / 2, 10), RelPos::CENTER)
			->setEntries(Array<ListEntry*> {new StringEntry(Settings::getEntry(u"quests"_s)->toString(), Color::WHITE)})
			->setSelectable(false)
			->createMenu()};

	updateEntries();
}

HashSet<Quest*>* QuestsDisplay::getDisplayableQuests() {
	return new HashSet<Quest*>(displayableQuests);
}

void QuestsDisplay::resetGameQuests() {
	resetGameQuests(true);
}

void QuestsDisplay::resetGameQuests(bool update) {
	series->forEach(lambda<Consumer<Quest::QuestSeries*>>([=](Quest::QuestSeries* arg) { arg->reset(); }));
	if (update) {
		refreshDisplayableQuests();
	}
}

void QuestsDisplay::load(JSONObject* json) {
	resetGameQuests(false);
	for (String k : *json->keySet()) {
		series->forEach(lambda<Consumer<Quest::QuestSeries*>>([=](Quest::QuestSeries* series1) {
			if (series1->key.equals(k)) {
				series1->load(json->getJSONObject(k));
			} else {
				series1->getSeriesQuests()->forEach(lambda<BiConsumer<String, Quest*>>([=](String key, Quest* value) {
					if (key.equals(k)) {
						value->load(json->getJSONObject(k));
					}
				}));
			}
		}));
	}
	refreshDisplayableQuests();
}

void QuestsDisplay::save(JSONObject* json) {
	series->forEach(lambda<Consumer<Quest::QuestSeries*>>([=](Quest::QuestSeries* series1) {
		series1->save(json);
		series1->getSeriesQuests()->values()->forEach(lambda<Consumer<Quest*>>([=](Quest* quest) { quest->save(json); }));
	}));
}

void QuestsDisplay::tick(InputHandler* input) {
	Display::tick(input);

	if (input->inputPressed(u"cursor-left"_s)) {
		if (selectedEntry > 0) {
			selectedEntry--;
			updateEntries();
		}
	}

	if (input->inputPressed(u"cursor-right"_s)) {
		if (selectedEntry < 1) {
			selectedEntry++;
			updateEntries();
		}
	}

	if (menus[0]->getCurEntry() != nullptr) {
		menus[3]->setEntries(arrayCast<ListEntry*>(
			StringEntry::useLines(Array<String> {entrySeries[selectedEntry][menus[0]->getSelection()]->description})));
	} else {
		menus[3]->setEntries(
			arrayCast<ListEntry*>(StringEntry::useLines(Array<String> {u"minicraft.displays.quests.display.no_quest_desc"_s})));
	}
}

void QuestsDisplay::updateEntries() {
	menus[0]->setEntries(arrayCast<ListEntry*>(seriesEntries[selectedEntry]));

	Array<String> entryNames =
		Array<String> {u"minicraft.displays.quests.display.header.unlocked"_s, u"minicraft.displays.quests.display.header.completed"_s};

	for (int i = 0; i < 2; i++) {
		menus[i + 1]->updateEntry(0, new StringEntry(entryNames[i], (i == selectedEntry) ? Color::WHITE : Color::GRAY));
	}

	int select = previousSelection;
	previousSelection = menus[0]->getSelection();
	menus[0]->setSelection(select);
}

QuestsDisplay::SeriesInformationDisplay::SeriesInformationDisplay(Quest::QuestSeries* series) : Display(false, true) {
	ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();

	entries->add(
		series->isCompleted()
			? (ListEntry*)(new StringEntry(Localization::getLocalized(u"minicraft.displays.quests.quest_info.display.status"_s,
											   Array<Object*> {box(Localization::getLocalized(
												   u"minicraft.displays.quests.quest_info.display.status.completed"_s, Array<Object*>()))}),
				  Color::GREEN, false))
		: series->isUnlocked()
			? (ListEntry*)(new StringEntry(Localization::getLocalized(u"minicraft.displays.quests.quest_info.display.status"_s,
											   Array<Object*> {box(Localization::getLocalized(
												   u"minicraft.displays.quests.quest_info.display.status.unlocked"_s, Array<Object*>()))}),
				  Color::WHITE, false))
			: (ListEntry*)(new StringEntry(Localization::getLocalized(u"minicraft.displays.quests.quest_info.display.status"_s,
											   Array<Object*> {box(Localization::getLocalized(
												   u"minicraft.displays.quests.quest_info.display.status.locked"_s, Array<Object*>()))}),
				  Color::GRAY, false)));
	// Locked series would not been shown...?

	entries->add(
		new StringEntry(Localization::getLocalized(u"minicraft.displays.quests.quest_info.display.quests_completed_count"_s,
							Array<Object*> {box(series->getSeriesQuests()
									->values()
									->stream()
									->filter(lambda<Predicate<Quest*>>([=, this](Quest* arg) -> bool { return arg->isCompleted(); }))
									->count())}),
			Color::WHITE, false));
	entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(StringEntry::useLines(Color::WHITE, false,
		Array<String> {Localization::getLocalized(u"minicraft.displays.quests.quest_info.display.description"_s,
			Array<Object*> {box(Localization::getLocalized(series->description, Array<Object*>()))})}))));
	entries->add(new StringEntry(
		Localization::getLocalized(u"minicraft.displays.quests.quest_info.display.ongoing_quests"_s,
			Array<Object*> {box(series->getSeriesQuests()
					->values()
					->stream()
					->filter(lambda<Predicate<Quest*>>([=, this](Quest* arg) -> bool { return arg->isDisplayableAtStatus(); }))
					->count())}),
		Color::WHITE, false));

	entries->add(new BlankEntry());
	entries->add(new SelectEntry(u"minicraft.displays.quests.quest_info.view_quests"_s,
		lambda<Action>([=, this]() { Game::setDisplay(new QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay(series)); })));

	menus = Array<Menu*> {(new Menu::Builder(true, 0, RelPos::CENTER, Array<ListEntry*>()))
							  ->setPositioning(new Point(Screen::w / 2, 5), RelPos::BOTTOM)
							  ->setEntries(Array<ListEntry*> {new StringEntry(Localization::getLocalized(series->key, Array<Object*>()))})
							  ->setSelectable(false)
							  ->createMenu(),
		(new Menu::Builder(true, 2, RelPos::CENTER, Array<ListEntry*>()))
			->setPositioning(new Point(Screen::w / 2, 30), RelPos::BOTTOM)
			->setEntries(entries)
			->setSelectable(true)
			->createMenu()};

	selection = 1;
}

QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::SeriesQuestViewerDisplay(Quest::QuestSeries* series)
	: Display(false, true) {
	parents = new HashMap<Quest*, Quest*>();
	simulatedRasterScreen = new CustomScreen(this, new platform::Image(Screen::w, Screen::h));
	menus = Array<Menu*> {(new Menu::Builder(true, 0, RelPos::CENTER,
							   arrayCast<ListEntry*>(StringEntry::useLines(Array<String> {u"minicraft.displays.quests"_s, series->key}))))
							  ->setPositioning(new Point(Screen::w / 2, 6), RelPos::BOTTOM)
							  ->createMenu(),
		(new Menu::Builder(true, 0, RelPos::CENTER, Array<ListEntry*>()))
			->setPositioning(new Point(Screen::w / 2, 40), RelPos::BOTTOM)
			->setSize(Screen::w - 16, Screen::h - 60)
			->createMenu()};

	Map<String, Quest*>* quests =
		series->getSeriesQuests()
			->entrySet()
			->stream()
			->filter(lambda<Predicate<MapEntry<String, Quest*>*>>(
				[=, this](MapEntry<String, Quest*>* entry) -> bool { return entry->getValue()->isUnlocked(); }))
			->collect(Collectors::toMap(lambda<Function<MapEntry<String, Quest*>*, String>>(
											[=, this](MapEntry<String, Quest*>* arg) -> String { return arg->getKey(); }),
				lambda<Function<MapEntry<String, Quest*>*, Quest*>>(
					[=, this](MapEntry<String, Quest*>* arg) -> Quest* { return arg->getValue(); })));
	// Showing unlocked only.

	if (!quests->isEmpty()) {
		ArrayList<ArrayList<Quest*>*>* questRowsList = new ArrayList<ArrayList<Quest*>*>();
		ArrayList<Quest*>* topRow =
			quests->values()
				->stream()
				->filter(lambda<Predicate<Quest*>>([=, this](Quest* quest) -> bool { return quest->getParent() == nullptr; }))
				->collect(Collectors::toCollection(
					lambda<Supplier<ArrayList<Quest*>*>>([=, this]() -> ArrayList<Quest*>* { return new ArrayList<Quest*>(); })));
		questRowsList->add(topRow);
		HashMap<Quest*, HashSet<Quest*>*>* childQuests = new HashMap<Quest*, HashSet<Quest*>*>();
		quests->values()->forEach(lambda<Consumer<Quest*>>([=, this](Quest* quest) {
			Quest* parent = quest->getParent();
			if (parent != nullptr) {
				parents->put(quest, parent);
				if (childQuests->containsKey(parent)) {
					childQuests->get(parent)->add(quest);
				} else {
					childQuests->put(parent, new HashSet<Quest*>(Collections::singletonList<Quest*>(quest)));
				}
			}
		}));

		while (childQuests->size() > 0) {
			for (Iterator<MapEntry<Quest*, HashSet<Quest*>*>*>* it = childQuests->entrySet()->iterator(); it->hasNext();) {
				MapEntry<Quest*, HashSet<Quest*>*>* entry = it->next();
				Quest* parent = entry->getKey();
				ArrayList<Quest*>* questRow = questRowsList->stream()
												  ->filter(lambda<Predicate<ArrayList<Quest*>*>>(
													  [=, this](ArrayList<Quest*>* quests1) -> bool { return quests1->contains(parent); }))
												  ->findAny()
												  ->orElse(nullptr);
				if (questRow != nullptr) {
					if (questRowsList->indexOf(questRow) < questRowsList->size() - 1) {
						questRowsList->get(questRowsList->indexOf(questRow) + 1)->addAll(entry->getValue());
					} else { // The row is the last element.
						questRowsList->add(new ArrayList<Quest*>(entry->getValue()));
					}
					it->remove();
				}
			}
		}

		questsTree = questRowsList->stream()
						 ->map<Array<Quest*>>(lambda<Function<ArrayList<Quest*>*, Array<Quest*>>>(
							 [=, this](ArrayList<Quest*>* quests1) -> Array<Quest*> { return quests1->toArray(newArray<Quest*>(0)); }))
						 ->toArray(lambda<IntFunction<Array<Array<Quest*>>>>(
							 [=, this](int arg) -> Array<Array<Quest*>> { return newArray<Array<Quest*>>(arg); }));
		treeDimensions = newArray<Array<Rectangle*>>(questsTree.length);
		for (int i = 0; i < questsTree.length; i++) { // y-axis
			treeDimensions[i] = newArray<Rectangle*>(questsTree[i].length);
			int height = Font::textHeight();
			for (int j = 0; j < questsTree[i].length; j++) { // x-axis
				int width = Font::textWidth(Localization::getLocalized(questsTree[i][j]->key, Array<Object*>()));
				treeDimensions[i][j] = new Rectangle(entryGap, entryGap, entryPadding * 2 + width, entryPadding * 2 + height, 0);
				if (j > 0) {
					treeDimensions[i][j]->translate(treeDimensions[i][j - 1]->getRight() + entryGap, 0);
				}
				if (i > 0) {
					treeDimensions[i][j]->translate(0, treeDimensions[i - 1][0]->getBottom() + entryGap * 2);
				}
			}
		}
	} else {
		questsTree = newArray<Array<Quest*>>(0);
		treeDimensions = newArray<Array<Rectangle*>>(0);
	}

	Rectangle* menuBounds = menus[1]->getBounds();
	rasterWidth = menuBounds->getWidth() - MinicraftImage::boxWidth * 2;
	rasterHeight = menuBounds->getHeight() - MinicraftImage::boxWidth * 2;
	image = new MinicraftImage(rasterWidth, rasterHeight);
	rasterPixels = image->pixels;
	rasterX = menuBounds->getLeft() + MinicraftImage::boxWidth;
	rasterY = menuBounds->getTop() + MinicraftImage::boxWidth;
}

void QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::tick(InputHandler* input) {
	Display::tick(input);

	if (questsTree.length > 0) {
		if (input->getMappedKey(u"shift"_s)->isDown()) { // Browsing mode.
			inBrowsing = true;
			if (input->getMappedKey(u"shift+cursor-down"_s)->isClicked()) {
				yScroll += 3;
			} else if (input->getMappedKey(u"shift+cursor-up"_s)->isClicked()) {
				yScroll -= 3;
			} else if (input->getMappedKey(u"shift+cursor-right"_s)->isClicked()) {
				xScroll += 3;
			} else if (input->getMappedKey(u"shift+cursor-left"_s)->isClicked()) {
				xScroll -= 3;
			}
		} else {
			if (inBrowsing) {
				scrollIfNeeded();
				inBrowsing = false;
			}
			if (input->getMappedKey(u"cursor-down"_s)->isClicked()) {
				if (cursorY < questsTree.length - 1) {
					cursorY++;
					if (cursorX >= questsTree[cursorY].length) {
						cursorX = questsTree[cursorY].length - 1;
					}
					Sound::play(u"select"_s);
					scrollIfNeeded();
				}
			} else if (input->getMappedKey(u"cursor-up"_s)->isClicked()) {
				if (cursorY > 0) {
					cursorY--;
					if (cursorX >= questsTree[cursorY].length) {
						cursorX = questsTree[cursorY].length - 1;
					}
					Sound::play(u"select"_s);
					scrollIfNeeded();
				}
			} else if (input->getMappedKey(u"cursor-right"_s)->isClicked()) {
				if (cursorX < questsTree[cursorY].length - 1) {
					cursorX++;
					Sound::play(u"select"_s);
					scrollIfNeeded();
				}
			} else if (input->getMappedKey(u"cursor-left"_s)->isClicked()) {
				if (cursorX > 0) {
					cursorX--;
					Sound::play(u"select"_s);
					scrollIfNeeded();
				}
			} else if (input->getMappedKey(u"select"_s)->isClicked()) {
				Sound::play(u"confirm"_s);
				Game::setDisplay(new QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::QuestInformationDisplay(
					questsTree[cursorY][cursorX]));
			}
		}
	}
}

void QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::scrollIfNeeded() {
	if (xScroll > treeDimensions[cursorY][cursorX]->getLeft() - entryGap) {
		xScroll = treeDimensions[cursorY][cursorX]->getLeft() - entryGap;
	} else if (xScroll + rasterWidth < treeDimensions[cursorY][cursorX]->getRight() + entryGap) {
		xScroll = treeDimensions[cursorY][cursorX]->getRight() + entryGap - rasterWidth;
	}

	if (yScroll > treeDimensions[cursorY][cursorX]->getTop() - entryGap) {
		yScroll = treeDimensions[cursorY][cursorX]->getTop() - entryGap;
	} else if (yScroll + rasterHeight < treeDimensions[cursorY][cursorX]->getBottom() + entryGap) {
		yScroll = treeDimensions[cursorY][cursorX]->getBottom() + entryGap - rasterHeight;
	}
}

void QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::render(Screen* screen) {
	Display::render(screen);
	for (Menu* menu : menus) {
		menu->render(screen);
	}
	Arrays::fill(rasterPixels, Color::BLACK);
	renderRaster();
	// Border
	screen->drawRect(rasterX - 1, rasterY - 1, rasterWidth + 2, rasterHeight + 2, Color::WHITE);
	screen->render(rasterX, rasterY, 0, 0, rasterWidth, rasterHeight, image);
}

void QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::renderRaster() {
	if (questsTree.length == 0) {
		String text = Localization::getLocalized(u"minicraft.displays.quests.display.no_quest"_s, Array<Object*>());
		Font::draw(text, simulatedRasterScreen, xScroll + rasterWidth / 2 - Font::textWidth(text) / 2,
			yScroll + rasterHeight / 2 - Font::textHeight() / 2, Color::GRAY);
		return;
	}

	// Tree relations.
	for (int r = 0; r < questsTree.length; r++) {
		for (int c = 0; c < questsTree[r].length; c++) {
			Quest* quest = questsTree[r][c];
			Quest* parent = parents->get(quest);
			if (parent == nullptr) {
				continue;
			}
			Rectangle* rec = treeDimensions[r][c];
			Rectangle* parentRec = nullptr;
			int parentX = 0;
			int parentY = 0;
			for (int i = 0; i < treeDimensions.length; i++) {
				for (int j = 0; j < treeDimensions[i].length; j++) {
					if (questsTree[i][j] == parent) {
						parentRec = treeDimensions[i][j];
						parentX = j;
						parentY = i;
						break;
					}
				}
			}

			if (parentRec == nullptr) { // Unexpected.
				Logging::QUEST->warn(box(u"Unexpected situation: rectangle of parent quest not found."_s));
				continue;
			}

			// Parent is always higher than this.
			Point* p0 = parentRec->getCenter();
			Point* p1 = rec->getCenter();
			int x0 = p0->x;
			int x1 = p1->x;
			int y0 = p0->y;
			int y1 = p1->y;
			bool selected = c == cursorX && r == cursorY;
			bool parentSelected = parentX == cursorX && parentY == cursorY;
			int color = selected ? Color::CYAN : parentSelected ? Color::GREEN : Color::tint(Color::GRAY, -1, true);

			// Bresenham's line algorithm
			Rectangle* finalParentRec = parentRec;
			plotLine(x0, y0, x1, y1,
				lambda<IntPredicate>([=, this](int yy) -> bool { return yy >= finalParentRec->getBottom() && yy <= rec->getTop(); }),
				color);
		}
	}

	// Tree elements.
	for (int r = 0; r < questsTree.length; r++) {
		for (int c = 0; c < questsTree[r].length; c++) {
			Quest* quest = questsTree[r][c];
			Rectangle* rec = treeDimensions[r][c];
			int x = rec->getLeft();
			int y = rec->getTop();
			bool selected = c == cursorX && r == cursorY;
			Font::draw(Localization::getLocalized(quest->key, Array<Object*>()), simulatedRasterScreen, x + entryPadding, y + entryPadding,
				selected ? (quest->isCompleted() ? Color::tint(Color::GREEN, 1, true) : Color::WHITE) : Color::tint(Color::GRAY, 1, true));
			for (int i = 0; i < rec->getWidth(); i++) { // Border.
				for (int j = 0; j < rec->getHeight(); j++) {
					if (i == 0 || i == rec->getWidth() - 1 || j == 0 || j == rec->getHeight() - 1) {
						renderRasterPixel(x + i, y + j,
							selected ? (quest->isCompleted() ? Color::tint(Color::GREEN, -1, true) : Color::tint(Color::GRAY, 2, true))
									 : Color::GRAY);
					}
				}
			}
		}
	}
}

void QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::renderRasterPixel(int x, int y, int color) {
	x -= xScroll;
	y -= yScroll;
	if (x < 0 || x >= rasterWidth || y < 0 || y >= rasterHeight) {
		return;
	} // Out of bounds.
	rasterPixels[x + y * rasterWidth] = color;
}

void QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::plotLineLow(
	int x0, int y0, int x1, int y1, IntPredicate* yRange, int color) {
	int dx = x1 - x0;
	int dy = y1 - y0;
	int yi = 1;
	if (dy < 0) {
		yi = -1;
		dy = -dy;
	}
	int D = (2 * dy) - dx;
	int y = y0;

	for (int x = x0; x <= x1; x++) {
		if (yRange->test(y)) {
			renderRasterPixel(x, y, color);
		}
		if (D > 0) {
			y = y + yi;
			D = D + (2 * (dy - dx));
		} else {
			D = D + 2 * dy;
		}
	}
}

void QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::plotLineHigh(
	int x0, int y0, int x1, int y1, IntPredicate* yRange, int color) {
	int dx = x1 - x0;
	int dy = y1 - y0;
	int xi = 1;
	if (dx < 0) {
		xi = -1;
		dx = -dx;
	}
	int D = (2 * dx) - dy;
	int x = x0;

	for (int y = y0; y <= y1; y++) {
		if (yRange->test(y)) {
			renderRasterPixel(x, y, color);
		}
		if (D > 0) {
			x = x + xi;
			D = D + (2 * (dx - dy));
		} else {
			D = D + 2 * dx;
		}
	}
}

void QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::plotLine(
	int x0, int y0, int x1, int y1, IntPredicate* yRange, int color) {
	if (Math::abs(y1 - y0) < Math::abs(x1 - x0)) {
		if (x0 > x1) {
			plotLineLow(x1, y1, x0, y0, yRange, color);
		} else {
			plotLineLow(x0, y0, x1, y1, yRange, color);
		}
	} else {
		if (y0 > y1) {
			plotLineHigh(x1, y1, x0, y0, yRange, color);
		} else {
			plotLineHigh(x0, y0, x1, y1, yRange, color);
		}
	}
}

QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::QuestInformationDisplay::QuestInformationDisplay(Quest* quest)
	: Display(false, true) {
	String state = quest->isCompleted()  ? u"minicraft.displays.quests.quest_info.display.status.completed"_s
				   : quest->isUnlocked() ? u"minicraft.displays.quests.quest_info.display.status.unlocked"_s
										 : u"minicraft.displays.quests.quest_info.display.status.locked"_s;
	int color = quest->isCompleted() ? Color::GREEN : quest->isUnlocked() ? Color::WHITE : Color::GRAY;
	menus = Array<Menu*> {
		(new Menu::Builder(true, 1, RelPos::CENTER, Array<ListEntry*>()))
			->setPositioning(new Point(Screen::w / 2, 5), RelPos::BOTTOM)
			->setEntries(Array<ListEntry*> {new StringEntry(quest->getSeries()->key),
				new StringEntry(Localization::getLocalized(quest->key, Array<Object*>()) + u": "_s
									+ Localization::getLocalized(state, Array<Object*>()),
					color, false),
				new StringEntry(quest->shouldAllCriteriaBeCompleted()
									? Localization::getLocalized(u"minicraft.displays.quests.quest_info.display.progress"_s,
										  Array<Object*> {box(quest->getNumCriteriaCompleted()), box(quest->getTotalNumCriteria())})
									: Localization::getLocalized(
										  u"minicraft.displays.quests.quest_info.display.progress_uncompleted"_s, Array<Object*>()),
					Color::WHITE, false)})
			->setSelectable(false)
			->createMenu(),
		(new Menu::Builder(true, 2, RelPos::CENTER, arrayCast<ListEntry*>(StringEntry::useLines(Array<String> {quest->description}))))
			->setPositioning(new Point(Screen::w / 2, 52), RelPos::BOTTOM)
			->setSelectable(false)
			->createMenu()};
}

QuestsDisplay::CustomSelectEntry::CustomSelectEntry(
	QuestsDisplay* outer, bool isCompleted, bool isUnlocked, String text, Action* onSelect, bool localize)
	: SelectEntry(text, onSelect, localize), outer(outer), isCompleted(isCompleted), isUnlocked(isUnlocked) {}

int QuestsDisplay::CustomSelectEntry::getColor(bool isSelected) {
	return isCompleted ? Color::GREEN : isUnlocked ? Color::WHITE : Color::GRAY;
}

QuestsDisplay::CustomScreen::CustomScreen(QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay* outer, platform::Image* image)
	: Screen(image), outer(outer) {}

void QuestsDisplay::CustomScreen::render(
	int xp, int yp, int xt, int yt, int bits, MinicraftImage* sheet, int whiteTint, bool fullbright, int color) {
	if (sheet == nullptr) {
		return;
	} // Verifying that sheet is not null.
	// Ignoring mirror.
	// Validation check
	if (xt * 8 + yt * 8 * sheet->width + 7 + 7 * sheet->width >= sheet->pixels.length) {
		sheet = Renderer::spriteLinker->missingSheet(SpriteLinker::SpriteType::Item);
		xt = 0;
		yt = 0;
	}

	int xTile = xt; // Gets x position of the spritesheet "tile"
	int yTile = yt; // Gets y position
	int toffs =
		xTile * 8
		+ yTile * 8
			  * sheet
					->width; // Gets the offset of the sprite into the spritesheet pixel array, the 8's represent the size of the box. (8 by 8 pixel sprite boxes)

	// THIS LOOPS FOR EVERY PIXEL
	for (int y = 0; y < 8; y++) {     // Loops 8 times (because of the height of the tile)
		for (int x = 0; x < 8; x++) { // Loops 8 times (because of the width of the tile)
			int col =
				sheet->pixels[toffs + x + y * sheet->width]; // Gets the color of the current pixel from the value stored in the sheet.
			bool isTransparent = (col >> 24 == 0);
			if (!isTransparent) {
				if (whiteTint != -1 && col == 0x1FFFFFF) {
					// If this is white, write the whiteTint over it
					outer->renderRasterPixel(x + xp, y + yp, whiteTint & 0xFFFFFF);
				} else {
					// Inserts the colors into the image
					if (fullbright) {
						outer->renderRasterPixel(x + xp, y + yp, Color::WHITE);
					} else {
						if (color != 0) {
							outer->renderRasterPixel(x + xp, y + yp, color);
						} else {
							outer->renderRasterPixel(x + xp, y + yp, col & 0xFFFFFF);
						}
					}
				}
			}
		}
	}
}

} // namespace minicraft
