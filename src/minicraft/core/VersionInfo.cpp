#include "minicraft/core/VersionInfo.h"

#include "minicraft/saveload/Version.h"

namespace minicraft {

VersionInfo::VersionInfo(JSONObject* releaseInfo) {
	String versionTag = releaseInfo->getString(u"tag_name"_s).substring(1); // Cut off the "v" at the beginning
	version = new Version(versionTag);

	releaseUrl = releaseInfo->getString(u"html_url"_s);

	releaseName = releaseInfo->getString(u"name"_s);
}

VersionInfo::VersionInfo(Version* version, String releaseUrl, String releaseName) {
	this->version = version;
	this->releaseUrl = releaseUrl;
	this->releaseName = releaseName;
}

} // namespace minicraft
