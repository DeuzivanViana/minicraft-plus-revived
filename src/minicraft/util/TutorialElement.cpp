#include "minicraft/util/TutorialElement.h"

#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

TutorialElement::TutorialElement(String key, String description, Map<String, AdvancementElement::ElementCriterion*>* criteria,
	AdvancementElement::ElementRewards* rewards)
	: AdvancementElement(key, description, criteria, rewards, new HashSet<HashSet<String>*>(),
		  new HashMap<String, AdvancementElement::ElementCriterion*>(), new HashSet<HashSet<String>*>()) {}

void TutorialElement::update() {
	AdvancementElement::update();
	TutorialDisplayHandler::updateCompletedElement(this);
}

} // namespace minicraft
