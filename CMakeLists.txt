#-----------------------------------------------------------------------------
# ChronoSort の CMake ビルド（Windows / macOS / iOS / Android）
#
#   cmake -S . -B .build/cmake -A x64
#   cmake --build .build/cmake --config Debug --target ChronoSort
#
# 各 OS での作り方は External/TsukinoEngine/Platforms/README.md を参照。
# Windows では premake（build.bat）でもビルドできる。
#-----------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.24)
project(ChronoSort LANGUAGES C CXX)

add_subdirectory(External/TsukinoEngine)

file(GLOB_RECURSE chronosort_sources CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/ChronoSort/src/*.cpp"
	"${CMAKE_CURRENT_SOURCE_DIR}/ChronoSort/include/*.hpp"
)

tsukino_add_app(ChronoSort
	SOURCES ${chronosort_sources}
	ASSET_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/ChronoSort/Assets"
	BUNDLE_ID "jp.tsukino.chronosort"
	ICON "${CMAKE_CURRENT_SOURCE_DIR}/ChronoSort/Assets/Icon/App.ico"
)
target_include_directories(ChronoSort PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}/ChronoSort"
	"${CMAKE_CURRENT_SOURCE_DIR}/ChronoSort/include"
)
target_precompile_headers(ChronoSort PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/ChronoSort/pch.h")

if(MSVC)
	set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT ChronoSort)
endif()
