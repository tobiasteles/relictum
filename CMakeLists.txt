cmake_minimum_required(VERSION 3.20)
project(Relictum LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(relictum WIN32
    cliente/nucleo/main.cpp
    cliente/nucleo/registro.cpp
    cliente/render/renderizador.cpp
    cliente/render/textura.cpp
)
target_compile_definitions(relictum PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(relictum PRIVATE d3d9 d3dcompiler psapi windowscodecs ole32)
if(MSVC)
    target_compile_options(relictum PRIVATE /W4 /utf-8)
endif()

# leva a pasta assets para junto do executável
add_custom_command(TARGET relictum POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:relictum>/assets
)

# testes das regras do jogo (não precisam do Windows)
add_executable(teste_combo testes/teste_combo.cpp)
add_executable(teste_upgrade testes/teste_upgrade.cpp)
add_executable(teste_tabela testes/teste_tabela.cpp)
