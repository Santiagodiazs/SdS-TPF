cmake_minimum_required(VERSION 3.10)
project(SdS_TPF LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_library(embarque_core src/Simulacion.cpp src/Estrategias.cpp)
target_include_directories(embarque_core PUBLIC src)
target_compile_features(embarque_core PUBLIC cxx_std_17)

add_executable(embarque src/main.cpp)
target_link_libraries(embarque PRIVATE embarque_core)

if(NOT MSVC)
    target_compile_options(embarque_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(embarque PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Verificaciones (no forman parte de la entrega). Compila el motor con los assert activos.
add_executable(test_embarque tests/test_embarque.cpp src/Simulacion.cpp src/Estrategias.cpp)
target_include_directories(test_embarque PRIVATE src)
target_compile_features(test_embarque PRIVATE cxx_std_17)
target_compile_options(test_embarque PRIVATE -UNDEBUG)
