# Mandelbrot — Complex Dynamics Lab

A C++20 / CUDA fractal generator and interactive real-time viewer built on [`LinearAlgebra`](submodules/LinearAlgebra) and [`ImVis`](submodules/imvis).

## Gallery

### Mandelbrot Distance-Estimator Zoom & Julia Parameter Orbit

| Mandelbrot Zoom (`DistanceEstimator`, `Turbo`) | Julia Morph ($c = 0.7885\,e^{i\theta}$, `LogSmooth`, `Inferno`) |
| :---: | :---: |
| ![Mandelbrot Seahorse Valley Zoom](docs/images/mandelbrot_zoom.gif) | ![Julia Parameter Orbit](docs/images/julia_morph.gif) |

### Fractals & Coloring Modes

| Burning Ship (`LogSmooth`, `Hot`) | Newton $z^5 - 1$ (`Turbo`) | Julia Spiral (`OrbitTrapCross`, `Inferno`) |
| :---: | :---: | :---: |
| ![Burning Ship](docs/images/burning_ship.png) | ![Newton z^5 - 1](docs/images/newton_z5.png) | ![Julia Orbit Trap](docs/images/julia_orbit_trap.png) |

## Features

- **Unified Host / Device API:** `mb::GenerateFractal(la::Matrix<RealT, DomainT>& out, const FractalParams& params)` dispatches at compile time (`if constexpr (la::OnHost<DomainT>())`) between multi-threaded `std::jthread` CPU evaluation and CUDA kernels (`LaunchFractal`), keeping CUDA field buffers on the GPU end-to-end with `ImVis` CUDA–OpenGL interop.
- **7 Fractal Families:** Mandelbrot ($z^2 + c$), Julia ($z^2 + c_0$), Burning Ship, Tricorn (Mandelbar), Multibrot ($z^p + c$), Phoenix, and Newton ($z^p - 1$).
- **4 Coloring Modes:** `SmoothEscape`, `LogSmooth`, `OrbitTrapCross`, and `DistanceEstimator`.
- **Precision & Visualization:** Runtime toggle between `float` (`fp32`) and `double` (`fp64`), CPU and CUDA backends, 12 built-in presets, interactive pan/zoom, contour overlays, and 3D heightfield rendering.

## Build & Run

Configure, build, and test using CMake presets:

```bash
# CPU (Clang Release)
cmake --preset=clang-release
cmake --build --preset=clang-release -j
ctest --preset=clang-release --output-on-failure

# GPU (GCC + CUDA Release)
cmake --preset=gcc-cuda-release
cmake --build --preset=gcc-cuda-release -j
ctest --preset=gcc-cuda-release --output-on-failure
```

Launch the interactive viewer:

```bash
./cmake-build-gcc-cuda-release/bin/FractalViewer
```

### CLI Options (`FractalViewer`)

- `--coloring <smooth|log|trap|distance>` — Override the initial coloring mode (`distance` / `de` for Distance Estimator).
- `--capture-media <dir>` — Render and export the showcase PNGs and GIFs to `<dir>` using native `ImVis` screenshot and GIF recording, then exit.

## Project Layout

- [`Fractals/`](Fractals/) — Header-only evaluation (`FractalEval.h`), parameters & presets (`FractalModels.h`, `Presets.h`), host/device dispatch (`FractalGenerator.h`), and CUDA kernels (`Kernels/Device/FractalKernels.h`, `FractalKernels.cu`).
- [`apps/FractalViewer/`](apps/FractalViewer/) — Interactive `ImVis` application (`Main.cpp`).
- [`test/unit/`](test/unit/) — GoogleTest suite (`FractalTests.cpp`) verifying CPU and CUDA parity.
