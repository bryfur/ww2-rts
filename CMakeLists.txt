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
# Sources are found by folder, so adding a file never touches this one.
file(GLOB SHADERS RELATIVE ${CMAKE_SOURCE_DIR}/shaders CONFIGURE_DEPENDS shaders/*.vert shaders/*.frag shaders/*.comp)
set(SPV ${CMAKE_BINARY_DIR}/spv)
file(MAKE_DIRECTORY ${SPV})
foreach(s ${SHADERS})
  string(REPLACE "." "_" n ${s})
  add_custom_command(OUTPUT ${SPV}/${n}.h
    COMMAND ${GLSLANG} -V --target-env vulkan1.3 -I${CMAKE_SOURCE_DIR}/shaders --vn ${n} -o ${SPV}/${n}.h ${CMAKE_SOURCE_DIR}/shaders/${s}
    DEPENDS shaders/${s} shaders/common.glsl shaders/fields.glsl VERBATIM)
  list(APPEND SPV_H ${SPV}/${n}.h)
endforeach()

foreach(s terrain things)                      # the same vertices, seen from the sun
  add_custom_command(OUTPUT ${SPV}/${s}_shadow.h
    COMMAND ${GLSLANG} -V --target-env vulkan1.3 -DSHADOW -I${CMAKE_SOURCE_DIR}/shaders --vn ${s}_shadow -o ${SPV}/${s}_shadow.h ${CMAKE_SOURCE_DIR}/shaders/${s}.vert
    DEPENDS shaders/${s}.vert shaders/common.glsl shaders/fields.glsl VERBATIM)
  list(APPEND SPV_H ${SPV}/${s}_shadow.h)
endforeach()

add_library(worldmap STATIC src/map/world.cpp src/map/things.cpp src/map/bridges.cpp src/map/parts.cpp src/map/weather.cpp)
target_link_libraries(worldmap PUBLIC libzstd.a)

function(area name)                             # a library from src/<name>/
  file(GLOB f CONFIGURE_DEPENDS src/${name}/*.cpp)
  list(FILTER f EXCLUDE REGEX "/main_[^/]*\\.cpp$|/test_[^/]*\\.cpp$|/battle\\.cpp$|/sound/sound\\.cpp$")
  add_library(${name} STATIC ${f})
  target_include_directories(${name} PUBLIC src)
endfunction()
area(sim)                                       # the battle: depends on nothing
set(TABLES ${CMAKE_BINARY_DIR}/tables)          # its weapons, vehicles and companies, from data/oob into the program
add_custom_command(OUTPUT ${TABLES}/tables.h COMMAND ${CMAKE_COMMAND} -DOUT=${TABLES}/tables.h -DDIR=${CMAKE_SOURCE_DIR}/data/oob -P ${CMAKE_SOURCE_DIR}/src/sim/tables.cmake
  DEPENDS data/oob/weapons.tsv data/oob/vehicles.tsv data/oob/company_types.tsv src/sim/tables.cmake VERBATIM)
target_sources(sim PRIVATE ${TABLES}/tables.h)
target_include_directories(sim PRIVATE ${TABLES})
area(scenario)                                  # joins the battle to the map
target_link_libraries(scenario PUBLIC sim worldmap)
area(nation)                                    # an economy: depends on nothing
area(campaign)                                  # the whole theatre
target_link_libraries(campaign PUBLIC scenario sim nation worldmap)
area(sound)                                     # the mixer and what feeds it; the layer that needs SDL is part of the game
target_link_libraries(sound PUBLIC sim worldmap)

# Programs without a window: src/<area>/main_<program>.cpp, and tests: src/<area>/test_<program>.cpp
set(PROGRAMS battle maptest)
add_executable(battle src/scenario/battle.cpp)
target_link_libraries(battle PRIVATE scenario)
add_executable(maptest src/map/maptest.cpp)
target_link_libraries(maptest PRIVATE worldmap)
file(GLOB mains CONFIGURE_DEPENDS src/*/main_*.cpp src/*/test_*.cpp)
foreach(m ${mains})
  get_filename_component(p ${m} NAME_WE)
  string(REPLACE "main_" "" p ${p})
  add_executable(${p}_program ${m})             # an area's library may have the same name
  set_target_properties(${p}_program PROPERTIES OUTPUT_NAME ${p})
  target_link_libraries(${p}_program PRIVATE sound campaign nation scenario sim worldmap)
  list(APPEND PROGRAMS ${p}_program)
endforeach()

file(GLOB APP CONFIGURE_DEPENDS src/app/*.cpp src/render/*.cpp src/ui/*.cpp src/units/*.cpp src/sound/sound.cpp src/nation/layer/*.cpp src/campaign/layer/*.cpp)
list(FILTER APP EXCLUDE REGEX "/main_[^/]*\\.cpp$|/test_[^/]*\\.cpp$")
add_executable(ww2 ${APP} ${SPV_H})
target_include_directories(ww2 PRIVATE src ${SPV} ${stb_SOURCE_DIR} ${volk_SOURCE_DIR} ${vma_SOURCE_DIR}/include)
target_link_libraries(ww2 PRIVATE sound campaign nation scenario sim worldmap SDL3::SDL3 Vulkan::Headers ${CMAKE_DL_LIBS})
target_link_options(ww2 PRIVATE -static-libstdc++ -static-libgcc)

foreach(t worldmap sim scenario nation campaign sound ww2 ${PROGRAMS})
  target_compile_options(${t} PRIVATE -Wall -Wextra -Wno-missing-field-initializers -O2)
endforeach()
install(TARGETS ww2 ${PROGRAMS} DESTINATION .)
set_source_files_properties(src/render/vma.cpp PROPERTIES COMPILE_OPTIONS -w)
