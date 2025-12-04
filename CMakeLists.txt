cmake_minimum_required(VERSION 3.10)
project(rpi_monitor VERSION 1.0.0 LANGUAGES C)

# Compilator settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMKAE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Werror")

# Two versions of make
add_subdirectory(src/server)
add_subdirectory(src/client)