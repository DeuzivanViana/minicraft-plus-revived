#include "minicraft/util/MyUtils.h"

namespace minicraft {

MyUtils::MyUtils() {}

int MyUtils::clamp(int val, int min, int max) {
	if (val > max) {
		return max;
	}
	if (val < min) {
		return min;
	}
	return val;
}

int MyUtils::randInt(int max) {
	return randInt(0, max);
}

int MyUtils::randInt(int min, int max) {
	return toInt(Math::random() * (max - min + 1)) + min;
}

String MyUtils::plural(int num, String word) {
	String p = num == 1 ? u""_s : u"s"_s;
	return num + u" "_s + word + p;
}

String MyUtils::capitalize(String str) {
	if (str.isEmpty()) {
		return str;
	}
	int strLen = str.length();
	StringBuilder* buffer = new StringBuilder(strLen);
	bool capitalizeNext = true;
	for (int i = 0; i < strLen; i++) {
		char16_t ch = str.charAt(i);
		if (Character::isWhitespace(ch)) {
			buffer->append(ch);
			capitalizeNext = true;
		} else if (capitalizeNext) {
			buffer->append(Character::toTitleCase(ch));
			capitalizeNext = false;
		} else {
			buffer->append(ch);
		}
	}
	return buffer->toString();
}

String MyUtils::capitalizeFully(String str) {
	if (str.isEmpty()) {
		return str;
	}
	str = str.toLowerCase();
	return capitalize(str);
}

void MyUtils::sleep(int millis) {
	try {
		Thread::sleep((int64_t)millis);
	} catch (InterruptedException* ignored) {
		(void)ignored;
	}
}

Object* MyUtils::fromNetworkStatus(Object* offline, Object* client, Object* server) {
	return offline;
}

} // namespace minicraft
