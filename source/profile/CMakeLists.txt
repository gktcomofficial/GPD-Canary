add_library(GokturkProfile SHARED
    src/ProfilePanel.cpp
    include/gokturk/profile/ProfileApi.hpp
    include/gokturk/profile/ProfilePanel.hpp
)

target_compile_definitions(GokturkProfile
    PRIVATE
        GOKTURKPROFILE_BUILD
)

target_include_directories(GokturkProfile
    PUBLIC
        include
)

target_link_libraries(GokturkProfile
    PUBLIC
        Qt6::Widgets
)

set_target_properties(GokturkProfile PROPERTIES
    OUTPUT_NAME "gokturkprofile"
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib"
)
