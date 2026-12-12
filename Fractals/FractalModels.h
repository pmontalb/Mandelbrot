#pragma once

#include <cstdint>

namespace mb
{
	enum class FractalKind : std::uint8_t
	{
		Mandelbrot,
		Julia,
		BurningShip,
		Tricorn,
		Multibrot,
		Phoenix,
		Newton
	};

	enum class ColoringMode : std::uint8_t
	{
		SmoothEscape,
		LogSmooth,
		OrbitTrapCross,
		DistanceEstimator
	};

	struct FractalParams
	{
		FractalKind kind = FractalKind::Mandelbrot;
		ColoringMode coloring = ColoringMode::LogSmooth;

		double xMin = -2.25;
		double xMax = 1.05;
		double yMin = -1.25;
		double yMax = 1.25;

		int maxIter = 256;
		double escapeRadius = 16.0;

		// Julia / Phoenix parameter c = (paramRe, paramIm)
		double paramRe = -0.74543;
		double paramIm = 0.11301;

		// Exponent p for Multibrot (z^p + c) and Newton (z^p - 1)
		double power = 3.0;

		int width = 800;
		int height = 600;
	};
}	 // namespace mb
