cmake_minimum_required(VERSION 3.20)
project(Relictum LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(relictum WIN32
    cliente/nucleo/main.cpp
    cliente/nucleo/registro.cpp
    cliente/render/renderizador.cpp
)
target_compile_definitions(relictum PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(relictum PRIVATE d3d9 d3dcompiler psapi)
if(MSVC)
    target_compile_options(relictum PRIVATE /W4 /utf-8)
endif()
