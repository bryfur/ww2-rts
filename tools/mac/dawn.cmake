# Dawn for a Mac, the same release as on Linux (docs/webgpu.md), fetched and checked: sets DAWN (headers, and Tint for the shaders) and DAWN_LIB.
# Two packages, because the library in the first asks for macOS 26; the one for Xcode is the same code for macOS 12 and later.
set(DAWN_COMMIT 3ccc7b5f11c6c27abf73da9740ee0e2210f41c84)
set(AT https://github.com/google/dawn/releases/download/v20261218.113410)
FetchContent_Declare(dawn URL ${AT}/Dawn-${DAWN_COMMIT}-macos-latest-Release.tar.gz
  URL_HASH SHA256=f3e8ca4a36e417192e5e064aa9347975b00972b6a24472336074a4c44012bfd7 DOWNLOAD_EXTRACT_TIMESTAMP ON SOURCE_SUBDIR none)
FetchContent_Declare(dawnxc URL ${AT}/dawn-apple-${DAWN_COMMIT}.xcframework.tar.gz
  URL_HASH SHA256=d77050fda7e4eda33447a4721d95e9f4c0945b114f622bc6b3203a788383dfbb DOWNLOAD_EXTRACT_TIMESTAMP ON SOURCE_SUBDIR none)
FetchContent_MakeAvailable(dawn dawnxc)
set(DAWN ${dawn_SOURCE_DIR})
# One header that Tint's own include and that the release forgets.
file(DOWNLOAD https://raw.githubusercontent.com/google/dawn/${DAWN_COMMIT}/src/utils/compiler.h ${DAWN}/include/src/src/utils/compiler.h
  EXPECTED_HASH SHA256=da2f06fe146a5ac645e0b7f74a697895f107debd337f1f7ee59e2679f83d834a)
set(DAWN_LIB ${dawnxc_SOURCE_DIR}/macos-arm64_x86_64/libwebgpu_dawn.a
  "-framework Foundation" "-framework IOSurface" "-framework QuartzCore" "-framework Cocoa" "-framework IOKit" "-framework Metal")
