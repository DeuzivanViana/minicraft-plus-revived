#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class MyUtils final : public Object {
	MyUtils();

public:
	static int clamp(int val, int min, int max);
	static int randInt(int max);
	static int randInt(int min, int max);
	static String plural(int num, String word);

	/**
	 * <p>Capitalizes all the delimiter separated words in a String.
	 * Only the first letter of each word is changed. To convert the
	 * rest of each word to lowercase at the same time,
	 * use `#capitalizeFully(String)`.</p>
	 *
	 * <p>The delimiters represent a set of characters understood to separate words.
	 * The first string character and the first non-delimiter character after a
	 * delimiter will be capitalized. </p>
	 *
	 * <p>A <code>null</code> input String returns <code>null</code>.
	 * Capitalization uses the unicode title case, normally equivalent to
	 * upper case.</p>
	 *
	 * <pre>
	 * WordUtils.capitalize(null, *)            = null
	 * WordUtils.capitalize("", *)              = ""
	 * WordUtils.capitalize(*, new char[0])     = *
	 * WordUtils.capitalize("i am fine", null)  = "I Am Fine"
	 * WordUtils.capitalize("i aM.fine", {'.'}) = "I aM.Fine"
	 * </pre>
	 *
	 * Source: modified and copied from Apache commons-lang WordUtils#capitalize
	 *
	 * @param str  the String to capitalize, may be null
	 * @return capitalized String, <code>null</code> if null String input
	 */
	static String capitalize(String str);

	/**
	 * <p>Converts all the delimiter separated words in a String into capitalized words,
	 * that is each word is made up of a titlecase character and then a series of
	 * lowercase characters. </p>
	 *
	 * <p>The delimiters represent a set of characters understood to separate words.
	 * The first string character and the first non-delimiter character after a
	 * delimiter will be capitalized. </p>
	 *
	 * <p>A <code>null</code> input String returns <code>null</code>.
	 * Capitalization uses the unicode title case, normally equivalent to
	 * upper case.</p>
	 *
	 * <pre>
	 * WordUtils.capitalizeFully(null, *)            = null
	 * WordUtils.capitalizeFully("", *)              = ""
	 * WordUtils.capitalizeFully(*, null)            = *
	 * WordUtils.capitalizeFully(*, new char[0])     = *
	 * WordUtils.capitalizeFully("i aM.fine", {'.'}) = "I am.Fine"
	 * </pre>
	 *
	 * Source: modified and copied from Apache commons-lang WordUtils#capitalizeFully
	 *
	 * @param str  the String to capitalize, may be null
	 * @return capitalized String, <code>null</code> if null String input
	 */
	static String capitalizeFully(String str);
	static void sleep(int millis);
	static Object* fromNetworkStatus(Object* offline, Object* client, Object* server);
};

} // namespace minicraft
