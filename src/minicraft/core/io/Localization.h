#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Localization : public Object {
public:
	class LocaleInformation;

	static Locale* DEFAULT_LOCALE;
	static Locale* DEBUG_LOCALE; // This locale is used for debugging;
	static bool isDebugLocaleEnabled;
	static bool unlocalizedStringTracing;

private:
	static Pattern* NUMBER_REGEX;
	static HashMap<Locale*, HashSet<String>*>* knownUnlocalizedStrings;
	static HashMap<String, String>* localization;
	static Locale* selectedLocale;
	static HashMap<Locale*, ArrayList<String>*>* unloadedLocalization;
	static HashMap<Locale*, Localization::LocaleInformation*>* localeInfo;
	/** The names that mods give to their content, by its name in lower case. They are the same in all languages. */
	static HashMap<String, String>* modNames;

public:
	/**
	 * Get the provided key's localization for the currently selected language.
	 * @param key The key to localize.
	 * @param arguments The additional arguments to format the localized string.
	 * @return A localized string.
	 */
	static String getLocalized(String key, Array<Object*> arguments);

	/** Whether the selected language or the default one has a text for this. */
	static bool has(String key) { return localization->containsKey(key); }

	/** Sets how the content of a mod is shown. A translation in the files of the language wins. */
	static void setName(String contentName, String shown);
	static void removeNames();

	/**
	 * Gets the currently selected locale.
	 * @return A locale object.
	 */
	static Locale* getSelectedLocale();

	/**
	 * Get the currently selected locale, but as a full name without the country code.
	 * @return A string with the name of the language.
	 */
	static Localization::LocaleInformation* getSelectedLanguage();

	/**
	 * Gets a  list of all the known locales.
	 * @return A list of locales.
	 */
	static Array<Localization::LocaleInformation*> getLocales();

	/**
	 * Changes the selected language and loads it.
	 * If the provided language doesn't exist, it loads the default locale.
	 * @param newLanguage The language-country code of the language to load.
	 */
	static void changeLanguage(String newLanguage);

	/**
	 * @see #changeLanguage(String)
	 */
	static void changeLanguage(Locale* newLanguage);

	/**
	 * This method gets the currently selected locale and loads it if it exists. If not, it loads the default locale.
	 * The loaded file is then parsed, and all the entries are added to a hashmap.
	 */
	static void loadLanguage();
	static void resetLocalizations();
	class LocaleInformation : public Object {
	public:
		Locale* locale = nullptr;
		String name;
		String region;
		LocaleInformation(Locale* locale, String name, String region);
		String toString() override;
		bool equals(Object* obj) override;
	};

	static void addLocale(Locale* loc, Localization::LocaleInformation* info);
	static void addLocalization(Locale* loc, String json);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
