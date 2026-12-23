#pragma once

#include "minicraft/util/AdvancementElement.h"
#include "runtime/Runtime.h"

namespace minicraft {

class TutorialElement : public AdvancementElement {
public:
	TutorialElement(String key, String description, Map<String, AdvancementElement::ElementCriterion*>* criteria,
		AdvancementElement::ElementRewards* rewards);

	/**
	 * Updating and refreshing by the data in this element.
	 */
	void update() override;
};

} // namespace minicraft
