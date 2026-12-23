#include "minicraft/saveload/Version.h"

namespace minicraft {

Version::Version(String version) : Version(version, true) {}

Version::Version(String version, bool printError) {
	Array<String> nums = version.split(u"\\."_s);
	try {
		if (nums.length > 0) {
			make = Integer::parseInt(nums[0]);
		} else {
			make = 0;
		}

		if (nums.length > 1) {
			major_ = Integer::parseInt(nums[1]);
		} else {
			major_ = 0;
		}

		String min;
		if (nums.length > 2) {
			min = nums[2];
		} else {
			min = u""_s;
		}

		if (min.contains(u"-"_s)) {
			Array<String> mindev = min.split(u"-"_s);
			minor_ = Integer::parseInt(mindev[0]);
			isSpecial_ = mindev[1].contains(specialPrefix);
			if (isSpecial_) {
				dev = Integer::parseInt(mindev[1].replace(u"pre"_s, u""_s).replace(specialPrefix, u""_s));
			} else {
				dev = Integer::parseInt(mindev[1].replace(u"pre"_s, u""_s).replace(u"dev"_s, u""_s));
			}
		} else {
			if (!min.equals(u""_s)) {
				minor_ = Integer::parseInt(min);
			} else {
				minor_ = 0;
			}
			dev = 0;
		}
	} catch (NumberFormatException* ex) {
		(void)ex;
		if (printError) {
			Logger::tag(u"Version"_s)->error(box(u"INVALID version number: \""_s + version + u"\""_s));
		}
		valid = false;
	} catch (Exception* ex) {
		(void)ex;
		if (printError) {
			ex->printStackTrace();
		}
		valid = false;
	}
}

bool Version::isSpecial() {
	return isSpecial_;
}

bool Version::isValid() {
	return valid;
}

bool Version::isValid(String version) {
	return (new Version(version, false))->isValid();
}

int Version::compareTo(Version* ov) {
	return compareTo(ov, false);
}

int Version::compareTo(Version* ov, bool ignoreDev) {
	if (make != ov->make) {
		return Integer::compare(make, ov->make);
	}
	if (major_ != ov->major_) {
		return Integer::compare(major_, ov->major_);
	}
	if (minor_ != ov->minor_) {
		return Integer::compare(minor_, ov->minor_);
	}
	if (!ignoreDev) {
		if (dev != ov->dev) {
			if (dev == 0) {
				return 1;
			} //0 is the last "dev" version, as it is not a dev.
			if (ov->dev == 0) {
				return -1;
			}
			return Integer::compare(dev, ov->dev);
		}
	}

	return 0; // The versions are equal.
}

bool Version::isDev() {
	return dev != 0;
}

String Version::toString() {
	return make + u"."_s + major_ + u"."_s + minor_
		   + (!curIsSpecial ? (dev == 0 ? u""_s : u"-dev"_s + dev) : (dev == 0 ? u""_s : u"-"_s + specialPrefix + dev));
}

Array<int> Version::toArray() {
	return Array<int> {make, major_, minor_, dev};
}

} // namespace minicraft
