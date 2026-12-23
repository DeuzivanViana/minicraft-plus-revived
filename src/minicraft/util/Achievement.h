#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Achievement : public Object {
public:
	String name;
	String description;
	int score = 0;

private:
	bool unlocked = false;

public:
	Achievement(String name, String description, int score);
	void setUnlocked(bool value);
	bool getUnlocked();
	String getName();
};

} // namespace minicraft
