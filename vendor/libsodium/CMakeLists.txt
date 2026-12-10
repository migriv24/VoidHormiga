# libsodium 1.0.22 built from its vendored source on every platform (Q67, closed
# 2026-12-08). The recipe is libsodium's own build.zig, translated: every .c and
# .S file under src/libsodium, the same compiler flags, and the same defines per
# operating system and CPU. version.h is the one libsodium ships for builds
# without autotools (builds/msvc/version.h).
#
# One version everywhere is the point: 1.0.22 is the first with crypto_kem_*
# (X-Wing, ML-KEM-768), which the post-quantum work needs on the desktop, on a
# station and on a phone alike. See README.md here for where the source came
# from and how its signature was checked.
cmake_minimum_required(VERSION 3.20)

if(NOT CMAKE_C_COMPILER_LOADED)
  enable_language(C)
endif()

set(SODIUM_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/libsodium)
file(GLOB_RECURSE SODIUM_C ${SODIUM_SRC}/*.c)

set(SODIUM_ASM "")
set(SODIUM_X86_64 OFF)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
  set(SODIUM_X86_64 ON)
endif()
# The amd64 assembly (sandy2x, salsa20 xmm6) is used where build.zig uses it:
# x86-64 and not Windows. Elsewhere those files compile to nothing anyway.
if(SODIUM_X86_64 AND NOT WIN32 AND NOT MSVC)
  enable_language(ASM)
  file(GLOB_RECURSE SODIUM_ASM ${SODIUM_SRC}/*.S)
endif()

add_library(sodium STATIC ${SODIUM_C} ${SODIUM_ASM})
target_include_directories(sodium
  PUBLIC ${SODIUM_SRC}/include
  PRIVATE ${SODIUM_SRC}/include/sodium)
target_compile_definitions(sodium PUBLIC SODIUM_STATIC=1)
set_target_properties(sodium PROPERTIES POSITION_INDEPENDENT_CODE ON C_STANDARD 99)

target_compile_definitions(sodium PRIVATE
  _GNU_SOURCE=1 CONFIGURED=1 DEV_MODE=1 HAVE_ATOMIC_OPS=1 HAVE_C11_MEMORY_FENCES=1
  HAVE_GCC_MEMORY_FENCES=1 HAVE_INLINE_ASM=1 HAVE_INTTYPES_H=1 HAVE_STDINT_H=1 HAVE_TI_MODE=1)

include(TestBigEndian)
test_big_endian(SODIUM_BIG_ENDIAN)
if(SODIUM_BIG_ENDIAN)
  target_compile_definitions(sodium PRIVATE NATIVE_BIG_ENDIAN=1)
else()
  target_compile_definitions(sodium PRIVATE NATIVE_LITTLE_ENDIAN=1)
endif()

if(WIN32)
  target_compile_definitions(sodium PRIVATE HAVE_RAISE=1 HAVE_SYS_PARAM_H=1)
elseif(APPLE)
  target_compile_definitions(sodium PRIVATE
    ASM_HIDE_SYMBOL=.private_extern TLS=_Thread_local
    HAVE_ARC4RANDOM=1 HAVE_ARC4RANDOM_BUF=1 HAVE_CATCHABLE_ABRT=1 HAVE_CATCHABLE_SEGV=1
    HAVE_CLOCK_GETTIME=1 HAVE_GETENTROPY=1 HAVE_GETPID=1 HAVE_MADVISE=1 HAVE_MEMSET_S=1
    HAVE_MLOCK=1 HAVE_MMAP=1 HAVE_MPROTECT=1 HAVE_NANOSLEEP=1 HAVE_POSIX_MEMALIGN=1
    HAVE_PTHREAD=1 HAVE_PTHREAD_PRIO_INHERIT=1 HAVE_RAISE=1 HAVE_SYSCONF=1
    HAVE_SYS_MMAN_H=1 HAVE_SYS_PARAM_H=1 HAVE_SYS_RANDOM_H=1 HAVE_WEAK_SYMBOLS=1)
else()  # Linux and Android
  target_compile_definitions(sodium PRIVATE
    ASM_HIDE_SYMBOL=.hidden TLS=_Thread_local
    HAVE_CATCHABLE_ABRT=1 HAVE_CATCHABLE_SEGV=1 HAVE_CLOCK_GETTIME=1 HAVE_GETPID=1
    HAVE_MADVISE=1 HAVE_MLOCK=1 HAVE_MMAP=1 HAVE_MPROTECT=1 HAVE_NANOSLEEP=1
    HAVE_POSIX_MEMALIGN=1 HAVE_PTHREAD=1 HAVE_RAISE=1 HAVE_SYSCONF=1
    HAVE_SYS_AUXV_H=1 HAVE_SYS_MMAN_H=1 HAVE_SYS_PARAM_H=1 HAVE_SYS_RANDOM_H=1
    HAVE_WEAK_SYMBOLS=1)
  # Android's API 26 has no pthread_mutexattr_setprotocol
  if(NOT ANDROID)
    target_compile_definitions(sodium PRIVATE HAVE_PTHREAD_PRIO_INHERIT=1)
  endif()
  find_package(Threads)
  if(Threads_FOUND)
    target_link_libraries(sodium PUBLIC Threads::Threads)
  endif()
endif()

if(SODIUM_X86_64)
  if(NOT WIN32)
    target_compile_definitions(sodium PRIVATE HAVE_AMD64_ASM=1 HAVE_AVX_ASM=1)
  endif()
  target_compile_definitions(sodium PRIVATE
    HAVE_CPUID=1 HAVE_MMINTRIN_H=1 HAVE_EMMINTRIN_H=1 HAVE_PMMINTRIN_H=1 HAVE_TMMINTRIN_H=1
    HAVE_SMMINTRIN_H=1 HAVE_AVXINTRIN_H=1 HAVE_AVX2INTRIN_H=1 HAVE_AVX512FINTRIN_H=1
    HAVE_WMMINTRIN_H=1 HAVE_RDRAND=1)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
  target_compile_definitions(sodium PRIVATE HAVE_ARMCRYPTO=1)
endif()

if(NOT MSVC)
  target_compile_options(sodium PRIVATE
    -O2 -fvisibility=hidden -fno-strict-aliasing -fno-strict-overflow -fwrapv
    -flax-vector-conversions -Werror=vla -Wno-unknown-pragmas -w)
endif()
