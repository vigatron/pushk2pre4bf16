cmake_minimum_required(VERSION 3.10)
project(pushk2pre4bf16 LANGUAGES CXX VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Подключение подмодулей (src/submodules)
# Перед сборкой необходимо выполнить:
#   cd src/submodules
#   git submodule add https://github.com/vigatron/vhlibplatform
#   git submodule add https://github.com/vigatron/vhlibargs
#   git submodule add https://github.com/vigatron/vhlibfsys
# ---------------------------------------------------------------------------
set(SUBMODULES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/submodules")

if(EXISTS "${SUBMODULES_DIR}/vhlibplatform/CMakeLists.txt")
    add_subdirectory("${SUBMODULES_DIR}/vhlibplatform")
else()
    message(WARNING "vhlibplatform submodule not found in src/submodules/vhlibplatform")
endif()

if(EXISTS "${SUBMODULES_DIR}/vhlibargs/CMakeLists.txt")
    add_subdirectory("${SUBMODULES_DIR}/vhlibargs")
else()
    message(WARNING "vhlibargs submodule not found in src/submodules/vhlibargs")
endif()

if(EXISTS "${SUBMODULES_DIR}/vhlibfsys/CMakeLists.txt")
    add_subdirectory("${SUBMODULES_DIR}/vhlibfsys")
else()
    message(WARNING "vhlibfsys submodule not found in src/submodules/vhlibfsys")
endif()

# ---------------------------------------------------------------------------
# Основной исполняемый файл
# ---------------------------------------------------------------------------
add_executable(pushk2pre4bf16 src/main.cpp)

target_link_libraries(pushk2pre4bf16 PRIVATE
    vhlib_platform
    vhlib_args
    vhlib_fsys
)

target_include_directories(pushk2pre4bf16 PRIVATE
    src
)
