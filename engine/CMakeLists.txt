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
  src/audio/audio_device.cpp
  src/audio/pcm_audio.cpp
  src/audio/sound.cpp
  src/audio/sound_playback.cpp
  src/graphics/text/font.cpp
  src/graphics/image/texture.cpp
  src/graphics/geometry/arc.cpp
  src/graphics/geometry/circle.cpp
  src/graphics/geometry/intersects.cpp
  src/graphics/geometry/line.cpp
  src/graphics/geometry/rectangle.cpp
  src/graphics/geometry/triangle.cpp
  src/resources/resource_loader.cpp
  src/application/sunny_engine.cpp
  src/input/win32_input.cpp
  src/graphics/image/png_image.cpp
  src/graphics/text/text.cpp
  src/graphics/vulkan/vulkan_surface.cpp
  src/graphics/vulkan/vulkan_presenter.cpp
  src/graphics/vulkan/sprite_renderer.cpp
  ${shader_headers}
)
target_include_directories(sunny_engine
  PUBLIC include src
  PRIVATE "${CMAKE_CURRENT_BINARY_DIR}"
)
target_compile_features(sunny_engine PUBLIC cxx_std_20)
target_compile_definitions(sunny_engine PRIVATE
  WIN32_LEAN_AND_MEAN NOMINMAX VK_USE_PLATFORM_WIN32_KHR
)
target_link_libraries(sunny_engine PRIVATE Vulkan::Vulkan user32 ole32 windowscodecs dwrite d2d1)
target_link_libraries(sunny_engine PRIVATE mfplat mfreadwrite mfuuid xaudio2_8)

add_executable(sunny_demo demo/main.cpp)
target_link_libraries(sunny_demo PRIVATE sunny_engine)
foreach(asset IN ITEMS checker.png match.png)
  configure_file("demo/assets/${asset}" "assets/${asset}" COPYONLY)
endforeach()
foreach(asset IN ITEMS op.mp3 selecting2.mp3)
  configure_file("../MyProject/data/sound/${asset}" "assets/${asset}" COPYONLY)
endforeach()
