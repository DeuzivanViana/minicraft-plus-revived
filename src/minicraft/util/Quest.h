#pragma once

#include "minicraft/util/AdvancementElement.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Quest : public AdvancementElement {
public:
	class QuestSeries;

private:
	Quest::QuestSeries* series = nullptr;
	String parent;

public:
	Quest(String key, String description, Map<String, AdvancementElement::ElementCriterion*>* criteria,
		AdvancementElement::ElementRewards* rewards, Set<HashSet<String>*>* requirements, String parent,
		HashMap<String, AdvancementElement::ElementCriterion*>* unlockingCriteria, Set<HashSet<String>*>* unlockingRequirements);
	Quest::QuestSeries* getSeries();
	Quest* getParent();
	bool isUnlockable() override;
	void update() override;

private:
	void update0();

public:
	class QuestSeries : public AdvancementElement {
	public:
		HashMap<String, Quest*>* quests = nullptr;
		QuestSeries(String key, String description, Map<String, AdvancementElement::ElementCriterion*>* criteria,
			AdvancementElement::ElementRewards* rewards, Set<HashSet<String>*>* requirements, Map<String, Quest*>* quests,
			HashMap<String, AdvancementElement::ElementCriterion*>* unlockingCriteria, Set<HashSet<String>*>* unlockingRequirements);
		HashMap<String, Quest*>* getSeriesQuests();
		bool checkIsCompleted() override;
		void update() override;
	};
};

} // namespace minicraft
