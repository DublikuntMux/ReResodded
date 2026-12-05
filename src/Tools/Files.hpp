#pragma once

#include <cstddef>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>

namespace Tools {

namespace fs = std::filesystem;
using Arguments = std::span<const std::string_view>;

std::string ReadFile(const fs::path &thePath);
void WriteFile(const fs::path &thePath, std::string_view theData);
std::string_view OptionValue(Arguments theArgs, size_t &theIndex);
bool WantsHelp(Arguments theArgs);
int ParseInt(std::string_view theText);
float ParseFloat(std::string_view theText);
int RunGui();

} // namespace Tools
