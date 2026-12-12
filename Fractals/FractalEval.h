#pragma once

#include "FractalModels.h"

#include <cmath>
#include <concepts>
#include <numbers>

#ifdef __CUDACC__
	#define MB_GLOBAL __host__ __device__ __forceinline__
#else
	#define MB_GLOBAL inline
#endif

namespace mb::detail
{
	template<typename T>
	[[nodiscard]] MB_GLOBAL T Min(T a, T b) noexcept
	{
		return (a < b) ? a : b;
	}

	template<typename T>
	[[nodiscard]] MB_GLOBAL T Max(T a, T b) noexcept
	{
		return (a > b) ? a : b;
	}

	template<typename T>
	[[nodiscard]] MB_GLOBAL T Clamp(T v, T lo, T hi) noexcept
	{
		return Min(Max(v, lo), hi);
	}

	template<std::floating_point RealT>
	[[nodiscard]] MB_GLOBAL RealT EvaluatePixel(RealT x0, RealT y0, const FractalParams& p) noexcept
	{
		const auto maxIter = static_cast<std::size_t>(Max(p.maxIter, 1));
		if (p.kind == FractalKind::Newton)
		{
			const auto deg = Clamp(static_cast<std::size_t>(std::round(p.power)), 2ul, 8ul);

			auto zx = x0;
			auto zy = y0;
			for (std::size_t n = 0; n < maxIter; ++n)
			{
				RealT px = 1;
				RealT py = 0;
				for (std::size_t k = 0; k < deg - 1; ++k)
				{
					const auto nx = px * zx - py * zy;
					const auto ny = px * zy + py * zx;
					px = nx;
					py = ny;
				}
				const auto fx = (px * zx - py * zy) - 1;
				const auto fy = (px * zy + py * zx);

				const auto dfx = static_cast<RealT>(deg) * px;
				const auto dfy = static_cast<RealT>(deg) * py;
				const auto denom = dfx * dfx + dfy * dfy;
				if (denom < static_cast<RealT>(1e-30))
					return 0;

				const auto stepX = (fx * dfx + fy * dfy) / denom;
				const auto stepY = (fy * dfx - fx * dfy) / denom;
				zx -= stepX;
				zy -= stepY;

				const auto stepMag2 = stepX * stepX + stepY * stepY;
				constexpr auto tol2 = static_cast<RealT>(1e-10);
				if (stepMag2 < tol2)
				{
					const auto angle = std::atan2(zy, zx);

					constexpr auto pi = std::numbers::pi_v<RealT>;
					const auto sector = (angle + pi) / (2 * pi);
					const auto speed = static_cast<RealT>(n) / static_cast<RealT>(maxIter);
					return sector + static_cast<RealT>(0.35) * (1 - speed);
				}
			}
			return 0;
		}

		auto zx = (p.kind == FractalKind::Julia || p.kind == FractalKind::Phoenix) ? x0 : static_cast<RealT>(0.0);
		auto zy = (p.kind == FractalKind::Julia || p.kind == FractalKind::Phoenix) ? y0 : static_cast<RealT>(0.0);

		const auto cx = (p.kind == FractalKind::Julia) ? static_cast<RealT>(p.paramRe) : x0;
		const auto cy = (p.kind == FractalKind::Julia) ? static_cast<RealT>(p.paramIm) : y0;

		RealT prevZx = 0;
		RealT prevZy = 0;

		RealT dzx = 0;
		RealT dzy = 0;

		auto minTrap = RealT{ 1e9 };

		if (p.kind == FractalKind::Mandelbrot)
		{
			{
				constexpr auto oneOverFour = RealT{ 0.25 };
				const auto shiftedCx = cx - oneOverFour;
				const auto q = shiftedCx * shiftedCx + cy * cy;
				if (q * (q + shiftedCx) < oneOverFour * cy * cy)
					return 0;
			}

			{
				const auto shiftedCx = cx + 1;
				const auto b2 = shiftedCx * shiftedCx + cy * cy;
				if (b2 < RealT{ 0.0625 })
					return 0;
			}
		}

		auto squaredMagnitude = zx * zx + zy * zy;
		const auto deg = (p.kind == FractalKind::Multibrot) ? static_cast<RealT>(p.power) : RealT{ 2 };
		const auto logDeg = std::log(Max(RealT{ 1.5 }, deg));

		const auto squaredRadius = static_cast<RealT>(p.escapeRadius * p.escapeRadius);

		std::size_t iter = 0;
		while (iter < maxIter && squaredMagnitude <= squaredRadius)
		{
			if (p.coloring == ColoringMode::OrbitTrapCross)
				minTrap = Min(minTrap, Min(std::abs(zx), std::abs(zy)));

			if (p.coloring == ColoringMode::DistanceEstimator)
			{
				const auto ndzx = 2 * (zx * dzx - zy * dzy) + ((p.kind == FractalKind::Julia) ? 0 : 1);
				const auto ndzy = 2 * (zx * dzy + zy * dzx);
				dzx = ndzx;
				dzy = ndzy;
			}

			RealT nzx;
			RealT nzy;
			switch (p.kind)
			{
				case FractalKind::Mandelbrot:
				case FractalKind::Julia:
					nzx = zx * zx - zy * zy + cx;
					nzy = 2 * zx * zy + cy;
					break;
				case FractalKind::BurningShip:
				{
					const auto ax = std::abs(zx);
					const auto ay = std::abs(zy);
					nzx = ax * ax - ay * ay + cx;
					nzy = 2 * ax * ay + cy;
					break;
				}
				case FractalKind::Tricorn:
					nzx = zx * zx - zy * zy + cx;
					nzy = -2 * zx * zy + cy;
					break;
				case FractalKind::Multibrot:
				{
					const auto magnitudeToDeg = std::pow(Max(squaredMagnitude, static_cast<RealT>(1e-30)), static_cast<RealT>(deg) * RealT{ 0.5 });
					const auto theta = std::atan2(zy, zx);

					nzx = magnitudeToDeg * std::cos(deg * theta) + cx;
					nzy = magnitudeToDeg * std::sin(deg * theta) + cy;
					break;
				}
				case FractalKind::Phoenix:
				{
					const auto pRe = static_cast<RealT>(p.paramRe);
					const auto qIm = static_cast<RealT>(p.paramIm);
					nzx = zx * zx - zy * zy + pRe + qIm * prevZx;
					nzy = 2 * zx * zy + qIm * prevZy;
					prevZx = zx;
					prevZy = zy;
					break;
				}
				case FractalKind::Newton:
				default:
					return 0;
			}
			zx = nzx;
			zy = nzy;
			squaredMagnitude = zx * zx + zy * zy;

			++iter;
		}

		if (iter >= maxIter)
			return 0;

		if (p.coloring == ColoringMode::OrbitTrapCross)
			return std::exp(-4 * minTrap);

		if (p.coloring == ColoringMode::DistanceEstimator)
		{
			const auto zMag = std::sqrt(Max(squaredMagnitude, static_cast<RealT>(1e-30)));
			const auto dzMag = std::sqrt(Max(dzx * dzx + dzy * dzy, static_cast<RealT>(1e-30)));
			const auto dist = 2 * zMag * std::log(Max(zMag, static_cast<RealT>(1.01))) / dzMag;
			const auto pixelSize = static_cast<RealT>(p.xMax - p.xMin) / static_cast<RealT>(Max(p.width, 1));
			return Clamp(std::log1p(dist / Max(pixelSize, static_cast<RealT>(1e-12))), RealT{ 0 }, RealT{ 8 });
		}

		const auto logZ = static_cast<RealT>(0.5) * std::log(Max(squaredMagnitude, static_cast<RealT>(1.01)));
		const auto logR = std::log(Max(static_cast<RealT>(p.escapeRadius), RealT{ 2 }));
		const auto nu = static_cast<RealT>(iter) + 1 - std::log(Max(logZ / logR, static_cast<RealT>(1e-12))) / logDeg;
		const auto smooth = Max(RealT{ 0 }, nu);

		if (p.coloring == ColoringMode::LogSmooth)
			return std::log1p(smooth);
		return smooth / static_cast<RealT>(maxIter);
	}
}	 // namespace mb::detail
