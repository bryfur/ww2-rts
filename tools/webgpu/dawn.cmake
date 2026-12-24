# Dawn, the release of docs/webgpu.md: sets DAWN (its folder: headers, and Tint for the shaders) and DAWN_LIB (what a program links). Fetched and checked where it is not given.
set(DAWN_COMMIT 3ccc7b5f11c6c27abf73da9740ee0e2210f41c84)
set(DAWN_AT https://github.com/google/dawn/releases/download/v20261218.113410)
if(APPLE)
  # Two packages: the headers of the usual one, whose library asks for macOS 26, and the library made for Xcode, the same code for macOS 12 and later.
  FetchContent_Declare(dawn URL ${DAWN_AT}/Dawn-${DAWN_COMMIT}-macos-latest-Release.tar.gz
    URL_HASH SHA256=f3e8ca4a36e417192e5e064aa9347975b00972b6a24472336074a4c44012bfd7 DOWNLOAD_EXTRACT_TIMESTAMP ON SOURCE_SUBDIR none)
  FetchContent_Declare(dawnxc URL ${DAWN_AT}/dawn-apple-${DAWN_COMMIT}.xcframework.tar.gz
    URL_HASH SHA256=d77050fda7e4eda33447a4721d95e9f4c0945b114f622bc6b3203a788383dfbb DOWNLOAD_EXTRACT_TIMESTAMP ON SOURCE_SUBDIR none)
  FetchContent_MakeAvailable(dawn dawnxc)
  set(DAWN ${dawn_SOURCE_DIR})
  set(DAWN_LIB ${dawnxc_SOURCE_DIR}/macos-arm64_x86_64/libwebgpu_dawn.a
    "-framework Foundation" "-framework IOSurface" "-framework QuartzCore" "-framework Cocoa" "-framework IOKit" "-framework Metal")
  return()
endif()
set(DAWN "/home/bryan/ww2-data/web/dawn-20261218" CACHE PATH "Dawn's release, unpacked; fetched if it is not there")
if(NOT EXISTS ${DAWN}/include)
  FetchContent_Declare(dawn URL ${DAWN_AT}/Dawn-${DAWN_COMMIT}-ubuntu-latest-Release.tar.gz
    URL_HASH SHA256=977e51bfdd7f49a0cf79c942ea475f4a756084b87584571c0edb7cf86b2cf9fd DOWNLOAD_EXTRACT_TIMESTAMP ON SOURCE_SUBDIR none)
  FetchContent_MakeAvailable(dawn)
  set(DAWN ${dawn_SOURCE_DIR})
  # One header that Tint's own include and that the release forgets.
  file(DOWNLOAD https://raw.githubusercontent.com/google/dawn/${DAWN_COMMIT}/src/utils/compiler.h ${DAWN}/include/src/src/utils/compiler.h
    EXPECTED_HASH SHA256=da2f06fe146a5ac645e0b7f74a697895f107debd337f1f7ee59e2679f83d834a)
endif()
set(DAWN_LIB ${DAWN}/lib64/libwebgpu_dawn.a)
