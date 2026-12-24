# The library `maths`: see README. Included by CMakeLists.txt, and by the browser's build.
set(SAME sin cos tan sincos asin acos atan atan2 exp exp2 log log2 log10 pow cbrt hypot)
file(GLOB f CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/*.c)
add_library(maths STATIC ${f})
target_compile_options(maths PRIVATE -O2 -w -fno-builtin -fno-math-errno -fvisibility=hidden)        # hidden: no driver or other library gets to see them
target_compile_definitions(maths PRIVATE hidden= _GNU_SOURCE)
target_compile_options(maths PRIVATE -U__FP_FAST_FMA -U__FP_FAST_FMAF)       # log, log2 and pow go another way where a processor multiplies and adds in one (arm64), and end in another last bit
foreach(n ${SAME})
  target_compile_options(maths INTERFACE -fno-builtin-${n} -fno-builtin-${n}f)
endforeach()
target_compile_options(maths PUBLIC -ffp-contract=off -fno-fast-math)
if(APPLE)                                       # its compiler thinks these calls touch no errno, hence may be joined and replaced (__sincosf_stret)
  target_compile_options(maths PUBLIC -fmath-errno)
elseif(WIN32)                                   # its headers hold versions of their own of some of them
  target_compile_definitions(maths PUBLIC __CRT__NO_INLINE)
endif()
