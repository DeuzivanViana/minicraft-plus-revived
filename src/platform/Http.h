#pragma once

#include "runtime/Runtime.h"

namespace platform {

using namespace runtime;

class Http {
public:
	/** Downloads a text. It uses the curl library of the system, and throws an exception if it is missing. */
	static String get(const String& url);
};

} // namespace platform
