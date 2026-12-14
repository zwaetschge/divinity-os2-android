# libmain.so: Dual-mode Win64 runtime + Direct3D 11 (DXVK Native) + Clean-Room Cranelift Lazy JIT
# (0 lifted game functions/symbols in the APK; Self-Build AOT bundle supported via jit/src/bin/aot_compile.rs).
cmake_minimum_required(VERSION 3.22)
project(dos2recomp C CXX)
add_link_options("-Wl,-z,max-page-size=16384")
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
option(HP_LAZY_JIT "Build clean-room Lazy-JIT edition (0 lifted symbols)" ON)
set(DXVK_SOURCE "${ROOT}/build/dxvk-src" CACHE PATH "DXVK prepared by gfx/dxvk/prepare.py + shaders.py")
set(DOS2_JIT_LIB "${ROOT}/jit/target/aarch64-linux-android/release/libdos2jit.a" CACHE FILEPATH "Rust Cranelift JIT static library")

# SDL3 (shared: SDLActivity loads libSDL3.so itself)
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(${ROOT}/third_party/SDL3-3.2.12 sdl3)

# DXVK native 1.9.2b (d3d11 + dxgi), Android WSI
add_subdirectory(${ROOT}/gfx/dxvk dxvk)

# Optional libadrenotools (BSD-2-Clause) for on-demand DD-Turnip-Emu & custom Vulkan drivers
set(HP_HAVE_ADRENOTOOLS OFF)
if(EXISTS ${ROOT}/third_party/libadrenotools/CMakeLists.txt)
  add_subdirectory(${ROOT}/third_party/libadrenotools adrenotools)
  set(HP_HAVE_ADRENOTOOLS ON)
endif()

if(NOT EXISTS "${DOS2_JIT_LIB}")
  message(FATAL_ERROR "Missing ${DOS2_JIT_LIB}; build jit/ with cargo build --release --target aarch64-linux-android --lib first")
endif()

file(GLOB RT_SOURCES CONFIGURE_DEPENDS ${ROOT}/runtime/src/*.c)
add_library(main SHARED
    ${CMAKE_CURRENT_SOURCE_DIR}/android_main.c
    ${CMAKE_CURRENT_SOURCE_DIR}/vk_driver.cpp
    ${RT_SOURCES}
    ${ROOT}/runtime/include/eh64.c
    ${ROOT}/gfx/hp_d3d11.cpp)
target_include_directories(main PRIVATE ${ROOT}/runtime/include ${ROOT}/runtime/src ${ROOT}/third_party/stb)
# ARMv8.0-A baseline + -moutline-atomics for broad arm64-v8a compatibility (Adreno 6xx/7xx/8xx, Mali, Xclipse)
# -fsigned-char: plain char is unsigned on arm64 but signed on the x86 host the runtime was developed on.
target_compile_options(main PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-O2 -march=armv8-a -moutline-atomics -g -fwrapv -fno-strict-aliasing -ffp-contract=off -fsigned-char -Wno-unused-function>
    $<$<COMPILE_LANGUAGE:CXX>:-O2 -march=armv8-a -moutline-atomics -std=c++17 -w>)
target_compile_definitions(main PRIVATE W64_LAZY_JIT=1)
target_link_libraries(main PRIVATE "${DOS2_JIT_LIB}")
if(HP_HAVE_ADRENOTOOLS)
  target_compile_definitions(main PRIVATE HP_ADRENOTOOLS=1)
  target_link_libraries(main PRIVATE adrenotools)
  target_link_options(main PRIVATE "-Wl,--exclude-libs,libadrenotools.a:liblinkernsbypass.a")
endif()
target_link_libraries(main PRIVATE SDL3::SDL3-shared hp_dxvk vulkan log android m dl)
target_link_options(main PRIVATE "-Wl,-z,max-page-size=16384")
set_target_properties(main PROPERTIES LINKER_LANGUAGE CXX)
