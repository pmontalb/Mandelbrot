#include "Fractals/FractalGenerator.h"
#include "Fractals/FractalModels.h"
#include "Fractals/Presets.h"

#include <ImVis/ImVis.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <format>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

namespace
{
	constexpr std::array<std::string_view, 7> kFractalNames {
		"Mandelbrot (z^2 + c)",
		"Julia (z^2 + c_0)",
		"Burning Ship",
		"Tricorn (Mandelbar)",
		"Multibrot (z^p + c)",
		"Phoenix",
		"Newton (z^p - 1)"
	};

	constexpr std::array<std::string_view, 4> kColoringNames {
		"Smooth Escape (Normalized)",
		"Log Smooth",
		"Orbit Trap (Cross)",
		"Distance Estimator"
	};

	struct ViewerState
	{
		mb::FractalParams params = mb::kPresets[0].params;
		std::size_t presetIdx = 0;
		bool useDouble = true;
#ifdef MB_USE_CUDA
		bool useCuda = true;
#else
		bool useCuda = false;
#endif
		bool autoScale = true;
		bool showContours = false;
		bool showSurface = false;
		ImVis::Colormap cmap = ImVis::Colormap::Turbo;

		ImVis::RangeD viewX { params.xMin, params.xMax };
		ImVis::RangeD viewY { params.yMin, params.yMax };
		ImVis::RangeD renderedX { params.xMin, params.xMax };
		ImVis::RangeD renderedY { params.yMin, params.yMax };

		double colorMin = 0.0;
		double colorMax = 1.0;
		double lastRenderMs = 0.0;

		la::host::Matrix<double> hostFieldDouble {};
		la::host::Matrix<float> hostFieldFloat {};
#ifdef MB_USE_CUDA
		la::device::Matrix<double> deviceFieldDouble {};
		la::device::Matrix<float> deviceFieldFloat {};
#endif
		ImVis::Camera3D cam = ImVis::Camera3D::View(-36.0f, 30.0f, 3.2f);

		template<typename Fn>
		void VisitField(Fn&& fn)
		{
#ifdef MB_USE_CUDA
			if (useCuda)
			{
				if (useDouble)
					fn(deviceFieldDouble);
				else
					fn(deviceFieldFloat);
				return;
			}
#endif
			if (useDouble)
				fn(hostFieldDouble);
			else
				fn(hostFieldFloat);
		}

		void LoadPreset(std::size_t idx)
		{
			presetIdx = std::min(idx, mb::kPresets.size() - 1);
			const int w = params.width;
			const int h = params.height;
			params = mb::kPresets[presetIdx].params;
			params.width = w;
			params.height = h;
			viewX = { params.xMin, params.xMax };
			viewY = { params.yMin, params.yMax };
			Recompute();
		}

		void Recompute()
		{
			params.xMin = viewX.min;
			params.xMax = viewX.max;
			params.yMin = viewY.min;
			params.yMax = viewY.max;

			const auto t0 = std::chrono::steady_clock::now();
			double lo = 0.0;
			double hi = 1.0;

			VisitField([&](auto& field)
			{
				mb::GenerateFractal(field, params);
				ComputeRange(field, lo, hi);
			});

			const auto t1 = std::chrono::steady_clock::now();
			lastRenderMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
			renderedX = viewX;
			renderedY = viewY;

			if (autoScale)
			{
				colorMin = lo;
				colorMax = (hi - lo > 1e-6) ? hi : (lo + 1.0);
			}
		}

	private:
		template<typename MatT>
		static void ComputeRange(const MatT& mat, double& lo, double& hi) noexcept
		{
			if (mat.Rows() == 0 || mat.Cols() == 0)
			{
				lo = 0.0;
				hi = 1.0;
				return;
			}
			lo = static_cast<double>(mat.Minimum());
			hi = static_cast<double>(mat.Maximum());
		}
	};

	[[nodiscard]] bool RangeChanged(const ImVis::RangeD& a, const ImVis::RangeD& b) noexcept
	{
		const double span = std::max(1e-15, std::abs(b.max - b.min));
		return std::abs(a.min - b.min) > 1e-6 * span || std::abs(a.max - b.max) > 1e-6 * span;
	}

