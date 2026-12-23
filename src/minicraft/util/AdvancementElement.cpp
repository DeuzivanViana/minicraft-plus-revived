#include "minicraft/util/AdvancementElement.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

HashSet<AdvancementElement*>* AdvancementElement::recipeUnlockingElements = nullptr;

void AdvancementElement::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Load::initClass();
	AdvancementElement::AdvancementTrigger::initClass();
	AdvancementElement::AdvancementTrigger::ImpossibleTrigger::initClass();
	Items::initClass();
	Logging::initClass();
	SpriteLinker::SpriteType::initClass();
	Renderer::initClass();

	try {
		recipeUnlockingElements = loadAdvancementFile(u"/resources/recipes.json"_s, false);
	} catch (IOException* e) {
		(void)e;
		throw new RuntimeException(e);
	}
}

HashSet<AdvancementElement*>* AdvancementElement::loadAdvancementFile(String filename, bool displayable) {
	HashSet<AdvancementElement*>* elements = new HashSet<AdvancementElement*>();
	JSONObject* json = new JSONObject(String::join(u""_s, Load::loadFile(filename)));
	for (String key : *json->keySet()) {
		loadAdvancementElement(elements, key, json->getJSONObject(key), displayable);
	}

	return elements;
}

void AdvancementElement::loadAdvancementElement(
	Collection<AdvancementElement*>* elements, String criterionName, JSONObject* json, bool displayable) {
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
		for (String key : *unlockingCriteriaJson->keySet()) {
			JSONObject* criterion = unlockingCriteriaJson->getJSONObject(key);
			unlockingCriteria->put(key,
				new AdvancementElement::ElementCriterion(criterion->getString(u"trigger"_s), criterion->getJSONObject(u"conditions"_s)));
		}
	}

	HashSet<HashSet<String>*>* unlockingRequirements = new HashSet<HashSet<String>*>();
	JSONArray* unlockingRequirementsJson = json->optJSONArray(u"unlocking_requirements"_s);
	if (unlockingRequirementsJson != nullptr) {
		for (int i = 0; i < unlockingRequirementsJson->length(); i++) {
			HashSet<String>* req = new HashSet<String>();
			JSONArray* reqJson = unlockingRequirementsJson->getJSONArray(i);
			for (int j = 0; j < reqJson->length(); j++) {
				req->add(reqJson->getString(j));
			}
			unlockingRequirements->add(req);
		}
	}

	AdvancementElement::ElementRewards* rewards = loadRewards(json->optJSONObject(u"rewards"_s));
	elements->add(new AdvancementElement(criterionName, displayable ? json->getString(u"description"_s) : (String) nullptr, criteria,
		rewards, requirements, unlockingCriteria, unlockingRequirements));
}

AdvancementElement::ElementRewards* AdvancementElement::loadRewards(JSONObject* json) {
	ArrayList<Item*>* items = new ArrayList<Item*>();
	ArrayList<Recipe*>* recipes = new ArrayList<Recipe*>();
	if (json != nullptr) {
		JSONArray* itemsJson = json->optJSONArray(u"items"_s);
		if (itemsJson != nullptr) {
			for (int i = 0; i < itemsJson->length(); i++) {
				items->add(Items::get(itemsJson->getString(i)));
			}
		}

		JSONObject* recipesJson = json->optJSONObject(u"recipes"_s);
		if (recipesJson != nullptr) {
			for (String product : *recipesJson->keySet()) {
				JSONArray* costsJson = recipesJson->getJSONArray(product);
				Array<String> costs = newArray<String>(costsJson->length());
				for (int j = 0; j < costsJson->length(); j++) {
					costs[j] = costsJson->getString(j);
				}

				recipes->add(new Recipe(product, costs));
			}
		}
	}

	return new AdvancementElement::ElementRewards(items, recipes);
}

void AdvancementElement::resetRecipeUnlockingElements() {
	recipeUnlockingElements->forEach(lambda<Consumer<AdvancementElement*>>([=](AdvancementElement* arg) { arg->reset(); }));
}

void AdvancementElement::loadRecipeUnlockingElements(JSONObject* json) {
	resetRecipeUnlockingElements();
	for (String k : *json->keySet()) {
		recipeUnlockingElements->stream()
			->filter(lambda<Predicate<AdvancementElement*>>([=](AdvancementElement* e) -> bool { return e->key.equals(k); }))
			->findFirst()
			->ifPresent(lambda<Consumer<AdvancementElement*>>([=](AdvancementElement* element) { element->load(json->getJSONObject(k)); }));
	}
}

void AdvancementElement::saveRecipeUnlockingElements(JSONObject* json) {
	recipeUnlockingElements->forEach(lambda<Consumer<AdvancementElement*>>([=](AdvancementElement* element) { element->save(json); }));
}

