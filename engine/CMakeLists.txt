cmake_minimum_required(VERSION 3.24)
project(SunnyEngine LANGUAGES CXX)

find_package(Vulkan REQUIRED COMPONENTS glslc)

set(shader_headers)
foreach(stage IN ITEMS vert frag)
  set(shader "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sprite.${stage}")
  set(header "${CMAKE_CURRENT_BINARY_DIR}/sprite_${stage}.inc")
  add_custom_command(
    OUTPUT "${header}"
    COMMAND Vulkan::glslc -mfmt=num "${shader}" -o "${header}"
    DEPENDS "${shader}"
    VERBATIM
  )
  list(APPEND shader_headers "${header}")
endforeach()

add_library(sunny_engine STATIC
  src/graphics/draw_context.cpp
  src/graphics/geometry.cpp
  src/platform/win32/application.cpp
  src/platform/win32/input.cpp
  src/platform/win32/png.cpp
  src/platform/win32/text.cpp
  src/graphics/vulkan/surface.cpp
  src/graphics/vulkan/presenter.cpp
  src/graphics/vulkan/sprite_renderer.cpp
  ${shader_headers}
)
target_include_directories(sunny_engine
  PUBLIC include src/api
  PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}"
)
target_compile_features(sunny_engine PUBLIC cxx_std_20)
target_compile_definitions(sunny_engine PRIVATE
  WIN32_LEAN_AND_MEAN NOMINMAX VK_USE_PLATFORM_WIN32_KHR
)
target_link_libraries(sunny_engine PRIVATE Vulkan::Vulkan user32 ole32 windowscodecs dwrite d2d1)

add_executable(sunny_demo demo/main.cpp)
target_link_libraries(sunny_demo PRIVATE sunny_engine)
foreach(asset IN ITEMS checker.png match.png)
  configure_file("demo/assets/${asset}" "assets/${asset}" COPYONLY)
endforeach()
