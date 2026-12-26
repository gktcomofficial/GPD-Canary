add_library(GokturkMenu SHARED
    src/MenuApi.cpp
    include/gokturk/menu/MenuApi.hpp
)

target_compile_definitions(GokturkMenu
    PRIVATE
        GOKTURKMENU_BUILD
)

target_include_directories(GokturkMenu
    PUBLIC
        include
)

target_link_libraries(GokturkMenu
    PUBLIC
        Qt6::Widgets
)

set_target_properties(GokturkMenu PROPERTIES
    OUTPUT_NAME "gokturkmenu"
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib"
)