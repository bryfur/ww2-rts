cmake_minimum_required(VERSION 3.28)
project(ww2 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
find_program(CCACHE ccache)
if(CCACHE)
  set(CMAKE_C_COMPILER_LAUNCHER ${CCACHE})
  set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE})
endif()

include(FetchContent)
set(FETCHCONTENT_QUIET ON)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
set(SDL_GPU OFF)
set(SDL_RENDER OFF)
set(SDL_CAMERA OFF)
FetchContent_Declare(SDL3 GIT_REPOSITORY https://github.com/libsdl-org/SDL GIT_TAG release-3.4.22 GIT_SHALLOW ON SYSTEM)
FetchContent_Declare(VulkanHeaders GIT_REPOSITORY https://github.com/KhronosGroup/Vulkan-Headers GIT_TAG vulkan-sdk-1.4.370.0 GIT_SHALLOW ON SYSTEM)
FetchContent_Declare(volk GIT_REPOSITORY https://github.com/zeux/volk GIT_TAG vulkan-sdk-1.4.370.0 GIT_SHALLOW ON SYSTEM)
FetchContent_Declare(vma GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator GIT_TAG v3.5.0 GIT_SHALLOW ON SYSTEM)
FetchContent_Declare(stb GIT_REPOSITORY https://github.com/nothings/stb GIT_TAG 21866938dc8288aec83f31bb02e655a0d3847cd7 SYSTEM)
FetchContent_MakeAvailable(SDL3 VulkanHeaders volk vma stb)

# Shaders become headers holding SPIR-V, so the game is a single file plus its data.
find_program(GLSLANG glslangValidator REQUIRED)
set(SHADERS terrain.vert terrain.frag things.vert things.frag sky.frag full.vert post.frag text.vert text.frag)
set(SPV ${CMAKE_BINARY_DIR}/spv)
file(MAKE_DIRECTORY ${SPV})
foreach(s ${SHADERS})
  string(REPLACE "." "_" n ${s})
  add_custom_command(OUTPUT ${SPV}/${n}.h
    COMMAND ${GLSLANG} -V --target-env vulkan1.3 -I${CMAKE_SOURCE_DIR}/shaders --vn ${n} -o ${SPV}/${n}.h ${CMAKE_SOURCE_DIR}/shaders/${s}
    DEPENDS shaders/${s} shaders/common.glsl VERBATIM)
  list(APPEND SPV_H ${SPV}/${n}.h)
endforeach()

foreach(s terrain things)                      # the same vertices, seen from the sun
  add_custom_command(OUTPUT ${SPV}/${s}_shadow.h
    COMMAND ${GLSLANG} -V --target-env vulkan1.3 -DSHADOW -I${CMAKE_SOURCE_DIR}/shaders --vn ${s}_shadow -o ${SPV}/${s}_shadow.h ${CMAKE_SOURCE_DIR}/shaders/${s}.vert
    DEPENDS shaders/${s}.vert shaders/common.glsl VERBATIM)
  list(APPEND SPV_H ${SPV}/${s}_shadow.h)
endforeach()

add_library(worldmap STATIC src/map/world.cpp)
target_link_libraries(worldmap PUBLIC libzstd.a)

add_executable(ww2 src/app/main.cpp src/app/labels.cpp src/render/gpu.cpp src/render/terrain.cpp src/render/text.cpp src/render/vma.cpp ${SPV_H})
target_include_directories(ww2 PRIVATE src ${SPV} ${stb_SOURCE_DIR} ${volk_SOURCE_DIR} ${vma_SOURCE_DIR}/include)
target_link_libraries(ww2 PRIVATE worldmap SDL3::SDL3 Vulkan::Headers ${CMAKE_DL_LIBS})
target_link_options(ww2 PRIVATE -static-libstdc++ -static-libgcc)

add_executable(maptest src/map/maptest.cpp)
target_link_libraries(maptest PRIVATE worldmap)

foreach(t worldmap ww2 maptest)
  target_compile_options(${t} PRIVATE -Wall -Wextra -Wno-missing-field-initializers -O2)
endforeach()
install(TARGETS ww2 maptest DESTINATION .)
set_source_files_properties(src/render/vma.cpp PROPERTIES COMPILE_OPTIONS -w)
