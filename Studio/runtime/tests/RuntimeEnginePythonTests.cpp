#include "gokturk/runtime/RuntimeEngine.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using namespace Gokturk::Runtime;

namespace
{
    bool check(bool condition, const char* message)
    {
        if (!condition)
            std::cerr << "FAILED: " << message << '\n';

        return condition;
    }

    class TemporaryPythonFile
    {
    public:
        TemporaryPythonFile()
        {
            m_path =
                std::filesystem::temp_directory_path() /
                "gokturk_runtime_python_test.py";
        }

        ~TemporaryPythonFile()
        {
            std::error_code error;
            std::filesystem::remove(m_path, error);
        }

        bool write(const std::string& source)
        {
            std::ofstream file(m_path, std::ios::binary);

            if (!file)
                return false;

            file << source;
            return file.good();
        }

        const std::filesystem::path& path() const
        {
            return m_path;
        }

    private:
        std::filesystem::path m_path;
    };
}

int main()
{
    RuntimeEngine engine;
    TemporaryPythonFile script;

    RuntimeRequest request;
    request.language = Language::Python;
    request.timeout = std::chrono::seconds(10);

    if (!check(
        script.write(
            "print('GOKTURK_PYTHON_OK')\n"
        ),
        "Create Python test script"))
        return 1;

    request.sourceFile = script.path();

    const RuntimeResult success = engine.execute(request);

    if (!check(success.succeeded, "Python execution succeeds"))
    {
        std::cerr << "Error: " << success.error.message << '\n';
        std::cerr << "Stdout: " << success.standardOutput << '\n';
        std::cerr << "Stderr: " << success.standardError << '\n';
        return 1;
    }

    if (!check(
        success.standardOutput.find("GOKTURK_PYTHON_OK") !=
            std::string::npos,
        "Python standard output"))
        return 1;

    if (!check(success.exitCode == 0, "Python exit code"))
        return 1;

    if (!check(
        script.write(
            "import sys\n"
            "print('EXPECTED_STDERR', file=sys.stderr)\n"
            "sys.exit(7)\n"
        ),
        "Create Python error script"))
        return 1;

    const RuntimeResult failure = engine.execute(request);

    if (!check(
        !failure.succeeded &&
        failure.exitCode == 7 &&
        failure.error.code == ErrorCode::ProcessExecutionFailed,
        "Python non-zero exit code"))
        return 1;

    if (!check(
        failure.standardError.find("EXPECTED_STDERR") !=
            std::string::npos,
        "Python standard error"))
        return 1;

    if (!check(
        script.write(
            "import time\n"
            "time.sleep(5)\n"
        ),
        "Create Python timeout script"))
        return 1;

    request.timeout = std::chrono::milliseconds(500);

    const RuntimeResult timeout = engine.execute(request);

    if (!check(
        timeout.timedOut &&
        timeout.error.code == ErrorCode::ProcessTimeout,
        "Python execution timeout"))
        return 1;

    engine.shutdown();

    std::cout << "RuntimeEngine Python integration tests passed.\n";
    return 0;
}
