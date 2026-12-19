#include "gokturk/runtime/process/ProcessRunner.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <climits>
#include <exception>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

namespace Gokturk::Runtime::Process
{
    namespace
    {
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

            [[nodiscard]]
            HANDLE get() const noexcept
            {
                return m_handle;
            }

            void reset(HANDLE handle = nullptr) noexcept
            {
                if (m_handle &&
                    m_handle != INVALID_HANDLE_VALUE)
                {
                    CloseHandle(m_handle);
                }

                m_handle = handle;
            }

        private:
            HANDLE m_handle{ nullptr };
        };

        [[nodiscard]]
        ProcessRunError makeError(
            ProcessRunErrorCode code,
            std::string message)
        {
            return { code, std::move(message) };
        }

        [[nodiscard]]
        ProcessRunError windowsError(
            ProcessRunErrorCode code,
            const char* operation,
            DWORD error)
        {
            return makeError(
                code,
                std::string(operation) +
                " failed. Windows error: " +
                std::to_string(error));
        }

        [[nodiscard]]
        bool utf8ToWide(
            const std::string& input,
            std::wstring& output)
        {
            if (input.find('\0') != std::string::npos ||
                input.size() > static_cast<std::size_t>(INT_MAX))
            {
                return false;
            }

            if (input.empty())
            {
                output.clear();
                return true;
            }

            const int required = MultiByteToWideChar(
                CP_UTF8,
                MB_ERR_INVALID_CHARS,
                input.data(),
                static_cast<int>(input.size()),
                nullptr,
                0);

            if (required <= 0)
                return false;

            output.resize(static_cast<std::size_t>(required));

            return MultiByteToWideChar(
                CP_UTF8,
                MB_ERR_INVALID_CHARS,
                input.data(),
                static_cast<int>(input.size()),
                output.data(),
                required) == required;
        }

        [[nodiscard]]
        std::wstring quoteArgument(const std::wstring& argument)
        {
            std::wstring result = L"\"";
            std::size_t backslashes = 0;

            for (const wchar_t character : argument)
            {
                if (character == L'\\')
                {
                    ++backslashes;
                    continue;
                }

                if (character == L'"')
                {
                    result.append(backslashes * 2 + 1, L'\\');
                    result.push_back(L'"');
                    backslashes = 0;
                    continue;
                }

                result.append(backslashes, L'\\');
                backslashes = 0;
                result.push_back(character);
            }

            result.append(backslashes * 2, L'\\');
            result.push_back(L'"');

            return result;
        }

        [[nodiscard]]
        bool appendOutput(
            std::string& destination,
            const char* data,
            std::size_t size,
            std::atomic_size_t& totalBytes,
            std::size_t maximumBytes,
            std::mutex& outputMutex)
        {
            std::size_t current = totalBytes.load();

            for (;;)
            {
                if (current > maximumBytes ||
                    size > maximumBytes - current)
                {
                    return false;
                }

                if (totalBytes.compare_exchange_weak(
                        current,
                        current + size))
                {
                    break;
                }
            }

            std::scoped_lock lock(outputMutex);
            destination.append(data, size);

            return true;
        }

        void storeFirstError(
            std::atomic<DWORD>& destination,
            DWORD error) noexcept
        {
            if (error == ERROR_SUCCESS)
                error = ERROR_GEN_FAILURE;

            DWORD expected = ERROR_SUCCESS;
            destination.compare_exchange_strong(
                expected,
                error,
                std::memory_order_relaxed);
        }

        [[nodiscard]]
        bool terminateJobSafely(
            HANDLE job,
            std::mutex& jobMutex,
            bool& jobClosed,
            UINT exitCode,
            std::atomic<DWORD>& terminationError) noexcept
        {
            try
            {
                std::scoped_lock lock(jobMutex);

                if (jobClosed || !job)
                    return true;

                if (TerminateJobObject(job, exitCode))
                    return true;

                const DWORD error = GetLastError();
                storeFirstError(terminationError, error);
                return false;
            }
            catch (...)
            {
                storeFirstError(terminationError, ERROR_GEN_FAILURE);
                return false;
            }
        }

