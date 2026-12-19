#include "gokturk/runtime/process/ProcessClient.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <limits>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>

namespace Gokturk::Runtime::Process
{
    namespace
    {
        constexpr std::size_t MaxMessageSize = 1024 * 1024;

        class HandleGuard
        {
        public:
            explicit HandleGuard(HANDLE handle = nullptr) noexcept
                : m_handle(handle)
            {
            }

            ~HandleGuard()
            {
                reset();
            }

            HandleGuard(const HandleGuard&) = delete;
            HandleGuard& operator=(const HandleGuard&) = delete;

            HandleGuard(HandleGuard&& other) noexcept
                : m_handle(std::exchange(other.m_handle, nullptr))
            {
            }

            HandleGuard& operator=(HandleGuard&& other) noexcept
            {
                if (this != &other)
                {
                    reset();
                    m_handle = std::exchange(other.m_handle, nullptr);
                }

                return *this;
            }

            [[nodiscard]]
            HANDLE get() const noexcept
            {
                return m_handle;
            }

            [[nodiscard]]
            HANDLE release() noexcept
            {
                return std::exchange(m_handle, nullptr);
            }

            void reset(HANDLE handle = nullptr) noexcept
            {
                if (m_handle && m_handle != INVALID_HANDLE_VALUE)
                {
                    CloseHandle(m_handle);
                }

                m_handle = handle;
            }

        private:
            HANDLE m_handle{ nullptr };
        };

        [[nodiscard]]
        ProcessError makeError(
            ProcessErrorCode code,
            const std::string& message)
        {
            return ProcessError{ code, message };
        }

        [[nodiscard]]
        ProcessError windowsError(
            ProcessErrorCode code,
            const std::string& operation)
        {
            return makeError(
                code,
                operation + " failed. Windows error: " +
                std::to_string(GetLastError()));
        }

        [[nodiscard]]
        bool connectPipe(
            HANDLE pipe,
            DWORD timeout,
            ProcessError& error)
        {
            HandleGuard event(CreateEventW(nullptr, TRUE, FALSE, nullptr));

            if (!event.get())
            {
                error = windowsError(
                    ProcessErrorCode::ConnectionFailed,
                    "CreateEventW");
                return false;
            }

            OVERLAPPED overlapped{};
            overlapped.hEvent = event.get();

            if (ConnectNamedPipe(pipe, &overlapped))
            {
                return true;
            }

            const DWORD lastError = GetLastError();

            if (lastError == ERROR_PIPE_CONNECTED)
            {
                return true;
            }

            if (lastError != ERROR_IO_PENDING)
            {
                error = windowsError(
                    ProcessErrorCode::ConnectionFailed,
                    "ConnectNamedPipe");
                return false;
            }

            const DWORD waitResult = WaitForSingleObject(
                event.get(),
                timeout);

            if (waitResult != WAIT_OBJECT_0)
            {
                CancelIoEx(pipe, &overlapped);
                WaitForSingleObject(event.get(), INFINITE);

                error = makeError(
                    waitResult == WAIT_TIMEOUT
                        ? ProcessErrorCode::Timeout
                        : ProcessErrorCode::ConnectionFailed,
                    "Named Pipe connection did not complete.");
                return false;
            }

            DWORD transferred = 0;

            if (!GetOverlappedResult(
                    pipe,
                    &overlapped,
                    &transferred,
                    FALSE))
            {
                error = windowsError(
                    ProcessErrorCode::ConnectionFailed,
                    "GetOverlappedResult");
                return false;
            }

            return true;
        }

