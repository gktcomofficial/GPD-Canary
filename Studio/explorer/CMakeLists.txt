add_library(GokturkExplorer SHARED
    src/ProjectExplorer.cpp
    src/ExplorerFileSystemModel.cpp
    src/ExplorerTreeView.cpp
    src/ExplorerStyle.cpp

    include/ExplorerApi.hpp
    include/ProjectExplorer.hpp
    include/ExplorerFileSystemModel.hpp
    include/ExplorerTreeView.hpp
    include/ExplorerStyle.hpp
)

target_compile_definitions(GokturkExplorer
    PRIVATE
        GOKTURKEXPLORER_BUILD
)

target_include_directories(GokturkExplorer
    PUBLIC
        include
)

target_link_libraries(GokturkExplorer
    PUBLIC
        Qt6::Widgets
)

set_target_properties(GokturkExplorer PROPERTIES
    OUTPUT_NAME "gokturkexplorer"
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib"
)