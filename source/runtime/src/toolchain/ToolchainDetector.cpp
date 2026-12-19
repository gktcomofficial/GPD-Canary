#include "gokturk/runtime/toolchain/ToolchainDetector.hpp"

#include <array>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace Gokturk::Runtime
{
    namespace
    {
        struct ToolchainCandidate
        {
            Language language;
            ToolchainKind kind;
            const char* executable;
            const char* idPrefix;
            const char* displayName;
        };

        constexpr std::array candidates{
            ToolchainCandidate{
                Language::Python, ToolchainKind::Interpreter,
                "python.exe", "python", "Python"
            },
            ToolchainCandidate{
                Language::Python, ToolchainKind::Interpreter,
                "python3.exe", "python3", "Python 3"
            },
            ToolchainCandidate{
                Language::Python, ToolchainKind::Interpreter,
                "py.exe", "python-launcher", "Python Launcher"
            },
            ToolchainCandidate{
                Language::Cpp, ToolchainKind::Compiler,
                "gcc.exe", "gcc", "GCC"
            },
            ToolchainCandidate{
                Language::Cpp, ToolchainKind::Compiler,
                "g++.exe", "g++", "G++"
            },
            ToolchainCandidate{
                Language::Cpp, ToolchainKind::Compiler,
                "clang.exe", "clang", "Clang"
            },
            ToolchainCandidate{
                Language::Cpp, ToolchainKind::Compiler,
                "clang++.exe", "clang++", "Clang++"
            },
            ToolchainCandidate{
                Language::Cpp, ToolchainKind::Compiler,
                "cl.exe", "msvc", "Microsoft C++ Compiler"
            },
            ToolchainCandidate{
                Language::CSharp, ToolchainKind::Sdk,
                "dotnet.exe", "dotnet", ".NET SDK"
            },
            ToolchainCandidate{
                Language::Java, ToolchainKind::Interpreter,
                "java.exe", "java", "Java Runtime"
            },
            ToolchainCandidate{
                Language::Java, ToolchainKind::Compiler,
                "javac.exe", "javac", "Java Compiler"
            },
            ToolchainCandidate{
                Language::Unknown, ToolchainKind::BuildTool,
                "cmake.exe", "cmake", "CMake"
            },
            ToolchainCandidate{
                Language::Unknown, ToolchainKind::BuildTool,
                "ninja.exe", "ninja", "Ninja"
            }
        };

        std::string createToolchainId(
            const ToolchainCandidate& candidate,
            const std::filesystem::path& path)
        {
            return std::string(candidate.idPrefix) + ":" +
                   path.generic_string();
        }
    }

    ToolchainDetector::ToolchainDetector(ToolchainRegistry& registry)
        : m_registry(registry)
    {
    }

    ToolchainDetectionResult ToolchainDetector::detect()
    {
        ToolchainDetectionResult result;

        const char* pathEnvironment = std::getenv("PATH");

        if (pathEnvironment == nullptr || *pathEnvironment == '\0')
            return result;

        const std::string pathValue(pathEnvironment);
        std::size_t directoryStart = 0;

        while (directoryStart <= pathValue.size())
        {
            const std::size_t separator =
                pathValue.find(';', directoryStart);

            const std::size_t directoryEnd =
                separator == std::string::npos
                    ? pathValue.size()
                    : separator;

            const std::string directory =
                pathValue.substr(
                    directoryStart,
                    directoryEnd - directoryStart
                );

            if (!directory.empty())
            {
                const std::filesystem::path searchDirectory(directory);

                for (const auto& candidate : candidates)
                {
                    const auto executable =
                        searchDirectory / candidate.executable;

                    std::error_code error;

                    if (!std::filesystem::is_regular_file(
                            executable, error) || error)
                    {
                        continue;
                    }

                    ++result.discoveredCount;

                    error.clear();

                    auto resolvedPath =
                        std::filesystem::weakly_canonical(
                            executable, error);

                    if (error)
                        resolvedPath = executable.lexically_normal();

                    ToolchainDescriptor descriptor;
                    descriptor.language = candidate.language;
                    descriptor.kind = candidate.kind;
                    descriptor.id =
                        createToolchainId(candidate, resolvedPath);
                    descriptor.displayName = candidate.displayName;
                    descriptor.executablePath = resolvedPath;
                    descriptor.versionArguments = { "--version" };

                    if (candidate.language == Language::Python)
                    {
                        const bool isLauncher =
                            std::string(candidate.executable) == "py.exe";

                        descriptor.versionArguments = isLauncher
                            ? std::vector<std::string>{ "-3", "--version" }
                            : std::vector<std::string>{ "--version" };

                        if (isLauncher)
                            descriptor.defaultArguments = { "-3" };
                    }

                    if (m_registry.registerToolchain(
                            std::move(descriptor)))
                    {
                        ++result.registeredCount;
                    }
                    else
                    {
                        ++result.skippedCount;
                    }
                }
            }

            if (separator == std::string::npos)
                break;

            directoryStart = separator + 1;
        }

        return result;
    }
}
