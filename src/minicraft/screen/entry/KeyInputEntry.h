#pragma once

#include "minicraft/screen/entry/SelectEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;

class KeyInputEntry : public SelectEntry {
	String action;
	String mapping;
	String buffer;

public:
	KeyInputEntry(String key, Set<String>* duplicated);

private:
	void setMapping(String mapping, Set<String>* duplicated);

public:
	void tick(InputHandler* input) override;
	int getWidth() override;
	String toString() override;
};

} // namespace minicraft
