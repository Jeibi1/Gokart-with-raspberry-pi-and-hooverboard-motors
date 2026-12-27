# Pruebas de la lógica en la computadora, sin Pico:
#   cmake -S pico/test -B build/test && cmake --build build/test && ctest --test-dir build/test
cmake_minimum_required(VERSION 3.13...3.27)
project(gokart_test C)
set(CMAKE_C_STANDARD 11)
enable_testing()
add_executable(gokart_test test.c ../src/drive.c ../src/hid_gamepad.c ../src/hover_link.c)
target_include_directories(gokart_test PRIVATE ../src)
target_compile_options(gokart_test PRIVATE -Wall -Wextra -Werror -fsanitize=address,undefined)
target_link_options(gokart_test PRIVATE -fsanitize=address,undefined)
add_test(NAME gokart COMMAND gokart_test)
