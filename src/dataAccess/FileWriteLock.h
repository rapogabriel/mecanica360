#pragma once

#include <filesystem>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace mecanica360 {

/// Serializa escritores por índice, inclusive quando ele é publicado por rename.
class FileWriteLock {
public:
    explicit FileWriteLock(const std::filesystem::path& index) {
        auto path = index;
        path += ".lock";
#ifdef _WIN32
        handle_ = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
        if (handle_ == INVALID_HANDLE_VALUE) fail(GetLastError());
        OVERLAPPED region{};
        if (!LockFileEx(handle_, LOCKFILE_EXCLUSIVE_LOCK, 0, 1, 0, &region)) {
            const auto error = GetLastError();
            CloseHandle(handle_);
            fail(error);
        }
#else
        descriptor_ = open(path.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0666);
        if (descriptor_ < 0) fail(errno);
        while (flock(descriptor_, LOCK_EX) != 0) {
            if (errno == EINTR) continue;
            const int error = errno;
            close(descriptor_);
            fail(error);
        }
#endif
    }

    ~FileWriteLock() {
#ifdef _WIN32
        CloseHandle(handle_);
#else
        close(descriptor_);
#endif
    }

    FileWriteLock(const FileWriteLock&) = delete;
    FileWriteLock& operator=(const FileWriteLock&) = delete;

private:
    [[noreturn]] static void fail(int error) {
        throw std::system_error(error, std::system_category(), "Bloqueio do índice binário");
    }

#ifdef _WIN32
    HANDLE handle_;
#else
    int descriptor_;
#endif
};

}  // namespace mecanica360
