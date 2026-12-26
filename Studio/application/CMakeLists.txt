add_executable(GokturkStudio WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/DocumentFileService.cpp
    include/gokturk/application/MainWindow.hpp
    include/gokturk/application/DocumentFileService.hpp
)

target_include_directories(GokturkStudio
    PRIVATE
        include
)

target_link_libraries(GokturkStudio
    PRIVATE
        GokturkCore
        GokturkRuntime
        GokturkMenu
        GokturkExplorer
        GokturkProfile
        GokturkEditor
        GokturkWelcome
        Qt6::Widgets
        Qt6::Concurrent
)

set_target_properties(GokturkStudio PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
)



