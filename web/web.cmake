# The game for a browser, and some of the programs without a window for node, to compare their results with the native ones.
# Included by CMakeLists.txt when emcmake runs it. HOST is a finished native build folder: its shaders are taken from there.
FetchContent_Declare(zstd GIT_REPOSITORY https://github.com/facebook/zstd GIT_TAG v1.5.7 GIT_SHALLOW ON SYSTEM SOURCE_SUBDIR none)
add_compile_options(-pthread -O2 -Wno-pthreads-mem-growth)
add_link_options(-pthread -O2 -Wno-pthreads-mem-growth)
FetchContent_MakeAvailable(SDL3 stb zstd)
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include ${CMAKE_SOURCE_DIR}/web/std.hpp>")
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(PORT "/home/bryan/ww2-data/web/emdawn/emdawnwebgpu_pkg/emdawnwebgpu.port.py" CACHE FILEPATH "Dawn's bindings for Emscripten")
set(HOST "" CACHE PATH "native build folder with wgsl_h/")

file(GLOB Z ${zstd_SOURCE_DIR}/lib/common/*.c ${zstd_SOURCE_DIR}/lib/decompress/*.c ${zstd_SOURCE_DIR}/lib/compress/*.c)
add_library(zstd STATIC ${Z})
target_compile_definitions(zstd PRIVATE ZSTD_DISABLE_ASM)
target_include_directories(zstd SYSTEM PUBLIC ${zstd_SOURCE_DIR}/lib)

set(WARN -Wall -Wextra -Wno-missing-field-initializers)
include(src/maths/maths.cmake)
add_library(worldmap STATIC src/map/world.cpp src/map/things.cpp src/map/bridges.cpp src/map/parts.cpp src/map/weather.cpp src/map/source.cpp src/map/less.cpp)
target_link_libraries(worldmap PUBLIC maths zstd)
target_include_directories(worldmap PUBLIC src)
function(area name)
  file(GLOB f CONFIGURE_DEPENDS src/${name}/*.cpp)
  list(FILTER f EXCLUDE REGEX "/main_[^/]*\\.cpp$|/test_[^/]*\\.cpp$|/battle\\.cpp$|/sound/sound\\.cpp$")
  add_library(${name} STATIC ${f})
  target_include_directories(${name} PUBLIC src)
  target_compile_options(${name} PRIVATE ${WARN})
endfunction()
foreach(a sim scenario nation campaign physics sound)
  area(${a})
endforeach()
target_link_libraries(sim PUBLIC maths)
include(src/sim/target.cmake)
target_link_libraries(nation PUBLIC maths)
target_link_libraries(scenario PUBLIC sim worldmap)
target_link_libraries(campaign PUBLIC scenario sim nation worldmap)
target_link_libraries(physics PUBLIC sim worldmap maths)
target_link_libraries(sound PUBLIC physics sim worldmap)

file(GLOB APP CONFIGURE_DEPENDS src/app/*.cpp src/render/*.cpp src/render/webgpu/*.cpp src/web/*.cpp src/ui/*.cpp src/units/*.cpp src/sound/sound.cpp src/nation/layer/*.cpp src/campaign/layer/*.cpp src/physics/layer/*.cpp)
list(FILTER APP EXCLUDE REGEX "/main_[^/]*\\.cpp$|/test_[^/]*\\.cpp$")
add_executable(ww2 ${APP})
target_include_directories(ww2 PRIVATE src ${HOST}/wgsl_h ${stb_SOURCE_DIR})
target_compile_options(ww2 PRIVATE ${WARN} --use-port=${PORT})
target_link_libraries(ww2 PRIVATE sound campaign nation scenario sim worldmap SDL3::SDL3)
target_link_options(ww2 PRIVATE --use-port=${PORT} -lidbfs.js
  -sPROXY_TO_PTHREAD -sOFFSCREENCANVAS_SUPPORT -sOFFSCREENCANVASES_TO_PTHREAD=\#canvas     # the game lives in a worker, where it may wait
  -sPTHREAD_POOL_SIZE=8 -sSTACK_SIZE=8MB -sDEFAULT_PTHREAD_STACK_SIZE=2MB
  -sINITIAL_MEMORY=768MB -sALLOW_MEMORY_GROWTH -sMAXIMUM_MEMORY=4GB
  -sEXIT_RUNTIME=0 -sFORCE_FILESYSTEM -sEXPORTED_RUNTIME_METHODS=FS,IDBFS,ENV,addRunDependency,removeRunDependency)
set_target_properties(ww2 PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/web)

# For node: the war without a window. Files come straight from the disk.
add_executable(hashes src/web/main_hashes.cpp src/web/source.cpp)
target_link_libraries(hashes PRIVATE campaign nation scenario sim worldmap)
target_link_options(hashes PRIVATE -sPROXY_TO_PTHREAD -sEXIT_RUNTIME=1 -sPTHREAD_POOL_SIZE=8 -sSTACK_SIZE=8MB -sDEFAULT_PTHREAD_STACK_SIZE=2MB
  -sINITIAL_MEMORY=256MB -sALLOW_MEMORY_GROWTH -sMAXIMUM_MEMORY=4GB -sENVIRONMENT=node,worker -sNODERAWFS)
