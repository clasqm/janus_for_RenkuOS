cmake_minimum_required(VERSION 3.16)
project(Janus VERSION 0.5.9 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

if(MSVC)
    add_compile_options(/O2 /W4)
elseif(MINGW)
    add_compile_options(-O3 -march=native -Wall -Wextra)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libgcc -static-libstdc++")
else()
    add_compile_options(-O3 -march=native -Wall -Wextra)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Gui Core)

include_directories(include)

set(HEADERS
    include/janus.h
    include/janus_gui.h
    include/janus_linker.h
    include/janus_phash.h
    include/janus_scanner.h
)

set(SOURCES
    src/main.cpp
    src/janus_scanner.cpp
    src/janus_phash.cpp
    src/janus_linker.cpp
    src/janus_gui.cpp
)

add_executable(janus_c ${SOURCES} ${HEADERS})
target_link_libraries(janus_c PRIVATE Qt6::Widgets Qt6::Gui Qt6::Core)