        [[nodiscard]]
        bool performIo(
            HANDLE handle,
            bool writing,
            void* buffer,
            DWORD size,
            DWORD timeout,
            DWORD& transferred,
            ProcessError& error)
        {
            transferred = 0;

            HandleGuard event(CreateEventW(nullptr, TRUE, FALSE, nullptr));

            if (!event.get())
            {
                error = windowsError(
                    ProcessErrorCode::InternalError,
                    "CreateEventW");
                return false;
            }

            OVERLAPPED overlapped{};
            overlapped.hEvent = event.get();

            const BOOL completed = writing
                ? WriteFile(
                    handle,
                    buffer,
                    size,
                    nullptr,
                    &overlapped)
                : ReadFile(
                    handle,
                    buffer,
                    size,
                    nullptr,
                    &overlapped);

            if (!completed)
            {
                const DWORD lastError = GetLastError();

                if (lastError != ERROR_IO_PENDING)
                {
                    error = makeError(
                        lastError == ERROR_BROKEN_PIPE
                            ? ProcessErrorCode::ProcessExited
                            : writing
                                ? ProcessErrorCode::WriteFailed
                                : ProcessErrorCode::ReadFailed,
                        "Pipe I/O failed. Windows error: " +
                        std::to_string(lastError));
                    return false;
                }

                const DWORD waitResult = WaitForSingleObject(
                    event.get(),
                    timeout);

                if (waitResult != WAIT_OBJECT_0)
                {
                    CancelIoEx(handle, &overlapped);
                    WaitForSingleObject(event.get(), INFINITE);

                    error = makeError(
                        waitResult == WAIT_TIMEOUT
                            ? ProcessErrorCode::Timeout
                            : ProcessErrorCode::InternalError,
                        "Pipe I/O timed out or wait failed.");
                    return false;
                }
            }

            if (!GetOverlappedResult(
                    handle,
                    &overlapped,
                    &transferred,
                    FALSE))
            {
                const DWORD lastError = GetLastError();

                error = makeError(
                    lastError == ERROR_BROKEN_PIPE
                        ? ProcessErrorCode::ProcessExited
                        : writing
                            ? ProcessErrorCode::WriteFailed
                            : ProcessErrorCode::ReadFailed,
                    "Pipe operation failed. Windows error: " +
                    std::to_string(lastError));
                return false;
            }

            if (transferred == 0)
            {
                error = makeError(
                    ProcessErrorCode::ProcessExited,
                    "The process closed the communication pipe.");
                return false;
            }

            return true;
        }

        [[nodiscard]]
        bool writeAll(
            HANDLE handle,
            std::string_view data,
            DWORD timeout,
            ProcessError& error)
        {
            std::size_t offset = 0;

            while (offset < data.size())
            {
                const DWORD chunkSize = static_cast<DWORD>(
                    std::min<std::size_t>(
                        data.size() - offset,
                        std::numeric_limits<DWORD>::max()));

                DWORD written = 0;

                if (!performIo(
                        handle,
                        true,
                        const_cast<char*>(data.data() + offset),
                        chunkSize,
                        timeout,
                        written,
                        error))
                {
                    return false;
                }

                offset += written;
            }

            return true;
        }

        [[nodiscard]]
        bool readLine(
            HANDLE handle,
            std::string& buffer,
            std::string& response,
            DWORD timeout,
            ProcessError& error)
        {
            for (;;)
            {
                const auto newline = buffer.find('\n');

                if (newline != std::string::npos)
                {
                    if (newline > MaxMessageSize)
                    {
                        error = makeError(
                            ProcessErrorCode::ResponseTooLarge,
                            "Process response exceeded the size limit.");
                        return false;
                    }

                    response.assign(buffer, 0, newline);
                    buffer.erase(0, newline + 1);

                    if (!response.empty() && response.back() == '\r')
                    {
                        response.pop_back();
                    }

                    return true;
                }

                if (buffer.size() >= MaxMessageSize)
                {
                    error = makeError(
                        ProcessErrorCode::ResponseTooLarge,
                        "Process response exceeded the size limit.");
                    return false;
                }

                char temporary[4096]{};
                DWORD bytesRead = 0;

                if (!performIo(
                        handle,
                        false,
                        temporary,
                        sizeof(temporary),
                        timeout,
                        bytesRead,
                        error))
                {
                    return false;
                }

                if (buffer.size() + bytesRead > MaxMessageSize)
                {
                    error = makeError(
                        ProcessErrorCode::ResponseTooLarge,
                        "Process response exceeded the size limit.");
                    return false;
                }

                buffer.append(temporary, bytesRead);
            }
        }