	[[nodiscard]] std::optional<mb::ColoringMode> ParseColoringMode(const std::string_view arg) noexcept
	{
		if (arg == "smooth" || arg == "SmoothEscape")
			return mb::ColoringMode::SmoothEscape;
		if (arg == "log" || arg == "LogSmooth")
			return mb::ColoringMode::LogSmooth;
		if (arg == "trap" || arg == "OrbitTrapCross")
			return mb::ColoringMode::OrbitTrapCross;
		if (arg == "distance" || arg == "de" || arg == "DistanceEstimator")
			return mb::ColoringMode::DistanceEstimator;
		return std::nullopt;
	}

	void StepMediaCapture(ImVis::App& app, ViewerState& state, const std::filesystem::path& mediaDir,
						  const std::uint64_t frame, const std::optional<mb::ColoringMode> coloringOverride)
	{
		auto applyColoring = [&]()
		{
			if (coloringOverride.has_value())
				state.params.coloring = *coloringOverride;
		};

		if (frame == 0)
		{
			state.LoadPreset(7);	// Burning Ship Armada
			applyColoring();
			state.useDouble = true;
			state.showSurface = false;
			state.showContours = false;
			state.cmap = ImVis::Colormap::Hot;
			state.params.maxIter = 384;
			state.viewX = { -1.80, -1.70 };
			state.viewY = { -0.085, 0.005 };
			state.Recompute();
		}
		else if (frame == 5)
		{
			app.RequestScreenshot(mediaDir / "burning_ship.png");
		}
		else if (frame == 7)
		{
			state.LoadPreset(11);	 // Newton (z^p - 1)
			applyColoring();
			state.showSurface = false;
			state.showContours = false;
			state.cmap = ImVis::Colormap::Turbo;
			state.params.power = 5.0;
			state.params.maxIter = 128;
			state.viewX = { -1.2, 1.2 };
			state.viewY = { -0.9, 0.9 };
			state.Recompute();
		}
		else if (frame == 11)
		{
			app.RequestScreenshot(mediaDir / "newton_z5.png");
		}
		else if (frame == 13)
		{
			state.LoadPreset(4);	// Julia Spiral
			state.params.coloring = mb::ColoringMode::OrbitTrapCross;
			applyColoring();
			state.showSurface = false;
			state.showContours = false;
			state.cmap = ImVis::Colormap::Inferno;
			state.params.maxIter = 256;
			state.viewX = { -0.9, 0.9 };
			state.viewY = { -0.675, 0.675 };
			state.Recompute();
		}
		else if (frame == 17)
		{
			app.RequestScreenshot(mediaDir / "julia_orbit_trap.png");
		}
		else if (frame == 19)
		{
			state.LoadPreset(0);
			state.params.coloring = mb::ColoringMode::DistanceEstimator;
			applyColoring();
			state.showSurface = false;
			state.showContours = false;
			state.cmap = ImVis::Colormap::Turbo;
			state.params.maxIter = 768;
			state.Recompute();
			app.StartRecording(mediaDir / "mandelbrot_zoom.gif", 20);
		}
		else if (frame > 19 && frame <= 79)
		{
			constexpr double targetX = -0.7436438870371587;
			constexpr double targetY = 0.13182590420531197;
			const double t = static_cast<double>(frame - 19) / 60.0;
			const double scale = std::pow(0.0025, t);
			const double halfW = 1.65 * scale;
			const double halfH = 1.25 * scale;
			state.viewX = { targetX - halfW, targetX + halfW };
			state.viewY = { targetY - halfH, targetY + halfH };
			state.Recompute();
			std::this_thread::sleep_for(std::chrono::milliseconds(55));
		}
		else if (frame == 80)
		{
			app.StopRecording();
			state.LoadPreset(4);
			applyColoring();
			state.showSurface = false;
			state.showContours = false;
			state.cmap = ImVis::Colormap::Inferno;
			state.viewX = { -1.6, 1.6 };
			state.viewY = { -1.2, 1.2 };
			state.Recompute();
			app.StartRecording(mediaDir / "julia_morph.gif", 20);
		}
		else if (frame > 80 && frame <= 152)
		{
			const double theta = 2.0 * std::numbers::pi * static_cast<double>(frame - 80) / 72.0;
			state.params.paramRe = 0.7885 * std::cos(theta);
			state.params.paramIm = 0.7885 * std::sin(theta);
			state.Recompute();
			std::this_thread::sleep_for(std::chrono::milliseconds(55));
		}
		else if (frame == 153)
		{
			app.StopRecording();
			app.RequestClose();
		}
	}
}	 // namespace

