#include "Fractals/FractalGenerator.h"
#include "Fractals/Presets.h"

#include <gtest/gtest.h>

TEST(FractalGeneratorTest, MandelbrotOriginIsInteriorAndFarPointEscapes)
{
	mb::FractalParams params = mb::kPresets[0].params;
	params.width = 64;
	params.height = 64;
	params.xMin = -2.0;
	params.xMax = 2.0;
	params.yMin = -2.0;
	params.yMax = 2.0;

	la::host::Matrix<double> out;
	mb::GenerateFractal(out, params);

	ASSERT_EQ(out.Rows(), 64u);
	ASSERT_EQ(out.Cols(), 64u);

	// Center (0, 0) is inside the main cardioid -> 0.0
	EXPECT_DOUBLE_EQ(out(32, 32), 0.0);
	// Corner (-2, -2) escapes immediately -> > 0.0
	EXPECT_GT(out(0, 0), 0.0);
}

TEST(FractalGeneratorTest, AllPresetsProduceFiniteValuesInDoubleAndFloat)
{
	for (const auto& preset : mb::kPresets)
	{
		mb::FractalParams p = preset.params;
		p.width = 32;
		p.height = 32;

		la::host::Matrix<double> outD;
		mb::GenerateFractal(outD, p);
		for (std::size_t j = 0; j < outD.Rows(); ++j)
		{
			for (std::size_t i = 0; i < outD.Cols(); ++i)
			{
				EXPECT_TRUE(std::isfinite(outD(j, i))) << preset.name;
			}
		}

		la::host::Matrix<float> outF;
		mb::GenerateFractal(outF, p);
		for (std::size_t j = 0; j < outF.Rows(); ++j)
		{
			for (std::size_t i = 0; i < outF.Cols(); ++i)
			{
				EXPECT_TRUE(std::isfinite(outF(j, i))) << preset.name;
			}
		}
	}
}

#ifdef MB_USE_CUDA
TEST(FractalGeneratorTest, CudaMatchesHostWithinTolerance)
{
	for (const auto& preset : mb::kPresets)
	{
		mb::FractalParams p = preset.params;
		p.width = 96;
		p.height = 64;

		la::host::Matrix<double> hostOut;
		la::device::Matrix<double> cudaOut;
		mb::GenerateFractal(hostOut, p);
		mb::GenerateFractal(cudaOut, p);

		EXPECT_NEAR(cudaOut.Minimum(), hostOut.Minimum(), 1e-6) << preset.name;
		EXPECT_NEAR(cudaOut.Maximum(), hostOut.Maximum(), 1e-6) << preset.name;

		const auto cudaHost = cudaOut.Get();
		for (std::size_t i = 0; i < hostOut.Cols(); ++i)
		{
			for (std::size_t j = 0; j < hostOut.Rows(); ++j)
			{
				EXPECT_NEAR(cudaHost[i * hostOut.Rows() + j], hostOut(j, i), 1e-6) << preset.name << " at (" << j << "," << i << ")";
			}
		}
	}
}
#endif
