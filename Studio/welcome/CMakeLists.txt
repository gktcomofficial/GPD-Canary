add_library(GokturkWelcome SHARED
    src/WelcomeWidget.cpp
    src/WelcomeSteps.cpp
    src/ProjectMessages.cpp
    include/gokturk/welcome/WelcomeApi.hpp
    include/gokturk/welcome/WelcomeWidget.hpp
    include/gokturk/welcome/WelcomeSteps.hpp
    include/gokturk/welcome/ProjectMessages.hpp
)

target_compile_definitions(GokturkWelcome
    PRIVATE GOKTURKWELCOME_BUILD
)

target_include_directories(GokturkWelcome
    PUBLIC include
)

target_link_libraries(GokturkWelcome
    PUBLIC Qt6::Widgets
)

set_target_properties(GokturkWelcome PROPERTIES
    OUTPUT_NAME "gokturkwelcome"
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib"
)