#include <windows.h>

#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

namespace
{
    std::wstring quote(const std::wstring& value)
    {
        std::wstring result = L"\"";

        for (const wchar_t character : value)
        {
            if (character == L'"')
                result += L'\\';

            result += character;
        }

        result += L"\"";
        return result;
    }

    int spawnChild(const std::string& pidFile)
    {
        wchar_t executable[MAX_PATH]{};

        const DWORD length = GetModuleFileNameW(
            nullptr,
            executable,
            MAX_PATH);

        if (length == 0 || length >= MAX_PATH)
            return 20;

        std::wstring commandLine =
            quote(executable) + L" child-sleep";

        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);

        PROCESS_INFORMATION process{};

        if (!CreateProcessW(
                executable,
                commandLine.data(),
                nullptr,
                nullptr,
                FALSE,
                CREATE_NO_WINDOW,
                nullptr,
                nullptr,
                &startup,
                &process))
        {
            return 21;
        }

        CloseHandle(process.hThread);

        {
            std::ofstream output(pidFile, std::ios::trunc);

            if (!output)
            {
                TerminateProcess(process.hProcess, 1);
                CloseHandle(process.hProcess);
                return 22;
            }

            output << process.dwProcessId;
        }

        CloseHandle(process.hProcess);

        std::this_thread::sleep_for(std::chrono::seconds(30));
        return 0;
    }
}

int main(int argc, char* argv[])
{
    if (argc < 2)
        return 10;

    const std::string mode = argv[1];

    if (mode == "stdout")
    {
        std::cout << "PROCESS_RUNNER_STDOUT_OK" << std::flush;
        return 0;
    }

    if (mode == "stderr")
    {
        std::cerr << "PROCESS_RUNNER_STDERR_OK" << std::flush;
        return 0;
    }

    if (mode == "exit")
    {
        if (argc < 3)
            return 11;

        try
        {
            return std::stoi(argv[2]);
        }
        catch (...)
        {
            return 12;
        }
    }

    if (mode == "args")
    {
        for (int i = 2; i < argc; ++i)
            std::cout << argv[i] << '\n';

        return 0;
    }

    if (mode == "sleep" || mode == "child-sleep")
    {
        std::this_thread::sleep_for(std::chrono::seconds(30));
        return 0;
    }

    if (mode == "large-output")
    {
        for (int i = 0; i < 1024; ++i)
            std::cout << "0123456789";

        return 0;
    }

    if (mode == "spawn-child")
    {
        if (argc < 3)
            return 14;

        return spawnChild(argv[2]);
    }

    return 13;
}