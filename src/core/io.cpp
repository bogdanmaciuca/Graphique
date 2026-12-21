#include "io.hpp"

#include "log.hpp"

std::optional<std::string> ReadFile(const std::string& path) {
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file)  {
        LogError("Could not open file '{}'", path);
        return std::nullopt;
    }

    std::ostringstream ss;
    ss << file.rdbuf();
    assert(!file.bad());

    return ss.str();
}

std::optional<FileTime> GetLastWriteTime(const std::string& path) {
    std::error_code ec;
    FileTime last_write = std::filesystem::last_write_time(path, ec);
    if (ec) {
        LogError("Could not stat '{}': {}", path, ec.message());
        return std::nullopt;
    }
    return last_write;
}

