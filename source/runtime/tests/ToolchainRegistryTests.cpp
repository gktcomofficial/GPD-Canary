#include "gokturk/runtime/toolchain/ToolchainRegistry.hpp"

#include <cassert>
#include <iostream>

using namespace Gokturk::Runtime;

int main()
{
    ToolchainRegistry registry;

    ToolchainDescriptor python;
    python.language = Language::Python;
    python.kind = ToolchainKind::Interpreter;
    python.id = "python-3.12";
    python.displayName = "Python 3.12";
    python.executablePath = "python.exe";

    assert(registry.registerToolchain(python));
    assert(registry.size() == 1);
    assert(!registry.registerToolchain(python));

    const auto found = registry.getToolchain("python-3.12");

    assert(found.has_value());
    assert(found->language == Language::Python);
    assert(found->displayName == "Python 3.12");

    const auto pythonToolchains =
        registry.getToolchains(Language::Python);

    assert(pythonToolchains.size() == 1);
    assert(registry.getToolchains(Language::Cpp).empty());
    assert(registry.getToolchains(Language::Unknown).empty());

    ToolchainDescriptor java;
    java.language = Language::Java;
    java.kind = ToolchainKind::Compiler;
    java.id = "javac-25";
    java.displayName = "Java Compiler";
    java.executablePath = "javac.exe";

    assert(registry.registerToolchain(java));

    const auto javaToolchains =
        registry.getToolchains(Language::Java);

    assert(javaToolchains.size() == 1);
    assert(javaToolchains.front().id == "javac-25");

    ToolchainDescriptor gradle;
    gradle.language = Language::Unknown;
    gradle.kind = ToolchainKind::BuildTool;
    gradle.id = "gradle-9";
    gradle.displayName = "Gradle";
    gradle.executablePath = "gradle.bat";

    assert(gradle.isValid());
    assert(registry.registerToolchain(gradle));

    const auto buildTools = registry.getBuildTools();

    assert(buildTools.size() == 1);
    assert(buildTools.front().id == "gradle-9");
    assert(registry.getToolchains(Language::Unknown).empty());

    ToolchainDescriptor invalid;
    assert(!invalid.isValid());
    assert(!registry.registerToolchain(invalid));

    ToolchainDescriptor invalidLanguage;
    invalidLanguage.language = Language::Unknown;
    invalidLanguage.kind = ToolchainKind::Compiler;
    invalidLanguage.id = "invalid-tool";
    invalidLanguage.executablePath = "invalid.exe";

    assert(!invalidLanguage.isValid());
    assert(!registry.registerToolchain(invalidLanguage));

    assert(registry.removeToolchain("python-3.12"));
    assert(!registry.removeToolchain("python-3.12"));
    assert(registry.size() == 2);

    std::cout << "ToolchainRegistry tests passed.\n";

    return 0;
}