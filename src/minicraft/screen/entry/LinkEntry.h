#pragma once

#include "minicraft/screen/entry/SelectEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class LinkEntry : public SelectEntry {
	static bool checkedDesktop;
	static bool canBrowse;
	static constexpr String openMsg = u"minicraft.display.gui.link_opening"_s;
	int color = 0;

public:
	// note that if the failMsg should be localized, such must be done before passing them as parameters, for this class will not do it since, by default, the failMsg contains a url.
	LinkEntry(int color, String urlText);
	LinkEntry(int color, String text, String url);
	LinkEntry(int color, String text, String url, String failMsg);
	LinkEntry(int color, String text, String url, bool localize);
	LinkEntry(int color, String text, String url, String failMsg, bool localize);
	int getColor(bool isSelected) override;
};

} // namespace minicraft
