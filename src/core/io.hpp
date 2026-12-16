#pragma once

std::optional<std::string> ReadFile(const std::string& path);

using FileTime = std::filesystem::file_time_type;
std::optional<FileTime> GetLastWriteTime(const std::string& path);
