# cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
# cmake --build build

cmake_minimum_required(VERSION 3.10)

project(gridbound LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(raylib REQUIRED)

# include directories
include_directories(
  ${PROJECT_SOURCE_DIR}/includes
)

set(SOURCES
  src/main.c 
  src/scene.c 
  src/game.c
)

# Add executable using main.c and the generated lexer.c
add_executable(gridbound  ${SOURCES})

if(NOT EMSCRIPTEN)
    target_compile_options(gridbound PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -fsanitize=address
        -fno-omit-frame-pointer
    )

    target_link_options(gridbound PRIVATE
        -fsanitize=address
    )
else()
    target_compile_options(gridbound PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

target_link_libraries(gridbound
  PRIVATE raylib
)

# Web-specific flags
if(EMSCRIPTEN)
  set_target_properties(gridbound PROPERTIES SUFFIX ".html" OUTPUT_NAME "index")

    target_link_options(gridbound PRIVATE
        "--shell-file" "${CMAKE_SOURCE_DIR}/resources/html/shell.html"
        "-sUSE_GLFW=3"
        "-sASYNCIFY"
        "-sFORCE_FILESYSTEM=1"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sENVIRONMENT=web"
        "-sGL_ENABLE_GET_PROC_ADDRESS=1"
        "--preload-file" "${CMAKE_SOURCE_DIR}/resources@/resources"
    )
endif()
