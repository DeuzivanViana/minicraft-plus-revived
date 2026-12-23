#include "minicraft/util/Quest.h"

#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

Quest::Quest(String key, String description, Map<String, AdvancementElement::ElementCriterion*>* criteria,
	AdvancementElement::ElementRewards* rewards, Set<HashSet<String>*>* requirements, String parent,
	HashMap<String, AdvancementElement::ElementCriterion*>* unlockingCriteria, Set<HashSet<String>*>* unlockingRequirements)
	: AdvancementElement(key, description, criteria, rewards, requirements, unlockingCriteria, unlockingRequirements) {
	this->parent = parent;
}

Quest::QuestSeries* Quest::getSeries() {
	return series;
}

Quest* Quest::getParent() {
	if (parent != nullptr && series != nullptr) {
		return series->quests->get(parent);
	}

	return nullptr;
}

bool Quest::isUnlockable() {
	if (unlocked) {
		return true;
	}
	if (!series->unlocked) {
		return false;
	}
	Quest* parent = getParent();
	return AdvancementElement::isUnlockable() && (parent == nullptr || parent->isCompleted());
}

void Quest::update() {
	AdvancementElement::update();
	series->update();
	QuestsDisplay::refreshDisplayableQuests();
}

void Quest::update0() {
	AdvancementElement::update();
	QuestsDisplay::refreshDisplayableQuests();
}

Quest::QuestSeries::QuestSeries(String key, String description, Map<String, AdvancementElement::ElementCriterion*>* criteria,
	AdvancementElement::ElementRewards* rewards, Set<HashSet<String>*>* requirements, Map<String, Quest*>* quests,
	HashMap<String, AdvancementElement::ElementCriterion*>* unlockingCriteria, Set<HashSet<String>*>* unlockingRequirements)
	: AdvancementElement(key, description, criteria, rewards, requirements, unlockingCriteria, unlockingRequirements) {
	this->quests = new HashMap<String, Quest*>();
	this->quests->putAll(quests);
	quests->values()->forEach(lambda<Consumer<Quest*>>([=, this](Quest* q) { q->series = this; }));
}

HashMap<String, Quest*>* Quest::QuestSeries::getSeriesQuests() {
	return new HashMap<String, Quest*>(quests);
}

bool Quest::QuestSeries::checkIsCompleted() {
	return quests->values()->stream()->allMatch(lambda<Predicate<Quest*>>([=, this](Quest* quest) -> bool { return quest->completed; }))
		   && AdvancementElement::checkIsCompleted();
}

void Quest::QuestSeries::update() {
	AdvancementElement::update();
	quests->values()->forEach(lambda<Consumer<Quest*>>([=, this](Quest* arg) { arg->update0(); }));
	QuestsDisplay::refreshDisplayableQuests();
}

} // namespace minicraft
