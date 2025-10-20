cmake_minimum_required(VERSION 3.13)
project(loxpp_virtual_machine)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif ()

add_executable(loxpp_virtual_machine
    main.cpp
    chunk.cpp
    chunk.cpp
    value.h
    vm.cpp
    compiler.cpp
    scanner.cpp)