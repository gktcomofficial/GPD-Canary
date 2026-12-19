# CMake generated Testfile for 
# Source directory: C:/Users/Bruger/Desktop/GPD-Canary/source/runtime
# Build directory: C:/Users/Bruger/Desktop/GPD-Canary/build/release/source/runtime
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test("CompatibilityPolicyLoaderTests" "C:/Users/Bruger/Desktop/GPD-Canary/build/release/source/runtime/GokturkRuntimeTests.exe")
set_tests_properties("CompatibilityPolicyLoaderTests" PROPERTIES  ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:C:/Users/Bruger/Desktop/GPD-Build/bin" _BACKTRACE_TRIPLES "C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;88;add_test;C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;0;")
add_test("ValidatorTests" "C:/Users/Bruger/Desktop/GPD-Canary/build/release/source/runtime/GokturkValidatorTests.exe")
set_tests_properties("ValidatorTests" PROPERTIES  ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:C:/Users/Bruger/Desktop/GPD-Build/bin" _BACKTRACE_TRIPLES "C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;89;add_test;C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;0;")
add_test("RuntimeEngineTests" "C:/Users/Bruger/Desktop/GPD-Canary/build/release/source/runtime/GokturkRuntimeEngineTests.exe")
set_tests_properties("RuntimeEngineTests" PROPERTIES  ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:C:/Users/Bruger/Desktop/GPD-Build/bin" _BACKTRACE_TRIPLES "C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;90;add_test;C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;0;")
add_test("ToolchainRegistryTests" "C:/Users/Bruger/Desktop/GPD-Canary/build/release/source/runtime/GokturkToolchainRegistryTests.exe")
set_tests_properties("ToolchainRegistryTests" PROPERTIES  ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:C:/Users/Bruger/Desktop/GPD-Build/bin" _BACKTRACE_TRIPLES "C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;96;add_test;C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;0;")
add_test("ToolchainDetectorTests" "C:/Users/Bruger/Desktop/GPD-Canary/build/release/source/runtime/GokturkToolchainDetectorTests.exe")
set_tests_properties("ToolchainDetectorTests" PROPERTIES  ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:C:/Users/Bruger/Desktop/GPD-Build/bin" _BACKTRACE_TRIPLES "C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;102;add_test;C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;0;")
add_test("ToolchainVerifierTests" "C:/Users/Bruger/Desktop/GPD-Canary/build/release/source/runtime/GokturkToolchainVerifierTests.exe")
set_tests_properties("ToolchainVerifierTests" PROPERTIES  ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:C:/Users/Bruger/Desktop/GPD-Build/bin" _BACKTRACE_TRIPLES "C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;109;add_test;C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;0;")
add_test("ProcessClientIntegrationTests" "C:/Users/Bruger/Desktop/GPD-Canary/build/release/source/runtime/GokturkProcessClientTests.exe" "C:/Users/Bruger/Desktop/GPD-Build/bin/Process.exe")
set_tests_properties("ProcessClientIntegrationTests" PROPERTIES  ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:C:/Users/Bruger/Desktop/GPD-Build/bin" _BACKTRACE_TRIPLES "C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;118;add_test;C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;0;")
add_test("ProcessRunnerTests" "C:/Users/Bruger/Desktop/GPD-Canary/build/release/source/runtime/GokturkProcessRunnerTests.exe" "C:/Users/Bruger/Desktop/GPD-Canary/build/release/source/runtime/ProcessRunnerTestHelper.exe")
set_tests_properties("ProcessRunnerTests" PROPERTIES  ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:C:/Users/Bruger/Desktop/GPD-Build/bin" _BACKTRACE_TRIPLES "C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;128;add_test;C:/Users/Bruger/Desktop/GPD-Canary/source/runtime/CMakeLists.txt;0;")
subdirs("../../_deps/nlohmann_json-build")
