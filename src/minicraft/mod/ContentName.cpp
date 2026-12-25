#include "minicraft/mod/ContentName.h"

namespace minicraft {

bool ContentName::isFromMod(String name) {
	int slash = name.indexOf(u"/"_s);
	if (slash <= 0 || slash == name.length() - 1 || name.length() > MAX_LENGTH) {
		return false;
	}
	for (int i = 0; i < name.length(); i++) {
		char16_t c = name.charAt(i);
		bool allowed = (c >= u'a' && c <= u'z') || (c >= u'A' && c <= u'Z') || (c >= u'0' && c <= u'9') || c == u' ' || c == u'-' || i == slash;
		if (!allowed) {
			return false;
		}
	}
	return true;
}

} // namespace minicraft
