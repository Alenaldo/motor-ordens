cmake_minimum_required(VERSION 3.20)
project(motor_ordens LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(MOTOR_SANITIZERS "Compila com AddressSanitizer e UndefinedBehaviorSanitizer" OFF)

add_library(motor src/livro_ofertas.cpp)
target_include_directories(motor PUBLIC include)
target_compile_options(motor PRIVATE -Wall -Wextra -Wpedantic -Werror)

if(MOTOR_SANITIZERS)
    target_compile_options(motor PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(motor PUBLIC -fsanitize=address,undefined)
endif()

add_executable(bench_livro_ofertas bench/bench_livro_ofertas.cpp)
target_link_libraries(bench_livro_ofertas PRIVATE motor)

enable_testing()
add_executable(teste_livro_ofertas tests/teste_livro_ofertas.cpp)
target_link_libraries(teste_livro_ofertas PRIVATE motor)
target_compile_options(teste_livro_ofertas PRIVATE -Wall -Wextra -Werror)
add_test(NAME livro_ofertas COMMAND teste_livro_ofertas)
