#include "ui/HighScore.hpp"

#include <array>
#include <charconv>
#include <fstream>
#include <iostream>
#include <string_view>
#include <utility>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace ui {
namespace {
constexpr std::string_view header = "CPP-KONG-HIGHSCORE 1";
enum class ReadStatus { Missing, Valid, Malformed, Unsupported, Unavailable };
struct Record {
    ReadStatus status;
    std::uint64_t score = 0;
};

Record readRecord(const std::filesystem::path& file) {
    if (file.empty()) return {ReadStatus::Unavailable};
    std::error_code error;
    if (!std::filesystem::exists(file, error)) {
        return {error ? ReadStatus::Unavailable : ReadStatus::Missing};
    }
    if (!std::filesystem::is_regular_file(file, error)) return {ReadStatus::Unavailable};
    std::ifstream input(file);
    if (!input) return {ReadStatus::Unavailable};
    std::array<char, 80> buffer{};
    if (!input.getline(buffer.data(), buffer.size())) {
        return {input.bad() ? ReadStatus::Unavailable : ReadStatus::Malformed};
    }
    std::string_view version(buffer.data(), static_cast<std::size_t>(input.gcount() - !input.eof()));
    if (!version.empty() && version.back() == '\r') version.remove_suffix(1);
    if (version != header) {
        if (version.substr(0, 19) == "CPP-KONG-HIGHSCORE ") return {ReadStatus::Unsupported};
        return {ReadStatus::Malformed};
    }
    if (!input.getline(buffer.data(), buffer.size())) {
        return {input.bad() ? ReadStatus::Unavailable : ReadStatus::Malformed};
    }
    std::string_view number(buffer.data(), static_cast<std::size_t>(input.gcount() - !input.eof()));
    if (!number.empty() && number.back() == '\r') number.remove_suffix(1);
    std::uint64_t value = 0;
    const auto result = std::from_chars(number.data(), number.data() + number.size(), value);
    if (result.ec != std::errc{} || result.ptr != number.data() + number.size() ||
        input.peek() != std::char_traits<char>::eof()) return {ReadStatus::Malformed};
    return {input.bad() ? ReadStatus::Unavailable : ReadStatus::Valid, value};
}

// Exclusive ownership covers the read/compare/replace so concurrent games retain the maximum.
class SaveLock {
public:
    explicit SaveLock(const std::filesystem::path& lockFile) {
#ifdef _WIN32
        file_ = CreateFileW(lockFile.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        locked_ = file_ != INVALID_HANDLE_VALUE;
#else
        file_ = open(lockFile.c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, 0600);
        locked_ = file_ >= 0 && flock(file_, LOCK_EX | LOCK_NB) == 0;
#endif
    }

    ~SaveLock() {
#ifdef _WIN32
        if (file_ != INVALID_HANDLE_VALUE) CloseHandle(file_);
#else
        if (file_ >= 0) close(file_);
#endif
    }

    SaveLock(const SaveLock&) = delete;
    SaveLock& operator=(const SaveLock&) = delete;
    explicit operator bool() const { return locked_; }

private:
#ifdef _WIN32
    HANDLE file_ = INVALID_HANDLE_VALUE;
#else
    int file_ = -1;
#endif
    bool locked_ = false;
};

void diagnostic(std::string_view reason, const std::filesystem::path& file) {
    std::cerr << "High score " << reason;
    if (!file.empty()) std::cerr << " (" << file.u8string() << ')';
    std::cerr << '\n';
}
}

HighScore::HighScore(std::filesystem::path file) : file_(std::move(file)) {
    if (file_.empty()) return;
    const auto record = readRecord(file_);
    switch (record.status) {
    case ReadStatus::Valid: best_ = saved_ = record.score; break;
    case ReadStatus::Malformed: diagnostic("file is malformed", file_); break;
    case ReadStatus::Unsupported: diagnostic("file uses an unsupported version", file_); break;
    case ReadStatus::Unavailable: diagnostic("file cannot be read", file_); break;
    case ReadStatus::Missing: break;
    }
}

bool HighScore::observe(std::uint64_t score) {
    if (score <= best_) return false;
    best_ = score;
    return true;
}

bool HighScore::save() {
    if (best_ <= saved_) return true;
    const auto fail = [this](std::string_view reason) {
        diagnostic(reason, file_);
        return false;
    };
    if (file_.empty()) return fail("folder is unavailable");

    std::error_code error;
    if (!file_.parent_path().empty()) std::filesystem::create_directories(file_.parent_path(), error);
    if (error) return fail("folder could not be created");
    const SaveLock lock(std::filesystem::path(file_).concat(".lock"));
    if (!lock) return fail("file could not be locked");

    const auto record = readRecord(file_);
    if (record.status == ReadStatus::Unavailable || record.status == ReadStatus::Unsupported) {
        return fail("file could not be safely updated");
    }
    if (record.status == ReadStatus::Valid && record.score >= best_) {
        best_ = saved_ = record.score;
        return true;
    }
    const auto temporary = std::filesystem::path(file_).concat(".tmp");
    {
        std::ofstream output(temporary, std::ios::trunc);
        output << header << '\n' << best_ << '\n';
        output.close();
        if (!output) {
            std::filesystem::remove(temporary, error);
            return fail("temporary file could not be written");
        }
    }
#ifdef _WIN32
    const bool replaced = MoveFileExW(temporary.c_str(), file_.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    std::filesystem::rename(temporary, file_, error);
    const bool replaced = !error;
#endif
    if (!replaced) {
        std::filesystem::remove(temporary, error);
        return fail("file could not be replaced");
    }
    saved_ = best_;
    return true;
}
}
