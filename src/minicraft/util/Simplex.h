#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Simplex : public Object {
	// A bunch of funny magic numbers
	int64_t PRIME_X = 0x5205402B9270C86FLL;
	int64_t PRIME_Y = 0x598CD327003817B5LL;
	int64_t PRIME_Z = 0x5BCC226E9FA0BACBLL;
	int64_t PRIME_W = 0x56CC5227E58F554BLL;
	int64_t HASH_MULTIPLIER = 0x53A3F72DEEC546F5LL;
	int64_t SEED_FLIP_3D = -0x52D547B2E96ED629LL;
	int64_t SEED_OFFSET_4D = 0xE83DC3E0DA7164DLL;
	double ROOT2OVER2 = 0.7071067811865476;
	double SKEW_2D = 0.366025403784439;
	double UNSKEW_2D = -0.21132486540518713;
	double ROOT3OVER3 = 0.577350269189626;
	double FALLBACK_ROTATE_3D = 2.0 / 3.0;
	double ROTATE_3D_ORTHOGONALIZER = UNSKEW_2D;
	float SKEW_4D = -0.138196601125011f;
	float UNSKEW_4D = 0.309016994374947f;
	float LATTICE_STEP_4D = 0.2f;
	int N_GRADS_2D_EXPONENT = 7;
	int N_GRADS_3D_EXPONENT = 8;
	int N_GRADS_4D_EXPONENT = 9;
	int N_GRADS_2D = 1 << N_GRADS_2D_EXPONENT;
	int N_GRADS_3D = 1 << N_GRADS_3D_EXPONENT;
	int N_GRADS_4D = 1 << N_GRADS_4D_EXPONENT;
	double NORMALIZER_2D = 0.01001634121365712;
	double NORMALIZER_3D = 0.07969837668935331;
	double NORMALIZER_4D = 0.0220065933241897;
	float RSQUARED_2D = 0.5f;
	float RSQUARED_3D = 0.6f;
	float RSQUARED_4D = 0.6f;
	int64_t seed = 0;

public:
	explicit Simplex(int64_t seed);
	Simplex();
	void setSeed(int64_t seed);

	/*
	 * Noise Evaluators
	 */

	/**
	 * 2D Simplex noise, standard lattice orientation.
	 */
	float noise2(double x, double y);

	/**
	 * 2D Simplex noise, with Y pointing down the main diagonal.
	 * Might be better for a 2D sandbox style game, where Y is vertical.
	 * Probably slightly less optimal for heightmaps or continent maps,
	 * unless your map is centered around an equator. It's a subtle
	 * difference, but the option is here to make it an easy choice.
	 */
	float noise2_ImproveX(double x, double y);

private:
	/**
	 * 2D Simplex noise base.
	 */
	float noise2_UnskewedBase(double xs, double ys);

public:
	/* Default noise3 */
	float noise3(double x, double y, double z);

	/**
	 * 3D OpenSimplex2 noise, with better visual isotropy in (X, Y).
	 * Recommended for 3D terrain and time-varied animations.
	 * The Z coordinate should always be the "different" coordinate in whatever your use case is.
	 * If Y is vertical in world coordinates, call noise3_ImproveXZ(x, z, Y) or use noise3_XZBeforeY.
	 * If Z is vertical in world coordinates, call noise3_ImproveXZ(x, y, Z).
	 * For a time varied animation, call noise3_ImproveXY(x, y, T).
	 */
	float noise3_ImproveXY(double x, double y, double z);

	/**
	 * 3D OpenSimplex2 noise, with better visual isotropy in (X, Z).
	 * Recommended for 3D terrain and time-varied animations.
	 * The Y coordinate should always be the "different" coordinate in whatever your use case is.
	 * If Y is vertical in world coordinates, call noise3_ImproveXZ(x, Y, z).
	 * If Z is vertical in world coordinates, call noise3_ImproveXZ(x, Z, y) or use noise3_ImproveXY.
	 * For a time varied animation, call noise3_ImproveXZ(x, T, y) or use noise3_ImproveXY.
	 */
	float noise3_ImproveXZ(double x, double y, double z);

	/**
	 * 3D OpenSimplex2 noise, fallback rotation option
	 * Use noise3_ImproveXY or noise3_ImproveXZ instead, wherever appropriate.
	 * They have less diagonal bias. This function's best use is as a fallback.
	 */
	float noise3_Fallback(double x, double y, double z);

private:
	/**
	 * Generate overlapping cubic lattices for 3D OpenSimplex2 noise.
	 */
	float noise3_UnrotatedBase(double xr, double yr, double zr);

public:
	/**
	 * 4D OpenSimplex2 noise, with XYZ oriented like noise3_ImproveXY
	 * and W for an extra degree of freedom. W repeats eventually.
	 * Recommended for time-varied animations which texture a 3D object (W=time)
	 * in a space where Z is vertical
	 */
	float noise4_ImproveXYZ_ImproveXY(double x, double y, double z, double w);

	/**
	 * 4D OpenSimplex2 noise, with XYZ oriented like noise3_ImproveXZ
	 * and W for an extra degree of freedom. W repeats eventually.
	 * Recommended for time-varied animations which texture a 3D object (W=time)
	 * in a space where Y is vertical
	 */
	float noise4_ImproveXYZ_ImproveXZ(double x, double y, double z, double w);

	/**
	 * 4D OpenSimplex2 noise, with XYZ oriented like noise3_Fallback
	 * and W for an extra degree of freedom. W repeats eventually.
	 * Recommended for time-varied animations which texture a 3D object (W=time)
	 * where there isn't a clear distinction between horizontal and vertical
	 */
	float noise4_ImproveXYZ(double x, double y, double z, double w);

	/**
	 * 4D OpenSimplex2 noise, with XY and ZW forming orthogonal triangular-based planes.
	 * Recommended for 3D terrain, where X and Y (or Z and W) are horizontal.
	 * Recommended for noise(x, y, sin(time), cos(time)) trick.
	 */
	float noise4_ImproveXY_ImproveZW(double x, double y, double z, double w);

	/**
	 * 4D OpenSimplex2 noise, fallback lattice orientation.
	 */
	float noise4_Fallback(double x, double y, double z, double w);

private:
	/**
	 * 4D OpenSimplex2 noise base.
	 */
	float noise4_UnskewedBase(double xs, double ys, double zs, double ws);

	/*
	 * Utility
	 */
	float grad(int64_t xsvp, int64_t ysvp, float dx, float dy);
	float grad(int64_t xrvp, int64_t yrvp, int64_t zrvp, float dx, float dy, float dz);
	float grad(int64_t xsvp, int64_t ysvp, int64_t zsvp, int64_t wsvp, float dx, float dy, float dz, float dw);
	int fastFloor(double x);
	int fastRound(double x);

	/*
	 * gradients
	 */
	Array<float> GRADIENTS_2D;
	Array<float> GRADIENTS_3D;
	Array<float> GRADIENTS_4D;
};

} // namespace minicraft
