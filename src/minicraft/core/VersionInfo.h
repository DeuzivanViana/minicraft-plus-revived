#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Version;

class VersionInfo : public Object {
public:
	Version* version = nullptr;
	String releaseUrl;
	String releaseName;
	explicit VersionInfo(JSONObject* releaseInfo);
	VersionInfo(Version* version, String releaseUrl, String releaseName);
};

} // namespace minicraft
