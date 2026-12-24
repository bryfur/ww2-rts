# WW2/ and WW2.zip in the build folder: cmake --build BUILD --target app. The program and its files; the map belongs into WW2/map (docs/ports.md).
add_custom_target(app
  COMMAND ${CMAKE_COMMAND} -E rm -rf WW2 WW2.zip
  COMMAND ${CMAKE_COMMAND} -E make_directory WW2/map
  COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:ww2> WW2/ww2.exe
  COMMAND ${CMAKE_STRIP} WW2/ww2.exe
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/data WW2/data
  COMMAND ${CMAKE_COMMAND} -E tar cf WW2.zip --format=zip WW2
  WORKING_DIRECTORY ${CMAKE_BINARY_DIR} DEPENDS ww2 VERBATIM)
