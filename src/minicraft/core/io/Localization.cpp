#include "minicraft/core/io/Localization.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/util/Logging.h"
#include "minicraft/touch/TouchControls.h"

namespace minicraft {

Locale* Localization::DEFAULT_LOCALE = nullptr;
Locale* Localization::DEBUG_LOCALE = nullptr;
bool Localization::isDebugLocaleEnabled = false;
bool Localization::unlocalizedStringTracing = false;
Pattern* Localization::NUMBER_REGEX = nullptr;
HashMap<Locale*, HashSet<String>*>* Localization::knownUnlocalizedStrings = nullptr;
HashMap<String, String>* Localization::localization = nullptr;
Locale* Localization::selectedLocale = nullptr;
HashMap<Locale*, ArrayList<String>*>* Localization::unloadedLocalization = nullptr;
HashMap<Locale*, Localization::LocaleInformation*>* Localization::localeInfo = nullptr;
HashMap<String, String>* Localization::modNames = nullptr;

void Localization::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	DEFAULT_LOCALE = Locale::US;
	DEBUG_LOCALE = Locale::ROOT;
	NUMBER_REGEX = Pattern::compile(u"^[+-]?((\\d+(\\.\\d*)?)|(\\.\\d+))$"_s);
	knownUnlocalizedStrings = new HashMap<Locale*, HashSet<String>*>();
	localization = new HashMap<String, String>();
	selectedLocale = DEFAULT_LOCALE;
	unloadedLocalization = new HashMap<Locale*, ArrayList<String>*>();
	localeInfo = new HashMap<Locale*, Localization::LocaleInformation*>();
	modNames = new HashMap<String, String>();
}

void Localization::setName(String contentName, String shown) {
	modNames->put(contentName.toLowerCase(), shown);
}

void Localization::removeNames() {
	modNames->clear();
}

String Localization::getLocalized(String key, Array<Object*> arguments) {
	if (key.matches(u"^ *$"_s)) {
		return key;
	} // Blank, or just whitespace
	if (selectedLocale == DEBUG_LOCALE) {
		return key;
	}

	if (NUMBER_REGEX->matcher(key)->matches()) {
		return key; // This is a number; don't try to localize it
	}

	String localString = localization->get(key);
	if (Game::input == nullptr ? TouchControls::isInUse() : Game::input->getLastInputType() == 2) { // Some texts name keys, which a phone does not have.
		String touchKey = key + u".touch"_s;
		if (localization->containsKey(touchKey)) {
			localString = localization->get(touchKey);
		}
	}

	if (localString == nullptr && !modNames->isEmpty() && key.contains(u"/"_s) && modNames->containsKey(key.toLowerCase())) {
		return modNames->get(key.toLowerCase());
	}

	if (localString == nullptr) {
		if (!knownUnlocalizedStrings->containsKey(selectedLocale)) {
			knownUnlocalizedStrings->put(selectedLocale, new HashSet<String>());
		}
		if (!knownUnlocalizedStrings->get(selectedLocale)->contains(key)) {
			Logger::tag(u"LOC"_s)->trace(unlocalizedStringTracing ? new Throwable(u"Tracing"_s) : (Throwable*)nullptr,
				u"{}: '{}' is unlocalized."_s, Array<Object*> {box(selectedLocale->toLanguageTag()), box(key)});
			knownUnlocalizedStrings->get(selectedLocale)->add(key);
		}
	}

	if (localString != nullptr) {
		localString = String::format(getSelectedLocale(), localString, arguments);
	}

	return localString == nullptr ? key : localString;
}

Locale* Localization::getSelectedLocale() {
	return selectedLocale;
}

Localization::LocaleInformation* Localization::getSelectedLanguage() {
	return localeInfo->get(selectedLocale);
}

Array<Localization::LocaleInformation*> Localization::getLocales() {
	return localeInfo->values()->toArray(newArray<Localization::LocaleInformation*>(0));
}

void Localization::changeLanguage(String newLanguage) {
	changeLanguage(Locale::forLanguageTag(newLanguage));
}

void Localization::changeLanguage(Locale* newLanguage) {
	selectedLocale = newLanguage;
	loadLanguage();
}

void Localization::loadLanguage() {
	Logging::RESOURCEHANDLER_LOCALIZATION->trace(box(u"Loading language..."_s));
	localization->clear();

	if (selectedLocale == DEBUG_LOCALE) {
		return;
	} // DO NOT load any localization for debugging.

	// Check if selected localization exists.
	if (!unloadedLocalization->containsKey(selectedLocale)) {
		selectedLocale = DEFAULT_LOCALE;
	}

	// Attempt to load the string as a json object.
	JSONObject* json = nullptr;
	for (String text : *unloadedLocalization->get(selectedLocale)) {
		json = new JSONObject(text);
		for (String key : *json->keySet()) {
			localization->put(key, json->getString(key));
		}
	}

	// Language fallback
	if (!selectedLocale->equals(DEFAULT_LOCALE)) {
		for (String text : *unloadedLocalization->get(DEFAULT_LOCALE)) { // Getting default localization.
			json = new JSONObject(text);
			for (String key : *json->keySet()) {
				if (!localization->containsKey(key)) { // The default localization is added only when the key is not existed.
					localization->put(key, json->getString(key));
				}
			}
		}
	}
}

void Localization::resetLocalizations() {
	// Clear array with localization files.
	unloadedLocalization->clear();
	localeInfo->clear();
	if (isDebugLocaleEnabled) { // Adding the debug locale as an option.
		localeInfo->put(DEBUG_LOCALE, new Localization::LocaleInformation(DEBUG_LOCALE, u"Debug"_s, nullptr));
	}
}

void Localization::addLocale(Locale* loc, Localization::LocaleInformation* info) {
	if (!localeInfo->containsKey(loc)) {
		localeInfo->put(loc, info);
	}
}

void Localization::addLocalization(Locale* loc, String json) {
	if (!localeInfo->containsKey(loc)) {
		return;
	} // Only add when Locale Information is exist.
	if (!unloadedLocalization->containsKey(loc)) {
		unloadedLocalization->put(loc, new ArrayList<String>());
	}
	unloadedLocalization->get(loc)->add(json);
}

Localization::LocaleInformation::LocaleInformation(Locale* locale, String name, String region) {
	this->locale = locale;
	this->name = name;
	this->region = region;
}

String Localization::LocaleInformation::toString() {
	if (region == nullptr) {
		return name;
	}
	return String::format(u"%s (%s)"_s, Array<Object*> {box(name), box(region)});
}

bool Localization::LocaleInformation::equals(Object* obj) {
	if (obj == nullptr) {
		return false;
	}
	if (instanceOf<Localization::LocaleInformation>(obj)) {
		return locale->equals(cast<Localization::LocaleInformation>(obj)->locale)
			   && name.equals(cast<Localization::LocaleInformation>(obj)->name)
			   && region.equals(cast<Localization::LocaleInformation>(obj)->region);
	}
	return false;
}

} // namespace minicraft
