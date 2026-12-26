cmake_minimum_required(VERSION 3.25)

project(GokturkStudio
    VERSION 0.1.0
    DESCRIPTION "Gokturk Studio"
    LANGUAGES CXX
)

include(CTest)

if(NOT DEFINED GPD_OUTPUT_DIR OR GPD_OUTPUT_DIR STREQUAL "")
    set(GPD_OUTPUT_DIR "${PROJECT_SOURCE_DIR}/../GPD-Build/bin")
endif()

get_filename_component(GPD_OUTPUT_DIR "${GPD_OUTPUT_DIR}" ABSOLUTE)
file(MAKE_DIRECTORY "${GPD_OUTPUT_DIR}")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Concurrent
)

add_subdirectory(Studio)

