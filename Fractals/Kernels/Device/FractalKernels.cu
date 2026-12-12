#include "FractalKernels.h"

#include "Fractals/FractalEval.h"

#include "Routines/Device/Cuda/DeviceManager.cuh"

namespace mb::device::kernel
{
	namespace
	{
		template<typename RealT>
		__global__ void FractalPixelKernel(RealT* const __restrict out, const std::size_t rows, const std::size_t cols,
										   const std::size_t pitchElements, const FractalParams params)
		{
			const std::size_t i = static_cast<std::size_t>(blockIdx.x) * blockDim.x + threadIdx.x;
			const std::size_t j = static_cast<std::size_t>(blockIdx.y) * blockDim.y + threadIdx.y;
			if (i >= cols || j >= rows)
				return;

			const auto xMin = static_cast<RealT>(params.xMin);
			const auto yMin = static_cast<RealT>(params.yMin);
			const auto dx = static_cast<RealT>(params.xMax - params.xMin) / static_cast<RealT>(cols > 1 ? cols - 1 : 1);
			const auto dy = static_cast<RealT>(params.yMax - params.yMin) / static_cast<RealT>(rows > 1 ? rows - 1 : 1);

			const auto x0 = xMin + static_cast<RealT>(i) * dx;
			const auto y0 = yMin + static_cast<RealT>(j) * dy;
			out[i * pitchElements + j] = detail::EvaluatePixel<RealT>(x0, y0, params);
		}
	}	 // namespace

	template<typename RealT>
	bool LaunchFractal(RealT* const devOut, const std::size_t rows, const std::size_t cols,
					   const std::size_t pitchElements, const FractalParams& params) noexcept
	{
		if (devOut == nullptr || rows == 0 || cols == 0 || pitchElements < rows) [[unlikely]]
			return false;

		constexpr dim3 block(16, 16);
		const dim3 grid(static_cast<unsigned int>((cols + block.x - 1) / block.x),
						static_cast<unsigned int>((rows + block.y - 1) / block.y));
		FractalPixelKernel<RealT><<<grid, block>>>(devOut, rows, cols, pitchElements, params);
		return la::device::cuda::Synchronize();
	}

	template bool LaunchFractal<float>(float*, std::size_t, std::size_t, std::size_t, const FractalParams&) noexcept;
	template bool LaunchFractal<double>(double*, std::size_t, std::size_t, std::size_t, const FractalParams&) noexcept;
}	 // namespace mb::device::kernel