AdvancementElement::AdvancementElement(String key, String description, Map<String, AdvancementElement::ElementCriterion*>* criteria,
	AdvancementElement::ElementRewards* rewards, Set<HashSet<String>*>* requirements,
	Map<String, AdvancementElement::ElementCriterion*>* unlockingCriteria, Set<HashSet<String>*>* unlockingRequirements) {
	this->criteria = new HashMap<String, AdvancementElement::ElementCriterion*>();
	this->requirements = new HashSet<HashSet<String>*>();
	this->unlockingCriteria = new HashMap<String, AdvancementElement::ElementCriterion*>();
	this->unlockingRequirements = new HashSet<HashSet<String>*>();
	this->key = key;
	this->description = description;
	this->criteria->putAll(criteria);
	this->criteria->forEach(lambda<BiConsumer<String, AdvancementElement::ElementCriterion*>>(
		[=, this](String k, AdvancementElement::ElementCriterion* criterion) { criterion->element = this; }));
	this->rewards = rewards;
	this->requirements->addAll(requirements);
	this->unlockingCriteria->putAll(unlockingCriteria);
	this->unlockingCriteria->forEach(lambda<BiConsumer<String, AdvancementElement::ElementCriterion*>>(
		[=, this](String k, AdvancementElement::ElementCriterion* criterion) { criterion->element = this; }));
	this->unlockingRequirements->addAll(unlockingRequirements);
}

AdvancementElement::ElementRewards* AdvancementElement::getRewards() {
	return rewards;
}

void AdvancementElement::markAsCompleted(bool inLoad) {
	if (!completed) {
		completed = true;
		if (!inLoad) {
			update();
		}
	}
}

bool AdvancementElement::checkIsUnlocked() {
	if (unlocked) {
		return true;
	}
	return isUnlockable();
}

void AdvancementElement::registerUnlockingCriteria() {
	unlockingCriteria->values()->forEach(
		lambda<Consumer<AdvancementElement::ElementCriterion*>>([=, this](AdvancementElement::ElementCriterion* criterion) {
			if (criterion->completionTime == nullptr) {
				criterion->registerCriterion();
			}
		}));
}

void AdvancementElement::registerCriteria() {
	criteria->values()->forEach(
		lambda<Consumer<AdvancementElement::ElementCriterion*>>([=, this](AdvancementElement::ElementCriterion* criterion) {
			if (criterion->completionTime == nullptr) {
				criterion->registerCriterion();
			}
		}));
}

void AdvancementElement::deregisterCriteria() {
	criteria->values()->forEach(lambda<Consumer<AdvancementElement::ElementCriterion*>>(
		[=, this](AdvancementElement::ElementCriterion* criterion) { criterion->trigger->registeredCriteria->removeElement(criterion); }));
}

bool AdvancementElement::isCompleted() {
	return completed;
}

bool AdvancementElement::isUnlocked() {
	return unlocked;
}

bool AdvancementElement::isDisplayableAtStatus() {
	return unlocked && !completed;
}

int AdvancementElement::getNumCriteriaCompleted() {
	return (int)criteria->values()
		->stream()
		->filter(lambda<Predicate<AdvancementElement::ElementCriterion*>>(
			[=, this](AdvancementElement::ElementCriterion* arg) -> bool { return arg->isCompleted(); }))
		->count();
}

int AdvancementElement::getTotalNumCriteria() {
	return criteria->size();
}

bool AdvancementElement::shouldAllCriteriaBeCompleted() {
	return requirements->isEmpty();
}

bool AdvancementElement::isUnlockable() {
	if (unlocked) {
		return true;
	}
	return (unlockingRequirements->isEmpty()
			   && unlockingCriteria->values()->stream()->allMatch(lambda<Predicate<AdvancementElement::ElementCriterion*>>(
				   [=, this](AdvancementElement::ElementCriterion* criterion) -> bool { return criterion->completionTime != nullptr; })))
		   || (!unlockingRequirements->isEmpty()
			   && unlockingRequirements->stream()->allMatch(
				   lambda<Predicate<HashSet<String>*>>([=, this](HashSet<String>* sublist) -> bool {
					   return sublist->stream()->anyMatch(lambda<Predicate<String>>([=, this](String k) -> bool {
						   AdvancementElement::ElementCriterion* criterion = criteria->get(k);
						   return criterion != nullptr && criterion->completionTime != nullptr;
					   }));
				   })));
}

bool AdvancementElement::checkIsCompleted() {
	return (requirements->isEmpty()
			   && criteria->values()->stream()->allMatch(lambda<Predicate<AdvancementElement::ElementCriterion*>>(
				   [=, this](AdvancementElement::ElementCriterion* criterion) -> bool { return criterion->completionTime != nullptr; })))
		   || (!requirements->isEmpty()
			   && requirements->stream()->allMatch(lambda<Predicate<HashSet<String>*>>([=, this](HashSet<String>* sublist) -> bool {
					  return sublist->stream()->anyMatch(lambda<Predicate<String>>([=, this](String k) -> bool {
						  AdvancementElement::ElementCriterion* criterion = criteria->get(k);
						  return criterion != nullptr && criterion->completionTime != nullptr;
					  }));
				  })));
}

void AdvancementElement::update() {
	registerUnlockingCriteria();

	if (!unlocked) {
		unlocked = checkIsUnlocked();
	}

	if (unlocked) {
		registerCriteria();
	}
	if (!completed && unlocked) {
		if (checkIsCompleted()) {
			markAsCompleted(true); // To not call #update() again.
			sendRewards();
		}
	}
}

