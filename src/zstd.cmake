# zstd out of its own sources, where the system's library is not there or must not be asked for: a browser, a Mac, Windows. Sets ZSTD.
FetchContent_Declare(zstd GIT_REPOSITORY https://github.com/facebook/zstd GIT_TAG v1.5.7 GIT_SHALLOW ON SYSTEM SOURCE_SUBDIR none)
FetchContent_MakeAvailable(zstd)
file(GLOB Z ${zstd_SOURCE_DIR}/lib/common/*.c ${zstd_SOURCE_DIR}/lib/decompress/*.c ${zstd_SOURCE_DIR}/lib/compress/*.c)
add_library(zstd STATIC ${Z})
target_compile_definitions(zstd PRIVATE ZSTD_DISABLE_ASM)
target_include_directories(zstd SYSTEM PUBLIC ${zstd_SOURCE_DIR}/lib)
set(ZSTD zstd)
