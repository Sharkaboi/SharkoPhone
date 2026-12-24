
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
            adc/adc.c
            keys/keys.c
            i2c/i2c.c
            oled/oled.c
            audio/audio.c
            buttons/buttons.c
            demo/demo.c
            encoder/encoder.c
            menu/menu.c
            touch/touch.c
            backing/backing.c
            led/led.c
)
# Give up on a stuck I2C bus (bad wiring) instead of waiting forever.
mcux_add_configuration(CC "-DI2C_RETRY_TIMES=10000U")
mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
mcux_add_config_mex_path( PATH ${board} )
mcux_add_include(INCLUDES .)