void AdvancementElement::sendRewards() {
	if (rewards != nullptr) {
		ArrayList<Item*>* items = rewards->getItems();
		if (items->size() > 0) {
			Chest* chest = new Chest(u"Rewards"_s);
			chest->x = Game::player->x;
			chest->y = Game::player->y;
			for (Item* item : *items) {
				chest->getInventory()->add(item);
			}
			Game::levels[Game::currentLevel]->add(chest);
		}

		ArrayList<Recipe*>* recipes = rewards->getRecipe();
		if (recipes->size() > 0) {
			recipes->forEach(lambda<Consumer<Recipe*>>([=, this](Recipe* arg) { CraftingDisplay::unlockRecipe(arg); }));
		}
	}
}

void AdvancementElement::reset() {
	reset(true);
}

void AdvancementElement::reset(bool update) {
	completed = false;
	unlocked = false;
	criteria->values()->forEach(
		lambda<Consumer<AdvancementElement::ElementCriterion*>>([=, this](AdvancementElement::ElementCriterion* arg) { arg->reset(); }));
	if (update) {
		this->update();
	}
}

void AdvancementElement::load(JSONObject* json) {
	reset(false);
	completed = json->optBoolean(u"done"_s);
	unlocked = json->optBoolean(u"unlocked"_s);
	JSONObject* criteriaJson = json->optJSONObject(u"criteria"_s);
	if (criteriaJson != nullptr) {
		for (String k : *criteriaJson->keySet()) {
			AdvancementElement::ElementCriterion* criterion = criteria->get(k);
			if (criterion != nullptr) {
				criterion->markAsCompleted(true, LocalDateTime::parse(criteriaJson->getString(k)));
			}
		}
	}

	JSONObject* unlockingCriteriaJson = json->optJSONObject(u"unlockingCriteria"_s);
	if (unlockingCriteriaJson != nullptr) {
		for (String k : *unlockingCriteriaJson->keySet()) {
			AdvancementElement::ElementCriterion* criterion = unlockingCriteria->get(k);
			if (criterion != nullptr) {
				criterion->markAsCompleted(true, LocalDateTime::parse(unlockingCriteriaJson->getString(k)));
			}
		}
	}

	update();
}

void AdvancementElement::save(JSONObject* json) {
	JSONObject* elementJson = new JSONObject();
	JSONObject* criteriaJson = new JSONObject();
	criteria->forEach(lambda<BiConsumer<String, AdvancementElement::ElementCriterion*>>(
		[=, this](String k, AdvancementElement::ElementCriterion* criterion) {
			if (criterion->completionTime != nullptr) {
				criteriaJson->put(k, box(criterion->completionTime->toString()));
			}
		}));
	if (!criteriaJson->isEmpty()) {
		elementJson->put(u"criteria"_s, criteriaJson);
		elementJson->put(u"done"_s, completed);
	}

	JSONObject* unlockingCriteriaJson = new JSONObject();
	unlockingCriteria->forEach(lambda<BiConsumer<String, AdvancementElement::ElementCriterion*>>(
		[=, this](String k, AdvancementElement::ElementCriterion* criterion) {
			if (criterion->completionTime != nullptr) {
				unlockingCriteriaJson->put(k, box(criterion->completionTime->toString()));
			}
		}));
	if (!unlockingCriteriaJson->isEmpty()) {
		elementJson->put(u"unlockingCriteria"_s, unlockingCriteriaJson);
		elementJson->put(u"unlocked"_s, unlocked);
	}

	if (!elementJson->isEmpty()) {
		json->put(key, elementJson);
	}
}

AdvancementElement::ElementCriterion::ElementCriterion(String trigger, JSONObject* conditions) {
	this->trigger = AdvancementElement::AdvancementTrigger::getTrigger(trigger);
	this->conditions = this->trigger->conditions->createCriterionConditions(conditions);
}

void AdvancementElement::ElementCriterion::registerCriterion() {
	if (completionTime == nullptr) {
		this->trigger->register_(this);
	}
}

bool AdvancementElement::ElementCriterion::isCompleted() {
	return completionTime != nullptr;
}

LocalDateTime* AdvancementElement::ElementCriterion::getCompletionTime() {
	return completionTime;
}

void AdvancementElement::ElementCriterion::markAsCompleted(bool inLoad, LocalDateTime* completionTime) {
	if (this->completionTime == nullptr) {
		trigger->registeredCriteria->removeElement(this);
		this->completionTime = completionTime == nullptr ? LocalDateTime::now() : completionTime;
		if (!inLoad && element != nullptr) {
			element->update();
		}
	}
}

void AdvancementElement::ElementCriterion::reset() {
	completionTime = nullptr;
}

AdvancementElement::ElementRewards::ElementRewards(ArrayList<Item*>* items, ArrayList<Recipe*>* recipes) {
	this->items = items;
	this->recipes = recipes;
}

ArrayList<Item*>* AdvancementElement::ElementRewards::getItems() {
	return new ArrayList<Item*>(items);
}

ArrayList<Recipe*>* AdvancementElement::ElementRewards::getRecipe() {
	return new ArrayList<Recipe*>(recipes);
}

Set<AdvancementElement::ElementCriterion*>* AdvancementElement::AdvancementTrigger::pendingCompletedCriteria = nullptr;
ExecutorService* AdvancementElement::AdvancementTrigger::executorService = nullptr;
HashMap<String, AdvancementElement::AdvancementTrigger*>* AdvancementElement::AdvancementTrigger::triggers = nullptr;

