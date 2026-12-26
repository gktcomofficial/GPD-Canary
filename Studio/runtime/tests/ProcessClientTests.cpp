#include "gokturk/runtime/process/ProcessClient.hpp"

#include <filesystem>
#include <iostream>
#include <string>

using namespace Gokturk::Runtime::Process;

namespace
{
    bool check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAILED: " << message << '\n';
            return false;
        }

        return true;
    }
}

int main(int argc, char* argv[])
{
    if (!check(argc == 2, "Process executable path argument"))
        return 1;

    const std::wstring executablePath =
        std::filesystem::path(argv[1]).wstring();

    ProcessClient client;

    const auto startResult = client.start(executablePath);

    if (!startResult)
    {
        std::cerr << "Process start failed: "
                  << startResult.error().message << '\n';
        return 1;
    }

    if (!check(client.isConnected(), "Named Pipe connection"))
        return 1;

    constexpr std::string_view request =
        R"({"protocol_version":1,"request_id":"client-test-001","command":"ping"})";

    const auto response = client.sendRequest(request);

    if (!response)
    {
        std::cerr << "Request failed: "
                  << response.error().message << '\n';
        client.shutdown();
        return 1;
    }

    if (!check(
        response->find("\"ok\":true") != std::string::npos,
        "Ping response success"))
    {
        client.shutdown();
        return 1;
    }

    if (!check(
        response->find("\"request_id\":\"client-test-001\"") !=
            std::string::npos,
        "Request ID correlation"))
    {
        client.shutdown();
        return 1;
    }

    client.shutdown();

    if (!check(!client.isConnected(), "Graceful client shutdown"))
        return 1;

    std::cout << "ProcessClient integration tests passed.\n";

    return 0;
}

