cmake_minimum_required(VERSION 3.10)
project(TareaSO_2)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#opcion para activar thread sanitizer solo cuando se necesite
option(USE_TSAN "compilar con thread sanitizer" OFF)

#flags base requeridas por la pauta
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pthread -g -O2")

if(USE_TSAN)
    #agrega tsan en compilacion y enlazado
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=thread")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=thread")
endif()

add_executable(TareaSO_2
        include/control_rw.hpp
        include/monitor_rw.hpp
        include/control_atomico_rw.hpp
        include/verificador.hpp
        src/monitor_rw.cpp
        src/control_atomico_rw.cpp
        src/rw.cpp
        src/verificador.cpp)