void AdvancementElement::AdvancementTrigger::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	AdvancementElement::AdvancementTrigger::ImpossibleTrigger::initClass();
	AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::initClass();
	AdvancementElement::AdvancementTrigger::PlacedTileTrigger::initClass();
	AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::initClass();

	pendingCompletedCriteria = ConcurrentHashMap::newKeySet<AdvancementElement::ElementCriterion*>();
	executorService = Executors::newCachedThreadPool();
	triggers = new HashMap<String, AdvancementElement::AdvancementTrigger*>();

	triggers->put(u"impossible"_s, AdvancementElement::AdvancementTrigger::ImpossibleTrigger::INSTANCE);
	triggers->put(u"inventory_changed"_s, AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::INSTANCE);
	triggers->put(u"placed_tile"_s, AdvancementElement::AdvancementTrigger::PlacedTileTrigger::INSTANCE);

	triggers->put(u"item_used_on_tile"_s, AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE);
}

void AdvancementElement::AdvancementTrigger::tick() {
	for (Iterator<AdvancementElement::ElementCriterion*>* it = pendingCompletedCriteria->iterator(); it->hasNext();) {
		AdvancementElement::ElementCriterion* criterion = it->next();
		criterion->markAsCompleted(false, nullptr);
		it->remove(); // Action done.
	}
}

AdvancementElement::AdvancementTrigger::AdvancementTrigger(
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler* conditions) {
	registeredCriteria = new HashSet<AdvancementElement::ElementCriterion*>();
	this->conditions = conditions;
}

AdvancementElement::AdvancementTrigger* AdvancementElement::AdvancementTrigger::getTrigger(String key) {
	return triggers->getOrDefault(key, AdvancementElement::AdvancementTrigger::ImpossibleTrigger::INSTANCE);
}

void AdvancementElement::AdvancementTrigger::register_(AdvancementElement::ElementCriterion* criterion) {
	registeredCriteria->add(criterion);
}

bool AdvancementElement::AdvancementTrigger::singleThreadNeeded() {
	return true;
}

void AdvancementElement::AdvancementTrigger::trigger(
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions) {
	if (!singleThreadNeeded()) {
		executorService->submit(lambda<Runnable>([=, this]() { trigger0(conditions); }));
	} else {
		trigger0(conditions);
	}
}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler* AdvancementElement::AdvancementTrigger::getConditions() {
	return conditions;
}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditionHandler() {}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
	AdvancementCriterionConditions() {}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::Rangeable(
	Object* min, Object* max) {
	this->min = min;
	this->max = max;
}

bool AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::isAbsent(
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* rangeable) {
	if (rangeable == nullptr) {
		return true;
	}
	return rangeable->min == nullptr && rangeable->max == nullptr;
}

bool AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::inRange(
	Object* value) {
	if (min == nullptr && max == nullptr) {
		return true;
	} // The range is not ranged.
	if (min == nullptr) {
		return compareObjects(max, value) >= 0;
	}
	if (max == nullptr) {
		return compareObjects(min, value) <= 0;
	}
	return compareObjects(max, value) >= 0 && compareObjects(min, value) <= 0;
}

String AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::toString() {
	return isAbsent(this)   ? u"<unspecified range>"_s
		   : min == nullptr ? u"max: "_s + max
		   : max == nullptr ? u"min: "_s + min
							: String::format(u"min: %s;max: %s"_s, Array<Object*> {min, max});
}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions::ItemConditions(
	Set<String>* items,
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* count,
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* durability) {
	this->items = new HashSet<String>();
	this->items->addAll(items);
	this->count = count;
	this->durability = durability;
}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*
AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions::getFromJson(
	JSONObject* json) {
	if (json == nullptr) {
		return nullptr;
	}
	HashSet<String>* items = new HashSet<String>();
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* count = nullptr;
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* durability =
		nullptr;
	JSONArray* itemItemsJson = json->optJSONArray(u"items"_s);
	if (itemItemsJson != nullptr) {
		for (int j = 0; j < itemItemsJson->length(); j++) {
			items->add(itemItemsJson->getString(j));
		}
	}

	if (json->has(u"count"_s)) {
		try {
			int val = json->getInt(u"count"_s);
			count =
				new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable(
					box(val), box(val));
		} catch (JSONException* e) {
			(void)e; // Not an integer.
			JSONObject* val = json->getJSONObject(u"count"_s);
			count =
				new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable(
					box(val->has(u"min"_s) ? (Integer)Integer(val->getInt(u"min"_s)) : (Integer) nullptr),
					box(val->has(u"max"_s) ? (Integer)Integer(val->getInt(u"max"_s)) : (Integer) nullptr));
		}
	}

	if (json->has(u"durability"_s)) {
		try {
			int val = json->getInt(u"durability"_s);
			durability =
				new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable(
					box(val), box(val));
		} catch (JSONException* e) {
			(void)e; // Not an integer.
			JSONObject* val = json->getJSONObject(u"durability"_s);
			durability =
				new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable(
					box(val->has(u"min"_s) ? (Integer)Integer(val->getInt(u"min"_s)) : (Integer) nullptr),
					box(val->has(u"max"_s) ? (Integer)Integer(val->getInt(u"max"_s)) : (Integer) nullptr));
		}
	}

	return new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions(
		items, count, durability);
}

