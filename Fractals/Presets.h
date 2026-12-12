#pragma once

#include "FractalModels.h"

#include <array>
#include <string_view>

namespace mb
{
	struct FractalPreset
	{
		std::string_view name;
		std::string_view description;
		FractalParams params;
	};

	inline constexpr std::array<FractalPreset, 12> kPresets { {
		{
			.name = "Mandelbrot Classic",
			.description = "Full Mandelbrot set cardioid and period bulbs",
			.params = {
				.kind = FractalKind::Mandelbrot,
				.coloring = ColoringMode::LogSmooth,
				.xMin = -2.25,
				.xMax = 1.05,
				.yMin = -1.25,
				.yMax = 1.25,
				.maxIter = 256,
				.escapeRadius = 16.0,
			},
		},
		{
			.name = "Seahorse Valley",
			.description = "Intricate spiral filaments between the main cardioid and period-2 bulb",
			.params = {
				.kind = FractalKind::Mandelbrot,
				.coloring = ColoringMode::LogSmooth,
				.xMin = -0.758,
				.xMax = -0.738,
				.yMin = 0.095,
				.yMax = 0.115,
				.maxIter = 512,
				.escapeRadius = 16.0,
			},
		},
		{
			.name = "Elephant Valley",
			.description = "Trunk-like spirals near the cusp of the main cardioid",
			.params = {
				.kind = FractalKind::Mandelbrot,
				.coloring = ColoringMode::LogSmooth,
				.xMin = 0.270,
				.xMax = 0.305,
				.yMin = -0.015,
				.yMax = 0.020,
				.maxIter = 512,
				.escapeRadius = 16.0,
			},
		},
		{
			.name = "Mini-Mandelbrot Satellite",
			.description = "Self-similar baby Mandelbrot embedded in the antenna filament",
			.params = {
				.kind = FractalKind::Mandelbrot,
				.coloring = ColoringMode::DistanceEstimator,
				.xMin = -1.788,
				.xMax = -1.748,
				.yMin = -0.020,
				.yMax = 0.020,
				.maxIter = 600,
				.escapeRadius = 16.0,
			},
		},
		{
			.name = "Julia Spiral (c = -0.745 + 0.113i)",
			.description = "Classic spiral Julia set near Seahorse Valley",
			.params = {
				.kind = FractalKind::Julia,
				.coloring = ColoringMode::LogSmooth,
				.xMin = -1.65,
				.xMax = 1.65,
				.yMin = -1.25,
				.yMax = 1.25,
				.maxIter = 320,
				.escapeRadius = 16.0,
				.paramRe = -0.74543,
				.paramIm = 0.11301,
			},
		},
		{
			.name = "Julia Douady Rabbit",
			.description = "3-fold branching connected Julia set",
			.params = {
				.kind = FractalKind::Julia,
				.coloring = ColoringMode::LogSmooth,
				.xMin = -1.65,
				.xMax = 1.65,
				.yMin = -1.25,
				.yMax = 1.25,
				.maxIter = 256,
				.escapeRadius = 16.0,
				.paramRe = -0.122561,
				.paramIm = 0.744862,
			},
		},
		{
			.name = "Julia Dragon / Dendrite",
			.description = "Filigree Julia set near the boundary of connectivity",
			.params = {
				.kind = FractalKind::Julia,
				.coloring = ColoringMode::OrbitTrapCross,
				.xMin = -1.65,
				.xMax = 1.65,
				.yMin = -1.25,
				.yMax = 1.25,
				.maxIter = 300,
				.escapeRadius = 16.0,
				.paramRe = -0.8,
				.paramIm = 0.156,
			},
		},
		{
			.name = "Burning Ship Armada",
			.description = "Non-analytic fractal using |Re(z)| and |Im(z)|",
			.params = {
				.kind = FractalKind::BurningShip,
				.coloring = ColoringMode::LogSmooth,
				.xMin = -1.82,
				.xMax = -1.68,
				.yMin = -0.09,
				.yMax = 0.03,
				.maxIter = 300,
				.escapeRadius = 16.0,
			},
		},
		{
			.name = "Tricorn (Mandelbar)",
			.description = "Anti-holomorphic sibling of Mandelbrot via conj(z)^2 + c",
			.params = {
				.kind = FractalKind::Tricorn,
				.coloring = ColoringMode::LogSmooth,
				.xMin = -2.2,
				.xMax = 1.6,
				.yMin = -1.5,
				.yMax = 1.5,
				.maxIter = 256,
				.escapeRadius = 16.0,
			},
		},
		{
			.name = "Multibrot (z^3 + c)",
			.description = "Higher-degree Mandelbrot with 2-fold rotational symmetry",
			.params = {
				.kind = FractalKind::Multibrot,
				.coloring = ColoringMode::LogSmooth,
				.xMin = -1.7,
				.xMax = 1.7,
				.yMin = -1.4,
				.yMax = 1.4,
				.maxIter = 256,
				.escapeRadius = 16.0,
				.power = 3.0,
			},
		},
		{
			.name = "Phoenix Fractal",
			.description = "Two-step recurrence z_{n+1} = z_n^2 + p + q*z_{n-1}",
			.params = {
				.kind = FractalKind::Phoenix,
				.coloring = ColoringMode::LogSmooth,
				.xMin = -1.5,
				.xMax = 1.5,
				.yMin = -1.25,
				.yMax = 1.25,
				.maxIter = 256,
				.escapeRadius = 16.0,
				.paramRe = 0.5667,
				.paramIm = -0.5,
			},
		},
		{
			.name = "Newton (z^3 - 1)",
			.description = "Newton-Raphson root basins with fractal boundaries",
			.params = {
				.kind = FractalKind::Newton,
				.coloring = ColoringMode::SmoothEscape,
				.xMin = -1.8,
				.xMax = 1.8,
				.yMin = -1.4,
				.yMax = 1.4,
				.maxIter = 80,
				.escapeRadius = 16.0,
				.power = 3.0,
			},
		},
	} };
}	 // namespace mb
