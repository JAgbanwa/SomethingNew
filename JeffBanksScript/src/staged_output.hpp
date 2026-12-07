#pragma once

// Publish a completed scientific result without exposing a partial output or
// overwriting an existing result. Temporary files are created alongside the
// destination, so the final publish is on the same filesystem.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifdef _WIN32
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#endif

#include <atomic>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

namespace sum3::io
{
class StagedOutput
{
public:
    explicit StagedOutput(std::filesystem::path destination)
        : destination_(std::move(destination))
    {
        if (destination_.empty())
            throw std::invalid_argument("Output path is empty");
        if (std::filesystem::exists(destination_))
            throw std::invalid_argument("Output exists: refusing to overwrite scientific data");
        // A temporary file is reserved exclusively. The counter avoids
        // accidental name reuse within one process, including parallel jobs.
        static std::atomic<unsigned long long> serial{0};
        for (unsigned int attempt = 0; attempt < 128; ++attempt)
        {
            const auto index = serial.fetch_add(1, std::memory_order_relaxed);
#ifdef _WIN32
            const auto pid = static_cast<unsigned long long>(GetCurrentProcessId());
#else
            const auto pid = static_cast<unsigned long long>(getpid());
#endif
            temporary_ = destination_;
            temporary_ += ".sum3-pending-" + std::to_string(pid) + "-" + std::to_string(index);
#ifdef _WIN32
            const HANDLE file = CreateFileW(temporary_.c_str(), GENERIC_WRITE, 0,
                nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file != INVALID_HANDLE_VALUE)
            {
                CloseHandle(file);
                reserved_ = true;
                break;
            }
            if (GetLastError() != ERROR_FILE_EXISTS && GetLastError() != ERROR_ALREADY_EXISTS)
                throw std::runtime_error("Cannot reserve temporary output file");
#else
            const int fd = ::open(temporary_.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0600);
            if (fd >= 0)
            {
                ::close(fd);
                reserved_ = true;
                break;
            }
            if (errno != EEXIST)
                throw std::system_error(errno, std::generic_category(),
                    "Cannot reserve temporary output file");
#endif
        }
        if (!reserved_)
            throw std::runtime_error("Could not reserve a unique temporary output file");
    }

    StagedOutput(const StagedOutput&) = delete;
    StagedOutput& operator=(const StagedOutput&) = delete;

    ~StagedOutput()
    {
        if (reserved_)
        {
            std::error_code error;
            std::filesystem::remove(temporary_, error);
        }
    }

    const std::filesystem::path& temporaryPath() const noexcept { return temporary_; }

    void publish()
    {
        if (!reserved_) throw std::logic_error("Output was already published");
#ifdef _WIN32
        // MoveFileW, unlike MoveFileExW with REPLACE_EXISTING, fails when
        // the destination already exists. Rename only after closing writers.
        if (!MoveFileW(temporary_.c_str(), destination_.c_str()))
            throw std::runtime_error("Cannot publish output: destination may already exist");
#else
        // POSIX rename() replaces an existing destination. Hard-linking the
        // completed temporary inode is the portable same-filesystem no-clobber
        // publication primitive; no reader sees a partly written final file.
        if (::link(temporary_.c_str(), destination_.c_str()) != 0)
            throw std::system_error(errno, std::generic_category(),
                "Cannot publish output without replacing an existing file");
        std::error_code error;
        std::filesystem::remove(temporary_, error);
#endif
        reserved_ = false;
    }

private:
    std::filesystem::path destination_;
    std::filesystem::path temporary_;
    bool reserved_ = false;
};
}
