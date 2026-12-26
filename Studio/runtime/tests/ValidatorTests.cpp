#include "gokturk/runtime/validation/Validator.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using namespace Gokturk::Runtime;

int main()
{
    const auto tempDirectory =
        std::filesystem::temp_directory_path() / "GokturkValidatorTests";

    std::error_code error;
    std::filesystem::create_directories(tempDirectory, error);

    if (error)
        return EXIT_FAILURE;

    const auto sourceFile = tempDirectory / "test.py";

    {
        std::ofstream file(sourceFile);

        if (!file)
            return EXIT_FAILURE;

        file << "print('test')\n";
    }

    RuntimeRequest request;
    request.language = Language::Python;
    request.sourceFile = sourceFile;
    request.workingDirectory = tempDirectory;

    const auto expectValid = [](const RuntimeRequest& value)
    {
        return !Validator::validate(value).has_value();
    };

    const auto expectInvalid = [](const RuntimeRequest& value)
    {
        return Validator::validate(value).has_value();
    };

    int failures = 0;

    const auto check = [&](const char* name, bool passed)
    {
        std::cout << (passed ? "[PASS] " : "[FAIL] ")
                  << name << '\n';

        if (!passed)
            ++failures;
    };

    check("Valid request", expectValid(request));

    const auto javaSourceFile = tempDirectory / "Test.java";

    {
        std::ofstream file(javaSourceFile);

        if (!file)
            return EXIT_FAILURE;

        file << "public class Test { public static void main(String[] args) {} }\n";
    }

    auto javaRequest = request;
    javaRequest.language = Language::Java;
    javaRequest.sourceFile = javaSourceFile;

    check("Valid Java request", expectValid(javaRequest));

    auto invalidJavaRequest = javaRequest;
    invalidJavaRequest.sourceFile = tempDirectory / "Missing.java";

    check("Missing Java source file", expectInvalid(invalidJavaRequest));

    auto invalid = request;
    invalid.language = Language::Unknown;
    check("Unknown language", expectInvalid(invalid));

    invalid = request;
    invalid.sourceFile.clear();
    check("Empty source path", expectInvalid(invalid));

    invalid = request;
    invalid.sourceFile = tempDirectory / "missing.py";
    check("Missing source file", expectInvalid(invalid));

    invalid = request;
    invalid.timeout = std::chrono::milliseconds::zero();
    check("Zero timeout", expectInvalid(invalid));

    invalid = request;
    invalid.timeout = std::chrono::milliseconds(-1);
    check("Negative timeout", expectInvalid(invalid));

    invalid = request;
    invalid.workingDirectory = tempDirectory / "missing";
    check("Missing working directory", expectInvalid(invalid));

    invalid = request;
    invalid.arguments.emplace_back("invalid\0argument", 16);
    check("Null character in argument", expectInvalid(invalid));

    invalid = request;
    invalid.environment.emplace("", "value");
    check("Empty environment key", expectInvalid(invalid));

    invalid = request;
    invalid.environment.emplace("INVALID=KEY", "value");
    check("Equals character in environment key", expectInvalid(invalid));

    invalid = request;
    invalid.environment.emplace(
        std::string("BAD\0KEY", 7),
        "value"
    );
    check("Null character in environment key", expectInvalid(invalid));

    invalid = request;
    invalid.environment.emplace(
        "VALID_KEY",
        std::string("BAD\0VALUE", 9)
    );
    check("Null character in environment value", expectInvalid(invalid));

    invalid = request;
    invalid.environment.emplace("PATH", "first");
    invalid.environment.emplace("Path", "second");

#ifdef _WIN32
    check(
        "Case-insensitive environment key conflict",
        expectInvalid(invalid)
    );
#else
    check(
        "Case-sensitive environment keys",
        expectValid(invalid)
    );
#endif

    auto binaryInputRequest = request;
    binaryInputRequest.standardInput = std::string("A\0B", 3);

    check(
        "Binary standard input is accepted",
        expectValid(binaryInputRequest)
    );

    auto validEnvironmentRequest = request;
    validEnvironmentRequest.environment.emplace("GPD_TEST", "enabled");

    check(
        "Valid environment variable",
        expectValid(validEnvironmentRequest)
    );

    std::filesystem::remove_all(tempDirectory, error);

    if (error)
    {
        std::cerr << "Failed to clean up temporary test directory.\n";
        ++failures;
    }

    std::cout << "\n"
              << (failures == 0 ? "All validator tests passed.\n"
                                : "Validator tests failed: ")
              << (failures == 0 ? "" : std::to_string(failures))
              << '\n';

    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

