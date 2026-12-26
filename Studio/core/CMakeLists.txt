add_library(GokturkCore STATIC
    src/GokturkCore.cpp
)

target_compile_features(GokturkCore
    PUBLIC
        cxx_std_23
)

target_include_directories(GokturkCore
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
