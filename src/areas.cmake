# The areas of the game as libraries, for the native build (CMakeLists.txt) and the browser's (web/web.cmake) alike: a new one is named here and
# nowhere else. Set before: ZSTD, the library; OUR_FLAGS, the flags for our own code. After it: AREAS, what a program without a window links; APP, the
# sources of the game itself but for src/render/vulkan or webgpu.
include(src/maths/maths.cmake)                   # before all that works out the war
file(GLOB MAP CONFIGURE_DEPENDS src/map/*.cpp)
list(FILTER MAP EXCLUDE REGEX "/main_[^/]*\\.cpp$|/test_[^/]*\\.cpp$|/maptest\\.cpp$")
add_library(worldmap STATIC ${MAP})
target_link_libraries(worldmap PUBLIC maths ${ZSTD})
target_include_directories(worldmap PUBLIC src)
target_compile_options(worldmap PRIVATE ${OUR_FLAGS})

function(area name)                             # a library from src/<name>/
  file(GLOB f CONFIGURE_DEPENDS src/${name}/*.cpp)
  list(FILTER f EXCLUDE REGEX "/main_[^/]*\\.cpp$|/test_[^/]*\\.cpp$|/battle\\.cpp$|/sound/sound\\.cpp$")
  add_library(${name} STATIC ${f})
  target_include_directories(${name} PUBLIC src)
  target_compile_options(${name} PRIVATE ${OUR_FLAGS})
endfunction()
area(sim)                                       # the battle: depends on nothing but maths
target_link_libraries(sim PUBLIC maths)
include(src/sim/target.cmake)
area(scenario)                                  # joins the battle to the map
target_link_libraries(scenario PUBLIC sim worldmap)
area(nation)                                    # an economy: depends on nothing but maths
target_link_libraries(nation PUBLIC maths)
area(navy)                                      # ships and the sea: knows the map and nothing of the war on land
target_link_libraries(navy PUBLIC worldmap maths)
area(states)                                    # governments that decide: depends on nothing
target_link_libraries(states PUBLIC maths)
area(research)                                  # laboratories and doctrine: depends on nothing
target_link_libraries(research PUBLIC maths)
area(arsenal)                                   # what a weapon of one's own can do: takes the terms of a shot from src/sim/duel.hpp and nothing else
target_link_libraries(arsenal PUBLIC maths)
area(peace)                                     # how a war ends, and what comes after: docs/peace.md
target_link_libraries(peace PUBLIC states)
area(command)                                   # the sum by which one army is shared out: depends on nothing
target_link_libraries(command PUBLIC maths)
area(campaign)                                  # the whole theatre
target_link_libraries(campaign PUBLIC scenario sim nation peace states command research arsenal navy worldmap)
area(physics)                                   # what follows from a battle to be seen: docs/physics.md
target_link_libraries(physics PUBLIC sim worldmap maths)
area(sound)                                     # the mixer and what feeds it; the layer that needs SDL is part of the game
target_link_libraries(sound PUBLIC physics sim worldmap)
target_include_directories(sound SYSTEM PRIVATE ${stb_SOURCE_DIR})            # the decoder of the score
set_source_files_properties(src/sound/vorbis.cpp PROPERTIES COMPILE_OPTIONS -w)
set(AREAS sound physics campaign navy peace states command research arsenal nation scenario sim worldmap)
file(GLOB APP CONFIGURE_DEPENDS src/app/*.cpp src/render/*.cpp src/ui/*.cpp src/units/*.cpp src/sound/sound.cpp src/*/layer/*.cpp)
list(FILTER APP EXCLUDE REGEX "/main_[^/]*\\.cpp$|/test_[^/]*\\.cpp$")
