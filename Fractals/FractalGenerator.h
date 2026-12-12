#pragma once

#include "FractalEval.h"
#include "FractalModels.h"
#include "Kernels/Device/FractalKernels.h"

#include <LinearAlgebra.h>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <thread>
#include <vector>

namespace mb
{
	namespace detail
	{
		template<std::floating_point RealT>
		inline void GenerateFractalHost(la::Matrix<RealT, la::host::defaultHostDomain>& out, const FractalParams& params)
		{
			const auto rows = out.Rows();
			const auto cols = out.Cols();

			const auto xMin = static_cast<RealT>(params.xMin);
			const auto dx = static_cast<RealT>(params.xMax - params.xMin) / static_cast<RealT>(cols > 1 ? cols - 1 : 1);

			const auto yMin = static_cast<RealT>(params.yMin);
			const auto dy = static_cast<RealT>(params.yMax - params.yMin) / static_cast<RealT>(rows > 1 ? rows - 1 : 1);

			const auto hwThreads = static_cast<std::size_t>(std::max(1u, std::thread::hardware_concurrency()));
			const auto numWorkers = std::min(hwThreads, cols);

			auto worker = [&](std::size_t colBegin, std::size_t colEnd) noexcept
			{
				for (std::size_t i = colBegin; i < colEnd; ++i)
				{
					const auto x0 = xMin + static_cast<RealT>(i) * dx;
					for (std::size_t j = 0; j < rows; ++j)
					{
						const auto y0 = yMin + static_cast<RealT>(j) * dy;
						out(j, i) = EvaluatePixel<RealT>(x0, y0, params);
					}
				}
			};

			if (numWorkers <= 1)
			{
				worker(0, cols);
				return;
			}

			std::vector<std::jthread> threads;
			threads.reserve(numWorkers - 1);
			const std::size_t chunk = (cols + numWorkers - 1) / numWorkers;
			for (std::size_t t = 0; t + 1 < numWorkers; ++t)
			{
				const std::size_t start = t * chunk;
				const std::size_t end = std::min(cols, start + chunk);
				if (start < end)
					threads.emplace_back(worker, start, end);
			}
			const auto lastStart = (numWorkers - 1) * chunk;
			if (lastStart < cols)
				worker(lastStart, cols);
		}
	}	 // namespace detail

	template<std::floating_point RealT, la::MemoryDomain DomainT>
	inline void GenerateFractal(la::Matrix<RealT, DomainT>& out, const FractalParams& params)
	{
		const auto rows = static_cast<std::size_t>(std::max(16, params.height));
		const auto cols = static_cast<std::size_t>(std::max(16, params.width));
		if (out.Rows() != rows || out.Cols() != cols)
			out = la::Matrix<RealT, DomainT>(rows, cols);

		if constexpr (la::OnHost<DomainT>())
			detail::GenerateFractalHost(out, params);
		else
		{
#ifdef MB_USE_CUDA
			if (!device::kernel::LaunchFractal<RealT>(out.Data(), rows, cols, out.LeadingDimension(), params))
				LA_FAIL();
#else
			LA_FAIL();
#endif
		}
	}
}	 // namespace mb
