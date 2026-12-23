#include "minicraft/util/Achievement.h"

namespace minicraft {

Achievement::Achievement(String name, String description, int score) {
	this->name = name;
	this->description = description;
	this->score = score;
}

void Achievement::setUnlocked(bool value) {
	unlocked = value;
}

bool Achievement::getUnlocked() {
	return unlocked;
}

String Achievement::getName() {
	return name;
}

} // namespace minicraft