        std::atomic_uint64_t pipeCounter{ 0 };
    }

    class ProcessClient::Impl
    {
    public:
        HandleGuard process;
        HandleGuard processInput;
        HandleGuard processOutput;

        mutable std::mutex mutex;
        std::atomic_bool connected{ false };
        std::string readBuffer;
    };

    ProcessClient::ProcessClient()
        : m_impl(std::make_unique<Impl>())
    {
    }

    ProcessClient::~ProcessClient()
    {
        shutdown();
    }

    ProcessClient::ProcessClient(ProcessClient&& other) noexcept
        : m_impl(std::move(other.m_impl))
    {
    }

    ProcessClient& ProcessClient::operator=(ProcessClient&& other) noexcept
    {
        if (this != &other)
        {
            shutdown();
            m_impl = std::move(other.m_impl);
        }

        return *this;
    }

    std::expected<void, ProcessError> ProcessClient::start(
        const std::wstring& executablePath,
        std::chrono::milliseconds timeout)
    {
        if (!m_impl)
        {
            return std::unexpected(makeError(
                ProcessErrorCode::InternalError,
                "ProcessClient is not initialized."));
        }

        if (executablePath.empty() ||
            timeout <= std::chrono::milliseconds::zero() ||
            timeout.count() > MAXDWORD)
        {
            return std::unexpected(makeError(
                ProcessErrorCode::InvalidArgument,
                "Invalid executable path or timeout."));
        }

        const DWORD timeoutMs = static_cast<DWORD>(timeout.count());

        std::scoped_lock lock(m_impl->mutex);

        if (m_impl->connected.load())
        {
            if (WaitForSingleObject(m_impl->process.get(), 0) == WAIT_TIMEOUT)
            {
                return std::unexpected(makeError(
                    ProcessErrorCode::AlreadyRunning,
                    "Process is already running."));
            }

            m_impl->connected.store(false);
            m_impl->processInput.reset();
            m_impl->processOutput.reset();
            m_impl->process.reset();
            m_impl->readBuffer.clear();
        }

        const std::wstring pipeBase =
            L"\\\\.\\pipe\\GokturkStudio.ProcessClient." +
            std::to_wstring(GetCurrentProcessId()) + L"." +
            std::to_wstring(++pipeCounter);

        const std::wstring inputName = pipeBase + L".input";
        const std::wstring outputName = pipeBase + L".output";

        HandleGuard inputServer(CreateNamedPipeW(
            inputName.c_str(),
            PIPE_ACCESS_OUTBOUND | FILE_FLAG_OVERLAPPED,
            PIPE_TYPE_BYTE | PIPE_READMODE_BYTE |
                PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
            1,
            4096,
            4096,
            0,
            nullptr));

        if (!inputServer.get() ||
            inputServer.get() == INVALID_HANDLE_VALUE)
        {
            return std::unexpected(windowsError(
                ProcessErrorCode::ConnectionFailed,
                "CreateNamedPipeW input"));
        }

        HandleGuard outputServer(CreateNamedPipeW(
            outputName.c_str(),
            PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED,
            PIPE_TYPE_BYTE | PIPE_READMODE_BYTE |
                PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
            1,
            4096,
            4096,
            0,
            nullptr));

        if (!outputServer.get() ||
            outputServer.get() == INVALID_HANDLE_VALUE)
        {
            return std::unexpected(windowsError(
                ProcessErrorCode::ConnectionFailed,
                "CreateNamedPipeW output"));
        }

        SECURITY_ATTRIBUTES security{};
        security.nLength = sizeof(security);
        security.bInheritHandle = TRUE;

        HandleGuard childInput(CreateFileW(
            inputName.c_str(),
            GENERIC_READ,
            0,
            &security,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr));

        if (!childInput.get() ||
            childInput.get() == INVALID_HANDLE_VALUE)
        {
            return std::unexpected(windowsError(
                ProcessErrorCode::ConnectionFailed,
                "CreateFileW child input"));
        }

        HandleGuard childOutput(CreateFileW(
            outputName.c_str(),
            GENERIC_WRITE,
            0,
            &security,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr));

        if (!childOutput.get() ||
            childOutput.get() == INVALID_HANDLE_VALUE)
        {
            return std::unexpected(windowsError(
                ProcessErrorCode::ConnectionFailed,
                "CreateFileW child output"));
        }

        ProcessError pipeError;

        if (!connectPipe(inputServer.get(), timeoutMs, pipeError) ||
            !connectPipe(outputServer.get(), timeoutMs, pipeError))
        {
            return std::unexpected(pipeError);
        }

        HandleGuard childError(CreateFileW(
            L"NUL",
            GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            &security,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr));

        if (!childError.get() ||
            childError.get() == INVALID_HANDLE_VALUE)
        {
            return std::unexpected(windowsError(
                ProcessErrorCode::StartFailed,
                "CreateFileW NUL"));
        }

        SIZE_T attributeSize = 0;

        InitializeProcThreadAttributeList(
            nullptr,
            1,
            0,
            &attributeSize);

        if (attributeSize == 0)
        {
            return std::unexpected(windowsError(
                ProcessErrorCode::StartFailed,
                "InitializeProcThreadAttributeList"));
        }

        auto* attributes = static_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(
            HeapAlloc(GetProcessHeap(), 0, attributeSize));

        if (!attributes)
        {
            return std::unexpected(makeError(
                ProcessErrorCode::InternalError,
                "Could not allocate process attributes."));
        }

        if (!InitializeProcThreadAttributeList(
                attributes,
                1,
                0,
                &attributeSize))
        {
            HeapFree(GetProcessHeap(), 0, attributes);

            return std::unexpected(windowsError(
                ProcessErrorCode::StartFailed,
                "InitializeProcThreadAttributeList"));
        }

        HANDLE inheritedHandles[] = {
            childInput.get(),
            childOutput.get(),
            childError.get()
        };

        const BOOL updated = UpdateProcThreadAttribute(
            attributes,
            0,
            PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
            inheritedHandles,
            sizeof(inheritedHandles),
            nullptr,
            nullptr);

        if (!updated)
        {
            DeleteProcThreadAttributeList(attributes);
            HeapFree(GetProcessHeap(), 0, attributes);

            return std::unexpected(windowsError(
                ProcessErrorCode::StartFailed,
                "UpdateProcThreadAttribute"));
        }

        STARTUPINFOEXW startup{};
        startup.StartupInfo.cb = sizeof(startup);
        startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        startup.StartupInfo.hStdInput = childInput.get();
        startup.StartupInfo.hStdOutput = childOutput.get();
        startup.StartupInfo.hStdError = childError.get();
        startup.lpAttributeList = attributes;

        PROCESS_INFORMATION processInfo{};

        std::wstring commandLine = L"\"" + executablePath + L"\"";

        const BOOL created = CreateProcessW(
            executablePath.c_str(),
            commandLine.data(),
            nullptr,
            nullptr,
            TRUE,
            CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT,
            nullptr,
            nullptr,
            &startup.StartupInfo,
            &processInfo);

        const DWORD createError = created ? ERROR_SUCCESS : GetLastError();

        DeleteProcThreadAttributeList(attributes);
        HeapFree(GetProcessHeap(), 0, attributes);

        if (!created)
        {
            return std::unexpected(makeError(
                ProcessErrorCode::StartFailed,
                "CreateProcessW failed. Windows error: " +
                std::to_string(createError)));
        }

        HandleGuard process(processInfo.hProcess);
        HandleGuard thread(processInfo.hThread);

        childInput.reset();
        childOutput.reset();
        childError.reset();
        thread.reset();

        m_impl->process = std::move(process);
        m_impl->processInput = std::move(inputServer);
        m_impl->processOutput = std::move(outputServer);
        m_impl->readBuffer.clear();

        const std::string ping =
            "{\"protocol_version\":1,"
            "\"request_id\":\"process-client-startup\","
            "\"command\":\"ping\"}\n";

        ProcessError communicationError;

        std::string response;

        const bool handshakeSucceeded =
            writeAll(
                m_impl->processInput.get(),
                ping,
                timeoutMs,
                communicationError) &&
            readLine(
                m_impl->processOutput.get(),
                m_impl->readBuffer,
                response,
                timeoutMs,
                communicationError);

        if (!handshakeSucceeded ||
            response.find("\"ok\":true") == std::string::npos ||
            response.find("\"protocol_version\":1") == std::string::npos)
        {
            TerminateProcess(m_impl->process.get(), 1);
            WaitForSingleObject(m_impl->process.get(), 1000);

            m_impl->processInput.reset();
            m_impl->processOutput.reset();
            m_impl->process.reset();
            m_impl->readBuffer.clear();

            if (communicationError.hasError())
            {
                return std::unexpected(communicationError);
            }

            return std::unexpected(makeError(
                ProcessErrorCode::ProtocolError,
                "Process.exe startup handshake failed."));
        }

        m_impl->connected.store(true);
        return {};
    }