bool AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions::matches(
	Item* item) {
	if (!AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::isAbsent(
			count)) {
		if (!count->inRange(box(instanceOf<StackableItem>(item) ? cast<StackableItem>(item)->count : 1))) {
			return false;
		}
	}
	if (!AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::isAbsent(
			durability)
		&& instanceOf<ToolItem>(item)) {
		if (!durability->inRange(box(cast<ToolItem>(item)->dur))) {
			return false;
		}
	}
	return items->isEmpty()
		   || items->stream()->anyMatch(
			   lambda<Predicate<String>>([=, this](String s) -> bool { return s.equalsIgnoreCase(item->getName()); }));
}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions::
	LocationConditions(Set<String>* tiles, Integer level, Integer data,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* x,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* y) {
	this->tiles = new HashSet<String>();
	this->tiles->addAll(tiles);
	this->level = level;
	this->data = data;
	this->x = x;
	this->y = y;
}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions*
AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions::getFromJson(
	JSONObject* json) {
	if (json == nullptr) {
		return nullptr;
	}
	HashSet<String>* tiles = new HashSet<String>();
	Integer level = nullptr;
	Integer data = nullptr;
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* x = nullptr;
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* y = nullptr;
	JSONObject* tileJson = json->optJSONObject(u"tile"_s);
	if (tileJson != nullptr) {
		JSONArray* tilesJson = tileJson->optJSONArray(u"tiles"_s);
		if (tilesJson != nullptr) {
			for (int j = 0; j < tilesJson->length(); j++) {
				tiles->add(tilesJson->getString(j));
			}
		}

		try {
			data = Integer(tileJson->getInt(u"data"_s));
		} catch (JSONException* ignored) {
			(void)ignored;
		}
	}

	try {
		level = Integer(json->getInt(u"level"_s));
	} catch (JSONException* ignored) {
		(void)ignored;
	}

	JSONObject* positionJson = json->optJSONObject(u"position"_s);
	if (json->has(u"x"_s)) {
		try {
			double val = positionJson->getDouble(u"x"_s);
			x = new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable(
				box(val), box(val));
		} catch (JSONException* e) {
			(void)e; // Not an integer.
			JSONObject* val = positionJson->getJSONObject(u"x"_s);
			x = new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable(
				box(val->has(u"min"_s) ? (Double)Double(val->getDouble(u"min"_s)) : (Double) nullptr),
				box(val->has(u"max"_s) ? (Double)Double(val->getDouble(u"max"_s)) : (Double) nullptr));
		}
	}

	if (json->has(u"y"_s)) {
		try {
			double val = positionJson->getDouble(u"y"_s);
			y = new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable(
				box(val), box(val));
		} catch (JSONException* e) {
			(void)e; // Not an integer.
			JSONObject* val = positionJson->getJSONObject(u"y"_s);
			y = new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable(
				box(val->has(u"min"_s) ? (Double)Double(val->getDouble(u"min"_s)) : (Double) nullptr),
				box(val->has(u"max"_s) ? (Double)Double(val->getDouble(u"max"_s)) : (Double) nullptr));
		}
	}

	return new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
		LocationConditions(tiles, level, data, x, y);
}

bool AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions::
	matches(Tile* tile, int data, int x, int y, int level) {
	if (this->level != nullptr && !this->level.equals(Integer(level))) {
		return false;
	}
	if (this->data != nullptr && !this->data.equals(Integer(data))) {
		return false;
	}
	if (!AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::isAbsent(
			this->x)) {
		if (!this->x->inRange(box((double)x))) {
			return false;
		}
	}
	if (!AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::isAbsent(
			this->y)) {
		if (!this->y->inRange(box((double)y))) {
			return false;
		}
	}
	return tiles->isEmpty()
		   || tiles->stream()->anyMatch(lambda<Predicate<String>>([=, this](String s) -> bool { return s.equalsIgnoreCase(tile->name); }));
}

AdvancementElement::AdvancementTrigger::ImpossibleTrigger* AdvancementElement::AdvancementTrigger::ImpossibleTrigger::INSTANCE = nullptr;

void AdvancementElement::AdvancementTrigger::ImpossibleTrigger::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	AdvancementElement::AdvancementTrigger::initClass();

	INSTANCE = new AdvancementElement::AdvancementTrigger::ImpossibleTrigger();
}

AdvancementElement::AdvancementTrigger::ImpossibleTrigger::ImpossibleTrigger()
	: AdvancementElement::AdvancementTrigger(
		  new AdvancementElement::AdvancementTrigger::ImpossibleTrigger::ImpossibleTriggerConditionHandler()) {}

void AdvancementElement::AdvancementTrigger::ImpossibleTrigger::register_(AdvancementElement::ElementCriterion* criterion) {}

void AdvancementElement::AdvancementTrigger::ImpossibleTrigger::trigger0(
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions) {}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions*
AdvancementElement::AdvancementTrigger::ImpossibleTrigger::ImpossibleTriggerConditionHandler::createCriterionConditions(JSONObject* json) {
	return new CustomAdvancementCriterionConditions(this); // Empty.
}