        void readPipe(
            HANDLE pipe,
            std::string& destination,
            std::atomic_size_t& totalBytes,
            std::atomic_bool& outputExceeded,
            std::atomic_bool& readFailed,
            std::atomic<DWORD>& readError,
            std::size_t maximumBytes,
            std::mutex& outputMutex,
            HANDLE job,
            std::mutex& jobMutex,
            bool& jobClosed,
            std::atomic<DWORD>& terminationError,
            std::atomic_bool& stopReaders)
        {
            try
            {
                char buffer[4096];

                for (;;)
                {
                    if (stopReaders.load(std::memory_order_relaxed))
                        break;

                    DWORD bytesRead = 0;

                    const BOOL success = ReadFile(
                        pipe,
                        buffer,
                        sizeof(buffer),
                        &bytesRead,
                        nullptr);

                    if (!success || bytesRead == 0)
                    {
                        const DWORD error = success
                            ? ERROR_SUCCESS
                            : GetLastError();

                        if (!success &&
                            error != ERROR_BROKEN_PIPE &&
                            error != ERROR_OPERATION_ABORTED)
                        {
                            readFailed.store(true);
                            storeFirstError(readError, error);
                            (void)terminateJobSafely(
                                job, jobMutex, jobClosed, 1,
                                terminationError);
                        }

                        break;
                    }

                    if (!appendOutput(
                            destination,
                            buffer,
                            bytesRead,
                            totalBytes,
                            maximumBytes,
                            outputMutex))
                    {
                        outputExceeded.store(true);
                        (void)terminateJobSafely(
                            job, jobMutex, jobClosed, 1,
                            terminationError);
                        break;
                    }
                }
            }
            catch (...)
            {
                readFailed.store(true);
                storeFirstError(readError, ERROR_UNHANDLED_EXCEPTION);
                (void)terminateJobSafely(
                    job, jobMutex, jobClosed, 1,
                    terminationError);
            }
        }

        struct ReaderThreadContext
        {
            std::function<void()> task;
        };

        DWORD WINAPI readerThreadEntry(LPVOID parameter) noexcept
        {
            auto* context =
                static_cast<ReaderThreadContext*>(parameter);

            if (context && context->task)
                context->task();

            return 0;
        }

        void cancelReaderThread(HANDLE reader) noexcept
        {
            if (reader)
                (void)CancelSynchronousIo(reader);
        }

        void joinReaderThread(HANDLE reader) noexcept
        {
            if (reader)
                (void)WaitForSingleObject(reader, INFINITE);
        }