    bool ProcessClient::isConnected() const noexcept
    {
        return m_impl && m_impl->connected.load();
    }

    std::expected<std::string, ProcessError> ProcessClient::sendRequest(
        std::string_view request,
        std::chrono::milliseconds timeout)
    {
        if (!m_impl)
        {
            return std::unexpected(makeError(
                ProcessErrorCode::InternalError,
                "ProcessClient is not initialized."));
        }

        if (request.empty() ||
            request.size() > MaxMessageSize ||
            request.find('\n') != std::string_view::npos ||
            request.find('\r') != std::string_view::npos ||
            timeout <= std::chrono::milliseconds::zero() ||
            timeout.count() > MAXDWORD)
        {
            return std::unexpected(makeError(
                ProcessErrorCode::InvalidArgument,
                "Invalid request or timeout."));
        }

        std::scoped_lock lock(m_impl->mutex);

        if (!m_impl->connected.load() ||
            WaitForSingleObject(m_impl->process.get(), 0) != WAIT_TIMEOUT)
        {
            m_impl->connected.store(false);

            return std::unexpected(makeError(
                ProcessErrorCode::ProcessExited,
                "Process is not running."));
        }

        const DWORD timeoutMs = static_cast<DWORD>(timeout.count());

        std::string message(request);
        message.push_back('\n');

        ProcessError error;

        if (!writeAll(
                m_impl->processInput.get(),
                message,
                timeoutMs,
                error))
        {
            m_impl->connected.store(false);
            return std::unexpected(error);
        }

        std::string response;

        if (!readLine(
                m_impl->processOutput.get(),
                m_impl->readBuffer,
                response,
                timeoutMs,
                error))
        {
            m_impl->connected.store(false);
            return std::unexpected(error);
        }

        return response;
    }

    void ProcessClient::shutdown() noexcept
    {
        if (!m_impl)
        {
            return;
        }

        std::scoped_lock lock(m_impl->mutex);

        m_impl->connected.store(false);

        // Closing the input pipe sends EOF to the child process.
        m_impl->processInput.reset();

        if (m_impl->process.get())
        {
            const DWORD result = WaitForSingleObject(
                m_impl->process.get(),
                1000);

            if (result == WAIT_TIMEOUT)
            {
                TerminateProcess(m_impl->process.get(), 1);
                WaitForSingleObject(m_impl->process.get(), 1000);
            }
        }

        m_impl->processOutput.reset();
        m_impl->process.reset();
        m_impl->readBuffer.clear();
    }
}
