# WW2.app and WW2.zip in the build folder: cmake --build BUILD --target app. The game's own files go into it, the map does not (docs/ports.md).
# Signed for nobody (codesign -s -): without that much a Mac with Apple's processor starts nothing at all.
set(BUNDLE ${CMAKE_BINARY_DIR}/WW2.app)
configure_file(tools/mac/Info.plist ${CMAKE_BINARY_DIR}/Info.plist)
add_custom_target(app
  COMMAND ${CMAKE_COMMAND} -E rm -rf ${BUNDLE} ${CMAKE_BINARY_DIR}/WW2.zip
  COMMAND ${CMAKE_COMMAND} -E make_directory ${BUNDLE}/Contents/MacOS ${BUNDLE}/Contents/Resources
  COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:ww2-webgpu> ${BUNDLE}/Contents/MacOS/WW2
  COMMAND strip -x ${BUNDLE}/Contents/MacOS/WW2
  COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_BINARY_DIR}/Info.plist ${BUNDLE}/Contents/Info.plist
  COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_SOURCE_DIR}/tools/mac/ww2.icns ${BUNDLE}/Contents/Resources/ww2.icns
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/data ${BUNDLE}/Contents/Resources/data
  COMMAND codesign --force -s - ${BUNDLE}
  COMMAND codesign --verify --strict ${BUNDLE}
  COMMAND ditto -c -k --keepParent ${BUNDLE} ${CMAKE_BINARY_DIR}/WW2.zip
  DEPENDS ww2-webgpu VERBATIM)
