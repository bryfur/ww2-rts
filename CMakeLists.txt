cmake_minimum_required(VERSION 3.28)
set(CMAKE_OSX_DEPLOYMENT_TARGET 12.0 CACHE STRING "the oldest macOS: that of Dawn's library for Macs")
project(ww2 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)               # we have no modules; the scan doubles a build's steps and has crashed ninja
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
# Lines and functions only: enough for a trace of a crash, a third of the size, and quicker to compile and to link. -g for whoever looks into variables: cmake -DWW2_G=-g.
set(WW2_G -g1 CACHE STRING "how much debug data")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 ${WW2_G} -DNDEBUG")
set(CMAKE_C_FLAGS_RELWITHDEBINFO "-O2 ${WW2_G} -DNDEBUG")
# Debug data is two thirds of every program, and sixty programs hold the same libraries: packed they are a third as large on the disk and on the way to out/.
include(CheckLinkerFlag)
check_linker_flag(CXX "-Wl,--compress-debug-sections=zstd" WW2_PACKS_DEBUG)
if(WW2_PACKS_DEBUG)
  add_link_options("$<$<LINK_LANGUAGE:CXX>:-Wl,--compress-debug-sections=zstd>")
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
if(EMSCRIPTEN)                                  # for a browser: docs/webgpu.md, tools/dev/build-web
  include(web/web.cmake)
  return()
endif()
# A Mac has no Vulkan; there the game is drawn through WebGPU: docs/ports.md.
if(APPLE)
  set(DESKTOP_VULKAN OFF)
else()
  set(DESKTOP_VULKAN ON)
endif()
option(WW2_VULKAN "build out/ww2, the game drawn through Vulkan" ${DESKTOP_VULKAN})
FetchContent_MakeAvailable(SDL3 stb)
if(WW2_VULKAN)
  FetchContent_MakeAvailable(VulkanHeaders volk vma)
endif()

# Shaders become headers holding SPIR-V, so the game is a single file plus its data.
if(NOT APPLE)
  find_program(GLSLANG glslangValidator REQUIRED)
