add_library(GokturkEditor SHARED
    src/EditorWidget.cpp
    include/gokturk/editor/EditorApi.hpp
    include/gokturk/editor/EditorWidget.hpp
)

target_compile_definitions(GokturkEditor PRIVATE GOKTURKEDITOR_BUILD)

target_include_directories(GokturkEditor
    PUBLIC include
)

target_link_libraries(GokturkEditor
    PUBLIC Qt6::Widgets
)

set_target_properties(GokturkEditor PROPERTIES
    OUTPUT_NAME "gokturkeditor"
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib"
)