        [[nodiscard]]
        bool createPipePair(
            HandleGuard& readHandle,
            HandleGuard& writeHandle,
            SECURITY_ATTRIBUTES& security,
            const char* operation,
            ProcessRunError& error)
        {
            HANDLE rawRead = nullptr;
            HANDLE rawWrite = nullptr;

            if (!CreatePipe(
                    &rawRead,
                    &rawWrite,
                    &security,
                    0))
            {
                error = windowsError(
                    ProcessRunErrorCode::StartFailed,
                    operation,
                    GetLastError());

                return false;
            }

            readHandle.reset(rawRead);
            writeHandle.reset(rawWrite);

            if (!SetHandleInformation(
                    readHandle.get(),
                    HANDLE_FLAG_INHERIT,
                    0))
            {
                error = windowsError(
                    ProcessRunErrorCode::StartFailed,
                    "SetHandleInformation",
                    GetLastError());

                return false;
            }

            return true;
        }
    }

    std::expected<ProcessRunResult, ProcessRunError>
    ProcessRunner::run(const ProcessRunRequest& request) const
    {
        using Clock = std::chrono::steady_clock;

        const auto startedAt = Clock::now();

        try
        {
            if (request.executablePath.empty() ||
                request.timeout <= std::chrono::milliseconds::zero() ||
                request.timeout.count() > MAXDWORD ||
                request.maxOutputBytes == 0)
            {
                return std::unexpected(makeError(
                    ProcessRunErrorCode::InvalidRequest,
                    "Invalid executable path, timeout or output limit."));
            }

            const std::wstring executable =
                request.executablePath.native();

            if (executable.find(L'\0') != std::wstring::npos)
            {
                return std::unexpected(makeError(
                    ProcessRunErrorCode::InvalidRequest,
                    "Executable path contains a null character."));
            }

            std::error_code filesystemError;

            if (!std::filesystem::is_regular_file(
                    request.executablePath,
                    filesystemError) || filesystemError)
            {
                return std::unexpected(makeError(
                    ProcessRunErrorCode::InvalidRequest,
                    "Executable does not exist or is not a regular file."));
            }

            std::wstring commandLine = quoteArgument(executable);

            for (const auto& argument : request.arguments)
            {
                std::wstring wideArgument;

                if (!utf8ToWide(argument, wideArgument))
                {
                    return std::unexpected(makeError(
                        ProcessRunErrorCode::InvalidRequest,
                        "Argument contains invalid UTF-8 or a null character."));
                }

                commandLine.push_back(L' ');
                commandLine += quoteArgument(wideArgument);

                if (commandLine.size() >= 32767)
                {
                    return std::unexpected(makeError(
                        ProcessRunErrorCode::InvalidRequest,
                        "Command line exceeds the Windows limit."));
                }
            }

            if (commandLine.size() >= 32767)
            {
                return std::unexpected(makeError(
                    ProcessRunErrorCode::InvalidRequest,
                    "Command line exceeds the Windows limit."));
            }

            std::wstring workingDirectory;

            if (!request.workingDirectory.empty())
            {
                workingDirectory = request.workingDirectory.native();
                filesystemError.clear();

                if (workingDirectory.find(L'\0') != std::wstring::npos ||
                    !std::filesystem::is_directory(
                        request.workingDirectory,
                        filesystemError) ||
                    filesystemError)
                {
                    return std::unexpected(makeError(
                        ProcessRunErrorCode::InvalidRequest,
                        "Working directory is invalid."));
                }
            }

            SECURITY_ATTRIBUTES security{};
            security.nLength = sizeof(security);
            security.bInheritHandle = TRUE;

            HandleGuard stdoutRead;
            HandleGuard stdoutWrite;
            HandleGuard stderrRead;
            HandleGuard stderrWrite;
            HandleGuard stdinHandle;

            ProcessRunError pipeError;

            if (!createPipePair(
                    stdoutRead,
                    stdoutWrite,
                    security,
                    "CreatePipe stdout",
                    pipeError))
            {
                return std::unexpected(std::move(pipeError));
            }

            if (!createPipePair(
                    stderrRead,
                    stderrWrite,
                    security,
                    "CreatePipe stderr",
                    pipeError))
            {
                return std::unexpected(std::move(pipeError));
            }

            stdinHandle.reset(CreateFileW(
                L"NUL",
                GENERIC_READ,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                &security,
                OPEN_EXISTING,
                FILE_ATTRIBUTE_NORMAL,
                nullptr));

            if (!stdinHandle.get() ||
                stdinHandle.get() == INVALID_HANDLE_VALUE)
            {
                return std::unexpected(windowsError(
                    ProcessRunErrorCode::StartFailed,
                    "CreateFileW NUL",
                    GetLastError()));
            }

            HandleGuard job(CreateJobObjectW(nullptr, nullptr));

            if (!job.get())
            {
                return std::unexpected(windowsError(
                    ProcessRunErrorCode::StartFailed,
                    "CreateJobObjectW",
                    GetLastError()));
            }

            JOBOBJECT_EXTENDED_LIMIT_INFORMATION jobLimits{};

            jobLimits.BasicLimitInformation.LimitFlags =
                JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;

            if (!SetInformationJobObject(
                    job.get(),
                    JobObjectExtendedLimitInformation,
                    &jobLimits,
                    sizeof(jobLimits)))
            {
                return std::unexpected(windowsError(
                    ProcessRunErrorCode::StartFailed,
                    "SetInformationJobObject",
                    GetLastError()));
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
                    ProcessRunErrorCode::StartFailed,
                    "InitializeProcThreadAttributeList",
                    GetLastError()));
            }

            auto* attributes =
                static_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(
                    HeapAlloc(
                        GetProcessHeap(),
                        0,
                        attributeSize));

            if (!attributes)
            {
                return std::unexpected(makeError(
                    ProcessRunErrorCode::InternalError,
                    "Unable to allocate process attributes."));
            }

            if (!InitializeProcThreadAttributeList(
                    attributes,
                    1,
                    0,
                    &attributeSize))
            {
                const DWORD error = GetLastError();
                HeapFree(GetProcessHeap(), 0, attributes);

                return std::unexpected(windowsError(
                    ProcessRunErrorCode::StartFailed,
                    "InitializeProcThreadAttributeList",
                    error));
            }

            HANDLE inheritedHandles[] = {
                stdinHandle.get(),
                stdoutWrite.get(),
                stderrWrite.get()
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
                const DWORD error = GetLastError();

                DeleteProcThreadAttributeList(attributes);
                HeapFree(GetProcessHeap(), 0, attributes);

                return std::unexpected(windowsError(
                    ProcessRunErrorCode::StartFailed,
                    "UpdateProcThreadAttribute",
                    error));
            }

            STARTUPINFOEXW startup{};
            startup.StartupInfo.cb = sizeof(startup);
            startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
            startup.StartupInfo.hStdInput = stdinHandle.get();
            startup.StartupInfo.hStdOutput = stdoutWrite.get();
            startup.StartupInfo.hStdError = stderrWrite.get();
            startup.lpAttributeList = attributes;

            PROCESS_INFORMATION processInfo{};

            const BOOL created = CreateProcessW(
                executable.c_str(),
                commandLine.data(),
                nullptr,
                nullptr,
                TRUE,
                CREATE_NO_WINDOW |
                    CREATE_SUSPENDED |
                    EXTENDED_STARTUPINFO_PRESENT,
                nullptr,
                workingDirectory.empty()
                    ? nullptr
                    : workingDirectory.c_str(),
                &startup.StartupInfo,
                &processInfo);

            const DWORD createError =
                created ? ERROR_SUCCESS : GetLastError();

            DeleteProcThreadAttributeList(attributes);
            HeapFree(GetProcessHeap(), 0, attributes);

            if (!created)
            {
                return std::unexpected(windowsError(
                    ProcessRunErrorCode::StartFailed,
                    "CreateProcessW",
                    createError));
            }

            HandleGuard process(processInfo.hProcess);
            HandleGuard thread(processInfo.hThread);

            stdoutWrite.reset();
            stderrWrite.reset();
            stdinHandle.reset();

            if (!AssignProcessToJobObject(job.get(), process.get()))
            {
                const DWORD error = GetLastError();

                TerminateProcess(process.get(), 1);
                WaitForSingleObject(process.get(), INFINITE);

                return std::unexpected(windowsError(
                    ProcessRunErrorCode::StartFailed,
                    "AssignProcessToJobObject",
                    error));
            }

            if (ResumeThread(thread.get()) == static_cast<DWORD>(-1))
            {
                const DWORD error = GetLastError();

                if (!TerminateJobObject(job.get(), 1))
                {
                    TerminateProcess(process.get(), 1);
                }

                WaitForSingleObject(process.get(), INFINITE);

                return std::unexpected(windowsError(
                    ProcessRunErrorCode::StartFailed,
                    "ResumeThread",
                    error));
            }

            thread.reset();

            const auto executionStartedAt = Clock::now();

            ProcessRunResult result;

            std::atomic_size_t totalBytes{ 0 };
            std::atomic_bool outputExceeded{ false };
            std::atomic_bool readFailed{ false };
            std::atomic<DWORD> readError{ ERROR_SUCCESS };
            std::atomic<DWORD> terminationError{ ERROR_SUCCESS };
            std::atomic_bool stopReaders{ false };
            std::mutex outputMutex;
            std::mutex jobMutex;
            bool jobClosed = false;

            HandleGuard stdoutThread;
            HandleGuard stderrThread;

            ReaderThreadContext stdoutContext{
                [&]()
                {
                    readPipe(
                        stdoutRead.get(),
                        result.standardOutput,
                        totalBytes,
                        outputExceeded,
                        readFailed,
                        readError,
                        request.maxOutputBytes,
                        outputMutex,
                        job.get(),
                        jobMutex,
                        jobClosed,
                        terminationError,
                        stopReaders);
                }
            };

            ReaderThreadContext stderrContext{
                [&]()
                {
                    readPipe(
                        stderrRead.get(),
                        result.standardError,
                        totalBytes,
                        outputExceeded,
                        readFailed,
                        readError,
                        request.maxOutputBytes,
                        outputMutex,
                        job.get(),
                        jobMutex,
                        jobClosed,
                        terminationError,
                        stopReaders);
                }
            };

            stdoutThread.reset(CreateThread(
                nullptr,
                0,
                readerThreadEntry,
                &stdoutContext,
                0,
                nullptr));

            if (stdoutThread.get())
            {
                stderrThread.reset(CreateThread(
                    nullptr,
                    0,
                    readerThreadEntry,
                    &stderrContext,
                    0,
                    nullptr));
            }

            if (!stdoutThread.get() || !stderrThread.get())
            {
                const DWORD threadError = GetLastError();

                stopReaders.store(true, std::memory_order_relaxed);

                (void)terminateJobSafely(
                    job.get(), jobMutex, jobClosed, 1, terminationError);

                (void)TerminateProcess(process.get(), 1);

                {
                    std::scoped_lock lock(jobMutex);
                    jobClosed = true;
                    job.reset();
                }

                const DWORD cleanupWait =
                    WaitForSingleObject(process.get(), 5000);

                if (cleanupWait != WAIT_OBJECT_0)
                {
                    cancelReaderThread(stdoutThread.get());
                    cancelReaderThread(stderrThread.get());
                }

                joinReaderThread(stdoutThread.get());
                joinReaderThread(stderrThread.get());

                if (cleanupWait != WAIT_OBJECT_0)
                {
                    return std::unexpected(windowsError(
                        ProcessRunErrorCode::JobTerminationFailed,
                        "Reader startup cleanup could not confirm process termination",
                        terminationError.load() == ERROR_SUCCESS
                            ? threadError
                            : terminationError.load()));
                }

                return std::unexpected(windowsError(
                    ProcessRunErrorCode::InternalError,
                    "CreateThread",
                    threadError));
            }

            const auto elapsed =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    Clock::now() - executionStartedAt);

            const auto remaining =
                elapsed >= request.timeout
                    ? std::chrono::milliseconds::zero()
                    : request.timeout - elapsed;

            const DWORD waitMilliseconds =
                static_cast<DWORD>(remaining.count());

            const DWORD waitResult = WaitForSingleObject(
                process.get(),
                waitMilliseconds);

            const DWORD waitError =
                waitResult == WAIT_FAILED
                    ? GetLastError()
                    : ERROR_SUCCESS;

            bool terminationConfirmed = waitResult == WAIT_OBJECT_0;

            if (!terminationConfirmed)
            {
                (void)terminateJobSafely(
                    job.get(), jobMutex, jobClosed, 1, terminationError);

                if (!TerminateProcess(process.get(), 1))
                {
                    const DWORD error = GetLastError();

                    if (error != ERROR_ACCESS_DENIED)
                        storeFirstError(terminationError, error);
                }

                {
                    std::scoped_lock lock(jobMutex);
                    jobClosed = true;
                    job.reset();
                }

                const DWORD terminationWait =
                    WaitForSingleObject(process.get(), 5000);

                terminationConfirmed =
                    terminationWait == WAIT_OBJECT_0;
            }
            else
            {
                // Closing the job kills any remaining descendants.
                std::scoped_lock lock(jobMutex);
                jobClosed = true;
                job.reset();
            }

            if (!terminationConfirmed)
            {
                stopReaders.store(true, std::memory_order_relaxed);

                cancelReaderThread(stdoutThread.get());
                cancelReaderThread(stderrThread.get());

                joinReaderThread(stdoutThread.get());
                joinReaderThread(stderrThread.get());

                return std::unexpected(windowsError(
                    ProcessRunErrorCode::JobTerminationFailed,
                    "Process termination could not be confirmed",
                    terminationError.load() == ERROR_SUCCESS
                        ? ERROR_TIMEOUT
                        : terminationError.load()));
            }

            joinReaderThread(stdoutThread.get());
            joinReaderThread(stderrThread.get());

            result.executionTime =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    Clock::now() - executionStartedAt);

            if (waitResult == WAIT_TIMEOUT)
            {
                return std::unexpected(makeError(
                    ProcessRunErrorCode::Timeout,
                    "Process execution exceeded its timeout."));
            }

            if (waitResult == WAIT_FAILED)
            {
                return std::unexpected(windowsError(
                    ProcessRunErrorCode::WaitFailed,
                    "WaitForSingleObject",
                    waitError));
            }

            if (outputExceeded.load())
            {
                return std::unexpected(makeError(
                    ProcessRunErrorCode::OutputLimitExceeded,
                    "Process output exceeded the configured limit."));
            }

            if (readFailed.load())
            {
                return std::unexpected(makeError(
                    ProcessRunErrorCode::ReadFailed,
                    "Failed to collect process output."));
            }

            DWORD exitCode = 0;

            if (!GetExitCodeProcess(process.get(), &exitCode))
            {
                return std::unexpected(windowsError(
                    ProcessRunErrorCode::WaitFailed,
                    "GetExitCodeProcess",
                    GetLastError()));
            }

            result.exitCode = static_cast<std::int32_t>(exitCode);

            return result;
        }
        catch (const std::exception& exception)
        {
            return std::unexpected(makeError(
                ProcessRunErrorCode::InternalError,
                exception.what()));
        }
        catch (...)
        {
            return std::unexpected(makeError(
                ProcessRunErrorCode::InternalError,
                "Unexpected process execution failure."));
        }
    }
}