int main(int argc, char** argv)
{
	std::filesystem::path captureDir {};
	std::optional<mb::ColoringMode> coloringOverride {};

	for (int i = 1; i + 1 < argc; ++i)
	{
		const std::string_view flag = argv[i];
		if (flag == "--capture-media")
		{
			captureDir = argv[++i];
		}
		else if (flag == "--coloring")
		{
			coloringOverride = ParseColoringMode(argv[++i]);
		}
	}

	if (!captureDir.empty())
	{
		std::filesystem::create_directories(captureDir);
	}

	ViewerState state {};
	if (coloringOverride.has_value())
	{
		state.params.coloring = *coloringOverride;
	}
	state.Recompute();

	std::array<std::string_view, mb::kPresets.size()> presetNames {};
	for (std::size_t i = 0; i < mb::kPresets.size(); ++i)
	{
		presetNames[i] = mb::kPresets[i].name;
	}

	ImVis::AppConfig cfg {
		.title = "FractalViewer — Complex Dynamics Lab",
		.width = 1480,
		.height = 920,
		.vsync = captureDir.empty()
	};

	ImVis::App app(cfg);
	app.Run([&](const ImVis::FrameContext& ctx)
	{
		if (!captureDir.empty())
		{
			StepMediaCapture(app, state, captureDir, ctx.frameIndex, coloringOverride);
		}
		ImVis::DockSpaceLeftCenter("Controls", "Viewport", 0.27f);

		ImVis::Window("Controls", [&]()
		{
			ImVis::SeparatorText("Presets");
			if (ImVis::Combo("Preset", state.presetIdx, presetNames))
			{
				state.LoadPreset(state.presetIdx);
			}
			ImVis::TextWrapped(mb::kPresets[state.presetIdx].description);

			ImVis::SeparatorText("Generator");
			bool dirty = false;

			auto kindIdx = static_cast<std::size_t>(state.params.kind);
			if (ImVis::Combo("Fractal Set", kindIdx, kFractalNames))
			{
				state.params.kind = static_cast<mb::FractalKind>(kindIdx);
				dirty = true;
			}

			auto colorIdx = static_cast<std::size_t>(state.params.coloring);
			if (ImVis::Combo("Coloring", colorIdx, kColoringNames))
			{
				state.params.coloring = static_cast<mb::ColoringMode>(colorIdx);
				dirty = true;
			}

			dirty |= ImVis::Slider("Max Iterations", state.params.maxIter, 16, 2048);
			dirty |= ImVis::Slider("Escape Radius", state.params.escapeRadius, 2.0, 64.0);
			dirty |= ImVis::Slider("Width (px)", state.params.width, 160, 1920);
			dirty |= ImVis::Slider("Height (px)", state.params.height, 120, 1080);

			if (state.params.kind == mb::FractalKind::Julia || state.params.kind == mb::FractalKind::Phoenix)
			{
				ImVis::SeparatorText("Complex Parameter c");
				dirty |= ImVis::Slider("Re(c)", state.params.paramRe, -2.0, 2.0);
				dirty |= ImVis::Slider("Im(c)", state.params.paramIm, -2.0, 2.0);
			}

			if (state.params.kind == mb::FractalKind::Multibrot || state.params.kind == mb::FractalKind::Newton)
			{
				ImVis::SeparatorText("Exponent");
				dirty |= ImVis::Slider("Power p", state.params.power, 2.0, 8.0);
			}

			if (ImVis::Checkbox("Double Precision (fp64)", state.useDouble))
			{
				dirty = true;
			}
#ifdef MB_USE_CUDA
			if (ImVis::Checkbox("Use GPU (CUDA)", state.useCuda))
			{
				dirty = true;
			}
#endif

			if (ImVis::Button("Reset View", { 120.0f, 0.0f }))
			{
				state.LoadPreset(state.presetIdx);
			}
			ImVis::SameLine();
			if (ImVis::Button("Zoom Out 2x", { 120.0f, 0.0f }))
			{
				const double cx = 0.5 * (state.viewX.min + state.viewX.max);
				const double cy = 0.5 * (state.viewY.min + state.viewY.max);
				const double hx = (state.viewX.max - state.viewX.min);
				const double hy = (state.viewY.max - state.viewY.min);
				state.viewX = { cx - hx, cx + hx };
				state.viewY = { cy - hy, cy + hy };
				dirty = true;
			}

			ImVis::SeparatorText("Appearance");
			ImVis::ColormapPicker("Colormap", state.cmap);
			ImVis::Checkbox("Overlay Contours", state.showContours);
			ImVis::Checkbox("Show 3D Heightfield", state.showSurface);
			if (ImVis::Checkbox("Auto Color Scale", state.autoScale) && state.autoScale)
			{
				dirty = true;
			}
			if (!state.autoScale)
			{
				ImVis::Slider("Color Min", state.colorMin, 0.0, 10.0);
				ImVis::Slider("Color Max", state.colorMax, 0.01, 20.0);
			}

			if (dirty)
			{
				state.Recompute();
			}

			ImVis::SeparatorText("Telemetry");
			ImVis::Text(std::format("Backend: {} | Render: {:.2f} ms ({}x{})",
									state.useCuda ? "CUDA" : "CPU", state.lastRenderMs, state.params.width, state.params.height));
			ImVis::Text(std::format("Re: [{:.6g}, {:.6g}]", state.viewX.min, state.viewX.max));
			ImVis::Text(std::format("Im: [{:.6g}, {:.6g}]", state.viewY.min, state.viewY.max));
		});

		ImVis::Window("Viewport", [&]()
		{
			const ImVis::Vec2 avail = ImVis::GetContentRegionAvail();
			const double lo = state.colorMin;
			const double hi = state.colorMax;

			auto render2D = [&](float plotW)
			{
				ImVis::Plot2D(std::format("{}##Fractal2D", kFractalNames[static_cast<std::size_t>(state.params.kind)]),
							  { .size = { plotW, avail.y }, .equalAspect = true, .colormap = state.cmap },
							  [&](ImVis::Axes2D& ax)
							  {
								  ax.XLabel("Re(z)").YLabel("Im(z)").LinkX(state.viewX).LinkY(state.viewY);
								  state.VisitField([&](const auto& field)
								  {
									  ax.Imagesc(field, "FractalTex", state.renderedX, state.renderedY, lo, hi, state.cmap,
												 state.showContours, ImVis::RenderBackend::GpuShader);
								  });
							  });
			};

			if (!state.showSurface)
			{
				render2D(avail.x - 76.0f);
				ImVis::SameLine();
				ImVis::Colorbar("nu", lo, hi, state.cmap, { 64.0f, avail.y });
			}
			else
			{
				const float halfW = std::max(260.0f, (avail.x - 16.0f) * 0.5f);
				ImVis::Table("FractalTbl", 2, { .rowBg = false, .borders = false }, [&](const ImVis::TableScope& t)
				{
					t.NextRow();
					t.NextColumn();
					render2D(halfW - 76.0f);
					ImVis::SameLine();
					ImVis::Colorbar("nu", lo, hi, state.cmap, { 64.0f, avail.y });

					t.NextColumn();
					ImVis::Plot3D("3D Escape Landscape##Fractal3D", state.cam,
								  { .size = { halfW, avail.y }, .colormap = state.cmap, .showColorbar = false },
								  [&](ImVis::Axes3D& ax)
								  {
									  ax.Title("Escape-Time Heightfield");
									  ax.Labels("Re", "Im", "nu");
									  ax.ZLim(lo - 0.05 * (hi - lo), hi + 0.05 * (hi - lo));
									  state.VisitField([&](const auto& field)
									  {
										  ax.Surf(field, { .domainX = state.renderedX, .domainY = state.renderedY,
														   .wireframe = false, .showEdges = false,
														   .floorContours = state.showContours });
									  });
								  });
				});
			}

			if (RangeChanged(state.viewX, state.renderedX) || RangeChanged(state.viewY, state.renderedY))
			{
				state.Recompute();
			}
		});
	});
	return 0;
}
