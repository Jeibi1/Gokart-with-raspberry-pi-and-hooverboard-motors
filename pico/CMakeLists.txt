cmake_minimum_required(VERSION 3.13...3.27)

set(PICO_BOARD pico_w CACHE STRING "Placa")
include(pico_sdk_import.cmake)
project(gokart C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

# Controlador XInput (mandos tipo Xbox) para TinyUSB. Licencia MIT.
# Esta versión es la que corresponde al TinyUSB 0.18 de pico-sdk 2.3.1; las
# posteriores a marzo de 2026 necesitan un TinyUSB más nuevo.
include(FetchContent)
FetchContent_Declare(tusb_xinput
    GIT_REPOSITORY https://github.com/Ryzee119/tusb_xinput.git
    GIT_TAG cfd83ba9b0809cf69f7b63d351f44ff73ebd0e30
    SOURCE_SUBDIR no-usar) # se compila aquí abajo, no con su CMakeLists
FetchContent_MakeAvailable(tusb_xinput)

add_executable(gokart
    src/main.c
    src/drive.c
    src/hid_gamepad.c
    src/hover_link.c
    src/usb_gamepad.c
    ${tusb_xinput_SOURCE_DIR}/xinput_host.c)
target_include_directories(gokart PRIVATE src ${tusb_xinput_SOURCE_DIR})
target_compile_options(gokart PRIVATE $<$<COMPILE_LANGUAGE:C>:-Wall -Wextra>
    # Falla si el controlador XInput no coincide con la versión de TinyUSB.
    $<$<COMPILE_LANGUAGE:C>:-Werror=incompatible-pointer-types>)
target_link_libraries(gokart PRIVATE
    pico_stdlib
    pico_cyw43_arch_none
    hardware_uart
    hardware_watchdog
    tinyusb_host)

# El USB lo ocupa el mando, así que los mensajes salen por GP0 (UART0, 115200).
pico_enable_stdio_usb(gokart 0)
pico_enable_stdio_uart(gokart 1)
pico_add_extra_outputs(gokart)
