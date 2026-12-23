# Builds every MaplePad target and packs them into one UF2 for RP2040, RP2350A
# and RP2350B:
#
#   cmake -S unified -B build-unified -G Ninja
#   cmake --build build-unified
cmake_minimum_required(VERSION 3.12)
project(maplepad_unified NONE)

include(ExternalProject)
include(${CMAKE_CURRENT_LIST_DIR}/slots.cmake)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

function(add_firmware NAME PLATFORM BOARD SLOT)
  ExternalProject_Add(${NAME}
    SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/..
    BINARY_DIR ${CMAKE_BINARY_DIR}/${NAME}
    PREFIX ${CMAKE_BINARY_DIR}/external/${NAME}
    CMAKE_ARGS
      -DCMAKE_BUILD_TYPE=Release
      -DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}
      -DPICO_PLATFORM=${PLATFORM}
      -DPICO_BOARD=${BOARD}
      -DMAPLEPAD_FLASH_SLOT=${SLOT}
    BUILD_ALWAYS 1
    INSTALL_COMMAND ""
    ${ARGN})
endfunction()

add_firmware(rp2040 rp2040 pico 0)
add_firmware(rp2350a rp2350-arm-s pico2 ${MAPLEPAD_RP2350A_SLOT})
add_firmware(rp2350b rp2350-arm-s weact_studio_rp2350b_core ${MAPLEPAD_RP2350B_SLOT})

add_custom_target(unified ALL
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/make_uf2.py
    --rp2040 ${CMAKE_BINARY_DIR}/rp2040/MaplePad-2-RP2040.uf2
    --rp2350 ${CMAKE_BINARY_DIR}/rp2350a/boot_select.uf2
             ${CMAKE_BINARY_DIR}/rp2350a/MaplePad-2-RP2350.uf2
             ${CMAKE_BINARY_DIR}/rp2350b/MaplePad-2-RP2350.uf2
    --output ${CMAKE_BINARY_DIR}/MaplePad-2.uf2
  VERBATIM)
add_dependencies(unified rp2040 rp2350a rp2350b)
