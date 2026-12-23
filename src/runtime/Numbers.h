#pragma once

#include "runtime/Exceptions.h"

#include <cmath>
#include <type_traits>

namespace runtime {

/** Conversions from floating point that saturate instead of overflowing. */
inline int toInt(double value) {
	if (value != value) return 0;
	return value >= 2147483647.0 ? INT32_MAX : value <= -2147483648.0 ? INT32_MIN : static_cast<int>(value);
}
inline int64_t toLong(double value) {
	if (value != value) return 0;
	return value >= 9223372036854775807.0 ? INT64_MAX : value <= -9223372036854775808.0 ? INT64_MIN : static_cast<int64_t>(value);
}

template<class A> auto shl(A value, int64_t count) { return (+value) << (count & (sizeof(+value) * 8 - 1)); }
template<class A> auto shr(A value, int64_t count) { return (+value) >> (count & (sizeof(+value) * 8 - 1)); }
/** Shifts to the right filling with zeros. */
template<class A> auto ushr(A value, int64_t count) {
	using P = decltype(+value);
	return static_cast<P>(static_cast<std::make_unsigned_t<P>>(value) >> (count & (sizeof(P) * 8 - 1)));
}
/** Integer division and remainder that throw when dividing by zero. */
template<class A, class B> auto divide(A a, B b) -> decltype(a / b) {
	if (b == 0) throw new ArithmeticException(u"/ by zero"_s);
	if (b == static_cast<B>(-1)) return -a;
	return a / b;
}
template<class A, class B> auto modulo(A a, B b) -> decltype(a % b) {
	if (b == 0) throw new ArithmeticException(u"/ by zero"_s);
	if (b == static_cast<B>(-1)) return 0;
	return a % b;
}

class Math {
public:
	static constexpr double PI = 3.141592653589793;

	template<class T> static auto abs(T value) { return value < 0 ? -value : +value; }
	template<class A, class B> static auto max(A a, B b) -> decltype(a + b) { return a > b ? a : b; }
	template<class A, class B> static auto min(A a, B b) -> decltype(a + b) { return a < b ? a : b; }
	static int round(float value) { return toInt(std::floor(static_cast<double>(value) + 0.5)); }
	static int64_t round(double value) { return toLong(std::floor(value + 0.5)); }
	static double floor(double value) { return std::floor(value); }
	static double ceil(double value) { return std::ceil(value); }
	static double sqrt(double value) { return std::sqrt(value); }
	static double pow(double base, double exponent) { return std::pow(base, exponent); }
	static double hypot(double x, double y) { return std::hypot(x, y); }
	static double sin(double value) { return std::sin(value); }
	static double cos(double value) { return std::cos(value); }
	static double atan2(double y, double x) { return std::atan2(y, x); }
	static double log(double value) { return std::log(value); }
	static double log1p(double value) { return std::log1p(value); }
	static double toRadians(double degrees) { return degrees * 0.017453292519943295; }
	static double toDegrees(double radians) { return radians * 57.29577951308232; }
	static float signum(float value) { return value > 0 ? 1.f : value < 0 ? -1.f : value; }
	static double signum(double value) { return value > 0 ? 1. : value < 0 ? -1. : value; }
	static float copySign(float magnitude, float sign) { return std::copysign(magnitude, sign); }
	static int floorDiv(int a, int b) { return a / b - (a % b != 0 && (a ^ b) < 0 ? 1 : 0); }
	static int floorMod(int a, int b) { return a - floorDiv(a, b) * b; }
	static double random();
};

/** The linear congruential generator of the original game, so that the same seed creates the same world. */
class Random : public Object {
	int64_t seed = 0;
	double pendingGaussian = 0;
	bool hasPendingGaussian = false;

	int next(int bits);

public:
	Random();
	explicit Random(int64_t seed) { setSeed(seed); }
	void setSeed(int64_t newSeed);
	int nextInt() { return next(32); }
	int nextInt(int bound);
	int64_t nextLong();
	bool nextBoolean() { return next(1) != 0; }
	float nextFloat() { return static_cast<float>(next(24)) / static_cast<float>(1 << 24); }
	double nextDouble();
	double nextGaussian();
};

} // namespace runtime