endif()
# Sources are found by folder, so adding a file never touches this one.
file(GLOB SHARED CONFIGURE_DEPENDS shaders/*.glsl)
file(GLOB SHADERS RELATIVE ${CMAKE_SOURCE_DIR}/shaders CONFIGURE_DEPENDS shaders/*.vert shaders/*.frag shaders/*.comp)
set(SPV ${CMAKE_BINARY_DIR}/spv)
file(MAKE_DIRECTORY ${SPV})
foreach(s ${SHADERS})
  string(REPLACE "." "_" n ${s})
  add_custom_command(OUTPUT ${SPV}/${n}.h
    COMMAND ${GLSLANG} -V --target-env vulkan1.3 -I${CMAKE_SOURCE_DIR}/shaders --vn ${n} -o ${SPV}/${n}.h ${CMAKE_SOURCE_DIR}/shaders/${s}
    DEPENDS shaders/${s} ${SHARED} VERBATIM)
  list(APPEND SPV_H ${SPV}/${n}.h)
endforeach()

foreach(s terrain terrain_dug things)          # the same vertices, seen from the sun
  add_custom_command(OUTPUT ${SPV}/${s}_shadow.h
    COMMAND ${GLSLANG} -V --target-env vulkan1.3 -DSHADOW -I${CMAKE_SOURCE_DIR}/shaders --vn ${s}_shadow -o ${SPV}/${s}_shadow.h ${CMAKE_SOURCE_DIR}/shaders/${s}.vert
    DEPENDS shaders/${s}.vert ${SHARED} VERBATIM)
  list(APPEND SPV_H ${SPV}/${s}_shadow.h)
endforeach()

# Our own code, watched while it runs: tools/dev/asan. "address,undefined" or "thread".
set(WW2_SANITIZE "" CACHE STRING "sanitizers for our own code")
set(OPT -O2)
if(WW2_SANITIZE)
  set(OPT -O1 -g -fno-omit-frame-pointer -fsanitize=${WW2_SANITIZE} -D_GLIBCXX_ASSERTIONS)
  if(WW2_SANITIZE MATCHES undefined)           # and numbers that do not fit where they go: every processor makes something else of them. What nobody has set is full of rubbish, not of zeros by luck
    list(APPEND OPT -ftrivial-auto-var-init=pattern -fsanitize=float-cast-overflow -fsanitize-recover=undefined,float-cast-overflow)
    add_link_options(-static-libasan -static-libubsan)
  endif()
  add_link_options(-fsanitize=${WW2_SANITIZE})
endif()

if(APPLE OR WIN32)                              # their libc++ names less than the GNU library does by accident, as in a browser
  add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include ${CMAKE_SOURCE_DIR}/web/std.hpp>")
endif()
if(WIN32)
  enable_language(RC)
  add_compile_definitions(_USE_MATH_DEFINES)    # M_PI
  add_link_options(-static -Wl,--stack,8388608) # nothing but what every Windows has; as much stack as on Linux, the threads take theirs from this too
endif()
if(APPLE OR WIN32 OR CMAKE_CROSSCOMPILING)        # nothing of the machine it was built on may be asked for on another
  include(src/zstd.cmake)
else()
  set(ZSTD libzstd.a)
endif()
set(OUR_FLAGS -Wall -Wextra -Wno-missing-field-initializers ${OPT})
include(src/areas.cmake)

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
  target_link_libraries(${p}_program PRIVATE ${AREAS})
  list(APPEND PROGRAMS ${p}_program)
endforeach()

if(APPLE)
  set(OWN_RUNTIME)                              # every Mac has the library of C++
elseif(WIN32)
  set(OWN_RUNTIME)                              # above, for all programs
else()
  set(OWN_RUNTIME -static-libstdc++ -static-libgcc)
endif()
if(WW2_VULKAN)
  file(GLOB VULKAN CONFIGURE_DEPENDS src/render/vulkan/*.cpp)
  add_executable(ww2 ${APP} ${VULKAN} ${SPV_H})
  target_include_directories(ww2 PRIVATE src ${SPV} ${stb_SOURCE_DIR} ${volk_SOURCE_DIR} ${vma_SOURCE_DIR}/include)
  target_link_libraries(ww2 PRIVATE ${AREAS} SDL3::SDL3 Vulkan::Headers ${CMAKE_DL_LIBS})
  target_link_options(ww2 PRIVATE ${OWN_RUNTIME})
  list(APPEND PROGRAMS ww2)
  if(WIN32)                                     # no black window behind it; an icon, and names of files in UTF-8
    set_target_properties(ww2 PROPERTIES WIN32_EXECUTABLE ON)
    target_sources(ww2 PRIVATE tools/windows/ww2.rc)
    include(tools/windows/app.cmake)            # WW2.zip out of it
  endif()
endif()

# On a Mac the system's sine and the way it starts threads win over ours in a library, as soon as a program asks for frameworks; over ours in an object they never do.
if(APPLE)
  set(OWN tools/mac/threads.cpp $<TARGET_OBJECTS:maths>)
endif()
foreach(t ${PROGRAMS})
  target_compile_options(${t} PRIVATE ${OUR_FLAGS})
  target_sources(${t} PRIVATE ${OWN})
endforeach()
install(TARGETS ${PROGRAMS} DESTINATION .)

# The same game drawn through WebGPU (docs/webgpu.md): out/ww2-webgpu, with WW2_WEBGPU=1 tools/dev/build. Dawn stands in for the browser.
option(WW2_WEBGPU "also build the game for WebGPU" ${APPLE})
if(WW2_WEBGPU)
  include(tools/webgpu/dawn.cmake)              # DAWN and DAWN_LIB
  find_package(Threads REQUIRED)
  set(WW2_WGSL "" CACHE PATH "the shaders as WGSL, wgsl_h/ of another build of the same commit")
  if(WW2_WGSL)
    set(WGSL ${WW2_WGSL})
    file(GLOB WGSL_H ${WGSL}/*.h)
  elseif(APPLE)
    message(FATAL_ERROR "Tint for Macs cannot read SPIR-V: the shaders have to be made on Linux, cmake --build BUILD --target wgsl_headers with -DWW2_WEBGPU=ON, and given as -DWW2_WGSL=FOLDER (docs/ports.md)")
  else()
    file(GLOB TINT ${DAWN}/lib64/libtint*.a)
    add_executable(wgsl tools/webgpu/wgsl.cpp)
    target_compile_definitions(wgsl PRIVATE NDEBUG DAWN_HAVE_UTILS_BUILD_CONFIG TINT_BUILD_SPV_READER=1 TINT_BUILD_WGSL_WRITER=1)
    target_compile_options(wgsl PRIVATE -w -fno-rtti)
    target_include_directories(wgsl SYSTEM PRIVATE ${DAWN}/include ${DAWN}/include/src ${DAWN}/include/src/tint)
    target_link_libraries(wgsl PRIVATE -Wl,--start-group ${TINT} ${DAWN_LIB} -Wl,--end-group Threads::Threads ${CMAKE_DL_LIBS})
    set(WGSL ${CMAKE_BINARY_DIR}/wgsl_h)
    file(MAKE_DIRECTORY ${WGSL})
    function(to_wgsl name file)                   # GLSL to SPIR-V as above but with WEB, then Tint
      if(file MATCHES "\\.vert$")
        list(APPEND ARGN -DVERTEX)
      endif()
      add_custom_command(OUTPUT ${WGSL}/${name}.h
        COMMAND ${GLSLANG} -V --quiet --target-env vulkan1.1 -DWEB ${ARGN} -I${CMAKE_SOURCE_DIR}/shaders -o ${WGSL}/${name}.spv ${CMAKE_SOURCE_DIR}/shaders/${file}
        COMMAND wgsl ${WGSL}/${name}.spv ${WGSL}/${name}.h ${name} ${WGSL}/${name}.wgsl
        DEPENDS shaders/${file} ${SHARED} wgsl VERBATIM)
    endfunction()
    foreach(s ${SHADERS})
      string(REPLACE "." "_" n ${s})
      to_wgsl(${n} ${s})
      list(APPEND WGSL_H ${WGSL}/${n}.h)
    endforeach()
    foreach(s terrain terrain_dug things)
      to_wgsl(${s}_shadow ${s}.vert -DSHADOW)
      list(APPEND WGSL_H ${WGSL}/${s}_shadow.h)
    endforeach()
    add_custom_target(wgsl_headers DEPENDS ${WGSL_H})              # all that the browser's build takes from this one
  endif()
  file(GLOB WEBGPU CONFIGURE_DEPENDS src/render/webgpu/*.cpp)
  add_executable(ww2-webgpu ${APP} ${WEBGPU} ${WGSL_H} ${OWN})
  target_include_directories(ww2-webgpu PRIVATE src ${WGSL} ${stb_SOURCE_DIR})
  target_include_directories(ww2-webgpu SYSTEM PRIVATE ${DAWN}/include)
  target_link_libraries(ww2-webgpu PRIVATE ${AREAS} SDL3::SDL3 ${DAWN_LIB} ${CMAKE_DL_LIBS} Threads::Threads)
  target_link_options(ww2-webgpu PRIVATE ${OWN_RUNTIME})
  target_compile_options(ww2-webgpu PRIVATE ${OUR_FLAGS})
  install(TARGETS ww2-webgpu DESTINATION .)
  if(APPLE)
    include(tools/mac/app.cmake)                # WW2.app out of it
  endif()
endif()
set_source_files_properties(src/render/vulkan/vma.cpp src/render/png.cpp PROPERTIES COMPILE_OPTIONS -w)