AdvancementElement::AdvancementTrigger::InventoryChangedTrigger* AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::INSTANCE =
	nullptr;

void AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	AdvancementElement::AdvancementTrigger::initClass();

	INSTANCE = new AdvancementElement::AdvancementTrigger::InventoryChangedTrigger();
}

AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTrigger()
	: AdvancementElement::AdvancementTrigger(
		  new AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler()) {}

void AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::trigger0(
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions) {
	if (instanceOf<AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::
				InventoryChangedTriggerConditions>(conditions)) {
		ArrayList<Item*>* items = cast<AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::
				InventoryChangedTriggerConditionHandler::InventoryChangedTriggerConditions>(conditions)
									  ->items;
		int maxSlots = cast<AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::
				InventoryChangedTriggerConditions>(conditions)
						   ->maxSlots;
		for (AdvancementElement::ElementCriterion* criterion : *(new HashSet<AdvancementElement::ElementCriterion*>(registeredCriteria))) {
			if (instanceOf<AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::
						InventoryChangedCriterionConditions>(criterion->conditions)) {
				AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::
					InventoryChangedCriterionConditions* criterionConditions =
						cast<AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::
								InventoryChangedCriterionConditions>(criterion->conditions);
				if (!AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::
						isAbsent(criterionConditions->slotsEmpty)) {
					if (!criterionConditions->slotsEmpty->inRange(box(maxSlots - items->size()))) {
						continue;
					}
				}
				if (!AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::
						isAbsent(criterionConditions->slotsFull)) {
					if (!criterionConditions->slotsFull->inRange(box((int)items->stream()
								->filter(lambda<Predicate<Item*>>([=, this](Item* i) -> bool {
									return !(instanceOf<StackableItem>(i))
										   || cast<StackableItem>(i)->count >= cast<StackableItem>(i)->maxCount;
								}))
								->count()))) {
						continue;
					}
				}
				if (!AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable::
						isAbsent(criterionConditions->slotsOccupied)) {
					if (!criterionConditions->slotsOccupied->inRange(box(items->size()))) {
						continue;
					}
				}
				if (!criterionConditions->items->isEmpty() && !isConditionalMatched(items, criterionConditions->items)) {
					continue;
				}
				pendingCompletedCriteria->add(criterion); // All conditions passed.
			}
		}
	}
}

bool AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::isConditionalMatched(ArrayList<Item*>* items,
	HashSet<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>*
		itemConditions) {
	Set<HashMap<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*,
		String>*>* combinations =
		new HashSet<HashMap<
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*,
			String>*>();
	List<List<String>*>* combinationsOutput = new ArrayList<List<String>*>();
	List<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>*
		conditionsList = new ArrayList<
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>();
	List<List<String>*>* itemStringCombinations = new ArrayList<List<String>*>();
	itemConditions->forEach(lambda<Consumer<
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>>(
		[=](AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions* c) {
			if (!c->items->isEmpty()) {
				conditionsList->add(c);
				itemStringCombinations->add(new ArrayList<String>(c->items));
			}
		}));
	if (!conditionsList->isEmpty()) {
		getCombinations(combinationsOutput, itemStringCombinations);
	}
	for (List<String>* c : *combinationsOutput) {
		HashMap<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*,
			String>* cOut =
			new HashMap<
				AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*,
				String>();
		for (int i = 0; i < conditionsList->size(); i++) {
			cOut->put(conditionsList->get(i), c->get(i));
		}
		combinations->add(cOut);
	}

	if (combinations->isEmpty()) {
		return allMatch(items,
			new HashSet<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
					ItemConditions*>(itemConditions),
			new HashMap<
				AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*,
				String>());
	} else {
		for (HashMap<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
						 ItemConditions*,
				 String>* c : *combinations) {
			if (allMatch(items,
					new HashSet<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
							ItemConditions*>(itemConditions),
					c)) {
				return true;
			}
		}
		return false;
	}
}

bool AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::isMatched(Item* item,
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*
		itemConditions,
	String selectedItem) {
	if (!itemConditions->matches(item)) {
		return false;
	}
	return selectedItem == nullptr || item->getName().equalsIgnoreCase(selectedItem);
}

bool AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::allMatch(Collection<Item*>* source,
	Collection<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>*
		target,
	HashMap<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*,
		String>* selectedItems) {
	for (Item* e : *source) {
		target->removeIf(lambda<Predicate<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::
					AdvancementCriterionConditions::ItemConditions*>>(
			[=](AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*
					conditions1) -> bool { return isMatched(e, conditions1, selectedItems->get(conditions1)); }));
		if (target->isEmpty()) {
			return true;
		}
	}

	return target->size() == 0;
}

void AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::getCombinations(
	List<List<String>*>* output, List<List<String>*>* matcher) {
	List<List<Integer>*>* indices = new ArrayList<List<Integer>*>();
	List<Integer>* elementSizes = new ArrayList<Integer>();
	matcher->forEach(lambda<Consumer<List<String>*>>([=](List<String>* m) { elementSizes->add(Integer(m->size())); }));
	helper(indices, elementSizes, nullptr, 0);
	for (List<Integer>* ints : *indices) {
		List<String>* matcher1 = new ArrayList<String>();
		for (int i = 0; i < ints->size(); i++) {
			matcher1->add(matcher->get(i)->get(ints->get(i)));
		}
		output->add(matcher1);
	}
}

void AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::helper(
	List<List<Integer>*>* output, List<Integer>* elementSizes, ArrayList<Integer>* buffer, int index) {
	for (int i = 0; i < elementSizes->get(index); i++) {
		if (buffer == nullptr) {
			buffer = new ArrayList<Integer>(Arrays::asList<Integer>(newArray<Integer>(elementSizes->size())));
		}
		buffer->set(index, Integer(i));
		if (index < elementSizes->size() - 1) {
			helper(output, elementSizes, buffer, index + 1);
		} else {
			output->add(new ArrayList<Integer>(buffer));
		}
	}
}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions*
AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::createCriterionConditions(
	JSONObject* json) {
	HashSet<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>*
		items = new HashSet<
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>();
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* slotsEmpty =
		nullptr;
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* slotsFull =
		nullptr;
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* slotsOccupied =
		nullptr;
	JSONArray* itemsJson = json->optJSONArray(u"items"_s);
	if (itemsJson != nullptr) {
		for (int i = 0; i < itemsJson->length(); i++) {
			items->add(AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
					ItemConditions::getFromJson(itemsJson->getJSONObject(i)));
		}
	}

	JSONObject* slotsJson = json->optJSONObject(u"slots"_s);
	if (slotsJson != nullptr) {
		if (slotsJson->has(u"empty"_s)) {
			try {
				int val = slotsJson->getInt(u"empty"_s);
				slotsEmpty = new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::
					AdvancementCriterionConditions::Rangeable(box(val), box(val));
			} catch (JSONException* e) {
				(void)e; // Not an integer.
				JSONObject* val = slotsJson->getJSONObject(u"empty"_s);
				slotsEmpty =
					new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
						Rangeable(box(val->has(u"min"_s) ? (Integer)Integer(val->getInt(u"min"_s)) : (Integer) nullptr),
							box(val->has(u"max"_s) ? (Integer)Integer(val->getInt(u"max"_s)) : (Integer) nullptr));
			}
		}

		if (slotsJson->has(u"full"_s)) {
			try {
				int val = slotsJson->getInt(u"full"_s);
				slotsFull = new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
					Rangeable(box(val), box(val));
			} catch (JSONException* e) {
				(void)e; // Not an integer.
				JSONObject* val = slotsJson->getJSONObject(u"full"_s);
				slotsFull = new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
					Rangeable(box(val->has(u"min"_s) ? (Integer)Integer(val->getInt(u"min"_s)) : (Integer) nullptr),
						box(val->has(u"max"_s) ? (Integer)Integer(val->getInt(u"max"_s)) : (Integer) nullptr));
			}
		}

		if (slotsJson->has(u"occupied"_s)) {
			try {
				int val = slotsJson->getInt(u"occupied"_s);
				slotsOccupied = new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::
					AdvancementCriterionConditions::Rangeable(box(val), box(val));
			} catch (JSONException* e) {
				(void)e; // Not an integer.
				JSONObject* val = slotsJson->getJSONObject(u"occupied"_s);
				slotsOccupied =
					new AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
						Rangeable(box(val->has(u"min"_s) ? (Integer)Integer(val->getInt(u"min"_s)) : (Integer) nullptr),
							box(val->has(u"max"_s) ? (Integer)Integer(val->getInt(u"max"_s)) : (Integer) nullptr));
			}
		}
	}

	return new AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::
		InventoryChangedCriterionConditions(items, slotsEmpty, slotsFull, slotsOccupied);
}

AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::
	InventoryChangedTriggerConditions::InventoryChangedTriggerConditions(Inventory* inventory) {
	items = new ArrayList<Item*>();
	items->addAll(inventory->getItems());
	maxSlots = inventory->getMaxSlots();
}

AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::
	InventoryChangedCriterionConditions::InventoryChangedCriterionConditions(
		Set<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>*
			items,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* slotsEmpty,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable* slotsFull,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
			slotsOccupied) {
	this->items = new HashSet<
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>();
	this->items->addAll(items);
	this->slotsEmpty = slotsEmpty;
	this->slotsFull = slotsFull;
	this->slotsOccupied = slotsOccupied;
}

AdvancementElement::AdvancementTrigger::PlacedTileTrigger* AdvancementElement::AdvancementTrigger::PlacedTileTrigger::INSTANCE = nullptr;

void AdvancementElement::AdvancementTrigger::PlacedTileTrigger::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	AdvancementElement::AdvancementTrigger::initClass();

	INSTANCE = new AdvancementElement::AdvancementTrigger::PlacedTileTrigger();
}

AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTrigger()
	: AdvancementElement::AdvancementTrigger(
		  new AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler()) {}

