cmake_minimum_required(VERSION 3.24)
project(DemoDisk LANGUAGES C CXX)
include(FetchContent)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
FetchContent_Declare(SDL3 URL https://codeload.github.com/libsdl-org/SDL/tar.gz/refs/tags/release-3.2.20)
FetchContent_MakeAvailable(SDL3)
add_executable(DemoDisk MACOSX_BUNDLE WIN32 src/main.cpp)
target_compile_features(DemoDisk PRIVATE cxx_std_20)
target_link_libraries(DemoDisk PRIVATE SDL3::SDL3)
if(APPLE)
  set(ASSETS "$<TARGET_BUNDLE_CONTENT_DIR:DemoDisk>/Resources/assets")
else()
  set(ASSETS "$<TARGET_FILE_DIR:DemoDisk>/assets")
endif()
add_custom_target(content ALL COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/assets" "${ASSETS}")
enable_testing()
add_test(NAME smoke COMMAND DemoDisk --self-test)

# Keep the private hockey project and its raylib build isolated from SDL.
set(FEUDAL_ICE_SOURCE "${PROJECT_SOURCE_DIR}/../FeudalIce" CACHE PATH "Private FeudalIce checkout")
if(EXISTS "${FEUDAL_ICE_SOURCE}/CMakeLists.txt")
  include(ExternalProject)
  ExternalProject_Add(hockey SOURCE_DIR "${FEUDAL_ICE_SOURCE}"
    CMAKE_ARGS -DCMAKE_BUILD_TYPE=Release
    BUILD_ALWAYS TRUE
    BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --config Release
    INSTALL_COMMAND ${CMAKE_COMMAND} --install <BINARY_DIR> --config Release --prefix "${ASSETS}/hockey"
    DEPENDS content)
  add_custom_command(TARGET content POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${FEUDAL_ICE_SOURCE}/docs/rink.png" "${ASSETS}/rink.png")
else()
  message(STATUS "Feudal Ice needs a sibling checkout or FEUDAL_ICE_SOURCE")
endif()
