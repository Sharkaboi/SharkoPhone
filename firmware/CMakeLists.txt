
# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22.0)

cmake_path(APPEND conf_file_path ${CMAKE_CURRENT_LIST_DIR} ${board} prj.conf)
set(CONF_FILE ${conf_file_path} ${CONF_FILE})
include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(firmware LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/demo_apps/hello_world)

include(${SdkRootDirPath}/CMakeLists.txt)


include(${board}/board_files.cmake)

mcux_add_source(
    SOURCES main.c
            inputs/inputs.c
            adc/adc.c
            keys/keys.c
            i2c/i2c.c
            oled/oled.c
            ui/ui.c
            audio/audio.c
            buttons/buttons.c
            demo/demo.c
            encoder/encoder.c
            menu/menu.c
            touch/touch.c
            backing/backing.c
            sd/sd.c
            samples/samples.c
            led/led.c
            screensaver/screensaver.c
            usb/usb_mode.c
            usb/drive.c
            usb/sound.c
)
# FatFs reads the SD card's file system. Its settings are in sd/ffconf.h.
mcux_add_source(BASE_PATH ${SdkRootDirPath}/middleware/fatfs/source SOURCES ff.c ffunicode.c)
mcux_add_include(BASE_PATH ${SdkRootDirPath}/middleware/fatfs/source INCLUDES .)
mcux_add_include(INCLUDES sd)
# Give up on a stuck I2C bus (bad wiring) instead of waiting forever.
mcux_add_configuration(CC "-DI2C_RETRY_TIMES=10000U")
# USB library without an operating system; its interrupts nest on the audio's: 2 KB of stack is too little.
mcux_add_macro(CC "-DUSB_STACK_BM")
mcux_add_armgcc_configuration(LD "-Xlinker --defsym=__stack_size__=0x1000")
mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
mcux_add_config_mex_path( PATH ${board} )
mcux_add_include(INCLUDES .)
