include_guard()

cmake_minimum_required(VERSION 3.28)
project(Mandelbrot VERSION 1.0.0 LANGUAGES C CXX)

if (LANGUAGES_USE_CUDA)
	set(_mb_default_cuda ON)
else ()
	set(_mb_default_cuda OFF)
endif ()

option(MB_USE_CUDA "Enable CUDA backend for fractal generation" ${_mb_default_cuda})
option(MB_BUILD_VIEWER "Build interactive ImVis FractalViewer application" ON)

if (MB_USE_CUDA)
	set(LANGUAGES_USE_CUDA ON)
	set(LA_USE_CUDA ON CACHE BOOL "" FORCE)
	set(IMVIS_USE_CUDA ON CACHE BOOL "" FORCE)
else ()
	set(LA_USE_CUDA OFF CACHE BOOL "" FORCE)
	set(IMVIS_USE_CUDA OFF CACHE BOOL "" FORCE)
endif ()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/All.cmake)

add_subdirectory(submodules/LinearAlgebra EXCLUDE_FROM_ALL)

if (MB_BUILD_VIEWER)
	set(IMVIS_USE_LINEAR_ALGEBRA ON CACHE BOOL "" FORCE)
	set(IMVIS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
	add_subdirectory(submodules/imvis EXCLUDE_FROM_ALL)
endif ()

add_library(MandelbrotLib INTERFACE)
target_include_directories(MandelbrotLib INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(MandelbrotLib INTERFACE LinearAlgebra)

if (MB_USE_CUDA)
	create_cuda_library(
		NAME MandelbrotCudaKernels
		SOURCES
			Fractals/Kernels/Device/FractalKernels.cu
		DEPENDENCIES
			PUBLIC LinearAlgebra
		PUBLIC_INCLUDE_DIRECTORIES
			${CMAKE_CURRENT_SOURCE_DIR}
	)
	target_compile_definitions(MandelbrotLib INTERFACE MB_USE_CUDA=1)
	target_link_libraries(MandelbrotLib INTERFACE MandelbrotCudaKernels)
endif ()

if (MB_BUILD_VIEWER AND TARGET ImVis)
	add_subdirectory(apps)
endif ()

if (PROJECT_IS_TOP_LEVEL AND CMAKE_TESTING_ENABLED)
	add_subdirectory(test/unit)
endif ()
