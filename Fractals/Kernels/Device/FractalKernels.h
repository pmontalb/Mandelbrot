#pragma once

#include "Fractals/FractalModels.h"

#include <cstddef>

#ifdef MB_USE_CUDA

namespace mb::device::kernel
{
	template<typename RealT>
	bool LaunchFractal(RealT* devOut, std::size_t rows, std::size_t cols, std::size_t pitchElements,
					   const FractalParams& params) noexcept;

	extern template bool LaunchFractal<float>(float*, std::size_t, std::size_t, std::size_t, const FractalParams&) noexcept;
	extern template bool LaunchFractal<double>(double*, std::size_t, std::size_t, std::size_t, const FractalParams&) noexcept;
}	 // namespace mb::device::kernel

#endif
