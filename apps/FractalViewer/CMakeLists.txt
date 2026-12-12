create_executable(
	NAME FractalViewer
	SOURCES
		Main.cpp
	DEPENDENCIES
		PRIVATE MandelbrotLib ImVis
)
