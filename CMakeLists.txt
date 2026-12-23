# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
cmake_minimum_required(VERSION 3.12)

set(PICO_BOARD pico2 CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(maplepad C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

pico_sdk_init()

add_executable(maplepad)

# code size or speed
target_compile_options(maplepad PRIVATE -Os)

if(PICO_PLATFORM MATCHES "^rp2350")
        set(MAPLE_RX_PIO ${CMAKE_CURRENT_LIST_DIR}/src/maple/maple_rx.pio)
        set(MAPLEPAD_MCU_NAME RP2350)
elseif(PICO_PLATFORM MATCHES "^rp2040")
        set(MAPLE_RX_PIO ${CMAKE_CURRENT_LIST_DIR}/src/maple/maple_rx_rp2040.pio)
        set(MAPLEPAD_MCU_NAME RP2040)
else()
        message(FATAL_ERROR "MaplePad supports only RP2040 and RP2350")
endif()

set_target_properties(maplepad PROPERTIES OUTPUT_NAME
        "MaplePad-2-${MAPLEPAD_MCU_NAME}")

pico_add_extra_outputs(maplepad)

pico_generate_pio_header(maplepad ${MAPLE_RX_PIO})
pico_generate_pio_header(maplepad ${CMAKE_CURRENT_LIST_DIR}/src/maple/maple_tx.pio)
pico_generate_pio_header(maplepad ${CMAKE_CURRENT_LIST_DIR}/src/mic/i2s.pio)
target_sources(maplepad PRIVATE src/mic/mic.c src/mic/inmp441.c src/mic/i2s.c)

target_sources(maplepad PRIVATE
        src/main.c src/maple.c src/controller.c src/vmu/vmu.c
        src/vmu/vmu_lcd.c src/vmu/vmu_timer.c src/vmu/rv3028.c src/rumble.c src/settings.c
        src/vmu/format.c src/display/display.c
        src/display/ssd1331.c src/display/ssd1306.c
        src/display/font.c src/menu.c
        src/maple/maple_transport.c src/maple/maple_frame.c
        src/maple/reply.c)

target_include_directories(maplepad PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src)
target_sources(maplepad PRIVATE lib/pickaxes/src/axes.c)
target_include_directories(maplepad PRIVATE ${CMAKE_CURRENT_LIST_DIR}/lib/pickaxes/include)


target_link_libraries(maplepad PRIVATE
        pico_stdlib
        pico_multicore
        pico_time
        pico_rand
        hardware_adc
        hardware_pio
        hardware_dma
        hardware_pwm
        hardware_timer
        hardware_i2c
        hardware_spi
        hardware_flash
        )

pico_enable_stdio_usb(maplepad 0)
pico_enable_stdio_uart(maplepad 0)

pico_set_binary_type(maplepad copy_to_ram)

# set only by unified/CMakeLists.txt, which installs both RP2350 images side by side
set(MAPLEPAD_FLASH_SLOT 0 CACHE STRING "Flash offset of this image in the unified UF2; 0 for a standalone image")

if(MAPLEPAD_FLASH_SLOT)
        include(${CMAKE_CURRENT_LIST_DIR}/unified/slots.cmake)
        configure_file(unified/pico_flash_region.ld.in ${CMAKE_CURRENT_BINARY_DIR}/slot/pico_flash_region.ld @ONLY)
        pico_add_linker_script_override_path(maplepad ${CMAKE_CURRENT_BINARY_DIR}/slot FILES pico_flash_region.ld)
        target_compile_definitions(maplepad PRIVATE MAPLEPAD_FLASH_SLOT=${MAPLEPAD_FLASH_SLOT})

        add_executable(boot_select unified/boot_select.S)
        target_link_libraries(boot_select PRIVATE pico_base_headers hardware_regs boot_picobin_headers)
        target_compile_definitions(boot_select PRIVATE
                MAPLEPAD_RP2350A_SLOT=${MAPLEPAD_RP2350A_SLOT} MAPLEPAD_RP2350B_SLOT=${MAPLEPAD_RP2350B_SLOT})
        target_link_options(boot_select PRIVATE -nostdlib -nostartfiles "LINKER:-T${CMAKE_CURRENT_LIST_DIR}/unified/boot_select.ld")
        set_target_properties(boot_select PROPERTIES LINK_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/unified/boot_select.ld)
        pico_add_extra_outputs(boot_select)
endif()
target_link_options(maplepad PRIVATE "LINKER:--print-memory-usage")
