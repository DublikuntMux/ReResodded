#pragma once

#include "Files.hpp"

namespace Tools {

inline constexpr std::string_view DEFAULT_PASSWORD{"\xF7", 1};
size_t Pack(const fs::path &theInput, const fs::path &theArchive, std::string_view thePassword);
size_t Extract(const fs::path &theArchive, const fs::path &theOutput, std::string_view thePassword);
int RunPak(Arguments theArgs);

} // namespace Tools
