cmake_minimum_required(VERSION 3.24)
project(Nova16 C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
fetchcontent_declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.4.20
  GIT_SHALLOW TRUE
)
fetchcontent_makeavailable(SDL3)

add_executable(assembler assembler/assembler.cpp)
target_include_directories(assembler PRIVATE assembler)

add_executable(emulator
  emulator/audio.cpp
  emulator/cycle.cpp
  emulator/emulator.cpp
  emulator/init.cpp
  emulator/input.cpp
  emulator/jump_hle.cpp
  emulator/load_bios.cpp
  emulator/load_cart.cpp
  emulator/render.cpp
  emulator/run_debug.cpp
  emulator/run_normal.cpp
  emulator/st_ld.cpp
  emulator/firmware.cpp
)
target_include_directories(emulator PRIVATE emulator)
target_link_libraries(emulator PRIVATE SDL3::SDL3)

target_compile_options(emulator PRIVATE
  -O3
  -march=native
  -flto=auto
  -fno-plt
  -fno-exceptions
  -fno-rtti
  -funroll-loops
  -falign-functions=32
  -falign-loops=32
  -falign-jumps=32
  -fno-semantic-interposition
  -fno-stack-protector
  --param=inline-unit-growth=60
  -DNDEBUG
)
target_link_options(emulator PRIVATE -flto=auto)

add_executable(cartridge_creator cartridge_creator/cartridge_creator.cpp)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_custom_command(
  OUTPUT "${CMAKE_BINARY_DIR}/bios.bin"
  COMMAND ${Python3_EXECUTABLE} "${CMAKE_SOURCE_DIR}/system/bios_gen.py"
          "${CMAKE_BINARY_DIR}/bios.bin"
  DEPENDS "${CMAKE_SOURCE_DIR}/system/bios_gen.py"
  COMMENT "Generating BIOS"
)

add_custom_target(build_bios ALL DEPENDS "${CMAKE_BINARY_DIR}/bios.bin")
add_dependencies(emulator build_bios)