void AdvancementElement::AdvancementTrigger::PlacedTileTrigger::trigger0(
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions) {
	if (instanceOf<
			AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileTriggerConditions>(
			conditions)) {
		Item* item =
			cast<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileTriggerConditions>(
				conditions)
				->item;
		Tile* tile =
			cast<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileTriggerConditions>(
				conditions)
				->tile;
		int data =
			cast<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileTriggerConditions>(
				conditions)
				->data;
		int x =
			cast<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileTriggerConditions>(
				conditions)
				->x;
		int y =
			cast<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileTriggerConditions>(
				conditions)
				->y;
		int level =
			cast<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileTriggerConditions>(
				conditions)
				->level;
		for (AdvancementElement::ElementCriterion* criterion : *(new HashSet<AdvancementElement::ElementCriterion*>(registeredCriteria))) {
			if (instanceOf<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::
						PlacedTileCriterionConditions>(criterion->conditions)) {
				AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileCriterionConditions*
					criterionConditions = cast<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::
							PlacedTileTriggerConditionHandler::PlacedTileCriterionConditions>(criterion->conditions);
				if (criterionConditions->tile != nullptr && !criterionConditions->tile.equalsIgnoreCase(tile->name)) {
					continue;
				}
				if (criterionConditions->item != nullptr && !criterionConditions->item->matches(item)) {
					continue;
				}
				if (criterionConditions->location != nullptr && !criterionConditions->location->matches(tile, data, x, y, level)) {
					continue;
				}
				if (criterionConditions->data != nullptr && !criterionConditions->data.equals(Integer(data))) {
					continue;
				}
				criterion->markAsCompleted(false, nullptr); // All conditions passed.
			}
		}
	}
}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions*
AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::createCriterionConditions(JSONObject* json) {
	String tile = json->optString(u"tile"_s, (String) nullptr);
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions* item =
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions::
			getFromJson(json->optJSONObject(u"item"_s));
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions*
		location = AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
			LocationConditions::getFromJson(json->optJSONObject(u"location"_s));
	Integer data = nullptr;
	try {
		data = Integer(json->getInt(u"data"_s));
	} catch (JSONException* ignored) {
		(void)ignored;
	}
	return new AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileCriterionConditions(
		tile, item, location, data);
}

AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileTriggerConditions::
	PlacedTileTriggerConditions(Item* item, Tile* tile, int data, int x, int y, int level) {
	this->item = item;
	this->tile = tile;
	this->data = data;
	this->x = x;
	this->y = y;
	this->level = level;
}

AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileCriterionConditions::
	PlacedTileCriterionConditions(String tile,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions* item,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions*
			location,
		Integer data) {
	this->tile = tile;
	this->item = item;
	this->location = location;
	this->data = data;
}

AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger* AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE =
	nullptr;

void AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	AdvancementElement::AdvancementTrigger::initClass();

	INSTANCE = new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger();
}

AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTrigger()
	: AdvancementElement::AdvancementTrigger(
		  new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler()) {}

void AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::trigger0(
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions) {
	if (instanceOf<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				ItemUsedOnTileTriggerConditions>(conditions)) {
		Item* item = cast<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				ItemUsedOnTileTriggerConditions>(conditions)
						 ->item;
		Tile* tile = cast<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				ItemUsedOnTileTriggerConditions>(conditions)
						 ->tile;
		int data = cast<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				ItemUsedOnTileTriggerConditions>(conditions)
					   ->data;
		int x = cast<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				ItemUsedOnTileTriggerConditions>(conditions)
					->x;
		int y = cast<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				ItemUsedOnTileTriggerConditions>(conditions)
					->y;
		int level = cast<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				ItemUsedOnTileTriggerConditions>(conditions)
						->level;
		for (AdvancementElement::ElementCriterion* criterion : *(new HashSet<AdvancementElement::ElementCriterion*>(registeredCriteria))) {
			if (instanceOf<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileCriterionConditions>(criterion->conditions)) {
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
					ItemUsedOnTileCriterionConditions* criterionConditions =
						cast<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
								ItemUsedOnTileCriterionConditions>(criterion->conditions);
				if (criterionConditions->location != nullptr && !criterionConditions->location->matches(tile, data, x, y, level)) {
					continue;
				}
				if (criterionConditions->item != nullptr && !criterionConditions->item->matches(item)) {
					continue;
				}
				criterion->markAsCompleted(false, nullptr); // All conditions passed.
			}
		}
	}
}

AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions*
AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::createCriterionConditions(
	JSONObject* json) {
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions*
		location = AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
			LocationConditions::getFromJson(json->optJSONObject(u"location"_s));
	AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions* item =
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions::
			getFromJson(json->optJSONObject(u"item"_s));
	return new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
		ItemUsedOnTileCriterionConditions(location, item);
}

AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::ItemUsedOnTileTriggerConditions::
	ItemUsedOnTileTriggerConditions(Item* item, Tile* tile, int data, int x, int y, int level) {
	this->item = item;
	this->tile = tile;
	this->data = data;
	this->x = x;
	this->y = y;
	this->level = level;
}

AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::ItemUsedOnTileCriterionConditions::
	ItemUsedOnTileCriterionConditions(
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions*
			location,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions* item) {
	this->location = location;
	this->item = item;
}

AdvancementElement::CustomAdvancementCriterionConditions::CustomAdvancementCriterionConditions(
	AdvancementElement::AdvancementTrigger::ImpossibleTrigger::ImpossibleTriggerConditionHandler* outer)
	: outer(outer) {}

} // namespace minicraft
