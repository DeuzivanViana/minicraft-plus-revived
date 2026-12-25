#include "minicraft/multiplayer/Actions.h"

namespace minicraft {

uint64_t actions::bitOf(const String& name) {
	for (int i = 0; i < COUNT; i++) {
		if (name.equalsIgnoreCase(nameOf(i))) return uint64_t {1} << i;
	}
	return 0;
}

uint64_t actions::bitsOf(const String& names) {
	uint64_t bits = 0;
	if (names != nullptr) {
		for (String name : names.split(u" "_s)) bits |= bitOf(name);
	}
	return bits;
}

String actions::namesOf(uint64_t bits) {
	String names = nullptr;
	for (int i = 0; i < COUNT; i++) {
		if (bits >> i & 1) names = names == nullptr ? nameOf(i) : names + u" "_s + nameOf(i);
	}
	return names;
}

} // namespace minicraft
