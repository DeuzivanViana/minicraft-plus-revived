#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Version : public Object {
	int make = 0;
	int major_ = 0;
	int minor_ = 0;
	int dev = 0;
	bool valid = true;

	// Toggle if Version is Special (e.g.: infdev is different of normal dev)
	bool isSpecial_ = false;

	// Toggle if Version is Special (e.g.: infdev is different of normal dev)
	bool curIsSpecial = true;

protected:
	String specialPrefix = u"infdev"_s;

public:
	explicit Version(String version);

private:
	Version(String version, bool printError);

public:
	bool isSpecial();
	bool isValid();
	static bool isValid(String version);

	/**
	 * The returned value of this method (-1, 0, or 1) is determined by whether this object is less than, equal to, or greater than the specified object, ov.
	 * (this.compareTo(new Version("1.0.0") < 0 is the same as this < 1.0.0)
	 * @param ov The version to compare to.
	 */
	int compareTo(Version* ov);

	/**
	 * The returned value of this method (-1, 0, or 1) is determined by whether this object is less than, equal to, or greater than the specified object, ov.
	 * (this.compareTo(new Version("1.0.0") < 0 is the same as this < 1.0.0)
	 * @param ov The version to compare to.
	 * @param ignoreDev If we should ignore dev versions in this comparison.
	 */
	int compareTo(Version* ov, bool ignoreDev);
	bool isDev();
	String toString() override;
	Array<int> toArray();
};

} // namespace minicraft
