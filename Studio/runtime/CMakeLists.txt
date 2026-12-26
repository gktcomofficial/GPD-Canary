include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(nlohmann_json)

add_library(GokturkRuntime SHARED)

target_sources(GokturkRuntime
    PRIVATE
        src/compatibility/CompatibilityManager.cpp
        src/compatibility/CompatibilityPolicyLoader.cpp
        src/validation/Validator.cpp
        src/RuntimeEngine.cpp
        src/process/ProcessClient.cpp
        src/process/ProcessRunner.cpp
        src/toolchain/ToolchainRegistry.cpp
        src/toolchain/ToolchainDetector.cpp
        src/toolchain/ToolchainVerifier.cpp
)

target_include_directories(GokturkRuntime
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(GokturkRuntime
    PRIVATE
        nlohmann_json::nlohmann_json
)

target_compile_features(GokturkRuntime
    PUBLIC
        cxx_std_23
)

set_target_properties(GokturkRuntime PROPERTIES
    PREFIX ""
    WINDOWS_EXPORT_ALL_SYMBOLS ON
    RUNTIME_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib"
)

if(WIN32)
    target_compile_definitions(GokturkRuntime
        PRIVATE
            _WIN32_WINNT=0x0A00
            WINVER=0x0A00
    )
else()
    message(FATAL_ERROR
        "GokturkRuntime ProcessClient currently requires Windows."
    )
endif()

if(BUILD_TESTING)
    add_executable(ProcessRunnerTestHelper
        tests/ProcessRunnerTestHelper.cpp
    )

    add_executable(GokturkRuntimeTests
        tests/CompatibilityPolicyLoaderTests.cpp
    )

    add_executable(GokturkValidatorTests
        tests/ValidatorTests.cpp
    )

    add_executable(GokturkRuntimeEngineTests
        tests/RuntimeEngineTests.cpp
    )

    target_link_libraries(GokturkRuntimeTests PRIVATE GokturkRuntime)
    target_link_libraries(GokturkValidatorTests PRIVATE GokturkRuntime)
    target_link_libraries(GokturkRuntimeEngineTests PRIVATE GokturkRuntime)

    target_compile_definitions(GokturkRuntimeTests
        PRIVATE
            GOKTURK_RUNTIME_POLICY_DIR="${CMAKE_CURRENT_SOURCE_DIR}/compatibility/policies"
    )

    add_test(NAME CompatibilityPolicyLoaderTests COMMAND GokturkRuntimeTests)
    add_test(NAME ValidatorTests COMMAND GokturkValidatorTests)
    add_test(NAME RuntimeEngineTests COMMAND GokturkRuntimeEngineTests)
    add_executable(GokturkRuntimePythonTests
        tests/RuntimeEnginePythonTests.cpp
    )

    target_link_libraries(GokturkRuntimePythonTests
        PRIVATE GokturkRuntime
    )

    add_test(
        NAME RuntimeEnginePythonTests
        COMMAND GokturkRuntimePythonTests
    )

    add_executable(GokturkToolchainRegistryTests
        tests/ToolchainRegistryTests.cpp
    )
    target_link_libraries(GokturkToolchainRegistryTests PRIVATE GokturkRuntime)
    add_test(NAME ToolchainRegistryTests COMMAND GokturkToolchainRegistryTests)

    add_executable(GokturkToolchainDetectorTests
        tests/ToolchainDetectorTests.cpp
    )
    target_link_libraries(GokturkToolchainDetectorTests PRIVATE GokturkRuntime)
    add_test(NAME ToolchainDetectorTests COMMAND GokturkToolchainDetectorTests)


    add_executable(GokturkToolchainVerifierTests
        tests/ToolchainVerifierTests.cpp
    )
    target_link_libraries(GokturkToolchainVerifierTests PRIVATE GokturkRuntime)
    add_test(
        NAME ToolchainVerifierTests
        COMMAND GokturkToolchainVerifierTests
    )
    add_executable(GokturkProcessClientTests
        tests/ProcessClientTests.cpp
    )
    target_link_libraries(GokturkProcessClientTests PRIVATE GokturkRuntime)

    add_test(
        NAME ProcessClientIntegrationTests
        COMMAND GokturkProcessClientTests "$<TARGET_FILE:Process>"
    )

    add_executable(GokturkProcessRunnerTests
        tests/ProcessRunnerTests.cpp
    )
    target_link_libraries(GokturkProcessRunnerTests PRIVATE GokturkRuntime)

    add_test(
        NAME ProcessRunnerTests
        COMMAND GokturkProcessRunnerTests "$<TARGET_FILE:ProcessRunnerTestHelper>"
    )
endif()

add_executable(Process
    process/src/main.cpp
)

target_compile_features(Process PRIVATE cxx_std_23)

target_link_libraries(Process
    PRIVATE
        nlohmann_json::nlohmann_json
)

set_target_properties(Process PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${GPD_OUTPUT_DIR}"
)

if(WIN32 AND BUILD_TESTING)
    get_property(_gpd_tests DIRECTORY PROPERTY TESTS)

    foreach(_gpd_test IN LISTS _gpd_tests)
        set_tests_properties("${_gpd_test}" PROPERTIES
            ENVIRONMENT_MODIFICATION
                "PATH=path_list_prepend:$<TARGET_FILE_DIR:GokturkRuntime>"
        )
    endforeach()
endif()


